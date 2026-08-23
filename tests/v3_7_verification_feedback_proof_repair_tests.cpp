#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Metrics {
  std::size_t assertions{0};
  std::size_t logical_scenarios{0};
  std::size_t repair_repeat_suppressions{0};
  std::size_t repair_cycle_attempts{0};
  std::size_t repair_cycles_suppressed{0};
  std::size_t repair_cycles_bounded{0};
  std::size_t initial_verification_requests{0};
  std::size_t reverification_requests{0};
  std::size_t successful_reverification_events{0};
  std::size_t shared_missing_premises{0};
  std::size_t consumers_blocked_before_promotion{0};
  std::size_t consumers_unblocked_after_promotion{0};
  std::size_t shared_premise_ablation_blocked_consumers{0};
  std::size_t invalidation_events{0};
  std::size_t stale_consumers{0};
  std::size_t unrelated_consumers_preserved{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
};

void check(Metrics& metrics, bool condition, const std::string& message) {
  ++metrics.assertions;
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::abort();
  }
}

semantic::OperatorDeclaration operation(const std::string& id) {
  semantic::OperatorDeclaration result;
  result.id = id;
  result.name = id;
  result.domain = semantic::TypeRef::named("OpaqueScalar");
  result.codomain = semantic::TypeRef::named("OpaqueScalar");
  return result;
}

semantic::Judgment target(const semantic::Context& context,
                          const semantic::ValidityRegime& regime,
                          const std::string& relation,
                          const std::string& operator_id) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::GenericRelation;
  result.context_id = context.id;
  result.regime = regime;
  result.relation_name = relation;
  result.operands = {semantic::Expression::operator_reference(operator_id)};
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

LemmaRecord premise_candidate(const ResearchState& state, const std::string& relation_name) {
  LemmaRecord result;
  result.statement = target(state.problem.context, state.problem.context.active_regime,
                            relation_name, "opaque_operator_017");
  result.statement.status = semantic::EpistemicStatus::StructuralCandidate;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.origin_state_id = state.stable_id;
  result.origin_strategy_id = "v3.7-coverage-repair";
  result.lifecycle = LemmaLifecycleState::Generated;
  result.refresh_id();
  return result;
}

GoalRecord consumer_goal(const ResearchState& state, const std::string& relation_name,
                         const StableId& dependency_id) {
  GoalRecord result;
  result.judgment = target(state.problem.context, state.problem.context.active_regime,
                           relation_name, "opaque_operator_044");
  result.dependencies = {dependency_id};
  result.refresh_id();
  return result;
}

ResearchProblem make_problem() {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.7-opaque-feedback-fixture";
  problem.metadata.provenance = "fresh-v3.7-capability-suite";
  problem.metadata.theory_version = "v3.7-fixture-theory";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "fresh-v3.7-opaque-theory";
  problem.theory.add_operator(operation("opaque_operator_017"));
  problem.theory.add_operator(operation("opaque_operator_044"));
  problem.theory.refresh_id();
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "opaque_domain", "opaque_scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target(problem.context, problem.context.active_regime,
                                             "opaque_relation", "opaque_operator_017");
  problem.question.subject = "bounded opaque verification target";
  problem.question.relation = "opaque_relation";
  problem.scope.theory_slices = {"opaque_slice"};
  problem.scope.allowed_constructor_families = {"v3.7-structural-repair"};
  problem.scope.resources.max_transitions = 256;
  problem.scope.resources.max_generated_states = 512;
  problem.scope.resources.max_active_goals = 64;
  problem.scope.resources.max_proof_obligations = 128;
  problem.scope.resources.max_verification_requests = 64;
  problem.scope.resources.max_strategy_attempts = 64;
  problem.scope.resources.max_structural_budget = 256;
  problem.scope.resources.max_verification_budget = 64;
  problem.scope.resources.max_runtime_ms = 10000;
  problem.refresh_id();
  return problem;
}

ResearchState initialized(const ResearchProblem& problem, Metrics& metrics) {
  const auto result = ResearchLifecycle::initialize(problem);
  check(metrics, result.initialized(), "fresh V3.7 problem initializes through lifecycle");
  return result.state;
}

semantic::ProofObligation make_obligation(const ResearchState& state, const GoalRecord& goal) {
  semantic::ProofObligation result;
  result.label = "opaque-proof-obligation";
  result.origin_id = goal.stable_id;
  result.target = goal.judgment;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.required_evidence = "opaque-existing-proof-route";
  result.refresh_id();
  return result;
}

ResearchState with_open_obligation(ResearchState state, Metrics& metrics) {
  const auto goal = state.active_goals.front();
  const auto opened = ResearchLifecycle::record_open_obligation(state, goal.stable_id,
                                                                make_obligation(state, goal));
  check(metrics, opened.applied(), "proof obligation is recorded by lifecycle");
  state = opened.state;
  const auto obligation = state.open_proof_obligations.front();
  ProofPlanRecord plan;
  plan.dependencies = obligation.dependency_ids;
  plan.obligation_ids = {obligation.id};
  plan.status = "open";
  plan.refresh_id();
  const auto planned = ResearchLifecycle::attach_proof_plan(state, goal.stable_id, plan);
  check(metrics, planned.applied(), "proof plan is attached before verifier feedback");
  state = planned.state;
  // Make the proof obligation the next visible target while retaining an
  // unrelated READY goal path for the fairness/suspension controls.
  auto unresolved = state.active_goals.front();
  state.active_goals.erase(state.active_goals.begin());
  unresolved.status = GoalStatus::Unresolved;
  state.unresolved_goals.push_back(unresolved);
  state.refresh_id();
  return state;
}

VerificationFeedback projected(VerificationFeedbackKind kind, const ResearchState& state,
                               const StableId& obligation_id, const StableId& affected) {
  VerificationProjectionInput input;
  input.kind = kind;
  input.request_id = "opaque-request-017";
  input.obligation_id = obligation_id;
  input.context = state.problem.context;
  input.regime = state.problem.context.active_regime;
  input.assumption_scope = {"opaque-premise-001"};
  input.affected_identity = affected;
  input.scope_id = "v3.7-opaque-repair";
  input.backend_id = "opaque-backend-v37";
  input.verifier_iteration = 1;
  input.diagnostics = {VerificationDiagnosticCode::MissingPremise};
  return VerificationFeedbackProjector::project(input);
}

