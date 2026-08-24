#include "opforge/research/v3/research_control_models.hpp"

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

std::string checkpoint_identity(const ResearchCheckpoint& checkpoint) {
  return list("research_checkpoint_identity", {
      checkpoint.state_id, checkpoint.parent_checkpoint_id, std::to_string(checkpoint.research_depth),
      std::to_string(checkpoint.transition_log_position),
      values("alternatives", checkpoint.strategy_alternatives_remaining,
             [](const auto& value) { return value.canonical(); }),
      checkpoint.resource_snapshot.canonical(), checkpoint.provenance_digest,
      checkpoint.state.strategy_context_id()}, false);
}

std::string frontier_identity(const ResearchFrontierEntry& entry) {
  return list("research_frontier_entry_identity", {
      entry.state_id, entry.parent_state_id, entry.checkpoint_id, entry.parent_checkpoint_id,
      std::to_string(entry.depth), entry.generating_strategy_attempt_id,
      values("alternatives", entry.alternatives_remaining, [](const auto& value) { return value.canonical(); }),
      values("ancestors", entry.ancestor_state_contexts, [](const auto& value) { return value; }),
      entry.priority_key, entry.state.strategy_context_id()}, false);
}

std::string trace_values(const std::vector<ResearchEpisodeTraceRecord>& trace) {
  return values("trace", trace, [](const auto& value) { return value.canonical(); }, false);
}

std::string episode_payload(const ResearchEpisodeResult& result) {
  return list("research_episode_payload", {
      result.initial_state_id, result.final_state_id, result.final_state.canonical(),
      to_string(result.termination), to_string(result.target_status), result.termination_reason,
      std::to_string(result.states_created), std::to_string(result.states_explored),
      std::to_string(result.unique_states), std::to_string(result.duplicate_states_avoided),
      std::to_string(result.strategies_enumerated), std::to_string(result.strategies_selected),
      std::to_string(result.strategies_executed), std::to_string(result.successful_progress_steps),
      std::to_string(result.recoverable_dead_ends), std::to_string(result.terminal_failures),
      std::to_string(result.backtracks), std::to_string(result.exact_repeats_avoided),
      std::to_string(result.cycles_avoided), std::to_string(result.frontier_entries_created),
      std::to_string(result.checkpoints_created), std::to_string(result.conjectures_generated),
      std::to_string(result.subgoals_generated), std::to_string(result.proof_obligations),
      std::to_string(result.abandoned_branches), std::to_string(result.frontier_exhausted_episodes),
      std::to_string(result.budget_ended_episodes), std::to_string(result.open_unresolved_episodes),
      std::to_string(result.target_proved), std::to_string(result.target_falsified),
      std::to_string(result.false_trusted_promotions), std::to_string(result.negative_control_violations),
      result.resources.canonical(),
      values("frontier_entries", result.frontier_entries, [](const auto& value) { return value.canonical(); }, false),
      values("checkpoints", result.checkpoints, [](const auto& value) { return value.canonical(); }, false),
      values("backtracks", result.backtrack_records, [](const auto& value) { return value.canonical(); }, false),
      trace_values(result.trace), values("failures", result.failures, [](const auto& value) { return value.canonical(); }, false),
      values("abandoned", result.abandoned_branch_ids, [](const auto& value) { return value; }),
      values("alternatives", result.surviving_alternatives, [](const auto& value) { return value.canonical(); }),
      result.provenance_trace_digest}, false);
}

}  // namespace

const char* to_string(ResearchControlTermination value) {
  switch (value) {
    case ResearchControlTermination::TargetProved: return "TARGET_PROVED";
    case ResearchControlTermination::TargetFalsified: return "TARGET_FALSIFIED";
    case ResearchControlTermination::OpenUnresolved: return "OPEN_UNRESOLVED";
    case ResearchControlTermination::FrontierExhaustedRelative: return "FRONTIER_EXHAUSTED_RELATIVE";
    case ResearchControlTermination::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case ResearchControlTermination::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case ResearchControlTermination::InvalidProblem: return "INVALID_PROBLEM";
    case ResearchControlTermination::NoProgressRelative: return "NO_PROGRESS_RELATIVE";
  }
  return "UNKNOWN";
}

