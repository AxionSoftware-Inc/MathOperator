#include "opforge/research/v3/scheduler.hpp"

#include <algorithm>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

namespace opforge::research::v3 {
namespace {

StableId branch_scope(const ResearchState& state) {
  return state.problem.policy.enable_evidence_preserving_closure
             ? evidence_preserving_branch_scope(state.problem) : state.stable_id;
}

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

std::vector<StableId> assumption_ids(const ResearchState& state) {
  std::vector<StableId> result;
  for (const auto& assumption : state.problem.context.assumptions) result.push_back(assumption.id);
  return result;
}

bool contains(const std::vector<StableId>& ids, const StableId& value) {
  return std::find(ids.begin(), ids.end(), value) != ids.end();
}

bool solved_goal_dependency(const ResearchState& state, const StableId& dependency) {
  return std::any_of(state.solved_goals.begin(), state.solved_goals.end(),
                     [&](const auto& goal) {
                       return goal.status == GoalStatus::Proved &&
                              (goal.stable_id == dependency || goal.judgment.id == dependency);
                     });
}

bool open_goal_dependency(const ResearchState& state, const StableId& dependency) {
  const auto matches = [&](const auto& goal) {
    return goal.stable_id == dependency || goal.judgment.id == dependency;
  };
  return std::any_of(state.active_goals.begin(), state.active_goals.end(), matches) ||
         std::any_of(state.unresolved_goals.begin(), state.unresolved_goals.end(), matches);
}

bool goal_is_target(const ResearchState& state, const GoalRecord& goal) {
  return state.problem.question.target_judgment.has_value() &&
         goal.judgment.canonical() == state.problem.question.target_judgment->canonical();
}

bool lemma_visible(const ResearchState& state, const LemmaRepository& repository,
                   const LemmaRecord& lemma, const StableId& branch_scope) {
  const auto assumptions = assumption_ids(state);
  const auto visible = repository.available_trusted(
      state.problem.context, state.problem.context.active_regime, assumptions, branch_scope);
  return !lemma.invalidated && lemma.trusted &&
         std::any_of(visible.begin(), visible.end(), [&](const auto* item) {
           return item != nullptr && item->lemma_id == lemma.lemma_id;
         });
}

bool goal_has_dependency(const ResearchState& state, const StableId& goal_id,
                         const StableId& dependency_id) {
  const auto matches = [&](const auto& goals) {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.stable_id == goal_id;
    });
    return it != goals.end() &&
           std::find(it->dependencies.begin(), it->dependencies.end(), dependency_id) !=
               it->dependencies.end();
  };
  return matches(state.active_goals) || matches(state.solved_goals) ||
         matches(state.unresolved_goals);
}

const GoalRecord* goal_by_id(const ResearchState& state, const StableId& goal_id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.stable_id == goal_id;
    });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

StableId declared_dependency_scope(const ResearchState& state,
                                   const GoalRecord* consumer,
                                   const LemmaRecord& lemma) {
  if (consumer == nullptr) return {};
  for (const auto& declaration : state.problem.knowledge.goal_dependencies) {
    if (declaration.kind != GoalDependencyKind::SharedLemma ||
        declaration.consumer.canonical() != consumer->judgment.canonical()) continue;
    const auto scope = declaration.branch_scope.empty()
                           ? evidence_preserving_branch_scope(state.problem)
                           : declaration.branch_scope;
    if (lemma.branch_scope == scope &&
        lemma.statement.canonical() == declaration.prerequisite.canonical() &&
        lemma.context.canonical() == state.problem.context.canonical() &&
        lemma.regime.canonical() == state.problem.context.active_regime.canonical()) {
      return scope;
    }
  }
  return {};
}

