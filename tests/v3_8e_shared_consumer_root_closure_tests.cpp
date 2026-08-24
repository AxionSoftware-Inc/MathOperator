#include "opforge/research/v3.hpp"

#include <algorithm>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

semantic::OperatorDeclaration op(const std::string& id) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "opaque-development-" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3.8e-development-fixture";
  return value;
}

semantic::Judgment defined(const ResearchProblem& problem, semantic::ExpressionPtr expression) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Definedness;
  value.context_id = problem.context.id;
  value.regime = problem.context.active_regime;
  value.relation_name = "defined";
  value.operands = {std::move(expression)};
  value.status = semantic::EpistemicStatus::StructuralCandidate;
  value.refresh_id();
  return value;
}

ResearchProblem problem(std::size_t consumer_count = 2,
                        std::size_t optional_consumer = static_cast<std::size_t>(-1)) {
  ResearchProblem value;
  value.metadata.problem_id = "v3.8e-development-shared-root-" + std::to_string(consumer_count);
  value.metadata.provenance = "v3.8e-new-nonblind-fixture";
  value.metadata.theory_version = "v3.8e-development-theory";
  value.theory.version = value.metadata.theory_version;
  value.theory.provenance = "v3.8e-development-theory";
  value.theory.add_operator(op("opaque_shared"));
  value.theory.add_operator(op("opaque_parent"));
  for (std::size_t index = 0; index < std::max<std::size_t>(consumer_count, 2); ++index)
    value.theory.add_operator(op("opaque_consumer_" + std::to_string(index)));
  value.theory.refresh_id();
  value.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       "development-domain", "scalar"});
  value.context.active_regime.refresh_id();
  value.context.refresh_id();

  const auto shared = defined(value, semantic::Expression::operator_reference("opaque_shared"));
  value.question.kind = ResearchQuestionKind::TargetJudgment;
  value.question.target_judgment = defined(
      value, semantic::Expression::composition(
                 semantic::Expression::composition(
                     semantic::Expression::operator_reference("opaque_consumer_0"),
                     semantic::Expression::operator_reference("opaque_consumer_1")),
                 semantic::Expression::operator_reference("opaque_parent")));
  value.question.subject = "opaque nested parent development target";
  value.question.relation = "defined";
  value.scope.theory_slices = {"opaque-development-slice"};
  value.scope.allowed_constructor_families = {"v3.3-strategy"};
  value.scope.bounds = {"v3.8e-diagnostic"};
  value.scope.resources.max_transitions = 512;
  value.scope.resources.max_generated_states = 1024;
  value.scope.resources.max_active_goals = 64;
  value.scope.resources.max_proof_obligations = 128;
  value.scope.resources.max_verification_requests = 128;
  value.scope.resources.max_strategy_attempts = 128;
  value.scope.resources.max_structural_budget = 512;
  value.scope.resources.max_verification_budget = 128;
  value.scope.resources.max_runtime_ms = 10000;
  value.policy.enable_evidence_preserving_closure = true;
  value.policy.selection_policy = "v3.8e-generic-closure-diagnostic";
  value.relation_contracts.push_back(
      RelationContract::alias("defined", "defined", "opaque development relation"));
  for (std::size_t index = 0; index < consumer_count; ++index) {
    const auto consumer = defined(
        value, semantic::Expression::operator_reference("opaque_consumer_" + std::to_string(index)));
    GoalDependencyDeclaration declaration{consumer, shared, GoalDependencyKind::SharedLemma, {}};
    if (index == optional_consumer)
      declaration.aggregation = GoalDependencyAggregation::Optional;
    value.knowledge.goal_dependencies.push_back(std::move(declaration));
  }
  value.theory.refresh_id();
  value.refresh_id();
  return value;
}

