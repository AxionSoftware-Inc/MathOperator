#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
using namespace opforge;
using namespace opforge::research::v3;

struct Metrics { std::size_t scenarios{0}; std::size_t assertions{0}; };
void check(Metrics& m, bool ok, const std::string& message) {
  ++m.assertions;
  if (!ok) { std::cerr << "FAIL: " << message << '\n'; std::abort(); }
}
template <typename F> void scenario(Metrics& m, F f) { ++m.scenarios; f(); }

semantic::OperatorDeclaration operation(const std::string& id) {
  semantic::OperatorDeclaration value;
  value.id = id; value.name = "opaque-" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3.8c-s-development-fixture";
  return value;
}

semantic::Judgment defined(const semantic::Context& context,
                           semantic::ExpressionPtr expression) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Definedness;
  value.context_id = context.id; value.regime = context.active_regime;
  value.relation_name = "defined"; value.operands = {std::move(expression)};
  value.status = semantic::EpistemicStatus::StructuralCandidate; value.refresh_id();
  return value;
}

semantic::Judgment equality(const semantic::Context& context,
                            std::string left, std::string right) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Equality;
  value.context_id = context.id; value.regime = context.active_regime;
  value.relation_name = "equals";
  value.operands = {
      semantic::Expression::literal(std::move(left), semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal(std::move(right), semantic::TypeRef::named("Scalar"))};
  value.status = semantic::EpistemicStatus::StructuralCandidate; value.refresh_id();
  return value;
}

ResearchProblem make_problem(std::string id, semantic::ExpressionPtr target) {
  ResearchProblem problem;
  problem.metadata.problem_id = std::move(id);
  problem.metadata.provenance = "fresh-v3.8c-s-development-only";
  problem.metadata.theory_version = "v3.8c-s-fixture-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3.8c-s-production-bootstrap-fixture";
  for (const auto* name : {"op_011", "op_023", "op_037", "op_041"})
    problem.theory.add_operator(operation(name));
  problem.theory.refresh_id();
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       "fixture", "scalar"});
  problem.context.active_regime.refresh_id(); problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = defined(problem.context, std::move(target));
  problem.question.subject = "typed autonomous bootstrap development target";
  problem.question.relation = "defined";
  problem.scope.theory_slices = {"opaque-structural-slice"};
  problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  problem.scope.bounds = {"bounded-development-only"};
  auto& budget = problem.scope.resources;
  budget.max_transitions = 512; budget.max_generated_states = 1024;
  budget.max_active_goals = 64; budget.max_proof_obligations = 128;
  budget.max_verification_requests = 128; budget.max_strategy_attempts = 128;
  budget.max_structural_budget = 512; budget.max_verification_budget = 128;
  budget.max_runtime_ms = 10000;
  problem.policy.enable_evidence_preserving_closure = true;
  problem.policy.selection_policy = "v3.8c-s-generic-autonomous-bootstrap";
  problem.relation_contracts.push_back(
      RelationContract::alias("defined", "defined", "development typed relation"));
  problem.refresh_id(); return problem;
}

AutonomousResearchPolicy make_policy(std::vector<StrategyFamily> families = {}) {
  AutonomousResearchPolicy value;
  value.scope_id = "v3.8c-s-development-autonomous-entrypoint";
  value.max_orchestration_phases = 3;
  value.control.max_research_steps = 24; value.control.max_strategy_attempts = 24;
  value.control.max_frontier_states = 64; value.control.max_backtracks = 16;
  value.control.max_conjectures_generated = 128; value.control.max_active_goals = 64;
  value.control.max_proof_obligations = 128; value.control.max_structural_budget = 512;
  value.control.max_alternatives_per_state = 8; value.control.max_state_depth = 12;
  value.control.scope_id = "v3.8c-s-control";
  value.control.strategy_policy.allowed_families = std::move(families);
  value.control.strategy_policy.max_candidates = 32;
  value.control.strategy_policy.max_structural_cost = 128;
  value.control.strategy_policy.scope_id = "v3.8c-s-strategy";
  value.control.execution_policy.max_structural_steps = 128;
  value.control.execution_policy.max_generated_conjectures = 64;
  value.control.execution_policy.max_proof_obligations = 64;
  value.scheduling.max_scheduler_iterations = 24;
  value.scheduling.max_agenda_items = 256;
  value.scheduling.max_stall_iterations = 4; value.scheduling.max_deferrals = 3;
  value.scheduling.scope_id = "v3.8c-s-scheduling";
  value.scheduling.enable_evidence_preserving_closure = true;
  value.repair.scope_id = "v3.8c-s-repair";
  value.repair.max_feedback_events = 16; value.repair.max_repair_plans = 16;
  value.repair.max_repair_attempts = 16; value.repair.max_scheduler_iterations = 24;
  return value;
}

