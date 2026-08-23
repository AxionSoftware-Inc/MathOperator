#pragma once

#include "opforge/research/v3/state.hpp"
#include "opforge/research/v3/verification_feedback.hpp"

#include <string>

namespace opforge::research::v3 {

// This is the production boundary for ordinary proof-obligation items.  It
// contains only solver-visible state and Layer-19 route data; evaluation-only
// answer metadata has no representation in this API.
struct ProofObligationDispatchOptions {
  bool backend_available{true};
  verification::VerificationCapability capability{verification::VerificationCapability::ExactStructuralCheck};
  std::string backend_id;
  std::size_t max_verifier_steps{64};
};

struct ProofObligationDispatchResult {
  bool request_created{false};
  bool verifier_called{false};
  bool replay_valid{false};
  bool accepted_evidence{false};
  bool exact_counterexample{false};
  bool repairable_feedback{false};
  bool unsupported{false};
  bool suspended{false};
  StableId goal_id;
  verification::VerificationRequest request;
  verification::VerificationCertificate certificate;
  VerificationFeedback feedback;
  std::string reason;
};

verification::VerificationCapability capability_for_obligation(
    const semantic::ProofObligation& obligation);

ProofObligationDispatchResult dispatch_proof_obligation(
    const ResearchState& state, const semantic::ProofObligation& obligation,
    const ProofObligationDispatchOptions& options = {});

}  // namespace opforge::research::v3
