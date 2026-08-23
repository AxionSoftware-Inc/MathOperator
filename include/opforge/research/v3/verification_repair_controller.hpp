#pragma once

#include "opforge/research/v3/verification_repair_episode.hpp"

namespace opforge::research::v3 {

class ResearchController;

// V3.7 controller boundary. It consumes only sanitized verifier feedback and
// applies repair work through the existing lifecycle and V3.6 scheduler.
VerificationRepairEpisodeResult run_verification_feedback_repair_bounded(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy,
    const VerificationRepairInput& input);

bool replay_verification_feedback_repair_matches(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy,
    const VerificationRepairInput& input,
    const VerificationRepairEpisodeResult& expected,
    std::string* reason = nullptr);

}  // namespace opforge::research::v3
