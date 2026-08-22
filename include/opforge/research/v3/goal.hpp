#pragma once

#include "opforge/research/v3/model.hpp"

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

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
