#pragma once

#include "opforge/research/v3/strategy_models.hpp"

namespace opforge::research::v3 {

class StrategySelector {
public:
  StrategySelectionResult select(const ResearchState& state,
                                 const StrategyCandidateSet& candidates,
                                 const StrategySelectionPolicy& policy = {}) const;
};

}  // namespace opforge::research::v3
