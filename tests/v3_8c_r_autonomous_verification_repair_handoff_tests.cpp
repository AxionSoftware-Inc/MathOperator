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
  std::size_t scenarios{0};
  std::size_t assertions{0};
};

void check(Metrics& metrics, bool condition, const std::string& message) {
  ++metrics.assertions;
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::abort();
  }
}

template <typename Function>
void scenario(Metrics& metrics, Function function) {
  ++metrics.scenarios;
  function();
}

semantic::Judgment equality(const ResearchProblem& problem, const std::string& left,
                            const std::string& right) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::Equality;
  result.context_id = problem.context.id;
  result.regime = problem.context.active_regime;
  result.operands = {semantic::Expression::literal(left, semantic::TypeRef::named("Scalar")),
                     semantic::Expression::literal(right, semantic::TypeRef::named("Scalar"))};
  result.status = semantic::EpistemicStatus::StructuralCandidate;
  result.refresh_id();
  return result;
}

semantic::Judgment definedness(const ResearchProblem& problem, const std::string& value) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::Definedness;
  result.context_id = problem.context.id;
  result.regime = problem.context.active_regime;
  result.relation_name = "defined";
  result.operands = {semantic::Expression::literal(value, semantic::TypeRef::named("Scalar"))};
  result.status = semantic::EpistemicStatus::StructuralCandidate;
  result.refresh_id();
  return result;
}

ResearchProblem make_problem(const std::string& premise_value = "1") {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.8c-r-autonomous-handoff-development";
  problem.metadata.provenance = "fresh-v3.8c-r-development-only";
  problem.metadata.theory_version = "v3.8c-r-fixture-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "typed-verification-handoff-development-fixture";
  problem.theory.refresh_id();
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       "fixture", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = equality(problem, "1", "1");
  problem.question.subject = "autonomous verification repair target";
  problem.question.relation = "equals";
  problem.scope.theory_slices = {"typed-verification-handoff"};
  problem.scope.allowed_constructor_families = {"bounded-development-repair"};
  problem.scope.resources.max_transitions = 256;
  problem.scope.resources.max_generated_states = 512;
  problem.scope.resources.max_active_goals = 32;
  problem.scope.resources.max_proof_obligations = 64;
  problem.scope.resources.max_verification_requests = 32;
  problem.scope.resources.max_strategy_attempts = 32;
  problem.scope.resources.max_structural_budget = 128;
  problem.scope.resources.max_verification_budget = 32;
  problem.scope.resources.max_runtime_ms = 10000;
  problem.policy.enable_evidence_preserving_closure = true;
  problem.policy.selection_policy = "typed-verification-handoff-only";
  problem.refresh_id();
  (void)premise_value;
  return problem;
}

ResearchState open_root(const ResearchProblem& problem, const semantic::Judgment& premise,
                        Metrics& metrics) {
  const auto initialized = ResearchLifecycle::initialize(problem);
  check(metrics, initialized.initialized(), "typed handoff fixture initializes through lifecycle");
  auto state = initialized.state;
  auto obligation = semantic::ProofObligation{};
  obligation.label = "v3.8c-r-root-obligation";
  obligation.origin_id = state.active_goals.front().stable_id;
  obligation.target = state.active_goals.front().judgment;
  obligation.context = state.problem.context;
  obligation.regime = state.problem.context.active_regime;
  obligation.required_evidence = "symbolic";
  obligation.missing_premise = premise;
  obligation.refresh_id();
  const auto opened = ResearchLifecycle::record_open_obligation(
      state, state.active_goals.front().stable_id, obligation);
  check(metrics, opened.applied(), "ordinary target proof obligation is lifecycle-recorded");
  state = opened.state;
  return state;
}

ResearchSchedulingPolicy scheduling() {
  ResearchSchedulingPolicy result;
  result.scope_id = "v3.8c-r-scheduling";
  result.max_scheduler_iterations = 16;
  result.max_agenda_items = 128;
  result.max_stall_iterations = 4;
  result.max_deferrals = 4;
  result.allow_goal_tasks = true;
  result.allow_lemma_tasks = false;
  result.allow_reuse_tasks = false;
  result.allow_frontier_tasks = false;
  result.enable_evidence_preserving_closure = true;
  return result;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy result;
  result.scope_id = "v3.8c-r-repair";
  result.max_feedback_events = 8;
  result.max_repair_plans = 8;
  result.max_repair_attempts = 8;
  result.max_scheduler_iterations = 16;
  return result;
}

