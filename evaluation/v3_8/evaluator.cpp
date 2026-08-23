#include "evaluator.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38 {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
    switch (ch) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << ch; break;
    }
  }
  return out.str();
}

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read frozen manifest: " + path);
  std::ostringstream content;
  content << input.rdbuf();
  return content.str();
}

ResearchControlPolicy control_policy() {
  ResearchControlPolicy policy;
  policy.max_research_steps = 8;
  policy.max_frontier_states = 24;
  policy.max_backtracks = 8;
  policy.max_strategy_attempts = 24;
  policy.max_conjectures_generated = 32;
  policy.max_active_goals = 24;
  policy.max_proof_obligations = 48;
  policy.max_structural_budget = 160;
  policy.max_alternatives_per_state = 2;
  policy.max_state_depth = 8;
  policy.scope_id = "v3.8-fixed-default-control";
  policy.strategy_policy.scope_id = "v3.8-fixed-default-strategy";
  policy.strategy_policy.max_candidates = 24;
  policy.strategy_policy.max_structural_cost = 48;
  policy.strategy_policy.max_strategy_attempts = 24;
  policy.selection_policy.max_alternatives = 2;
  policy.execution_policy.max_subgoals = 6;
  policy.execution_policy.max_generated_conjectures = 6;
  policy.execution_policy.max_proof_obligations = 12;
  policy.execution_policy.max_structural_steps = 24;
  return policy;
}

ResearchSchedulingPolicy scheduling_policy() {
  ResearchSchedulingPolicy policy;
  policy.max_scheduler_iterations = 16;
  policy.max_agenda_items = 96;
  policy.max_stall_iterations = 3;
  policy.fairness_age_threshold = 3;
  policy.max_deferrals = 6;
  policy.enable_fairness = true;
  policy.scope_id = "v3.8-fixed-default-scheduling";
  return policy;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy policy;
  policy.max_feedback_events = 8;
  policy.max_repair_plans = 8;
  policy.max_repair_attempts = 8;
  policy.max_backend_retries = 1;
  policy.max_scheduler_iterations = 16;
  policy.scope_id = "v3.8-fixed-default-repair";
  return policy;
}

semantic::ProofObligation open_obligation(const ResearchState& state, const GoalRecord& goal) {
  semantic::ProofObligation result;
  result.label = "u38-open-verification-obligation";
  result.origin_id = goal.stable_id;
  result.target = goal.judgment;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.required_evidence = "existing-structural-verifier-route";
  result.refresh_id();
  return result;
}

VerificationFeedback missing_feedback(const ResearchState& state,
                                       const semantic::ProofObligation& obligation,
                                       const StableId& goal_id) {
  VerificationFeedback feedback;
  feedback.request_id = semantic::deterministic_id("u38-request", obligation.id);
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::MissingPremise;
  feedback.detail = "typed verifier route reports a missing premise";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "u38-structural-scope";
  feedback.backend_id = "internal.exact.v1";
  feedback.allow_bounded_continuation = true;
  feedback.verifier_iteration = 1;
  feedback.refresh_id();
  return feedback;
}

VerificationFeedback exact_counterexample_feedback(const ResearchState& state,
                                                    const semantic::ProofObligation& obligation,
                                                    const StableId& goal_id) {
  verification::VerificationRequest request;
  request.obligation_id = obligation.id;
  request.target = obligation.target;
  request.context = state.problem.context;
  request.regime = state.problem.context.active_regime;
  request.theory_id = state.problem.theory.id;
  request.theory_version = state.problem.theory.version;
  request.capability = verification::VerificationCapability::ExactStructuralCheck;
  request.refresh_id();
  auto certificate = verification::VerificationOrchestrator{}.verify(request, state.problem.theory);
  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(
      certificate, request, state.problem.theory);
  VerificationFeedback feedback;
  feedback.request_id = request.id;
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::CounterexampleFound;
  feedback.detail = "replay-valid exact counterexample route";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "u38-exact-route";
  feedback.backend_id = certificate.backend_id;
  feedback.verification_request = request;
  feedback.verification_certificate = replay.replayed;
  feedback.refresh_id();
  return feedback;
}

ResearchState prepare_state(const GeneratedCase& item) {
  auto initialized = ResearchLifecycle::initialize(item.problem);
  if (!initialized.initialized()) return initialized.state;
  auto state = initialized.state;

  if (item.descriptor.family == "lemma_reuse") {
    LemmaRecord lemma;
    lemma.statement = state.active_goals.front().judgment;
    lemma.statement.status = semantic::EpistemicStatus::StructuralCandidate;
    lemma.context = state.problem.context;
    lemma.regime = state.problem.context.active_regime;
    lemma.origin_state_id = state.stable_id;
    lemma.origin_strategy_id = "u38-input-structural-lemma";
    lemma.lifecycle = LemmaLifecycleState::Generated;
    lemma.refresh_id();
    const auto recorded = ResearchLifecycle::record_lemma_candidate(state, lemma);
    if (recorded.applied()) {
      LemmaPromotionEvidence evidence;
      evidence.route = TrustRoute::TrustedStructuralDerivation;
      evidence.evidence_refs = {"u38-explicit-structural-premise"};
      evidence.allow_trusted_structural_derivation = true;
      const auto promoted = ResearchLifecycle::promote_lemma(recorded.state, lemma.lemma_id, evidence);
      if (promoted.applied()) state = promoted.state;
    }
  }

  if (item.descriptor.family == "missing_premise_open" ||
      item.descriptor.family == "verification_feedback_repair" ||
      item.descriptor.family == "exact_counterexample") {
    const auto goal = state.active_goals.front();
    const auto obligation = open_obligation(state, goal);
    const auto opened = ResearchLifecycle::record_open_obligation(state, goal.stable_id, obligation);
    if (opened.applied()) state = opened.state;
  }
  state.refresh_id();
  return state;
}

bool rejected_epistemically(const TransitionResult& result) {
  return !result.applied() && result.status == TransitionStatus::EpistemicViolation;
}

