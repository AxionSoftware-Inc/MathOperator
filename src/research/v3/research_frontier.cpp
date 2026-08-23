#include "opforge/research/v3/research_frontier.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string values(std::string tag, const std::vector<T>& input, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(input.size());
  for (const auto& item : input) result.push_back(function(item));
  return list(std::move(tag), std::move(result), sort_values);
}

}  // namespace

bool ResearchFrontier::priority_before(const ResearchFrontierEntry& left,
                                       const ResearchFrontierEntry& right) {
  // Deterministic depth-first exploration: deeper progress branches are
  // continued before deferred sibling alternatives. Canonical IDs then make
  // equal-depth scheduling independent of insertion order.
  if (left.depth != right.depth) return left.depth > right.depth;
  if (left.priority_key != right.priority_key) return left.priority_key < right.priority_key;
  if (left.state_id != right.state_id) return left.state_id < right.state_id;
  return left.entry_id < right.entry_id;
}

void ResearchFrontier::sort_pending() {
  std::stable_sort(pending_.begin(), pending_.end(), priority_before);
}

bool ResearchFrontier::push(ResearchFrontierEntry entry) {
  if (entry.entry_id.empty()) entry.refresh_id();
  if (contains_entry(entry.entry_id)) return false;
  pending_.push_back(entry);
  created_entries_.push_back(std::move(entry));
  sort_pending();
  return true;
}

std::optional<ResearchFrontierEntry> ResearchFrontier::pop_next() {
  if (pending_.empty()) return std::nullopt;
  auto entry = std::move(pending_.front());
  pending_.erase(pending_.begin());
  return entry;
}

bool ResearchFrontier::contains_entry(const StableId& entry_id) const {
  return std::any_of(created_entries_.begin(), created_entries_.end(),
                     [&](const auto& entry) { return entry.entry_id == entry_id; });
}

bool ResearchFrontier::contains_pending_checkpoint(const StableId& checkpoint_id) const {
  return std::any_of(pending_.begin(), pending_.end(),
                     [&](const auto& entry) { return entry.checkpoint_id == checkpoint_id; });
}

void ResearchFrontier::record_duplicate(const StableId& state_context_id, bool cycle) {
  duplicate_contexts_.push_back(state_context_id);
  ++duplicate_states_avoided_;
  if (cycle) ++cycles_avoided_;
}

std::vector<StrategyCandidate> ResearchFrontier::surviving_alternatives() const {
  std::vector<StrategyCandidate> result;
  for (const auto& entry : pending_) {
    result.insert(result.end(), entry.alternatives_remaining.begin(), entry.alternatives_remaining.end());
  }
  std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
    return left.stable_id < right.stable_id;
  });
  return result;
}

std::string ResearchFrontier::canonical() const {
  return list("research_frontier", {
      values("pending", pending_, [](const auto& value) { return value.canonical(); }),
      values("created", created_entries_, [](const auto& value) { return value.canonical(); }),
      values("duplicates", duplicate_contexts_, [](const auto& value) { return value; }),
      std::to_string(duplicate_states_avoided_), std::to_string(cycles_avoided_)}, false);
}

}  // namespace opforge::research::v3
