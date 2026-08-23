#pragma once

#include "opforge/research/v3/research_frontier.hpp"
#include "opforge/research/v3/scheduling_episode.hpp"
#include "opforge/research/v3/strategy_executor.hpp"
#include "opforge/research/v3/strategy_planner.hpp"
#include "opforge/research/v3/strategy_selector.hpp"

namespace opforge::research::v3 {

class ResearchController {
public:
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

  bool replay_matches(const ResearchState& initial_state, const ResearchControlPolicy& policy,
                      const ResearchEpisodeResult& expected, std::string* reason = nullptr) const;
};

}  // namespace opforge::research::v3