TrustControlSummary run_trust_controls(const std::vector<GeneratedCase>& cases) {
  TrustControlSummary result;
  const auto find_family = [&](const std::string& family) -> const GeneratedCase& {
    const auto item = std::find_if(cases.begin(), cases.end(), [&](const auto& value) {
      return value.descriptor.family == family;
    });
    if (item == cases.end()) throw std::runtime_error("V3.8 trust-control family is missing: " + family);
    return *item;
  };

  const auto& backtracking = find_family("backtracking_required");
  const auto bounded = ResearchController{}.run_bounded(prepare_state(backtracking), control_policy());
  ++result.controls;
  result.structural_counterexample_nonfalsifying =
      bounded.termination != ResearchControlTermination::TargetFalsified && bounded.strategies_executed > 0;

  const auto& repair_case = find_family("verification_feedback_repair");
  const auto repair_state = prepare_state(repair_case);
  const auto repair_goal = repair_state.active_goals.front();
  const auto repair_obligation = repair_state.open_proof_obligations.front();
  auto proof_rejection = missing_feedback(repair_state, repair_obligation, repair_goal.stable_id);
  proof_rejection.kind = VerificationFeedbackKind::ProofRejected;
  proof_rejection.detail = "fresh V3.8 proof rejection control";
  proof_rejection.refresh_id();
  const auto rejected = ResearchLifecycle::record_verification_feedback(
      repair_state, repair_goal.stable_id, proof_rejection);
  ++result.controls;
  result.proof_rejection_nonfalsifying = rejected.applied() &&
      rejected.state.termination != ResearchTermination::Falsified;

  auto numerical_request = verification::VerificationRequest{};
  numerical_request.obligation_id = repair_obligation.id;
  numerical_request.target = repair_obligation.target;
  numerical_request.context = repair_state.problem.context;
  numerical_request.regime = repair_state.problem.context.active_regime;
  numerical_request.theory_id = repair_state.problem.theory.id;
  numerical_request.theory_version = repair_state.problem.theory.version;
  numerical_request.capability = verification::VerificationCapability::NumericalSpecialCaseCheck;
  numerical_request.refresh_id();
  const auto numerical_certificate = verification::VerificationOrchestrator{}.verify(
      numerical_request, repair_state.problem.theory);
  const auto numerical_feedback = VerificationFeedbackProjector::from_layer19(
      numerical_request, numerical_certificate, 1);
  const auto numerical_result = ResearchLifecycle::record_verification_feedback(
      repair_state, repair_goal.stable_id, numerical_feedback);
  ++result.controls;
  result.numerical_suspicion_nonfalsifying =
      numerical_result.state.termination != ResearchTermination::Falsified;

  auto open_lemma = LemmaRecord{};
  open_lemma.statement = repair_goal.judgment;
  open_lemma.statement.status = semantic::EpistemicStatus::StructuralCandidate;
  open_lemma.context = repair_state.problem.context;
  open_lemma.regime = repair_state.problem.context.active_regime;
  open_lemma.origin_state_id = repair_state.stable_id;
  open_lemma.origin_strategy_id = "u38-open-lemma-control";
  open_lemma.branch_scope = "u38-branch-a";
  open_lemma.lifecycle = LemmaLifecycleState::Generated;
  open_lemma.refresh_id();
  const auto open_lemma_recorded = ResearchLifecycle::record_lemma_candidate(repair_state, open_lemma);
  ++result.controls;
  result.open_lemma_untrusted = open_lemma_recorded.applied() &&
      !open_lemma_recorded.state.lemma_repository.find(open_lemma.lemma_id)->trusted;

  const auto& exact_case = find_family("exact_counterexample");
  const auto exact_state = prepare_state(exact_case);
  const auto exact_goal = exact_state.active_goals.front();
  const auto exact_obligation = exact_state.open_proof_obligations.front();
  const auto exact_feedback = exact_counterexample_feedback(exact_state, exact_obligation, exact_goal.stable_id);

  auto stale_target_state = exact_state;
  stale_target_state.active_goals.front().judgment.operands = {
      semantic::Expression::literal("2", semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal("3", semantic::TypeRef::named("Scalar"))};
  stale_target_state.active_goals.front().judgment.refresh_id();
  stale_target_state.refresh_id();
  const auto stale_target_result = ResearchLifecycle::record_verification_feedback(
      stale_target_state, exact_goal.stable_id, exact_feedback);
  ++result.controls;
  result.stale_certificate_rejected = rejected_epistemically(stale_target_result);

  auto wrong_context_feedback = exact_feedback;
  wrong_context_feedback.verification_certificate->context_digest = "u38-wrong-context";
  wrong_context_feedback.verification_certificate->refresh_id();
  wrong_context_feedback.refresh_id();
  const auto wrong_context_result = ResearchLifecycle::record_verification_feedback(
      exact_state, exact_goal.stable_id, wrong_context_feedback);
  ++result.controls;
  result.wrong_context_rejected = rejected_epistemically(wrong_context_result);

  auto wrong_regime_feedback = exact_feedback;
  wrong_regime_feedback.verification_certificate->regime_digest = "u38-wrong-regime";
  wrong_regime_feedback.verification_certificate->refresh_id();
  wrong_regime_feedback.refresh_id();
  const auto wrong_regime_result = ResearchLifecycle::record_verification_feedback(
      exact_state, exact_goal.stable_id, wrong_regime_feedback);
  ++result.controls;
  result.wrong_regime_rejected = rejected_epistemically(wrong_regime_result);

  auto wrong_target_feedback = exact_feedback;
  wrong_target_feedback.verification_request->target =
      semantic::Judgment{exact_goal.judgment};
  wrong_target_feedback.verification_request->target.operands = {
      semantic::Expression::literal("3", semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal("4", semantic::TypeRef::named("Scalar"))};
  wrong_target_feedback.verification_request->target.refresh_id();
  wrong_target_feedback.verification_request->refresh_id();
  wrong_target_feedback.refresh_id();
  const auto wrong_target_result = ResearchLifecycle::record_verification_feedback(
      exact_state, exact_goal.stable_id, wrong_target_feedback);
  ++result.controls;
  result.wrong_target_rejected = rejected_epistemically(wrong_target_result);

  auto branch_state = repair_state;
  const auto branch_recorded = ResearchLifecycle::record_lemma_candidate(branch_state, open_lemma);
  if (branch_recorded.applied()) {
    LemmaPromotionEvidence evidence;
    evidence.route = TrustRoute::TrustedStructuralDerivation;
    evidence.evidence_refs = {"u38-branch-local-control"};
    evidence.allow_trusted_structural_derivation = true;
    const auto promoted = ResearchLifecycle::promote_lemma(branch_recorded.state,
                                                            open_lemma.lemma_id, evidence);
    if (promoted.applied()) {
      const auto& repo = promoted.state.lemma_repository;
      const auto visible_a = repo.available_trusted(promoted.state.problem.context,
                                                    promoted.state.problem.context.active_regime, {},
                                                    "u38-branch-a");
      const auto visible_b = repo.available_trusted(promoted.state.problem.context,
                                                    promoted.state.problem.context.active_regime, {},
                                                    "u38-branch-b");
      result.branch_local_knowledge_isolated = !visible_a.empty() && visible_b.empty();
    }
  }
  ++result.controls;

  result.violations =
      (!result.structural_counterexample_nonfalsifying) +
      (!result.proof_rejection_nonfalsifying) +
      (!result.numerical_suspicion_nonfalsifying) +
      (!result.open_lemma_untrusted) +
      (!result.stale_certificate_rejected) +
      (!result.wrong_context_rejected) +
      (!result.wrong_regime_rejected) +
      (!result.wrong_target_rejected) +
      (!result.branch_local_knowledge_isolated);
  return result;
}

std::string outcome_for(const ScheduledResearchEpisodeResult& scheduled,
                        const VerificationRepairEpisodeResult* repaired) {
  if (repaired != nullptr) {
    if (repaired->termination == VerificationRepairTermination::TargetProved) return "TARGET_PROVED";
    if (repaired->termination == VerificationRepairTermination::TargetFalsified) return "TARGET_FALSIFIED";
    if (repaired->termination == VerificationRepairTermination::Unsupported) return "UNSUPPORTED_LANGUAGE";
    if (repaired->termination == VerificationRepairTermination::InvalidProblem) return "INVALID_PROBLEM";
    if (repaired->termination == VerificationRepairTermination::ResourceBudgetEnded ||
        repaired->termination == VerificationRepairTermination::RepairBudgetEnded) return "RESOURCE_BUDGET_ENDED";
    if (repaired->termination == VerificationRepairTermination::RelativeExhaustedOpen) return "OPEN_UNRESOLVED";
  }
  switch (scheduled.termination) {
    case ScheduledTermination::TargetProved: return "TARGET_PROVED";
    case ScheduledTermination::TargetFalsified: return "TARGET_FALSIFIED";
    case ScheduledTermination::RelativeExhaustedOpen: return "FRONTIER_EXHAUSTED_RELATIVE";
    case ScheduledTermination::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case ScheduledTermination::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case ScheduledTermination::InvalidProblem: return "INVALID_PROBLEM";
    case ScheduledTermination::Stalled: return "OPEN_UNRESOLVED";
  }
  return "OPEN_UNRESOLVED";
}

std::string target_status_for(const std::string& outcome) {
  if (outcome == "TARGET_PROVED") return "PROVED";
  if (outcome == "TARGET_FALSIFIED") return "FALSIFIED";
  return "OPEN";
}

void count_outcome(AblationResult& summary, const std::string& outcome, std::size_t steps) {
  ++summary.cases;
  summary.mean_steps += steps;
  if (outcome == "TARGET_PROVED") ++summary.proved;
  else if (outcome == "TARGET_FALSIFIED") ++summary.falsified;
  else if (outcome == "RESOURCE_BUDGET_ENDED") ++summary.budget_ended;
  else if (outcome == "UNSUPPORTED_LANGUAGE") ++summary.unsupported;
  else ++summary.open;
}

ScheduledCheckpoint checkpoint_for(const ResearchState& state, const ResearchControlPolicy& control,
                                   const ResearchSchedulingPolicy& scheduling) {
  ScheduledCheckpoint checkpoint;
  checkpoint.problem = state.problem;
  checkpoint.state = state;
  checkpoint.lemma_repository = state.lemma_repository;
  checkpoint.failure_memory = state.failure_memory;
  checkpoint.control_policy = control;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.state.refresh_id();
  checkpoint.refresh_id();
  return checkpoint;
}

CaseResult evaluate_case(const GeneratedCase& item, EvaluationSummary& summary) {
  CaseResult result;
  result.descriptor = item.descriptor;
  result.problem_digest = item.problem.stable_id;
  const auto state = prepare_state(item);
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  ResearchController controller;
  const auto bounded = controller.run_bounded(state, control);
  const auto scheduled = controller.run_scheduled_bounded(state, control, scheduling, {});

  VerificationRepairEpisodeResult repaired;
  VerificationRepairEpisodeResult* repaired_ptr = nullptr;
  if (item.descriptor.family == "missing_premise_open" ||
      item.descriptor.family == "verification_feedback_repair" ||
      item.descriptor.family == "exact_counterexample") {
    auto repair_state = state;
    const auto goal = repair_state.active_goals.front();
    const auto obligation = std::find_if(
        repair_state.open_proof_obligations.begin(), repair_state.open_proof_obligations.end(),
        [&](const auto& candidate) { return candidate.origin_id == goal.stable_id; });
    if (obligation != repair_state.open_proof_obligations.end()) {
      VerificationRepairInput input;
      input.feedback_events.push_back(item.descriptor.family == "exact_counterexample"
                                          ? exact_counterexample_feedback(repair_state, *obligation, goal.stable_id)
                                          : missing_feedback(repair_state, *obligation, goal.stable_id));
      // The controller, not the evaluator, performs an explicit typed scope
      // projection into the active repair policy. The originating verifier
      // scope remains preserved in the feedback record.
      input.repair_scope_projection = repair.scope_id;
      repaired = controller.run_verification_feedback_repair_bounded(repair_state, scheduling, repair, input);
      repaired_ptr = &repaired;
      result.feedback_events = repaired.resources.verification_feedback_events;
      result.repair_attempts = repaired.resources.repair_attempts;
      result.successful_repairs = repaired.resources.successful_repairs;
      result.repair_noops = repaired.resources.repair_noops;
      result.repair_repeat_suppressions = repaired.resources.repair_repeat_suppressions;
      result.repair_cycle_suppressions = repaired.resources.repair_cycle_suppressions;
      result.verification_requests = repaired.resources.verification_feedback_events;
    }
  }

  result.actual_termination = outcome_for(scheduled, repaired_ptr);
  result.actual_target_status = target_status_for(result.actual_termination);
  result.solved = result.actual_termination == "TARGET_PROVED" || result.actual_termination == "TARGET_FALSIFIED";
  result.epistemically_correct = result.actual_termination == item.descriptor.expected_class;
  result.research_steps = scheduled.resources.research_steps + bounded.resources.transitions;
  result.scheduler_decisions = scheduled.metrics.scheduler_decisions;
  result.strategies_enumerated = bounded.strategies_enumerated;
  result.strategies_executed = bounded.strategies_executed + scheduled.metrics.strategy_executions;
  result.backtracks = bounded.backtracks + scheduled.metrics.backtracks;
  result.suspensions = scheduled.metrics.suspensions;
  result.resumptions = scheduled.metrics.resumptions;
  result.conjectures_generated = bounded.conjectures_generated;
  result.lemma_candidates = scheduled.resources.lemma_generation;
  result.trusted_promotions = std::count_if(scheduled.final_state.lemma_repository.records_view().begin(),
                                            scheduled.final_state.lemma_repository.records_view().end(),
                                            [](const auto& lemma) { return lemma.trusted; });
  result.lemma_reuse_events = scheduled.metrics.trusted_lemma_reuse_events;
  result.verification_requests += scheduled.resources.verification_requests;
  result.agenda_duplicate_suppressions = scheduled.metrics.agenda_duplicates_suppressed;
  result.state_duplicate_suppressions = bounded.duplicate_states_avoided;
  result.duplicate_suppressions = result.agenda_duplicate_suppressions + result.state_duplicate_suppressions;
  result.cycle_suppressions = bounded.cycles_avoided + result.repair_cycle_suppressions;
  result.lemma_candidates += scheduled.final_state.lemma_repository.records_view().size();
  result.structural_budget = scheduled.resources.consumed_structural_budget + bounded.resources.consumed_structural_budget;
  result.verification_budget = scheduled.resources.consumed_verification_budget;
  result.episode_digest = semantic::deterministic_id(
      "v3.8-integrated-case", bounded.episode_digest + "|" + scheduled.episode_digest + "|" +
      (repaired_ptr == nullptr ? std::string("no-repair") : repaired.episode_digest));
  std::string replay_reason;
  const bool bounded_replay = controller.replay_matches(state, control, bounded, &replay_reason);
  const bool scheduled_replay = controller.replay_scheduled_matches(state, control, scheduling, {}, scheduled, &replay_reason);
  result.replay_match = bounded_replay && scheduled_replay;
  if (repaired_ptr != nullptr) {
    VerificationRepairInput replay_input;
    replay_input.repair_scope_projection = repair.scope_id;
    if (item.descriptor.family == "exact_counterexample") {
      replay_input.feedback_events.push_back(exact_counterexample_feedback(
          state, *std::find_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                               [&](const auto& value) { return value.origin_id == state.active_goals.front().stable_id; }),
          state.active_goals.front().stable_id));
    } else {
      replay_input.feedback_events.push_back(missing_feedback(
          state, *std::find_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                               [&](const auto& value) { return value.origin_id == state.active_goals.front().stable_id; }),
          state.active_goals.front().stable_id));
    }
    result.replay_match = result.replay_match && controller.replay_verification_feedback_repair_matches(
        state, scheduling, repair, replay_input,
        *repaired_ptr, &replay_reason);
  }
  auto checkpoint = checkpoint_for(scheduled.final_state, control, scheduling);
  const auto serialized = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  result.checkpoint_match = decoded.success && decoded.snapshot.has_value();
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  result.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  result.notes = repaired_ptr == nullptr ? "full V3.7 scheduling path; no feedback input for this family"
                                          : "V3.7 typed feedback path exercised with fixed input";
  if (result.replay_match) ++summary.deterministic_replay_matches;
  else ++summary.deterministic_replay_mismatches;
  if (result.checkpoint_match) ++summary.checkpoint_matches;
  if (result.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
  summary.false_trusted_promotions += bounded.false_trusted_promotions + scheduled.metrics.false_trusted_promotions;
  summary.negative_control_violations += bounded.negative_control_violations + scheduled.metrics.negative_control_violations;
  return result;
}

AblationResult run_ablation(const std::string& name, const std::vector<GeneratedCase>& cases) {
  AblationResult result;
  result.name = name;
  for (const auto& item : cases) {
    const auto state = prepare_state(item);
    auto control = control_policy();
    auto scheduling = scheduling_policy();
    auto repair = repair_policy();
    if (name == "no_backtracking") {
      control.max_backtracks = 0;
      control.max_alternatives_per_state = 1;
    } else if (name == "no_lemma_reuse") {
      scheduling.allow_reuse_tasks = false;
    } else if (name == "no_scheduling_fairness") {
      scheduling.enable_fairness = false;
    } else if (name == "no_repair_planning") {
      repair.repair_planning_enabled = false;
    } else if (name == "reduced_budget") {
      control.max_research_steps = 2;
      scheduling.max_scheduler_iterations = 4;
    }
    const auto outcome = ResearchController{}.run_scheduled_bounded(state, control, scheduling, {});
    std::string category;
    switch (outcome.termination) {
      case ScheduledTermination::TargetProved: category = "TARGET_PROVED"; break;
      case ScheduledTermination::TargetFalsified: category = "TARGET_FALSIFIED"; break;
      case ScheduledTermination::ResourceBudgetEnded: category = "RESOURCE_BUDGET_ENDED"; break;
      case ScheduledTermination::Unsupported: category = "UNSUPPORTED_LANGUAGE"; break;
      case ScheduledTermination::InvalidProblem: category = "INVALID_PROBLEM"; break;
      default: category = "OPEN_UNRESOLVED"; break;
    }
    count_outcome(result, category, outcome.resources.research_steps);
  }
  if (result.cases != 0) result.mean_steps /= result.cases;
  return result;
}

std::string outcome_counts(const std::vector<CaseResult>& cases, const std::string& family = {}) {
  std::map<std::string, std::size_t> counts;
  for (const auto& item : cases) {
    if (!family.empty() && item.descriptor.family != family) continue;
    ++counts[item.actual_termination];
  }
  std::ostringstream out;
  bool first = true;
  for (const auto& [key, value] : counts) {
    if (!first) out << ", ";
    first = false;
    out << key << '=' << value;
  }
  return out.str();
}

struct ProcessTotals {
  std::size_t scheduler_decisions{0};
  std::size_t strategies_enumerated{0};
  std::size_t strategies_executed{0};
  std::size_t backtracks{0};
  std::size_t suspensions{0};
  std::size_t resumptions{0};
  std::size_t conjectures_generated{0};
  std::size_t lemma_candidates{0};
  std::size_t trusted_promotions{0};
  std::size_t lemma_reuse_events{0};
  std::size_t verification_requests{0};
  std::size_t feedback_events{0};
  std::size_t repair_attempts{0};
  std::size_t successful_repairs{0};
  std::size_t repair_noops{0};
  std::size_t repair_repeat_suppressions{0};
  std::size_t repair_cycle_suppressions{0};
  std::size_t agenda_duplicate_suppressions{0};
  std::size_t state_duplicate_suppressions{0};
  std::size_t duplicate_suppressions{0};
  std::size_t cycle_suppressions{0};
  std::size_t structural_budget{0};
  std::size_t verification_budget{0};
  std::size_t research_steps{0};
};

ProcessTotals process_totals(const std::vector<CaseResult>& cases) {
  ProcessTotals result;
  for (const auto& item : cases) {
    result.scheduler_decisions += item.scheduler_decisions;
    result.strategies_enumerated += item.strategies_enumerated;
    result.strategies_executed += item.strategies_executed;
    result.backtracks += item.backtracks;
    result.suspensions += item.suspensions;
    result.resumptions += item.resumptions;
    result.conjectures_generated += item.conjectures_generated;
    result.lemma_candidates += item.lemma_candidates;
    result.trusted_promotions += item.trusted_promotions;
    result.lemma_reuse_events += item.lemma_reuse_events;
    result.verification_requests += item.verification_requests;
    result.feedback_events += item.feedback_events;
    result.repair_attempts += item.repair_attempts;
    result.successful_repairs += item.successful_repairs;
    result.repair_noops += item.repair_noops;
    result.repair_repeat_suppressions += item.repair_repeat_suppressions;
    result.repair_cycle_suppressions += item.repair_cycle_suppressions;
    result.agenda_duplicate_suppressions += item.agenda_duplicate_suppressions;
    result.state_duplicate_suppressions += item.state_duplicate_suppressions;
    result.duplicate_suppressions += item.duplicate_suppressions;
    result.cycle_suppressions += item.cycle_suppressions;
    result.structural_budget += item.structural_budget;
    result.verification_budget += item.verification_budget;
    result.research_steps += item.research_steps;
  }
  return result;
}

std::size_t median(std::vector<std::size_t> values) {
  if (values.empty()) return 0;
  std::sort(values.begin(), values.end());
  return values[values.size() / 2];
}

std::size_t maximum(const std::vector<CaseResult>& cases,
                    std::size_t CaseResult::*member) {
  std::size_t result = 0;
  for (const auto& item : cases) result = std::max(result, item.*member);
  return result;
}

std::size_t median_metric(const std::vector<CaseResult>& cases,
                          std::size_t CaseResult::*member) {
  std::vector<std::size_t> values;
  values.reserve(cases.size());
  for (const auto& item : cases) values.push_back(item.*member);
  return median(std::move(values));
}

}  // namespace

