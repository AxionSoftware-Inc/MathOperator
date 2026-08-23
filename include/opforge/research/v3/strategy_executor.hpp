#pragma once

#include "opforge/research/v3/strategy_models.hpp"

namespace opforge::research::v3 {

class StrategyExecutor {
public:
  StrategyExecutionResult execute_step(const ResearchState& state,
                                       const StrategyCandidate& candidate,
                                       const StrategyExecutionPolicy& policy = {}) const;
};

}  // namespace opforge::research::v3
