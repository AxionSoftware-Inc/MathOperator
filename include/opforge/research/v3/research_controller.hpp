#pragma once

#include "opforge/research/v3/research_frontier.hpp"
#include "opforge/research/v3/strategy_executor.hpp"
#include "opforge/research/v3/strategy_planner.hpp"
#include "opforge/research/v3/strategy_selector.hpp"

namespace opforge::research::v3 {

class ResearchController {
public:
  ResearchEpisodeResult run_bounded(const ResearchState& initial_state,
                                    const ResearchControlPolicy& policy = {}) const;

  bool replay_matches(const ResearchState& initial_state, const ResearchControlPolicy& policy,
                      const ResearchEpisodeResult& expected, std::string* reason = nullptr) const;
};

}  // namespace opforge::research::v3