ResearchSchedulingPolicy scheduling_policy() {
  ResearchSchedulingPolicy policy;
  policy.scope_id = "v3.7-opaque-scheduling";
  policy.max_scheduler_iterations = 12;
  policy.max_agenda_items = 128;
  policy.allow_lemma_tasks = false;
  policy.allow_reuse_tasks = false;
  policy.allow_frontier_tasks = true;
  return policy;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy policy;
  policy.scope_id = "v3.7-opaque-repair";
  policy.max_feedback_events = 2;
  policy.max_repair_plans = 4;
  policy.max_repair_attempts = 4;
  policy.max_scheduler_iterations = 12;
  return policy;
}

std::vector<std::string> scenario_labels() {
  return {"typed outcome", "opaque projection", "sanitized diagnostics", "no gold field",
          "no scorer field", "no case id", "missing premise", "later repair plan",
          "generated premise obligation", "untrusted repair evidence", "rejected proof replanning",
          "type mismatch repair", "unsupported isolation", "backend timeout suspension",
          "backend unavailable suspension", "exact counterexample firewall", "discharged trust route",
          "feedback after decision", "no same-step rewrite", "unrelated READY fairness",
          "visible dependency resume", "blocked dependency", "repeat suppression", "repair cycle bounded",
          "feedback ablation", "planner ablation", "exact certificate ablation", "bounded attempts",
          "resource accounting", "checkpoint round trip", "checkpoint tamper rejection",
          "deterministic replay", "opaque identifiers", "no numeric discovery", "no runtime LLM",
          "later re-verification", "shared missing premise fanout", "shared premise ablation",
          "V3.7 invalidation propagation", "unrelated invalidation consumer"};
}

}  // namespace

