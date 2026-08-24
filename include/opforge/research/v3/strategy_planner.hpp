#pragma once

#include "opforge/research/v3/state.hpp"
#include "opforge/research/v3/strategy_models.hpp"

namespace opforge::research::v3 {

class StrategyPlanner {
public:
  StrategyCandidateSet enumerate(const ResearchState& state,
                                 const StrategyPolicy& policy = {}) const;

  // Scheduler-facing focused enumeration.  It uses the same families and
  // preconditions as enumerate(), but evaluates the explicitly selected goal
  // instead of relying on vector order.
  StrategyCandidateSet enumerate_for_goal(const ResearchState& state,
                                          const StableId& goal_id,
                                          const StrategyPolicy& policy = {}) const;
};

}  // namespace opforge::research::v3
