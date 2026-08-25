#include "opforge/research/v3/agenda.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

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

const char* to_string(AgendaItemKind value) {
  switch (value) {
    case AgendaItemKind::ActiveGoal: return "ACTIVE_GOAL";
    case AgendaItemKind::Subgoal: return "SUBGOAL";
    case AgendaItemKind::LemmaCandidate: return "LEMMA_CANDIDATE";
    case AgendaItemKind::LemmaVerification: return "LEMMA_VERIFICATION";
    case AgendaItemKind::LemmaReuse: return "LEMMA_REUSE";
    case AgendaItemKind::FrontierBranch: return "FRONTIER_BRANCH";
    case AgendaItemKind::CounterexampleCandidate: return "COUNTEREXAMPLE_CANDIDATE";
    case AgendaItemKind::OpenPremise: return "OPEN_PREMISE";
    case AgendaItemKind::ProofObligation: return "PROOF_OBLIGATION";
    case AgendaItemKind::SuspendedTask: return "SUSPENDED_TASK";
  }
  return "UNKNOWN";
}

const char* to_string(AgendaReadiness value) {
  switch (value) {
    case AgendaReadiness::Ready: return "READY";
    case AgendaReadiness::BlockedDependency: return "BLOCKED_DEPENDENCY";
    case AgendaReadiness::BlockedVerification: return "BLOCKED_VERIFICATION";
    case AgendaReadiness::BlockedAssumption: return "BLOCKED_ASSUMPTION";
    case AgendaReadiness::OpenUnknown: return "OPEN_UNKNOWN";
    case AgendaReadiness::Unsupported: return "UNSUPPORTED";
    case AgendaReadiness::Suspended: return "SUSPENDED";
    case AgendaReadiness::Completed: return "COMPLETED";
    case AgendaReadiness::Invalidated: return "INVALIDATED";
  }
  return "UNKNOWN";
}

std::string AgendaRelevance::canonical() const {
  return list("agenda_relevance", {
      target_critical ? "target_critical" : "not_target_critical",
      newly_unblocked ? "newly_unblocked" : "not_newly_unblocked",
      std::to_string(dependency_distance), std::to_string(blocked_consumers),
      std::to_string(proof_obligation_reduction), std::to_string(trusted_premise_coverage),
      std::to_string(downstream_fanout), std::to_string(branch_depth),
      std::to_string(accumulated_branch_cost)}, false);
}

std::string AgendaResourceEstimate::canonical() const {
  return list("agenda_resource_estimate", {
      std::to_string(scheduler_iterations), std::to_string(research_steps),
      std::to_string(strategy_attempts), std::to_string(frontier_entries),
      std::to_string(lemma_generation), std::to_string(verification_requests),
      std::to_string(structural_budget), std::to_string(verification_budget)}, false);
}

void AgendaItem::refresh_id() {
  const auto identity_states = (item_kind == AgendaItemKind::FrontierBranch ||
                                (related_goal_ids.empty() && related_lemma_ids.empty()))
                                   ? values("states", related_state_ids, [](const auto& value) { return value; })
                                   : std::string("states[]");
  canonical_identity = list("agenda_item_identity", {
      to_string(item_kind), values("goals", related_goal_ids, [](const auto& value) { return value; }),
      values("lemmas", related_lemma_ids, [](const auto& value) { return value; }),
      identity_states,
      context.canonical(), regime.canonical(),
      values("assumptions", assumption_scope, [](const auto& value) { return value; }),
      dependency_scope,
      values("dependencies", dependency_ids, [](const auto& value) { return value; }),
      values("consumers", consumer_ids, [](const auto& value) { return value; }),
      }, false);
  if (!related_obligation_ids.empty()) {
    canonical_identity = list("agenda_item_identity_evidence_closure", {canonical_identity,
                                                                values("obligations", related_obligation_ids,
                                                                       [](const auto& value) { return value; })}, false);
  }
  agenda_item_id = semantic::deterministic_id("v3.6-agenda-item", canonical_identity);
}

std::string AgendaItem::canonical() const {
  std::vector<std::string> fields = {
      agenda_item_id, canonical_identity, to_string(item_kind),
      values("goals", related_goal_ids, [](const auto& value) { return value; }),
      values("lemmas", related_lemma_ids, [](const auto& value) { return value; }),
      values("states", related_state_ids, [](const auto& value) { return value; }),
      context.canonical(), regime.canonical(),
      values("assumptions", assumption_scope, [](const auto& value) { return value; }),
      dependency_scope,
      values("dependencies", dependency_ids, [](const auto& value) { return value; }),
      to_string(readiness), relevance.canonical(), resource_estimate.canonical(),
      values("blocked_by", blocked_by_ids, [](const auto& value) { return value; }),
      values("consumers", consumer_ids, [](const auto& value) { return value; }),
      provenance.canonical(), std::to_string(age), std::to_string(deferral_count), causal_trigger};
  if (!related_obligation_ids.empty())
    fields.push_back(values("obligations", related_obligation_ids, [](const auto& value) { return value; }));
  return list("agenda_item", std::move(fields), false);
}

std::string ResearchAgendaMetrics::canonical() const {
  return list("research_agenda_metrics", {
      std::to_string(full_visible_items), std::to_string(relevant_items), std::to_string(items_pruned),
      std::to_string(trusted_lemmas_consumed), std::to_string(duplicate_items_suppressed),
      std::to_string(blocked_items), std::to_string(ready_items), std::to_string(suspended_items)}, false);
}

bool ResearchAgenda::add(AgendaItem item) {
  if (item.agenda_item_id.empty() || item.canonical_identity.empty()) item.refresh_id();
  if (find_identity(item.canonical_identity) != nullptr) {
    ++metrics_.duplicate_items_suppressed;
    return false;
  }
  items_.push_back(std::move(item));
  refresh_id();
  return true;
}

const AgendaItem* ResearchAgenda::find(const StableId& id) const {
  const auto it = std::find_if(items_.begin(), items_.end(), [&](const auto& item) {
    return item.agenda_item_id == id;
  });
  return it == items_.end() ? nullptr : &*it;
}

AgendaItem* ResearchAgenda::find_mutable(const StableId& id) {
  const auto it = std::find_if(items_.begin(), items_.end(), [&](const auto& item) {
    return item.agenda_item_id == id;
  });
  return it == items_.end() ? nullptr : &*it;
}

const AgendaItem* ResearchAgenda::find_identity(const std::string& identity) const {
  const auto it = std::find_if(items_.begin(), items_.end(), [&](const auto& item) {
    return item.canonical_identity == identity;
  });
  return it == items_.end() ? nullptr : &*it;
}

void ResearchAgenda::refresh_id() {
  std::vector<std::string> item_values;
  item_values.reserve(items_.size());
  for (const auto& item : items_) item_values.push_back(item.canonical());
  agenda_id_ = semantic::deterministic_id("v3.6-research-agenda", list("agenda", {
      values("items", items_, [](const auto& value) { return value.canonical(); }), metrics_.canonical()}, false));
}

std::string ResearchAgenda::canonical() const {
  return list("research_agenda", {agenda_id_, values("items", items_, [](const auto& value) {
    return value.canonical();
  }), metrics_.canonical()}, false);
}

}  // namespace opforge::research::v3