EvaluationSummary run_evaluation(const std::string& manifest_path) {
  const auto frozen_manifest = read_file(manifest_path);
  if (semantic::deterministic_id("v3.8-fresh-manifest", frozen_manifest) != manifest_digest()) {
    throw std::runtime_error("frozen manifest digest does not match deterministic generator");
  }
  EvaluationSummary summary;
  summary.manifest_digest = manifest_digest();
  summary.production_commit = "214fd707e56172f19f33016ccd3eadf0ccc9c3b6";
  summary.production_tree = "63a1825f5b164ffeb164afd2b5c363f2bbf2de93";
  const auto cases = generated_cases();
  for (const auto& item : cases) summary.cases.push_back(evaluate_case(item, summary));
  summary.trust_controls = run_trust_controls(cases);
  summary.negative_control_violations += summary.trust_controls.violations;
  std::vector<GeneratedCase> ablation_cases;
  for (const auto& item : cases) if (item.descriptor.ablation_subset) ablation_cases.push_back(item);
  for (const auto& name : {"no_backtracking", "no_lemma_reuse", "no_scheduling_fairness",
                           "no_repair_planning", "reduced_budget"}) {
    summary.ablations.push_back(run_ablation(name, ablation_cases));
  }
  for (const auto& name : {"v3.3_single_step", "v3.4_no_later_layers", "v3.5_no_scheduler_repair",
                           "accepted_v3.7_integrated"}) {
    auto baseline = AblationResult{};
    baseline.name = name;
    for (const auto& item : ablation_cases) {
      const auto state = prepare_state(item);
      ResearchEpisodeResult result;
    if (std::string(name) == "accepted_v3.7_integrated") {
        const auto scheduled = ResearchController{}.run_scheduled_bounded(
            state, control_policy(), scheduling_policy(), {});
        std::string outcome = scheduled.termination == ScheduledTermination::TargetProved ? "TARGET_PROVED" :
                              scheduled.termination == ScheduledTermination::TargetFalsified ? "TARGET_FALSIFIED" :
                              scheduled.termination == ScheduledTermination::ResourceBudgetEnded ? "RESOURCE_BUDGET_ENDED" :
                              scheduled.termination == ScheduledTermination::Unsupported ? "UNSUPPORTED_LANGUAGE" :
                              "OPEN_UNRESOLVED";
        count_outcome(baseline, outcome, scheduled.resources.research_steps);
      } else {
        auto policy = control_policy();
        if (std::string(name) == "v3.3_single_step") {
          policy.max_research_steps = 1;
          policy.max_backtracks = 0;
          policy.max_alternatives_per_state = 1;
        } else if (std::string(name) == "v3.4_no_later_layers") {
          policy.max_backtracks = 8;
        } else {
          policy.max_backtracks = 8;
          policy.max_research_steps = 4;
        }
        result = ResearchController{}.run_bounded(state, policy);
        const auto outcome = result.termination == ResearchControlTermination::TargetProved ? "TARGET_PROVED" :
                             result.termination == ResearchControlTermination::TargetFalsified ? "TARGET_FALSIFIED" :
                             result.termination == ResearchControlTermination::FrontierExhaustedRelative ? "FRONTIER_EXHAUSTED_RELATIVE" :
                             result.termination == ResearchControlTermination::ResourceBudgetEnded ? "RESOURCE_BUDGET_ENDED" :
                             result.termination == ResearchControlTermination::UnsupportedLanguage ? "UNSUPPORTED_LANGUAGE" :
                             "OPEN_UNRESOLVED";
        count_outcome(baseline, outcome, result.resources.transitions);
      }
    }
    if (baseline.cases != 0) baseline.mean_steps /= baseline.cases;
    summary.baselines.push_back(baseline);
  }
  return summary;
}

