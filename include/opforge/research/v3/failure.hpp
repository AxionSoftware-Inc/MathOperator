#pragma once

#include "opforge/research/v3/model.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

struct FailureRecord {
  StableId stable_id;
  StableId strategy_id;
  StableId state_id;
  std::vector<StableId> assumptions;
  FailureReason reason{FailureReason::NoProgress};
  std::string detail;
  std::string scope_id;
  std::string replay_key;
  semantic::Provenance provenance;

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
  bool matches_exact_attempt(const StableId& candidate_state_id,
                             const StableId& candidate_strategy_id,
                             const std::vector<StableId>& candidate_assumptions,
                             const std::string& candidate_scope_id) const;
};

struct FailureMemory {
  std::vector<FailureRecord> records;

  bool blocks_exact_repeat(const StableId& state_id, const StableId& strategy_id,
                           const std::vector<StableId>& assumptions,
                           const std::string& scope_id) const;
  void remember(FailureRecord record);
  std::string canonical() const;
};

}  // namespace opforge::research::v3
