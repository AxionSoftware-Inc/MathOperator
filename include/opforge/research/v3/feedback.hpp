#pragma once

#include "opforge/research/v3/model.hpp"
#include "opforge/verification/layer19.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class VerificationFeedbackKind {
  ObligationDischarged,
  CounterexampleFound,
  MissingPremise,
  UnsupportedFormalFragment,
  TypeMismatch,
  BackendTimeout,
  BackendUnavailable,
  TimeoutOrBackendUnavailable,
  ProofRejected
};

const char* to_string(VerificationFeedbackKind value);

// Deliberately exposes only verifier-route data; evaluator metadata has no
// representation here. This is the only feedback shape a future controller
// may see.
struct VerificationFeedback {
  StableId stable_id;
  StableId request_id;
  StableId obligation_id;
  StableId goal_id;
  VerificationFeedbackKind kind{VerificationFeedbackKind::TimeoutOrBackendUnavailable};
  std::string detail;
  std::vector<std::string> safe_diagnostics;
  semantic::Context context;
  semantic::ValidityRegime regime;
  std::vector<StableId> assumption_scope;
  // A typed missing premise is optional feedback data, not an axiom.  Repair
  // may open it as a new obligation, but only a later accepted certificate
  // can establish it.
  std::optional<semantic::Judgment> missing_premise;
  StableId affected_identity;
  // scope_id is the verifier's originating scope. repair_scope_id is present
  // only after an explicit controller projection into the active repair
  // scope; the two are never inferred by string similarity.
  std::string scope_id;
  std::string repair_scope_id;
  std::string backend_id;
  std::size_t verifier_iteration{0};
  bool allow_bounded_continuation{false};
  semantic::Provenance provenance;
  // CounterexampleFound is accepted only with a replay-valid Layer-19
  // certificate and its originating request. Structural artifacts and string
  // labels are deliberately not certificate substitutes.
  std::optional<verification::VerificationRequest> verification_request;
  std::optional<verification::VerificationCertificate> verification_certificate;

  void refresh_id();
  std::string canonical() const;
  bool safe_for_discovery() const;
};

}  // namespace opforge::research::v3
