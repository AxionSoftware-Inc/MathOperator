#pragma once

#include "opforge/research/v3/research_frontier.hpp"
#include "opforge/research/v3/autonomous_research.hpp"
#include "opforge/research/v3/scheduling_episode.hpp"
#include "opforge/research/v3/verification_repair_episode.hpp"
#include "opforge/research/v3/strategy_executor.hpp"
#include "opforge/research/v3/strategy_planner.hpp"
#include "opforge/research/v3/strategy_selector.hpp"

namespace opforge::research::v3 {

class ResearchController {
public:
  // Single evaluator-independent production entrypoint.  The caller supplies
  // only a ResearchProblem and ordinary bounded policies; all lifecycle,
  // agenda, strategy, verification, and repair setup happens internally.
  AutonomousResearchResult run_autonomous_research(
      const ResearchProblem& problem,
      const AutonomousResearchPolicy& policy = {}) const;

  bool replay_autonomous_research_matches(
      const ResearchProblem& problem,
      const AutonomousResearchPolicy& policy,
      const AutonomousResearchResult& expected,
      std::string* reason = nullptr) const;

  ResearchEpisodeResult run_bounded(const ResearchState& initial_state,
                                    const ResearchControlPolicy& policy = {}) const;

  ScheduledResearchEpisodeResult run_scheduled_bounded(
      const ResearchState& initial_state,
      const ResearchControlPolicy& control_policy = {},
      const ResearchSchedulingPolicy& scheduling_policy = {},
      const ScheduledResearchInput& input = {}) const;

  bool replay_scheduled_matches(const ResearchState& initial_state,
                                const ResearchControlPolicy& control_policy,
                                const ResearchSchedulingPolicy& scheduling_policy,
                                const ScheduledResearchInput& input,
                                const ScheduledResearchEpisodeResult& expected,
                                std::string* reason = nullptr) const;

  VerificationRepairEpisodeResult run_verification_feedback_repair_bounded(
      const ResearchState& initial_state,
      const ResearchSchedulingPolicy& scheduling_policy = {},
      const ProofRepairPolicy& repair_policy = {},
      const VerificationRepairInput& input = {}) const;

  // Opt-in production controller path. It starts from ordinary scheduled
  // proof obligations and consumes only feedback already recorded in the
  // ResearchState; callers cannot inject a VerificationRepairInput here.
  VerificationRepairEpisodeResult run_autonomous_verification_feedback_repair_bounded(
      const ResearchState& initial_state,
      const ResearchSchedulingPolicy& scheduling_policy = {},
      const ProofRepairPolicy& repair_policy = {}) const;

  bool replay_verification_feedback_repair_matches(
      const ResearchState& initial_state,
      const ResearchSchedulingPolicy& scheduling_policy,
      const ProofRepairPolicy& repair_policy,
      const VerificationRepairInput& input,
      const VerificationRepairEpisodeResult& expected,
      std::string* reason = nullptr) const;

  bool replay_matches(const ResearchState& initial_state, const ResearchControlPolicy& policy,
                      const ResearchEpisodeResult& expected, std::string* reason = nullptr) const;
};

}  // namespace opforge::research::v3
