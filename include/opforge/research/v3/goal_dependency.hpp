#pragma once

#include "opforge/semantic/core.hpp"

#include <string>

namespace opforge::research::v3 {

// A dependency is declared as mathematical data.  It is not inferred from
// co-occurrence, names, evaluator labels, or benchmark metadata.
enum class GoalDependencyKind {
  GoalPrerequisite,
  VerificationPremise,
  SharedLemma
};

const char* to_string(GoalDependencyKind value);

struct GoalDependencyDeclaration {
  semantic::Judgment consumer;
  semantic::Judgment prerequisite;
  GoalDependencyKind kind{GoalDependencyKind::GoalPrerequisite};
  std::string branch_scope;

  std::string canonical() const;
  bool valid_for(const semantic::Context& context, std::string* reason = nullptr) const;
};

}  // namespace opforge::research::v3
