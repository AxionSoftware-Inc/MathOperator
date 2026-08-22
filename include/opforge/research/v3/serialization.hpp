#pragma once

#include "opforge/research/v3/problem.hpp"

#include <optional>
#include <string>

namespace opforge::research::v3 {

struct ProblemDeserializationResult {
  bool success{false};
  std::string error;
  std::optional<ResearchProblem> problem;
};

class ResearchProblemCodec {
public:
  // This is a versioned, length-delimited semantic wire format. It does not
  // contain benchmark/scorer fields and reconstructs the production model.
  static std::string serialize(const ResearchProblem& problem);
  static ProblemDeserializationResult deserialize(const std::string& payload);
  static bool semantically_equivalent(const ResearchProblem& left, const ResearchProblem& right);
};

}  // namespace opforge::research::v3
