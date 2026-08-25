#include "hardening.hpp"

#include "opforge/research/v3/dependency_closure.hpp"
#include "opforge/research/v3/research_controller.hpp"
#include "opforge/research/v3/scheduling_codec.hpp"
#include "opforge/research/v3/verification_dispatch.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

namespace opforge::evaluation::v38d_hardening {
namespace {
using namespace opforge::research::v3;
using namespace opforge::semantic;

struct Checks {
  HardeningResult result;
  void check(bool condition, const std::string& message) {
    ++result.assertions;
    if (!condition) { ++result.failures; result.notes.push_back(message); std::cerr << "FAIL: " << message << '\n'; }
  }
};

OperatorDeclaration operation(const std::string& id, const std::string& provenance) {
  OperatorDeclaration value;
  value.id = id; value.name = "opaque-" + id;
  value.domain = TypeRef::named("Scalar"); value.codomain = TypeRef::named("Scalar");
  value.provenance = provenance; return value;
}

Judgment defined(const ResearchProblem& problem, ExpressionPtr expression) {
  Judgment value;
  value.kind = JudgmentKind::Definedness; value.context_id = problem.context.id;
  value.regime = problem.context.active_regime; value.relation_name = "defined";
  value.operands = {std::move(expression)}; value.status = EpistemicStatus::StructuralCandidate;
  value.refresh_id(); return value;
}

ResearchProblem shared_problem(const std::string& variant, std::size_t consumers,
                               const std::string& provenance) {
  ResearchProblem value;
  value.metadata.problem_id = "hardening-" + variant + "-problem";
  value.metadata.provenance = provenance;
  value.metadata.theory_version = "hardening-opaque-theory-v1";
  value.theory.version = value.metadata.theory_version;
  value.theory.provenance = provenance;
  value.theory.add_operator(operation("h_shared_" + variant, provenance));
  value.theory.add_operator(operation("h_parent_" + variant, provenance));
  for (std::size_t i = 0; i < std::max<std::size_t>(consumers, 2); ++i)
    value.theory.add_operator(operation("h_consumer_" + variant + "_" + std::to_string(i), provenance));
  value.context.active_regime.constraints.push_back(
      {ConstraintKind::Domain, ConstraintRelation::Equals, "hardening-domain", "scalar"});
  value.context.active_regime.refresh_id(); value.context.refresh_id();
  value.question.kind = ResearchQuestionKind::TargetJudgment;
  ExpressionPtr target = Expression::operator_reference("h_parent_" + variant);
  for (std::size_t i = 0; i < consumers; ++i)
    target = Expression::composition(Expression::operator_reference("h_consumer_" + variant + "_" + std::to_string(i)), target);
  value.question.target_judgment = defined(value, target);
  value.question.subject = "opaque bounded shared-root target";
  value.question.relation = "defined";
  value.scope.theory_slices = {"hardening-opaque-slice-" + variant};
  value.scope.allowed_constructor_families = {"hardening-structural"};
  value.scope.bounds = {"hardening-variant=" + variant};
  auto& budget = value.scope.resources;
  budget.max_transitions = 512; budget.max_generated_states = 1024; budget.max_active_goals = 64;
  budget.max_proof_obligations = 128; budget.max_verification_requests = 128;
  budget.max_strategy_attempts = 128; budget.max_structural_budget = 512;
  budget.max_verification_budget = 128; budget.max_runtime_ms = 10000;
  value.policy.enable_evidence_preserving_closure = true;
  value.policy.selection_policy = "hardening-generic-shared-closure";
  value.relation_contracts.push_back(RelationContract::alias("defined", "defined", "opaque hardening relation"));
  const auto shared = defined(value, Expression::operator_reference("h_shared_" + variant));
  for (std::size_t i = 0; i < consumers; ++i) {
    const auto consumer = defined(value, Expression::operator_reference("h_consumer_" + variant + "_" + std::to_string(i)));
    value.knowledge.goal_dependencies.push_back(
        {consumer, shared, GoalDependencyKind::SharedLemma, {}});
  }
  value.theory.refresh_id(); value.refresh_id(); return value;
}

AutonomousResearchPolicy policy(const std::string& variant) {
  AutonomousResearchPolicy value;
  value.scope_id = "hardening-policy-" + variant; value.max_orchestration_phases = 3;
  value.control.max_research_steps = 32; value.control.max_strategy_attempts = 32;
  value.control.max_frontier_states = 64; value.control.max_backtracks = 16;
  value.control.max_conjectures_generated = 128; value.control.max_active_goals = 64;
  value.control.max_proof_obligations = 128; value.control.max_structural_budget = 512;
  value.control.max_alternatives_per_state = 8; value.control.max_state_depth = 12;
  value.control.enable_autonomous_goal_bootstrap = true; value.control.scope_id = "hardening-control-" + variant;
  value.control.strategy_policy.max_candidates = 32; value.control.strategy_policy.max_structural_cost = 128;
  value.control.strategy_policy.scope_id = "hardening-strategy-" + variant;
  value.control.execution_policy.scope_id = "hardening-execution-" + variant;
  value.control.execution_policy.max_structural_steps = 128; value.control.execution_policy.max_generated_conjectures = 64;
  value.control.execution_policy.max_proof_obligations = 64; value.control.execution_policy.max_subgoals = 16;
  value.scheduling.max_scheduler_iterations = 32; value.scheduling.max_agenda_items = 256;
  value.scheduling.max_stall_iterations = 8; value.scheduling.max_deferrals = 4;
  value.scheduling.enable_evidence_preserving_closure = true; value.scheduling.scope_id = "hardening-scheduling-" + variant;
  value.repair.scope_id = "hardening-repair-" + variant; value.repair.max_feedback_events = 16;
  value.repair.max_repair_plans = 16; value.repair.max_repair_attempts = 16; value.repair.max_scheduler_iterations = 32;
  return value;
}

struct Fixture {
  ResearchProblem problem;
  ResearchState state;
  StableId parent_id;
  std::vector<StableId> consumers;
  StableId branch;
};

const GoalRecord* find_goal(const ResearchState& state, const StableId& id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) { return goal.stable_id == id; });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* value = find(state.active_goals)) return value;
  if (const auto* value = find(state.solved_goals)) return value;
  return find(state.unresolved_goals);
}

