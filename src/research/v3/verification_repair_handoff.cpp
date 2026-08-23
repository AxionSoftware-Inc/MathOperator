#include "opforge/research/v3/verification_repair_handoff.hpp"

#include "opforge/research/v3/state.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values) {
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

const GoalRecord* goal_for(const ResearchState& state, const StableId& id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto found = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.stable_id == id;
    });
    return found == goals.end() ? nullptr : &*found;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.unresolved_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return nullptr;
}

const semantic::ProofObligation* obligation_for(const ResearchState& state,
                                                const StableId& id) {
  const auto found = std::find_if(state.open_proof_obligations.begin(),
                                  state.open_proof_obligations.end(),
                                  [&](const auto& obligation) { return obligation.id == id; });
  return found == state.open_proof_obligations.end() ? nullptr : &*found;
}

bool scope_matches(const VerificationFeedback& feedback, const ProofRepairPolicy& policy) {
  const auto effective = feedback.repair_scope_id.empty() ? feedback.scope_id
                                                           : feedback.repair_scope_id;
  return effective.empty() || effective == policy.scope_id;
}

bool context_matches(const ResearchState& state, const VerificationFeedback& feedback) {
  return (feedback.context.id.empty() ||
          feedback.context.canonical() == state.problem.context.canonical()) &&
         (feedback.regime.id.empty() ||
          feedback.regime.canonical() == state.problem.context.active_regime.canonical());
}

bool assumption_scope_matches(const ResearchState& state,
                              const VerificationFeedback& feedback) {
  std::vector<StableId> visible;
  for (const auto& assumption : state.problem.context.assumptions) visible.push_back(assumption.id);
  return std::all_of(feedback.assumption_scope.begin(), feedback.assumption_scope.end(),
                     [&](const auto& id) {
                       return std::find(visible.begin(), visible.end(), id) != visible.end();
                     });
}

bool valid_premise(const ResearchState& state, const VerificationFeedback& feedback) {
  if (!feedback.missing_premise.has_value()) return false;
  const auto& premise = *feedback.missing_premise;
  return !premise.id.empty() && !premise.context_id.empty() &&
         premise.context_id == state.problem.context.id &&
         premise.regime.canonical() == state.problem.context.active_regime.canonical() &&
         std::none_of(state.forbidden_assumptions.begin(), state.forbidden_assumptions.end(),
                      [&](const auto& forbidden) {
                        return forbidden.canonical() == premise.canonical();
                      });
}

bool seen_feedback(const std::vector<VerificationFeedback>& feedback,
                   const StableId& id) {
  return std::any_of(feedback.begin(), feedback.end(),
                     [&](const auto& value) { return value.stable_id == id; });
}

}  // namespace

const char* to_string(RepairEligibilityKind value) {
  switch (value) {
    case RepairEligibilityKind::TerminalPositive: return "terminal_positive";
    case RepairEligibilityKind::TerminalFalsification: return "terminal_falsification";
    case RepairEligibilityKind::RepairableMissingPremise: return "repairable_missing_premise";
    case RepairEligibilityKind::RepairableTypeMismatch: return "repairable_type_mismatch";
    case RepairEligibilityKind::Unsupported: return "unsupported";
    case RepairEligibilityKind::BackendUnavailable: return "backend_unavailable";
    case RepairEligibilityKind::Rejected: return "rejected";
  }
  return "unknown";
}

std::string RepairEligibility::canonical() const {
  return list("repair_eligibility", {feedback_id, request_id, obligation_id, target_id,
                                      to_string(kind), repairable ? "repairable" : "not_repairable",
                                      reason});
}

