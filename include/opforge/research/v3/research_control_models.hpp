#pragma once

#include "opforge/research/v3/strategy_models.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class ResearchControlTermination {
  TargetProved,
  TargetFalsified,
  OpenUnresolved,
  FrontierExhaustedRelative,
  ResourceBudgetEnded,
  UnsupportedLanguage,
  InvalidProblem,
  NoProgressRelative
};

enum class ResearchTargetStatus { Open, Proved, Falsified };

enum class ResearchOutcomeCategory {
  SuccessProgress,
  SuccessTargetProved,
  SuccessTargetFalsified,
  RecoverableDeadEnd,
  RecoverableMissingPremise,
  RecoverableNoProgress,
  RecoverableRelativeExhaustion,
  TerminalUnsupported,
  TerminalInvalidProblem,
  TerminalResourceEnd,
  OpenContinue,
  DuplicateState,
  CycleDetected
};

enum class ResearchBacktrackReason {
  RecoverableDeadEnd,
  NoProgress,
  ExactRepeatedState,
  BranchRelativeExhaustion,
  MissingPremise,
  DuplicateState,
  PolicyExploresTie
};

const char* to_string(ResearchControlTermination value);
const char* to_string(ResearchTargetStatus value);
const char* to_string(ResearchOutcomeCategory value);
const char* to_string(ResearchBacktrackReason value);

struct ResearchControlPolicy {
  std::size_t max_research_steps{8};
  std::size_t max_frontier_states{32};
  std::size_t max_backtracks{8};
  std::size_t max_strategy_attempts{32};
  std::size_t max_conjectures_generated{64};
  std::size_t max_active_goals{32};
  std::size_t max_proof_obligations{64};
  std::size_t max_structural_budget{256};
  std::size_t max_alternatives_per_state{2};
  std::size_t max_state_depth{8};
  bool detect_cycles{true};
  bool avoid_equivalent_states{true};
  bool retain_abandoned_branches{true};
  // Opt-in orchestration edge used by the single V3.8C-S autonomous
  // entrypoint. Historical scheduled controllers keep their prior behavior.
  bool enable_autonomous_goal_bootstrap{false};
  std::string scope_id{"v3.4-bounded-research"};
  std::uint64_t deterministic_seed{0};
  StrategyPolicy strategy_policy;
  StrategySelectionPolicy selection_policy;
  StrategyExecutionPolicy execution_policy;

  bool valid(std::string* reason = nullptr) const;
  std::string canonical() const;
};

struct ResearchProgressRecord {
  std::size_t unresolved_goals_before{0};
  std::size_t unresolved_goals_after{0};
  std::size_t open_obligations_before{0};
  std::size_t open_obligations_after{0};
  std::size_t target_dependency_reduction{0};
  std::size_t newly_reachable_goal_components{0};
  std::size_t new_nonduplicate_conjectures{0};
  std::size_t new_structural_intermediates{0};
  std::size_t successful_trusted_reformulations{0};
  std::size_t exact_counterexamples{0};
  bool canonical_state_changed{false};
  bool made_progress{false};

  std::string canonical() const;
};

struct ResearchCheckpoint {
  StableId checkpoint_id;
  StableId state_id;
  StableId parent_checkpoint_id;
  std::size_t research_depth{0};
  std::size_t transition_log_position{0};
  std::vector<StrategyCandidate> strategy_alternatives_remaining;
  ResourceUsage resource_snapshot;
  StableId provenance_digest;
  ResearchState state;

  void refresh_id();
  std::string canonical() const;
};

struct ResearchFrontierEntry {
  StableId entry_id;
  StableId state_id;
  StableId parent_state_id;
  StableId checkpoint_id;
  StableId parent_checkpoint_id;
  std::size_t depth{0};
  StableId generating_strategy_attempt_id;
  std::vector<StableId> active_goal_ids;
  std::vector<StableId> unresolved_obligation_ids;
  std::vector<StableId> branch_local_failure_ids;
  ResourceUsage accumulated_resource_cost;
  std::vector<StrategyCandidate> alternatives_remaining;
  std::vector<StableId> ancestor_state_contexts;
  ResearchTrace provenance;
  ResearchState state;
  std::string priority_key;

  void refresh_id();
  std::string canonical() const;
};

struct ResearchBacktrackRecord {
  StableId from_entry_id;
  StableId to_checkpoint_id;
  StableId failed_strategy_id;
  ResearchBacktrackReason reason{ResearchBacktrackReason::RecoverableDeadEnd};
  std::size_t depth_before{0};
  std::size_t depth_after{0};
  std::string evidence;

  std::string canonical() const;
};

struct ResearchEpisodeTraceRecord {
  std::size_t sequence{0};
  StableId entry_id;
  StableId before_state_id;
  StableId after_state_id;
  StableId strategy_id;
  ResearchOutcomeCategory category{ResearchOutcomeCategory::OpenContinue};
  ResearchBacktrackReason backtrack_reason{ResearchBacktrackReason::RecoverableDeadEnd};
  bool backtracked{false};
  std::string detail;

  std::string canonical() const;
};

struct ResearchEpisodeResult {
  StableId initial_state_id;
  StableId final_state_id;
  ResearchState final_state;
  ResearchControlTermination termination{ResearchControlTermination::OpenUnresolved};
  ResearchTargetStatus target_status{ResearchTargetStatus::Open};
  std::string termination_reason;

  std::size_t states_created{0};
  std::size_t states_explored{0};
  std::size_t unique_states{0};
  std::size_t duplicate_states_avoided{0};
  std::size_t strategies_enumerated{0};
  std::size_t strategies_selected{0};
  std::size_t strategies_executed{0};
  std::size_t successful_progress_steps{0};
  std::size_t recoverable_dead_ends{0};
  std::size_t terminal_failures{0};
  std::size_t backtracks{0};
  std::size_t exact_repeats_avoided{0};
  std::size_t cycles_avoided{0};
  std::size_t frontier_entries_created{0};
  std::size_t checkpoints_created{0};
  std::size_t conjectures_generated{0};
  std::size_t subgoals_generated{0};
  std::size_t proof_obligations{0};
  std::size_t abandoned_branches{0};
  std::size_t frontier_exhausted_episodes{0};
  std::size_t budget_ended_episodes{0};
  std::size_t open_unresolved_episodes{0};
  std::size_t target_proved{0};
  std::size_t target_falsified{0};
  std::size_t false_trusted_promotions{0};
  std::size_t negative_control_violations{0};

  ResourceUsage resources;
  std::vector<ResearchFrontierEntry> frontier_entries;
  std::vector<ResearchCheckpoint> checkpoints;
  std::vector<ResearchBacktrackRecord> backtrack_records;
  std::vector<ResearchEpisodeTraceRecord> trace;
  std::vector<FailureRecord> failures;
  std::vector<StableId> abandoned_branch_ids;
  std::vector<StrategyCandidate> surviving_alternatives;
  StableId provenance_trace_digest;
  StableId episode_digest;

  void refresh_digests();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