AgendaReadiness dependency_readiness(const ResearchState& state,
                                     const LemmaRepository& repository,
                                     const std::vector<StableId>& dependencies,
                                     const StableId& branch_scope,
                                     std::vector<StableId>* blocked_by,
                                     const GoalRecord* consumer = nullptr) {
  const auto assumptions = assumption_ids(state);
  for (const auto& dependency : dependencies) {
    if (contains(state.invalidated_dependencies, dependency)) {
      if (blocked_by) blocked_by->push_back(dependency);
      return AgendaReadiness::Invalidated;
    }
    if (solved_goal_dependency(state, dependency)) {
      continue;
    }
    if (open_goal_dependency(state, dependency)) {
      if (blocked_by) blocked_by->push_back(dependency);
      return AgendaReadiness::BlockedDependency;
    }
    if (const auto* lemma = repository.find(dependency)) {
      if (lemma->invalidated || !lemma->trusted) {
        if (blocked_by) blocked_by->push_back(dependency);
        if (lemma->lifecycle == LemmaLifecycleState::VerificationPending) {
          return AgendaReadiness::BlockedVerification;
        }
        if (lemma->lifecycle == LemmaLifecycleState::Unsupported) {
          return AgendaReadiness::Unsupported;
        }
        return AgendaReadiness::BlockedDependency;
      }
      // A declaration-local scope is usable only for its declared consumer.
      // A raw dependency edge with no matching declaration remains bound to
      // the caller's branch, so a branch-local lemma cannot leak to it.
      const auto declared_scope = declared_dependency_scope(state, consumer, *lemma);
      const auto& visibility_scope = declared_scope.empty() ? branch_scope : declared_scope;
      const auto compatible = repository.available_trusted(
          state.problem.context, state.problem.context.active_regime, assumptions, visibility_scope);
      const bool found = std::any_of(compatible.begin(), compatible.end(), [&](const auto* item) {
        return item != nullptr && item->lemma_id == dependency;
      });
      if (!found) {
        if (blocked_by) blocked_by->push_back(dependency);
        return AgendaReadiness::BlockedAssumption;
      }
    } else if (!contains(state.trusted_knowledge_references, dependency)) {
      if (blocked_by) blocked_by->push_back(dependency);
      return AgendaReadiness::BlockedDependency;
    }
  }
  return AgendaReadiness::Ready;
}

void fill_common(AgendaItem& item, const ResearchState& state, const LemmaRepository& repository,
                 std::vector<StableId> dependencies, const StableId& branch_scope,
                 const GoalRecord* consumer = nullptr) {
  item.context = state.problem.context;
  item.regime = state.problem.context.active_regime;
  item.assumption_scope = assumption_ids(state);
  item.dependency_scope = branch_scope;
  item.dependency_ids = std::move(dependencies);
  item.related_state_ids.push_back(state.stable_id);
  item.provenance.entries.push_back({state.problem.stable_id, "research_problem",
                                     state.problem.theory.version, "v3.6|agenda"});
  item.readiness = dependency_readiness(state, repository, item.dependency_ids,
                                        branch_scope, &item.blocked_by_ids, consumer);
}

void add_goal_items(ResearchAgenda& agenda, const ResearchState& state,
                    const ResearchSchedulingPolicy& policy) {
  if (!policy.allow_goal_tasks) return;
  const auto add = [&](const GoalRecord& goal, AgendaItemKind kind) {
    AgendaItem item;
    item.item_kind = kind;
    item.related_goal_ids = {goal.stable_id};
    item.consumer_ids = {goal.stable_id};
    item.relevance.target_critical = goal_is_target(state, goal);
    item.relevance.dependency_distance = goal.dependencies.size();
    item.relevance.proof_obligation_reduction = state.open_proof_obligations.empty() ? 0 : 1;
    item.relevance.downstream_fanout = goal.dependencies.size();
    fill_common(item, state, state.lemma_repository, goal.dependencies, branch_scope(state), &goal);
    if (goal.status == GoalStatus::Invalidated) item.readiness = AgendaReadiness::Invalidated;
    if (goal.status == GoalStatus::Unsupported) item.readiness = AgendaReadiness::Unsupported;
    if (goal.status == GoalStatus::Unresolved && item.readiness == AgendaReadiness::Ready) {
      item.readiness = AgendaReadiness::OpenUnknown;
    }
    if (state.problem.policy.enable_evidence_preserving_closure && item.readiness == AgendaReadiness::Ready &&
        (!state.open_proof_obligations.empty() ||
         std::any_of(state.lemma_repository.records_view().begin(), state.lemma_repository.records_view().end(),
                     [](const auto& lemma) {
                       return !lemma.trusted && !lemma.invalidated && !lemma.proof_obligations.empty();
                     }) ||
         std::any_of(goal.dependencies.begin(), goal.dependencies.end(), [&](const auto& dependency) {
           const auto* lemma = state.lemma_repository.find(dependency);
           return lemma != nullptr && lemma->trusted && !lemma->invalidated;
         }))) {
      // Verification work is a first-class prerequisite.  A broad goal task
      // must not starve the typed obligation/lemma verification queue.
      item.readiness = AgendaReadiness::OpenUnknown;
    }
    item.refresh_id();
    agenda.add(std::move(item));
  };
  for (const auto& goal : state.active_goals) add(goal, AgendaItemKind::ActiveGoal);
  for (const auto& goal : state.unresolved_goals) add(goal, AgendaItemKind::Subgoal);
}

