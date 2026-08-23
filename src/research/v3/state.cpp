#include "opforge/research/v3/state.hpp"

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
std::string canonical_values(std::string tag, const std::vector<T>& values, F function,
                             bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  return list(std::move(tag), std::move(result), sort_values);
}

}  // namespace

void ResearchState::refresh_id() {
  stable_id = semantic::deterministic_id("research-state", canonical());
}

std::string ResearchState::canonical() const {
  std::vector<std::string> fields = {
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
      canonical_values("proof_plans", proof_plans, [](const auto& value) { return value.canonical(); }),
      canonical_values("forbidden_assumptions", forbidden_assumptions,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("trusted_knowledge", trusted_knowledge_references,
                       [](const auto& value) { return value; }),
      canonical_values("invalidated_dependencies", invalidated_dependencies,
                       [](const auto& value) { return value; }),
      canonical_values("transitions", transition_log, [](const auto& value) { return value.canonical(); }, false),
      provenance_graph.canonical(), resources.canonical(), to_string(termination)};
  if (!lemma_repository.empty()) fields.push_back(lemma_repository.canonical());
  if (!pending_repairs.empty()) {
    fields.push_back(canonical_values("pending_repairs", pending_repairs,
                                      [](const auto& value) { return value.canonical(); }));
  }
  if (!repair_history.empty()) {
    fields.push_back(canonical_values("repair_history", repair_history,
                                      [](const auto& value) { return value.canonical(); }));
  }
  if (!repair_resources.empty()) fields.push_back(repair_resources.canonical());
  return list("research_state", std::move(fields));
}

StableId ResearchState::replay_identity() const {
  std::vector<std::string> audit_values;
  audit_values.reserve(transition_log.size());
  for (const auto& record : transition_log) audit_values.push_back(record.audit_canonical());
  return semantic::deterministic_id("research-state-replay", canonical() + "|audit[" +
                                                                  list("records", std::move(audit_values), false) + "]");
}

StableId ResearchState::strategy_context_id() const {
  // Strategy failure memory, attempt history, transition audit records, and
  // resource counters are execution bookkeeping. They must not make a
  // genuinely unchanged mathematical state appear new to FailureMemory.
  std::string context = problem.canonical() + canonical_values("active_goals", active_goals,
                                             [](const auto& value) { return value.canonical(); }) +
          canonical_values("solved_goals", solved_goals,
                           [](const auto& value) { return value.canonical(); }) +
          canonical_values("unresolved_goals", unresolved_goals,
                           [](const auto& value) { return value.canonical(); }) +
          canonical_values("conjectures", generated_conjectures,
                           [](const auto& value) { return value.canonical(); }) +
          canonical_values("accepted_lemmas", accepted_derived_lemmas,
                           [](const auto& value) { return value.canonical(); }) +
          canonical_values("open_obligations", open_proof_obligations,
                           [](const auto& value) { return value.canonical(); }) +
          canonical_values("evidence", evidence,
                           [](const auto& value) { return value.canonical(); });
  if (!lemma_repository.empty()) context += lemma_repository.canonical();
  return semantic::deterministic_id("research-strategy-context", context);
}

bool ResearchState::exact_strategy_attempt_blocked(const StableId& strategy_id,
                                                   const std::vector<StableId>& assumptions,
                                                   const std::string& scope_id) const {
  const auto current_state_id = stable_id.empty()
                                    ? semantic::deterministic_id("research-state", canonical())
                                    : stable_id;
  if (failure_memory.blocks_exact_repeat(current_state_id, strategy_id, assumptions, scope_id)) return true;
  const auto context_id = strategy_context_id();
  return std::any_of(failure_memory.records.begin(), failure_memory.records.end(), [&](const auto& record) {
    return record.replay_key == context_id && record.strategy_id == strategy_id && record.scope_id == scope_id &&
           [&] {
             auto left = record.assumptions;
             auto right = assumptions;
             std::sort(left.begin(), left.end());
             std::sort(right.begin(), right.end());
             return left == right;
           }();
  });
}

}  // namespace opforge::research::v3