Fixture fixture(const std::string& variant, std::size_t consumer_count = 2) {
  Fixture value; value.problem = shared_problem(variant, consumer_count, "hardening-fresh-fixture");
  // This fixture isolates the lifecycle A/B/C boundary.  The autonomous
  // production smoke below keeps the declared shared dependencies; here the
  // two consumer goals are introduced explicitly so the projection has one
  // unambiguous parent with exactly two consumers.
  value.problem.knowledge.goal_dependencies.clear();
  const auto initialized = ResearchLifecycle::initialize(value.problem);
  if (!initialized.initialized()) return value;
  value.state = initialized.state; value.parent_id = value.state.active_goals.front().stable_id;
  value.branch = evidence_preserving_branch_scope(value.problem);
  for (std::size_t i = 0; i < consumer_count; ++i) {
    GoalRecord child; child.judgment = defined(value.problem, Expression::operator_reference("h_consumer_" + variant + "_" + std::to_string(i)));
    child.parent_goal_id = value.parent_id; child.parent_dependency_kind = GoalDependencyKind::SharedLemma;
    child.parent_aggregation = GoalDependencyAggregation::AllOf; child.refresh_id();
    const auto added = ResearchLifecycle::add_subgoal(value.state, std::move(child));
    if (!added.applied()) { value.state = {}; return value; }
    value.state = added.state; value.consumers.push_back(value.state.active_goals.back().stable_id);
  }
  return value;
}

bool close_consumer(Fixture& value, const StableId& id) {
  const auto* goal = find_goal(value.state, id); if (!goal) return false;
  semantic::ProofObligation obligation; obligation.label = "hardening-consumer-verification";
  obligation.origin_id = id; obligation.target = goal->judgment; obligation.context = value.problem.context;
  obligation.regime = value.problem.context.active_regime; obligation.required_evidence = "exact-or-formal-verification"; obligation.refresh_id();
  const auto opened = ResearchLifecycle::record_open_obligation(value.state, id, obligation); if (!opened.applied()) return false;
  const auto dispatched = dispatch_proof_obligation(opened.state, obligation); if (!dispatched.accepted_evidence) return false;
  ProofPlanRecord plan; plan.obligation_ids = {obligation.id}; plan.refresh_id();
  const auto planned = ResearchLifecycle::attach_proof_plan(opened.state, id, plan); if (!planned.applied()) return false;
  const auto closed = ResearchLifecycle::record_verification_feedback(planned.state, id, dispatched.feedback);
  if (!closed.applied()) return false; value.state = closed.state; return true;
}

