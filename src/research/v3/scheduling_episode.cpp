#include "opforge/research/v3/research_controller.hpp"

#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/dependency_closure.hpp"
#include "opforge/research/v3/strategy_executor.hpp"
#include "opforge/research/v3/strategy_planner.hpp"
#include "opforge/research/v3/strategy_selector.hpp"
#include "opforge/research/v3/validation.hpp"
#include "opforge/research/v3/verification_dispatch.hpp"

#include <algorithm>
#include <set>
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

std::vector<StableId> goal_ids(const ResearchState& state) {
  std::vector<StableId> result;
  for (const auto& goal : state.active_goals) result.push_back(goal.stable_id);
  for (const auto& goal : state.unresolved_goals) result.push_back(goal.stable_id);
  return result;
}

ResearchFrontierEntry root_entry(const ResearchState& state) {
  ResearchFrontierEntry entry;
  entry.state = state;
  entry.state.refresh_id();
  entry.state_id = entry.state.stable_id;
  entry.active_goal_ids = goal_ids(state);
  entry.depth = 0;
  entry.priority_key = semantic::deterministic_id("v3.6-root-frontier", state.strategy_context_id());
  entry.provenance = state.provenance_graph;
  entry.refresh_id();
  return entry;
}

const ScheduledVerificationInput* verification_for(const ScheduledResearchInput& input,
                                                    const StableId& lemma_id) {
  const auto it = std::find_if(input.verification_inputs.begin(), input.verification_inputs.end(),
                               [&](const auto& value) { return value.lemma_id == lemma_id; });
  return it == input.verification_inputs.end() ? nullptr : &*it;
}

struct StepExecution {
  ResearchState state;
  std::string action;
  StableId strategy_id;
  std::vector<StableId> trusted_ids;
  std::vector<StableId> new_conjecture_ids;
  std::vector<StableId> new_lemma_ids;
  std::vector<StableId> new_trusted_ids;
  bool scheduled_verification{false};
  bool scheduled_reuse{false};
  bool proof_obligation_selected{false};
  bool verification_discharged{false};
  bool verification_open{false};
  bool verification_unsupported{false};
  bool verification_suspended{false};
  bool target_epistemic_progress{false};
  bool strategy_executed{false};
  bool backtracked{false};
  std::size_t structural_budget{0};
  std::size_t verification_budget{0};
  std::size_t verification_requests{0};
  std::size_t exact_repeats_suppressed{0};
};

const GoalRecord* goal_by_id(const ResearchState& state, const StableId& id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(),
                                 [&](const auto& goal) { return goal.stable_id == id; });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

const GoalRecord* target_goal(const ResearchState& state) {
  if (!state.problem.question.target_judgment) return nullptr;
  const auto target = state.problem.question.target_judgment->canonical();
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.judgment.canonical() == target;
    });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

ParentClosureAssessment target_parent_assessment(const ResearchState& state) {
  const auto* parent = target_goal(state);
  return parent ? assess_parent_closure(state, *parent) : ParentClosureAssessment{};
}

bool is_target_parent_obligation(const ResearchState& state, const AgendaItem& item) {
  if (item.item_kind != AgendaItemKind::ProofObligation || item.related_goal_ids.empty()) return false;
  const auto* goal = goal_by_id(state, item.related_goal_ids.front());
  const auto* target = target_goal(state);
  return goal != nullptr && target != nullptr && goal->stable_id == target->stable_id &&
         assess_parent_closure(state, *target).required_children > 0;
}

const semantic::ProofObligation* obligation_for_item(const ResearchState& state,
                                                     const AgendaItem& item) {
  if (!item.related_obligation_ids.empty()) {
    const auto found = std::find_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                                    [&](const auto& value) { return value.id == item.related_obligation_ids.front(); });
    if (found != state.open_proof_obligations.end()) return &*found;
  }
  for (const auto& obligation : state.open_proof_obligations) {
    if (!item.related_goal_ids.empty() && obligation.origin_id == item.related_goal_ids.front()) return &obligation;
  }
  for (const auto& obligation : state.open_proof_obligations) {
    for (const auto& goal_id : item.related_goal_ids) {
      const auto matches = std::any_of(state.active_goals.begin(), state.active_goals.end(),
                                       [&](const auto& goal) { return goal.stable_id == goal_id &&
                                                                     goal.judgment.canonical() == obligation.target.canonical(); });
      if (matches) return &obligation;
    }
  }
  return nullptr;
}

TransitionResult apply_dispatch_feedback(const ResearchState& state,
                                         const ProofObligationDispatchResult& dispatch) {
  if (dispatch.feedback.kind == VerificationFeedbackKind::ObligationDischarged &&
      !dispatch.goal_id.empty()) {
    const auto has_plan = std::any_of(state.proof_plans.begin(), state.proof_plans.end(), [&](const auto& plan) {
      return !plan.invalidated && std::find(plan.obligation_ids.begin(), plan.obligation_ids.end(),
                                             dispatch.request.obligation_id) != plan.obligation_ids.end();
    });
    ResearchState current = state;
    if (!has_plan) {
      ProofPlanRecord plan;
      plan.dependencies = dispatch.request.target.operands.empty()
                              ? std::vector<StableId>{}
                              : std::vector<StableId>{dispatch.request.target.id};
      plan.obligation_ids = {dispatch.request.obligation_id};
      plan.refresh_id();
      const auto planned = ResearchLifecycle::attach_proof_plan(current, dispatch.goal_id, plan);
      if (!planned.applied()) return planned;
      current = planned.state;
    }
    return ResearchLifecycle::record_verification_feedback(current, dispatch.goal_id, dispatch.feedback);
  }
  return ResearchLifecycle::record_verification_feedback(state, dispatch.goal_id, dispatch.feedback);
}