void add_lemma_items(ResearchAgenda& agenda, const ResearchState& state,
                     const LemmaRepository& repository,
                     const ResearchSchedulingPolicy& policy) {
  if (!policy.allow_lemma_tasks) return;
  for (const auto& lemma : repository.records_view()) {
    if (lemma.invalidated) {
      AgendaItem invalidated;
      invalidated.item_kind = AgendaItemKind::LemmaCandidate;
      invalidated.related_lemma_ids = {lemma.lemma_id};
      invalidated.relevance.downstream_fanout = lemma.consumers.size();
      fill_common(invalidated, state, repository, {}, lemma.branch_scope);
      invalidated.readiness = AgendaReadiness::Invalidated;
      invalidated.refresh_id();
      agenda.add(std::move(invalidated));
      continue;
    }

    AgendaItem candidate;
    candidate.item_kind = AgendaItemKind::LemmaCandidate;
    candidate.related_lemma_ids = {lemma.lemma_id};
    for (const auto& dependency : lemma.dependencies) candidate.dependency_ids.push_back(dependency.dependency_id);
    for (const auto& consumer : lemma.consumers) {
      if (goal_has_dependency(state, consumer.goal_id, lemma.lemma_id))
        candidate.consumer_ids.push_back(consumer.goal_id);
    }
    candidate.relevance.downstream_fanout = candidate.consumer_ids.size();
    candidate.relevance.blocked_consumers = candidate.consumer_ids.size();
    fill_common(candidate, state, repository, candidate.dependency_ids, lemma.branch_scope);
    const auto dependency_status = candidate.readiness;
    candidate.readiness = lemma.trusted ? AgendaReadiness::Completed :
                         lemma.lifecycle == LemmaLifecycleState::Unsupported
                             ? AgendaReadiness::Unsupported : dependency_status;
    if (state.problem.policy.enable_evidence_preserving_closure && !lemma.trusted &&
        lemma.lifecycle != LemmaLifecycleState::Unsupported &&
        lemma.lifecycle != LemmaLifecycleState::Invalidated) {
      // Candidate retention is an observable state, not runnable work.  The
      // typed verification item is the only agenda action that may advance
      // it, preventing a READY bookkeeping item from starving verification.
      candidate.readiness = AgendaReadiness::Completed;
    }
    candidate.refresh_id();
    agenda.add(std::move(candidate));

    if (lemma.lifecycle == LemmaLifecycleState::Invalidated) continue;
    if (!lemma.trusted) {
      AgendaItem verification;
      verification.item_kind = AgendaItemKind::LemmaVerification;
      verification.related_lemma_ids = {lemma.lemma_id};
      verification.dependency_ids = lemma.proof_obligations.empty()
                                        ? std::vector<StableId>{}
                                        : std::vector<StableId>{lemma.proof_obligations.front().id};
      verification.consumer_ids.reserve(lemma.consumers.size());
      for (const auto& consumer : lemma.consumers) verification.consumer_ids.push_back(consumer.goal_id);
      verification.relevance.blocked_consumers = lemma.consumers.size();
      verification.relevance.downstream_fanout = lemma.consumers.size();
      verification.resource_estimate.verification_requests = 1;
      fill_common(verification, state, repository, verification.dependency_ids, lemma.branch_scope);
      if (!lemma.proof_obligations.empty()) verification.readiness = AgendaReadiness::Ready;
      if (!policy.schedule_verification_tasks) verification.readiness = AgendaReadiness::Suspended;
      verification.refresh_id();
      agenda.add(std::move(verification));
    }

    if (lemma.trusted && policy.allow_reuse_tasks && !candidate.consumer_ids.empty()) {
      AgendaItem reuse;
      reuse.item_kind = AgendaItemKind::LemmaReuse;
      reuse.related_lemma_ids = {lemma.lemma_id};
      reuse.consumer_ids = candidate.consumer_ids;
      reuse.relevance.downstream_fanout = candidate.consumer_ids.size();
      reuse.relevance.trusted_premise_coverage = 1;
      fill_common(reuse, state, repository, {lemma.lemma_id}, lemma.branch_scope);
      reuse.readiness = lemma_visible(state, repository, lemma, lemma.branch_scope)
                            ? AgendaReadiness::Ready : AgendaReadiness::BlockedAssumption;
      reuse.refresh_id();
      agenda.add(std::move(reuse));
    }
  }

  // Trusted lemmas may be consumed by goals that have not yet recorded a
  // consumer edge. This is a structural dependency view, not automatic trust.
  for (const auto& goal : state.active_goals) {
    for (const auto& dependency : goal.dependencies) {
      const auto* lemma = repository.find(dependency);
      if (!lemma || !lemma->trusted || lemma->invalidated || !policy.allow_reuse_tasks) continue;
      AgendaItem reuse;
      reuse.item_kind = AgendaItemKind::LemmaReuse;
      reuse.related_goal_ids = {goal.stable_id};
      reuse.related_lemma_ids = {dependency};
      reuse.consumer_ids = {goal.stable_id};
      reuse.relevance.target_critical = goal_is_target(state, goal);
      reuse.relevance.downstream_fanout = lemma->consumers.size() + 1;
      reuse.relevance.trusted_premise_coverage = 1;
      const auto declared_scope = declared_dependency_scope(state, &goal, *lemma);
      const auto& consumer_scope = declared_scope.empty() ? branch_scope(state) : declared_scope;
      fill_common(reuse, state, repository, {dependency}, consumer_scope, &goal);
      reuse.refresh_id();
      agenda.add(std::move(reuse));
    }
  }
}

