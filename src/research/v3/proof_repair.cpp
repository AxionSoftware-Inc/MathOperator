#include "opforge/research/v3/proof_repair.hpp"

#include "opforge/research/v3/state.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string values(std::string tag, const std::vector<T>& input, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(input.size());
  for (const auto& item : input) result.push_back(function(item));
  return list(std::move(tag), std::move(result), sort_values);
}

const GoalRecord* matching_goal(const ResearchState& state, const VerificationFeedback& feedback) {
  if (!feedback.goal_id.empty()) {
    const auto find = [&](const auto& goals) -> const GoalRecord* {
      const auto found = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
        return goal.stable_id == feedback.goal_id;
      });
      return found == goals.end() ? nullptr : &*found;
    };
    if (const auto* goal = find(state.active_goals)) return goal;
    if (const auto* goal = find(state.unresolved_goals)) return goal;
    if (const auto* goal = find(state.solved_goals)) return goal;
  }
  if (!feedback.affected_identity.empty()) {
    const auto found = std::find_if(state.active_goals.begin(), state.active_goals.end(),
                                    [&](const auto& goal) { return goal.stable_id == feedback.affected_identity; });
    if (found != state.active_goals.end()) return &*found;
    const auto unresolved = std::find_if(state.unresolved_goals.begin(), state.unresolved_goals.end(),
                                         [&](const auto& goal) { return goal.stable_id == feedback.affected_identity; });
    if (unresolved != state.unresolved_goals.end()) return &*unresolved;
  }
  if (!state.active_goals.empty()) return &state.active_goals.front();
  if (!state.unresolved_goals.empty()) return &state.unresolved_goals.front();
  return nullptr;
}

ProofRepairActionKind action_kind(VerificationFeedbackKind kind) {
  switch (kind) {
    case VerificationFeedbackKind::ObligationDischarged: return ProofRepairActionKind::RouteDischargedObligation;
    case VerificationFeedbackKind::CounterexampleFound: return ProofRepairActionKind::ValidateExactCounterexample;
    case VerificationFeedbackKind::MissingPremise: return ProofRepairActionKind::OpenMissingPremise;
    case VerificationFeedbackKind::UnsupportedFormalFragment:
      return ProofRepairActionKind::IsolateUnsupportedObligation;
    case VerificationFeedbackKind::TypeMismatch: return ProofRepairActionKind::StructuralTypeRepair;
    case VerificationFeedbackKind::BackendTimeout:
    case VerificationFeedbackKind::BackendUnavailable:
    case VerificationFeedbackKind::TimeoutOrBackendUnavailable:
      return ProofRepairActionKind::SuspendBackendVerification;
    case VerificationFeedbackKind::ProofRejected: return ProofRepairActionKind::ReplanRejectedProof;
  }
  return ProofRepairActionKind::ReplanRejectedProof;
}

bool policy_allows(ProofRepairActionKind kind, const ProofRepairPolicy& policy) {
  switch (kind) {
    case ProofRepairActionKind::StructuralTypeRepair: return policy.allow_type_repairs;
    case ProofRepairActionKind::IsolateUnsupportedObligation: return policy.allow_unsupported_isolation;
    case ProofRepairActionKind::SuspendBackendVerification: return policy.allow_backend_suspend;
    default: return true;
  }
}

}  // namespace

const char* to_string(ProofRepairActionKind value) {
  switch (value) {
    case ProofRepairActionKind::OpenMissingPremise: return "open_missing_premise";
    case ProofRepairActionKind::ReplanRejectedProof: return "replan_rejected_proof";
    case ProofRepairActionKind::StructuralTypeRepair: return "structural_type_repair";
    case ProofRepairActionKind::IsolateUnsupportedObligation: return "isolate_unsupported_obligation";
    case ProofRepairActionKind::SuspendBackendVerification: return "suspend_backend_verification";
    case ProofRepairActionKind::ValidateExactCounterexample: return "validate_exact_counterexample";
    case ProofRepairActionKind::RouteDischargedObligation: return "route_discharged_obligation";
  }
  return "unknown";
}

const char* to_string(ProofRepairReadiness value) {
  switch (value) {
    case ProofRepairReadiness::Planned: return "planned";
    case ProofRepairReadiness::Ready: return "ready";
    case ProofRepairReadiness::Blocked: return "blocked";
    case ProofRepairReadiness::Suspended: return "suspended";
    case ProofRepairReadiness::Completed: return "completed";
    case ProofRepairReadiness::Suppressed: return "suppressed";
    case ProofRepairReadiness::Invalidated: return "invalidated";
  }
  return "unknown";
}