bool dependency_established(const ResearchState& state, const StableId& dependency) {
  if (std::find(state.trusted_knowledge_references.begin(),
                state.trusted_knowledge_references.end(), dependency) !=
      state.trusted_knowledge_references.end()) return true;
  const auto* lemma = state.lemma_repository.find(dependency);
  if (lemma && lemma->trusted && !lemma->invalidated) return true;
  return std::any_of(state.solved_goals.begin(), state.solved_goals.end(),
                     [&](const auto& goal) {
                       return goal.status == GoalStatus::Proved &&
                              (goal.stable_id == dependency || goal.judgment.id == dependency);
                     });
}

std::optional<semantic::Judgment> declared_verification_premise(
    const ResearchProblem& problem, const semantic::Judgment& target) {
  for (const auto& declaration : problem.knowledge.goal_dependencies) {
    if (declaration.kind == GoalDependencyKind::VerificationPremise &&
        declaration.consumer.canonical() == target.canonical()) {
      return declaration.prerequisite;
    }
  }
  return std::nullopt;
}

TransitionResult open_dependency_ready_obligation(const ResearchState& state,
                                                  const StableId& goal_id) {
  const auto goal = std::find_if(state.active_goals.begin(), state.active_goals.end(),
                                 [&](const auto& value) { return value.stable_id == goal_id; });
  if (goal == state.active_goals.end() ||
      !std::all_of(goal->dependencies.begin(), goal->dependencies.end(),
                   [&](const auto& dependency) {
                     return dependency_established(state, dependency);
                   })) {
    TransitionResult unchanged;
    unchanged.state = state;
    unchanged.reason = "goal dependencies are not all established";
    return unchanged;
  }
  if (std::any_of(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                  [&](const auto& obligation) {
                    return obligation.target.canonical() == goal->judgment.canonical();
                  })) {
    TransitionResult unchanged;
    unchanged.state = state;
    unchanged.reason = "matching proof obligation is already open";
    return unchanged;
  }
  semantic::ProofObligation obligation;
  obligation.label = "trusted-dependency-reuse-target-verification";
  obligation.origin_id = goal->stable_id;
  obligation.target = goal->judgment;
  obligation.context = state.problem.context;
  obligation.regime = state.problem.context.active_regime;
  obligation.required_evidence = "exact-or-formal-verification";
  obligation.dependency_ids = goal->dependencies;
  obligation.missing_premise = declared_verification_premise(state.problem, goal->judgment);
  obligation.provenance.entries.push_back(
      {state.problem.stable_id, "research_problem", state.problem.theory.version,
       "v3.8c-s|trusted-dependency-reuse|verification"});
  obligation.refresh_id();
  return ResearchLifecycle::record_open_obligation(state, goal->stable_id,
                                                    std::move(obligation));
}

