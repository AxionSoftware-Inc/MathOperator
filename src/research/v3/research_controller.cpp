#include "opforge/research/v3/research_controller.hpp"

#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/validation.hpp"

#include <algorithm>
#include <set>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::vector<StableId> goal_ids(const std::vector<GoalRecord>& goals) {
  std::vector<StableId> result;
  result.reserve(goals.size());
  for (const auto& goal : goals) result.push_back(goal.stable_id);
  return result;
}

std::vector<StableId> obligation_ids(const ResearchState& state) {
  std::vector<StableId> result;
  result.reserve(state.open_proof_obligations.size());
  for (const auto& obligation : state.open_proof_obligations) result.push_back(obligation.id);
  return result;
}

std::vector<StableId> failure_ids(const ResearchState& state) {
  std::vector<StableId> result;
  result.reserve(state.failure_memory.records.size());
  for (const auto& failure : state.failure_memory.records) result.push_back(failure.stable_id);
  return result;
}

std::size_t unresolved_goal_count(const ResearchState& state) {
  return state.active_goals.size() + state.unresolved_goals.size();
}

template <typename T, typename F>
std::size_t new_values(const std::vector<T>& before, const std::vector<T>& after, F identity) {
  std::set<std::string> known;
  for (const auto& item : before) known.insert(identity(item));
  std::size_t result = 0;
  for (const auto& item : after) {
    if (!known.count(identity(item))) ++result;
  }
  return result;
}

std::size_t dependency_count(const ResearchState& state) {
  std::size_t result = 0;
  for (const auto* goals : {&state.active_goals, &state.unresolved_goals}) {
    for (const auto& goal : *goals) result += goal.dependencies.size();
  }
  return result;
}

ResearchState focus_state(const ResearchState& input, const StrategyCandidate& candidate) {
  ResearchState result = input;
  if (candidate.applicable_goal_ids.empty()) return result;
  const auto wanted = candidate.applicable_goal_ids.front();
  auto focus = [&](std::vector<GoalRecord>& goals) {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.stable_id == wanted;
    });
    if (it != goals.end() && it != goals.begin()) {
      auto selected = *it;
      goals.erase(it);
      goals.insert(goals.begin(), std::move(selected));
      return true;
    }
    return it != goals.end();
  };
  if (!focus(result.active_goals)) focus(result.unresolved_goals);
  // ResearchState canonicalization sorts goal collections, so this focus is a
  // controller-local scheduling choice and does not create a new mathematical
  // state identity.
  result.refresh_id();
  return result;
}

ResearchState focus_generated_subgoal(const ResearchState& input,
                                      const std::vector<GoalRecord>& generated) {
  if (generated.empty()) return input;
  StrategyCandidate focus;
  focus.applicable_goal_ids.push_back(generated.front().stable_id);
  return focus_state(input, focus);
}

ResearchTargetStatus target_status(const ResearchState& state) {
  if (std::any_of(state.solved_goals.begin(), state.solved_goals.end(),
                  [](const auto& goal) { return goal.status == GoalStatus::Proved; })) {
    return ResearchTargetStatus::Proved;
  }
  if (std::any_of(state.solved_goals.begin(), state.solved_goals.end(),
                  [](const auto& goal) { return goal.status == GoalStatus::Falsified; })) {
    return ResearchTargetStatus::Falsified;
  }
  return ResearchTargetStatus::Open;
}