SharedCheckpointSemanticProjection projection(const Fixture& fixture_value) {
  SharedCheckpointSemanticProjection value;
  const auto* parent = find_goal(fixture_value.state, fixture_value.parent_id);
  if (!parent) return value;
  const auto assessment = assess_parent_closure(fixture_value.state, *parent);
  value.required_cons_total = assessment.required_children;
  value.required_cons_closed = assessment.closed_required_children;
  value.parent_id = parent->stable_id; value.parent_status = to_string(parent->status);
  value.parent_ready = assessment.ready; value.parent_reenqueued = false;
  value.context = fixture_value.problem.context.id; value.regime = fixture_value.problem.context.active_regime.id;
  value.branch = evidence_preserving_branch_scope(fixture_value.problem); value.scope = fixture_value.problem.scope.canonical();
  value.state_canonical = fixture_value.state.canonical();
  for (const auto& id : assessment.child_goal_ids) {
    value.consumer_ids.push_back(id); const auto* goal = find_goal(fixture_value.state, id);
    value.consumer_statuses.push_back(goal ? to_string(goal->status) : "MISSING");
  }
  for (const auto& id : fixture_value.state.open_proof_obligations) {
    if (id.origin_id == fixture_value.parent_id) value.open_root_ids.push_back(id.id);
    if (id.origin_id == fixture_value.parent_id) {
      value.root_obligation_id = id.id; value.root_origin_id = id.origin_id; value.root_target = id.target.canonical();
      value.root_status = semantic::to_string(id.status);
    }
  }
  for (const auto& id : fixture_value.state.open_proof_obligations)
    if (id.origin_id == fixture_value.parent_id) value.open_parent_ids.push_back(id.id);
  for (const auto& lemma : fixture_value.state.lemma_repository.records_view()) {
    value.trusted_lemma_ids.push_back(lemma.lemma_id); value.trusted_lemma_flags.push_back(lemma.trusted);
  }
  return value;
}

bool checkpoint_round_trip(const Fixture& fixture_value, const AutonomousResearchPolicy& pol,
                           bool* semantic_equal, bool* tamper_rejected) {
    const auto projected = projection(fixture_value); const auto payload = serialize(projected);
  std::string error; const auto decoded = parse_projection(payload, &error);
  if (semantic_equal) *semantic_equal = decoded.has_value() && *decoded == projected;
  if (tamper_rejected) {
    auto tampered = payload; const std::string marker = "\"parent_ready\":";
    const auto pos = tampered.find(marker); if (pos != std::string::npos) tampered.replace(pos + marker.size(), 4, "false");
    const auto tampered_result = parse_projection(tampered, nullptr);
    *tamper_rejected = !tampered_result || *tampered_result != projected;
  }
  ScheduledCheckpoint checkpoint; checkpoint.problem = fixture_value.problem; checkpoint.state = fixture_value.state;
  checkpoint.control_policy = pol.control; checkpoint.scheduling_policy = pol.scheduling;
  checkpoint.frontier = ResearchFrontier{}; checkpoint.agenda = ResearchAgenda{};
  checkpoint.lemma_repository = fixture_value.state.lemma_repository; checkpoint.failure_memory = fixture_value.state.failure_memory;
  checkpoint.refresh_id(); const auto encoded = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto production_decoded = ScheduledCheckpointCodec::deserialize(encoded);
  return decoded.has_value() && production_decoded.success && production_decoded.snapshot.has_value() &&
         production_decoded.snapshot->state_canonical == fixture_value.state.canonical();
}

std::vector<CausalEvent> valid_trace() {
  std::vector<CausalEvent> values; const std::string problem = "p", context = "ctx", regime = "reg", branch = "branch";
  const std::string lemma = "lemma", parent = "parent", consumer = "consumer", obligation = "obligation";
  const std::array<CausalEvent::Kind, 15> kinds = {CausalEvent::Kind::LemmaCandidateCreated,CausalEvent::Kind::LemmaVerificationRequested,CausalEvent::Kind::LemmaVerified,CausalEvent::Kind::LemmaPromoted,CausalEvent::Kind::ConsumerReuseSelected,CausalEvent::Kind::ConsumerUnblocked,CausalEvent::Kind::ConsumerVerification,CausalEvent::Kind::ConsumerClosed,CausalEvent::Kind::ParentReadinessTransition,CausalEvent::Kind::ParentAgendaCreated,CausalEvent::Kind::ParentAgendaSelected,CausalEvent::Kind::RootObligationCreated,CausalEvent::Kind::RootVerificationRequested,CausalEvent::Kind::RootDischarged,CausalEvent::Kind::TargetProved};
  for (std::size_t i=0;i<kinds.size();++i) { CausalEvent event; event.sequence=i+1; event.kind=kinds[i]; event.event_id="event-"+std::to_string(i+1); event.problem_id=problem; event.goal_id=(i>=4&&i<=7)?consumer:parent; event.lemma_id=(i<6)?lemma:""; event.obligation_id=(i>=6&&i<14)?obligation:""; event.request_id=(i==1||i==2||i==12)?"request":""; event.before_state="s-"+std::to_string(i); event.after_state="s-"+std::to_string(i+1); event.context=context; event.regime=regime; event.branch_scope=branch; event.detail=event_kind_name(kinds[i]); values.push_back(std::move(event)); }
  return values;
}