void add_obligation_items(ResearchAgenda& agenda, const ResearchState& state) {
  for (const auto& obligation : state.open_proof_obligations) {
    const auto matches_goal = [&](const auto& goals) {
      return std::any_of(goals.begin(), goals.end(), [&](const auto& goal) {
        return (!obligation.origin_id.empty() && goal.stable_id == obligation.origin_id) ||
               goal.judgment.canonical() == obligation.target.canonical();
      });
    };
    const bool lemma_owned = std::any_of(
        state.lemma_repository.records_view().begin(),
        state.lemma_repository.records_view().end(), [&](const auto& lemma) {
          return std::any_of(lemma.proof_obligations.begin(), lemma.proof_obligations.end(),
                             [&](const auto& item) { return item.id == obligation.id; });
        });
    if (state.problem.policy.enable_evidence_preserving_closure && lemma_owned &&
        !matches_goal(state.active_goals) && !matches_goal(state.solved_goals) &&
        !matches_goal(state.unresolved_goals)) {
      // A lemma's own typed verifier item owns this obligation. Scheduling a
      // second generic obligation with no lifecycle goal would create a
      // non-progressing duplicate and could starve lemma promotion.
      continue;
    }
    AgendaItem item;
    item.item_kind = AgendaItemKind::ProofObligation;
    if (state.problem.policy.enable_evidence_preserving_closure)
      item.related_obligation_ids = {obligation.id};
    const auto add_matching_goal = [&]() {
      for (const auto& goal : state.active_goals) {
        if ((!obligation.origin_id.empty() && goal.stable_id == obligation.origin_id) ||
            goal.judgment.canonical() == obligation.target.canonical()) {
          item.related_goal_ids = {goal.stable_id};
          return;
        }
      }
      for (const auto& goal : state.solved_goals) {
        if ((!obligation.origin_id.empty() && goal.stable_id == obligation.origin_id) ||
            goal.judgment.canonical() == obligation.target.canonical()) {
          item.related_goal_ids = {goal.stable_id};
          return;
        }
      }
      for (const auto& goal : state.unresolved_goals) {
        if ((!obligation.origin_id.empty() && goal.stable_id == obligation.origin_id) ||
            goal.judgment.canonical() == obligation.target.canonical()) {
          item.related_goal_ids = {goal.stable_id};
          return;
        }
      }
    };
    add_matching_goal();
    const auto* consumer = item.related_goal_ids.empty()
                               ? nullptr : goal_by_id(state, item.related_goal_ids.front());
    item.related_state_ids = {state.stable_id};
    item.relevance.target_critical = std::any_of(state.active_goals.begin(), state.active_goals.end(),
                                                 [&](const auto& goal) { return std::find(item.related_goal_ids.begin(),
                                                                                         item.related_goal_ids.end(),
                                                                                         goal.stable_id) != item.related_goal_ids.end() &&
                                                                               goal_is_target(state, goal); });
    item.resource_estimate.verification_requests = 1;
    fill_common(item, state, state.lemma_repository, obligation.dependency_ids,
                branch_scope(state), consumer);
    if (state.problem.policy.enable_evidence_preserving_closure &&
        !item.related_goal_ids.empty() && item.readiness == AgendaReadiness::Ready) {
      const auto goal_id = item.related_goal_ids.front();
      for (const auto& dependency : obligation.dependency_ids) {
        const auto* lemma = state.lemma_repository.find(dependency);
        if (!lemma || !lemma->trusted || lemma->invalidated) continue;
        const bool consumed = std::any_of(lemma->consumers.begin(), lemma->consumers.end(),
                                          [&](const auto& consumer) {
                                            return consumer.goal_id == goal_id;
                                          });
        if (!consumed) {
          // Trust availability and consumer application are separate
          // temporal events. Force the explicit LemmaReuse agenda transition
          // before the dependent proof obligation can run.
          item.readiness = AgendaReadiness::BlockedDependency;
          item.blocked_by_ids.push_back(dependency);
          break;
        }
      }
    }
    if (state.problem.policy.enable_evidence_preserving_closure &&
        state.problem.question.target_judgment &&
        obligation.target.canonical() == state.problem.question.target_judgment->canonical() &&
        std::any_of(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                    [&](const auto& other) {
                      if (other.id == obligation.id ||
                          other.target.canonical() ==
                              state.problem.question.target_judgment->canonical()) return false;
                      const auto optional_origin = [&](const auto& goals) {
                        return std::any_of(goals.begin(), goals.end(), [&](const auto& goal) {
                          return goal.stable_id == other.origin_id &&
                                 !goal.parent_goal_id.empty() &&
                                 goal.parent_aggregation == GoalDependencyAggregation::Optional;
                        });
                      };
                      if (optional_origin(state.active_goals) ||
                          optional_origin(state.solved_goals) ||
                          optional_origin(state.unresolved_goals)) return false;
                      const auto owner = std::find_if(
                          state.lemma_repository.records_view().begin(),
                          state.lemma_repository.records_view().end(), [&](const auto& lemma) {
                            return std::any_of(
                                lemma.proof_obligations.begin(), lemma.proof_obligations.end(),
                                [&](const auto& item) { return item.id == other.id; });
                          });
                      return owner == state.lemma_repository.records_view().end() ||
                             !owner->trusted || owner->invalidated;
                    })) {
      // A target obligation waits behind any explicitly open prerequisite;
      // this is the temporal dependency boundary for positive repair.
      item.readiness = AgendaReadiness::BlockedVerification;
    }
    item.refresh_id();
    agenda.add(std::move(item));
  }
}