StepExecution execute_item(const ResearchState& input, const AgendaItem& item,
                            const ResearchControlPolicy& control_policy,
                            const ScheduledResearchInput& scheduled_input) {
  StepExecution result;
  result.state = input;
  result.state.refresh_id();

  if (item.item_kind == AgendaItemKind::ProofObligation &&
      result.state.problem.policy.enable_evidence_preserving_closure) {
    result.strategy_id = "scheduled-proof-obligation-layer19";
    result.proof_obligation_selected = true;
    ++result.verification_requests;
    const auto* obligation = obligation_for_item(result.state, item);
    if (!obligation) {
      result.verification_open = true;
      result.action = "ordinary proof obligation identity unavailable; preserved OPEN_UNKNOWN";
      return result;
    }
    ProofObligationDispatchOptions options;
    options.capability = capability_for_obligation(*obligation);
    const auto dispatch = dispatch_proof_obligation(result.state, *obligation, options);
    if (dispatch.suspended) {
      result.verification_suspended = true;
      result.verification_open = true;
    } else if (dispatch.unsupported) {
      result.verification_unsupported = true;
      result.verification_open = true;
    } else if (dispatch.accepted_evidence) {
      const auto applied = apply_dispatch_feedback(result.state, dispatch);
      if (applied.applied()) {
        result.state = applied.state;
        result.verification_discharged = true;
        result.target_epistemic_progress = !dispatch.goal_id.empty();
      } else {
        result.verification_open = true;
        result.action = "accepted Layer-19 evidence could not be applied to the matching lifecycle target";
      }
    } else if (dispatch.exact_counterexample) {
      const auto applied = apply_dispatch_feedback(result.state, dispatch);
      if (applied.applied()) {
        result.state = applied.state;
        result.target_epistemic_progress = true;
      } else {
        result.verification_open = true;
      }
    } else {
      result.verification_open = true;
      const auto applied = apply_dispatch_feedback(result.state, dispatch);
      if (applied.applied()) result.state = applied.state;
    }
    result.action = dispatch.reason;
    result.state.refresh_id();
    return result;
  }

  if (item.item_kind == AgendaItemKind::LemmaVerification) {
    result.strategy_id = "scheduled-lemma-verification";
    result.scheduled_verification = true;
    ++result.verification_requests;
    if (item.related_lemma_ids.empty()) {
      result.action = "verification item had no lemma identity; preserved OPEN_UNKNOWN";
      return result;
    }
    const auto* evidence = verification_for(scheduled_input, item.related_lemma_ids.front());
    if (!evidence) {
      if (result.state.problem.policy.enable_evidence_preserving_closure) {
        const auto* lemma = result.state.lemma_repository.find(item.related_lemma_ids.front());
        if (!lemma || lemma->proof_obligations.empty()) {
          result.verification_open = true;
          result.action = "generated lemma has no typed proof obligation; preserved OPEN_UNKNOWN";
          return result;
        }
        const auto dispatch = dispatch_proof_obligation(result.state, lemma->proof_obligations.front());
        if (dispatch.accepted_evidence) {
          LemmaPromotionEvidence promotion;
          promotion.route = TrustRoute::ExactVerificationCertificate;
          promotion.evidence_refs = {dispatch.certificate.id};
          promotion.exact_request = dispatch.request;
          promotion.exact_certificate = dispatch.certificate;
          const auto promoted = ResearchLifecycle::promote_lemma(result.state, lemma->lemma_id, promotion);
          if (promoted.applied()) {
            result.state = promoted.state;
            result.new_trusted_ids = {lemma->lemma_id};
            result.verification_discharged = true;
            result.verification_budget = 1;
            result.action = "natural lemma proof obligation verified; lemma promoted for later reuse";
          } else {
            result.verification_open = true;
            result.action = "Layer-19 evidence was not accepted by the lemma trust boundary: " + promoted.reason;
          }
        } else {
          result.verification_open = true;
          result.verification_unsupported = dispatch.unsupported;
          result.verification_suspended = dispatch.suspended;
          result.action = dispatch.reason;
        }
      } else {
        result.action = "verification scheduled; output deferred to a later iteration";
      }
      return result;
    }
    const auto promoted = ResearchLifecycle::promote_lemma(result.state,
                                                           item.related_lemma_ids.front(),
                                                           evidence->evidence);
    if (promoted.applied()) {
      result.state = promoted.state;
      result.new_trusted_ids = {item.related_lemma_ids.front()};
      result.action = "verification evidence accepted; lemma promoted for later agenda rebuild";
      result.verification_budget = 1;
    } else {
      result.action = "verification evidence rejected; lemma remains OPEN/blocked";
    }
    return result;
  }

  if (item.item_kind == AgendaItemKind::LemmaReuse) {
    result.strategy_id = "scheduled-lemma-reuse";
    if (item.related_lemma_ids.empty()) {
      result.action = "reuse item missing lemma identity";
      return result;
    }
    const auto* lemma = result.state.lemma_repository.find(item.related_lemma_ids.front());
    if (!lemma || !lemma->trusted || lemma->invalidated) {
      result.action = "open or invalidated lemma cannot be reused";
      return result;
    }
    result.trusted_ids = {item.related_lemma_ids.front()};
    LemmaConsumerReference consumer;
    consumer.state_id = result.state.stable_id;
    consumer.goal_id = item.related_goal_ids.empty() ?
        (item.consumer_ids.empty() ? StableId{} : item.consumer_ids.front()) : item.related_goal_ids.front();
    consumer.strategy_id = "v3.6-scheduled-reuse";
    // The agenda carries the scope resolved for this exact consumer/dependency
    // pair. A lemma's branch alone is insufficient: it must not grant reuse to
    // an unrelated goal that merely names the same dependency ID.
    consumer.branch_scope = !item.dependency_scope.empty()
                                ? item.dependency_scope
                                : result.state.problem.policy.enable_evidence_preserving_closure
                                      ? evidence_preserving_branch_scope(result.state.problem)
                                      : result.state.stable_id;
    const auto reused = ResearchLifecycle::record_lemma_reuse(result.state,
                                                               item.related_lemma_ids.front(), consumer);
    if (reused.applied()) {
      result.state = reused.state;
      result.action = "trusted lemma reused through lifecycle audit";
      result.scheduled_reuse = true;
      if (control_policy.enable_autonomous_goal_bootstrap && !consumer.goal_id.empty()) {
        const auto opened = open_dependency_ready_obligation(result.state,
                                                              consumer.goal_id);
        if (opened.applied()) {
          result.state = opened.state;
          result.action += "; dependency-ready target verification materialized";
        }
      }
    } else {
      result.action = "compatible trusted lemma was not reusable in this scope";
    }
    return result;
  }

  if (item.item_kind == AgendaItemKind::LemmaCandidate) {
    result.strategy_id = "scheduled-lemma-candidate";
    result.action = "lemma candidate retained; candidate is not auto-trusted";
    return result;
  }

  StrategyPolicy strategy_policy = control_policy.strategy_policy;
  strategy_policy.max_candidates = std::min(strategy_policy.max_candidates,
                                             control_policy.max_alternatives_per_state * 8);
  const auto candidates = item.related_goal_ids.empty()
                              ? StrategyPlanner{}.enumerate(result.state, strategy_policy)
                              : StrategyPlanner{}.enumerate_for_goal(
                                    result.state, item.related_goal_ids.front(), strategy_policy);
  result.exact_repeats_suppressed = std::count_if(
      candidates.rejected.begin(), candidates.rejected.end(),
      [](const auto& candidate) { return candidate.failure_memory_blocked; });
  auto selection_policy = control_policy.selection_policy;
  selection_policy.max_alternatives = 1;
  const auto selection = StrategySelector{}.select(result.state, candidates, selection_policy);
  if (selection.selected.empty()) {
    result.action = "no admissible strategy for scheduled item; branch suspended";
    result.backtracked = true;
    return result;
  }
  auto execution_policy = control_policy.execution_policy;
  execution_policy.max_structural_steps = std::min(execution_policy.max_structural_steps,
                                                    control_policy.max_structural_budget);
  execution_policy.scope_id = control_policy.strategy_policy.scope_id;
  const auto execution = StrategyExecutor{}.execute_step(result.state, selection.selected.front(), execution_policy);
  result.strategy_id = selection.selected.front().stable_id;
  result.trusted_ids = selection.selected.front().required_fact_ids;
  result.state = execution.after_state;
  result.action = "one production strategy step executed: " +
                  std::string(to_string(selection.selected.front().family));
  result.strategy_executed = true;
  result.structural_budget = execution.resources.consumed_structural_budget;
  result.verification_budget = execution.resources.consumed_verification_budget;
  if (execution.termination != StrategyTermination::Completed) result.backtracked = true;
  return result;
}