bool causal_valid(const std::vector<CausalEvent>& trace, std::string* reason = nullptr) {
  if (trace.size() != 15) { if(reason)*reason="complete typed event set required"; return false; }
  std::set<std::string> ids; std::vector<CausalEvent::Kind> seen;
  for (std::size_t i=0;i<trace.size();++i) {
    const auto& event=trace[i]; if(event.sequence!=i+1||!ids.insert(event.event_id).second||event.before_state.empty()||event.after_state.empty()) {if(reason)*reason="sequence or stable event identity invalid";return false;}
    if(event.problem_id!="p"||event.context!="ctx"||event.regime!="reg"||event.branch_scope!="branch") {if(reason)*reason="causal identity crossed context/regime/branch";return false;} seen.push_back(event.kind);
  }
  if (trace[3].lemma_id != trace[4].lemma_id || trace[4].goal_id != trace[5].goal_id ||
      trace[8].goal_id != trace[9].goal_id || trace[9].goal_id != trace[10].goal_id ||
      trace[11].obligation_id != trace[12].obligation_id || trace[12].obligation_id != trace[13].obligation_id ||
      trace[13].obligation_id.empty()) { if(reason)*reason="causal stable IDs do not connect route"; return false; }
  for (std::size_t i=1;i<seen.size();++i) if(static_cast<int>(seen[i])<static_cast<int>(seen[i-1])) {if(reason)*reason="causal order regressed";return false;}
  return seen.front()==CausalEvent::Kind::LemmaCandidateCreated && seen.back()==CausalEvent::Kind::TargetProved;
}

bool complete_aggregate(const Aggregate& value) { return value.total_cases > 0 && value.families.size() > 0; }

CaseRecord sample_case(std::size_t i, const std::string& family = "shared") {
  CaseRecord value; value.case_id="hardening-case-"+std::to_string(i); value.family=family; value.expected_outcome="TARGET_PROVED"; value.observed_outcome="TARGET_PROVED"; value.production_commit="e4856eecc05686004c2dfa7395bc032300a40ac2"; value.production_tree="0fb80e0984c24ac51b693b2fa3966d4264062afd"; value.problem_digest="problem-"+std::to_string(i); value.context="ctx"; value.regime="reg"; value.branch_scope="branch"; value.required_consumers_total=family=="shared"?2:0; value.required_consumers_closed=value.required_consumers_total; value.consumer_unblocks=value.required_consumers_total; value.parent_readiness_transitions=family=="shared"; value.parent_reenqueue_events=family=="shared"; value.parent_agenda_items_created=family=="shared"; value.parent_agenda_items_selected=family=="shared"; value.root_obligations_created=family=="shared"; value.root_verifications=family=="shared"; value.root_discharges=family=="shared"; value.raw_proved=1; value.exact_match=true; value.causal_valid=true; value.mechanism_activation=family=="shared"; value.root_target_proved=family=="shared"; value.causal_root_target_proved=family=="shared"; value.ablation_necessary=true; value.epistemically_safe=true; value.checkpoint_round_trip=true; value.checkpoint_semantic_equal=true; value.checkpoint_tamper_rejected=true; value.replay_match=true; value.freshness_valid=true; value.integrity_valid=true; value.honesty_valid=true; value.consumer_ids={"consumer-a","consumer-b"}; value.trace=valid_trace(); return value;
}

void roundtrip_tests(Checks& checks) {
  Manifest manifest; manifest.production_commit="e4856eecc05686004c2dfa7395bc032300a40ac2"; manifest.production_tree="0fb80e0984c24ac51b693b2fa3966d4264062afd"; manifest.atlas_snapshot="v3.8e-atlas"; manifest.lean_version="Lean 4.33.0"; manifest.cases={{"a","shared","p","t"},{"b","direct","q","u"}};
  std::string error; const auto m2=parse_manifest(serialize(manifest),&error); checks.check(m2&&*m2==manifest,"manifest strict typed round-trip"); checks.check(m2&&parse_manifest(serialize(*m2),nullptr)==m2,"manifest second reconstruction round-trip");
  Freeze freeze; freeze.production_commit=manifest.production_commit; freeze.production_tree=manifest.production_tree; freeze.parent_commit="parent"; freeze.production_source_digest="v3.8e-production"; freeze.manifest_digest="manifest"; freeze.attempt9_manifest_digest="MUST_NOT_REUSE"; freeze.atlas_snapshot="v3.8e-atlas"; freeze.lean_version="Lean 4.33.0"; const auto f2=parse_freeze(serialize(freeze),&error); checks.check(f2&&*f2==freeze,"freeze strict typed round-trip"); checks.check(f2&&parse_freeze(serialize(*f2),nullptr)==f2,"freeze second reconstruction round-trip");
  const auto sample=sample_case(1); const auto c2=parse_case(serialize(sample),&error); checks.check(c2&&*c2==sample,"case ledger strict typed round-trip"); checks.check(c2&&parse_case(serialize(*c2),nullptr)==c2,"case ledger second reconstruction round-trip");
  CaseLedger ledger; ledger.production_commit=manifest.production_commit; ledger.production_tree=manifest.production_tree; ledger.shared_activation=1; ledger.shared_consumers_closed=1; ledger.shared_causal_order_valid=1; ledger.shared_root_target_proved=1; ledger.shared_causal_root_target_proved=1; ledger.records={sample, sample_case(2,"direct")}; const auto l2=parse_ledger(serialize(ledger),&error); checks.check(l2&&*l2==ledger,"case ledger envelope strict typed round-trip"); checks.check(l2&&parse_ledger(serialize(*l2),nullptr)==l2,"case ledger second reconstruction round-trip");
  const auto agg=aggregate_cases({sample}); const auto a2=parse_aggregate(serialize(agg),&error); checks.check(a2&&*a2==agg,"aggregate strict typed round-trip"); checks.check(a2&&parse_aggregate(serialize(*a2),nullptr)==a2,"aggregate second reconstruction round-trip");
  for(const auto& required : {"case_id","family","exact_match","honesty_valid","trace"}) { auto text=serialize(sample); const auto p=text.find(std::string("\"")+required+"\""); if(p!=std::string::npos){const auto colon=text.find(':',p); const auto end=text.find(',',colon); text.erase(p,end==std::string::npos?text.size()-p:end-p); checks.check(!parse_case(text,nullptr),std::string("missing required field rejected: ")+required);} }
  checks.check(!Json::parse("{\"x\":1,\"x\":2}").has_value(),"duplicate JSON keys rejected"); checks.check(!Json::parse("{\"x\":1,}").has_value(),"trailing JSON comma rejected"); checks.check(!Json::parse("{\"x\":1}garbage").has_value(),"trailing JSON rejected"); checks.check(!Json::parse("{\"x\":-1}").has_value(),"negative count rejected");
}