void add_repair_items(ResearchAgenda& agenda, const ResearchState& state) {
  for (const auto& action : state.pending_repairs) {
    AgendaItem item;
    // Repair actions are kept distinct from ordinary proof obligations. A
    // generated obligation becomes a normal ProofObligation only after the
    // repair action is executed and committed through the lifecycle.
    item.item_kind = AgendaItemKind::SuspendedTask;
    item.related_goal_ids = action.goal_id.empty() ? std::vector<StableId>{}
                                                    : std::vector<StableId>{action.goal_id};
    // The first id is agenda provenance; the second is the typed repair
    // handle consumed by the controller.
    item.related_state_ids = {state.stable_id, action.stable_id};
    item.dependency_ids = action.dependency_ids;
    item.relevance.target_critical = !action.goal_id.empty() &&
                                     std::any_of(state.active_goals.begin(), state.active_goals.end(),
                                                 [&](const auto& goal) { return goal.stable_id == action.goal_id &&
                                                                               goal_is_target(state, goal); });
    item.relevance.proof_obligation_reduction = action.generated_obligation.has_value() ? 1 : 0;
    // V3.6's comparator intentionally uses downstream impact rather than the
    // newer proof-reduction field. Give a generated repair its one explicit
    // downstream consumer so it is selected before repeatedly re-reading the
    // unchanged source obligation.
    item.relevance.downstream_fanout = action.generated_obligation.has_value() ? 1 : 0;
    item.provenance.entries.push_back({action.feedback_id, "verification_feedback",
                                       state.problem.theory.version, "v3.7-proof-repair"});
    fill_common(item, state, state.lemma_repository, action.dependency_ids, state.stable_id);
    item.readiness = action.readiness == ProofRepairReadiness::Ready ||
                             action.readiness == ProofRepairReadiness::Planned
                         ? AgendaReadiness::Ready
                         : action.readiness == ProofRepairReadiness::Suspended
                               ? AgendaReadiness::Suspended
                               : action.readiness == ProofRepairReadiness::Blocked
                                     ? AgendaReadiness::BlockedVerification
                                     : action.readiness == ProofRepairReadiness::Invalidated
                                           ? AgendaReadiness::Invalidated
                                           : AgendaReadiness::Completed;
    if (action.readiness == ProofRepairReadiness::Suspended &&
        item.readiness == AgendaReadiness::Suspended && !action.dependency_ids.empty()) {
      // A suspended backend task resumes only after an explicit, visible
      // dependency/state change; it is never retried merely because it aged.
      item.readiness = dependency_readiness(state, state.lemma_repository,
                                            action.dependency_ids, state.stable_id,
                                            &item.blocked_by_ids);
      if (item.readiness == AgendaReadiness::Ready) {
        item.causal_trigger = "suspended repair resumed after visible dependency/state change";
      }
    }
    if (item.causal_trigger.empty()) {
      item.causal_trigger = "typed verifier feedback produced a later bounded repair task";
    }
    item.refresh_id();
    agenda.add(std::move(item));
  }
}

