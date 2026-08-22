#include "opforge/research/v3/state.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values) {
  std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string canonical_values(std::string tag, const std::vector<T>& values, F function) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  return list(std::move(tag), std::move(result));
}

}  // namespace

void ResearchState::refresh_id() {
  stable_id = semantic::deterministic_id("research-state", canonical());
}

std::string ResearchState::canonical() const {
  return list("research_state", {
      problem.canonical(),
      canonical_values("active_goals", active_goals, [](const auto& value) { return value.canonical(); }),
      canonical_values("solved_goals", solved_goals, [](const auto& value) { return value.canonical(); }),
      canonical_values("unresolved_goals", unresolved_goals, [](const auto& value) { return value.canonical(); }),
      canonical_values("conjectures", generated_conjectures, [](const auto& value) { return value.canonical(); }),
      canonical_values("accepted_lemmas", accepted_derived_lemmas,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("rejected_conjectures", rejected_conjectures,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("falsified_claims", falsified_claims, [](const auto& value) { return value.canonical(); }),
      canonical_values("attempts", attempted_strategies, [](const auto& value) { return value.canonical(); }),
      failure_memory.canonical(),
      canonical_values("open_obligations", open_proof_obligations,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("evidence", evidence, [](const auto& value) { return value.canonical(); }),
      provenance_graph.canonical(), resources.canonical(), to_string(termination)});
}

StableId ResearchState::replay_identity() const {
  return semantic::deterministic_id("research-state-replay", canonical());
}

bool ResearchState::exact_strategy_attempt_blocked(const StableId& strategy_id,
                                                   const std::vector<StableId>& assumptions,
                                                   const std::string& scope_id) const {
  const auto current_state_id = stable_id.empty()
                                    ? semantic::deterministic_id("research-state", canonical())
                                    : stable_id;
  return failure_memory.blocks_exact_repeat(current_state_id, strategy_id, assumptions, scope_id);
}

}  // namespace opforge::research::v3