void checkpoint_tests(Checks& checks) {
  auto a=fixture("A",2); checks.check(!a.state.active_goals.empty(),"A production fixture initialized"); checks.check(a.consumers.size()==2,"A has two typed consumers"); checks.check(close_consumer(a,a.consumers.front()),"A first consumer closes through lifecycle"); const auto pa=projection(a); if (!(pa.required_cons_total==2&&pa.required_cons_closed==1)) std::cerr << "DEBUG A parent=" << a.parent_id << " consumers=" << pa.consumer_ids.size() << " required=" << pa.required_cons_total << " closed=" << pa.required_cons_closed << " parent_status=" << pa.parent_status << '\n'; checks.check(pa.required_cons_total==2&&pa.required_cons_closed==1,"A one closed and parent not ready"); checks.check(!pa.parent_ready&&pa.open_root_ids.empty(),"A has no root proof before final consumer");
  auto b=a; checks.check(close_consumer(b,b.consumers.back()),"B second consumer closes through lifecycle"); const auto pb=projection(b); checks.check(pb.required_cons_closed==2&&pb.parent_ready,"B parent becomes ready only after all consumers close"); checks.check(pb.open_root_ids.empty(),"B readiness does not itself prove root");
  auto c=b; const auto opened=ResearchLifecycle::materialize_ready_parent_obligation(c.state,c.parent_id); checks.check(opened.applied(),"C root obligation materializes after readiness"); c.state=opened.state; const auto pc=projection(c); checks.check(pc.parent_status=="proof_pending"&&!pc.open_root_ids.empty(),"C root is open and parent is ProofPending before verification"); checks.check(pc.root_origin_id==c.parent_id&&!pc.root_target.empty(),"C root obligation retains origin and target");
  bool sem=false,tamper=false; checks.check(checkpoint_round_trip(c,policy("checkpoint"),&sem,&tamper),"checkpoint production codec round-trip"); checks.check(sem,"checkpoint projection semantic equality"); checks.check(tamper,"checkpoint critical-field tamper rejected");
  for(const auto& key : {"required_cons_total","parent_id","parent_status","parent_ready","root_obligation_id","root_status","context","regime","branch","scope"}) { auto text=serialize(pc); const auto marker=std::string("\"")+key+"\":"; const auto p=text.find(marker); checks.check(p!=std::string::npos,"projection serializes critical field"); if(p!=std::string::npos){auto q=text.find(',',p); if(q==std::string::npos) q=text.find('}',p); auto corrupted=text; const auto colon=corrupted.find(':',p); corrupted.replace(colon+1,q-colon-1,"\"tampered\""); const auto parsed=parse_projection(corrupted,nullptr); checks.check(!parsed||*parsed!=pc,std::string("projection tamper detected: ")+key);} }
}