ResearchProgressRecord progress_between(const ResearchState& before, const ResearchState& after,
                                         const StrategyExecutionResult* execution) {
  ResearchProgressRecord progress;
  progress.unresolved_goals_before = unresolved_goal_count(before);
  progress.unresolved_goals_after = unresolved_goal_count(after);
  progress.open_obligations_before = before.open_proof_obligations.size();
  progress.open_obligations_after = after.open_proof_obligations.size();
  const auto before_dependencies = dependency_count(before);
  const auto after_dependencies = dependency_count(after);
  progress.target_dependency_reduction = before_dependencies > after_dependencies
                                             ? before_dependencies - after_dependencies
                                             : 0;
  progress.newly_reachable_goal_components = new_values(
      before.active_goals, after.active_goals, [](const auto& value) { return value.stable_id; });
  progress.new_nonduplicate_conjectures = new_values(
      before.generated_conjectures, after.generated_conjectures, [](const auto& value) { return value.stable_id; });
  if (execution) {
    for (const auto& artifact : execution->construction_artifacts) {
      ++progress.new_structural_intermediates;
      if (artifact.family == StrategyFamily::EquivalentReformulation) {
        ++progress.successful_trusted_reformulations;
      }
      if (artifact.kind == "exact_counterexample_candidate") ++progress.exact_counterexamples;
    }
  }
  progress.canonical_state_changed = before.strategy_context_id() != after.strategy_context_id();
  progress.made_progress = progress.unresolved_goals_after < progress.unresolved_goals_before ||
                            progress.open_obligations_after < progress.open_obligations_before ||
                            progress.target_dependency_reduction > 0 ||
                            progress.newly_reachable_goal_components > 0 ||
                            progress.new_nonduplicate_conjectures > 0 ||
                            progress.new_structural_intermediates > 0 ||
                            progress.successful_trusted_reformulations > 0 ||
                            progress.exact_counterexamples > 0;
  return progress;
}

ResearchOutcomeCategory category_for(const StrategyExecutionResult& execution,
                                     const ResearchProgressRecord& progress,
                                     const ResearchState& after) {
  if (after.termination == ResearchTermination::Proved) return ResearchOutcomeCategory::SuccessTargetProved;
  if (after.termination == ResearchTermination::Falsified) return ResearchOutcomeCategory::SuccessTargetFalsified;
  if (execution.termination == StrategyTermination::BudgetEnded ||
      after.termination == ResearchTermination::ResourceBudgetEnded) {
    return ResearchOutcomeCategory::TerminalResourceEnd;
  }
  if (execution.termination == StrategyTermination::SearchExhaustedRelative) {
    return ResearchOutcomeCategory::RecoverableRelativeExhaustion;
  }
  if (execution.termination == StrategyTermination::Completed) {
    return progress.made_progress ? ResearchOutcomeCategory::SuccessProgress
                                  : ResearchOutcomeCategory::RecoverableNoProgress;
  }
  if (execution.failures.empty()) return ResearchOutcomeCategory::RecoverableDeadEnd;
  switch (execution.failures.front().reason) {
    case FailureReason::MissingPremise:
    case FailureReason::ProofObligationUnsupported:
      return ResearchOutcomeCategory::RecoverableMissingPremise;
    case FailureReason::SearchSpaceExhaustedRelative:
      return ResearchOutcomeCategory::RecoverableRelativeExhaustion;
    case FailureReason::UnsupportedLanguage:
    case FailureReason::UnsupportedConstructor:
    case FailureReason::Contradiction:
      return ResearchOutcomeCategory::TerminalUnsupported;
    case FailureReason::InvalidStrategyPrecondition:
    case FailureReason::TypeMismatch:
      return ResearchOutcomeCategory::TerminalInvalidProblem;
    case FailureReason::ResourceBudgetEnded:
      return ResearchOutcomeCategory::TerminalResourceEnd;
    case FailureReason::DuplicateState:
      return ResearchOutcomeCategory::DuplicateState;
    case FailureReason::NoProgress:
    case FailureReason::FormalProofRejected:
    case FailureReason::CounterexampleFound:
      return ResearchOutcomeCategory::RecoverableNoProgress;
  }
  return ResearchOutcomeCategory::RecoverableDeadEnd;
}

ResearchBacktrackReason backtrack_reason(ResearchOutcomeCategory category) {
  switch (category) {
    case ResearchOutcomeCategory::RecoverableMissingPremise: return ResearchBacktrackReason::MissingPremise;
    case ResearchOutcomeCategory::RecoverableRelativeExhaustion:
      return ResearchBacktrackReason::BranchRelativeExhaustion;
    case ResearchOutcomeCategory::RecoverableNoProgress: return ResearchBacktrackReason::NoProgress;
    case ResearchOutcomeCategory::DuplicateState:
    case ResearchOutcomeCategory::CycleDetected: return ResearchBacktrackReason::DuplicateState;
    default: return ResearchBacktrackReason::RecoverableDeadEnd;
  }
}