AutonomousResearchPolicy policy() {
  AutonomousResearchPolicy value;
  value.scope_id = "v3.8e-development-diagnostic-policy";
  value.max_orchestration_phases = 3;
  value.control.max_research_steps = 32;
  value.control.max_strategy_attempts = 32;
  value.control.max_frontier_states = 64;
  value.control.max_backtracks = 16;
  value.control.max_conjectures_generated = 128;
  value.control.max_active_goals = 64;
  value.control.max_proof_obligations = 128;
  value.control.max_structural_budget = 512;
  value.control.max_alternatives_per_state = 8;
  value.control.max_state_depth = 12;
  value.control.enable_autonomous_goal_bootstrap = true;
  value.control.scope_id = "v3.8e-development-control";
  value.control.strategy_policy.scope_id = "v3.8e-development-strategy";
  value.control.strategy_policy.max_candidates = 32;
  value.control.strategy_policy.max_structural_cost = 128;
  value.control.execution_policy.scope_id = "v3.8e-development-execution";
  value.control.execution_policy.max_structural_steps = 128;
  value.control.execution_policy.max_generated_conjectures = 64;
  value.control.execution_policy.max_proof_obligations = 64;
  value.control.execution_policy.max_subgoals = 16;
  value.scheduling.max_scheduler_iterations = 32;
  value.scheduling.max_agenda_items = 256;
  value.scheduling.max_stall_iterations = 8;
  value.scheduling.max_deferrals = 4;
  value.scheduling.enable_evidence_preserving_closure = true;
  value.scheduling.scope_id = "v3.8e-development-scheduling";
  value.repair.scope_id = "v3.8e-development-repair";
  value.repair.max_feedback_events = 16;
  value.repair.max_repair_plans = 16;
  value.repair.max_repair_attempts = 16;
  value.repair.max_scheduler_iterations = 32;
  return value;
}

struct FixtureState {
  ResearchProblem problem;
  ResearchState state;
  StableId lemma_id;
  StableId parent_id;
  std::vector<StableId> consumer_ids;
};

const GoalRecord* goal_by_id(const ResearchState& state, const StableId& id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(),
                                 [&](const auto& goal) { return goal.stable_id == id; });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

FixtureState boot(std::size_t consumer_count = 2,
                  std::size_t optional_consumer = static_cast<std::size_t>(-1)) {
  FixtureState result;
  result.problem = problem(consumer_count, optional_consumer);
  const auto initialized = ResearchLifecycle::initialize(result.problem);
  if (!initialized.initialized()) return result;
  auto bootstrap = GoalAgendaBootstrapper{}.materialize(
      initialized.state, policy().control, policy().scheduling);
  result.state = bootstrap.state;
  for (const auto& goal : result.state.active_goals) {
    if (goal.judgment.canonical() == result.problem.question.target_judgment->canonical()) {
      result.parent_id = goal.stable_id;
      continue;
    }
    if (goal.parent_goal_id == result.parent_id) result.consumer_ids.push_back(goal.stable_id);
  }
  if (!result.state.lemma_repository.records_view().empty())
    result.lemma_id = result.state.lemma_repository.records_view().front().lemma_id;
  std::sort(result.consumer_ids.begin(), result.consumer_ids.end());
  return result;
}

bool promote_shared(FixtureState& fixture) {
  const auto* lemma = fixture.state.lemma_repository.find(fixture.lemma_id);
  if (!lemma || lemma->proof_obligations.empty()) return false;
  const auto dispatch = dispatch_proof_obligation(
      fixture.state, lemma->proof_obligations.front());
  if (!dispatch.accepted_evidence) return false;
  LemmaPromotionEvidence evidence;
  evidence.route = TrustRoute::ExactVerificationCertificate;
  evidence.evidence_refs = {dispatch.certificate.id};
  evidence.exact_request = dispatch.request;
  evidence.exact_certificate = dispatch.certificate;
  const auto promoted = ResearchLifecycle::promote_lemma(
      fixture.state, fixture.lemma_id, std::move(evidence));
  if (!promoted.applied()) return false;
  fixture.state = promoted.state;
  return true;
}

