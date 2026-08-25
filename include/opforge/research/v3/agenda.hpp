#pragma once

#include "opforge/research/v3/lemma.hpp"
#include "opforge/research/v3/research_frontier.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class AgendaItemKind {
  ActiveGoal,
  Subgoal,
  LemmaCandidate,
  LemmaVerification,
  LemmaReuse,
  FrontierBranch,
  CounterexampleCandidate,
  OpenPremise,
  ProofObligation,
  SuspendedTask
};

enum class AgendaReadiness {
  Ready,
  BlockedDependency,
  BlockedVerification,
  BlockedAssumption,
  OpenUnknown,
  Unsupported,
  Suspended,
  Completed,
  Invalidated
};

const char* to_string(AgendaItemKind value);
const char* to_string(AgendaReadiness value);

struct AgendaRelevance {
  bool target_critical{false};
  bool newly_unblocked{false};
  std::size_t dependency_distance{0};
  std::size_t blocked_consumers{0};
  std::size_t proof_obligation_reduction{0};
  std::size_t trusted_premise_coverage{0};
  std::size_t downstream_fanout{0};
  std::size_t branch_depth{0};
  std::size_t accumulated_branch_cost{0};

  std::string canonical() const;
};

struct AgendaResourceEstimate {
  std::size_t scheduler_iterations{1};
  std::size_t research_steps{0};
  std::size_t strategy_attempts{0};
  std::size_t frontier_entries{0};
  std::size_t lemma_generation{0};
  std::size_t verification_requests{0};
  std::size_t structural_budget{0};
  std::size_t verification_budget{0};

  std::string canonical() const;
};

struct AgendaItem {
  StableId agenda_item_id;
  AgendaItemKind item_kind{AgendaItemKind::ActiveGoal};
  std::vector<StableId> related_goal_ids;
  std::vector<StableId> related_lemma_ids;
  std::vector<StableId> related_obligation_ids;
  std::vector<StableId> related_state_ids;
  semantic::Context context;
  semantic::ValidityRegime regime;
  std::vector<StableId> assumption_scope;
  // The consumer scope for a single typed dependency/reuse action. It is
  // explicit agenda data so a declaration-local branch survives scheduling.
  StableId dependency_scope;
  std::vector<StableId> dependency_ids;
  AgendaReadiness readiness{AgendaReadiness::OpenUnknown};
  AgendaRelevance relevance;
  AgendaResourceEstimate resource_estimate;
  std::vector<StableId> blocked_by_ids;
  std::vector<StableId> consumer_ids;
  semantic::Provenance provenance;
  std::size_t age{0};
  std::size_t deferral_count{0};
  std::string canonical_identity;
  std::string causal_trigger;

  void refresh_id();
  std::string canonical() const;
};

struct ResearchAgendaMetrics {
  std::size_t full_visible_items{0};
  std::size_t relevant_items{0};
  std::size_t items_pruned{0};
  std::size_t trusted_lemmas_consumed{0};
  std::size_t duplicate_items_suppressed{0};
  std::size_t blocked_items{0};
  std::size_t ready_items{0};
  std::size_t suspended_items{0};

  std::string canonical() const;
};

class ResearchAgenda {
public:
  bool add(AgendaItem item);
  const std::vector<AgendaItem>& items() const { return items_; }
  std::vector<AgendaItem>& items_mutable() { return items_; }
  const AgendaItem* find(const StableId& id) const;
  AgendaItem* find_mutable(const StableId& id);
  const AgendaItem* find_identity(const std::string& identity) const;

  void refresh_id();
  const StableId& agenda_id() const { return agenda_id_; }
  const ResearchAgendaMetrics& metrics() const { return metrics_; }
  ResearchAgendaMetrics& metrics_mutable() { return metrics_; }
  std::string canonical() const;

private:
  StableId agenda_id_;
  std::vector<AgendaItem> items_;
  ResearchAgendaMetrics metrics_;
};

}  // namespace opforge::research::v3