bool has_class(const AutonomousResearchResult& result, GoalBootstrapClass wanted) {
  return std::any_of(result.bootstrap.decisions.begin(), result.bootstrap.decisions.end(),
                     [&](const auto& value) { return value.classification == wanted; });
}
bool has_action(const AutonomousResearchResult& result, const std::string& text) {
  return std::any_of(result.trace.begin(), result.trace.end(), [&](const auto& value) {
    return value.detail.find(text) != std::string::npos;
  });
}
}  // namespace

int main() {
  Metrics m; ResearchController controller;
  const auto direct_policy = make_policy();
  auto direct_problem = make_problem("v3.8c-s-direct",
                                     semantic::Expression::operator_reference("op_011"));
  const auto direct = controller.run_autonomous_research(direct_problem, direct_policy);

  scenario(m,[&]{check(m,!direct.initial_state_id.empty(),"1 initialized state");});
  scenario(m,[&]{check(m,!direct.root_goal_id.empty(),"2 root goal visible");});
  scenario(m,[&]{check(m,has_class(direct,GoalBootstrapClass::ImmediatelyVerificationReady),"3 direct class");});
  scenario(m,[&]{check(m,direct.bootstrap.obligations_created==1,"4 direct obligation");});
  scenario(m,[&]{check(m,direct.verification_requests>=1,"5 direct verification");});
  scenario(m,[&]{check(m,direct.termination==AutonomousResearchTermination::TargetProved,"6 direct proof");});
  scenario(m,[&]{check(m,direct.final_state.open_proof_obligations.empty(),"7 direct discharge");});
  scenario(m,[&]{check(m,direct.strategy_executions==0,"8 no unnecessary strategy");});
  scenario(m,[&]{check(m,direct.trace.front().event_kind=="problem_initialized","9 trace begins at problem");});
  scenario(m,[&]{check(m,direct.trace.back().event_kind=="research_terminated","10 trace terminates");});

  auto structural_problem = make_problem(
      "v3.8c-s-structural", semantic::Expression::composition(
          semantic::Expression::operator_reference("op_023"),
          semantic::Expression::operator_reference("op_011")));
  const auto structural = controller.run_autonomous_research(
      structural_problem, make_policy({StrategyFamily::DirectSynthesis}));
  scenario(m,[&]{check(m,has_class(structural,GoalBootstrapClass::StructuralResearchRequired),"11 structural class");});
  scenario(m,[&]{check(m,structural.bootstrap.frontier_entries_created>=1,"12 frontier created");});
  scenario(m,[&]{check(m,!structural.bootstrap.frontier.empty(),"13 frontier retained");});
  scenario(m,[&]{check(m,structural.strategy_executions>=1,"14 strategy execution");});
  scenario(m,[&]{check(m,has_action(structural,"direct_synthesis"),"15 existing strategy family");});
  scenario(m,[&]{check(m,!structural.final_state.generated_conjectures.empty(),"16 conjecture generated");});
  scenario(m,[&]{check(m,structural.verification_requests>=1,"17 later verification");});
  scenario(m,[&]{check(m,structural.termination==AutonomousResearchTermination::TargetProved,"18 structural proof");});
  scenario(m,[&]{check(m,structural.final_state.resources.strategy_attempts>=1,"19 attempt accounted");});
  scenario(m,[&]{check(m,structural.final_state.problem.stable_id==structural.problem_id,"20 identity preserved");});
  scenario(m,[&]{check(m,!structural.bootstrap.decisions.front().candidate_ids.empty(),
                       "21 strategy candidates recorded by bootstrap");});
  scenario(m,[&]{check(m,!structural.scheduled_phases.front().decisions.empty(),
                       "22 scheduler selected bootstrapped work");});
  scenario(m,[&]{check(m,std::any_of(structural.scheduled_phases.begin(),
                                     structural.scheduled_phases.end(),
                                     [](const auto& phase) {
                                       return phase.metrics.proof_obligation_items_created >= 1;
                                     }),
                       "23 structural obligation lifecycle-generated");});
  scenario(m,[&]{check(m,std::any_of(structural.trace.begin(),structural.trace.end(),
                                     [](const auto& event) {
                                       return !event.agenda_item_id.empty();
                                     }),
                       "24 selected agenda identity traced");});

  auto deep = semantic::Expression::composition(
      semantic::Expression::composition(
          semantic::Expression::operator_reference("op_011"),
          semantic::Expression::operator_reference("op_023")),
      semantic::Expression::operator_reference("op_037"));
  auto lemma_problem = make_problem("v3.8c-s-auxiliary", deep);
  const auto lemma = controller.run_autonomous_research(
      lemma_problem, make_policy({StrategyFamily::AuxiliaryLemma}));
  scenario(m,[&]{check(m,has_class(lemma,GoalBootstrapClass::DecompositionRequired)||
                           has_class(lemma,GoalBootstrapClass::StructuralResearchRequired),
                       "21 deep structural/decomposition class");});
  scenario(m,[&]{check(m,lemma.strategy_executions>=1,"22 auxiliary execution");});
  scenario(m,[&]{check(m,!lemma.final_state.generated_conjectures.empty(),"23 auxiliary conjecture");});
  scenario(m,[&]{check(m,!lemma.final_state.lemma_repository.records_view().empty(),"24 lemma candidate");});
  scenario(m,[&]{check(m,std::any_of(lemma.final_state.lemma_repository.records_view().begin(),lemma.final_state.lemma_repository.records_view().end(),[](const auto& x){return x.trusted;}),"25 lemma promoted");});
  scenario(m,[&]{check(m,lemma.lemma_reuse_events>=1,"26 lemma reused");});
  scenario(m,[&]{check(m,lemma.termination==AutonomousResearchTermination::TargetProved,"27 proof after lemma");});
  scenario(m,[&]{check(m,std::any_of(lemma.trace.begin(),lemma.trace.end(),[](const auto& x){return !x.lemma_ids.empty();}),"28 lemma trace identity");});

  auto integrated_problem=lemma_problem;
  integrated_problem.metadata.problem_id="v3.8c-s-full-integrated";
  const auto integrated_premise=defined(integrated_problem.context,
      semantic::Expression::literal("1",semantic::TypeRef::named("Scalar")));
  integrated_problem.knowledge.goal_dependencies.push_back(
      {*integrated_problem.question.target_judgment,integrated_premise,
       GoalDependencyKind::VerificationPremise,{}});
  integrated_problem.refresh_id();
  const auto integrated=controller.run_autonomous_research(
      integrated_problem,make_policy({StrategyFamily::AuxiliaryLemma}));
  scenario(m,[&]{check(m,integrated.strategy_executions>=1,"29 integrated structural strategy");});
  scenario(m,[&]{check(m,integrated.lemma_promotions>=1,"30 integrated lemma promotion");});
  scenario(m,[&]{check(m,integrated.lemma_reuse_events>=1,"31 integrated lemma reuse");});
  scenario(m,[&]{check(m,integrated.repair_phase.has_value(),"32 integrated repair handoff");});
  scenario(m,[&]{check(m,integrated.repairs==1,"33 integrated premise repair");});
  scenario(m,[&]{check(m,integrated.termination==AutonomousResearchTermination::TargetProved,"34 full root-to-closure proof");});

  auto repair_problem = direct_problem;
  repair_problem.metadata.problem_id = "v3.8c-s-repair-from-root";
  repair_problem.question.target_judgment = equality(repair_problem.context,"1","1");
  repair_problem.question.relation = "equals";
  const auto premise = defined(repair_problem.context,semantic::Expression::literal(
      "1",semantic::TypeRef::named("Scalar")));
  repair_problem.knowledge.goal_dependencies.push_back(
      {*repair_problem.question.target_judgment,premise,
       GoalDependencyKind::VerificationPremise,"v3.8c-s-repair"});
  repair_problem.refresh_id();
  const auto repair = controller.run_autonomous_research(repair_problem,direct_policy);
  scenario(m,[&]{check(m,repair.bootstrap.obligations_created==1,"35 repair root obligation");});
  scenario(m,[&]{check(m,repair.repair_phase.has_value(),"36 repair handoff");});
  scenario(m,[&]{check(m,repair.repair_phase->lineage.has_value(),"37 repair lineage");});
  scenario(m,[&]{check(m,repair.repair_phase->premises_established==1,"38 premise established");});
  scenario(m,[&]{check(m,repair.repair_phase->reverification_requests==1,"39 reverification");});
  scenario(m,[&]{check(m,repair.repairs==1,"40 repair count");});
  scenario(m,[&]{check(m,repair.termination==AutonomousResearchTermination::TargetProved,"41 repair proof");});
  scenario(m,[&]{check(m,has_action(repair,"missing premise"),"42 missing premise trace");});
  scenario(m,[&]{check(m,std::any_of(repair.trace.begin(),repair.trace.end(),[](const auto& x){return x.event_kind=="autonomous_verification_repair_step";}),"37 later repair step");});
  scenario(m,[&]{check(m,repair.final_state.open_proof_obligations.empty(),"38 final discharge");});
  scenario(m,[&]{check(m,std::any_of(repair.trace.begin(),repair.trace.end(),
                                     [](const auto& event) {
                                       return !event.repair_ids.empty();
                                     }),
                       "39 repair identity traced");});
  scenario(m,[&]{check(m,!repair.repair_phase->lineage->premise_evidence_id.empty() &&
                           !repair.repair_phase->lineage->final_discharge_id.empty(),
                       "40 premise proof and final discharge identities retained");});

  auto dependency_problem = direct_problem;
  dependency_problem.metadata.problem_id = "v3.8c-s-explicit-dependency";
  const auto dependency_premise = defined(dependency_problem.context,
      semantic::Expression::operator_reference("op_023"));
  dependency_problem.knowledge.goal_dependencies.push_back(
      {*dependency_problem.question.target_judgment,dependency_premise,
       GoalDependencyKind::GoalPrerequisite,"v3.8c-s-shared-branch"});
  dependency_problem.refresh_id();
  const auto dependency = controller.run_autonomous_research(dependency_problem,direct_policy);
  scenario(m,[&]{check(m,dependency.bootstrap.decisions.size()==2,"39 prerequisite goal initialized");});
  scenario(m,[&]{check(m,has_class(dependency,GoalBootstrapClass::BlockedByExplicitDependency),"40 blocked target");});
  scenario(m,[&]{check(m,dependency.bootstrap.obligations_created==2,"41 both tasks materialized");});
  scenario(m,[&]{check(m,dependency.verification_requests>=2,"42 prerequisite scheduling");});
  scenario(m,[&]{check(m,dependency.termination==AutonomousResearchTermination::TargetProved,"43 target resumed");});
  scenario(m,[&]{check(m,dependency.final_state.solved_goals.size()==2,"44 both goals proved");});

  auto decomposition_problem = make_problem(
      "v3.8c-s-decomposition",
      semantic::Expression::composition(
          semantic::Expression::composition(
              semantic::Expression::operator_reference("op_011"),
              semantic::Expression::operator_reference("op_023")),
          semantic::Expression::operator_reference("op_037")));
  const auto decomposition = controller.run_autonomous_research(
      decomposition_problem, make_policy({StrategyFamily::DecomposeTarget}));
  scenario(m,[&]{check(m,has_class(decomposition,GoalBootstrapClass::DecompositionRequired),"45 root decomposition classified");});
  scenario(m,[&]{check(m,decomposition.strategy_executions>=1,"46 decomposition strategy executed");});
  scenario(m,[&]{check(m,std::any_of(decomposition.scheduled_phases.front().steps.begin(),decomposition.scheduled_phases.front().steps.end(),[](const auto& step){return step.action.find("decompose_target")!=std::string::npos;}),"47 decomposition selected");});
  scenario(m,[&]{check(m,decomposition.final_state.solved_goals.size()+decomposition.final_state.active_goals.size()+decomposition.final_state.unresolved_goals.size()>=2,"48 typed subgoal materialized");});

  auto backtrack_problem = structural_problem;
  backtrack_problem.metadata.problem_id = "v3.8c-s-natural-backtrack";
  backtrack_problem.refresh_id();
  const auto backtrack = controller.run_autonomous_research(
      backtrack_problem,
      make_policy({StrategyFamily::AuxiliaryLemma,StrategyFamily::DirectSynthesis}));
  scenario(m,[&]{check(m,backtrack.backtracks>=1,"49 dead-end records backtrack");});
  scenario(m,[&]{check(m,!backtrack.final_state.failure_memory.records.empty(),"50 failure memory retained");});
  scenario(m,[&]{check(m,backtrack.strategy_executions>=2,"51 alternate strategy executed");});
  scenario(m,[&]{check(m,has_action(backtrack,"direct_synthesis"),"52 alternate route progressed");});
  scenario(m,[&]{check(m,backtrack.termination==AutonomousResearchTermination::TargetProved,"53 post-backtrack target proof");});

  auto shared_problem = make_problem(
      "v3.8c-s-shared-consumers",
      semantic::Expression::composition(
          semantic::Expression::composition(
              semantic::Expression::operator_reference("op_011"),
              semantic::Expression::operator_reference("op_023")),
          semantic::Expression::operator_reference("op_041")));
  const auto first_consumer = defined(shared_problem.context,
      semantic::Expression::operator_reference("op_011"));
  const auto second_consumer = defined(shared_problem.context,
      semantic::Expression::operator_reference("op_023"));
  const auto shared_premise = defined(shared_problem.context,
      semantic::Expression::operator_reference("op_037"));
  shared_problem.knowledge.goal_dependencies.push_back(
      {first_consumer,shared_premise,GoalDependencyKind::SharedLemma,{}});
  shared_problem.knowledge.goal_dependencies.push_back(
      {second_consumer,shared_premise,GoalDependencyKind::SharedLemma,{}});
  shared_problem.refresh_id();
  const auto shared = controller.run_autonomous_research(
      shared_problem,
      make_policy({StrategyFamily::DecomposeTarget,StrategyFamily::DirectSynthesis}));
  scenario(m,[&]{check(m,shared.bootstrap.state.active_goals.size()==3,"54 root and two consumers initialized");});
  scenario(m,[&]{check(m,has_class(shared,GoalBootstrapClass::DecompositionRequired),
                       "55 shared-consumer root decomposition classified");});
  scenario(m,[&]{check(m,std::any_of(shared.scheduled_phases.front().steps.begin(),
                                     shared.scheduled_phases.front().steps.end(),
                                     [](const auto& step) {
                                       return step.action.find("decompose_target") !=
                                              std::string::npos;
                                     }),
                       "56 root decomposition executed before shared closure");});
  scenario(m,[&]{check(m,has_class(shared,GoalBootstrapClass::LemmaDependencyWorkRequired),"57 shared lemma work classified");});
  scenario(m,[&]{check(m,shared.bootstrap.state.lemma_repository.records_view().size()==1,"58 one shared untrusted lemma candidate bootstrapped");});
  scenario(m,[&]{check(m,!shared.bootstrap.state.lemma_repository.records_view().front().trusted,"59 generated/declarative candidate is not pre-trusted");});
  scenario(m,[&]{check(m,shared.final_state.lemma_repository.records_view().front().trusted,"60 shared lemma promoted once");});
  scenario(m,[&]{check(m,shared.lemma_reuse_events>=2,"61 both consumers reuse shared lemma");});
  scenario(m,[&]{check(m,shared.final_state.lemma_repository.records_view().front().consumers.size()>=2,"62 both consumer edges audited");});
  scenario(m,[&]{
    const auto solved_consumer = [&](const semantic::Judgment& consumer) {
      return std::any_of(shared.final_state.solved_goals.begin(),
                         shared.final_state.solved_goals.end(), [&](const auto& goal) {
                           return goal.judgment.canonical() == consumer.canonical();
                         });
    };
    check(m, solved_consumer(first_consumer) && solved_consumer(second_consumer),
          "63 both shared-lemma consumers close after root decomposition");
  });

  auto unsupported_problem=direct_problem;
  unsupported_problem.metadata.problem_id="v3.8c-s-unsupported";
  auto unsupported_target=*unsupported_problem.question.target_judgment;
  unsupported_target.kind=semantic::JudgmentKind::Analogy;
  unsupported_target.relation_name="opaque_analogy"; unsupported_target.refresh_id();
  unsupported_problem.question.target_judgment=unsupported_target; unsupported_problem.refresh_id();
  const auto unsupported=controller.run_autonomous_research(unsupported_problem,direct_policy);
  scenario(m,[&]{check(m,unsupported.termination==AutonomousResearchTermination::UnsupportedLanguage,"61 unsupported root");});
  scenario(m,[&]{check(m,unsupported.stall_reason==AutonomousStallReason::UnsupportedLanguage,"62 unsupported reason");});
  scenario(m,[&]{check(m,unsupported.final_state.termination!=ResearchTermination::Proved,"63 no false proof");});

  auto invalid_problem=direct_problem; invalid_problem.metadata.problem_id.clear(); invalid_problem.refresh_id();
  const auto invalid=controller.run_autonomous_research(invalid_problem,direct_policy);
  scenario(m,[&]{check(m,invalid.termination==AutonomousResearchTermination::InvalidProblem,"64 invalid rejected");});

  auto no_strategy_problem=direct_problem;
  no_strategy_problem.metadata.problem_id="v3.8c-s-no-strategy";
  no_strategy_problem.question.target_judgment=defined(no_strategy_problem.context,
      semantic::Expression::addition(semantic::Expression::operator_reference("op_011"),
                                     semantic::Expression::operator_reference("op_023")));
  no_strategy_problem.refresh_id();
  const auto no_strategy=controller.run_autonomous_research(
      no_strategy_problem,make_policy({StrategyFamily::DirectSynthesis}));
  scenario(m,[&]{check(m,has_class(no_strategy,GoalBootstrapClass::Unsupported),"65 no strategy class");});
  scenario(m,[&]{check(m,no_strategy.termination!=AutonomousResearchTermination::TargetProved,"66 no strategy no proof");});
  scenario(m,[&]{check(m,no_strategy.stall_reason==AutonomousStallReason::NoSupportedStrategy,
                       "67 no-supported-strategy stall typed");});

  auto blocked_problem=direct_problem;
  blocked_problem.metadata.problem_id="v3.8c-s-blocked-dependency";
  auto unsupported_premise=defined(blocked_problem.context,
      semantic::Expression::operator_reference("op_041"));
  unsupported_premise.kind=semantic::JudgmentKind::Analogy;
  unsupported_premise.relation_name="opaque_dependency_language";
  unsupported_premise.refresh_id();
  blocked_problem.knowledge.goal_dependencies.push_back(
      {*blocked_problem.question.target_judgment,unsupported_premise,
       GoalDependencyKind::GoalPrerequisite,{}});
  blocked_problem.refresh_id();
  const auto blocked=controller.run_autonomous_research(
      blocked_problem,make_policy({StrategyFamily::ContradictionAttempt}));
  scenario(m,[&]{check(m,blocked.stall_reason==AutonomousStallReason::BlockedDependency,"67 blocked dependency stall");});
  scenario(m,[&]{check(m,blocked.termination!=AutonomousResearchTermination::TargetProved,"68 blocked target not proved");});

  auto impossible_problem=repair_problem;
  impossible_problem.metadata.problem_id="v3.8c-s-impossible-repair";
  impossible_problem.knowledge.goal_dependencies.front().prerequisite=unsupported_premise;
  impossible_problem.knowledge.goal_dependencies.front().kind=GoalDependencyKind::VerificationPremise;
  impossible_problem.refresh_id();
  const auto impossible=controller.run_autonomous_research(impossible_problem,direct_policy);
  scenario(m,[&]{check(m,impossible.termination==AutonomousResearchTermination::UnsupportedLanguage||
                           impossible.termination==AutonomousResearchTermination::Open||
                           impossible.termination==AutonomousResearchTermination::ResourceBudgetEnded,
                       "69 impossible repair remains honest");});
  scenario(m,[&]{check(m,impossible.termination!=AutonomousResearchTermination::TargetProved,"70 impossible repair no proof");});

  const auto no_new_work = controller.run_autonomous_research(
      structural_problem, make_policy({StrategyFamily::AuxiliaryLemma}));
  scenario(m,[&]{check(m,no_new_work.termination==AutonomousResearchTermination::Open,
                       "71 exhausted dead-end remains open");});
  scenario(m,[&]{check(m,no_new_work.stall_reason==AutonomousStallReason::NoNewCanonicalWork,
                       "72 no-new-canonical-work stall typed");});

  auto resource_policy=make_policy({StrategyFamily::DirectSynthesis});
  resource_policy.scheduling.max_scheduler_iterations=1;
  const auto resource=controller.run_autonomous_research(structural_problem,resource_policy);
  scenario(m,[&]{check(m,resource.termination==AutonomousResearchTermination::ResourceBudgetEnded,"73 resource termination typed");});
  scenario(m,[&]{check(m,resource.stall_reason==AutonomousStallReason::ResourceLimit,"74 resource stall reason");});

  scenario(m,[&]{check(m,std::any_of(backtrack.scheduled_phases.begin(),backtrack.scheduled_phases.end(),[](const auto& phase){return phase.metrics.exact_repeats_suppressed>=1;}),"73 exact failed strategy repeat suppressed");});
  ResearchFrontier duplicate_frontier;
  const auto duplicate_entry=structural.bootstrap.frontier.pending_entries().front();
  const bool first_push=duplicate_frontier.push(duplicate_entry);
  const bool duplicate_push=duplicate_frontier.push(duplicate_entry);
  scenario(m,[&]{check(m,first_push&&!duplicate_push,"74 duplicate frontier entry suppressed");});
  duplicate_frontier.record_duplicate(duplicate_entry.state.strategy_context_id(),false);
  scenario(m,[&]{check(m,duplicate_frontier.duplicate_states_avoided()==1,"75 duplicate state accounting");});
  duplicate_frontier.record_duplicate(duplicate_entry.state.strategy_context_id(),true);
  scenario(m,[&]{check(m,duplicate_frontier.cycles_avoided()==1,"76 cycle suppression distinct");});

  // A SharedLemma declaration is the typed scope binding for its own consumer.
  // Its local branch need not equal the problem-wide evidence-preserving scope;
  // scheduler/execute must carry that declaration scope end-to-end.
  auto declared_branch_problem=shared_problem;
  declared_branch_problem.metadata.problem_id="v3.8c-s-declared-local-branch";
  for(auto& declaration:declared_branch_problem.knowledge.goal_dependencies)
    declaration.branch_scope="declared-local-branch";
  declared_branch_problem.refresh_id();
  const auto declared_branch=controller.run_autonomous_research(declared_branch_problem,direct_policy);
  scenario(m,[&]{check(m,declared_branch.termination==AutonomousResearchTermination::TargetProved,"77 declared local branch can reuse for its own consumer");});
  scenario(m,[&]{check(m,declared_branch.lemma_reuse_events>=2,"78 declared local branch retains both consumer reuse events");});

  auto rejected_obligation=direct.bootstrap.state.open_proof_obligations.front();
  semantic::Assumption stale_assumption;
  stale_assumption.predicate="stale-context"; stale_assumption.refresh_id();
  rejected_obligation.context.assumptions.push_back(stale_assumption);
  rejected_obligation.context.refresh_id(); rejected_obligation.refresh_id();
  const auto rejected_dispatch=dispatch_proof_obligation(direct.bootstrap.state,rejected_obligation);
  scenario(m,[&]{check(m,rejected_dispatch.feedback.kind==VerificationFeedbackKind::ProofRejected,"79 proof rejection typed");});
  scenario(m,[&]{check(m,!rejected_dispatch.exact_counterexample&&!rejected_dispatch.accepted_evidence,"80 rejection is not proof/falsification");});

  auto counterexample_problem=direct_problem;
  counterexample_problem.metadata.problem_id="v3.8c-s-exact-counterexample";
  counterexample_problem.question.target_judgment=equality(counterexample_problem.context,"1","2");
  counterexample_problem.question.relation="equals"; counterexample_problem.refresh_id();
  const auto counterexample=controller.run_autonomous_research(counterexample_problem,direct_policy);
  scenario(m,[&]{check(m,counterexample.termination==AutonomousResearchTermination::TargetFalsified,"81 exact counterexample falsifies");});
  scenario(m,[&]{check(m,std::any_of(counterexample.final_state.evidence.begin(),counterexample.final_state.evidence.end(),[](const auto& feedback){return feedback.kind==VerificationFeedbackKind::CounterexampleFound;}),"82 exact counterexample evidence retained");});

  const auto payload=ScheduledCheckpointCodec::serialize(repair.checkpoint);
  const auto decoded=ScheduledCheckpointCodec::deserialize(payload);
  scenario(m,[&]{check(m,decoded.success,"51 checkpoint roundtrip");});
  auto tampered=payload; if(!tampered.empty()) tampered[tampered.size()/2]^=1;
  scenario(m,[&]{check(m,!ScheduledCheckpointCodec::deserialize(tampered).success,"52 tamper rejected");});
  std::string reason;
  scenario(m,[&]{check(m,controller.replay_autonomous_research_matches(repair_problem,direct_policy,repair,&reason),"53 replay");});
  const auto replay=controller.run_autonomous_research(repair_problem,direct_policy);
  scenario(m,[&]{check(m,replay.result_digest==repair.result_digest,"54 digest deterministic");});
  scenario(m,[&]{check(m,repair.checkpoint.state.canonical()==repair.final_state.canonical(),"55 checkpoint state");});
  scenario(m,[&]{check(m,repair.checkpoint.resources.verification_requests>=1,
                       "56 checkpoint scheduling resources retained");});
  scenario(m,[&]{check(m,repair.checkpoint.state.problem.knowledge.goal_dependencies.size()==1,
                       "57 checkpoint typed dependency retained");});

  auto wrong_context=repair_problem;
  wrong_context.knowledge.goal_dependencies.front().prerequisite.context_id="wrong-context";
  wrong_context.knowledge.goal_dependencies.front().prerequisite.refresh_id(); wrong_context.refresh_id();
  scenario(m,[&]{check(m,controller.run_autonomous_research(wrong_context,direct_policy).termination==AutonomousResearchTermination::InvalidProblem,"56 wrong context");});
  auto wrong_regime=repair_problem;
  wrong_regime.knowledge.goal_dependencies.front().prerequisite.regime.constraints.push_back(
      {semantic::ConstraintKind::Dimension,semantic::ConstraintRelation::Equals,"dimension","99"});
  wrong_regime.knowledge.goal_dependencies.front().prerequisite.regime.refresh_id();
  wrong_regime.knowledge.goal_dependencies.front().prerequisite.refresh_id(); wrong_regime.refresh_id();
  scenario(m,[&]{check(m,controller.run_autonomous_research(wrong_regime,direct_policy).termination==AutonomousResearchTermination::InvalidProblem,"57 wrong regime");});
  scenario(m,[&]{check(m,lemma.false_trusted_promotions==0&&repair.false_trusted_promotions==0,"58 false trust zero");});
  scenario(m,[&]{check(m,direct.false_falsifications==0&&structural.false_falsifications==0,"59 false falsification zero");});
  scenario(m,[&]{check(m,direct.negative_control_violations==0&&unsupported.negative_control_violations==0,"60 negative violations zero");});
  scenario(m,[&]{
    const bool phase_integrity = std::all_of(
        lemma.scheduled_phases.begin(), lemma.scheduled_phases.end(), [](const auto& phase) {
          return phase.metrics.false_trusted_promotions == 0 &&
                 phase.metrics.false_falsifications == 0 &&
                 phase.metrics.negative_control_violations == 0;
        });
    check(m, phase_integrity && lemma.false_trusted_promotions == 0 &&
                 lemma.false_falsifications == 0 &&
                 lemma.negative_control_violations == 0,
          "61 integrity counters propagated from scheduled production phases");
  });
  scenario(m,[&]{check(m,!direct.final_state.problem.policy.allow_numeric_guidance,"61 numerics zero");});
  scenario(m,[&]{check(m,!direct.final_state.problem.policy.allow_runtime_llm,"62 runtime LLM zero");});
  scenario(m,[&]{check(m,direct.canonical().find("gold")==std::string::npos&&direct.canonical().find("scorer")==std::string::npos,"63 firewall");});
  scenario(m,[&]{check(m,direct.orchestration_phases>=1&&repair.orchestration_phases>=2,"64 temporal phases");});

  std::cout<<"V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP_DEMONSTRATED "
           <<"SCENARIOS="<<m.scenarios<<" ASSERTIONS="<<m.assertions
           <<" DIRECT="<<to_string(direct.termination)
           <<" STRUCTURAL="<<to_string(structural.termination)
           <<" LEMMA="<<to_string(lemma.termination)
           <<" INTEGRATED="<<to_string(integrated.termination)
           <<" REPAIR="<<to_string(repair.termination)
           <<" DEPENDENCY="<<to_string(dependency.termination)
           <<" NO_STRATEGY_STALL="<<to_string(no_strategy.stall_reason)
           <<" NO_NEW_WORK_STALL="<<to_string(no_new_work.stall_reason)
           <<" IMPOSSIBLE_STALL="<<to_string(impossible.stall_reason)
           <<" SHARED_ROOT="<<to_string(shared.termination)
           <<" SHARED_REUSE="<<shared.lemma_reuse_events
           <<" BACKTRACKS="<<backtrack.backtracks
           <<" FALSE_TRUST="<<repair.false_trusted_promotions
           <<" FALSE_FALSIFICATION="<<repair.false_falsifications
           <<" NEGATIVE_VIOLATIONS="<<unsupported.negative_control_violations
           <<" DIGEST="<<repair.result_digest<<'\n';
}
