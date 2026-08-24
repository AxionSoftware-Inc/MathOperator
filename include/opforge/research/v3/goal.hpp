#pragma once

#include "opforge/research/v3/model.hpp"
#include "opforge/research/v3/goal_dependency.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class GoalStatus {
  Active,
  SolvedStructurally,
  ProofPending,
  Proved,
  Falsified,
  Unsupported,
  Unresolved,
  Invalidated
};

const char* to_string(GoalStatus value);

struct GoalRecord {
  StableId stable_id;
  semantic::Judgment judgment;
  GoalStatus status{GoalStatus::Active};
  std::vector<StableId> dependencies;
  std::vector<StableId> evidence_refs;
  std::string reason;

  // A parent edge is structural lifecycle data. It is intentionally appended
  // after the historical fields so aggregate initialization remains source
  // compatible: child closure unlocks a parent obligation but never proves
  // the parent.
  StableId parent_goal_id;
  GoalDependencyKind parent_dependency_kind{GoalDependencyKind::GoalPrerequisite};
  GoalDependencyAggregation parent_aggregation{GoalDependencyAggregation::AllOf};

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
