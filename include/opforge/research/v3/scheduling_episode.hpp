#pragma once

#include "opforge/research/v3/research_control_models.hpp"
#include "opforge/research/v3/scheduler.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class ScheduledTermination {
  TargetProved,
  TargetFalsified,
  RelativeExhaustedOpen,
  ResourceBudgetEnded,
  Stalled,
  Unsupported,
  InvalidProblem
};

const char* to_string(ScheduledTermination value);

struct ScheduledVerificationInput {
  StableId lemma_id;
  LemmaPromotionEvidence evidence;

  std::string canonical() const;
};

struct ScheduledResearchInput {
  std::vector<ScheduledVerificationInput> verification_inputs;

  std::string canonical() const;
};

struct SchedulingResourceUsage {
  std::size_t scheduler_iterations{0};
  std::size_t research_steps{0};
  std::size_t strategy_attempts{0};
  std::size_t frontier_entries{0};
  std::size_t lemma_generation{0};
  std::size_t verification_requests{0};
  std::size_t consumed_structural_budget{0};
  std::size_t consumed_verification_budget{0};
  std::size_t goal_tasks{0};
  std::size_t lemma_tasks{0};
  std::size_t verification_tasks{0};

  std::string canonical() const;
};

struct ScheduledEpisodeMetrics {
  std::size_t logical_scenario_labels{0};
  std::size_t assertions{0};
  std::size_t distinct_problems{0};
  std::size_t scheduled_episode_runs{0};
  std::size_t scheduler_decisions{0};
  std::size_t agenda_items_created{0};
  std::size_t unique_agenda_items{0};
  std::size_t ready_transitions{0};
  std::size_t blocked_transitions{0};
  std::size_t suspended_transitions{0};
  std::size_t suspensions{0};
  std::size_t resumptions{0};
  std::size_t goals_scheduled{0};
  std::size_t lemma_tasks_scheduled{0};
  std::size_t verification_tasks_scheduled{0};
  std::size_t frontier_tasks_scheduled{0};
  std::size_t strategy_executions{0};
  std::size_t backtracks{0};
  std::size_t trusted_lemma_reuse_events{0};
  std::size_t shared_lemma_consumer_unblocks{0};
  std::size_t stalls_detected{0};
  std::size_t fairness_promotions{0};
  std::size_t exact_repeats_suppressed{0};
  std::size_t agenda_duplicates_suppressed{0};
  std::size_t cycles_suppressed{0};
  std::size_t invalidated_items{0};
  std::size_t resource_ended_episodes{0};
  std::size_t relative_exhausted_open_episodes{0};
  std::size_t target_progress_events{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::size_t deterministic_replay_equal{0};
  std::size_t full_visible_items{0};
  std::size_t relevant_agenda_items{0};
  std::size_t items_pruned{0};
  std::size_t trusted_lemmas_consumed{0};

  // Evidence-preserving scheduling replaces the historical aggregate
  // target-progress counter with auditable epistemic categories. The legacy
  // field remains above for historical report compatibility.
  std::size_t structural_state_progress{0};
  std::size_t goal_dependency_progress{0};
  std::size_t conjecture_progress{0};
  std::size_t lemma_candidate_progress{0};
  std::size_t trusted_knowledge_progress{0};
  std::size_t proof_obligation_progress{0};
  std::size_t target_epistemic_progress{0};
  std::size_t target_proved_events{0};
  std::size_t target_falsified_events{0};
  std::size_t proof_obligation_items_created{0};
  std::size_t proof_obligation_items_selected{0};
  std::size_t verification_requests_from_obligations{0};
  std::size_t verification_discharged{0};
  std::size_t verification_open{0};
  std::size_t verification_unsupported{0};
  std::size_t verification_suspended{0};

  // Typed parent-closure accounting. These counters describe lifecycle
  // transitions, not benchmark classifications.
  std::size_t required_consumers_total{0};
  std::size_t required_consumers_closed{0};
  std::size_t parent_readiness_transitions{0};
  std::size_t parent_reenqueue_events{0};
  std::size_t parent_agenda_items_created{0};
  std::size_t parent_agenda_items_selected{0};
  std::size_t root_obligations_created_after_consumer_closure{0};
  std::size_t root_verifications_after_consumer_closure{0};
  std::size_t root_discharges_after_consumer_closure{0};
  std::size_t redundant_work_suppressed_after_dependency_completion{0};
  std::size_t post_consumer_budget_spend{0};

  std::string canonical() const;
};

struct ScheduledStepRecord {
  std::size_t sequence{0};
  StableId agenda_item_id;
  StableId strategy_id;
  AgendaItemKind item_kind{AgendaItemKind::ActiveGoal};
  AgendaReadiness readiness{AgendaReadiness::Ready};
  ResearchBacktrackReason backtrack_reason{ResearchBacktrackReason::RecoverableDeadEnd};
  StableId before_state_id;
  StableId after_state_id;
  std::string canonical_progress_before;
  std::string canonical_progress_after;
  std::vector<StableId> trusted_ids;
  bool target_progress{false};
  std::size_t scheduler_iteration{0};
  ResourceUsage budget_snapshot;
  bool canonical_state_changed{false};
  std::string action;
  std::string causal_change;
  std::vector<StableId> new_conjecture_ids;
  std::vector<StableId> new_lemma_ids;
  std::vector<StableId> new_trusted_ids;
  bool target_epistemic_progress{false};

  std::string canonical() const;
};

struct ScheduledResearchEpisodeResult {
  StableId initial_state_id;
  StableId final_state_id;
  ResearchState final_state;
  ResearchFrontier final_frontier;
  ResearchAgenda final_agenda;
  ScheduledTermination termination{ScheduledTermination::RelativeExhaustedOpen};
  std::string termination_reason;
  SchedulingResourceUsage resources;
  ScheduledEpisodeMetrics metrics;
  std::vector<ScheduleDecision> decisions;
  std::vector<AgendaReadinessTransition> readiness_transitions;
  std::vector<ScheduledStepRecord> steps;
  std::string episode_digest;

  void refresh_digest();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