void add_frontier_items(ResearchAgenda& agenda, const ResearchState& state,
                        const ResearchFrontier& frontier, const ResearchSchedulingPolicy& policy) {
  if (!policy.allow_frontier_tasks) return;
  for (const auto& entry : frontier.pending_entries()) {
    AgendaItem item;
    item.item_kind = AgendaItemKind::FrontierBranch;
    item.related_state_ids = {entry.state_id};
    item.related_goal_ids = entry.active_goal_ids;
    item.dependency_ids = entry.unresolved_obligation_ids;
    item.relevance.branch_depth = entry.depth;
    item.relevance.accumulated_branch_cost = entry.accumulated_resource_cost.consumed_structural_budget;
    item.relevance.target_critical = !state.problem.policy.enable_evidence_preserving_closure &&
                                     std::any_of(state.active_goals.begin(), state.active_goals.end(),
                                                 [&](const auto& goal) { return goal_is_target(state, goal); });
    item.resource_estimate.frontier_entries = 1;
    item.context = state.problem.context;
    item.regime = state.problem.context.active_regime;
    item.assumption_scope = assumption_ids(state);
    item.readiness = entry.alternatives_remaining.empty() ? AgendaReadiness::Completed : AgendaReadiness::Ready;
    item.provenance.entries.push_back({state.problem.stable_id, "frontier_branch",
                                       state.problem.theory.version, entry.entry_id});
    item.refresh_id();
    agenda.add(std::move(item));
  }
}

void finalize_metrics(ResearchAgenda& agenda, const ResearchState& state,
                      const ResearchFrontier& frontier, const LemmaRepository& repository) {
  auto& metrics = agenda.metrics_mutable();
  metrics.full_visible_items = state.problem.theory.operators.size() + state.problem.theory.facts.size() +
                               state.problem.theory.rewrite_rules.size() + state.active_goals.size() +
                               state.unresolved_goals.size() + state.open_proof_obligations.size() +
                               repository.records_view().size() + frontier.pending_entries().size();
  metrics.relevant_items = agenda.items().size();
  metrics.items_pruned = metrics.full_visible_items > metrics.relevant_items
                             ? metrics.full_visible_items - metrics.relevant_items : 0;
  for (const auto& lemma : repository.records_view()) {
    if (lemma.trusted && !lemma.invalidated) ++metrics.trusted_lemmas_consumed;
  }
  for (const auto& item : agenda.items()) {
    if (item.readiness == AgendaReadiness::Ready) ++metrics.ready_items;
    if (item.readiness == AgendaReadiness::Suspended) ++metrics.suspended_items;
    if (item.readiness != AgendaReadiness::Ready && item.readiness != AgendaReadiness::Completed) ++metrics.blocked_items;
  }
  agenda.refresh_id();
}

bool allowed_kind(AgendaItemKind kind, const ResearchSchedulingPolicy& policy) {
  switch (kind) {
    case AgendaItemKind::ActiveGoal:
    case AgendaItemKind::Subgoal:
    case AgendaItemKind::OpenPremise:
    case AgendaItemKind::ProofObligation: return policy.allow_goal_tasks;
    case AgendaItemKind::LemmaCandidate:
    case AgendaItemKind::LemmaVerification: return policy.allow_lemma_tasks;
    case AgendaItemKind::LemmaReuse: return policy.allow_reuse_tasks;
    case AgendaItemKind::FrontierBranch:
      return policy.allow_frontier_tasks;
    case AgendaItemKind::SuspendedTask: return policy.allow_repair_tasks;
    case AgendaItemKind::CounterexampleCandidate: return policy.allow_counterexample_tasks;
  }
  return false;
}

bool better(const AgendaItem& left, const AgendaItem& right,
            const ResearchSchedulingPolicy& policy) {
  const auto service_due = [&](const AgendaItem& item) {
    const bool verification_item = item.item_kind == AgendaItemKind::LemmaVerification ||
                                   item.item_kind == AgendaItemKind::ProofObligation;
    return policy.enable_fairness && policy.max_deferrals != 0 && verification_item &&
           item.deferral_count >= policy.max_deferrals;
  };
  const auto make_key = [&](const AgendaItem& item) {
    ScheduleDecisionKey key;
    key.runnable_rank = item.readiness == AgendaReadiness::Ready ? 0 : 1;
    key.bounded_service_rank = service_due(item) ? 0 : 1;
    key.target_critical_rank = item.relevance.target_critical ? 0 : 1;
    key.newly_unblocked_rank = item.relevance.newly_unblocked ? 0 : 1;
    key.downstream_impact = item.relevance.downstream_fanout + item.relevance.blocked_consumers;
    key.trusted_coverage = item.relevance.trusted_premise_coverage;
    key.structural_cost = item.resource_estimate.structural_budget;
    key.fairness_rank = policy.enable_fairness && item.age >= policy.fairness_age_threshold ? 0 : 1;
    key.age = item.age;
    key.canonical_item_id = item.agenda_item_id;
    return key;
  };
  const auto a = make_key(left);
  const auto b = make_key(right);
  if (a.runnable_rank != b.runnable_rank) return a.runnable_rank < b.runnable_rank;
  if (a.bounded_service_rank != b.bounded_service_rank) return a.bounded_service_rank < b.bounded_service_rank;
  if (a.fairness_rank != b.fairness_rank) return a.fairness_rank < b.fairness_rank;
  if (a.target_critical_rank != b.target_critical_rank) return a.target_critical_rank < b.target_critical_rank;
  if (a.newly_unblocked_rank != b.newly_unblocked_rank) return a.newly_unblocked_rank < b.newly_unblocked_rank;
  if (a.downstream_impact != b.downstream_impact) return a.downstream_impact > b.downstream_impact;
  if (a.trusted_coverage != b.trusted_coverage) return a.trusted_coverage > b.trusted_coverage;
  if (a.structural_cost != b.structural_cost) return a.structural_cost < b.structural_cost;
  if (a.age != b.age) return a.age > b.age;
  return a.canonical_item_id < b.canonical_item_id;
}

