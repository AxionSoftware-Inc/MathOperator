#pragma once

#include "opforge/research/v3/agenda.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace opforge::research::v3 {

struct ResearchSchedulingPolicy {
  std::size_t max_scheduler_iterations{24};
  std::size_t max_agenda_items{128};
  std::size_t max_stall_iterations{3};
  std::size_t fairness_age_threshold{3};
  std::size_t max_deferrals{8};
  bool enable_fairness{true};
  bool schedule_verification_tasks{true};
  bool allow_goal_tasks{true};
  bool allow_lemma_tasks{true};
  bool allow_frontier_tasks{true};
  bool allow_repair_tasks{true};
  bool allow_reuse_tasks{true};
  bool allow_counterexample_tasks{true};
  // Ordinary ProofObligation and generated-lemma verification are dispatched
  // through Layer 19 only when this generic capability is declared by the
  // caller.  It is not benchmark- or target-specific.
  bool enable_evidence_preserving_closure{false};
  std::string scope_id{"v3.6-relevance-directed-scheduling"};
  std::uint64_t deterministic_seed{0};

  bool valid(std::string* reason = nullptr) const;
  std::string canonical() const;
};

struct ScheduleDecisionKey {
  int runnable_rank{1};
  int bounded_service_rank{1};
  int target_critical_rank{1};
  int newly_unblocked_rank{1};
  std::size_t downstream_impact{0};
  std::size_t trusted_coverage{0};
  std::size_t structural_cost{0};
  std::size_t fairness_rank{1};
  std::size_t age{0};
  StableId canonical_item_id;

  std::string canonical() const;
};

struct ScheduleDecision {
  std::size_t sequence{0};
  StableId selected_item_id;
  AgendaItemKind item_kind{AgendaItemKind::ActiveGoal};
  AgendaReadiness readiness{AgendaReadiness::OpenUnknown};
  ScheduleDecisionKey key;
  bool selected{false};
  std::vector<std::string> rationale;
  std::vector<std::string> causal_changes;

  std::string canonical() const;
};

struct AgendaReadinessTransition {
  StableId agenda_item_id;
  AgendaReadiness before{AgendaReadiness::OpenUnknown};
  AgendaReadiness after{AgendaReadiness::OpenUnknown};
  std::string cause;

  std::string canonical() const;
};

struct ScheduleSelectionResult {
  bool selected{false};
  ScheduleDecision decision;
  std::string reason;
};

class ResearchScheduler {
public:
  ResearchAgenda build_agenda(const ResearchState& state,
                              const ResearchFrontier& frontier,
                              const LemmaRepository& repository,
                              const ResearchSchedulingPolicy& policy = {}) const;

  ResearchAgenda update_agenda(const ResearchAgenda& previous,
                               const ResearchState& state,
                               const ResearchFrontier& frontier,
                               const LemmaRepository& repository,
                               const ResearchSchedulingPolicy& policy = {}) const;

  ScheduleSelectionResult select_next(const ResearchAgenda& agenda,
                                      const ResearchSchedulingPolicy& policy = {}) const;

  std::vector<AgendaReadinessTransition> readiness_transitions(const ResearchAgenda& previous,
                                                               const ResearchAgenda& current) const;
};

}  // namespace opforge::research::v3
