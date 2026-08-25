#include "opforge/research/v3/verification_dispatch.hpp"

#include <algorithm>
#include <optional>
#include <utility>

namespace opforge::research::v3 {
namespace {

proof::EvidenceLevel required_level(const semantic::ProofObligation& obligation) {
  if (obligation.required_evidence == "formal") return proof::EvidenceLevel::Formal;
  if (obligation.required_evidence == "symbolic") return proof::EvidenceLevel::Symbolic;
  return proof::EvidenceLevel::Structural;
}

bool same_context(const semantic::Context& left, const semantic::Context& right) {
  return left.canonical() == right.canonical();
}

bool same_regime(const semantic::ValidityRegime& left, const semantic::ValidityRegime& right) {
  return left.canonical() == right.canonical();
}

StableId goal_for(const ResearchState& state, const semantic::ProofObligation& obligation) {
  const auto find = [&](const auto& goals) -> StableId {
    for (const auto& goal : goals) {
      if (!obligation.origin_id.empty() && goal.stable_id == obligation.origin_id) return goal.stable_id;
    }
    for (const auto& goal : goals) {
      if (goal.judgment.canonical() == obligation.target.canonical()) return goal.stable_id;
    }
    return {};
  };
  if (auto id = find(state.active_goals); !id.empty()) return id;
  if (auto id = find(state.solved_goals); !id.empty()) return id;
  if (auto id = find(state.unresolved_goals); !id.empty()) return id;
  return {};
}

bool premise_established(const ResearchState& state, const semantic::Judgment& premise) {
  const auto matches = [&](const auto& judgment) {
    return judgment.canonical() == premise.canonical();
  };
  if (std::any_of(state.problem.knowledge.axioms.begin(), state.problem.knowledge.axioms.end(), matches) ||
      std::any_of(state.problem.knowledge.trusted_facts.begin(), state.problem.knowledge.trusted_facts.end(), matches) ||
      std::any_of(state.problem.knowledge.derived_trusted_facts.begin(),
                  state.problem.knowledge.derived_trusted_facts.end(), matches)) {
    return true;
  }
  return std::any_of(state.solved_goals.begin(), state.solved_goals.end(),
                     [&](const auto& goal) { return goal.status == GoalStatus::Proved && matches(goal.judgment); });
}

VerificationFeedback feedback_without_certificate(const ResearchState& state,
                                                  const verification::VerificationRequest& request,
                                                  VerificationFeedbackKind kind,
                                                  std::string detail,
                                                  std::optional<semantic::Judgment> missing_premise = std::nullopt) {
  VerificationProjectionInput input;
  input.kind = kind;
  input.request_id = request.id;
  input.obligation_id = request.obligation_id;
  const auto obligation = std::find_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                                       [&](const auto& value) { return value.id == request.obligation_id; });
  if (obligation != state.open_proof_obligations.end()) input.goal_id = goal_for(state, *obligation);
  input.context = state.problem.context;
  input.regime = state.problem.context.active_regime;
  input.missing_premise = std::move(missing_premise);
  input.affected_identity = request.target.id;
  input.scope_id = "evidence-preserving-layer19-dispatch";
  input.backend_id = request.backend_id;
  input.request = request;
  switch (kind) {
    case VerificationFeedbackKind::UnsupportedFormalFragment:
      input.diagnostics = {VerificationDiagnosticCode::UnsupportedFormalFragment}; break;
    case VerificationFeedbackKind::BackendUnavailable:
      input.diagnostics = {VerificationDiagnosticCode::BackendUnavailable}; break;
    case VerificationFeedbackKind::ProofRejected:
      input.diagnostics = {VerificationDiagnosticCode::ProofRejected}; break;
    default: break;
  }
  input.provenance.entries.push_back({state.problem.stable_id, "research_problem",
                                      state.problem.theory.version, "evidence-preserving|typed-verification-dispatch"});
  auto feedback = VerificationFeedbackProjector::project(input);
  feedback.detail = std::move(detail);
  feedback.refresh_id();
  return feedback;
}

}  // namespace