bool terminal_target(const ResearchState& state, ScheduledTermination* termination) {
  if (state.termination == ResearchTermination::Proved) {
    *termination = ScheduledTermination::TargetProved;
    return true;
  }
  if (state.termination == ResearchTermination::Falsified) {
    *termination = ScheduledTermination::TargetFalsified;
    return true;
  }
  return false;
}

}  // namespace

const char* to_string(ScheduledTermination value) {
  switch (value) {
    case ScheduledTermination::TargetProved: return "TARGET_PROVED";
    case ScheduledTermination::TargetFalsified: return "TARGET_FALSIFIED";
    case ScheduledTermination::RelativeExhaustedOpen: return "RELATIVE_EXHAUSTED_OPEN";
    case ScheduledTermination::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case ScheduledTermination::Stalled: return "STALLED";
    case ScheduledTermination::Unsupported: return "UNSUPPORTED";
    case ScheduledTermination::InvalidProblem: return "INVALID_PROBLEM";
  }
  return "UNKNOWN";
}

std::string ScheduledVerificationInput::canonical() const {
  return list("scheduled_verification_input", {lemma_id, evidence.canonical()}, false);
}

std::string ScheduledResearchInput::canonical() const {
  return list("scheduled_research_input", {values("verification", verification_inputs,
                                                   [](const auto& value) { return value.canonical(); }, false)}, false);
}

std::string SchedulingResourceUsage::canonical() const {
  return list("scheduling_resource_usage", {
      std::to_string(scheduler_iterations), std::to_string(research_steps),
      std::to_string(strategy_attempts), std::to_string(frontier_entries),
      std::to_string(lemma_generation), std::to_string(verification_requests),
      std::to_string(consumed_structural_budget), std::to_string(consumed_verification_budget),
      std::to_string(goal_tasks), std::to_string(lemma_tasks), std::to_string(verification_tasks)}, false);
}

std::string ScheduledEpisodeMetrics::canonical() const {
  std::vector<std::string> fields = {
      std::to_string(logical_scenario_labels), std::to_string(assertions),
      std::to_string(distinct_problems), std::to_string(scheduled_episode_runs),
      std::to_string(scheduler_decisions), std::to_string(agenda_items_created),
      std::to_string(unique_agenda_items), std::to_string(ready_transitions),
      std::to_string(blocked_transitions), std::to_string(suspended_transitions),
      std::to_string(suspensions), std::to_string(resumptions), std::to_string(goals_scheduled),
      std::to_string(lemma_tasks_scheduled), std::to_string(verification_tasks_scheduled),
      std::to_string(frontier_tasks_scheduled), std::to_string(strategy_executions),
      std::to_string(backtracks), std::to_string(trusted_lemma_reuse_events),
      std::to_string(shared_lemma_consumer_unblocks), std::to_string(stalls_detected),
      std::to_string(fairness_promotions), std::to_string(exact_repeats_suppressed),
      std::to_string(agenda_duplicates_suppressed), std::to_string(cycles_suppressed),
      std::to_string(invalidated_items), std::to_string(resource_ended_episodes),
      std::to_string(relative_exhausted_open_episodes), std::to_string(target_progress_events),
      std::to_string(false_trusted_promotions), std::to_string(false_falsifications),
      std::to_string(negative_control_violations), std::to_string(deterministic_replay_equal),
      std::to_string(full_visible_items), std::to_string(relevant_agenda_items),
      std::to_string(items_pruned), std::to_string(trusted_lemmas_consumed)};
  if (structural_state_progress != 0 || goal_dependency_progress != 0 || conjecture_progress != 0 ||
      lemma_candidate_progress != 0 || trusted_knowledge_progress != 0 || proof_obligation_progress != 0 ||
      target_epistemic_progress != 0 || target_proved_events != 0 || target_falsified_events != 0 ||
      proof_obligation_items_created != 0 || proof_obligation_items_selected != 0 ||
      verification_requests_from_obligations != 0 || verification_discharged != 0 || verification_open != 0 ||
      verification_unsupported != 0 || verification_suspended != 0) {
    fields.push_back(list("evidence_closure_metrics", {
        std::to_string(structural_state_progress), std::to_string(goal_dependency_progress),
        std::to_string(conjecture_progress), std::to_string(lemma_candidate_progress),
        std::to_string(trusted_knowledge_progress), std::to_string(proof_obligation_progress),
        std::to_string(target_epistemic_progress), std::to_string(target_proved_events),
        std::to_string(target_falsified_events), std::to_string(proof_obligation_items_created),
        std::to_string(proof_obligation_items_selected), std::to_string(verification_requests_from_obligations),
        std::to_string(verification_discharged), std::to_string(verification_open),
        std::to_string(verification_unsupported), std::to_string(verification_suspended)}, false));
  }
  if (required_consumers_total != 0 || required_consumers_closed != 0 ||
      parent_readiness_transitions != 0 || parent_reenqueue_events != 0 ||
      parent_agenda_items_created != 0 || parent_agenda_items_selected != 0 ||
      root_obligations_created_after_consumer_closure != 0 ||
      root_verifications_after_consumer_closure != 0 ||
      root_discharges_after_consumer_closure != 0 ||
      redundant_work_suppressed_after_dependency_completion != 0 ||
      post_consumer_budget_spend != 0) {
    fields.push_back(list("parent_closure_metrics", {
        std::to_string(required_consumers_total),
        std::to_string(required_consumers_closed),
        std::to_string(parent_readiness_transitions),
        std::to_string(parent_reenqueue_events),
        std::to_string(parent_agenda_items_created),
        std::to_string(parent_agenda_items_selected),
        std::to_string(root_obligations_created_after_consumer_closure),
        std::to_string(root_verifications_after_consumer_closure),
        std::to_string(root_discharges_after_consumer_closure),
        std::to_string(redundant_work_suppressed_after_dependency_completion),
        std::to_string(post_consumer_budget_spend)}, false));
  }
  return list("scheduled_episode_metrics", std::move(fields), false);
}