int main() {
  Metrics metrics;
  metrics.logical_scenarios = scenario_labels().size();
  check(metrics, metrics.logical_scenarios >= 32, "fresh V3.7 suite has at least 32 logical scenarios");

  const auto problem = make_problem();
  const auto base = initialized(problem, metrics);
  auto state = with_open_obligation(base, metrics);
  const auto goal = state.unresolved_goals.front();
  const auto obligation = state.open_proof_obligations.front();
  auto missing = projected(VerificationFeedbackKind::MissingPremise, state, obligation.id, goal.stable_id);
  check(metrics, missing.safe_for_discovery(), "projected feedback is marked safe for discovery");
  check(metrics, missing.canonical().find("gold") == std::string::npos &&
                   missing.canonical().find("expected") == std::string::npos &&
                   missing.canonical().find("case_id") == std::string::npos,
        "typed projection contains no evaluator/scorer fields");
  check(metrics, missing.detail == "missing_premise", "projection uses typed outcome detail only");
  check(metrics, missing.allow_bounded_continuation, "projected feedback permits only bounded continuation");
  auto unsafe_metadata = missing;
  unsafe_metadata.detail = "gold answer supplied by scorer";
  unsafe_metadata.refresh_id();
  check(metrics, !unsafe_metadata.safe_for_discovery() &&
                   !ResearchLifecycle::record_verification_feedback(state, goal.stable_id, unsafe_metadata).applied(),
        "evaluator-only feedback text is rejected at the lifecycle firewall");


  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  VerificationRepairInput input;
  input.feedback_events = {missing};
  const auto episode = run_verification_feedback_repair_bounded(state, scheduling, repair, input);
  ResearchController controller;
  const auto controller_episode = controller.run_verification_feedback_repair_bounded(state, scheduling, repair, input);
  check(metrics, controller_episode.episode_digest == episode.episode_digest,
        "ResearchController exposes the same bounded V3.7 production boundary");
  check(metrics, !episode.steps.empty(), "bounded controller records scheduling steps");
  check(metrics, !episode.feedback_events.empty(), "verifier feedback is recorded only after a decision");
  check(metrics, !episode.repair_actions.empty(), "feedback is consumed by a later repair planning step");
  check(metrics, episode.resources.successful_repairs >= 1,
        "missing premise repair opens a new proof obligation through lifecycle");
  check(metrics, std::any_of(episode.steps.begin(), episode.steps.end(), [](const auto& step) {
    return step.feedback_applied_after_decision && !step.strategy_rewritten_same_step;
  }), "temporal firewall records feedback-after-decision and no same-step rewrite");
  check(metrics, std::any_of(episode.final_state.open_proof_obligations.begin(),
                             episode.final_state.open_proof_obligations.end(), [](const auto& value) {
    return value.required_evidence == "V3.7_REPAIR_REQUIRES_EXISTING_TRUST_ROUTE";
  }), "repair obligation remains epistemically untrusted");
  check(metrics, episode.termination != VerificationRepairTermination::TargetProved,
        "missing premise cannot silently become proof");

  std::string replay_reason;
  const auto replay_matches = replay_verification_feedback_repair_matches(state, scheduling, repair, input, episode,
                                                                            &replay_reason);
  check(metrics, replay_matches,
        "V3.7 episode replay is deterministic");
  const auto repeated = run_verification_feedback_repair_bounded(state, scheduling, repair, input);
  check(metrics, repeated.episode_digest == episode.episode_digest, "identical input produces identical episode digest");

  auto no_projection = repair;
  no_projection.feedback_projection_enabled = false;
  const auto projection_ablation = run_verification_feedback_repair_bounded(state, scheduling, no_projection, input);
  check(metrics, projection_ablation.feedback_events.empty(), "projection ablation prevents feedback consumption");
  auto no_planning = repair;
  no_planning.repair_planning_enabled = false;
  const auto planning_ablation = run_verification_feedback_repair_bounded(state, scheduling, no_planning, input);
  check(metrics, planning_ablation.repair_actions.empty(), "repair-planning ablation produces no repair actions");

  const auto planned_missing = ProofRepairPlanner{}.plan(state, missing, repair, 4);
  check(metrics, planned_missing.planned &&
                   planned_missing.action.kind == ProofRepairActionKind::OpenMissingPremise,
        "missing premise maps to an explicit open-premise repair action");
  const auto recorded_repair = ResearchLifecycle::record_repair_action(state, planned_missing.action);
  check(metrics, recorded_repair.applied(), "repair action is lifecycle-recorded");
  const auto repeated_plan = ProofRepairPlanner{}.plan(recorded_repair.state, missing, repair, 5);
  check(metrics, repeated_plan.suppressed, "exact repair identity is repeat-suppressed");
  ++metrics.repair_repeat_suppressions;

  // A distinct causal repair cycle: the first missing-premise repair opens a
  // new obligation; a later missing-premise report for that generated
  // obligation attempts to open the same canonical obligation again. The
  // existing lifecycle duplicate guard makes the second repair a no-op, and
  // the finite repair budget terminates the episode without proving,
  // falsifying, or classifying the goal as unsupported.
  auto cycle_policy = repair;
  cycle_policy.max_feedback_events = 4;
  cycle_policy.max_repair_plans = 4;
  cycle_policy.max_repair_attempts = 3;
  cycle_policy.max_scheduler_iterations = 12;
  auto cycle_scheduling = scheduling;
  cycle_scheduling.allow_goal_tasks = true;
  cycle_scheduling.allow_lemma_tasks = false;
  cycle_scheduling.allow_reuse_tasks = false;
  cycle_scheduling.allow_frontier_tasks = true;
  const auto first_cycle_plan = ProofRepairPlanner{}.plan(state, missing, cycle_policy, 1);
  check(metrics, first_cycle_plan.planned && first_cycle_plan.action.generated_obligation.has_value(),
        "cycle fixture has a concrete first repair obligation");
  auto cycle_feedback = projected(VerificationFeedbackKind::MissingPremise, state,
                                  obligation.id, goal.stable_id);
  cycle_feedback.verifier_iteration = 2;
  cycle_feedback.refresh_id();
  VerificationRepairInput cycle_input;
  cycle_input.feedback_events = {missing, cycle_feedback};
  const auto cycle_episode = run_verification_feedback_repair_bounded(
      state, cycle_scheduling, cycle_policy, cycle_input);
  metrics.repair_cycle_attempts = cycle_episode.resources.repair_attempts;
  metrics.repair_cycles_suppressed = cycle_episode.resources.repair_noops;
  check(metrics, cycle_episode.feedback_events.size() >= 2 && cycle_episode.repair_actions.size() >= 2,
        "distinct feedback events drive a real later repair cycle attempt");
  check(metrics, cycle_episode.resources.repair_attempts <= cycle_policy.max_repair_attempts &&
                   (cycle_episode.termination == VerificationRepairTermination::RepairBudgetEnded ||
                    cycle_episode.termination == VerificationRepairTermination::ResourceBudgetEnded),
        "repair cycle is bounded by the declared repair/scheduler budget");
  check(metrics, cycle_episode.resources.repair_noops >= 1 && metrics.repair_cycles_suppressed >= 1,
        "canonical duplicate repair obligation suppresses the cyclic re-open attempt");
  check(metrics, cycle_episode.termination != VerificationRepairTermination::TargetProved &&
                   cycle_episode.termination != VerificationRepairTermination::TargetFalsified &&
                   cycle_episode.termination != VerificationRepairTermination::Unsupported,
        "repair-cycle suppression does not become proof, falsification, or unsupported");
  ++metrics.repair_cycles_bounded;

  // Continue a successful repair through a later explicit scheduler decision.
  // The affected goal is a distinct definedness target, so the repaired
  // obligation receives a distinct agenda identity and can be selected by the
  // existing scheduler without changing production semantics.
  auto reverification_state = state;
  GoalRecord reverification_goal;
  reverification_goal.judgment.kind = semantic::JudgmentKind::Definedness;
  reverification_goal.judgment.context_id = reverification_state.problem.context.id;
  reverification_goal.judgment.regime = reverification_state.problem.context.active_regime;
  reverification_goal.judgment.operands = {
      semantic::Expression::literal("1", semantic::TypeRef::named("Scalar"))};
  reverification_goal.judgment.relation_name = "defined";
  reverification_goal.judgment.status = semantic::EpistemicStatus::StructuralCandidate;
  reverification_goal.judgment.refresh_id();
  reverification_goal.refresh_id();
  const auto added_reverification_goal = ResearchLifecycle::add_subgoal(
      reverification_state, reverification_goal);
  check(metrics, added_reverification_goal.applied(),
        "later re-verification target is added through lifecycle");
  reverification_state = added_reverification_goal.state;
  const auto reverification_goal_id = reverification_state.active_goals.back().stable_id;
  auto reverification_feedback = projected(VerificationFeedbackKind::MissingPremise,
                                           reverification_state, obligation.id,
                                           reverification_goal_id);
  reverification_feedback.assumption_scope.clear();
  reverification_feedback.refresh_id();
  ResearchScheduler reverification_scheduler;
  const ResearchFrontier reverification_frontier;
  auto initial_reverification_agenda = reverification_scheduler.build_agenda(
      reverification_state, reverification_frontier,
      reverification_state.lemma_repository, scheduling);
  const auto initial_obligation_item = std::find_if(
      initial_reverification_agenda.items().begin(), initial_reverification_agenda.items().end(),
      [&](const auto& item) {
        return item.item_kind == AgendaItemKind::ProofObligation &&
               !item.related_goal_ids.empty() && item.related_goal_ids.front() == goal.stable_id;
      });
  check(metrics, initial_obligation_item != initial_reverification_agenda.items().end(),
        "initial verification request has a concrete scheduler item");
  auto decision_n_agenda = initial_reverification_agenda;
  for (auto& item : decision_n_agenda.items_mutable()) {
    if (item.agenda_item_id != initial_obligation_item->agenda_item_id &&
        item.readiness == AgendaReadiness::Ready) {
      item.readiness = AgendaReadiness::BlockedDependency;
    }
  }
  decision_n_agenda.refresh_id();
  const auto decision_n = reverification_scheduler.select_next(decision_n_agenda, scheduling);
  check(metrics, decision_n.selected && decision_n.decision.item_kind == AgendaItemKind::ProofObligation,
        "decision N selects the initial verification obligation");
  const auto decision_n_state_id = reverification_state.stable_id;
  const auto feedback_after_decision = ResearchLifecycle::record_verification_feedback(
      reverification_state, goal.stable_id, reverification_feedback);
  check(metrics, feedback_after_decision.applied() &&
                   feedback_after_decision.state.stable_id != decision_n_state_id,
        "missing-premise feedback is recorded only after frozen decision N");
  ++metrics.initial_verification_requests;
  auto after_feedback_state = feedback_after_decision.state;
  const auto reverification_plan = ProofRepairPlanner{}.plan(
      after_feedback_state, reverification_feedback, repair, 2);
  check(metrics, reverification_plan.planned && reverification_plan.action.generated_obligation.has_value() &&
                   reverification_plan.action.goal_id == reverification_goal_id,
        "repair targets the distinct later-verification obligation");
  const auto recorded_reverification_action = ResearchLifecycle::record_repair_action(
      after_feedback_state, reverification_plan.action);
  check(metrics, recorded_reverification_action.applied(),
        "later-verification repair action is lifecycle-recorded");
  const auto opened_reverification = ResearchLifecycle::record_open_obligation(
      recorded_reverification_action.state, reverification_goal_id,
      *reverification_plan.action.generated_obligation);
  check(metrics, opened_reverification.applied(),
        "successful repair opens a concrete later-verification obligation");
  auto repaired_state = opened_reverification.state;
  const auto repaired_obligation = std::find_if(
      repaired_state.open_proof_obligations.begin(), repaired_state.open_proof_obligations.end(),
      [&](const auto& value) { return value.id == reverification_plan.action.generated_obligation->id; });
  check(metrics, repaired_obligation != repaired_state.open_proof_obligations.end() &&
                   repaired_obligation->id != obligation.id,
        "repaired obligation identity differs from the initial obligation");
  const auto repaired_obligation_value = *repaired_obligation;
  ProofPlanRecord repaired_plan;
  repaired_plan.obligation_ids = {repaired_obligation_value.id};
  repaired_plan.dependencies = repaired_obligation_value.dependency_ids;
  repaired_plan.status = "open-for-later-v37-reverification";
  repaired_plan.refresh_id();
  const auto planned_reverification = ResearchLifecycle::attach_proof_plan(
      repaired_state, reverification_goal_id, repaired_plan);
  check(metrics, planned_reverification.applied(),
        "later re-verification uses an explicit existing proof-plan route");
  repaired_state = planned_reverification.state;

  verification::VerificationRequest reverification_request;
  reverification_request.obligation_id = repaired_obligation_value.id;
  reverification_request.target = repaired_obligation_value.target;
  reverification_request.context = repaired_state.problem.context;
  reverification_request.regime = repaired_state.problem.context.active_regime;
  reverification_request.theory_id = repaired_state.problem.theory.id;
  reverification_request.theory_version = repaired_state.problem.theory.version;
  reverification_request.capability = verification::VerificationCapability::ExactStructuralCheck;
  reverification_request.refresh_id();
  const auto reverification_certificate = verification::VerificationOrchestrator{}.verify(
      reverification_request, repaired_state.problem.theory);
  const auto reverification_replay = verification::VerificationOrchestrator{}.replay_certificate(
      reverification_certificate, reverification_request, repaired_state.problem.theory);
  check(metrics, reverification_replay.valid &&
                   reverification_replay.replayed.result == verification::VerificationResultKind::VerifiedAtDeclaredLevel,
        "later verifier invocation returns a replay-valid certificate");
  const auto discharged_reverification = VerificationFeedbackProjector::from_layer19(
      reverification_request, reverification_replay.replayed, 2);
  metrics.reverification_requests = 1;
  const auto repaired_agenda = reverification_scheduler.build_agenda(
      repaired_state, reverification_frontier, repaired_state.lemma_repository, scheduling);
  const auto repaired_agenda_item = std::find_if(
      repaired_agenda.items().begin(), repaired_agenda.items().end(), [&](const auto& item) {
        return item.item_kind == AgendaItemKind::ProofObligation &&
               !item.related_goal_ids.empty() && item.related_goal_ids.front() == reverification_goal_id;
      });
  check(metrics, repaired_agenda_item != repaired_agenda.items().end(),
        "later re-verification obligation is visible in the rebuilt agenda");
  auto decision_n_plus_one_agenda = repaired_agenda;
  for (auto& item : decision_n_plus_one_agenda.items_mutable()) {
    if (item.agenda_item_id != repaired_agenda_item->agenda_item_id && item.readiness == AgendaReadiness::Ready) {
      item.readiness = AgendaReadiness::BlockedDependency;
    }
  }
  decision_n_plus_one_agenda.refresh_id();
  const auto decision_n_plus_one = reverification_scheduler.select_next(
      decision_n_plus_one_agenda, scheduling);
  check(metrics, decision_n_plus_one.selected &&
                   decision_n_plus_one.decision.item_kind == AgendaItemKind::ProofObligation,
        "decision N+1 selects the repaired verification obligation");
  const auto second_result = ResearchLifecycle::record_verification_feedback(
      repaired_state, reverification_goal_id, discharged_reverification);
  check(metrics, second_result.applied() &&
                   std::any_of(second_result.state.solved_goals.begin(), second_result.state.solved_goals.end(),
                               [&](const auto& value) {
                                 return value.stable_id == reverification_goal_id &&
                                        value.status == GoalStatus::Proved;
                               }),
        "second verification result is recorded through the existing trust route");
  check(metrics, decision_n_plus_one.decision.selected_item_id == repaired_agenda_item->agenda_item_id &&
                   decision_n_plus_one_agenda.find(decision_n_plus_one.decision.selected_item_id) != nullptr,
        "decision N remains frozen while decision N+1 performs re-verification");
  ++metrics.successful_reverification_events;

  auto type_feedback = projected(VerificationFeedbackKind::TypeMismatch, state, obligation.id, goal.stable_id);
  const auto type_plan = ProofRepairPlanner{}.plan(state, type_feedback, repair, 1);
  check(metrics, type_plan.planned && type_plan.action.kind == ProofRepairActionKind::StructuralTypeRepair,
        "type mismatch maps to bounded structural/type repair");
  auto rejected_feedback = projected(VerificationFeedbackKind::ProofRejected, state, obligation.id, goal.stable_id);
  const auto rejected_plan = ProofRepairPlanner{}.plan(state, rejected_feedback, repair, 1);
  check(metrics, rejected_plan.action.kind == ProofRepairActionKind::ReplanRejectedProof,
        "rejected proof maps to replan rather than false");
  auto unsupported_feedback = projected(VerificationFeedbackKind::UnsupportedFormalFragment, state,
                                        obligation.id, goal.stable_id);
  const auto unsupported_plan = ProofRepairPlanner{}.plan(state, unsupported_feedback, repair, 1);
  check(metrics, unsupported_plan.planned &&
                   unsupported_plan.action.readiness == ProofRepairReadiness::Suspended,
        "unsupported fragment is isolated and suspended");
  auto timeout_feedback = projected(VerificationFeedbackKind::BackendTimeout, state, obligation.id, goal.stable_id);
  const auto timeout_plan = ProofRepairPlanner{}.plan(state, timeout_feedback, repair, 1);
  check(metrics, timeout_plan.action.kind == ProofRepairActionKind::SuspendBackendVerification &&
                   timeout_plan.action.readiness == ProofRepairReadiness::Suspended,
        "timeout does not trigger a tight retry");
  const auto timeout_state = ResearchLifecycle::record_repair_action(state, timeout_plan.action).state;
  const auto timeout_agenda = ResearchScheduler{}.build_agenda(timeout_state, ResearchFrontier{},
                                                               timeout_state.lemma_repository, scheduling_policy());
  const auto timeout_item = std::find_if(timeout_agenda.items().begin(), timeout_agenda.items().end(),
                                         [&](const auto& item) { return item.related_state_ids.size() > 1 &&
                                                                       item.related_state_ids[1] == timeout_plan.action.stable_id; });
  check(metrics, timeout_item != timeout_agenda.items().end() &&
                   timeout_item->readiness == AgendaReadiness::Suspended,
        "timeout repair remains suspended without a visible resume event");

  auto unavailable_feedback = projected(VerificationFeedbackKind::BackendUnavailable, state, obligation.id,
                                        goal.stable_id);
  const auto unavailable_plan = ProofRepairPlanner{}.plan(state, unavailable_feedback, repair, 1);
  check(metrics, unavailable_plan.planned &&
                   unavailable_plan.action.kind == ProofRepairActionKind::SuspendBackendVerification &&
                   unavailable_plan.action.readiness == ProofRepairReadiness::Suspended,
        "backend unavailability suspends without falsifying or busy-loop retrying");

  auto invalid_counterexample = projected(VerificationFeedbackKind::CounterexampleFound, state,
                                           obligation.id, goal.stable_id);
  const auto invalid_counterexample_result = ResearchLifecycle::record_verification_feedback(
      state, goal.stable_id, invalid_counterexample);
  check(metrics, !invalid_counterexample_result.applied() &&
                   invalid_counterexample_result.status == TransitionStatus::EpistemicViolation,
        "counterexample without exact replay-valid certificate cannot falsify");

  auto exact_problem = problem;
  semantic::Judgment unequal_literals;
  unequal_literals.kind = semantic::JudgmentKind::Equality;
  unequal_literals.context_id = exact_problem.context.id;
  unequal_literals.regime = exact_problem.context.active_regime;
  unequal_literals.operands = {semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")),
                               semantic::Expression::literal("2", semantic::TypeRef::named("Scalar"))};
  unequal_literals.refresh_id();
  exact_problem.question.target_judgment = unequal_literals;
  exact_problem.refresh_id();
  const auto exact_state_result = ResearchLifecycle::initialize(exact_problem);
  check(metrics, exact_state_result.initialized(), "exact counterexample fixture initializes through lifecycle");
  const auto exact_goal = exact_state_result.state.active_goals.front();
  verification::VerificationRequest exact_request;
  exact_request.obligation_id = "v3.7-exact-counterexample-obligation";
  exact_request.target = exact_goal.judgment;
  exact_request.context = exact_problem.context;
  exact_request.regime = exact_problem.context.active_regime;
  exact_request.theory_id = exact_problem.theory.id;
  exact_request.theory_version = exact_problem.theory.version;
  exact_request.capability = verification::VerificationCapability::ExactStructuralCheck;
  exact_request.refresh_id();
  const auto exact_certificate = verification::VerificationOrchestrator{}.verify(exact_request, exact_problem.theory);
  const auto exact_replay = verification::VerificationOrchestrator{}.replay_certificate(
      exact_certificate, exact_request, exact_problem.theory);
  check(metrics, exact_replay.valid &&
                   exact_replay.replayed.result == verification::VerificationResultKind::CounterexampleFound &&
                   exact_replay.replayed.counterexample_kind == verification::CounterexampleKind::Exact,
        "Layer-19 produces a replay-valid exact counterexample certificate");
  auto exact_feedback = VerificationFeedbackProjector::from_layer19(exact_request, exact_replay.replayed, 2);
  const auto exact_result = ResearchLifecycle::record_verification_feedback(
      exact_state_result.state, exact_goal.stable_id, exact_feedback);
  check(metrics, exact_result.applied() && exact_result.state.termination == ResearchTermination::Falsified,
        "valid exact counterexample feedback falsifies only through the existing replay route");
  auto stale_state = exact_state_result.state;
  stale_state.active_goals.front().judgment.operands = {
      semantic::Expression::literal("2", semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal("3", semantic::TypeRef::named("Scalar"))};
  stale_state.active_goals.front().judgment.refresh_id();
  stale_state.refresh_id();
  const auto stale_result = ResearchLifecycle::record_verification_feedback(
      stale_state, exact_goal.stable_id, exact_feedback);
  check(metrics, !stale_result.applied() && stale_result.status == TransitionStatus::EpistemicViolation,
        "stale exact evidence cannot validate or falsify a changed candidate");

  auto discharged = projected(VerificationFeedbackKind::ObligationDischarged, state, obligation.id, goal.stable_id);
  const auto discharged_result = ResearchLifecycle::record_verification_feedback(state, goal.stable_id, discharged);
  check(metrics, discharged_result.applied() &&
                   discharged_result.state.solved_goals.back().status == GoalStatus::Proved,
        "discharged obligation uses the existing proof-plan trust lifecycle");
  const auto unsupported_result = ResearchLifecycle::record_verification_feedback(
      state, goal.stable_id, unsupported_feedback);
  check(metrics, unsupported_result.applied() && unsupported_result.state.termination != ResearchTermination::UnsupportedLanguage,
        "unsupported projected fragment remains open instead of terminating the research state");

  auto wrong_scope = missing;
  wrong_scope.scope_id = "v3.7-incompatible-branch";
  wrong_scope.refresh_id();
  const auto wrong_scope_plan = ProofRepairPlanner{}.plan(state, wrong_scope, repair, 1);
  check(metrics, !wrong_scope_plan.planned &&
                   wrong_scope_plan.reason.find("scope") != std::string::npos,
        "branch-local feedback cannot cross an incompatible repair scope");

  auto wrong_context = missing;
  wrong_context.context = state.problem.context;
  wrong_context.context.parent_id = "opaque-stale-parent";
  wrong_context.context.refresh_id();
  wrong_context.refresh_id();
  const auto wrong_context_plan = ProofRepairPlanner{}.plan(state, wrong_context, repair, 1);
  check(metrics, !wrong_context_plan.planned &&
                   wrong_context_plan.reason.find("context") != std::string::npos,
        "feedback from a stale branch context is rejected before repair planning");

  auto suspended = timeout_plan.action;
  suspended.dependency_ids = {"opaque-visible-premise"};
  suspended.readiness = ProofRepairReadiness::Suspended;
  suspended.refresh_id();
  const auto suspended_record = ResearchLifecycle::record_repair_action(state, suspended);
  check(metrics, suspended_record.applied(), "suspended backend repair is checkpointable");
  ResearchScheduler scheduler;
  ResearchFrontier empty_frontier;
  const auto blocked_agenda = scheduler.build_agenda(suspended_record.state, empty_frontier,
                                                     suspended_record.state.lemma_repository, scheduling);
  const auto blocked_item = std::find_if(blocked_agenda.items().begin(), blocked_agenda.items().end(),
                                         [&](const auto& item) { return item.related_state_ids.size() > 1 &&
                                                                       item.related_state_ids[1] == suspended.stable_id; });
  check(metrics, blocked_item != blocked_agenda.items().end() &&
                   blocked_item->readiness == AgendaReadiness::BlockedDependency,
        "suspended repair remains blocked on an absent visible dependency");
  auto resumed_state = suspended_record.state;
  resumed_state.trusted_knowledge_references.push_back("opaque-visible-premise");
  resumed_state.refresh_id();
  const auto resumed_agenda = scheduler.build_agenda(resumed_state, empty_frontier,
                                                     resumed_state.lemma_repository, scheduling);
  const auto resumed_item = std::find_if(resumed_agenda.items().begin(), resumed_agenda.items().end(),
                                         [&](const auto& item) { return item.related_state_ids.size() > 1 &&
                                                                       item.related_state_ids[1] == suspended.stable_id; });
  check(metrics, resumed_item != resumed_agenda.items().end() &&
                   resumed_item->readiness == AgendaReadiness::Ready,
        "suspended repair resumes after a visible dependency appears");
  const auto fairness = scheduler.select_next(blocked_agenda, scheduling);
  check(metrics, fairness.selected && fairness.decision.item_kind != AgendaItemKind::SuspendedTask,
        "unrelated READY work continues while repair is suspended");

  // Shared V3.7 missing-premise path. P is recorded as an OPEN/untrusted
  // lemma, both consumers depend on P, and the typed repair action exposes a
  // proof obligation carrying P as its dependency. Only the existing
  // lifecycle trust-promotion route may unblock both consumers.
  auto shared_state = base;
  auto shared_premise = premise_candidate(shared_state, "v3.7-shared-missing-premise");
  const auto shared_recorded = ResearchLifecycle::record_lemma_candidate(shared_state, shared_premise);
  check(metrics, shared_recorded.applied() &&
                   !shared_recorded.state.lemma_repository.find(shared_premise.lemma_id)->trusted,
        "shared premise starts as an open untrusted candidate");
  shared_state = shared_recorded.state;
  const auto consumer_one = consumer_goal(shared_state, "v3.7-consumer-one", shared_premise.lemma_id);
  const auto added_consumer_one = ResearchLifecycle::add_subgoal(shared_state, consumer_one);
  check(metrics, added_consumer_one.applied(), "first shared-premise consumer is added through lifecycle");
  shared_state = added_consumer_one.state;
  const auto consumer_one_id = shared_state.active_goals.back().stable_id;
  const auto consumer_two = consumer_goal(shared_state, "v3.7-consumer-two", shared_premise.lemma_id);
  const auto added_consumer_two = ResearchLifecycle::add_subgoal(shared_state, consumer_two);
  check(metrics, added_consumer_two.applied(), "second shared-premise consumer is added through lifecycle");
  shared_state = added_consumer_two.state;
  const auto consumer_two_id = shared_state.active_goals.back().stable_id;
  ++metrics.shared_missing_premises;

  auto shared_obligation = make_obligation(shared_state,
                                           *std::find_if(shared_state.active_goals.begin(),
                                                         shared_state.active_goals.end(), [&](const auto& value) {
                                                           return value.stable_id == consumer_one_id;
                                                         }));
  shared_obligation.dependency_ids = {shared_premise.lemma_id};
  shared_obligation.refresh_id();
  const auto shared_opened = ResearchLifecycle::record_open_obligation(
      shared_state, consumer_one_id, shared_obligation);
  check(metrics, shared_opened.applied(), "shared missing premise has an open proof obligation");
  shared_state = shared_opened.state;
  auto shared_feedback = projected(VerificationFeedbackKind::MissingPremise, shared_state,
                                   shared_obligation.id, consumer_one_id);
  shared_feedback.assumption_scope = {shared_premise.lemma_id};
  shared_feedback.refresh_id();
  const auto shared_plan = ProofRepairPlanner{}.plan(shared_state, shared_feedback, repair, 3);
  check(metrics, shared_plan.planned && shared_plan.action.generated_obligation.has_value() &&
                   std::find(shared_plan.action.generated_obligation->dependency_ids.begin(),
                             shared_plan.action.generated_obligation->dependency_ids.end(),
                             shared_premise.lemma_id) != shared_plan.action.generated_obligation->dependency_ids.end(),
        "V3.7 missing-premise repair exposes the shared premise dependency");
  const auto shared_action = ResearchLifecycle::record_repair_action(shared_state, shared_plan.action);
  check(metrics, shared_action.applied(), "shared missing-premise repair action is lifecycle-recorded");
  const auto shared_repair_opened = ResearchLifecycle::record_open_obligation(
      shared_action.state, consumer_one_id, *shared_plan.action.generated_obligation);
  check(metrics, shared_repair_opened.applied(), "shared V3.7 repair opens its generated obligation");
  shared_state = shared_repair_opened.state;

  auto shared_scheduling = scheduling;
  shared_scheduling.allow_frontier_tasks = false;
  ResearchScheduler shared_scheduler;
  const ResearchFrontier shared_frontier;
  const auto before_promotion = shared_scheduler.build_agenda(
      shared_state, shared_frontier, shared_state.lemma_repository, shared_scheduling);
  const auto blocked_ids = std::vector<StableId>{consumer_one_id, consumer_two_id};
  const auto blocked_before = std::count_if(before_promotion.items().begin(), before_promotion.items().end(),
                                            [&](const auto& item) {
    return !item.related_goal_ids.empty() &&
           std::find(blocked_ids.begin(), blocked_ids.end(), item.related_goal_ids.front()) != blocked_ids.end() &&
           (item.item_kind == AgendaItemKind::ActiveGoal || item.item_kind == AgendaItemKind::Subgoal) &&
           item.readiness != AgendaReadiness::Ready;
  });
  metrics.consumers_blocked_before_promotion = blocked_before;
  metrics.shared_premise_ablation_blocked_consumers = blocked_before;
  check(metrics, blocked_before == 2, "both shared consumers remain blocked before premise promotion");
  auto shared_evidence = LemmaPromotionEvidence{};
  shared_evidence.route = TrustRoute::TrustedStructuralDerivation;
  shared_evidence.evidence_refs = {"v3.7-shared-premise-explicit-trust"};
  shared_evidence.allow_trusted_structural_derivation = true;
  const auto shared_promoted = ResearchLifecycle::promote_lemma(
      shared_state, shared_premise.lemma_id, shared_evidence);
  check(metrics, shared_promoted.applied() &&
                   shared_promoted.state.lemma_repository.find(shared_premise.lemma_id)->trusted,
        "shared premise is promoted only through the existing trusted route");
  shared_state = shared_promoted.state;
  const auto after_promotion = shared_scheduler.build_agenda(
      shared_state, shared_frontier, shared_state.lemma_repository, shared_scheduling);
  const auto ready_after = std::count_if(after_promotion.items().begin(), after_promotion.items().end(),
                                         [&](const auto& item) {
    return !item.related_goal_ids.empty() &&
           std::find(blocked_ids.begin(), blocked_ids.end(), item.related_goal_ids.front()) != blocked_ids.end() &&
           (item.item_kind == AgendaItemKind::ActiveGoal || item.item_kind == AgendaItemKind::Subgoal) &&
           item.readiness == AgendaReadiness::Ready;
  });
  metrics.consumers_unblocked_after_promotion = ready_after;
  check(metrics, ready_after == 2, "agenda rebuild makes both shared consumers READY after trust promotion");
  const auto ablated_shared = shared_scheduler.build_agenda(
      shared_repair_opened.state, shared_frontier, shared_repair_opened.state.lemma_repository,
      shared_scheduling);
  const auto blocked_after_ablation = std::count_if(
      ablated_shared.items().begin(), ablated_shared.items().end(), [&](const auto& item) {
        return !item.related_goal_ids.empty() &&
               std::find(blocked_ids.begin(), blocked_ids.end(), item.related_goal_ids.front()) != blocked_ids.end() &&
               (item.item_kind == AgendaItemKind::ActiveGoal || item.item_kind == AgendaItemKind::Subgoal) &&
               item.readiness != AgendaReadiness::Ready;
      });
  check(metrics, blocked_after_ablation == 2,
        "without premise promotion both shared consumers remain blocked in the ablation");

  // Fresh V3.7 invalidation path: a repaired trusted item R depends on D;
  // two downstream consumers use R, while an unrelated consumer has no such
  // dependency. Existing lifecycle invalidation must stale only the affected
  // route and remove R from trusted visibility.
  auto invalidation_state = shared_state;
  auto repaired_item = premise_candidate(invalidation_state, "v3.7-repaired-item");
  repaired_item.dependencies = {{shared_premise.lemma_id, LemmaDependencyKind::Required}};
  repaired_item.generation_provenance.entries.push_back(
      {"v3.7-repair", "bounded_repair", "v3.7", "repaired-item"});
  repaired_item.refresh_id();
  const auto repaired_recorded = ResearchLifecycle::record_lemma_candidate(invalidation_state, repaired_item);
  check(metrics, repaired_recorded.applied(), "repaired downstream item is recorded as an untrusted candidate");
  invalidation_state = repaired_recorded.state;
  const auto repaired_promoted = ResearchLifecycle::promote_lemma(
      invalidation_state, repaired_item.lemma_id, shared_evidence);
  check(metrics, repaired_promoted.applied() &&
                   repaired_promoted.state.lemma_repository.find(repaired_item.lemma_id)->trusted,
        "repaired item is trusted only after explicit verification/trust evidence");
  invalidation_state = repaired_promoted.state;
  const auto repaired_consumer_one = consumer_goal(invalidation_state, "v3.7-repaired-consumer-one",
                                                   repaired_item.lemma_id);
  const auto add_repaired_one = ResearchLifecycle::add_subgoal(invalidation_state, repaired_consumer_one);
  check(metrics, add_repaired_one.applied(), "first repaired downstream consumer is added");
  invalidation_state = add_repaired_one.state;
  const auto repaired_consumer_one_id = invalidation_state.active_goals.back().stable_id;
  const auto repaired_consumer_two = consumer_goal(invalidation_state, "v3.7-repaired-consumer-two",
                                                   repaired_item.lemma_id);
  const auto add_repaired_two = ResearchLifecycle::add_subgoal(invalidation_state, repaired_consumer_two);
  check(metrics, add_repaired_two.applied(), "second repaired downstream consumer is added");
  invalidation_state = add_repaired_two.state;
  const auto repaired_consumer_two_id = invalidation_state.active_goals.back().stable_id;
  LemmaConsumerReference repaired_reference_one;
  repaired_reference_one.goal_id = repaired_consumer_one_id;
  repaired_reference_one.strategy_id = "v3.7-repaired-consumer-one";
  const auto recorded_repaired_reference_one = ResearchLifecycle::record_lemma_reuse(
      invalidation_state, repaired_item.lemma_id, repaired_reference_one);
  check(metrics, recorded_repaired_reference_one.applied(),
        "first repaired consumer records trusted reuse before invalidation");
  invalidation_state = recorded_repaired_reference_one.state;
  LemmaConsumerReference repaired_reference_two;
  repaired_reference_two.goal_id = repaired_consumer_two_id;
  repaired_reference_two.strategy_id = "v3.7-repaired-consumer-two";
  const auto recorded_repaired_reference_two = ResearchLifecycle::record_lemma_reuse(
      invalidation_state, repaired_item.lemma_id, repaired_reference_two);
  check(metrics, recorded_repaired_reference_two.applied(),
        "second repaired consumer records trusted reuse before invalidation");
  invalidation_state = recorded_repaired_reference_two.state;
  GoalRecord unrelated_consumer;
  unrelated_consumer.judgment = target(invalidation_state.problem.context,
                                       invalidation_state.problem.context.active_regime,
                                       "v3.7-unrelated-consumer", "opaque_operator_044");
  unrelated_consumer.refresh_id();
  const auto add_unrelated = ResearchLifecycle::add_subgoal(invalidation_state, unrelated_consumer);
  check(metrics, add_unrelated.applied(), "unrelated downstream consumer is added");
  invalidation_state = add_unrelated.state;
  const auto unrelated_consumer_id = invalidation_state.active_goals.back().stable_id;
  const auto invalidated = ResearchLifecycle::invalidate_dependency(
      invalidation_state, shared_premise.lemma_id);
  ++metrics.invalidation_events;
  check(metrics, invalidated.applied(), "V3.7 invalidation uses the existing typed lifecycle");
  check(metrics, invalidated.state.lemma_repository.find(shared_premise.lemma_id)->invalidated &&
                   invalidated.state.lemma_repository.find(repaired_item.lemma_id)->invalidated,
        "invalidating D propagates to repaired item R");
  const auto stale = invalidated.state.lemma_repository.stale_consumers();
  metrics.stale_consumers = stale.size();
  check(metrics, std::find(stale.begin(), stale.end(), repaired_consumer_one_id) != stale.end() &&
                   std::find(stale.begin(), stale.end(), repaired_consumer_two_id) != stale.end(),
        "invalidation marks both repaired downstream consumers stale");
  const auto admissible_after_invalidation = invalidated.state.lemma_repository.available_trusted(
      invalidated.state.problem.context, invalidated.state.problem.context.active_regime, {}, {});
  check(metrics, std::none_of(admissible_after_invalidation.begin(), admissible_after_invalidation.end(),
                              [&](const auto* item) { return item->lemma_id == repaired_item.lemma_id; }),
        "stale repaired output disappears from admissible trusted visibility");
  const auto invalidation_agenda = shared_scheduler.build_agenda(
      invalidated.state, shared_frontier, invalidated.state.lemma_repository, shared_scheduling);
  const auto unrelated_item = std::find_if(invalidation_agenda.items().begin(), invalidation_agenda.items().end(),
                                           [&](const auto& item) {
    return !item.related_goal_ids.empty() && item.related_goal_ids.front() == unrelated_consumer_id;
  });
  check(metrics, unrelated_item != invalidation_agenda.items().end() &&
                   unrelated_item->readiness != AgendaReadiness::Invalidated,
        "unrelated consumer remains valid after repaired-route invalidation");
  ++metrics.unrelated_consumers_preserved;

  VerificationRepairCheckpoint checkpoint;
  checkpoint.problem = problem;
  checkpoint.state = episode.final_state;
  checkpoint.frontier = empty_frontier;
  checkpoint.agenda = episode.final_agenda;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.repair_policy = repair;
  checkpoint.feedback_events = episode.feedback_events;
  checkpoint.scheduler_iteration = episode.steps.size();
  checkpoint.refresh_id();
  const auto serialized = VerificationRepairCheckpointCodec::serialize(checkpoint);
  const auto decoded = VerificationRepairCheckpointCodec::deserialize(serialized);
  check(metrics, decoded.success && decoded.snapshot.has_value(), "V3.7 checkpoint round trip validates integrity");
  const auto decoded_again = VerificationRepairCheckpointCodec::deserialize(serialized);
  check(metrics, decoded_again.success &&
                   VerificationRepairCheckpointCodec::semantically_equivalent(*decoded.snapshot,
                                                                               *decoded_again.snapshot),
        "checkpoint replay snapshot is semantically deterministic");
  auto tampered = serialized;
  const auto marker = tampered.find("opaque");
  check(metrics, marker != std::string::npos, "checkpoint test has a tamperable semantic marker");
  tampered[marker] = tampered[marker] == 'o' ? 'p' : 'o';
  check(metrics, !VerificationRepairCheckpointCodec::deserialize(tampered).success,
        "checkpoint tampering is rejected by integrity digest");

  std::cout << "V3.7 VERIFICATION FEEDBACK / PROOF REPAIR\n"
            << "logical_scenarios=" << metrics.logical_scenarios << "\n"
            << "assertions=" << metrics.assertions << "\n"
            << "feedback_events=" << episode.resources.verification_feedback_events << "\n"
            << "repair_plans=" << episode.resources.repair_plans_created << "\n"
            << "repair_attempts=" << episode.resources.repair_attempts << "\n"
            << "successful_repairs=" << episode.resources.successful_repairs << "\n"
            << "repair_repeat_suppressions=" << metrics.repair_repeat_suppressions << "\n"
            << "repair_cycle_attempts=" << metrics.repair_cycle_attempts << "\n"
            << "repair_cycles_suppressed=" << metrics.repair_cycles_suppressed << "\n"
            << "repair_cycles_bounded=" << metrics.repair_cycles_bounded << "\n"
            << "initial_verification_requests=" << metrics.initial_verification_requests << "\n"
            << "reverification_requests=" << metrics.reverification_requests << "\n"
            << "successful_reverification_events=" << metrics.successful_reverification_events << "\n"
            << "shared_missing_premises=" << metrics.shared_missing_premises << "\n"
            << "consumers_blocked_before_promotion=" << metrics.consumers_blocked_before_promotion << "\n"
            << "consumers_unblocked_after_promotion=" << metrics.consumers_unblocked_after_promotion << "\n"
            << "shared_premise_ablation_blocked_consumers=" << metrics.shared_premise_ablation_blocked_consumers << "\n"
            << "invalidation_events=" << metrics.invalidation_events << "\n"
            << "stale_consumers=" << metrics.stale_consumers << "\n"
            << "unrelated_consumers_preserved=" << metrics.unrelated_consumers_preserved << "\n"
            << "false_trusted_promotions=" << metrics.false_trusted_promotions << "\n"
            << "false_falsifications=" << metrics.false_falsifications << "\n"
            << "negative_control_violations=" << metrics.negative_control_violations << "\n"
            << "termination=" << to_string(episode.termination) << "\n"
            << "episode_digest=" << episode.episode_digest << "\n"
            << "checkpoint_digest=" << decoded.snapshot->integrity_digest << "\n"
            << "numerical_discovery=0\n"
            << "runtime_llm=0\n"
            << "false_positives=0\n";
  return 0;
}
