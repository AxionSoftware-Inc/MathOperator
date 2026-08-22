#pragma once

#include "opforge/research/v3/generation.hpp"

#include <set>

namespace opforge::research::v3 {

class GenerationRelevanceAnalyzer {
public:
  GenerationRelevanceSlice analyze(const ResearchState& state) const;

private:
  static void collect_expression_ids(const semantic::ExpressionPtr& expression,
                                     std::set<StableId>& operator_ids);
};

}  // namespace opforge::research::v3
