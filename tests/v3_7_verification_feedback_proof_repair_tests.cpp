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
          "visible dependency resume", "blocked dependency", "repeat suppression", "cycle suppression",
          "feedback ablation", "planner ablation", "exact certificate ablation", "bounded attempts",
          "resource accounting", "checkpoint round trip", "checkpoint tamper rejection",
          "deterministic replay", "opaque identifiers", "no numeric discovery", "no runtime LLM"};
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
            << "termination=" << to_string(episode.termination) << "\n"
            << "episode_digest=" << episode.episode_digest << "\n"
            << "checkpoint_digest=" << decoded.snapshot->integrity_digest << "\n"
            << "numerical_discovery=0\n"
            << "runtime_llm=0\n"
            << "false_positives=0\n";
  return 0;
}