std::string RepairResourceUsage::canonical() const {
  return list("repair_resources", {std::to_string(verification_feedback_events),
                                    std::to_string(repair_plans_created), std::to_string(repair_attempts),
                                    std::to_string(successful_repairs), std::to_string(repair_noops),
                                    std::to_string(repair_repeat_suppressions),
                                    std::to_string(repair_cycle_suppressions),
                                    std::to_string(repair_suspensions), std::to_string(backend_retry_events),
                                    std::to_string(exact_counterexample_events),
                                    std::to_string(repair_budget_exhausted)}, false);
}

bool RepairResourceUsage::empty() const {
  return verification_feedback_events == 0 && repair_plans_created == 0 && repair_attempts == 0 &&
         successful_repairs == 0 && repair_noops == 0 && repair_repeat_suppressions == 0 &&
         repair_cycle_suppressions == 0 && repair_suspensions == 0 && backend_retry_events == 0 &&
         exact_counterexample_events == 0 && repair_budget_exhausted == 0;
}

bool ProofRepairPolicy::valid(std::string* reason) const {
  const auto reject = [&](const std::string& message) {
    if (reason) *reason = message;
    return false;
  };
  if (max_feedback_events == 0 || max_repair_plans == 0 || max_repair_attempts == 0 || max_scheduler_iterations == 0) {
    return reject("V3.7 repair bounds must be positive");
  }
  if (scope_id.empty()) return reject("V3.7 repair scope must be declared");
  return true;
}

std::string ProofRepairPolicy::canonical() const {
  return list("proof_repair_policy", {std::to_string(max_feedback_events), std::to_string(max_repair_plans),
                                       std::to_string(max_repair_attempts), std::to_string(max_backend_retries),
                                       std::to_string(max_scheduler_iterations),
                                       feedback_projection_enabled ? "projection" : "no_projection",
                                       repair_planning_enabled ? "planning" : "no_planning",
                                       allow_type_repairs ? "type_repair" : "no_type_repair",
                                       allow_unsupported_isolation ? "unsupported_isolation" : "no_isolation",
                                       allow_backend_suspend ? "backend_suspend" : "no_backend_suspend", scope_id}, false);
}

std::string ProofRepairAction::identity_canonical() const {
  std::vector<std::string> fields = {feedback_id, goal_id, obligation_id, to_string(kind),
                                     context.canonical(), regime.canonical(), scope_id,
                                     values("assumptions", assumption_scope,
                                            [](const auto& value) { return value; }),
                                     values("dependencies", dependency_ids,
                                            [](const auto& value) { return value; })};
  if (!feedback_scope_id.empty()) fields.push_back(feedback_scope_id);
  if (generated_obligation.has_value()) fields.push_back(generated_obligation->target.canonical());
  return list("proof_repair_identity", std::move(fields), false);
}

void ProofRepairAction::refresh_id() {
  stable_id = semantic::deterministic_id("v3.7-proof-repair-action", identity_canonical());
}

std::string ProofRepairAction::canonical() const {
  return list("proof_repair_action", {stable_id, identity_canonical(), to_string(readiness),
                                      generated_obligation ? generated_obligation->canonical() : "none",
                                      rationale, std::to_string(attempt), std::to_string(scheduler_iteration)}, false);
}

bool ProofRepairPlanner::is_repeat(const ResearchState& state, const ProofRepairAction& action) {
  return std::any_of(state.repair_history.begin(), state.repair_history.end(),
                     [&](const auto& existing) { return existing.identity_canonical() == action.identity_canonical(); });
}

bool ProofRepairPlanner::is_cycle(const ResearchState& state, const ProofRepairAction& action) {
  // Legacy same-scope repair episodes retain their historical lifecycle
  // duplicate/no-op behavior. Cycle classification is enabled only after an
  // explicit cross-scope controller projection, where provenance makes the
  // cycle boundary observable.
  if (action.feedback_scope_id.empty() || action.feedback_scope_id == action.scope_id) return false;
  return std::any_of(state.repair_history.begin(), state.repair_history.end(), [&](const auto& existing) {
    return existing.identity_canonical() != action.identity_canonical() &&
           existing.goal_id == action.goal_id && existing.kind == action.kind &&
           existing.scope_id == action.scope_id && existing.dependency_ids == action.dependency_ids;
  });
}