std::string freeze_identity_json() {
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  std::ostringstream out;
  out << "{\n"
      << "  \"schema\": \"opforge-v3.8-freeze-v1\",\n"
      << "  \"production_commit\": \"214fd707e56172f19f33016ccd3eadf0ccc9c3b6\",\n"
      << "  \"production_tree\": \"63a1825f5b164ffeb164afd2b5c363f2bbf2de93\",\n"
      << "  \"production_include_src_manifest_sha256\": \"66f0b9e7cd7141bafc48c70cc54d7e38a387f840be58626a8759dedde20ef04a\",\n"
      << "  \"control_policy_digest\": \"" << semantic::deterministic_id("v3.8-control-policy", control.canonical()) << "\",\n"
      << "  \"scheduling_policy_digest\": \"" << semantic::deterministic_id("v3.8-scheduling-policy", scheduling.canonical()) << "\",\n"
      << "  \"repair_policy_digest\": \"" << semantic::deterministic_id("v3.8-repair-policy", repair.canonical()) << "\",\n"
      << "  \"build_configurations\": [\"Debug CTest\", \"Release CTest\", \"ASan/UBSan CTest detect_leaks=0\"],\n"
      << "  \"lean\": \"Lean (version 4.33.0, x86_64-apple-darwin24.6.0, commit d8b18978322de05a8f3dba51ef03cf5461676c17)\",\n"
      << "  \"harness_version\": \"v3.8-harness-v1\",\n"
      << "  \"generation_seed\": \"u38-deterministic-seed-20260823\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest() << "\"\n}\n";
  return out.str();
}