const char* to_string(ResearchTargetStatus value) {
  switch (value) {
    case ResearchTargetStatus::Open: return "OPEN";
    case ResearchTargetStatus::Proved: return "PROVED";
    case ResearchTargetStatus::Falsified: return "FALSIFIED";
  }
  return "UNKNOWN";
}

const char* to_string(ResearchOutcomeCategory value) {
  switch (value) {
    case ResearchOutcomeCategory::SuccessProgress: return "SUCCESS_PROGRESS";
    case ResearchOutcomeCategory::SuccessTargetProved: return "SUCCESS_TARGET_PROVED";
    case ResearchOutcomeCategory::SuccessTargetFalsified: return "SUCCESS_TARGET_FALSIFIED";
    case ResearchOutcomeCategory::RecoverableDeadEnd: return "RECOVERABLE_DEAD_END";
    case ResearchOutcomeCategory::RecoverableMissingPremise: return "RECOVERABLE_MISSING_PREMISE";
    case ResearchOutcomeCategory::RecoverableNoProgress: return "RECOVERABLE_NO_PROGRESS";
    case ResearchOutcomeCategory::RecoverableRelativeExhaustion: return "RECOVERABLE_RELATIVE_EXHAUSTION";
    case ResearchOutcomeCategory::TerminalUnsupported: return "TERMINAL_UNSUPPORTED";
    case ResearchOutcomeCategory::TerminalInvalidProblem: return "TERMINAL_INVALID_PROBLEM";
    case ResearchOutcomeCategory::TerminalResourceEnd: return "TERMINAL_RESOURCE_END";
    case ResearchOutcomeCategory::OpenContinue: return "OPEN_CONTINUE";
    case ResearchOutcomeCategory::DuplicateState: return "DUPLICATE_STATE";
    case ResearchOutcomeCategory::CycleDetected: return "CYCLE_DETECTED";
  }
  return "UNKNOWN";
}

const char* to_string(ResearchBacktrackReason value) {
  switch (value) {
    case ResearchBacktrackReason::RecoverableDeadEnd: return "RECOVERABLE_DEAD_END";
    case ResearchBacktrackReason::NoProgress: return "NO_PROGRESS";
    case ResearchBacktrackReason::ExactRepeatedState: return "EXACT_REPEATED_STATE";
    case ResearchBacktrackReason::BranchRelativeExhaustion: return "BRANCH_RELATIVE_EXHAUSTION";
    case ResearchBacktrackReason::MissingPremise: return "MISSING_PREMISE";
    case ResearchBacktrackReason::DuplicateState: return "DUPLICATE_STATE";
    case ResearchBacktrackReason::PolicyExploresTie: return "POLICY_EXPLORES_TIE";
  }
  return "UNKNOWN";
}

bool ResearchControlPolicy::valid(std::string* reason) const {
  const auto reject = [&](const std::string& message) {
    if (reason) *reason = message;
    return false;
  };
  if (max_research_steps == 0) return reject("max_research_steps must be positive");
  if (max_frontier_states == 0) return reject("max_frontier_states must be positive");
  if (max_strategy_attempts == 0) return reject("max_strategy_attempts must be positive");
  if (max_conjectures_generated == 0) return reject("max_conjectures_generated must be positive");
  if (max_active_goals == 0) return reject("max_active_goals must be positive");
  if (max_proof_obligations == 0) return reject("max_proof_obligations must be positive");
  if (max_structural_budget == 0) return reject("max_structural_budget must be positive");
  if (max_alternatives_per_state == 0) return reject("max_alternatives_per_state must be positive");
  if (max_state_depth == 0) return reject("max_state_depth must be positive");
  if (scope_id.empty()) return reject("scope_id must be declared");
  if (strategy_policy.max_candidates == 0) return reject("strategy candidate bound must be positive");
  return true;
}