ResearchControlTermination map_state_termination(ResearchTermination value) {
  switch (value) {
    case ResearchTermination::Proved: return ResearchControlTermination::TargetProved;
    case ResearchTermination::Falsified: return ResearchControlTermination::TargetFalsified;
    case ResearchTermination::ResourceBudgetEnded: return ResearchControlTermination::ResourceBudgetEnded;
    case ResearchTermination::UnsupportedLanguage: return ResearchControlTermination::UnsupportedLanguage;
    case ResearchTermination::InvalidProblem: return ResearchControlTermination::InvalidProblem;
    case ResearchTermination::SearchExhaustedRelative:
      return ResearchControlTermination::FrontierExhaustedRelative;
    case ResearchTermination::Active:
    case ResearchTermination::UnresolvedOpen: return ResearchControlTermination::OpenUnresolved;
  }
  return ResearchControlTermination::OpenUnresolved;
}

ResearchFrontierEntry make_entry(const ResearchState& state, const StableId& parent_state_id,
                                 const StableId& parent_checkpoint_id, const StableId& generating_attempt_id,
                                 std::size_t depth, std::vector<StrategyCandidate> alternatives,
                                 std::vector<StableId> ancestors, ResearchTrace provenance) {
  ResearchFrontierEntry entry;
  entry.state = state;
  entry.state.refresh_id();
  entry.state_id = entry.state.stable_id;
  entry.parent_state_id = parent_state_id;
  entry.parent_checkpoint_id = parent_checkpoint_id;
  entry.depth = depth;
  entry.generating_strategy_attempt_id = generating_attempt_id;
  entry.active_goal_ids = goal_ids(entry.state.active_goals);
  entry.unresolved_obligation_ids = obligation_ids(entry.state);
  entry.branch_local_failure_ids = failure_ids(entry.state);
  entry.alternatives_remaining = std::move(alternatives);
  entry.ancestor_state_contexts = std::move(ancestors);
  entry.provenance = std::move(provenance);
  entry.priority_key = semantic::deterministic_id(
      "v3.4-frontier-priority", entry.state.strategy_context_id() + "|" +
                                     std::to_string(entry.depth) + "|" +
                                     (entry.alternatives_remaining.empty() ? "" : entry.alternatives_remaining.front().stable_id));
  entry.refresh_id();
  return entry;
}

ResearchCheckpoint make_checkpoint(const ResearchState& state, const StableId& parent_checkpoint_id,
                                   std::size_t depth, const std::vector<StrategyCandidate>& alternatives) {
  ResearchCheckpoint checkpoint;
  checkpoint.state = state;
  checkpoint.state.refresh_id();
  checkpoint.state_id = checkpoint.state.stable_id;
  checkpoint.parent_checkpoint_id = parent_checkpoint_id;
  checkpoint.research_depth = depth;
  checkpoint.transition_log_position = checkpoint.state.transition_log.size();
  checkpoint.strategy_alternatives_remaining = alternatives;
  checkpoint.resource_snapshot = checkpoint.state.resources;
  checkpoint.provenance_digest = checkpoint.state.provenance_graph.replay_identity();
  checkpoint.refresh_id();
  return checkpoint;
}

bool contains_context(const std::vector<StableId>& values, const StableId& value) {
  return std::find(values.begin(), values.end(), value) != values.end();
}

}  // namespace