ScheduleDecisionKey decision_key(const AgendaItem& item, const ResearchSchedulingPolicy& policy) {
  ScheduleDecisionKey key;
  key.runnable_rank = item.readiness == AgendaReadiness::Ready ? 0 : 1;
  const bool verification_item = item.item_kind == AgendaItemKind::LemmaVerification ||
                                 item.item_kind == AgendaItemKind::ProofObligation;
  key.bounded_service_rank = policy.enable_fairness && policy.max_deferrals != 0 && verification_item &&
                             item.deferral_count >= policy.max_deferrals ? 0 : 1;
  key.target_critical_rank = item.relevance.target_critical ? 0 : 1;
  key.newly_unblocked_rank = item.relevance.newly_unblocked ? 0 : 1;
  key.downstream_impact = item.relevance.downstream_fanout + item.relevance.blocked_consumers;
  key.trusted_coverage = item.relevance.trusted_premise_coverage;
  key.structural_cost = item.resource_estimate.structural_budget;
  key.fairness_rank = policy.enable_fairness && item.age >= policy.fairness_age_threshold ? 0 : 1;
  key.age = item.age;
  key.canonical_item_id = item.agenda_item_id;
  return key;
}

}  // namespace

bool ResearchSchedulingPolicy::valid(std::string* reason) const {
  const auto reject = [&](const std::string& value) {
    if (reason) *reason = value;
    return false;
  };
  if (max_scheduler_iterations == 0) return reject("max_scheduler_iterations must be positive");
  if (max_agenda_items == 0) return reject("max_agenda_items must be positive");
  if (max_stall_iterations == 0) return reject("max_stall_iterations must be positive");
  if (scope_id.empty()) return reject("scope_id must be declared");
  return true;
}

std::string ResearchSchedulingPolicy::canonical() const {
  std::vector<std::string> fields = {
      std::to_string(max_scheduler_iterations), std::to_string(max_agenda_items),
      std::to_string(max_stall_iterations), std::to_string(fairness_age_threshold),
      std::to_string(max_deferrals), enable_fairness ? "fairness" : "no_fairness",
      schedule_verification_tasks ? "schedule_verification" : "no_verification",
      allow_goal_tasks ? "goal_tasks" : "no_goal_tasks", allow_lemma_tasks ? "lemma_tasks" : "no_lemma_tasks",
      allow_frontier_tasks ? "frontier_tasks" : "no_frontier_tasks", allow_reuse_tasks ? "reuse_tasks" : "no_reuse_tasks",
      allow_counterexample_tasks ? "counterexample_tasks" : "no_counterexample_tasks", scope_id,
      std::to_string(deterministic_seed)};
  if (enable_evidence_preserving_closure) fields.push_back("evidence_preserving_closure_v1");
  if (!allow_repair_tasks) fields.push_back("no_repair_tasks");
  return list("research_scheduling_policy", std::move(fields), false);
}

std::string ScheduleDecisionKey::canonical() const {
  return list("schedule_decision_key", {
      std::to_string(runnable_rank), std::to_string(bounded_service_rank),
      std::to_string(target_critical_rank),
      std::to_string(newly_unblocked_rank), std::to_string(downstream_impact),
      std::to_string(trusted_coverage), std::to_string(structural_cost),
      std::to_string(fairness_rank), std::to_string(age), canonical_item_id}, false);
}

std::string ScheduleDecision::canonical() const {
  return list("schedule_decision", {
      std::to_string(sequence), selected_item_id, to_string(item_kind), to_string(readiness),
      key.canonical(), selected ? "selected" : "not_selected",
      values("rationale", rationale, [](const auto& value) { return value; }, false),
      values("causal_changes", causal_changes, [](const auto& value) { return value; }, false)}, false);
}

std::string AgendaReadinessTransition::canonical() const {
  return list("agenda_readiness_transition", {
      agenda_item_id, to_string(before), to_string(after), cause}, false);
}

