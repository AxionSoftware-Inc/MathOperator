#pragma once

#include "opforge/research/v3/feedback.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

// The projector input contains only typed verifier-route output. It has no
// evaluator vocabulary and therefore cannot carry evaluator-only answer data.
enum class VerificationDiagnosticCode {
  ObligationDischarged,
  ExactCounterexample,
  MissingPremise,
  UnsupportedFormalFragment,
  TypeMismatch,
  BackendTimeout,
  BackendUnavailable,
  ProofRejected
};

const char* to_string(VerificationDiagnosticCode value);

struct VerificationProjectionInput {
  VerificationFeedbackKind kind{VerificationFeedbackKind::ProofRejected};
  StableId request_id;
  StableId obligation_id;
  StableId goal_id;
  semantic::Context context;
  semantic::ValidityRegime regime;
  std::vector<StableId> assumption_scope;
  std::optional<semantic::Judgment> missing_premise;
  StableId affected_identity;
  std::string scope_id;
  std::string repair_scope_id;
  std::string backend_id;
  std::vector<VerificationDiagnosticCode> diagnostics;
  std::optional<verification::VerificationRequest> request;
  std::optional<verification::VerificationCertificate> certificate;
  semantic::Provenance provenance;
  std::size_t verifier_iteration{0};
};

class VerificationFeedbackProjector {
public:
  static VerificationFeedback project(const VerificationProjectionInput& input);
  static VerificationFeedback project_to_repair_scope(const VerificationFeedback& feedback,
                                                      const std::string& active_scope_id);
  static VerificationFeedback from_layer19(const verification::VerificationRequest& request,
                                           const verification::VerificationCertificate& certificate,
                                           std::size_t verifier_iteration = 0);
};

}  // namespace opforge::research::v3