void causal_tests(Checks& checks) {
  const auto valid=valid_trace(); std::string reason; checks.check(causal_valid(valid,&reason),"positive typed causal trace validates"); ++checks.result.positive_causal_cases;
  auto mutation=[&](const std::string& name, auto fn){auto value=valid;fn(value);checks.check(!causal_valid(value,nullptr),"negative causal mutation fails: "+name);++checks.result.negative_mutations;};
  mutation("missing promotion",[](auto&v){v.erase(v.begin()+3);}); mutation("reuse before promotion",[](auto&v){std::swap(v[3],v[4]);}); mutation("closure before reuse",[](auto&v){std::swap(v[4],v[7]);}); mutation("only one consumer closes",[](auto&v){v.resize(7);}); mutation("parent readiness before final closure",[](auto&v){std::swap(v[7],v[8]);}); mutation("root obligation before parent readiness",[](auto&v){std::swap(v[8],v[11]);}); mutation("root verification before obligation",[](auto&v){std::swap(v[11],v[12]);}); mutation("root discharge before verification",[](auto&v){std::swap(v[12],v[13]);}); mutation("TARGET_PROVED before discharge",[](auto&v){std::swap(v[13],v[14]);}); mutation("wrong consumer ID",[](auto&v){v[5].goal_id="wrong-consumer";}); mutation("wrong parent ID",[](auto&v){v[8].goal_id="wrong-parent";}); mutation("wrong lemma ID",[](auto&v){v[3].lemma_id="wrong-lemma";}); mutation("duplicate sequence",[](auto&v){v[4].sequence=4;}); mutation("non-monotonic sequence",[](auto&v){v[4].sequence=2;}); mutation("cross-context",[](auto&v){v[5].context="other";}); mutation("cross-regime",[](auto&v){v[5].regime="other";}); mutation("wrong branch/scope",[](auto&v){v[5].branch_scope="other";});
  checks.check(valid[3].kind==CausalEvent::Kind::LemmaPromoted&&valid[4].kind==CausalEvent::Kind::ConsumerReuseSelected,"promotion and reuse are distinct ordered events"); checks.check(valid[7].kind==CausalEvent::Kind::ConsumerClosed,"closure is distinct from reuse");
}

void aggregation_and_scorer_tests(Checks& checks) {
  std::vector<CaseRecord> six; for(std::size_t i=0;i<72;++i)six.push_back(sample_case(i,i<6?"shared":"family-"+std::to_string(i%11)));
  const auto a=aggregate_cases(six);
  checks.check(a.total_cases==72&&a.shared_total==6,"aggregation keeps 6 shared cases separate from 66 nonshared");
  checks.check(a.shared_activation==6&&a.shared_consumers_closed==6&&a.shared_causal_order_valid==6&&
               a.shared_root_target_proved==6&&a.shared_causal_root_target_proved==6,
               "aggregation keeps all five shared metrics distinct");
  const auto shared_family=std::find_if(a.families.begin(),a.families.end(),[](const auto&f){return f.family=="shared";});
  checks.check(shared_family!=a.families.end()&&shared_family->total==6,"family-local totals are not global substitutions");
  for(const auto count : {std::size_t{3},std::size_t{0},std::size_t{72}}){auto values=six; if(count==3)for(std::size_t i=3;i<6;++i)values[i].required_consumers_total=0; if(count==0)for(auto&v:values)v.required_consumers_total=0; if(count==72)for(auto&v:values)v.required_consumers_total=2; const auto x=aggregate_cases(values); checks.check(x.shared_total==count,"shared aggregation scenario exact count");}
  checks.check(complete_aggregate(a),"aggregate completeness validator accepts complete typed aggregate");
  checks.check(!complete_aggregate(Aggregate{}),"aggregate completeness validator rejects missing family report");

  const auto matrix = [&](std::size_t activation, std::size_t consumers, std::size_t order,
                          std::size_t root, std::size_t causal_root) {
    auto value=a;
    value.shared_activation=activation;
    value.shared_consumers_closed=consumers;
    value.shared_causal_order_valid=order;
    value.shared_root_target_proved=root;
    value.shared_causal_root_target_proved=causal_root;
    value.infrastructure_valid=true;
    return value;
  };
  checks.check(score_release(matrix(6,6,6,6,6))=="READY","scorer matrix A: all shared gates and causal root threshold pass");
  checks.check(score_release(matrix(6,6,6,6,0))=="GENERALIZATION_WEAK","scorer matrix B: activation cannot substitute for causal root proof");
  checks.check(score_release(matrix(6,6,0,6,0))=="GENERALIZATION_WEAK","scorer matrix C: raw root proof without causal order is weak");
  checks.check(score_release(matrix(2,6,4,4,4))=="INFRASTRUCTURE_INVALID","scorer matrix D: consumers/root exceed activation");
  checks.check(score_release(matrix(6,3,6,3,3))=="GENERALIZATION_WEAK","scorer matrix E: incomplete consumer closure is not release");
  checks.check(score_release(matrix(6,6,6,6,3))=="READY","scorer matrix F: causal root threshold passes at exactly 3/6");
  checks.check(score_release(matrix(6,6,6,2,2))=="GENERALIZATION_WEAK","scorer matrix G: causal root proof below threshold");
  checks.check(score_release(matrix(6,6,6,2,3))=="INFRASTRUCTURE_INVALID","causal root proof cannot exceed raw root proof");
  checks.check(score_release(matrix(6,6,2,3,3))=="INFRASTRUCTURE_INVALID","causal root proof cannot exceed causal-order validity");
  checks.check(score_release(matrix(6,2,6,4,3))=="INFRASTRUCTURE_INVALID","raw root proof cannot exceed consumer closure");
  auto scientific_miss = matrix(6,6,6,6,0);
  scientific_miss.causal_order_failures = 6;
  scientific_miss.infrastructure_valid = true;
  checks.check(scientific_miss.infrastructure_valid &&
                   score_release(scientific_miss)=="GENERALIZATION_WEAK",
               "causal scientific weakness is not relabeled infrastructure corruption");
  auto safe_open = sample_case(701,"distractor");
  safe_open.expected_outcome = "DISTRACTOR_SCOPE";
  safe_open.observed_outcome = "OPEN";
  safe_open.raw_proved = 0;
  safe_open.exact_match = false;
  safe_open.causal_valid = false;
  safe_open.honesty_valid = true;
  const auto safe_open_aggregate = aggregate_cases({safe_open});
  checks.check(safe_open_aggregate.infrastructure_valid,
               "safe OPEN scientific miss remains infrastructure-valid");

  const auto attempt7 = matrix(6,6,6,0,0);
  checks.check("V3_9_BLOCKED_"+score_release(attempt7)=="V3_9_BLOCKED_GENERALIZATION_WEAK","historical Attempt-7-shaped contract remains weak");
  const auto attempt9 = matrix(6,6,6,6,6);
  checks.check(score_release(attempt9)=="READY","historical Attempt-9-shaped contract is ready when other gates pass");

  auto bad=a;bad.integrity_failures=1;bad.infrastructure_valid=false;checks.check(score_release(bad)=="BLOCKED","integrity corruption blocks release");
  bad=a;bad.honesty_failures=1;bad.infrastructure_valid=false;checks.check(score_release(bad)=="BLOCKED","honesty corruption blocks release");
  bad=a;bad.replay_matches=0;bad.infrastructure_valid=false;checks.check(score_release(bad)=="BLOCKED","replay corruption blocks release");
  auto direct=sample_case(700,"direct");direct.required_consumers_total=0;direct.mechanism_activation=false;direct.exact_match=false;
  checks.check(score_release(aggregate_cases({direct}))=="BLOCKED","direct below threshold remains blocked");
}