ResearchEpisodeResult ResearchController::run_bounded(const ResearchState& initial_state,
                                                       const ResearchControlPolicy& policy) const {
  ResearchEpisodeResult result;
  ResearchState root = initial_state;
  root.refresh_id();
  result.initial_state_id = root.stable_id;
  result.final_state = root;
  result.final_state_id = root.stable_id;

  std::string policy_error;
  if (!policy.valid(&policy_error)) {
    result.termination = ResearchControlTermination::InvalidProblem;
    result.termination_reason = policy_error;
    result.target_status = target_status(root);
    result.refresh_digests();
    return result;
  }

  const auto validation = ResearchProblemValidator{}.validate(root.problem);
  if (validation.status == ValidationStatus::Invalid) {
    result.termination = ResearchControlTermination::InvalidProblem;
    result.termination_reason = "ResearchProblem validation is INVALID";
    result.target_status = target_status(root);
    result.refresh_digests();
    return result;
  }
  if (validation.status == ValidationStatus::Unsupported) {
    result.termination = ResearchControlTermination::UnsupportedLanguage;
    result.termination_reason = "ResearchProblem validation is UNSUPPORTED";
    result.target_status = target_status(root);
    result.refresh_digests();
    return result;
  }
  if (root.termination == ResearchTermination::Proved || root.termination == ResearchTermination::Falsified ||
      root.termination == ResearchTermination::InvalidProblem ||
      root.termination == ResearchTermination::UnsupportedLanguage) {
    result.termination = map_state_termination(root.termination);
    result.target_status = target_status(root);
    result.refresh_digests();
    return result;
  }

  ResearchFrontier frontier;
  std::vector<StableId> visited_contexts;
  std::size_t last_failed_depth = 0;
  StableId pending_backtrack_entry;
  StableId pending_backtrack_strategy;
  bool pending_backtrack = false;
  bool saw_open = false;
  bool saw_unsupported = false;
  bool control_budget_ended = false;

  const auto plan = [&](const ResearchState& state, std::vector<StrategyCandidate>* alternatives) {
    StrategyPolicy strategy_policy = policy.strategy_policy;
    strategy_policy.max_candidates = std::min(strategy_policy.max_candidates,
                                               policy.max_alternatives_per_state * 8);
    const auto candidates = StrategyPlanner{}.enumerate(state, strategy_policy);
    result.strategies_enumerated += candidates.candidates.size() + candidates.rejected.size();
    result.exact_repeats_avoided += std::count_if(
        candidates.rejected.begin(), candidates.rejected.end(),
        [](const auto& candidate) { return candidate.failure_memory_blocked; });
    StrategySelectionPolicy selection_policy = policy.selection_policy;
    selection_policy.max_alternatives = policy.max_alternatives_per_state;
    const auto selection = StrategySelector{}.select(state, candidates, selection_policy);
    if (alternatives) *alternatives = selection.selected;
    if (selection.status == StrategySelectionStatus::NoAdmissibleStrategy) {
      saw_open = saw_open || std::any_of(candidates.rejected.begin(), candidates.rejected.end(),
                                         [](const auto& candidate) {
                                           return candidate.precondition == StrategyPreconditionStatus::Open;
                                         });
      saw_unsupported = saw_unsupported || std::any_of(
          candidates.rejected.begin(), candidates.rejected.end(), [](const auto& candidate) {
            return candidate.precondition == StrategyPreconditionStatus::Unsupported;
          });
    }
    return selection.status;
  };

  std::vector<StrategyCandidate> root_alternatives;
  plan(root, &root_alternatives);
  auto root_checkpoint = make_checkpoint(root, "", 0, root_alternatives);
  result.checkpoints.push_back(root_checkpoint);
  auto root_entry = make_entry(root, "", "", "", 0,
                               root_alternatives, {root.strategy_context_id()}, root.provenance_graph);
  root_entry.checkpoint_id = root_checkpoint.checkpoint_id;
  if (!frontier.push(root_entry)) {
    result.termination = ResearchControlTermination::ResourceBudgetEnded;
    result.termination_reason = "root frontier entry could not be created";
    result.budget_ended_episodes = 1;
    result.refresh_digests();
    return result;
  }
  visited_contexts.push_back(root.strategy_context_id());
  result.states_created = 1;
  result.unique_states = 1;

  auto finish = [&](ResearchControlTermination termination, std::string reason,
                    ResearchState final_state) {
    result.termination = termination;
    result.termination_reason = std::move(reason);
    result.final_state = std::move(final_state);
    result.final_state.refresh_id();
    result.final_state_id = result.final_state.stable_id;
    result.target_status = target_status(result.final_state);
    result.frontier_entries = frontier.created_entries();
    result.frontier_entries_created = result.frontier_entries.size();
    result.surviving_alternatives = frontier.surviving_alternatives();
    result.duplicate_states_avoided = frontier.duplicate_states_avoided();
    result.cycles_avoided = frontier.cycles_avoided();
    for (const auto& entry : frontier.pending_entries()) {
      result.abandoned_branch_ids.push_back(entry.entry_id);
    }
    result.abandoned_branches = result.abandoned_branch_ids.size();
    result.checkpoints_created = result.checkpoints.size();
    result.target_proved = result.target_status == ResearchTargetStatus::Proved ? 1 : 0;
    result.target_falsified = result.target_status == ResearchTargetStatus::Falsified ? 1 : 0;
    if (termination == ResearchControlTermination::FrontierExhaustedRelative) {
      result.frontier_exhausted_episodes = 1;
    } else if (termination == ResearchControlTermination::ResourceBudgetEnded) {
      result.budget_ended_episodes = 1;
    } else if (termination == ResearchControlTermination::OpenUnresolved) {
      result.open_unresolved_episodes = 1;
    }
    result.refresh_digests();
    return result;
  };

  while (true) {
    if (result.strategies_executed >= policy.max_research_steps ||
        result.strategies_executed >= policy.max_strategy_attempts ||
        result.resources.consumed_structural_budget >= policy.max_structural_budget) {
      control_budget_ended = true;
      return finish(ResearchControlTermination::ResourceBudgetEnded,
                    "bounded research step, strategy, or structural budget ended", result.final_state);
    }

    const auto next = frontier.pop_next();
    if (!next) break;
    auto entry = *next;
    ++result.states_explored;

    if (pending_backtrack && entry.depth < last_failed_depth) {
      if (result.backtracks >= policy.max_backtracks) {
        control_budget_ended = true;
        return finish(ResearchControlTermination::ResourceBudgetEnded,
                      "maximum backtrack budget ended", result.final_state);
      }
      ++result.backtracks;
      result.backtrack_records.push_back({pending_backtrack_entry, entry.checkpoint_id,
                                           pending_backtrack_strategy,
                                           ResearchBacktrackReason::RecoverableDeadEnd,
                                           last_failed_depth, entry.depth,
                                           "deterministic depth-first resume of preserved sibling checkpoint"});
      pending_backtrack = false;
    }

    if (entry.depth > policy.max_state_depth) {
      result.abandoned_branch_ids.push_back(entry.entry_id);
      continue;
    }

    if (entry.alternatives_remaining.empty()) {
      result.abandoned_branch_ids.push_back(entry.entry_id);
      continue;
    }

    const auto candidate = entry.alternatives_remaining.front();
    entry.alternatives_remaining.erase(entry.alternatives_remaining.begin());
    ++result.strategies_selected;

    auto execution_state = focus_state(entry.state, candidate);
    StrategyExecutionPolicy execution_policy = policy.execution_policy;
    // FailureMemory identity must use one controller scope for planning and
    // execution. This does not alter V3.3 defaults outside the controller.
    execution_policy.scope_id = policy.strategy_policy.scope_id;
    auto execution = StrategyExecutor{}.execute_step(execution_state, candidate, execution_policy);
    // A counterexample is only promoted to a falsification when the bounded
    // executor produced an explicit, non-empty exact witness artifact.  This
    // is a lifecycle transition over solver-visible structural evidence; it
    // does not invoke a verifier, consult a scorer, or trust a conjecture.
    for (const auto& artifact : execution.construction_artifacts) {
      if (artifact.kind != "exact_counterexample_candidate" || artifact.canonical_components.empty() ||
          candidate.applicable_goal_ids.empty()) {
        continue;
      }
      VerificationFeedback feedback;
      feedback.request_id = artifact.stable_id;
      feedback.kind = VerificationFeedbackKind::CounterexampleFound;
      feedback.detail = "explicit exact structural counterexample artifact";
      feedback.safe_diagnostics = {artifact.stable_id};
      feedback.provenance = artifact.provenance;
      feedback.refresh_id();
      const auto recorded = ResearchLifecycle::record_verification_feedback(
          execution.after_state, candidate.applicable_goal_ids.front(), std::move(feedback));
      if (recorded.applied()) execution.after_state = recorded.state;
      break;
    }
    ++result.strategies_executed;
    result.resources.strategy_attempts = result.strategies_executed;
    result.resources.consumed_structural_budget += execution.resources.consumed_structural_budget;
    result.resources.consumed_verification_budget += execution.resources.consumed_verification_budget;
    result.conjectures_generated += execution.generated_conjectures.size();
    result.subgoals_generated += execution.generated_subgoals.size();
    result.proof_obligations += execution.proof_obligations.size();
    result.failures.insert(result.failures.end(), execution.failures.begin(), execution.failures.end());
    if (execution.after_state.accepted_derived_lemmas.size() > execution_state.accepted_derived_lemmas.size()) {
      ++result.false_trusted_promotions;
    }

    const auto progress = progress_between(execution_state, execution.after_state, &execution);
    const auto category = category_for(execution, progress, execution.after_state);
    ResearchEpisodeTraceRecord trace_record;
    trace_record.sequence = result.trace.size();
    trace_record.entry_id = entry.entry_id;
    trace_record.before_state_id = execution_state.stable_id;
    trace_record.after_state_id = execution.after_state.stable_id;
    trace_record.strategy_id = candidate.stable_id;
    trace_record.category = category;
    trace_record.detail = progress.canonical();
    result.trace.push_back(trace_record);

    if (category == ResearchOutcomeCategory::SuccessTargetProved ||
        category == ResearchOutcomeCategory::SuccessTargetFalsified) {
      return finish(category == ResearchOutcomeCategory::SuccessTargetProved
                        ? ResearchControlTermination::TargetProved
                        : ResearchControlTermination::TargetFalsified,
                    "target reached through explicit lifecycle evidence", execution.after_state);
    }
    if (category == ResearchOutcomeCategory::TerminalResourceEnd) {
      return finish(ResearchControlTermination::ResourceBudgetEnded,
                    "strategy execution reached a declared resource boundary", execution.after_state);
    }

    const bool terminal_branch = category == ResearchOutcomeCategory::TerminalUnsupported ||
                                 category == ResearchOutcomeCategory::TerminalInvalidProblem;
    if (category == ResearchOutcomeCategory::TerminalUnsupported) saw_unsupported = true;
    if (category == ResearchOutcomeCategory::RecoverableMissingPremise ||
        category == ResearchOutcomeCategory::OpenContinue) saw_open = true;
    if (terminal_branch && entry.alternatives_remaining.empty()) {
      result.terminal_failures++;
    }
    if (category == ResearchOutcomeCategory::RecoverableDeadEnd ||
        category == ResearchOutcomeCategory::RecoverableMissingPremise ||
        category == ResearchOutcomeCategory::RecoverableNoProgress ||
        category == ResearchOutcomeCategory::RecoverableRelativeExhaustion ||
        category == ResearchOutcomeCategory::DuplicateState ||
        category == ResearchOutcomeCategory::CycleDetected) {
      ++result.recoverable_dead_ends;
    }

    bool child_was_rejected_as_duplicate = false;
    if (progress.made_progress && category == ResearchOutcomeCategory::SuccessProgress) {
      ++result.successful_progress_steps;
      std::vector<StrategyCandidate> child_alternatives;
      const auto child_planning_state = focus_generated_subgoal(execution.after_state,
                                                                 execution.generated_subgoals);
      plan(child_planning_state, &child_alternatives);

      const auto child_context = child_planning_state.strategy_context_id();
      const bool cycle = policy.detect_cycles && contains_context(entry.ancestor_state_contexts, child_context);
      const bool duplicate = policy.avoid_equivalent_states && contains_context(visited_contexts, child_context);
      if (cycle || duplicate) {
        frontier.record_duplicate(child_context, cycle);
        child_was_rejected_as_duplicate = true;
        result.trace.back().category = cycle ? ResearchOutcomeCategory::CycleDetected
                                             : ResearchOutcomeCategory::DuplicateState;
      } else if (entry.depth + 1 <= policy.max_state_depth) {
        visited_contexts.push_back(child_context);
        const auto child_checkpoint = make_checkpoint(child_planning_state, entry.checkpoint_id,
                                                       entry.depth + 1, child_alternatives);
        result.checkpoints.push_back(child_checkpoint);
        auto ancestors = entry.ancestor_state_contexts;
        ancestors.push_back(execution_state.strategy_context_id());
        auto child_entry = make_entry(child_planning_state, entry.state_id, child_checkpoint.parent_checkpoint_id,
                                      execution.strategy_candidate_id, entry.depth + 1,
                                      child_alternatives, std::move(ancestors), execution.provenance);
        child_entry.checkpoint_id = child_checkpoint.checkpoint_id;
        if (frontier.created_entries().size() >= policy.max_frontier_states || !frontier.push(child_entry)) {
          control_budget_ended = true;
          return finish(ResearchControlTermination::ResourceBudgetEnded,
                        "frontier-state budget ended while retaining a progressed child", execution.after_state);
        }
        ++result.states_created;
        ++result.unique_states;
      }
    }

    const bool has_alternative = !entry.alternatives_remaining.empty();
    if (has_alternative) {
      const auto continuation_checkpoint = make_checkpoint(entry.state, entry.parent_checkpoint_id,
                                                           entry.depth, entry.alternatives_remaining);
      result.checkpoints.push_back(continuation_checkpoint);
      auto continuation = make_entry(entry.state, entry.parent_state_id,
                                     continuation_checkpoint.parent_checkpoint_id,
                                     entry.generating_strategy_attempt_id, entry.depth,
                                     entry.alternatives_remaining, entry.ancestor_state_contexts,
                                     entry.provenance);
      continuation.checkpoint_id = continuation_checkpoint.checkpoint_id;
      if (frontier.created_entries().size() >= policy.max_frontier_states || !frontier.push(continuation)) {
        control_budget_ended = true;
        return finish(ResearchControlTermination::ResourceBudgetEnded,
                      "frontier-state budget ended while retaining an alternative", execution.after_state);
      }
      const bool recoverable_branch =
          category == ResearchOutcomeCategory::RecoverableDeadEnd ||
          category == ResearchOutcomeCategory::RecoverableMissingPremise ||
          category == ResearchOutcomeCategory::RecoverableNoProgress ||
          category == ResearchOutcomeCategory::RecoverableRelativeExhaustion ||
          category == ResearchOutcomeCategory::DuplicateState ||
          category == ResearchOutcomeCategory::CycleDetected;
      if (recoverable_branch || child_was_rejected_as_duplicate || terminal_branch || !progress.made_progress) {
        if (result.backtracks >= policy.max_backtracks) {
          control_budget_ended = true;
          return finish(ResearchControlTermination::ResourceBudgetEnded,
                        "maximum backtrack budget ended", execution.after_state);
        }
        ++result.backtracks;
        result.backtrack_records.push_back({entry.entry_id, continuation_checkpoint.checkpoint_id,
                                             candidate.stable_id, backtrack_reason(category), entry.depth,
                                             entry.depth, "recoverable branch retained its sibling alternatives"});
        result.trace.back().backtracked = true;
      }
    } else if (!progress.made_progress && !terminal_branch) {
      result.abandoned_branch_ids.push_back(entry.entry_id);
    }

    if (!progress.made_progress && frontier.empty() && !has_alternative) {
      last_failed_depth = entry.depth;
      pending_backtrack_entry = entry.entry_id;
      pending_backtrack_strategy = candidate.stable_id;
      pending_backtrack = false;
    } else if (!progress.made_progress && !frontier.empty()) {
      last_failed_depth = entry.depth;
      pending_backtrack_entry = entry.entry_id;
      pending_backtrack_strategy = candidate.stable_id;
      pending_backtrack = true;
    }

    result.final_state = execution.after_state;
    result.final_state.refresh_id();
    result.final_state_id = result.final_state.stable_id;
    if (result.resources.consumed_structural_budget > policy.max_structural_budget ||
        result.conjectures_generated > policy.max_conjectures_generated ||
        result.final_state.active_goals.size() > policy.max_active_goals ||
        result.final_state.open_proof_obligations.size() > policy.max_proof_obligations) {
      control_budget_ended = true;
      return finish(ResearchControlTermination::ResourceBudgetEnded,
                    "episode resource bound exceeded", result.final_state);
    }
  }

  if (control_budget_ended) {
    return finish(ResearchControlTermination::ResourceBudgetEnded,
                  "bounded research control budget ended", result.final_state);
  }
  if (saw_open && frontier.empty()) {
    return finish(ResearchControlTermination::OpenUnresolved,
                  "no admissible strategy exists while a prerequisite remains OPEN", result.final_state);
  }
  if (saw_unsupported && frontier.empty()) {
    return finish(ResearchControlTermination::UnsupportedLanguage,
                  "all visible strategy routes are UNSUPPORTED", result.final_state);
  }
  return finish(ResearchControlTermination::FrontierExhaustedRelative,
                "all admissible branches in the declared bounded frontier were exhausted", result.final_state);
}

bool ResearchController::replay_matches(const ResearchState& initial_state,
                                        const ResearchControlPolicy& policy,
                                        const ResearchEpisodeResult& expected,
                                        std::string* reason) const {
  const auto replayed = run_bounded(initial_state, policy);
  if (replayed.episode_digest != expected.episode_digest || replayed.canonical() != expected.canonical()) {
    if (reason) *reason = "episode digest, frontier, checkpoint, trace, or strategy identity differs";
    return false;
  }
  return true;
}

}  // namespace opforge::research::v3
