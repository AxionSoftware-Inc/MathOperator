#pragma once

#include "opforge/research/v3/verification_repair_episode.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

// This is the typed decision between verifier evidence and repair planning.
// It deliberately contains no evaluator vocabulary or free-form target
// answer.  A decision is retained even when it rejects repair, so the
// controller's firewall is auditable.
enum class RepairEligibilityKind {
  TerminalPositive,
  TerminalFalsification,
  RepairableMissingPremise,
  RepairableTypeMismatch,
  Unsupported,
  BackendUnavailable,
  Rejected
};

const char* to_string(RepairEligibilityKind value);

struct RepairEligibility {
  StableId feedback_id;
  StableId request_id;
  StableId obligation_id;
  StableId goal_id;
  StableId target_id;
  RepairEligibilityKind kind{RepairEligibilityKind::Rejected};
  bool repairable{false};
  std::string reason;

  std::string canonical() const;
};

class VerificationRepairHandoff {
public:
  // Evaluate one production-recorded feedback event against the active
  // state, including context/regime/branch and obligation validity.
  static RepairEligibility evaluate(const ResearchState& state,
                                    const VerificationFeedback& feedback,
                                    const ProofRepairPolicy& policy);

  // Project only currently eligible state-owned feedback into the existing
  // typed repair input. This is the autonomous controller path; it does not
  // accept scorer/gold data and never invents feedback.
  static VerificationRepairInput input_from_recorded_feedback(
      const ResearchState& state, const ProofRepairPolicy& policy);
};

}  // namespace opforge::research::v3