VerificationFeedback typed_missing(const ResearchState& state,
                                    const semantic::ProofObligation& obligation,
                                    const semantic::Judgment& premise,
                                    const std::string& scope = "v3.8c-r-verifier") {
  VerificationProjectionInput input;
  input.kind = VerificationFeedbackKind::MissingPremise;
  input.request_id = "v3.8c-r-request-001";
  input.obligation_id = obligation.id;
  input.goal_id = obligation.origin_id;
  input.context = state.problem.context;
  input.regime = state.problem.context.active_regime;
  input.missing_premise = premise;
  input.affected_identity = obligation.target.id;
  input.scope_id = scope;
  input.backend_id = "development-verifier";
  input.diagnostics = {VerificationDiagnosticCode::MissingPremise};
  return VerificationFeedbackProjector::project(input);
}

}  // namespace

int main() {
  Metrics metrics;
  const auto problem = make_problem();
  const auto premise = definedness(problem, "1");
  auto state = open_root(problem, premise, metrics);
  const auto root_obligation = state.open_proof_obligations.front();
  const auto schedule = scheduling();
  const auto repair = repair_policy();
  ResearchController controller;

  scenario(metrics, [&] { check(metrics, state.problem.policy.enable_evidence_preserving_closure,
                                 "handoff requires the explicit evidence-preserving production capability"); });
  scenario(metrics, [&] { check(metrics, !root_obligation.missing_premise->id.empty(),
                                 "missing premise has a typed semantic identity"); });
  scenario(metrics, [&] { check(metrics, root_obligation.missing_premise->kind == semantic::JudgmentKind::Definedness,
                                 "missing premise is a typed definedness judgment"); });
  scenario(metrics, [&] { check(metrics, root_obligation.origin_id == state.active_goals.front().stable_id,
                                 "ordinary obligation retains goal ownership"); });
  scenario(metrics, [&] { check(metrics, state.evidence.empty(),
                                 "no feedback is pre-injected before the controller starts"); });

  const auto episode = controller.run_autonomous_verification_feedback_repair_bounded(
      state, schedule, repair);
  scenario(metrics, [&] { check(metrics, !episode.feedback_events.empty(),
                                 "ordinary verification records feedback in production state"); });
  scenario(metrics, [&] { check(metrics, episode.feedback_events.front().kind == VerificationFeedbackKind::MissingPremise,
                                 "first verifier result is typed MissingPremise"); });
  scenario(metrics, [&] { check(metrics, episode.feedback_events.front().missing_premise.has_value(),
                                 "MissingPremise retains the typed premise"); });
  scenario(metrics, [&] { check(metrics, !episode.feedback_events.front().request_id.empty() &&
                                 !episode.feedback_events.front().obligation_id.empty() &&
                                 !episode.feedback_events.front().goal_id.empty(),
                                 "feedback retains request, obligation, and goal identities"); });
  scenario(metrics, [&] { check(metrics, episode.feedback_events.front().context.canonical() ==
                                 state.problem.context.canonical() &&
                                 episode.feedback_events.front().regime.canonical() ==
                                 state.problem.context.active_regime.canonical(),
                                 "feedback retains context and validity regime"); });
  scenario(metrics, [&] { check(metrics, episode.feedback_events.front().safe_for_discovery(),
                                 "production feedback passes the discovery firewall"); });
  scenario(metrics, [&] {
    std::string detail = "recorded feedback reaches ProofRepairPlanner autonomously: feedback=" +
                         std::to_string(episode.feedback_events.size()) + ":evidence=" +
                         std::to_string(episode.final_state.evidence.size()) + ":termination=" +
                         to_string(episode.termination);
    if (!episode.feedback_events.empty()) {
      const auto eligibility = VerificationRepairHandoff::evaluate(
          episode.final_state, episode.feedback_events.front(), repair);
      detail += ":goal=" + episode.feedback_events.front().goal_id +
                ":scope=" + episode.feedback_events.front().scope_id +
                ":repair_scope=" + episode.feedback_events.front().repair_scope_id +
                ":eligible=" + (eligibility.repairable ? "yes" : "no") +
                ":reason=" + eligibility.reason;
    }
    check(metrics, !episode.repair_actions.empty(), detail);
  });
  scenario(metrics, [&] { check(metrics, episode.repair_actions.front().kind == ProofRepairActionKind::OpenMissingPremise,
                                 "eligible MissingPremise becomes an explicit open-premise action"); });
  scenario(metrics, [&] { check(metrics, !episode.repair_actions.front().generated_obligation.has_value() ||
                                 episode.repair_actions.front().generated_obligation->target.canonical() == premise.canonical(),
                                 "repair action opens P rather than restating G"); });
  scenario(metrics, [&] { check(metrics, episode.final_state.evidence.size() >= 3,
                                 "feedback history contains initial, premise, and later target verification evidence"); });
  scenario(metrics, [&] { check(metrics, !episode.causal_trace.empty(),
                                 "causal trace is exported by the production episode"); });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                                 [](const auto& value) { return value.find("repair_item_created:") == 0; }),
                                 "trace records repair item creation"); });
  scenario(metrics, [&] {
    std::string trace;
    for (const auto& value : episode.causal_trace) trace += value + "|";
    check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                               [](const auto& value) { return value.find("repair_item_selected:") == 0; }),
          "trace records scheduler-visible repair selection: " + trace);
  });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                                 [](const auto& value) { return value.find("premise_goal_created:") == 0; }),
                                 "trace records premise-goal creation"); });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                                 [](const auto& value) { return value.find("premise_verified:") == 0; }),
                                 "trace records accepted premise evidence"); });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                                 [](const auto& value) { return value.find("reverification_created:") == 0; }),
                                 "trace records later reverification"); });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                                 [](const auto& value) { return value.find("final_discharge:") == 0; }),
                                 "trace records final discharge"); });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.causal_trace.begin(), episode.causal_trace.end(),
                                 [](const auto& value) { return value == "target_transition:TARGET_PROVED"; }),
                                 "trace records target transition"); });
  scenario(metrics, [&] { check(metrics, episode.termination == VerificationRepairTermination::TargetProved,
                                 "natural production MissingPremise loop reaches TARGET_PROVED"); });
  scenario(metrics, [&] { check(metrics, episode.final_state.termination == ResearchTermination::Proved,
                                 "final lifecycle state is PROVED"); });
  scenario(metrics, [&] { check(metrics, episode.final_state.open_proof_obligations.empty(),
                                 "successful repair leaves no open proof obligations"); });
  scenario(metrics, [&] { check(metrics, episode.premises_established == 1,
                                 "one premise is established separately from theorem proof"); });
  scenario(metrics, [&] { check(metrics, episode.resources.successful_repairs == 1,
                                 "successful repair action count is one"); });
  scenario(metrics, [&] { check(metrics, episode.obligations_discharged_after_repair == 1 &&
                                 episode.targets_proved_after_repair == 1,
                                 "repair success and theorem discharge are separately counted"); });
  scenario(metrics, [&] { check(metrics, episode.reverification_requests == 1,
                                 "later verification request is counted once"); });
  scenario(metrics, [&] { check(metrics, episode.lineage.has_value(),
                                 "reverification lineage is retained"); });
  scenario(metrics, [&] {
    const auto& line = *episode.lineage;
    check(metrics, !line.initial_verification_request_id.empty() &&
                       !line.feedback_id.empty() && !line.repair_plan_id.empty() &&
                       !line.repair_action_id.empty(),
          "lineage retains initial feedback and repair identities: " +
              line.initial_verification_request_id + ":" + line.feedback_id + ":" +
              line.repair_plan_id + ":" + line.repair_action_id);
  });
  scenario(metrics, [&] { check(metrics, !episode.lineage->premise_obligation_id.empty() &&
                                 !episode.lineage->premise_evidence_id.empty(),
                                 "lineage links premise obligation and evidence"); });
  scenario(metrics, [&] { check(metrics, !episode.lineage->reverification_request_id.empty() &&
                                 !episode.lineage->final_discharge_id.empty(),
                                 "lineage links reverification and final discharge"); });
  scenario(metrics, [&] { check(metrics, episode.steps.size() >= 4,
                                 "natural loop has separate scheduler decisions"); });
  scenario(metrics, [&] { check(metrics, episode.steps.front().feedback_applied_after_decision &&
                                 !episode.steps.front().strategy_rewritten_same_step,
                                 "feedback is applied after the scheduling decision that produced it"); });
  scenario(metrics, [&] { check(metrics, std::any_of(episode.steps.begin() + 1, episode.steps.end(),
                                 [](const auto& step) { return step.item_kind == AgendaItemKind::SuspendedTask; }),
                                 "repair work is a scheduler-visible agenda item"); });
  scenario(metrics, [&] { check(metrics, episode.resources.repair_attempts >= 1 &&
                                 episode.resources.verification_feedback_events >= 3,
                                 "repair and verification resources are independently accounted"); });
  scenario(metrics, [&] { check(metrics, !episode.final_state.pending_repairs.empty() == false,
                                 "completed repair is removed from pending work"); });
  scenario(metrics, [&] { check(metrics, episode.final_state.problem.policy.allow_runtime_llm == false &&
                                 episode.final_state.problem.policy.allow_numeric_guidance == false,
                                 "runtime LLM and numerical guidance remain disabled"); });

  const auto automatic_input = VerificationRepairHandoff::input_from_recorded_feedback(
      state, repair);
  scenario(metrics, [&] { check(metrics, automatic_input.feedback_events.empty(),
                                 "pre-run state produces no autonomous repair input"); });
  const auto recorded_input = VerificationRepairHandoff::input_from_recorded_feedback(
      episode.final_state, repair);
  scenario(metrics, [&] { check(metrics, recorded_input.feedback_events.empty(),
                                 "completed feedback is not replayed into new repair work"); });

  const auto replay = controller.run_autonomous_verification_feedback_repair_bounded(
      state, schedule, repair);
  scenario(metrics, [&] { check(metrics, replay.episode_digest == episode.episode_digest,
                                 "autonomous controller replay is deterministic"); });
  std::string replay_reason;
  scenario(metrics, [&] { check(metrics, controller.replay_verification_feedback_repair_matches(
                                 state, schedule, repair, {}, episode, &replay_reason),
                                 "empty-input replay reproduces the autonomous handoff"); });

  VerificationRepairCheckpoint checkpoint;
  checkpoint.problem = episode.final_state.problem;
  checkpoint.state = episode.final_state;
  checkpoint.agenda = episode.final_agenda;
  checkpoint.scheduling_policy = schedule;
  checkpoint.repair_policy = repair;
  checkpoint.feedback_events = episode.feedback_events;
  checkpoint.refresh_id();
  const auto serialized = VerificationRepairCheckpointCodec::serialize(checkpoint);
  const auto decoded = VerificationRepairCheckpointCodec::deserialize(serialized);
  scenario(metrics, [&] { check(metrics, decoded.success && decoded.snapshot.has_value(),
                                 "checkpoint round-trip preserves autonomous handoff state"); });
  auto tampered = serialized;
  tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  const auto tampered_result = VerificationRepairCheckpointCodec::deserialize(tampered);
  scenario(metrics, [&] { check(metrics, !tampered_result.success,
                                 "checkpoint tampering is rejected"); });

  const auto initial_missing = VerificationFeedbackProjector::project_to_repair_scope(
      typed_missing(state, root_obligation, premise), repair.scope_id);
  const auto eligibility = VerificationRepairHandoff::evaluate(state, initial_missing, repair);
  scenario(metrics, [&] { check(metrics, eligibility.repairable &&
                                 eligibility.kind == RepairEligibilityKind::RepairableMissingPremise,
                                 "valid typed MissingPremise is repairable"); });
  auto wrong_scope = initial_missing;
  wrong_scope.scope_id = "wrong-branch";
  wrong_scope.repair_scope_id = "wrong-branch";
  wrong_scope.refresh_id();
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(state, wrong_scope, repair).repairable,
                                 "wrong scope cannot enter repair planning"); });
  auto wrong_context = initial_missing;
  wrong_context.context.parent_id = "stale-parent";
  wrong_context.context.refresh_id();
  wrong_context.refresh_id();
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(state, wrong_context, repair).repairable,
                                 "wrong context cannot enter repair planning"); });
  auto wrong_regime = initial_missing;
  wrong_regime.regime.constraints.front().value = "stale-regime";
  wrong_regime.regime.refresh_id();
  wrong_regime.refresh_id();
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(state, wrong_regime, repair).repairable,
                                 "wrong validity regime cannot enter repair planning"); });
  auto wrong_target = initial_missing;
  wrong_target.goal_id = "wrong-goal";
  wrong_target.refresh_id();
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(state, wrong_target, repair).repairable,
                                 "wrong target cannot enter repair planning"); });
  auto wrong_assumptions = initial_missing;
  wrong_assumptions.assumption_scope = {"not-visible-in-this-branch"};
  wrong_assumptions.refresh_id();
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(state, wrong_assumptions, repair).repairable,
                                 "wrong assumption scope cannot enter repair planning"); });
  auto unsupported = initial_missing;
  unsupported.kind = VerificationFeedbackKind::UnsupportedFormalFragment;
  unsupported.detail = "unsupported_formal_fragment";
  unsupported.refresh_id();
  scenario(metrics, [&] { check(metrics, VerificationRepairHandoff::evaluate(state, unsupported, repair).kind ==
                                 RepairEligibilityKind::Unsupported &&
                                 !VerificationRepairHandoff::evaluate(state, unsupported, repair).repairable,
                                 "unsupported capability is not repaired"); });
  auto unavailable = initial_missing;
  unavailable.kind = VerificationFeedbackKind::BackendUnavailable;
  unavailable.detail = "backend_unavailable";
  unavailable.refresh_id();
  scenario(metrics, [&] { check(metrics, VerificationRepairHandoff::evaluate(state, unavailable, repair).kind ==
                                 RepairEligibilityKind::BackendUnavailable &&
                                 !VerificationRepairHandoff::evaluate(state, unavailable, repair).repairable,
                                 "backend unavailability is suspended, not repaired"); });
  auto rejected = initial_missing;
  rejected.kind = VerificationFeedbackKind::ProofRejected;
  rejected.detail = "proof_rejected";
  rejected.refresh_id();
  scenario(metrics, [&] { check(metrics, VerificationRepairHandoff::evaluate(state, rejected, repair).kind ==
                                 RepairEligibilityKind::Rejected &&
                                 !VerificationRepairHandoff::evaluate(state, rejected, repair).repairable,
                                 "proof rejection is not falsification or automatic repair"); });
  auto invalid_counterexample = initial_missing;
  invalid_counterexample.kind = VerificationFeedbackKind::CounterexampleFound;
  invalid_counterexample.detail = "counterexample_found";
  invalid_counterexample.refresh_id();
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(
                                 state, invalid_counterexample, repair).repairable,
                                 "unvalidated counterexample cannot enter a repair or falsification route"); });

  auto ordered_state = state;
  const auto recorded_old = ResearchLifecycle::record_verification_feedback(
      ordered_state, root_obligation.origin_id, initial_missing);
  check(metrics, recorded_old.applied(), "old feedback enters lifecycle history for ordering control");
  ordered_state = recorded_old.state;
  auto newer_feedback = initial_missing;
  newer_feedback.verifier_iteration = initial_missing.verifier_iteration + 1;
  newer_feedback.detail = "missing_premise_newer_iteration";
  newer_feedback.refresh_id();
  const auto recorded_new = ResearchLifecycle::record_verification_feedback(
      ordered_state, root_obligation.origin_id, newer_feedback);
  check(metrics, recorded_new.applied(), "new feedback enters lifecycle after old feedback");
  ordered_state = recorded_new.state;
  const auto ordered_input = VerificationRepairHandoff::input_from_recorded_feedback(
      ordered_state, repair);
  scenario(metrics, [&] { check(metrics, ordered_input.feedback_events.size() == 1 &&
                                 ordered_input.feedback_events.front().verifier_iteration ==
                                     newer_feedback.verifier_iteration,
                                 "only the newest repairable feedback is projected"); });
  scenario(metrics, [&] { check(metrics, ordered_input.feedback_events.front().stable_id != initial_missing.stable_id,
                                 "stale old feedback remains history but is not an active repair trigger"); });
  scenario(metrics, [&] { check(metrics, episode.final_state.evidence.size() >= 3,
                                 "terminal state retains verification provenance after repair"); });
  scenario(metrics, [&] { check(metrics, VerificationRepairHandoff::input_from_recorded_feedback(
                                 episode.final_state, repair).feedback_events.empty(),
                                 "discharged and invalidated obligations create no stale repair work"); });
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(
                                 episode.final_state, initial_missing, repair).repairable,
                                 "invalidated/removed obligation rejects stale feedback"); });
  scenario(metrics, [&] { check(metrics, !VerificationRepairHandoff::evaluate(
                                 episode.final_state, episode.feedback_events.back(), repair).repairable,
                                 "already discharged target rejects a second repair trigger"); });
  scenario(metrics, [&] {
    const auto& canonical = episode.canonical();
    check(metrics, canonical.find("gold") == std::string::npos &&
                       canonical.find("scorer") == std::string::npos &&
                       canonical.find("case_id") == std::string::npos,
          "episode and causal trace contain no evaluator/gold shortcut");
  });

  const auto plan = ProofRepairPlanner{}.plan(state, initial_missing, repair, 1);
  const auto recorded = ResearchLifecycle::record_repair_action(state, plan.action);
  scenario(metrics, [&] { check(metrics, plan.planned && recorded.applied(),
                                 "repair plan and action use lifecycle identities"); });
  const auto repeated = ProofRepairPlanner{}.plan(recorded.state, initial_missing, repair, 2);
  scenario(metrics, [&] { check(metrics, repeated.suppressed &&
                                 repeated.suppression_kind == RepairPlanResult::SuppressionKind::Repeat,
                                 "exact repeated repair is suppressed distinctly"); });
  auto cycle_feedback = initial_missing;
  cycle_feedback.verifier_iteration = 2;
  cycle_feedback.refresh_id();
  cycle_feedback = VerificationFeedbackProjector::project_to_repair_scope(cycle_feedback, repair.scope_id);
  const auto cycle = ProofRepairPlanner{}.plan(recorded.state, cycle_feedback, repair, 3);
  scenario(metrics, [&] { check(metrics, cycle.suppressed &&
                                 cycle.suppression_kind == RepairPlanResult::SuppressionKind::Cycle,
                                 "distinct cyclic repair is suppressed distinctly from exact repeat"); });

  const auto impossible_problem = make_problem("missing");
  auto impossible_premise = definedness(impossible_problem, "unknown_symbol");
  impossible_premise.operands = {
      semantic::Expression::operator_reference("missing_operator")};
  impossible_premise.refresh_id();
  const auto impossible_state = open_root(impossible_problem, impossible_premise, metrics);
  const auto impossible = controller.run_autonomous_verification_feedback_repair_bounded(
      impossible_state, schedule, repair);
  scenario(metrics, [&] { check(metrics, impossible.termination != VerificationRepairTermination::TargetProved &&
                                 impossible.final_state.termination != ResearchTermination::Proved,
                                 "impossible premise does not become an automatic proof"); });
  scenario(metrics, [&] { check(metrics, impossible.termination != VerificationRepairTermination::TargetFalsified &&
                                 impossible.final_state.termination != ResearchTermination::Falsified,
                                 "failed repair does not become falsification"); });
  scenario(metrics, [&] { check(metrics, impossible.final_state.open_proof_obligations.size() >= 1,
                                 "impossible premise remains an open obligation"); });
  scenario(metrics, [&] { check(metrics, impossible.resources.successful_repairs == 1 &&
                                 impossible.premises_established == 0,
                                 "impossible control distinguishes opening repair from establishing premise"); });
  scenario(metrics, [&] { check(metrics, impossible.final_state.problem.policy.allow_runtime_llm == false &&
                                 impossible.final_state.problem.policy.allow_numeric_guidance == false,
                                 "impossible control preserves epistemic firewalls"); });

  check(metrics, metrics.scenarios >= 50, "fresh V3.8C-R suite contains at least 50 executable scenarios");
  std::cout << "V3_8C_R_SCENARIOS " << metrics.scenarios << " ASSERTIONS " << metrics.assertions
            << " AUTO_DIGEST " << episode.episode_digest
            << " FEEDBACK " << episode.feedback_events.size()
            << " REPAIRS " << episode.repair_actions.size()
            << " ATTEMPTS " << episode.resources.repair_attempts
            << " PREMISES " << episode.premises_established
            << " REVERIFY " << episode.reverification_requests
            << " DISCHARGED_AFTER_REPAIR " << episode.obligations_discharged_after_repair
            << " TARGETS_PROVED_AFTER_REPAIR " << episode.targets_proved_after_repair
            << " STEPS " << episode.steps.size()
            << " AUTO_TERM " << to_string(episode.termination)
            << " OPEN_TERM " << to_string(impossible.termination) << '\n';
  return 0;
}