std::string ScheduledStepRecord::canonical() const {
  std::vector<std::string> fields = {std::to_string(sequence), agenda_item_id, strategy_id, to_string(item_kind),
                                  to_string(readiness), to_string(backtrack_reason), before_state_id, after_state_id,
                                  canonical_progress_before, canonical_progress_after,
                                  values("trusted_ids", trusted_ids, [](const auto& value) { return value; }),
                                  target_progress ? "target_progress" : "no_target_progress",
                                  std::to_string(scheduler_iteration), budget_snapshot.canonical(),
                                  canonical_state_changed ? "state_changed" : "state_unchanged",
                                  action, causal_change};
  if (!new_conjecture_ids.empty() || !new_lemma_ids.empty() || !new_trusted_ids.empty() || target_epistemic_progress) {
    fields.push_back(values("new_conjectures", new_conjecture_ids, [](const auto& value) { return value; }));
    fields.push_back(values("new_lemmas", new_lemma_ids, [](const auto& value) { return value; }));
    fields.push_back(values("new_trusted", new_trusted_ids, [](const auto& value) { return value; }));
    fields.push_back(target_epistemic_progress ? "target_epistemic_progress" : "no_target_epistemic_progress");
  }
  return list("scheduled_step", std::move(fields), false);
}

void ScheduledResearchEpisodeResult::refresh_digest() {
  episode_digest = semantic::deterministic_id("v3.6-scheduled-research-episode", canonical());
}

std::string ScheduledResearchEpisodeResult::canonical() const {
  return list("scheduled_research_episode", {
      initial_state_id, final_state_id, final_state.canonical(), final_frontier.canonical(),
      final_agenda.canonical(), to_string(termination), termination_reason, resources.canonical(),
      metrics.canonical(), values("decisions", decisions, [](const auto& value) { return value.canonical(); }, false),
      values("readiness_transitions", readiness_transitions,
             [](const auto& value) { return value.canonical(); }, false),
      values("steps", steps, [](const auto& value) { return value.canonical(); }, false)}, false);
}