std::string ResearchControlPolicy::canonical() const {
  std::vector<std::string> fields = {
      std::to_string(max_research_steps), std::to_string(max_frontier_states),
      std::to_string(max_backtracks), std::to_string(max_strategy_attempts),
      std::to_string(max_conjectures_generated), std::to_string(max_active_goals),
      std::to_string(max_proof_obligations), std::to_string(max_structural_budget),
      std::to_string(max_alternatives_per_state), std::to_string(max_state_depth),
      detect_cycles ? "detect_cycles" : "no_cycle_detection",
      avoid_equivalent_states ? "avoid_equivalent_states" : "allow_equivalent_states",
      retain_abandoned_branches ? "retain_abandoned" : "drop_abandoned", scope_id,
      std::to_string(deterministic_seed), strategy_policy.canonical(), selection_policy.canonical(),
      execution_policy.canonical()};
  if (enable_autonomous_goal_bootstrap)
    fields.push_back("autonomous_goal_bootstrap_v1");
  return list("research_control_policy", std::move(fields), false);
}

std::string ResearchProgressRecord::canonical() const {
  return list("research_progress", {
      std::to_string(unresolved_goals_before), std::to_string(unresolved_goals_after),
      std::to_string(open_obligations_before), std::to_string(open_obligations_after),
      std::to_string(target_dependency_reduction), std::to_string(newly_reachable_goal_components),
      std::to_string(new_nonduplicate_conjectures), std::to_string(new_structural_intermediates),
      std::to_string(successful_trusted_reformulations), std::to_string(exact_counterexamples),
      canonical_state_changed ? "state_changed" : "state_unchanged", made_progress ? "progress" : "no_progress"}, false);
}

void ResearchCheckpoint::refresh_id() {
  checkpoint_id = semantic::deterministic_id("v3.4-research-checkpoint", checkpoint_identity(*this));
}

std::string ResearchCheckpoint::canonical() const {
  return list("research_checkpoint", {checkpoint_id, checkpoint_identity(*this), state_id,
                                       parent_checkpoint_id, std::to_string(research_depth),
                                       std::to_string(transition_log_position),
                                       values("alternatives", strategy_alternatives_remaining,
                                              [](const auto& value) { return value.canonical(); }),
                                       resource_snapshot.canonical(), provenance_digest, state.canonical()}, false);
}

void ResearchFrontierEntry::refresh_id() {
  entry_id = semantic::deterministic_id("v3.4-research-frontier-entry", frontier_identity(*this));
}

std::string ResearchFrontierEntry::canonical() const {
  return list("research_frontier_entry", {entry_id, frontier_identity(*this), state_id, parent_state_id,
                                            checkpoint_id, parent_checkpoint_id, std::to_string(depth),
                                            generating_strategy_attempt_id,
                                            values("active_goals", active_goal_ids, [](const auto& value) { return value; }),
                                            values("obligations", unresolved_obligation_ids,
                                                   [](const auto& value) { return value; }),
                                            values("branch_failures", branch_local_failure_ids,
                                                   [](const auto& value) { return value; }),
                                            accumulated_resource_cost.canonical(),
                                            values("alternatives", alternatives_remaining,
                                                   [](const auto& value) { return value.canonical(); }),
                                            values("ancestors", ancestor_state_contexts,
                                                   [](const auto& value) { return value; }, false),
                                            provenance.canonical(), state.canonical(), priority_key}, false);
}

std::string ResearchBacktrackRecord::canonical() const {
  return list("research_backtrack", {from_entry_id, to_checkpoint_id, failed_strategy_id,
                                      to_string(reason), std::to_string(depth_before),
                                      std::to_string(depth_after), evidence}, false);
}

std::string ResearchEpisodeTraceRecord::canonical() const {
  return list("research_episode_trace", {std::to_string(sequence), entry_id, before_state_id,
                                           after_state_id, strategy_id, to_string(category),
                                           to_string(backtrack_reason), backtracked ? "backtracked" : "continued",
                                           detail}, false);
}

void ResearchEpisodeResult::refresh_digests() {
  provenance_trace_digest = semantic::deterministic_id("v3.4-research-provenance", trace_values(trace));
  episode_digest = semantic::deterministic_id("v3.4-research-episode", episode_payload(*this));
}

std::string ResearchEpisodeResult::canonical() const {
  return list("research_episode", {episode_payload(*this), provenance_trace_digest, episode_digest}, false);
}

}  // namespace opforge::research::v3