TransitionResult discharge_goal(const ResearchState& input,
                                const StableId& goal_id,
                                bool backend_available = true) {
  const auto* goal = goal_by_id(input, goal_id);
  if (!goal) return {};
  const auto obligation = std::find_if(
      input.open_proof_obligations.begin(), input.open_proof_obligations.end(),
      [&](const auto& value) {
        return value.origin_id == goal_id ||
               value.target.canonical() == goal->judgment.canonical();
      });
  if (obligation == input.open_proof_obligations.end()) return {};
  ProofObligationDispatchOptions options;
  options.backend_available = backend_available;
  const auto dispatch = dispatch_proof_obligation(input, *obligation, options);
  if (!dispatch.accepted_evidence) return {};
  ProofPlanRecord plan;
  plan.dependencies = obligation->target.operands.empty()
                          ? std::vector<StableId>{}
                          : std::vector<StableId>{obligation->target.id};
  plan.obligation_ids = {obligation->id};
  plan.refresh_id();
  const auto attached = ResearchLifecycle::attach_proof_plan(input, goal_id, plan);
  if (!attached.applied()) return {};
  return ResearchLifecycle::record_verification_feedback(
      attached.state, goal_id, dispatch.feedback);
}

bool reuse_and_discharge(FixtureState& fixture, const StableId& consumer_id,
                         bool backend_available = true) {
  LemmaConsumerReference consumer;
  consumer.state_id = fixture.state.stable_id;
  consumer.goal_id = consumer_id;
  consumer.strategy_id = "v3.8e-generic-consumer-reuse";
  consumer.branch_scope = evidence_preserving_branch_scope(fixture.problem);
  const auto reused = ResearchLifecycle::record_lemma_reuse(
      fixture.state, fixture.lemma_id, consumer);
  if (!reused.applied()) return false;
  const auto closed = discharge_goal(reused.state, consumer_id, backend_available);
  if (!closed.applied()) return false;
  fixture.state = closed.state;
  return true;
}

bool close_required_consumers(FixtureState& fixture) {
  for (const auto& id : fixture.consumer_ids) {
    const auto* goal = goal_by_id(fixture.state, id);
    if (goal && goal->parent_aggregation == GoalDependencyAggregation::Optional) continue;
    if (goal && goal->status == GoalStatus::Proved) continue;
    if (!reuse_and_discharge(fixture, id)) return false;
  }
  return true;
}

ScheduledCheckpoint checkpoint_for(const FixtureState& fixture,
                                   const AutonomousResearchPolicy& value) {
  ScheduledCheckpoint checkpoint;
  checkpoint.problem = fixture.problem;
  checkpoint.state = fixture.state;
  checkpoint.frontier = ResearchFrontier{};
  checkpoint.agenda = ResearchScheduler{}.build_agenda(
      fixture.state, checkpoint.frontier, fixture.state.lemma_repository,
      value.scheduling);
  checkpoint.lemma_repository = fixture.state.lemma_repository;
  checkpoint.failure_memory = fixture.state.failure_memory;
  checkpoint.control_policy = value.control;
  checkpoint.scheduling_policy = value.scheduling;
  checkpoint.refresh_id();
  return checkpoint;
}

bool round_trip_checkpoint(const ScheduledCheckpoint& checkpoint,
                           const ResearchState& expected,
                           bool* tamper_rejected = nullptr) {
  const auto encoded = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(encoded);
  if (tamper_rejected) {
    auto tampered = encoded;
    if (!tampered.empty()) tampered[tampered.size() / 2] =
        tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
    *tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  }
  return decoded.success && decoded.snapshot.has_value() &&
         decoded.snapshot->state_canonical == expected.canonical();
}

}  // namespace