ScheduledResearchEpisodeResult ResearchController::run_scheduled_bounded(
    const ResearchState& initial_state, const ResearchControlPolicy& control_policy,
    const ResearchSchedulingPolicy& scheduling_policy, const ScheduledResearchInput& input) const {
  ScheduledResearchEpisodeResult result;
  ResearchState state = initial_state;
  state.refresh_id();
  result.initial_state_id = state.stable_id;
  result.final_state = state;
  result.final_state_id = state.stable_id;
  result.metrics.scheduled_episode_runs = 1;
  result.metrics.distinct_problems = 1;

  std::string reason;
  if (!control_policy.valid(&reason) || !scheduling_policy.valid(&reason)) {
    result.termination = ScheduledTermination::InvalidProblem;
    result.termination_reason = reason;
    result.refresh_digest();
    return result;
  }
  const auto validation = ResearchProblemValidator{}.validate(state.problem);
  if (validation.status == ValidationStatus::Invalid) {
    result.termination = ScheduledTermination::InvalidProblem;
    result.termination_reason = "ResearchProblem validation is INVALID";
    result.refresh_digest();
    return result;
  }
  if (validation.status == ValidationStatus::Unsupported) {
    result.termination = ScheduledTermination::Unsupported;
    result.termination_reason = "ResearchProblem validation is UNSUPPORTED";
    result.refresh_digest();
    return result;
  }

  std::set<StableId> seen_parent_agenda_items;
  std::set<StableId> seen_suppressed_parent_work;
  bool consumer_closure_observed = false;
  const auto update_parent_metrics = [&](const ResearchState& before,
                                         const ResearchState& after) {
    if (!after.problem.policy.enable_evidence_preserving_closure) return;
    const auto before_assessment = target_parent_assessment(before);
    const auto after_assessment = target_parent_assessment(after);
    result.metrics.required_consumers_total = std::max(
        result.metrics.required_consumers_total, after_assessment.required_children);
    result.metrics.required_consumers_closed = std::max(
        result.metrics.required_consumers_closed, after_assessment.closed_required_children);
    if (!before_assessment.ready && after_assessment.ready)
      ++result.metrics.parent_readiness_transitions;
    if (!consumer_closure_observed && after_assessment.ready) {
      consumer_closure_observed = true;
      result.metrics.post_consumer_budget_spend =
          result.resources.consumed_structural_budget +
          result.resources.consumed_verification_budget +
          result.resources.strategy_attempts;
    }
  };
  const auto materialize_ready_parents = [&]() {
    if (!state.problem.policy.enable_evidence_preserving_closure) return;
    for (const auto& parent_id : parent_goal_ids(state)) {
      const auto* parent = goal_by_id(state, parent_id);
      if (!parent) continue;
      const auto assessment = assess_parent_closure(state, *parent);
      if (!assessment.ready || has_open_parent_obligation(state, *parent)) continue;
      const bool target_parent = target_goal(state) != nullptr &&
                                 target_goal(state)->stable_id == parent->stable_id;
      const auto opened = ResearchLifecycle::materialize_ready_parent_obligation(state, parent_id);
      if (!opened.applied()) continue;
      state = opened.state;
      state.refresh_id();
      ++result.metrics.parent_reenqueue_events;
      if (target_parent) ++result.metrics.root_obligations_created_after_consumer_closure;
    }
  };
  update_parent_metrics(state, state);
  materialize_ready_parents();

  ResearchFrontier frontier;
  auto root = root_entry(state);
  StrategyPolicy root_strategy_policy = control_policy.strategy_policy;
  root_strategy_policy.max_candidates = std::min(root_strategy_policy.max_candidates,
                                                  control_policy.max_alternatives_per_state * 8);
  const bool root_dependencies_ready = state.active_goals.empty() ||
      std::all_of(state.active_goals.front().dependencies.begin(),
                  state.active_goals.front().dependencies.end(),
                  [&](const auto& dependency) {
                    return dependency_established(state, dependency);
                  });
  if (root_dependencies_ready) {
    root.alternatives_remaining =
        StrategyPlanner{}.enumerate(state, root_strategy_policy).candidates;
  }
  root.refresh_id();
  if (frontier.push(root)) ++result.resources.frontier_entries;
  ResearchScheduler scheduler;
  auto agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, scheduling_policy);
  result.metrics.full_visible_items = agenda.metrics().full_visible_items;
  result.metrics.relevant_agenda_items = agenda.metrics().relevant_items;
  result.metrics.items_pruned = agenda.metrics().items_pruned;
  result.metrics.trusted_lemmas_consumed = agenda.metrics().trusted_lemmas_consumed;
  for (const auto& item : agenda.items()) {
    if (is_target_parent_obligation(state, item) &&
        seen_parent_agenda_items.insert(item.agenda_item_id).second)
      ++result.metrics.parent_agenda_items_created;
  }
  if (state.problem.policy.enable_evidence_preserving_closure) {
    result.metrics.proof_obligation_items_created = std::count_if(
        agenda.items().begin(), agenda.items().end(), [](const auto& item) {
          return item.item_kind == AgendaItemKind::ProofObligation;
        });
  }
  ResearchAgenda previous_agenda;
  std::set<StableId> seen_agenda_ids;
  std::size_t no_change_iterations = 0;
  for (std::size_t iteration = 0; iteration < scheduling_policy.max_scheduler_iterations; ++iteration) {
    result.resources.scheduler_iterations = iteration + 1;
    if (result.resources.research_steps >= control_policy.max_research_steps ||
        result.resources.strategy_attempts >= control_policy.max_strategy_attempts ||
        result.resources.consumed_structural_budget >= control_policy.max_structural_budget) {
      result.termination = ScheduledTermination::ResourceBudgetEnded;
      result.termination_reason = "scheduled research resource budget ended";
      break;
    }

    if (!previous_agenda.items().empty()) {
      agenda = scheduler.update_agenda(previous_agenda, state, frontier, state.lemma_repository,
                                       scheduling_policy);
      const auto transitions = scheduler.readiness_transitions(previous_agenda, agenda);
      result.readiness_transitions.insert(result.readiness_transitions.end(), transitions.begin(), transitions.end());
      for (const auto& transition : transitions) {
        if (transition.after == AgendaReadiness::Ready) ++result.metrics.ready_transitions;
        if (transition.after == AgendaReadiness::Suspended) {
          ++result.metrics.suspended_transitions;
          ++result.metrics.suspensions;
        }
        if (transition.before == AgendaReadiness::Suspended && transition.after == AgendaReadiness::Ready) {
          ++result.metrics.resumptions;
        }
        if (transition.after == AgendaReadiness::BlockedDependency ||
            transition.after == AgendaReadiness::BlockedVerification ||
            transition.after == AgendaReadiness::BlockedAssumption) ++result.metrics.blocked_transitions;
        if (transition.after == AgendaReadiness::Invalidated) ++result.metrics.invalidated_items;
      }
    }
    result.metrics.agenda_items_created += agenda.items().size();
    if (state.problem.policy.enable_evidence_preserving_closure) {
      result.metrics.proof_obligation_items_created += std::count_if(
          agenda.items().begin(), agenda.items().end(), [](const auto& value) {
            return value.item_kind == AgendaItemKind::ProofObligation;
          });
    }
    for (const auto& item : agenda.items()) {
      if (is_target_parent_obligation(state, item) &&
          seen_parent_agenda_items.insert(item.agenda_item_id).second)
        ++result.metrics.parent_agenda_items_created;
      const auto* target = target_goal(state);
      const bool parent_work = target != nullptr &&
                               (item.item_kind == AgendaItemKind::ActiveGoal ||
                                item.item_kind == AgendaItemKind::Subgoal) &&
                               !item.related_goal_ids.empty() &&
                               item.related_goal_ids.front() == target->stable_id &&
                               (has_open_parent_obligation(state, *target) ||
                                assess_parent_closure(state, *target).ready);
      if (parent_work && seen_suppressed_parent_work.insert(item.agenda_item_id).second)
        ++result.metrics.redundant_work_suppressed_after_dependency_completion;
    }
    for (const auto& item : agenda.items()) {
      if (seen_agenda_ids.insert(item.agenda_item_id).second) ++result.metrics.unique_agenda_items;
    }
    result.metrics.agenda_duplicates_suppressed += agenda.metrics().duplicate_items_suppressed;

    const auto selection = scheduler.select_next(agenda, scheduling_policy);
    if (!selection.selected) {
      result.termination = ScheduledTermination::RelativeExhaustedOpen;
      result.termination_reason = selection.reason;
      break;
    }
    auto decision = selection.decision;
    decision.sequence = result.decisions.size();
    result.decisions.push_back(decision);
    ++result.metrics.scheduler_decisions;
    if (decision.key.fairness_rank == 0) ++result.metrics.fairness_promotions;
    const auto* item = agenda.find(decision.selected_item_id);
    if (!item) {
      result.termination = ScheduledTermination::InvalidProblem;
      result.termination_reason = "selected agenda item disappeared before execution";
      break;
    }
    const bool selected_target_parent = is_target_parent_obligation(state, *item);
    if (selected_target_parent) {
      ++result.metrics.parent_agenda_items_selected;
      ++result.metrics.root_verifications_after_consumer_closure;
    }
    switch (item->item_kind) {
      case AgendaItemKind::ActiveGoal:
      case AgendaItemKind::Subgoal:
      case AgendaItemKind::OpenPremise:
      case AgendaItemKind::ProofObligation: ++result.metrics.goals_scheduled; break;
      case AgendaItemKind::LemmaCandidate:
      case AgendaItemKind::LemmaReuse: ++result.metrics.lemma_tasks_scheduled; break;
      case AgendaItemKind::LemmaVerification: ++result.metrics.verification_tasks_scheduled; break;
      case AgendaItemKind::FrontierBranch:
      case AgendaItemKind::SuspendedTask: ++result.metrics.frontier_tasks_scheduled; break;
      case AgendaItemKind::CounterexampleCandidate: break;
    }

    const auto before_id = state.stable_id;
    const auto before_progress = state.canonical();
    const auto before_conjectures = state.generated_conjectures;
    const auto before_lemma_count = state.lemma_repository.records_view().size();
    const auto before_trusted = state.trusted_knowledge_references;
    const auto before_termination = state.termination;
    const auto before_open_obligations = state.open_proof_obligations.size();
    const auto before_goal_dependencies = [&]() {
      std::size_t total = 0;
      for (const auto& goal : state.active_goals) total += goal.dependencies.size();
      for (const auto& goal : state.solved_goals) total += goal.dependencies.size();
      for (const auto& goal : state.unresolved_goals) total += goal.dependencies.size();
      return total;
    }();
    if (item->item_kind == AgendaItemKind::FrontierBranch && !frontier.empty()) {
      // Consuming the selected pending entry makes branch exhaustion local.
      // Other READY goals/lemmas remain in the agenda and can continue.
      frontier.pop_next();
    }
    const auto before_execution_state = state;
    const auto execution = execute_item(state, *item, control_policy, input);
    state = execution.state;
    state.refresh_id();
    result.resources.research_steps += execution.strategy_executed ? 1 : 0;
    result.resources.strategy_attempts += execution.strategy_executed ? 1 : 0;
    result.resources.consumed_structural_budget += execution.structural_budget;
    result.resources.consumed_verification_budget += execution.verification_budget;
    result.resources.verification_requests += execution.verification_requests;
    result.metrics.strategy_executions += execution.strategy_executed ? 1 : 0;
    result.metrics.trusted_lemma_reuse_events += execution.scheduled_reuse ? 1 : 0;
    if (execution.scheduled_reuse && !item->related_goal_ids.empty())
      ++result.metrics.shared_lemma_consumer_unblocks;
    result.metrics.exact_repeats_suppressed += execution.exact_repeats_suppressed;
    if (state.problem.policy.enable_evidence_preserving_closure) {
      result.metrics.proof_obligation_items_selected += execution.proof_obligation_selected ? 1 : 0;
      result.metrics.verification_requests_from_obligations += execution.proof_obligation_selected ? 1 : 0;
      result.metrics.verification_discharged += execution.verification_discharged ? 1 : 0;
      result.metrics.verification_open += execution.verification_open ? 1 : 0;
      result.metrics.verification_unsupported += execution.verification_unsupported ? 1 : 0;
      result.metrics.verification_suspended += execution.verification_suspended ? 1 : 0;
      result.metrics.trusted_knowledge_progress += execution.new_trusted_ids.empty() ? 0 : 1;
    }
    update_parent_metrics(before_execution_state, state);
    if (selected_target_parent && execution.verification_discharged)
      ++result.metrics.root_discharges_after_consumer_closure;
    materialize_ready_parents();
    result.metrics.backtracks += execution.backtracked ? 1 : 0;
    if (item->item_kind == AgendaItemKind::FrontierBranch && execution.strategy_executed &&
        before_id == state.stable_id) {
      ++result.metrics.backtracks;
    }
    if (item->item_kind == AgendaItemKind::FrontierBranch && before_id != state.stable_id &&
        frontier.size() < control_policy.max_frontier_states) {
      auto child = root_entry(state);
      child.depth = item->relevance.branch_depth + 1;
      child.parent_state_id = before_id;
      child.priority_key = semantic::deterministic_id("v3.6-child-frontier", state.strategy_context_id() +
                                                     "|" + std::to_string(child.depth));
      child.refresh_id();
      if (frontier.push(child)) ++result.resources.frontier_entries;
    }
    if (execution.strategy_executed) result.metrics.target_progress_events += before_id == state.stable_id ? 0 : 1;
    if (state.problem.policy.enable_evidence_preserving_closure) {
      const auto new_conjectures = std::count_if(state.generated_conjectures.begin(), state.generated_conjectures.end(),
                                                 [&](const auto& value) {
                                                   return std::none_of(before_conjectures.begin(), before_conjectures.end(),
                                                                       [&](const auto& old) {
                                                                         return old.stable_id == value.stable_id;
                                                                       });
                                                 });
      const auto new_lemmas = state.lemma_repository.records_view().size() > before_lemma_count
                                  ? state.lemma_repository.records_view().size() - before_lemma_count : 0;
      const auto new_trusted = std::count_if(state.trusted_knowledge_references.begin(),
                                             state.trusted_knowledge_references.end(), [&](const auto& value) {
                                               return std::find(before_trusted.begin(), before_trusted.end(), value) == before_trusted.end();
                                             });
      result.metrics.structural_state_progress += execution.strategy_executed && before_id != state.stable_id ? 1 : 0;
      result.metrics.conjecture_progress += new_conjectures;
      result.metrics.lemma_candidate_progress += new_lemmas;
      result.metrics.trusted_knowledge_progress += new_trusted;
      const auto after_goal_dependencies = [&]() {
        std::size_t total = 0;
        for (const auto& goal : state.active_goals) total += goal.dependencies.size();
        for (const auto& goal : state.solved_goals) total += goal.dependencies.size();
        for (const auto& goal : state.unresolved_goals) total += goal.dependencies.size();
        return total;
      }();
      result.metrics.goal_dependency_progress += before_goal_dependencies > after_goal_dependencies
                                                     ? before_goal_dependencies - after_goal_dependencies : 0;
      result.metrics.proof_obligation_progress += before_open_obligations > state.open_proof_obligations.size()
                                                      ? before_open_obligations - state.open_proof_obligations.size() : 0;
      result.metrics.target_epistemic_progress += execution.target_epistemic_progress ? 1 : 0;
      if (before_termination != ResearchTermination::Proved && state.termination == ResearchTermination::Proved)
        ++result.metrics.target_proved_events;
      if (before_termination != ResearchTermination::Falsified && state.termination == ResearchTermination::Falsified)
        ++result.metrics.target_falsified_events;
    }
    if (execution.scheduled_verification) ++result.resources.verification_tasks;
    if (execution.scheduled_reuse) ++result.resources.lemma_generation;

    ScheduledStepRecord step;
    step.sequence = result.steps.size();
    step.agenda_item_id = item->agenda_item_id;
    step.strategy_id = execution.strategy_id;
    step.item_kind = item->item_kind;
    step.readiness = item->readiness;
    step.backtrack_reason = execution.backtracked ? ResearchBacktrackReason::NoProgress
                                                  : ResearchBacktrackReason::RecoverableDeadEnd;
    step.before_state_id = before_id;
    step.after_state_id = state.stable_id;
    step.canonical_progress_before = semantic::deterministic_id("v3.8-canonical-progress", before_progress);
    step.canonical_progress_after = semantic::deterministic_id("v3.8-canonical-progress", execution.state.canonical());
    step.trusted_ids = execution.trusted_ids;
    step.target_progress = execution.strategy_executed && item->relevance.target_critical;
    step.scheduler_iteration = iteration;
    step.budget_snapshot = state.resources;
    step.canonical_state_changed = before_id != state.stable_id;
    step.action = execution.action;
    step.causal_change = item->causal_trigger;
    if (state.problem.policy.enable_evidence_preserving_closure) {
      for (const auto& value : state.generated_conjectures) {
        if (std::none_of(before_conjectures.begin(), before_conjectures.end(),
                        [&](const auto& old) { return old.stable_id == value.stable_id; }))
          step.new_conjecture_ids.push_back(value.stable_id);
      }
      if (state.lemma_repository.records_view().size() > before_lemma_count) {
        const auto& records = state.lemma_repository.records_view();
        for (std::size_t index = before_lemma_count; index < records.size(); ++index)
          step.new_lemma_ids.push_back(records[index].lemma_id);
      }
      for (const auto& value : execution.new_trusted_ids) step.new_trusted_ids.push_back(value);
      step.target_epistemic_progress = execution.target_epistemic_progress;
    }
    result.steps.push_back(std::move(step));

    auto* scheduled = agenda.find_mutable(item->agenda_item_id);
    if (scheduled) {
      scheduled->age = 0;
      scheduled->deferral_count = 0;
      if (!execution.strategy_executed && !execution.scheduled_verification && !execution.scheduled_reuse) {
        scheduled->readiness = AgendaReadiness::Suspended;
        scheduled->causal_trigger = "no canonical state change; task suspended for bounded fairness";
        ++result.metrics.suspensions;
        ++result.metrics.suspended_transitions;
      }
      if (execution.scheduled_verification && before_id == state.stable_id &&
          verification_for(input, item->related_lemma_ids.empty() ? StableId{} : item->related_lemma_ids.front()) == nullptr) {
        scheduled->readiness = AgendaReadiness::Suspended;
        scheduled->causal_trigger = "verification result unavailable; remains suspended/open";
        ++result.metrics.suspensions;
        ++result.metrics.suspended_transitions;
      }
    }
    agenda.refresh_id();
    previous_agenda = agenda;
    if (before_id == state.stable_id && execution.action.find("deferred") == std::string::npos) {
      ++no_change_iterations;
    } else {
      no_change_iterations = 0;
    }
    if (no_change_iterations >= scheduling_policy.max_stall_iterations) {
      ++result.metrics.stalls_detected;
      result.termination = ScheduledTermination::Stalled;
      result.termination_reason = "bounded consecutive scheduling iterations made no canonical state change";
      break;
    }
    ScheduledTermination target;
    if (terminal_target(state, &target)) {
      result.termination = target;
      result.termination_reason = "target lifecycle status reached through scheduled production transitions";
      break;
    }
  }

  if (result.termination == ScheduledTermination::RelativeExhaustedOpen &&
      result.resources.scheduler_iterations >= scheduling_policy.max_scheduler_iterations) {
    result.termination = ScheduledTermination::ResourceBudgetEnded;
    result.termination_reason = "scheduler iteration budget ended";
  }
  result.final_state = state;
  result.final_state.refresh_id();
  result.final_state_id = result.final_state.stable_id;
  result.final_frontier = frontier;
  result.final_agenda = agenda;
  if (result.termination == ScheduledTermination::ResourceBudgetEnded) ++result.metrics.resource_ended_episodes;
  if (result.termination == ScheduledTermination::RelativeExhaustedOpen) ++result.metrics.relative_exhausted_open_episodes;
  result.refresh_digest();
  return result;
}

bool ResearchController::replay_scheduled_matches(
    const ResearchState& initial_state, const ResearchControlPolicy& control_policy,
    const ResearchSchedulingPolicy& scheduling_policy, const ScheduledResearchInput& input,
    const ScheduledResearchEpisodeResult& expected, std::string* reason) const {
  const auto replayed = run_scheduled_bounded(initial_state, control_policy, scheduling_policy, input);
  if (replayed.episode_digest != expected.episode_digest || replayed.canonical() != expected.canonical()) {
    if (reason) *reason = "scheduled decisions, readiness transitions, state, resources, or digest differs";
    return false;
  }
  return true;
}

}  // namespace opforge::research::v3