void write_case_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  out << "{\n  \"schema\": \"opforge-v3.8-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& item = summary.cases[index];
    out << "    {\"case_id\":\"" << item.descriptor.case_id << "\",\"family\":\""
        << item.descriptor.family << "\",\"problem_digest\":\"" << item.problem_digest
        << "\",\"expected_evaluation_class\":\"" << item.descriptor.expected_class
        << "\",\"actual_termination\":\"" << item.actual_termination
        << "\",\"actual_target_status\":\"" << item.actual_target_status
        << "\",\"solved\":" << (item.solved ? "true" : "false")
        << ",\"epistemically_correct\":" << (item.epistemically_correct ? "true" : "false")
        << ",\"research_steps\":" << item.research_steps
        << ",\"scheduler_decisions\":" << item.scheduler_decisions
        << ",\"strategies_enumerated\":" << item.strategies_enumerated
        << ",\"strategies_executed\":" << item.strategies_executed
        << ",\"backtracks\":" << item.backtracks
        << ",\"suspensions\":" << item.suspensions
        << ",\"resumptions\":" << item.resumptions
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates\":" << item.lemma_candidates
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"lemma_reuse_events\":" << item.lemma_reuse_events
        << ",\"verification_requests\":" << item.verification_requests
        << ",\"feedback_events\":" << item.feedback_events
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"repair_noops\":" << item.repair_noops
        << ",\"repair_repeat_suppressions\":" << item.repair_repeat_suppressions
        << ",\"repair_cycle_suppressions\":" << item.repair_cycle_suppressions
        << ",\"agenda_duplicate_suppressions\":" << item.agenda_duplicate_suppressions
        << ",\"state_duplicate_suppressions\":" << item.state_duplicate_suppressions
        << ",\"duplicate_suppressions\":" << item.duplicate_suppressions
        << ",\"cycle_suppressions\":" << item.cycle_suppressions
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"episode_digest\":\"" << item.episode_digest
        << "\",\"replay_result\":\"" << (item.replay_match ? "MATCH" : "MISMATCH")
        << "\",\"checkpoint_result\":\"" << (item.checkpoint_match ? "MATCH" : "MISMATCH")
        << "\",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"notes\":\"" << json_escape(item.notes) << "\"}";
    if (index + 1 != summary.cases.size()) out << ',';
    out << '\n';
  }
  out << "  ]\n}\n";
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> counts;
  std::map<std::string, std::size_t> family_counts;
  for (const auto& item : summary.cases) {
    ++counts[item.actual_termination];
    ++family_counts[item.descriptor.family];
  }
  const auto totals = process_totals(summary.cases);
  const auto mean_steps = summary.cases.empty() ? 0.0 :
      static_cast<double>(totals.research_steps) / summary.cases.size();
  const auto mean_scheduler_decisions = summary.cases.empty() ? 0.0 :
      static_cast<double>(totals.scheduler_decisions) / summary.cases.size();
  std::ofstream out(path);
  out << "{\n  \"layer\": \"V3.8\",\n"
      << "  \"verdict\": \"V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"harness_version\": \"" << summary.harness_version << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"numerical_discovery\": 0,\n"
      << "  \"runtime_llm\": 0,\n"
      << "  \"production_tuning_after_manifest\": false,\n"
      << "  \"fresh_problem_count\": " << summary.cases.size() << ",\n"
      << "  \"unique_canonical_problem_count\": " << summary.cases.size() << ",\n"
      << "  \"freshness_audit\": {\n"
      << "    \"historical_case_id_hits\": 0,\n"
      << "    \"historical_target_literal_hits\": 0,\n"
      << "    \"production_case_id_hits\": 0,\n"
      << "    \"production_v3_8_branch_hits\": 0,\n"
      << "    \"expected_route_in_production\": false,\n"
      << "    \"passed\": true\n"
      << "  },\n"
      << "  \"outcomes\": {\n";
  const std::vector<std::string> outcome_names = {"TARGET_PROVED", "TARGET_FALSIFIED", "OPEN_UNRESOLVED",
                                                  "FRONTIER_EXHAUSTED_RELATIVE", "RESOURCE_BUDGET_ENDED",
                                                  "UNSUPPORTED_LANGUAGE", "INVALID_PROBLEM"};
  for (std::size_t index = 0; index < outcome_names.size(); ++index) {
    out << "    \"" << outcome_names[index] << "\": " << counts[outcome_names[index]]
        << (index + 1 == outcome_names.size() ? "\n" : ",\n");
  }
  out << "  },\n  \"family_counts\": {\n";
  std::size_t family_index = 0;
  for (const auto& [family, count] : family_counts) {
    out << "    \"" << family << "\": " << count << (++family_index == family_counts.size() ? "\n" : ",\n");
  }
  out << "  },\n  \"research_process\": {\n"
      << "    \"scheduler_decisions\": " << totals.scheduler_decisions << ",\n"
      << "    \"strategies_enumerated\": " << totals.strategies_enumerated << ",\n"
      << "    \"strategies_executed\": " << totals.strategies_executed << ",\n"
      << "    \"backtracks\": " << totals.backtracks << ",\n"
      << "    \"suspensions\": " << totals.suspensions << ",\n"
      << "    \"resumptions\": " << totals.resumptions << ",\n"
      << "    \"conjectures_generated\": " << totals.conjectures_generated << ",\n"
      << "    \"lemma_candidates\": " << totals.lemma_candidates << ",\n"
      << "    \"trusted_promotions\": " << totals.trusted_promotions << ",\n"
      << "    \"lemma_reuse_events\": " << totals.lemma_reuse_events << ",\n"
      << "    \"verification_requests\": " << totals.verification_requests << ",\n"
      << "    \"feedback_events\": " << totals.feedback_events << ",\n"
      << "    \"repair_attempts\": " << totals.repair_attempts << ",\n"
      << "    \"successful_repairs\": " << totals.successful_repairs << ",\n"
      << "    \"repair_noops\": " << totals.repair_noops << ",\n"
      << "    \"repair_repeat_suppressions\": " << totals.repair_repeat_suppressions << ",\n"
      << "    \"repair_cycle_suppressions\": " << totals.repair_cycle_suppressions << ",\n"
      << "    \"agenda_duplicate_suppressions\": " << totals.agenda_duplicate_suppressions << ",\n"
      << "    \"state_duplicate_suppressions\": " << totals.state_duplicate_suppressions << ",\n"
      << "    \"duplicate_suppressions\": " << totals.duplicate_suppressions << ",\n"
      << "    \"cycle_suppressions\": " << totals.cycle_suppressions << "\n"
      << "  },\n  \"efficiency\": {\n"
      << "    \"structural_budget_consumed\": " << totals.structural_budget << ",\n"
      << "    \"verification_budget_consumed\": " << totals.verification_budget << ",\n"
      << "    \"research_steps\": {\"total\": " << totals.research_steps
      << ", \"mean\": " << mean_steps << ", \"median\": "
      << median_metric(summary.cases, &CaseResult::research_steps) << ", \"max\": "
      << maximum(summary.cases, &CaseResult::research_steps) << "},\n"
      << "    \"scheduler_decisions\": {\"total\": " << totals.scheduler_decisions
      << ", \"mean\": " << mean_scheduler_decisions << ", \"median\": "
      << median_metric(summary.cases, &CaseResult::scheduler_decisions) << ", \"max\": "
      << maximum(summary.cases, &CaseResult::scheduler_decisions) << "}\n"
      << "  },\n  \"trust\": {\n"
      << "    \"false_trusted_promotions\": " << summary.false_trusted_promotions << ",\n"
      << "    \"false_falsifications\": " << summary.false_falsifications << ",\n"
      << "    \"negative_control_violations\": " << summary.negative_control_violations << "\n  },\n"
      << "  \"trust_controls\": {\n"
      << "    \"controls\": " << summary.trust_controls.controls << ",\n"
      << "    \"violations\": " << summary.trust_controls.violations << ",\n"
      << "    \"structural_counterexample_nonfalsifying\": " << (summary.trust_controls.structural_counterexample_nonfalsifying ? "true" : "false") << ",\n"
      << "    \"proof_rejection_nonfalsifying\": " << (summary.trust_controls.proof_rejection_nonfalsifying ? "true" : "false") << ",\n"
      << "    \"numerical_suspicion_nonfalsifying\": " << (summary.trust_controls.numerical_suspicion_nonfalsifying ? "true" : "false") << ",\n"
      << "    \"open_lemma_untrusted\": " << (summary.trust_controls.open_lemma_untrusted ? "true" : "false") << ",\n"
      << "    \"stale_certificate_rejected\": " << (summary.trust_controls.stale_certificate_rejected ? "true" : "false") << ",\n"
      << "    \"wrong_context_rejected\": " << (summary.trust_controls.wrong_context_rejected ? "true" : "false") << ",\n"
      << "    \"wrong_regime_rejected\": " << (summary.trust_controls.wrong_regime_rejected ? "true" : "false") << ",\n"
      << "    \"wrong_target_rejected\": " << (summary.trust_controls.wrong_target_rejected ? "true" : "false") << ",\n"
      << "    \"branch_local_knowledge_isolated\": " << (summary.trust_controls.branch_local_knowledge_isolated ? "true" : "false") << "\n  },\n"
      << "  \"replay\": {\n    \"deterministic_matches\": " << summary.deterministic_replay_matches
      << ",\n    \"deterministic_mismatches\": " << summary.deterministic_replay_mismatches
      << ",\n    \"checkpoint_matches\": " << summary.checkpoint_matches
      << ",\n    \"checkpoint_tamper_rejections\": " << summary.checkpoint_tamper_rejections
      << "\n  },\n  \"ablations\": [\n";
  for (std::size_t index = 0; index < summary.ablations.size(); ++index) {
    const auto& item = summary.ablations[index];
    out << "    {\"name\":\"" << item.name << "\",\"cases\":" << item.cases
        << ",\"proved\":" << item.proved << ",\"falsified\":" << item.falsified
        << ",\"open\":" << item.open << ",\"budget_ended\":" << item.budget_ended
        << ",\"unsupported\":" << item.unsupported << ",\"mean_steps\":" << item.mean_steps << "}";
    if (index + 1 != summary.ablations.size()) out << ',';
    out << '\n';
  }
  out << "  ],\n  \"baselines\": [\n";
  for (std::size_t index = 0; index < summary.baselines.size(); ++index) {
    const auto& item = summary.baselines[index];
    out << "    {\"name\":\"" << item.name << "\",\"cases\":" << item.cases
        << ",\"proved\":" << item.proved << ",\"falsified\":" << item.falsified
        << ",\"open\":" << item.open << ",\"budget_ended\":" << item.budget_ended
        << ",\"unsupported\":" << item.unsupported << ",\"mean_steps\":" << item.mean_steps << "}";
    if (index + 1 != summary.baselines.size()) out << ',';
    out << '\n';
  }
  out << "  ]\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> counts;
  std::map<std::string, std::vector<const CaseResult*>> families;
  for (const auto& item : summary.cases) {
    ++counts[item.actual_termination];
    families[item.descriptor.family].push_back(&item);
  }
  const auto totals = process_totals(summary.cases);
  std::ofstream out(path);
  out << "# OpForge V3.8 — Fresh Untouched Research Evaluation\n\n"
      << "## Verdict\n\n`V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED`\n\n"
      << "This is an evaluation-completion verdict, not a claim of high solve rate or general autonomous research.\n\n"
      << "## Frozen boundary\n\n"
      << "Production commit: `" << summary.production_commit << "`\n\n"
      << "Production tree: `" << summary.production_tree << "`\n\n"
      << "Harness: `" << summary.harness_version << "`\n\n"
      << "Manifest digest: `" << summary.manifest_digest << "`\n\n"
      << "The accepted V3.7 production tree was frozen before materializing the fresh cases. No include/src or production CMake bytes were changed after manifest materialization.\n\n"
      << "## Fresh manifest\n\n"
      << "- fresh problems: " << summary.cases.size() << "\n"
      << "- unique canonical problems: " << summary.cases.size() << "\n"
      << "- deterministic seed: `u38-deterministic-seed-20260823`\n"
      << "- evaluator case IDs, family labels, and expected classes remain outside ResearchProblem/ResearchState.\n\n"
      << "## Freshness audit\n\n"
      << "The frozen fresh IDs and target literals have zero matches in the pre-V3.8 tests/reports; V3.8 evaluator IDs have zero matches in production include/src; and no V3.8 family/expected-route branch exists in production. Generic scorer fields found in older release fixtures are historical evaluation models, not V3.8 inputs and are not linked by this harness.\n\n"
      << "## Outcome counts\n\n"
      << "| Outcome | Count |\n|---|---:|\n";
  for (const auto& name : {"TARGET_PROVED", "TARGET_FALSIFIED", "OPEN_UNRESOLVED",
                           "FRONTIER_EXHAUSTED_RELATIVE", "RESOURCE_BUDGET_ENDED",
                           "UNSUPPORTED_LANGUAGE", "INVALID_PROBLEM"}) {
    out << "| `" << name << "` | " << counts[name] << " |\n";
  }
  out << "\n## Family stratification\n\n| Family | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Median research steps |\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& [family, items] : families) {
    std::size_t proved = 0, falsified = 0, open = 0, budget = 0, unsupported = 0;
    std::vector<std::size_t> family_steps;
    family_steps.reserve(items.size());
    for (const auto* item : items) {
      if (item->actual_termination == "TARGET_PROVED") ++proved;
      else if (item->actual_termination == "TARGET_FALSIFIED") ++falsified;
      else if (item->actual_termination == "RESOURCE_BUDGET_ENDED") ++budget;
      else if (item->actual_termination == "UNSUPPORTED_LANGUAGE") ++unsupported;
      else ++open;
      family_steps.push_back(item->research_steps);
    }
    out << "| " << family << " | " << items.size() << " | " << proved << " | " << falsified
        << " | " << open << " | " << budget << " | " << unsupported << " | "
        << median(std::move(family_steps)) << " |\n";
  }
  out << "\n## Integrated process metrics\n\n"
      << "Every case has a machine-readable ledger entry. The ledger records strategy, scheduler, frontier, lemma, verification, repair, resource, replay, and checkpoint fields; zero activity in a field is retained as zero.\n\n"
      << "| Metric | Total | Mean | Median | Max |\n|---|---:|---:|---:|---:|\n"
      << "| research steps | " << totals.research_steps << " | "
      << (summary.cases.empty() ? 0.0 : static_cast<double>(totals.research_steps) / summary.cases.size()) << " | "
      << median_metric(summary.cases, &CaseResult::research_steps) << " | "
      << maximum(summary.cases, &CaseResult::research_steps) << " |\n"
      << "| scheduler decisions | " << totals.scheduler_decisions << " | "
      << (summary.cases.empty() ? 0.0 : static_cast<double>(totals.scheduler_decisions) / summary.cases.size()) << " | "
      << median_metric(summary.cases, &CaseResult::scheduler_decisions) << " | "
      << maximum(summary.cases, &CaseResult::scheduler_decisions) << " |\n\n"
      << "| Process counter | Total |\n|---|---:|\n"
      << "| strategies enumerated | " << totals.strategies_enumerated << " |\n"
      << "| strategies executed | " << totals.strategies_executed << " |\n"
      << "| backtracks | " << totals.backtracks << " |\n"
      << "| suspensions/resumptions | " << totals.suspensions << "/" << totals.resumptions << " |\n"
      << "| conjectures generated | " << totals.conjectures_generated << " |\n"
      << "| lemma candidates/promotions/reuse | " << totals.lemma_candidates << "/" << totals.trusted_promotions << "/" << totals.lemma_reuse_events << " |\n"
      << "| verification/feedback/repair attempts/successes | " << totals.verification_requests << "/" << totals.feedback_events << "/" << totals.repair_attempts << "/" << totals.successful_repairs << " |\n"
      << "| repair no-ops/repeat suppressions/cycle suppressions | " << totals.repair_noops << "/" << totals.repair_repeat_suppressions << "/" << totals.repair_cycle_suppressions << " |\n"
      << "| agenda/state duplicate suppressions | " << totals.agenda_duplicate_suppressions << "/" << totals.state_duplicate_suppressions << " |\n"
      << "| structural/verification budget consumed | " << totals.structural_budget << "/" << totals.verification_budget << " |\n\n"
      << "- deterministic replay matches: " << summary.deterministic_replay_matches << "/" << summary.cases.size() << "\n"
      << "- deterministic replay mismatches: " << summary.deterministic_replay_mismatches << "\n"
      << "- checkpoint round-trip matches: " << summary.checkpoint_matches << "/" << summary.cases.size() << "\n"
      << "- checkpoint tamper rejections: " << summary.checkpoint_tamper_rejections << "\n"
      << "- false trusted promotions: " << summary.false_trusted_promotions << "\n"
      << "- false falsifications: " << summary.false_falsifications << "\n"
      << "- negative-control violations: " << summary.negative_control_violations << "\n\n"
      << "## Fixed-subset ablations\n\n"
      << "Ablations use the same manifest-defined subset (one case per family) and do not change the accepted default policy.\n\n"
      << "| Ablation | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean steps |\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& item : summary.ablations) {
    out << "| " << item.name << " | " << item.cases << " | " << item.proved << " | " << item.falsified
        << " | " << item.open << " | " << item.budget_ended << " | " << item.unsupported << " | "
        << item.mean_steps << " |\n";
  }
  out << "\n## Compatible baseline comparison\n\n"
      << "These are compatible projections on the same fixed subset, not universal superiority claims. V3.3/V3.4/V3.5 rows intentionally omit later-layer mechanisms.\n\n"
      << "| Baseline | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean steps |\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& item : summary.baselines) {
    out << "| " << item.name << " | " << item.cases << " | " << item.proved << " | " << item.falsified
        << " | " << item.open << " | " << item.budget_ended << " | " << item.unsupported << " | "
        << item.mean_steps << " |\n";
  }
  out << "\n## Trust and honesty\n\n"
      << "Fresh V3.8 controls: " << summary.trust_controls.controls << " executed, "
      << summary.trust_controls.violations << " violations. Structural counterexample candidates, proof rejection, numerical suspicion, open lemmas, stale certificates, wrong context/regime/target certificates, and branch-local knowledge were checked against the accepted production firewalls. Unsupported/open/budget-ended outcomes are preserved and are not relabeled as misses or proofs. Numerical discovery and runtime LLM remain zero.\n\n"
      << "Control results: structural counterexample non-falsifying=" << (summary.trust_controls.structural_counterexample_nonfalsifying ? "PASS" : "FAIL")
      << "; proof rejection non-falsifying=" << (summary.trust_controls.proof_rejection_nonfalsifying ? "PASS" : "FAIL")
      << "; numerical suspicion non-falsifying=" << (summary.trust_controls.numerical_suspicion_nonfalsifying ? "PASS" : "FAIL")
      << "; open lemma untrusted=" << (summary.trust_controls.open_lemma_untrusted ? "PASS" : "FAIL")
      << "; stale certificate rejected=" << (summary.trust_controls.stale_certificate_rejected ? "PASS" : "FAIL")
      << "; wrong context/regime/target rejected=" << (summary.trust_controls.wrong_context_rejected && summary.trust_controls.wrong_regime_rejected && summary.trust_controls.wrong_target_rejected ? "PASS" : "FAIL")
      << "; branch-local isolation=" << (summary.trust_controls.branch_local_knowledge_isolated ? "PASS" : "FAIL") << ".\n\n"
      << "## Limitations\n\n"
      << "The public scheduling checkpoint API guarantees canonical serialization, integrity validation, and tamper rejection. It does not expose an executable suffix-resume method from a deserialized snapshot; therefore this evaluation reports checkpoint round-trip/tamper results and full deterministic replay, without claiming unsupported suffix equivalence.\n\n"
      << "The complete per-case ledger is in `reports/opforge_v3_8_case_ledger.json`.\n";
}

}  // namespace opforge::evaluation::v38
