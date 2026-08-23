#pragma once

#include "opforge/research/v3/state.hpp"
#include "opforge/research/v3/strategy_models.hpp"

namespace opforge::research::v3 {

class StrategyPlanner {
public:
  StrategyCandidateSet enumerate(const ResearchState& state,
                                 const StrategyPolicy& policy = {}) const;
};

}  // namespace opforge::research::v3
