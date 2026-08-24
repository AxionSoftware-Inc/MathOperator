#pragma once

#include "opforge/semantic/core.hpp"

#include <string>

namespace opforge::research::v3 {

// A dependency is declared as mathematical data.  It is not inferred from
// co-occurrence, names, evaluator labels, or benchmark metadata.
enum class GoalDependencyKind {
  GoalPrerequisite,
  VerificationPremise,
  SharedLemma,
  // A typed decomposition edge makes a child goal a required consumer of its
  // parent.  It never proves the parent by itself; the parent still receives
  // a real proof obligation after the declared closure is complete.
  Decomposition
};

enum class GoalDependencyAggregation {
  AllOf,
  AnyOf,
  Optional
};

const char* to_string(GoalDependencyKind value);
const char* to_string(GoalDependencyAggregation value);

struct GoalDependencyDeclaration {
  semantic::Judgment consumer;
  semantic::Judgment prerequisite;
  GoalDependencyKind kind{GoalDependencyKind::GoalPrerequisite};
  std::string branch_scope;
  // Appended after branch_scope to keep the historical four-field aggregate
  // initialization source-compatible.
  GoalDependencyAggregation aggregation{GoalDependencyAggregation::AllOf};

  std::string canonical() const;
  bool valid_for(const semantic::Context& context, std::string* reason = nullptr) const;
};

}  // namespace opforge::research::v3