RepairEligibility VerificationRepairHandoff::evaluate(const ResearchState& state,
                                                       const VerificationFeedback& feedback,
                                                       const ProofRepairPolicy& policy) {
  RepairEligibility result;
  result.feedback_id = feedback.stable_id;
  result.request_id = feedback.request_id;
  result.obligation_id = feedback.obligation_id;
  result.goal_id = feedback.goal_id;
  result.target_id = feedback.affected_identity;

  if (!feedback.safe_for_discovery()) {
    result.reason = "feedback failed the discovery firewall";
    return result;
  }
  if (feedback.stable_id.empty() || feedback.request_id.empty() || feedback.obligation_id.empty()) {
    result.reason = "typed feedback identity is incomplete";
    return result;
  }
  const auto* obligation = obligation_for(state, feedback.obligation_id);
  if (!obligation) {
    result.reason = "feedback refers to an invalidated, discharged, or unknown obligation";
    return result;
  }
  const auto* goal = goal_for(state, feedback.goal_id.empty() ? feedback.affected_identity
                                                              : feedback.goal_id);
  if (!goal || goal->status == GoalStatus::Proved || goal->status == GoalStatus::Falsified ||
      goal->status == GoalStatus::Invalidated) {
    result.reason = "feedback target is stale or already terminal";
    return result;
  }
  if (!scope_matches(feedback, policy)) {
    result.reason = "feedback repair scope is incompatible with active policy";
    return result;
  }
  if (!context_matches(state, feedback) || !assumption_scope_matches(state, feedback) ||
      obligation->target.canonical() != goal->judgment.canonical()) {
    result.reason = "feedback context, regime, or target does not match active branch";
    return result;
  }

  switch (feedback.kind) {
    case VerificationFeedbackKind::ObligationDischarged:
      if (!feedback.verification_request.has_value() || !feedback.verification_certificate.has_value() ||
          feedback.verification_certificate->validity != verification::CertificateValidity::Valid ||
          feedback.verification_certificate->result != verification::VerificationResultKind::VerifiedAtDeclaredLevel) {
        result.reason = "positive feedback lacks a valid typed verification certificate";
        return result;
      }
      result.kind = RepairEligibilityKind::TerminalPositive;
      result.reason = "accepted certificate is terminal evidence; no repair is planned";
      return result;
    case VerificationFeedbackKind::CounterexampleFound:
      if (!feedback.verification_request.has_value() || !feedback.verification_certificate.has_value() ||
          feedback.verification_certificate->validity != verification::CertificateValidity::Valid ||
          feedback.verification_certificate->counterexample_kind != verification::CounterexampleKind::Exact) {
        result.reason = "counterexample feedback lacks an exact replay-valid certificate";
        return result;
      }
      result.kind = RepairEligibilityKind::TerminalFalsification;
      result.reason = "exact counterexample is terminal falsification; no repair is planned";
      return result;
    case VerificationFeedbackKind::MissingPremise:
      if (!valid_premise(state, feedback)) {
        result.reason = "missing premise identity, type, context, regime, or scope is invalid";
        return result;
      }
      result.kind = RepairEligibilityKind::RepairableMissingPremise;
      result.repairable = true;
      result.reason = "typed missing premise is valid for this active obligation and branch";
      return result;
    case VerificationFeedbackKind::TypeMismatch:
      if (!policy.allow_type_repairs) {
        result.reason = "type repair is disabled by policy";
        return result;
      }
      result.kind = RepairEligibilityKind::RepairableTypeMismatch;
      result.repairable = true;
      result.reason = "declared structural type repair is enabled";
      return result;
    case VerificationFeedbackKind::UnsupportedFormalFragment:
      result.kind = RepairEligibilityKind::Unsupported;
      result.reason = "unsupported capability is isolated, never repaired by invention";
      return result;
    case VerificationFeedbackKind::BackendUnavailable:
    case VerificationFeedbackKind::BackendTimeout:
    case VerificationFeedbackKind::TimeoutOrBackendUnavailable:
      result.kind = RepairEligibilityKind::BackendUnavailable;
      result.reason = "backend unavailability suspends work without repair retry";
      return result;
    case VerificationFeedbackKind::ProofRejected:
      result.kind = RepairEligibilityKind::Rejected;
      result.reason = "proof rejection is not falsification and has no declared repair kind";
      return result;
  }
  return result;
}

VerificationRepairInput VerificationRepairHandoff::input_from_recorded_feedback(
    const ResearchState& state, const ProofRepairPolicy& policy) {
  VerificationRepairInput result;
  result.repair_scope_projection = policy.scope_id;
  for (const auto& feedback : state.evidence) {
    if (std::any_of(state.repair_history.begin(), state.repair_history.end(),
                    [&](const auto& action) { return action.feedback_id == feedback.stable_id; })) {
      continue;
    }
    const auto projected = VerificationFeedbackProjector::project_to_repair_scope(
        feedback, policy.scope_id);
    const auto eligibility = evaluate(state, projected, policy);
    if (!eligibility.repairable || seen_feedback(result.feedback_events, feedback.stable_id)) continue;
    const auto existing = std::find_if(result.feedback_events.begin(), result.feedback_events.end(),
                                       [&](const auto& value) {
                                         return value.obligation_id == projected.obligation_id &&
                                                value.goal_id == projected.goal_id;
                                       });
    if (existing == result.feedback_events.end()) {
      result.feedback_events.push_back(projected);
    } else if (existing->verifier_iteration <= projected.verifier_iteration) {
      *existing = projected;
    }
  }
  return result;
}

}  // namespace opforge::research::v3
