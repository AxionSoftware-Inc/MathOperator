#pragma once

#include "opforge/research/v3/model.hpp"
#include "opforge/verification/layer19.hpp"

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
  TimeoutOrBackendUnavailable,
  ProofRejected
};

const char* to_string(VerificationFeedbackKind value);

// Deliberately no target, gold, scorer, case, expected-proof, or answer field
// exists here. This is the only feedback shape a future controller may see.
struct VerificationFeedback {
  StableId stable_id;
  StableId request_id;
  StableId obligation_id;
  VerificationFeedbackKind kind{VerificationFeedbackKind::TimeoutOrBackendUnavailable};
  std::string detail;
  std::vector<std::string> safe_diagnostics;
  semantic::Provenance provenance;
  // CounterexampleFound is accepted only with a replay-valid Layer-19
  // certificate and its originating request. Structural artifacts and string
  // labels are deliberately not certificate substitutes.
  std::optional<verification::VerificationRequest> verification_request;
  std::optional<verification::VerificationCertificate> verification_certificate;

  void refresh_id();
  std::string canonical() const;
  bool safe_for_discovery() const { return true; }
};

}  // namespace opforge::research::v3