RepairPlanResult ProofRepairPlanner::plan(const ResearchState& state,
                                          const VerificationFeedback& feedback,
                                          const ProofRepairPolicy& policy,
                                          std::size_t scheduler_iteration) const {
  RepairPlanResult result;
  if (!policy.repair_planning_enabled) {
    result.reason = "repair planning disabled by policy";
    return result;
  }
  const auto kind = action_kind(feedback.kind);
  if (!policy_allows(kind, policy)) {
    result.reason = "repair action family disabled by policy";
    return result;
  }
  const auto effective_scope = feedback.repair_scope_id.empty() ? feedback.scope_id : feedback.repair_scope_id;
  if (!effective_scope.empty() && effective_scope != policy.scope_id) {
    result.reason = "feedback scope is incompatible with the active repair policy";
    return result;
  }
  if (!feedback.context.id.empty() && feedback.context.canonical() != state.problem.context.canonical()) {
    result.reason = "feedback context is incompatible with the active research branch";
    return result;
  }
  if (!feedback.regime.id.empty() &&
      feedback.regime.canonical() != state.problem.context.active_regime.canonical()) {
    result.reason = "feedback validity regime is incompatible with the active research branch";
    return result;
  }
  const auto* goal = matching_goal(state, feedback);
  ProofRepairAction action;
  action.feedback_id = feedback.stable_id;
  action.goal_id = goal ? goal->stable_id : "";
  action.obligation_id = feedback.obligation_id;
  action.kind = kind;
  action.readiness = kind == ProofRepairActionKind::SuspendBackendVerification ||
                             kind == ProofRepairActionKind::IsolateUnsupportedObligation
                         ? ProofRepairReadiness::Suspended
                         : ProofRepairReadiness::Ready;
  action.context = feedback.context.id.empty() ? state.problem.context : feedback.context;
  action.regime = feedback.regime.id.empty() ? state.problem.context.active_regime : feedback.regime;
  action.scope_id = effective_scope.empty() ? policy.scope_id : effective_scope;
  action.feedback_scope_id = feedback.scope_id;
  action.assumption_scope = feedback.assumption_scope;
  action.scheduler_iteration = scheduler_iteration;
  action.rationale = "typed verifier feedback consumed by a later bounded repair planning step";
  if (goal && (kind == ProofRepairActionKind::OpenMissingPremise ||
               kind == ProofRepairActionKind::ReplanRejectedProof ||
               kind == ProofRepairActionKind::StructuralTypeRepair)) {
    semantic::ProofObligation obligation;
    obligation.label = std::string("v3.7-") + to_string(kind);
    obligation.target = feedback.missing_premise.has_value() ? *feedback.missing_premise : goal->judgment;
    obligation.context = action.context;
    obligation.regime = action.regime;
    obligation.origin_id = goal->stable_id;
    // The typed missing premise is the obligation target itself.  It must not
    // be recorded as its own prerequisite, otherwise the new obligation is
    // permanently BLOCKED_DEPENDENCY and can never reach Layer 19.
    obligation.dependency_ids = feedback.missing_premise.has_value()
                                    ? std::vector<StableId>{}
                                    : feedback.assumption_scope;
    obligation.required_evidence = "V3.7_REPAIR_REQUIRES_EXISTING_TRUST_ROUTE";
    obligation.reason = action.rationale;
    obligation.refresh_id();
    action.generated_obligation = std::move(obligation);
  }
  action.refresh_id();
  if (is_repeat(state, action)) {
    action.readiness = ProofRepairReadiness::Suppressed;
    result.suppressed = true;
    result.suppression_kind = RepairPlanResult::SuppressionKind::Repeat;
    result.action = std::move(action);
    result.reason = "exact feedback/repair identity already exists in FailureMemory-like repair history";
    return result;
  }
  if (is_cycle(state, action)) {
    action.readiness = ProofRepairReadiness::Suppressed;
    result.suppressed = true;
    result.suppression_kind = RepairPlanResult::SuppressionKind::Cycle;
    result.action = std::move(action);
    result.reason = "repair cycle suppressed by goal/action-family memory";
    return result;
  }
  result.planned = true;
  result.action = std::move(action);
  result.reason = "bounded typed repair action planned";
  return result;
}

}  // namespace opforge::research::v3