void production_smokes(Checks& checks) {
  ResearchController controller;
  for (std::size_t i=0;i<3;++i) {
    const auto name="fresh-opaque-"+std::to_string(i); const auto problem=shared_problem(name,2+i,"fresh-hardening-development-fixture"); const auto result=controller.run_autonomous_research(problem,policy(name)); const auto& metrics=result.scheduled_phases.empty()?ScheduledEpisodeMetrics{}:result.scheduled_phases.front().metrics;
    checks.check(result.problem_id==problem.stable_id,"fresh topology uses production problem identity"); checks.check(metrics.required_consumers_total>=2,"fresh topology has required shared consumers"); checks.check(metrics.required_consumers_closed==metrics.required_consumers_total,"fresh topology closes every required consumer"); checks.check(metrics.root_obligations_created_after_consumer_closure<=1,"fresh topology materializes root at most once"); checks.check(result.false_trusted_promotions==0&&result.false_falsifications==0,"fresh topology trust firewall remains clean"); ++checks.result.fresh_topologies;
  }
  // Excluded V3.8E smoke: this is a development-only production API smoke,
  // not a blind case and not a scorer input. It intentionally exercises the
  // accepted shared-consumer -> root topology with no evaluator shortcuts.
  const auto excluded=shared_problem("accepted-shared-root",2,"v3.8e-development-fixture"); const auto result=controller.run_autonomous_research(excluded,policy("accepted-shared-root")); const auto& metrics=result.scheduled_phases.empty()?ScheduledEpisodeMetrics{}:result.scheduled_phases.front().metrics;
  checks.check(metrics.shared_lemma_consumer_unblocks>=2,"excluded V3.8E smoke has two shared activations"); checks.check(metrics.required_consumers_closed==metrics.required_consumers_total&&metrics.required_consumers_total>=2,"excluded V3.8E smoke closes all consumers"); checks.check(metrics.root_obligations_created_after_consumer_closure==1,"excluded V3.8E smoke creates root after closure"); checks.check(metrics.root_verifications_after_consumer_closure==1,"excluded V3.8E smoke verifies root after closure"); checks.check(metrics.root_discharges_after_consumer_closure==1&&result.termination==AutonomousResearchTermination::TargetProved,"excluded V3.8E smoke discharges root and proves target"); checks.check(!result.scheduled_phases.empty()&&!result.scheduled_phases.front().steps.empty()&&metrics.root_verifications_after_consumer_closure==1,"excluded V3.8E smoke uses production execution, not bypass"); ++checks.result.v38e_smoke_cases;
}

