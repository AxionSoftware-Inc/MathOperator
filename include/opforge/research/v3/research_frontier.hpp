#pragma once

#include "opforge/research/v3/research_control_models.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

class ResearchFrontier {
public:
  bool push(ResearchFrontierEntry entry);
  std::optional<ResearchFrontierEntry> pop_next();
  bool empty() const { return pending_.empty(); }
  std::size_t size() const { return pending_.size(); }

  bool contains_entry(const StableId& entry_id) const;
  bool contains_pending_checkpoint(const StableId& checkpoint_id) const;
  void record_duplicate(const StableId& state_context_id, bool cycle);

  std::size_t duplicate_states_avoided() const { return duplicate_states_avoided_; }
  std::size_t cycles_avoided() const { return cycles_avoided_; }
  const std::vector<ResearchFrontierEntry>& created_entries() const { return created_entries_; }
  const std::vector<ResearchFrontierEntry>& pending_entries() const { return pending_; }
  std::vector<StrategyCandidate> surviving_alternatives() const;

  std::string canonical() const;

private:
  static bool priority_before(const ResearchFrontierEntry& left, const ResearchFrontierEntry& right);
  void sort_pending();

  std::vector<ResearchFrontierEntry> pending_;
  std::vector<ResearchFrontierEntry> created_entries_;
  std::vector<StableId> duplicate_contexts_;
  std::size_t duplicate_states_avoided_{0};
  std::size_t cycles_avoided_{0};
};

}  // namespace opforge::research::v3