ResearchAgenda ResearchScheduler::build_agenda(const ResearchState& state,
                                               const ResearchFrontier& frontier,
                                               const LemmaRepository& repository,
                                               const ResearchSchedulingPolicy& policy) const {
  ResearchAgenda agenda;
  add_goal_items(agenda, state, policy);
  add_lemma_items(agenda, state, repository, policy);
  add_obligation_items(agenda, state);
  add_repair_items(agenda, state);
  add_frontier_items(agenda, state, frontier, policy);

  if (agenda.items().size() > policy.max_agenda_items) {
    auto& items = agenda.items_mutable();
    std::stable_sort(items.begin(), items.end(), [&](const auto& left, const auto& right) {
      return better(left, right, policy);
    });
    auto& metrics = agenda.metrics_mutable();
    metrics.items_pruned += items.size() - policy.max_agenda_items;
    items.resize(policy.max_agenda_items);
  }
  finalize_metrics(agenda, state, frontier, repository);
  return agenda;
}

ResearchAgenda ResearchScheduler::update_agenda(const ResearchAgenda& previous,
                                                const ResearchState& state,
                                                const ResearchFrontier& frontier,
                                                const LemmaRepository& repository,
                                                const ResearchSchedulingPolicy& policy) const {
  auto current = build_agenda(state, frontier, repository, policy);
  for (auto& item : current.items_mutable()) {
    const auto* old = previous.find_identity(item.canonical_identity);
    if (!old) continue;
    item.age = old->age + 1;
    item.deferral_count = std::min(policy.max_deferrals, old->deferral_count + 1);
    if (old->readiness != item.readiness) {
      if (old->readiness == AgendaReadiness::Suspended && item.readiness == AgendaReadiness::Ready) {
        item.relevance.newly_unblocked = true;
        item.causal_trigger = "suspended task resumed after visible dependency/state change";
      } else if (old->readiness != AgendaReadiness::Ready && item.readiness == AgendaReadiness::Ready) {
        item.relevance.newly_unblocked = true;
        if (!item.dependency_ids.empty()) {
          item.causal_trigger = "dependency became available or trusted in the production repository";
        } else {
          item.causal_trigger = "production state made the task READY";
        }
      } else if (item.readiness == AgendaReadiness::Invalidated) {
        item.causal_trigger = "dependency invalidation made the consumer stale";
      }
    }
    item.refresh_id();
  }
  current.refresh_id();
  return current;
}

ScheduleSelectionResult ResearchScheduler::select_next(const ResearchAgenda& agenda,
                                                        const ResearchSchedulingPolicy& policy) const {
  ScheduleSelectionResult result;
  std::vector<const AgendaItem*> candidates;
  for (const auto& item : agenda.items()) {
    if (item.readiness == AgendaReadiness::Ready && allowed_kind(item.item_kind, policy)) {
      candidates.push_back(&item);
    }
  }
  if (candidates.empty()) {
    result.reason = agenda.items().empty() ? "agenda is empty" :
                    "no runnable READY agenda item remains; blocked/open items are preserved";
    return result;
  }
  std::sort(candidates.begin(), candidates.end(), [&](const auto* left, const auto* right) {
    return better(*left, *right, policy);
  });
  const auto& item = *candidates.front();
  result.selected = true;
  result.decision.selected_item_id = item.agenda_item_id;
  result.decision.item_kind = item.item_kind;
  result.decision.readiness = item.readiness;
  result.decision.key = decision_key(item, policy);
  result.decision.selected = true;
  result.decision.rationale = {
      "READY items precede blocked/open items",
      item.relevance.target_critical ? "target-critical structural relevance" : "declared structural relevance",
      "downstream impact=" + std::to_string(result.decision.key.downstream_impact),
      "trusted-premise coverage=" + std::to_string(result.decision.key.trusted_coverage),
      "bounded structural cost=" + std::to_string(result.decision.key.structural_cost),
      "canonical agenda item tie-break=" + item.agenda_item_id};
  if (result.decision.key.fairness_rank == 0) {
    result.decision.rationale.push_back("fairness promotion after deterministic age threshold");
  }
  if (!item.causal_trigger.empty()) result.decision.causal_changes.push_back(item.causal_trigger);
  result.reason = "selected next READY item by structured deterministic key";
  return result;
}

std::vector<AgendaReadinessTransition> ResearchScheduler::readiness_transitions(
    const ResearchAgenda& previous, const ResearchAgenda& current) const {
  std::vector<AgendaReadinessTransition> result;
  for (const auto& item : current.items()) {
    const auto* old = previous.find_identity(item.canonical_identity);
    if (old && old->readiness != item.readiness) {
      result.push_back({item.agenda_item_id, old->readiness, item.readiness,
                        item.causal_trigger.empty() ? "production state changed" : item.causal_trigger});
    }
  }
  std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
    return left.agenda_item_id < right.agenda_item_id;
  });
  return result;
}

}  // namespace opforge::research::v3