verification::VerificationCapability capability_for_obligation(
    const semantic::ProofObligation& obligation) {
  if (obligation.target.kind == semantic::JudgmentKind::Definedness)
    return verification::VerificationCapability::ExactStructuralCheck;
  if (obligation.target.kind == semantic::JudgmentKind::Equality ||
      obligation.target.kind == semantic::JudgmentKind::Equivalence)
    return verification::VerificationCapability::ExactSymbolicCheck;
  if (obligation.target.kind == semantic::JudgmentKind::GenericRelation &&
      obligation.target.relation_name == "validity_regime")
    return verification::VerificationCapability::ConstraintCheck;
  // Analogy/correspondence/approximation are deliberately not silently
  // treated as exact mathematical proof obligations.
  if (obligation.target.kind == semantic::JudgmentKind::Analogy ||
      obligation.target.kind == semantic::JudgmentKind::Correspondence ||
      obligation.target.kind == semantic::JudgmentKind::Approximation)
    return verification::VerificationCapability::FormalProof;
  return verification::VerificationCapability::ExactSymbolicCheck;
}

ProofObligationDispatchResult dispatch_proof_obligation(
    const ResearchState& state, const semantic::ProofObligation& obligation,
    const ProofObligationDispatchOptions& options) {
  ProofObligationDispatchResult result;
  result.goal_id = goal_for(state, obligation);
  result.request.obligation_id = obligation.id;
  result.request.target = obligation.target;
  result.request.context = obligation.context.id.empty() ? state.problem.context : obligation.context;
  result.request.regime = obligation.regime.id.empty() ? state.problem.context.active_regime : obligation.regime;
  result.request.required_evidence = required_level(obligation);
  result.request.theory_id = state.problem.theory.id;
  result.request.theory_version = state.problem.theory.version;
  // A repeated verification of the same obligation is a new execution
  // episode, even when its mathematical request is unchanged. Include the
  // deterministic lifecycle attempt in the request identity so repair
  // lineage can distinguish the initial request from later reverification.
  // This changes identity/provenance only; it does not change verifier
  // capability, target, ranking, or accepted mathematical evidence.
  result.request.verifier_configuration =
      "deterministic-default-v1|execution-attempt-" +
      std::to_string(state.resources.verification_requests + 1);
  result.request.capability = options.capability == verification::VerificationCapability::ExactStructuralCheck &&
                                      obligation.target.kind != semantic::JudgmentKind::Definedness
                                  ? capability_for_obligation(obligation)
                                  : options.capability;
  result.request.backend_id = options.backend_id.empty()
                                  ? (result.request.capability == verification::VerificationCapability::FormalProof
                                         ? "layer19.formal.v1"
                                         : "internal.exact.v1")
                                  : options.backend_id;
  result.request.refresh_id();
  result.request_created = !result.request.id.empty() && !result.request.obligation_id.empty();

  if (!result.request_created) {
    result.reason = "typed verification request could not be constructed";
    result.feedback = feedback_without_certificate(state, result.request,
                                                   VerificationFeedbackKind::ProofRejected, result.reason);
    return result;
  }
  if (!same_context(result.request.context, state.problem.context) ||
      !same_regime(result.request.regime, state.problem.context.active_regime) ||
      result.request.target.canonical() != obligation.target.canonical()) {
    result.reason = "obligation context, regime, or target does not match the active research state";
    result.feedback = feedback_without_certificate(state, result.request,
                                                   VerificationFeedbackKind::ProofRejected, result.reason);
    return result;
  }
  if (!result.goal_id.empty()) {
    const auto goal_matches = [&](const auto& goals) {
      return std::any_of(goals.begin(), goals.end(), [&](const auto& goal) {
        return goal.stable_id == result.goal_id &&
               goal.judgment.canonical() == result.request.target.canonical();
      });
    };
    if (!goal_matches(state.active_goals) && !goal_matches(state.solved_goals) &&
        !goal_matches(state.unresolved_goals)) {
      result.reason = "obligation target does not match the lifecycle goal identity";
      result.feedback = feedback_without_certificate(state, result.request,
                                                     VerificationFeedbackKind::ProofRejected, result.reason);
      return result;
    }
  }
  if (!options.backend_available) {
    result.suspended = true;
    result.reason = "declared verification backend is unavailable; obligation remains OPEN/UNKNOWN";
    result.feedback = feedback_without_certificate(state, result.request,
                                                   VerificationFeedbackKind::BackendUnavailable, result.reason);
    return result;
  }

  // This is the generic verifier-to-repair boundary. A typed premise may be
  // declared by the proof obligation, but it is never treated as an axiom.
  // The ordinary verification request is recorded first; the controller may
  // consume the resulting MissingPremise feedback only in a later scheduler
  // iteration.
  if (obligation.missing_premise.has_value() &&
      !premise_established(state, *obligation.missing_premise)) {
    result.repairable_feedback = true;
    result.reason = "typed verifier feedback reports a missing premise; obligation remains OPEN/UNKNOWN";
    result.feedback = feedback_without_certificate(state, result.request,
                                                   VerificationFeedbackKind::MissingPremise,
                                                   result.reason, obligation.missing_premise);
    return result;
  }

  result.verifier_called = true;
  result.certificate = verification::VerificationOrchestrator{}.verify(
      result.request, state.problem.theory, options.max_verifier_steps);
  if ((result.request.capability == verification::VerificationCapability::FormalProof ||
       result.request.capability == verification::VerificationCapability::FormalRefutation) &&
      result.certificate.result == verification::VerificationResultKind::InvalidRequest) {
    // Layer 19 reports a capability declaration miss as INVALID_REQUEST; at
    // the research boundary this is an explicit UNSUPPORTED route, never a
    // proof rejection or falsification.
    result.unsupported = true;
    result.reason = "requested verification capability is unsupported by the available Layer-19 backend";
    result.feedback = feedback_without_certificate(state, result.request,
                                                   VerificationFeedbackKind::UnsupportedFormalFragment, result.reason);
    return result;
  }
  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(
      result.certificate, result.request, state.problem.theory);
  result.replay_valid = replay.valid;
  if (replay.valid) result.certificate = replay.replayed;
  result.feedback = VerificationFeedbackProjector::from_layer19(result.request, result.certificate);
  result.feedback.goal_id = result.goal_id;
  result.feedback.refresh_id();

  if (!result.replay_valid) {
    result.reason = replay.reason.empty() ? "Layer-19 certificate replay failed" : replay.reason;
    result.feedback.kind = VerificationFeedbackKind::ProofRejected;
    result.feedback.detail = result.reason;
    result.feedback.verification_certificate.reset();
    result.feedback.refresh_id();
    return result;
  }
  result.accepted_evidence = result.certificate.validity == verification::CertificateValidity::Valid &&
                             result.certificate.result == verification::VerificationResultKind::VerifiedAtDeclaredLevel;
  result.exact_counterexample = result.certificate.validity == verification::CertificateValidity::Valid &&
                                result.certificate.counterexample_kind == verification::CounterexampleKind::Exact &&
                                (result.certificate.result == verification::VerificationResultKind::CounterexampleFound ||
                                 result.certificate.result == verification::VerificationResultKind::Refuted);
  result.unsupported = result.certificate.result == verification::VerificationResultKind::Unsupported;
  result.reason = result.accepted_evidence ? "replay-valid Layer-19 evidence accepted for later lifecycle application"
                                           : result.exact_counterexample ? "replay-valid exact counterexample available"
                                           : result.unsupported ? "capability unsupported; obligation remains OPEN/UNSUPPORTED"
                                           : "Layer-19 result did not establish proof; obligation remains OPEN/UNKNOWN";
  return result;
}

}  // namespace opforge::research::v3
