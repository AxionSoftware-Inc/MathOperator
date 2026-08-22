#pragma once

#include "opforge/research/v3/problem.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class ValidationStatus { Valid, Invalid, Unsupported, Unknown };

const char* to_string(ValidationStatus value);

struct ValidationResult {
  ValidationStatus status{ValidationStatus::Unknown};
  std::vector<std::string> issues;

  bool accepted() const { return status == ValidationStatus::Valid; }
  std::string canonical() const;
};

class ResearchProblemValidator {
public:
  ValidationResult validate(const ResearchProblem& problem) const;
};

}  // namespace opforge::research::v3
