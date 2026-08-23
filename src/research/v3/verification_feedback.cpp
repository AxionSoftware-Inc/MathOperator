#include "opforge/research/v3/verification_feedback.hpp"

#include <algorithm>

namespace opforge::research::v3 {

const char* to_string(VerificationDiagnosticCode value) {
  switch (value) {
    case VerificationDiagnosticCode::ObligationDischarged: return "obligation_discharged";
    case VerificationDiagnosticCode::ExactCounterexample: return "exact_counterexample";
    case VerificationDiagnosticCode::MissingPremise: return "missing_premise";
    case VerificationDiagnosticCode::UnsupportedFormalFragment: return "unsupported_formal_fragment";
    case VerificationDiagnosticCode::TypeMismatch: return "type_mismatch";
    case VerificationDiagnosticCode::BackendTimeout: return "backend_timeout";
    case VerificationDiagnosticCode::BackendUnavailable: return "backend_unavailable";
    case VerificationDiagnosticCode::ProofRejected: return "proof_rejected";
  }
  return "unknown";
}

VerificationFeedback VerificationFeedbackProjector::project(const VerificationProjectionInput& input) {
  VerificationFeedback result;
  result.request_id = input.request_id;
  result.obligation_id = input.obligation_id;
  result.goal_id = input.goal_id;
  result.kind = input.kind;
  result.context = input.context;
  result.regime = input.regime;
  result.assumption_scope = input.assumption_scope;
  result.missing_premise = input.missing_premise;
  result.affected_identity = input.affected_identity;
  result.scope_id = input.scope_id;
  result.repair_scope_id = input.repair_scope_id;
  result.backend_id = input.backend_id;
  result.verifier_iteration = input.verifier_iteration;
  result.allow_bounded_continuation = true;
  result.provenance = input.provenance;
  result.verification_request = input.request;
  result.verification_certificate = input.certificate;
  result.detail = to_string(input.kind);
  for (const auto code : input.diagnostics) result.safe_diagnostics.push_back(to_string(code));
  std::sort(result.safe_diagnostics.begin(), result.safe_diagnostics.end());
  result.safe_diagnostics.erase(std::unique(result.safe_diagnostics.begin(), result.safe_diagnostics.end()),
                                result.safe_diagnostics.end());
  result.refresh_id();
  return result;
}

VerificationFeedback VerificationFeedbackProjector::project_to_repair_scope(
    const VerificationFeedback& feedback, const std::string& active_scope_id) {
  VerificationFeedback result = feedback;
  // The originating verifier scope remains in scope_id. This field records
  // an explicit controller decision and is never inferred from a name.
  result.repair_scope_id = active_scope_id;
  result.refresh_id();
  return result;
}

VerificationFeedback VerificationFeedbackProjector::from_layer19(
    const verification::VerificationRequest& request,
    const verification::VerificationCertificate& certificate,
    std::size_t verifier_iteration) {
  VerificationFeedbackKind kind = VerificationFeedbackKind::ProofRejected;
  std::vector<VerificationDiagnosticCode> diagnostics;
  switch (certificate.result) {
    case verification::VerificationResultKind::VerifiedAtDeclaredLevel:
      kind = VerificationFeedbackKind::ObligationDischarged;
      diagnostics.push_back(VerificationDiagnosticCode::ObligationDischarged);
      break;
    case verification::VerificationResultKind::CounterexampleFound:
    case verification::VerificationResultKind::Refuted:
      kind = certificate.counterexample_kind == verification::CounterexampleKind::Exact
                 ? VerificationFeedbackKind::CounterexampleFound
                 : VerificationFeedbackKind::ProofRejected;
      diagnostics.push_back(kind == VerificationFeedbackKind::CounterexampleFound
                                ? VerificationDiagnosticCode::ExactCounterexample
                                : VerificationDiagnosticCode::ProofRejected);
      break;
    case verification::VerificationResultKind::Unsupported:
      kind = VerificationFeedbackKind::UnsupportedFormalFragment;
      diagnostics.push_back(VerificationDiagnosticCode::UnsupportedFormalFragment);
      break;
    case verification::VerificationResultKind::BackendFailure:
      kind = VerificationFeedbackKind::BackendUnavailable;
      diagnostics.push_back(VerificationDiagnosticCode::BackendUnavailable);
      break;
    case verification::VerificationResultKind::Inconclusive:
    case verification::VerificationResultKind::SupportedNotProven:
    case verification::VerificationResultKind::InvalidRequest:
      kind = VerificationFeedbackKind::ProofRejected;
      diagnostics.push_back(VerificationDiagnosticCode::ProofRejected);
      break;
  }
  VerificationProjectionInput input;
  input.kind = kind;
  input.request_id = request.id;
  input.obligation_id = request.obligation_id;
  input.context = request.context;
  input.regime = request.regime;
  input.affected_identity = request.target.id;
  input.backend_id = certificate.backend_id.empty() ? request.backend_id : certificate.backend_id;
  input.diagnostics = std::move(diagnostics);
  input.request = request;
  input.certificate = certificate;
  input.verifier_iteration = verifier_iteration;
  return project(input);
}

}  // namespace opforge::research::v3