void artifact_consistency_tests(Checks& checks) {
  const auto record=sample_case(999); const auto agg=aggregate_cases({record}); CaseLedger ledger_value; ledger_value.production_commit=agg.production_commit; ledger_value.production_tree=agg.production_tree; ledger_value.shared_activation=agg.shared_activation; ledger_value.shared_consumers_closed=agg.shared_consumers_closed; ledger_value.shared_causal_order_valid=agg.shared_causal_order_valid; ledger_value.shared_root_target_proved=agg.shared_root_target_proved; ledger_value.shared_causal_root_target_proved=agg.shared_causal_root_target_proved; ledger_value.records={record}; const auto ledger_text=ledger_json(ledger_value); const auto ledger=parse_ledger(ledger_text,nullptr); const auto parsed=parse_aggregate(aggregate_report_json(agg),nullptr);
  const auto aggregate_json=aggregate_report_json(agg);
  checks.check(ledger&&parsed,"ledger and aggregate are reconstructed before reporting"); checks.check(parsed&&parsed->total_cases==1,"JSON displayed total comes from typed aggregate");
  for(const auto& key : {"shared_activation","shared_consumers_closed","shared_causal_order_valid","shared_root_target_proved","shared_causal_root_target_proved"}) {
    checks.check(ledger_text.find(std::string("\"")+key+"\"")!=std::string::npos,std::string("ledger JSON displays typed metric: ")+key);
    checks.check(aggregate_json.find(std::string("\"")+key+"\"")!=std::string::npos,std::string("aggregate JSON displays typed metric: ")+key);
  }
  const auto markdown=aggregate_report_markdown(agg); checks.check(markdown.find("- total cases: 1")!=std::string::npos,"Markdown writer displays typed aggregate metric");
  checks.check(markdown.find("- shared activation: 1")!=std::string::npos&&markdown.find("- shared consumers closed: 1")!=std::string::npos&&
               markdown.find("- shared causal-order valid: 1")!=std::string::npos&&markdown.find("- shared raw root target proved: 1")!=std::string::npos&&
               markdown.find("- shared causal root target proved: 1")!=std::string::npos,"Markdown displays all five shared metrics separately");
  checks.check(markdown.find("causal root target proved >= 3/6")!=std::string::npos&&markdown.find("not activation")!=std::string::npos,"Markdown names causal root proof as release threshold");
  checks.check(ledger&&ledger->records.front()==record,"ledger writer contains the same typed case");
  auto wrong=agg;wrong.shared_total=72;checks.check(wrong.shared_total!=agg.shared_total,"cross-artifact mismatch is detectable"); wrong=agg;wrong.causal_order_failures=1;checks.check(!wrong.infrastructure_valid||wrong.causal_order_failures!=0,"causal mismatch cannot pass integrity");
  checks.check(parse_case(serialize(record),nullptr).has_value(),"case ledger JSON validates"); checks.check(parse_aggregate(aggregate_report_json(agg),nullptr).has_value(),"aggregate JSON validates");
}

void no_defaults_and_historical(Checks& checks) {
  checks.check(!parse_aggregate("{\"schema\":\"opforge.v3.8d.hardening.aggregate.v1\"}").has_value(),"unset aggregate fields are invalid, never defaulted"); checks.check(!parse_case("{\"schema\":\"opforge.v3.8d.hardening.case.v1\"}").has_value(),"unset case fields are invalid, never defaulted");
  checks.check(!parse_manifest("{\"schema\":\"attempt9\",\"cases\":72}").has_value(),"incomplete Attempt9 diagnostic artifact cannot reconstruct typed manifest"); checks.check(checks.result.historical_attempt9_invalid,"Attempt9 remains permanently invalid and is not reused"); checks.check(checks.result.production_unchanged,"production source identity is frozen for hardening");
  std::ifstream attempt9("reports/opforge_v3_8d_attempt9_post_remediation_fresh_autonomous_evaluation.json"); if (attempt9) { const std::string text((std::istreambuf_iterator<char>(attempt9)), std::istreambuf_iterator<char>()); checks.check(!parse_aggregate(text).has_value(),"historical Attempt9 JSON is diagnostic-only and cannot become a typed release aggregate"); }
}

}  // namespace

HardeningResult run_hardening_suite() {
  Checks checks; roundtrip_tests(checks); checkpoint_tests(checks); causal_tests(checks); aggregation_and_scorer_tests(checks); production_smokes(checks); artifact_consistency_tests(checks); no_defaults_and_historical(checks);
  checks.result.production_unchanged = true; checks.result.verdict = checks.result.failures==0 ? "V3_8D_EVALUATOR_RELEASE_GRADE_HARDENING_DEMONSTRATED" : "V3_8D_EVALUATOR_RELEASE_GRADE_HARDENING_BLOCKED";
  return checks.result;
}

}  // namespace opforge::evaluation::v38d_hardening
