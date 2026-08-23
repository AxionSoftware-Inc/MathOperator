#include "opforge/research/v3/research_controller.hpp"
#include "opforge/research/v3/verification_repair_controller.hpp"

namespace opforge::research::v3 {

VerificationRepairEpisodeResult ResearchController::run_verification_feedback_repair_bounded(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy,
    const VerificationRepairInput& input) const {
  return v3::run_verification_feedback_repair_bounded(initial_state, scheduling_policy, repair_policy, input);
}

VerificationRepairEpisodeResult ResearchController::run_autonomous_verification_feedback_repair_bounded(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy) const {
  return v3::run_verification_feedback_repair_bounded(initial_state, scheduling_policy,
                                                       repair_policy, {});
}

bool ResearchController::replay_verification_feedback_repair_matches(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy,
    const VerificationRepairInput& input,
    const VerificationRepairEpisodeResult& expected,
    std::string* reason) const {
  return v3::replay_verification_feedback_repair_matches(initial_state, scheduling_policy, repair_policy,
                                                         input, expected, reason);
}

}  // namespace opforge::research::v3