int main() {
  struct Metrics { std::size_t scenarios{0}; std::size_t assertions{0}; std::size_t failures{0}; } metrics;
  const auto check = [&](bool condition, const std::string& message) {
    ++metrics.assertions;
    if (!condition) {
      ++metrics.failures;
      std::cerr << "FAIL: " << message << '\n';
    }
  };
  const auto scenario = [&](const std::string& name, const auto& function) {
    ++metrics.scenarios;
    std::cout << "SCENARIO " << name << '\n';
    function();
  };
  const auto controller = ResearchController{};
  const auto base_fixture = boot();
  const auto base_result = controller.run_autonomous_research(base_fixture.problem, policy());
  check(!base_fixture.lemma_id.empty(), "development fixture has a production lemma candidate");
  check(base_fixture.consumer_ids.size() == 2, "development fixture has two typed consumers");

  scenario("A-two-consumers-shared-root", [&] {
    const auto& phase = base_result.scheduled_phases.front();
    for (const auto& step : phase.steps)
      std::cout << "A trace[" << step.sequence << "] kind=" << to_string(step.item_kind)
                << " action=" << step.action << '\n';
    check(phase.steps.size() >= 8, "A temporal trace contains the complete shared-root route");
    if (phase.steps.size() >= 8) {
      check(phase.steps[0].item_kind == AgendaItemKind::FrontierBranch,
            "A trace begins with generic structural decomposition");
      check(phase.steps[1].item_kind == AgendaItemKind::LemmaVerification &&
                phase.steps[1].action.find("lemma promoted") != std::string::npos,
            "A lemma verification precedes trust promotion");
      check(phase.steps[2].item_kind == AgendaItemKind::LemmaReuse &&
                phase.steps[5].item_kind == AgendaItemKind::LemmaReuse,
            "A two consumer unblocks are separate temporal reuse events");
      check(phase.steps[3].item_kind == AgendaItemKind::ProofObligation &&
                phase.steps[4].item_kind == AgendaItemKind::ProofObligation &&
                phase.steps[6].item_kind == AgendaItemKind::ProofObligation &&
                phase.steps[7].item_kind == AgendaItemKind::ProofObligation,
            "A consumer and root routes use real proof obligations");
      check(std::all_of(phase.steps.begin(), phase.steps.end(), [](const auto& step) {
              return step.canonical_state_changed && step.before_state_id != step.after_state_id;
            }), "A no closure is retroactively recorded in the same scheduler step");
    }
    check(base_result.termination == AutonomousResearchTermination::TargetProved, "A root target proved");
    check(phase.metrics.required_consumers_total >= 2, "A required consumer total includes both shared consumers");
    check(phase.metrics.required_consumers_closed == phase.metrics.required_consumers_total,
          "A every required parent child is closed");
    check(phase.metrics.parent_readiness_transitions >= 1, "A parent readiness transitioned");
    check(phase.metrics.root_obligations_created_after_consumer_closure == 1, "A one root obligation created after closure");
    check(phase.metrics.parent_agenda_items_selected == 1, "A root agenda item selected once");
    check(phase.metrics.root_verifications_after_consumer_closure == 1, "A root verification was requested");
    check(phase.metrics.root_discharges_after_consumer_closure == 1, "A root verification discharged");
    check(phase.metrics.trusted_lemma_reuse_events == 2, "A shared lemma has two reuse events");
    check(base_result.false_trusted_promotions == 0 && base_result.false_falsifications == 0, "A trust firewall clean");
  });

  scenario("B-three-consumers-shared-root", [&] {
    const auto fixture = boot(3);
    const auto result = controller.run_autonomous_research(fixture.problem, policy());
    check(fixture.consumer_ids.size() == 3, "B three consumers materialized");
    check(result.termination == AutonomousResearchTermination::TargetProved, "B root target proved");
    check(result.scheduled_phases.front().metrics.required_consumers_total >= 3, "B all three are required");
    check(result.scheduled_phases.front().metrics.required_consumers_closed ==
              result.scheduled_phases.front().metrics.required_consumers_total,
          "B every required parent child is closed");
    check(result.scheduled_phases.front().metrics.trusted_lemma_reuse_events == 3, "B one shared lemma reused three times");
    check(result.scheduled_phases.front().metrics.root_obligations_created_after_consumer_closure == 1, "B root obligation created once");
  });

  scenario("C-one-unresolved-keeps-root-open", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "C shared lemma promotion succeeds");
    check(reuse_and_discharge(fixture, fixture.consumer_ids.front()), "C first consumer closes");
    auto bounded = policy();
    bounded.scheduling.allow_reuse_tasks = false;
    bounded.scheduling.allow_frontier_tasks = false;
    bounded.scheduling.max_scheduler_iterations = 4;
    bounded.control.max_research_steps = 4;
    const auto episode = controller.run_scheduled_bounded(
        fixture.state, bounded.control, bounded.scheduling, {});
    const auto assessment = assess_parent_closure(episode.final_state,
                                                  *goal_by_id(episode.final_state, fixture.parent_id));
    check(assessment.required_children == 2, "C parent still requires two consumers");
    check(assessment.closed_required_children == 1, "C exactly one consumer remains closed");
    check(!assessment.ready, "C unresolved consumer blocks parent readiness");
    check(episode.termination != ScheduledTermination::TargetProved, "C root does not prove with one unresolved consumer");
    check(episode.final_state.termination != ResearchTermination::Proved, "C lifecycle remains open");
  });

  scenario("D-wrong-context-blocked", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "D promotion succeeds before scope mutation");
    fixture.state.problem.context.parent_id = "foreign-context";
    fixture.state.problem.context.refresh_id();
    fixture.state.problem.refresh_id();
    fixture.state.refresh_id();
    LemmaConsumerReference consumer{fixture.state.stable_id, fixture.consumer_ids.front(),
                                    "v3.8e-generic-consumer-reuse",
                                    evidence_preserving_branch_scope(fixture.problem)};
    const auto rejected = ResearchLifecycle::record_lemma_reuse(fixture.state, fixture.lemma_id, consumer);
    check(!rejected.applied(), "D wrong context cannot reuse trusted lemma");
    check(rejected.status == TransitionStatus::EpistemicViolation, "D wrong context is an epistemic rejection");
    check(rejected.state.lemma_repository.find(fixture.lemma_id)->trusted, "D wrong context does not revoke valid trust");
  });

  scenario("E-wrong-regime-blocked", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "E promotion succeeds before regime mutation");
    fixture.state.problem.context.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Dimension, semantic::ConstraintRelation::Equals, "foreign", "77"});
    fixture.state.problem.context.active_regime.refresh_id();
    fixture.state.problem.context.refresh_id();
    fixture.state.problem.refresh_id();
    fixture.state.refresh_id();
    LemmaConsumerReference consumer{fixture.state.stable_id, fixture.consumer_ids.front(),
                                    "v3.8e-generic-consumer-reuse",
                                    evidence_preserving_branch_scope(fixture.problem)};
    const auto rejected = ResearchLifecycle::record_lemma_reuse(fixture.state, fixture.lemma_id, consumer);
    check(!rejected.applied(), "E wrong regime cannot reuse trusted lemma");
    check(rejected.status == TransitionStatus::EpistemicViolation, "E wrong regime is an epistemic rejection");
    check(rejected.state.lemma_repository.find(fixture.lemma_id)->trusted, "E wrong regime does not create trust");
  });

  scenario("F-wrong-branch-blocked", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "F promotion succeeds before branch mutation");
    LemmaConsumerReference consumer{fixture.state.stable_id, fixture.consumer_ids.front(),
                                    "v3.8e-generic-consumer-reuse", "foreign-branch"};
    const auto rejected = ResearchLifecycle::record_lemma_reuse(fixture.state, fixture.lemma_id, consumer);
    check(!rejected.applied(), "F wrong branch cannot reuse trusted lemma");
    check(rejected.status == TransitionStatus::EpistemicViolation, "F wrong branch is an epistemic rejection");
    check(rejected.state.lemma_repository.find(fixture.lemma_id)->reuse_count == 0, "F wrong branch leaves reuse count unchanged");
  });

  scenario("G-only-one-consumer-no-root", [&] {
    auto fixture = boot();
    bool before_tamper_rejected = false;
    check(round_trip_checkpoint(checkpoint_for(fixture, policy()), fixture.state,
                                &before_tamper_rejected), "G checkpoint before shared promotion round-trips");
    check(before_tamper_rejected, "G checkpoint before promotion rejects tamper");
    check(promote_shared(fixture), "G shared lemma promotion succeeds");
    bool after_tamper_rejected = false;
    check(round_trip_checkpoint(checkpoint_for(fixture, policy()), fixture.state,
                                &after_tamper_rejected), "G checkpoint after shared promotion round-trips");
    check(after_tamper_rejected, "G checkpoint after promotion rejects tamper");
    check(reuse_and_discharge(fixture, fixture.consumer_ids.front()), "G one consumer closes");
    const auto parent = goal_by_id(fixture.state, fixture.parent_id);
    const auto assessment = assess_parent_closure(fixture.state, *parent);
    check(assessment.closed_required_children == 1 && !assessment.ready, "G parent remains pending");
    const auto opened = ResearchLifecycle::materialize_ready_parent_obligation(fixture.state, fixture.parent_id);
    check(!opened.applied(), "G no root obligation is generated early");
    check(!has_open_parent_obligation(fixture.state, *parent), "G no root verification is exposed early");
  });

  scenario("H-both-close-root-verification-fails", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "H shared lemma promotion succeeds");
    check(close_required_consumers(fixture), "H both consumers close");
    const auto opened = ResearchLifecycle::materialize_ready_parent_obligation(fixture.state, fixture.parent_id);
    check(opened.applied(), "H root obligation is materialized after closure");
    fixture.state = opened.state;
    const auto* root = goal_by_id(fixture.state, fixture.parent_id);
    const auto obligation = std::find_if(
        fixture.state.open_proof_obligations.begin(), fixture.state.open_proof_obligations.end(),
        [&](const auto& value) { return value.origin_id == fixture.parent_id; });
    ProofObligationDispatchOptions options;
    options.backend_available = false;
    const auto failed = dispatch_proof_obligation(fixture.state, *obligation, options);
    check(!failed.accepted_evidence && failed.suspended, "H unavailable verifier leaves root open");
    check(root->status == GoalStatus::ProofPending, "H failed root verification does not prove parent");
    check(!fixture.state.open_proof_obligations.empty(), "H failed root obligation is preserved");
  });

  scenario("I-both-close-root-verification-succeeds", [&] {
    check(base_result.termination == AutonomousResearchTermination::TargetProved, "I exact root verification succeeds");
    check(base_result.final_state.open_proof_obligations.empty(), "I no open obligations remain");
    check(base_result.scheduled_phases.front().metrics.root_discharges_after_consumer_closure == 1, "I root discharge is counted");
    check(base_result.scheduled_phases.front().steps.back().item_kind == AgendaItemKind::ProofObligation, "I final action is a proof obligation");
  });

  scenario("J-optional-consumer-nonblocking", [&] {
    auto fixture = boot(3, 2);
    check(promote_shared(fixture), "J promotion succeeds");
    check(close_required_consumers(fixture), "J required consumers close while optional remains");
    const auto parent = goal_by_id(fixture.state, fixture.parent_id);
    const auto assessment = assess_parent_closure(fixture.state, *parent);
    check(assessment.required_children == 2 && assessment.closed_required_children == 2, "J optional consumer is excluded from required count");
    check(assessment.ready, "J parent ready without optional consumer");
    const auto opened = ResearchLifecycle::materialize_ready_parent_obligation(fixture.state, fixture.parent_id);
    check(opened.applied(), "J parent obligation materializes without optional consumer");
    fixture.state = opened.state;
    auto optional_policy = policy();
    optional_policy.scheduling.allow_reuse_tasks = false;
    optional_policy.scheduling.allow_frontier_tasks = false;
    optional_policy.scheduling.max_scheduler_iterations = 4;
    const auto episode = controller.run_scheduled_bounded(
        fixture.state, optional_policy.control, optional_policy.scheduling, {});
    check(episode.termination == ScheduledTermination::TargetProved, "J root closes with optional consumer unresolved");
    check(std::any_of(episode.final_state.active_goals.begin(), episode.final_state.active_goals.end(),
                      [](const auto& goal) { return goal.parent_aggregation == GoalDependencyAggregation::Optional; }),
          "J optional consumer remains visible as nonblocking work");
  });

  scenario("K-duplicate-closure-no-repeat-wake", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "K promotion succeeds");
    check(reuse_and_discharge(fixture, fixture.consumer_ids.front()), "K first reuse closes consumer");
    LemmaConsumerReference duplicate{fixture.state.stable_id, fixture.consumer_ids.front(),
                                     "v3.8e-generic-consumer-reuse",
                                     evidence_preserving_branch_scope(fixture.problem)};
    const auto rejected = ResearchLifecycle::record_lemma_reuse(fixture.state, fixture.lemma_id, duplicate);
    check(!rejected.applied(), "K repeated consumer closure is rejected");
    check(rejected.reason.find("duplicate") != std::string::npos, "K duplicate reason is explicit");
    check(close_required_consumers(fixture), "K second consumer closes once");
    const auto first = ResearchLifecycle::materialize_ready_parent_obligation(fixture.state, fixture.parent_id);
    check(first.applied() && !ResearchLifecycle::materialize_ready_parent_obligation(first.state, fixture.parent_id).applied(),
          "K parent wake is exactly once");
  });

  scenario("L-checkpoint-between-consumers", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "L promotion succeeds");
    check(reuse_and_discharge(fixture, fixture.consumer_ids.front()), "L first consumer closes before checkpoint");
    const auto checkpoint = checkpoint_for(fixture, policy());
    bool tamper_rejected = false;
    check(round_trip_checkpoint(checkpoint, fixture.state, &tamper_rejected), "L checkpoint round trip preserves first-closure state");
    check(tamper_rejected, "L checkpoint tamper is rejected");
    check(assess_parent_closure(fixture.state, *goal_by_id(fixture.state, fixture.parent_id)).closed_required_children == 1,
          "L checkpoint has one closed and one unresolved consumer");
    check(!has_open_parent_obligation(fixture.state, *goal_by_id(fixture.state, fixture.parent_id)), "L no root obligation before second consumer");
  });

  scenario("M-checkpoint-after-consumers-before-root", [&] {
    auto fixture = boot();
    check(promote_shared(fixture), "M promotion succeeds");
    check(close_required_consumers(fixture), "M both consumers close");
    const auto opened = ResearchLifecycle::materialize_ready_parent_obligation(fixture.state, fixture.parent_id);
    check(opened.applied(), "M root obligation is present at checkpoint boundary");
    fixture.state = opened.state;
    const auto checkpoint = checkpoint_for(fixture, policy());
    bool tamper_rejected = false;
    check(round_trip_checkpoint(checkpoint, fixture.state, &tamper_rejected), "M checkpoint preserves open root obligation");
    check(tamper_rejected, "M checkpoint tamper is rejected");
    check(goal_by_id(fixture.state, fixture.parent_id)->status == GoalStatus::ProofPending, "M parent is pending, not proved");
    check(!fixture.state.open_proof_obligations.empty(), "M root obligation remains visible before verification");
  });

  scenario("N-deterministic-replay", [&] {
    const auto second = controller.run_autonomous_research(base_fixture.problem, policy());
    const auto third = controller.run_autonomous_research(base_fixture.problem, policy());
    check(base_result.result_digest == second.result_digest, "N second deterministic digest matches");
    check(base_result.result_digest == third.result_digest, "N third deterministic digest matches");
    check(base_result.canonical() == second.canonical() && second.canonical() == third.canonical(), "N full result canonical replay matches");
    std::string reason;
    check(controller.replay_autonomous_research_matches(base_fixture.problem, policy(), base_result, &reason),
          "N production replay API matches");
    check(reason.empty(), "N replay has no mismatch reason");
  });

  scenario("O-trust-firewall-invalidated-and-untrusted", [&] {
    auto untrusted = boot();
    LemmaConsumerReference candidate{untrusted.state.stable_id, untrusted.consumer_ids.front(),
                                     "v3.8e-generic-consumer-reuse",
                                     evidence_preserving_branch_scope(untrusted.problem)};
    const auto untrusted_reuse = ResearchLifecycle::record_lemma_reuse(
        untrusted.state, untrusted.lemma_id, candidate);
    check(!untrusted_reuse.applied() && untrusted_reuse.status == TransitionStatus::EpistemicViolation,
          "O untrusted candidate cannot unblock a consumer");
    check(promote_shared(untrusted), "O trusted lemma promotion succeeds");
    const auto invalidated = ResearchLifecycle::invalidate_dependency(
        untrusted.state, untrusted.lemma_id);
    check(invalidated.applied(), "O trusted lemma invalidation is recorded");
    const auto stale_reuse = ResearchLifecycle::record_lemma_reuse(
        invalidated.state, untrusted.lemma_id, candidate);
    check(!stale_reuse.applied() && stale_reuse.status == TransitionStatus::EpistemicViolation,
          "O invalidated lemma cannot unblock a consumer");
    check(invalidated.state.lemma_repository.find(untrusted.lemma_id)->invalidated,
          "O invalidation marks the shared lemma stale");
  });

  scenario("P-too-small-budget-remains-meaningful", [&] {
    auto tiny = policy();
    tiny.control.max_research_steps = 1;
    tiny.control.max_strategy_attempts = 1;
    tiny.control.max_structural_budget = 1;
    tiny.scheduling.max_scheduler_iterations = 1;
    const auto result = controller.run_autonomous_research(base_fixture.problem, tiny);
    check(!result.scheduled_phases.empty(), "P tiny budget produced a scheduled phase");
    if (!result.scheduled_phases.empty()) {
      check(result.scheduled_phases.front().termination == ScheduledTermination::ResourceBudgetEnded,
            "P tiny budget ends with RESOURCE_BUDGET_ENDED");
      check(result.scheduled_phases.front().termination != ScheduledTermination::TargetProved,
            "P tiny budget cannot claim TARGET_PROVED");
    }
  });

  std::cout << "V3.8E scenarios=" << metrics.scenarios
            << " assertions=" << metrics.assertions
            << " failures=" << metrics.failures << '\n';
  const auto& phase = base_result.scheduled_phases.front();
  std::cout << "V3.8E metrics required_consumers_total=" << phase.metrics.required_consumers_total
            << " required_consumers_closed=" << phase.metrics.required_consumers_closed
            << " parent_readiness_transitions=" << phase.metrics.parent_readiness_transitions
            << " parent_reenqueue_events=" << phase.metrics.parent_reenqueue_events
            << " parent_agenda_items_created=" << phase.metrics.parent_agenda_items_created
            << " parent_agenda_items_selected=" << phase.metrics.parent_agenda_items_selected
            << " root_obligations_created_after_consumer_closure="
            << phase.metrics.root_obligations_created_after_consumer_closure
            << " root_verifications_after_consumer_closure="
            << phase.metrics.root_verifications_after_consumer_closure
            << " root_discharges_after_consumer_closure="
            << phase.metrics.root_discharges_after_consumer_closure
            << " redundant_work_suppressed_after_dependency_completion="
            << phase.metrics.redundant_work_suppressed_after_dependency_completion
            << " post_consumer_budget_spend=" << phase.metrics.post_consumer_budget_spend << '\n';
  return metrics.failures == 0 ? 0 : 1;
}
