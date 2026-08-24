#include "opforge/research/v3/lifecycle.hpp"

#include "opforge/research/v3/dependency_closure.hpp"

#include "opforge/verification/layer19.hpp"

#include <algorithm>
#include <functional>
#include <sstream>

namespace opforge::research::v3 {
namespace {

template <typename T>
bool contains_id(const std::vector<T>& values, const StableId& id) {
  return std::any_of(values.begin(), values.end(), [&](const auto& value) { return value == id; });
}

bool contains_dependency(const std::vector<StableId>& dependencies, const StableId& id) {
  return contains_id(dependencies, id);
}

bool contains_canonical(const std::vector<semantic::Judgment>& values, const std::string& canonical) {
  return std::any_of(values.begin(), values.end(), [&](const auto& value) {
    return value.canonical() == canonical;
  });
}

bool terminal(ResearchTermination value) {
  return value == ResearchTermination::Proved || value == ResearchTermination::Falsified ||
         value == ResearchTermination::InvalidProblem || value == ResearchTermination::ResourceBudgetEnded;
}

GoalRecord* find_goal(ResearchState& state, const StableId& id) {
  auto find = [&](auto& goals) -> GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) { return goal.stable_id == id; });
    return it == goals.end() ? nullptr : &*it;
  };
  if (auto* goal = find(state.active_goals)) return goal;
  if (auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

void remove_goal(std::vector<GoalRecord>& goals, const StableId& id, GoalRecord* removed) {
  const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) { return goal.stable_id == id; });
  if (it != goals.end()) {
    if (removed) *removed = *it;
    goals.erase(it);
  }
}

bool set_goal_status(ResearchState& state, const StableId& id, GoalStatus status,
                     std::vector<StableId> evidence_refs = {}, std::string reason = {}) {
  GoalRecord goal;
  bool found = false;
  remove_goal(state.active_goals, id, &goal);
  if (!goal.stable_id.empty()) found = true;
  if (!found) {
    remove_goal(state.solved_goals, id, &goal);
    if (!goal.stable_id.empty()) found = true;
  }
  if (!found) {
    remove_goal(state.unresolved_goals, id, &goal);
    if (!goal.stable_id.empty()) found = true;
  }
  if (!found) return false;
  goal.status = status;
  goal.evidence_refs.insert(goal.evidence_refs.end(), evidence_refs.begin(), evidence_refs.end());
  goal.reason = std::move(reason);
  if (status == GoalStatus::SolvedStructurally || status == GoalStatus::Proved ||
      status == GoalStatus::Falsified) {
    state.solved_goals.push_back(std::move(goal));
  } else if (status == GoalStatus::Unresolved || status == GoalStatus::Unsupported ||
             status == GoalStatus::Invalidated) {
    state.unresolved_goals.push_back(std::move(goal));
  } else {
    state.active_goals.push_back(std::move(goal));
  }
  return true;
}

void refresh_resource_views(ResearchState& state) {
  state.resources.active_goals = state.active_goals.size();
  state.resources.proof_obligations = state.open_proof_obligations.size();
}

bool validate_exact_counterexample_feedback(const ResearchState& state, const GoalRecord& goal,
                                            VerificationFeedback& feedback, std::string* reason) {
  if (!feedback.verification_request.has_value() || !feedback.verification_certificate.has_value()) {
    if (reason) *reason = "falsification requires a Layer-19 request and certificate";
    return false;
  }

  auto& request = *feedback.verification_request;
  auto& certificate = *feedback.verification_certificate;
  if (request.id.empty() || request.obligation_id.empty() || certificate.id.empty()) {
    if (reason) *reason = "falsification request/certificate identities are required";
    return false;
  }
  if (request.target.canonical() != goal.judgment.canonical()) {
    if (reason) *reason = "falsification certificate target does not match the goal";
    return false;
  }
  if (request.context.canonical() != state.problem.context.canonical() ||
      request.regime.canonical() != state.problem.context.active_regime.canonical()) {
    if (reason) *reason = "falsification certificate context or regime does not match the state";
    return false;
  }
  if (certificate.obligation_id != request.obligation_id ||
      certificate.context_digest != request.context.id ||
      certificate.regime_digest != request.regime.id) {
    if (reason) *reason = "falsification certificate linkage does not match its request";
    return false;
  }
  if ((certificate.result != verification::VerificationResultKind::CounterexampleFound &&
       certificate.result != verification::VerificationResultKind::Refuted) ||
      certificate.counterexample_kind != verification::CounterexampleKind::Exact ||
      certificate.validity == verification::CertificateValidity::Invalidated) {
    if (reason) *reason = "falsification requires a non-invalidated exact counterexample certificate";
    return false;
  }

  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(
      certificate, request, state.problem.theory);
  if (!replay.valid || replay.replayed.validity != verification::CertificateValidity::Valid ||
      (replay.replayed.result != verification::VerificationResultKind::CounterexampleFound &&
       replay.replayed.result != verification::VerificationResultKind::Refuted) ||
      replay.replayed.counterexample_kind != verification::CounterexampleKind::Exact) {
    if (reason) *reason = replay.reason.empty() ? "falsification certificate replay failed" : replay.reason;
    return false;
  }
  certificate = replay.replayed;
  return true;
}

bool all_goals_proved(const ResearchState& state) {
  bool required_goal_seen = false;
  const auto optional_child = [](const GoalRecord& goal) {
    return !goal.parent_goal_id.empty() &&
           goal.parent_aggregation == GoalDependencyAggregation::Optional;
  };
  for (const auto* goals : {&state.active_goals, &state.unresolved_goals}) {
    for (const auto& goal : *goals) {
      if (optional_child(goal)) continue;
      return false;
    }
  }
  for (const auto& goal : state.solved_goals) {
    if (optional_child(goal)) continue;
    required_goal_seen = true;
    if (goal.status != GoalStatus::Proved) return false;
  }
  return required_goal_seen;
}

std::size_t expression_depth(const semantic::ExpressionPtr& expression) {
  if (!expression) return 0;
  std::size_t result = 1;
  for (const auto& child : expression->children)
    result = std::max(result, 1 + expression_depth(child));
  return result;
}

bool structural_parent_target(const semantic::Judgment& judgment) {
  return !judgment.operands.empty() && expression_depth(judgment.operands.front()) > 1;
}

void update_termination(ResearchState& state) {
  if (state.termination == ResearchTermination::UnsupportedLanguage ||
      state.termination == ResearchTermination::InvalidProblem ||
      state.termination == ResearchTermination::ResourceBudgetEnded) return;
  if (all_goals_proved(state)) state.termination = ResearchTermination::Proved;
  else if (std::any_of(state.solved_goals.begin(), state.solved_goals.end(),
                       [](const auto& goal) { return goal.status == GoalStatus::Falsified; })) {
    state.termination = ResearchTermination::Falsified;
  } else if (state.active_goals.empty() && !state.unresolved_goals.empty()) {
    state.termination = ResearchTermination::UnresolvedOpen;
  } else if (state.termination == ResearchTermination::UnresolvedOpen) {
    state.termination = ResearchTermination::Active;
  }
}

bool budget_would_end(const ResearchState& state, const TransitionCommand& command, std::string* reason) {
  const auto& budget = state.problem.scope.resources;
  if (budget.max_transitions != 0 && state.resources.transitions + 1 > budget.max_transitions) {
    if (reason) *reason = "transition budget ended";
    return true;
  }
  if (budget.max_generated_states != 0 && state.resources.generated_states + 1 > budget.max_generated_states) {
    if (reason) *reason = "generated-state budget ended";
    return true;
  }
  if (budget.max_active_goals != 0 && command.kind == TransitionKind::AddSubgoal &&
      state.resources.active_goals + 1 > budget.max_active_goals) {
    if (reason) *reason = "active-goal budget ended";
    return true;
  }
  if (budget.max_proof_obligations != 0 && command.kind == TransitionKind::RecordOpenObligation &&
      state.resources.proof_obligations + 1 > budget.max_proof_obligations) {
    if (reason) *reason = "proof-obligation budget ended";
    return true;
  }
  if (budget.max_verification_requests != 0 && command.kind == TransitionKind::RecordVerificationFeedback &&
      state.resources.verification_requests + 1 > budget.max_verification_requests) {
    if (reason) *reason = "verification-request budget ended";
    return true;
  }
  if (budget.max_strategy_attempts != 0 && command.kind == TransitionKind::RecordStrategyAttempt &&
      state.resources.strategy_attempts + 1 > budget.max_strategy_attempts) {
    if (reason) *reason = "strategy-attempt budget ended";
    return true;
  }
  if (budget.max_strategy_attempts != 0 && command.kind == TransitionKind::ConsumeResources &&
      state.resources.strategy_attempts + command.resources.strategy_attempts > budget.max_strategy_attempts) {
    if (reason) *reason = "strategy-attempt budget ended";
    return true;
  }
  if (budget.max_structural_budget != 0 &&
      state.resources.consumed_structural_budget + command.resources.consumed_structural_budget >
          budget.max_structural_budget) {
    if (reason) *reason = "structural verification budget ended";
    return true;
  }
  if (budget.max_verification_budget != 0 &&
      state.resources.consumed_verification_budget + command.resources.consumed_verification_budget >
          budget.max_verification_budget) {
    if (reason) *reason = "verification budget ended";
    return true;
  }
  return false;
}

TransitionResult rejected(const ResearchState& input, TransitionStatus status, std::string reason) {
  TransitionResult result;
  result.status = status;
  result.reason = std::move(reason);
  result.state = input;
  return result;
}

TransitionResult apply_command(const ResearchState& input, TransitionCommand command) {
  ResearchState state = input;
  state.refresh_id();
  if (terminal(state.termination)) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                   "research state is terminal");
  std::string budget_reason;
  if (budget_would_end(state, command, &budget_reason)) {
    state.termination = ResearchTermination::ResourceBudgetEnded;
    state.refresh_id();
    return rejected(state, TransitionStatus::ResourceBudgetEnded, std::move(budget_reason));
  }

  switch (command.kind) {
    case TransitionKind::AddSubgoal: {
      if (!command.goal || command.goal->stable_id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                               "subgoal identity is required");
      if (command.goal->status != GoalStatus::Active) return rejected(state, TransitionStatus::EpistemicViolation,
                                                                         "new subgoal must start ACTIVE");
      if (find_goal(state, command.goal->stable_id)) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                       "duplicate goal identity");
      if (contains_canonical(state.forbidden_assumptions, command.goal->judgment.canonical())) {
        return rejected(state, TransitionStatus::EpistemicViolation,
                        "forbidden assumption cannot become an active goal premise");
      }
      state.active_goals.push_back(*command.goal);
      state.provenance_graph.add_node({"", TraceNodeKind::Goal, command.goal->stable_id});
      state.provenance_graph.add_edge({"", state.problem.stable_id, command.goal->stable_id,
                                       TraceEdgeKind::GeneratedFrom});
      break;
    }
    case TransitionKind::RecordGoalDependency: {
      auto* goal = find_goal(state, command.target_id);
      if (!goal || command.dependencies.size() != 1 || command.dependencies.front().empty()) {
        return rejected(state, TransitionStatus::InvalidPrerequisite,
                        "goal and one typed dependency identity are required");
      }
      const auto& dependency = command.dependencies.front();
      if (contains_dependency(goal->dependencies, dependency)) {
        return rejected(state, TransitionStatus::InvalidPrerequisite,
                        "goal dependency is already recorded");
      }
      const auto previous_goal_id = goal->stable_id;
      goal->dependencies.push_back(dependency);
      std::sort(goal->dependencies.begin(), goal->dependencies.end());
      goal->refresh_id();
      state.provenance_graph.add_node({"", TraceNodeKind::Goal, goal->stable_id});
      state.provenance_graph.add_edge({"", previous_goal_id, goal->stable_id,
                                       TraceEdgeKind::DependsOn});
      state.provenance_graph.add_edge({"", goal->stable_id, dependency,
                                       TraceEdgeKind::DependsOn});
      break;
    }
    case TransitionKind::RecordStructuralSolution: {
      auto* goal = find_goal(state, command.target_id);
      if (!goal) return rejected(state, TransitionStatus::InvalidPrerequisite, "goal does not exist");
      if (goal->status != GoalStatus::Active) return rejected(state, TransitionStatus::EpistemicViolation,
                                                               "only ACTIVE goals may receive structural solutions");
      if (command.dependencies.empty() && command.target_id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                                        "structural solution target is required");
      if (!set_goal_status(state, command.target_id, GoalStatus::SolvedStructurally,
                           command.dependencies, "structural solution recorded; proof is still pending")) {
        return rejected(state, TransitionStatus::InvalidPrerequisite, "goal transition failed");
      }
      break;
    }
    case TransitionKind::RecordOpenObligation: {
      if (!command.obligation || command.obligation->id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                                    "proof obligation identity is required");
      if (state.open_proof_obligations.end() != std::find_if(state.open_proof_obligations.begin(),
                                                              state.open_proof_obligations.end(),
                                                              [&](const auto& item) { return item.id == command.obligation->id; })) {
        return rejected(state, TransitionStatus::InvalidPrerequisite, "duplicate proof obligation");
      }
      if (!command.target_id.empty() && !find_goal(state, command.target_id)) {
        return rejected(state, TransitionStatus::InvalidPrerequisite, "obligation target goal does not exist");
      }
      state.open_proof_obligations.push_back(*command.obligation);
      if (!command.target_id.empty()) set_goal_status(state, command.target_id, GoalStatus::ProofPending, {},
                                                       "open proof obligation recorded");
      break;
    }
    case TransitionKind::AttachProofPlan: {
      if (!command.proof_plan || command.proof_plan->stable_id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                                           "proof plan identity is required");
      if (!find_goal(state, command.target_id)) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                "proof plan target goal does not exist");
      state.proof_plans.push_back(*command.proof_plan);
      set_goal_status(state, command.target_id, GoalStatus::ProofPending, {}, "proof plan attached");
      break;
    }
    case TransitionKind::RecordVerificationFeedback: {
      if (!command.feedback || command.feedback->stable_id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                                      "verification feedback identity is required");
      if (!command.feedback->safe_for_discovery()) {
        return rejected(state, TransitionStatus::EpistemicViolation,
                        "verification feedback contains evaluator-only metadata");
      }
      auto* target_goal = command.target_id.empty() ? nullptr : find_goal(state, command.target_id);
      if (!command.target_id.empty() && !target_goal) {
        return rejected(state, TransitionStatus::InvalidPrerequisite, "feedback target goal does not exist");
      }
      if (command.feedback->kind == VerificationFeedbackKind::ObligationDischarged) {
        const auto obligation = std::find_if(state.open_proof_obligations.begin(),
                                             state.open_proof_obligations.end(),
                                             [&](const auto& item) {
                                               return item.id == command.feedback->obligation_id;
                                             });
        const bool has_plan = std::any_of(state.proof_plans.begin(), state.proof_plans.end(),
                                          [&](const auto& plan) {
                                            return !plan.invalidated &&
                                                   std::find(plan.obligation_ids.begin(), plan.obligation_ids.end(),
                                                             command.feedback->obligation_id) != plan.obligation_ids.end();
                                          });
        if (obligation == state.open_proof_obligations.end() || !has_plan) {
          return rejected(state, TransitionStatus::EpistemicViolation,
                          "a discharged obligation requires its matching open obligation and proof plan");
        }
        if ((!command.feedback->context.id.empty() &&
             command.feedback->context.canonical() != state.problem.context.canonical()) ||
            (!command.feedback->regime.id.empty() &&
             command.feedback->regime.canonical() != state.problem.context.active_regime.canonical())) {
          return rejected(state, TransitionStatus::EpistemicViolation,
                          "discharged verification context or regime does not match the active goal");
        }
        if (target_goal && obligation->target.canonical() != target_goal->judgment.canonical()) {
          return rejected(state, TransitionStatus::EpistemicViolation,
                          "discharged obligation target does not match the active goal");
        }
        if (command.feedback->verification_request.has_value() &&
            (!target_goal || command.feedback->verification_request->target.canonical() !=
                                  target_goal->judgment.canonical())) {
          return rejected(state, TransitionStatus::EpistemicViolation,
                          "discharged verification request target does not match the active goal");
        }
        if (!command.target_id.empty()) set_goal_status(state, command.target_id, GoalStatus::Proved,
                                                         {command.feedback->stable_id}, "verification discharged");
        state.open_proof_obligations.erase(
            std::remove_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                           [&](const auto& item) { return item.id == command.feedback->obligation_id; }),
            state.open_proof_obligations.end());
      } else if (command.feedback->kind == VerificationFeedbackKind::CounterexampleFound) {
        std::string reason;
        if (!target_goal || !validate_exact_counterexample_feedback(state, *target_goal, *command.feedback, &reason)) {
          return rejected(state, TransitionStatus::EpistemicViolation, std::move(reason));
        }
        set_goal_status(state, command.target_id, GoalStatus::Falsified,
                        {command.feedback->stable_id}, "replay-valid exact counterexample certificate recorded");
      } else if (command.feedback->kind == VerificationFeedbackKind::UnsupportedFormalFragment) {
        if (command.feedback->allow_bounded_continuation) {
          if (!command.target_id.empty()) set_goal_status(state, command.target_id, GoalStatus::Unresolved,
                                                           {command.feedback->stable_id},
                                                           "unsupported fragment isolated for bounded continuation");
        } else {
          if (!command.target_id.empty()) set_goal_status(state, command.target_id, GoalStatus::Unsupported,
                                                           {command.feedback->stable_id}, "verification fragment unsupported");
          state.termination = ResearchTermination::UnsupportedLanguage;
        }
      }
      state.evidence.push_back(*command.feedback);
      break;
    }
    case TransitionKind::RecordFailure: {
      if (!command.failure) return rejected(state, TransitionStatus::InvalidPrerequisite, "failure record is required");
      auto failure = *command.failure;
      if (failure.state_id.empty()) failure.state_id = state.stable_id;
      if (failure.stable_id.empty()) failure.refresh_id();
      state.failure_memory.remember(std::move(failure));
      break;
    }
    case TransitionKind::RecordStrategyAttempt: {
      if (!command.strategy_attempt || command.strategy_attempt->stable_id.empty()) {
        return rejected(state, TransitionStatus::InvalidPrerequisite,
                        "strategy attempt identity is required");
      }
      const auto duplicate = std::any_of(state.attempted_strategies.begin(), state.attempted_strategies.end(),
                                         [&](const auto& item) { return item.stable_id == command.strategy_attempt->stable_id; });
      if (duplicate) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                     "duplicate strategy attempt");
      state.attempted_strategies.push_back(*command.strategy_attempt);
      state.provenance_graph.add_node({"", TraceNodeKind::StrategyAttempt,
                                       command.strategy_attempt->stable_id});
      break;
    }
    case TransitionKind::AcceptVerifiedLemma: {
      if (!command.lemma || command.lemma->stable_id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                                                "lemma identity is required");
      if (command.lemma->evidence_refs.empty()) return rejected(state, TransitionStatus::EpistemicViolation,
                                                                 "trusted lemma requires verification evidence");
      if (command.lemma->invalidated ||
          std::any_of(command.lemma->dependencies.begin(), command.lemma->dependencies.end(),
                      [&](const auto& id) { return contains_id(state.invalidated_dependencies, id); })) {
        return rejected(state, TransitionStatus::EpistemicViolation, "invalidated dependency cannot be trusted");
      }
      state.accepted_derived_lemmas.push_back(*command.lemma);
      state.trusted_knowledge_references.push_back(command.lemma->stable_id);
      break;
    }
    case TransitionKind::RecordLemmaCandidate: {
      if (!command.lemma_record || command.lemma_record->lemma_id.empty()) {
        return rejected(state, TransitionStatus::InvalidPrerequisite,
                        "lemma candidate identity is required");
      }
      std::string reason;
      if (!state.lemma_repository.record_candidate(*command.lemma_record, &reason)) {
        return rejected(state, TransitionStatus::InvalidPrerequisite, std::move(reason));
      }
      state.provenance_graph.add_node({"", TraceNodeKind::Lemma, command.lemma_record->lemma_id});
      state.provenance_graph.add_edge({"", command.lemma_record->origin_state_id,
                                       command.lemma_record->lemma_id, TraceEdgeKind::GeneratedFrom});
      for (const auto& dependency : command.lemma_record->dependencies) {
        state.provenance_graph.add_edge({"", dependency.dependency_id,
                                         command.lemma_record->lemma_id, TraceEdgeKind::DependsOn});
      }
      break;
    }
    case TransitionKind::PromoteLemma: {
      if (command.target_id.empty() || !command.promotion_evidence) {
        return rejected(state, TransitionStatus::InvalidPrerequisite,
                        "lemma promotion identity and evidence are required");
      }
      const auto promoted = state.lemma_repository.promote_verified(
          command.target_id, *command.promotion_evidence, state.problem.theory);
      if (!promoted.accepted) {
        return rejected(state, TransitionStatus::EpistemicViolation, promoted.reason);
      }
      const auto& promoted_lemma = promoted.lemma;
      if (std::none_of(state.accepted_derived_lemmas.begin(), state.accepted_derived_lemmas.end(),
                       [&](const auto& item) { return item.stable_id == promoted_lemma.lemma_id; })) {
        DerivedLemma compatibility;
        compatibility.stable_id = promoted_lemma.lemma_id;
        compatibility.statement = promoted_lemma.statement;
        for (const auto& dependency : promoted_lemma.dependencies) compatibility.dependencies.push_back(dependency.dependency_id);
        compatibility.evidence_refs = promoted_lemma.verification_certificate_ids;
        compatibility.route = command.promotion_evidence->route;
        state.accepted_derived_lemmas.push_back(std::move(compatibility));
      }
      if (!contains_id(state.trusted_knowledge_references, promoted_lemma.lemma_id)) {
        state.trusted_knowledge_references.push_back(promoted_lemma.lemma_id);
      }
      state.provenance_graph.add_node({"", TraceNodeKind::VerificationCertificate,
                                       promoted_lemma.lemma_id});
      state.provenance_graph.add_edge({"", promoted_lemma.lemma_id,
                                       promoted_lemma.lemma_id, TraceEdgeKind::ProvedBy});
      break;
    }
    case TransitionKind::RecordLemmaReuse: {
      if (command.target_id.empty() || !command.lemma_consumer) {
        return rejected(state, TransitionStatus::InvalidPrerequisite,
                        "lemma reuse identity and consumer are required");
      }
      std::vector<StableId> visible_assumptions;
      for (const auto& assumption : state.problem.context.assumptions) visible_assumptions.push_back(assumption.id);
      const auto reused = state.lemma_repository.record_reuse(
          command.target_id, state.problem.context, state.problem.context.active_regime,
          visible_assumptions, command.lemma_consumer->branch_scope, *command.lemma_consumer);
      if (!reused.accepted) return rejected(state, TransitionStatus::EpistemicViolation, reused.reason);
      // Reuse is a causal transition, not merely an audit log entry. Remove
      // the consumed trusted premise from matching consumer goals so the
      // scheduler can observe that those goals are unblocked. This never
      // marks a goal proved; proof closure still requires verification.
      if (!command.lemma_consumer->goal_id.empty()) {
        if (auto* consumer_goal = find_goal(state, command.lemma_consumer->goal_id)) {
          consumer_goal->dependencies.erase(
              std::remove(consumer_goal->dependencies.begin(), consumer_goal->dependencies.end(),
                          command.target_id),
              consumer_goal->dependencies.end());
          if (consumer_goal->status == GoalStatus::Active && consumer_goal->dependencies.empty()) {
            consumer_goal->reason = "trusted lemma reuse removed one required premise; verification remains open";
          }
        }
      }
      state.provenance_graph.add_edge({"", command.target_id,
                                       command.lemma_consumer->goal_id, TraceEdgeKind::Reuses});
      break;
    }
    case TransitionKind::RecordRepairAction: {
      if (!command.repair_action || command.repair_action->stable_id.empty()) {
        return rejected(state, TransitionStatus::InvalidPrerequisite, "repair action identity is required");
      }
      const auto& action = *command.repair_action;
      const auto existing = std::find_if(state.repair_history.begin(), state.repair_history.end(),
                                         [&](const auto& item) {
                                           return item.identity_canonical() == action.identity_canonical();
                                         });
      if (existing != state.repair_history.end()) {
        auto pending = std::find_if(state.pending_repairs.begin(), state.pending_repairs.end(),
                                    [&](const auto& item) {
                                      return item.identity_canonical() == action.identity_canonical();
                                    });
        if (pending != state.pending_repairs.end() && action.readiness != ProofRepairReadiness::Planned &&
            action.readiness != ProofRepairReadiness::Ready) {
          if (action.readiness == ProofRepairReadiness::Completed ||
              action.readiness == ProofRepairReadiness::Suppressed ||
              action.readiness == ProofRepairReadiness::Invalidated) {
            state.pending_repairs.erase(pending);
          } else {
            *pending = action;
          }
        }
        break;
      }
      state.repair_history.push_back(action);
      if (action.readiness != ProofRepairReadiness::Completed &&
          action.readiness != ProofRepairReadiness::Suppressed &&
          action.readiness != ProofRepairReadiness::Invalidated) {
        state.pending_repairs.push_back(action);
      }
      ++state.repair_resources.repair_plans_created;
      break;
    }
    case TransitionKind::InvalidateDependency: {
      if (command.target_id.empty()) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                                      "dependency identity is required");
      const bool known = contains_id(state.trusted_knowledge_references, command.target_id) ||
                         state.lemma_repository.find(command.target_id) != nullptr ||
                         std::any_of(state.accepted_derived_lemmas.begin(), state.accepted_derived_lemmas.end(),
                                     [&](const auto& lemma) { return lemma.stable_id == command.target_id; });
      if (!known) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                  "only trusted dependencies may be invalidated");
      std::vector<StableId> invalidated_ids{command.target_id};
      if (!state.lemma_repository.empty()) {
        const auto repository_invalidated = state.lemma_repository.invalidate(command.target_id);
        invalidated_ids.insert(invalidated_ids.end(), repository_invalidated.begin(), repository_invalidated.end());
      }
      std::sort(invalidated_ids.begin(), invalidated_ids.end());
      invalidated_ids.erase(std::unique(invalidated_ids.begin(), invalidated_ids.end()), invalidated_ids.end());
      for (const auto& invalidated_id : invalidated_ids) {
        if (!contains_id(state.invalidated_dependencies, invalidated_id)) {
          state.invalidated_dependencies.push_back(invalidated_id);
        }
      }
      for (auto& conjecture : state.generated_conjectures) {
        if (std::any_of(invalidated_ids.begin(), invalidated_ids.end(), [&](const auto& id) {
              return contains_dependency(conjecture.dependencies, id);
            })) conjecture.status = ConjectureStatus::InvalidatedByDependency;
      }
      for (auto& lemma : state.accepted_derived_lemmas) {
        if (std::any_of(invalidated_ids.begin(), invalidated_ids.end(), [&](const auto& id) {
              return lemma.stable_id == id || contains_dependency(lemma.dependencies, id);
            })) lemma.invalidated = true;
      }
      for (auto& plan : state.proof_plans) {
        if (std::any_of(invalidated_ids.begin(), invalidated_ids.end(), [&](const auto& id) {
              return plan.stable_id == id || contains_dependency(plan.dependencies, id);
            })) plan.invalidated = true;
      }
      std::vector<StableId> dependent_goal_ids;
      for (const auto* goals : {&state.active_goals, &state.solved_goals, &state.unresolved_goals}) {
        for (const auto& goal : *goals) {
          if (std::any_of(invalidated_ids.begin(), invalidated_ids.end(), [&](const auto& id) {
                return contains_dependency(goal.dependencies, id);
              })) dependent_goal_ids.push_back(goal.stable_id);
        }
      }
      for (const auto& goal_id : dependent_goal_ids) {
        set_goal_status(state, goal_id, GoalStatus::Invalidated, {}, "dependency invalidated");
      }
      state.provenance_graph.add_node({"", TraceNodeKind::FailureRecord, command.target_id});
      for (const auto& conjecture : state.generated_conjectures) {
        if (conjecture.status == ConjectureStatus::InvalidatedByDependency) {
          state.provenance_graph.add_edge({"", conjecture.stable_id, command.target_id,
                                           TraceEdgeKind::InvalidatedBy});
        }
      }
      break;
    }
    case TransitionKind::ConsumeResources: {
      state.resources.consumed_structural_budget += command.resources.consumed_structural_budget;
      state.resources.consumed_verification_budget += command.resources.consumed_verification_budget;
      state.resources.runtime_ms += command.resources.runtime_ms;
      state.resources.strategy_attempts += command.resources.strategy_attempts;
      break;
    }
  }

  refresh_resource_views(state);
  if (command.kind == TransitionKind::RecordVerificationFeedback) ++state.resources.verification_requests;
  if (command.kind == TransitionKind::RecordStrategyAttempt) ++state.resources.strategy_attempts;
  ++state.resources.transitions;
  ++state.resources.generated_states;
  update_termination(state);

  TransitionRecord record;
  record.sequence = state.transition_log.size();
  record.before_state_id = input.stable_id;
  record.command = std::move(command);
  state.transition_log.push_back(std::move(record));
  state.refresh_id();
  // A failure blocks an exact repeat from the state produced by recording it,
  // not from the pre-transition snapshot. Re-anchor the failure after the
  // transition has its first deterministic identity, then refresh once more.
  // Replay executes this same sequence and therefore preserves the anchor.
  if (state.transition_log.back().command.kind == TransitionKind::RecordFailure &&
      state.transition_log.back().command.failure) {
    const auto command_failure_id = state.transition_log.back().command.failure->stable_id;
    for (auto& failure : state.failure_memory.records) {
      if (failure.stable_id == command_failure_id) {
        failure.state_id = state.stable_id;
        failure.refresh_id();
        break;
      }
    }
    state.refresh_id();
  }
  state.transition_log.back().after_state_id = state.stable_id;

  TransitionResult result;
  result.status = TransitionStatus::Applied;
  result.state = std::move(state);
  return result;
}

}  // namespace

InitializationResult ResearchLifecycle::initialize(const ResearchProblem& problem) {
  InitializationResult result;
  result.validation = ResearchProblemValidator{}.validate(problem);
  result.state.problem = problem;
  if (result.state.problem.stable_id.empty()) result.state.problem.refresh_id();
  result.state.forbidden_assumptions = problem.knowledge.forbidden_assumptions;
  result.state.resources.generated_states = 1;
  result.state.resources.proof_obligations = problem.knowledge.open_obligations.size();
  result.state.open_proof_obligations = problem.knowledge.open_obligations;
  for (const auto& fact : problem.knowledge.axioms) {
    const auto id = fact.id.empty() ? semantic::deterministic_id("knowledge", fact.canonical()) : fact.id;
    result.state.trusted_knowledge_references.push_back(id);
  }
  for (const auto& fact : problem.knowledge.trusted_facts) {
    const auto id = fact.id.empty() ? semantic::deterministic_id("knowledge", fact.canonical()) : fact.id;
    result.state.trusted_knowledge_references.push_back(id);
  }
  for (const auto& fact : problem.knowledge.derived_trusted_facts) {
    const auto id = fact.id.empty() ? semantic::deterministic_id("knowledge", fact.canonical()) : fact.id;
    result.state.trusted_knowledge_references.push_back(id);
  }
  result.state.provenance_graph.add_node({"", TraceNodeKind::Problem, result.state.problem.stable_id});

  GoalRecord root;
  if (problem.question.target_judgment) root.judgment = *problem.question.target_judgment;
  else {
    root.judgment.context_id = problem.context.id;
    root.judgment.relation_name = std::string("research_question.") + to_string(problem.question.kind);
    root.judgment.legacy_payload = problem.question.subject;
    root.judgment.refresh_id();
  }
  std::vector<semantic::Judgment> declared_prerequisites;
  std::vector<GoalRecord> declared_consumers;
  std::vector<std::pair<std::string, GoalDependencyDeclaration>> declared_parent_edges;
  std::vector<std::pair<std::string, GoalDependencyAggregation>> shared_consumer_contracts;
  const auto dependency_identity = [&](const GoalDependencyDeclaration& dependency) {
    if (dependency.kind != GoalDependencyKind::SharedLemma)
      return dependency.prerequisite.id;
    LemmaRecord lemma;
    lemma.statement = dependency.prerequisite;
    lemma.context = problem.context;
    lemma.regime = problem.context.active_regime;
    for (const auto& assumption : problem.context.assumptions)
      lemma.assumption_scope.push_back(assumption.id);
    lemma.branch_scope = dependency.branch_scope.empty()
                               ? evidence_preserving_branch_scope(problem)
                               : dependency.branch_scope;
    lemma.refresh_id();
    return lemma.lemma_id;
  };
  for (const auto& dependency : problem.knowledge.goal_dependencies) {
    if (dependency.kind == GoalDependencyKind::VerificationPremise) continue;
    const auto id = dependency_identity(dependency);
    if (dependency.kind == GoalDependencyKind::SharedLemma)
      shared_consumer_contracts.push_back({dependency.consumer.canonical(), dependency.aggregation});
    if (dependency.kind == GoalDependencyKind::Decomposition &&
        dependency.consumer.canonical() == root.judgment.canonical()) {
      declared_parent_edges.push_back({dependency.prerequisite.canonical(), dependency});
    }
    if (dependency.consumer.canonical() == root.judgment.canonical()) {
      root.dependencies.push_back(id);
    } else {
      auto consumer = std::find_if(declared_consumers.begin(), declared_consumers.end(),
                                   [&](const auto& value) {
                                     return value.judgment.canonical() ==
                                            dependency.consumer.canonical();
                                   });
      if (consumer == declared_consumers.end()) {
        GoalRecord goal;
        goal.judgment = dependency.consumer;
        goal.reason = "explicit typed consumer declared by ResearchProblem";
        declared_consumers.push_back(std::move(goal));
        consumer = std::prev(declared_consumers.end());
      }
      consumer->dependencies.push_back(id);
    }
    if (dependency.kind == GoalDependencyKind::GoalPrerequisite &&
        std::none_of(declared_prerequisites.begin(), declared_prerequisites.end(),
                     [&](const auto& value) {
                       return value.canonical() == dependency.prerequisite.canonical();
                     })) {
      declared_prerequisites.push_back(dependency.prerequisite);
    }
  }
  std::sort(root.dependencies.begin(), root.dependencies.end());
  root.dependencies.erase(std::unique(root.dependencies.begin(), root.dependencies.end()),
                          root.dependencies.end());
  root.refresh_id();
  result.state.active_goals.push_back(root);
  for (auto& consumer : declared_consumers) {
    std::sort(consumer.dependencies.begin(), consumer.dependencies.end());
    consumer.dependencies.erase(
        std::unique(consumer.dependencies.begin(), consumer.dependencies.end()),
        consumer.dependencies.end());
    const auto shared_contract = std::find_if(
        shared_consumer_contracts.begin(), shared_consumer_contracts.end(),
        [&](const auto& contract) { return contract.first == consumer.judgment.canonical(); });
    if (structural_parent_target(root.judgment) &&
        shared_contract != shared_consumer_contracts.end()) {
      // Shared consumer declarations are explicit typed fan-out edges.  For a
      // structurally unresolved root, make their parent relationship visible
      // to the lifecycle; trust still requires the consumer's own proof.
      consumer.parent_goal_id = root.stable_id;
      consumer.parent_dependency_kind = GoalDependencyKind::SharedLemma;
      consumer.parent_aggregation = shared_contract->second;
    }
    consumer.refresh_id();
    result.state.active_goals.push_back(std::move(consumer));
  }
  for (const auto& prerequisite : declared_prerequisites) {
    GoalRecord goal;
    goal.judgment = prerequisite;
    goal.reason = "explicit typed prerequisite declared by ResearchProblem";
    const auto parent_edge = std::find_if(
        declared_parent_edges.begin(), declared_parent_edges.end(),
        [&](const auto& edge) { return edge.first == prerequisite.canonical(); });
    if (parent_edge != declared_parent_edges.end()) {
      goal.parent_goal_id = root.stable_id;
      goal.parent_dependency_kind = GoalDependencyKind::Decomposition;
      goal.parent_aggregation = parent_edge->second.aggregation;
    }
    goal.refresh_id();
    result.state.active_goals.push_back(goal);
  }
  result.state.resources.active_goals = result.state.active_goals.size();
  result.state.provenance_graph.add_node({"", TraceNodeKind::Goal, root.stable_id});
  result.state.provenance_graph.add_edge({"", result.state.problem.stable_id, root.stable_id,
                                          TraceEdgeKind::GeneratedFrom});
  for (std::size_t index = 1; index < result.state.active_goals.size(); ++index) {
    const auto& goal = result.state.active_goals[index];
    result.state.provenance_graph.add_node({"", TraceNodeKind::Goal, goal.stable_id});
    result.state.provenance_graph.add_edge({"", root.stable_id, goal.stable_id,
                                            TraceEdgeKind::DependsOn});
  }
  for (const auto& obligation : result.state.open_proof_obligations) {
    result.state.provenance_graph.add_node({"", TraceNodeKind::ProofPlan, obligation.id});
    result.state.provenance_graph.add_edge({"", root.stable_id, obligation.id, TraceEdgeKind::DependsOn});
  }
  if (result.validation.status == ValidationStatus::Invalid) result.state.termination = ResearchTermination::InvalidProblem;
  else if (result.validation.status == ValidationStatus::Unsupported) result.state.termination = ResearchTermination::UnsupportedLanguage;
  else if (result.validation.status == ValidationStatus::Unknown) result.state.termination = ResearchTermination::UnresolvedOpen;
  result.state.refresh_id();
  return result;
}

TransitionResult ResearchLifecycle::add_subgoal(const ResearchState& state, GoalRecord goal) {
  goal.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::AddSubgoal;
  command.goal = std::move(goal);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_goal_dependency(const ResearchState& state,
                                                           const StableId& goal_id,
                                                           StableId dependency_id) {
  TransitionCommand command;
  command.kind = TransitionKind::RecordGoalDependency;
  command.target_id = goal_id;
  command.dependencies = {std::move(dependency_id)};
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_structural_solution(const ResearchState& state, const StableId& goal_id,
                                                               std::vector<StableId> evidence_refs) {
  TransitionCommand command;
  command.kind = TransitionKind::RecordStructuralSolution;
  command.target_id = goal_id;
  command.dependencies = std::move(evidence_refs);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_open_obligation(const ResearchState& state, const StableId& goal_id,
                                                           semantic::ProofObligation obligation) {
  if (obligation.id.empty()) obligation.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::RecordOpenObligation;
  command.target_id = goal_id;
  command.obligation = std::move(obligation);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::attach_proof_plan(const ResearchState& state, const StableId& goal_id,
                                                      ProofPlanRecord proof_plan) {
  if (proof_plan.stable_id.empty()) proof_plan.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::AttachProofPlan;
  command.target_id = goal_id;
  command.proof_plan = std::move(proof_plan);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_verification_feedback(const ResearchState& state, const StableId& goal_id,
                                                                 VerificationFeedback feedback) {
  if (feedback.stable_id.empty()) feedback.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::RecordVerificationFeedback;
  command.target_id = goal_id;
  command.feedback = std::move(feedback);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_failure(const ResearchState& state, FailureRecord failure) {
  if (failure.stable_id.empty()) failure.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::RecordFailure;
  command.failure = std::move(failure);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_strategy_attempt(const ResearchState& state, StrategyAttempt attempt) {
  if (attempt.stable_id.empty()) attempt.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::RecordStrategyAttempt;
  command.strategy_attempt = std::move(attempt);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::accept_verified_lemma(const ResearchState& state, DerivedLemma lemma) {
  if (lemma.stable_id.empty()) lemma.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::AcceptVerifiedLemma;
  command.lemma = std::move(lemma);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_lemma_candidate(const ResearchState& state, LemmaRecord lemma) {
  if (lemma.context.id.empty()) lemma.context = state.problem.context;
  if (lemma.regime.id.empty()) lemma.regime = state.problem.context.active_regime;
  if (lemma.origin_state_id.empty()) lemma.origin_state_id = state.stable_id;
  if (lemma.statement.id.empty()) lemma.statement.refresh_id();
  if (lemma.lemma_id.empty()) lemma.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::RecordLemmaCandidate;
  command.lemma_record = std::move(lemma);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::promote_lemma(const ResearchState& state, const StableId& lemma_id,
                                                   LemmaPromotionEvidence evidence) {
  TransitionCommand command;
  command.kind = TransitionKind::PromoteLemma;
  command.target_id = lemma_id;
  command.promotion_evidence = std::move(evidence);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::record_lemma_reuse(const ResearchState& state, const StableId& lemma_id,
                                                        LemmaConsumerReference consumer) {
  if (consumer.state_id.empty()) consumer.state_id = state.stable_id;
  if (consumer.branch_scope.empty()) consumer.branch_scope = state.stable_id;
  TransitionCommand command;
  command.kind = TransitionKind::RecordLemmaReuse;
  command.target_id = lemma_id;
  command.lemma_consumer = std::move(consumer);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::materialize_ready_parent_obligation(
    const ResearchState& state, const StableId& parent_goal_id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(),
                                 [&](const auto& goal) { return goal.stable_id == parent_goal_id; });
    return it == goals.end() ? nullptr : &*it;
  };
  const GoalRecord* parent = find(state.active_goals);
  if (!parent) parent = find(state.solved_goals);
  if (!parent) parent = find(state.unresolved_goals);
  if (!parent) return rejected(state, TransitionStatus::InvalidPrerequisite,
                               "parent goal does not exist");
  const auto assessment = assess_parent_closure(state, *parent);
  if (!assessment.ready) return rejected(state, TransitionStatus::InvalidPrerequisite,
                                        "declared parent dependency closure is not ready");
  if (has_open_parent_obligation(state, *parent))
    return rejected(state, TransitionStatus::InvalidPrerequisite,
                    "parent proof obligation is already materialized");
  if (parent->status == GoalStatus::Proved || parent->status == GoalStatus::Falsified ||
      parent->status == GoalStatus::Invalidated || parent->status == GoalStatus::Unsupported)
    return rejected(state, TransitionStatus::InvalidPrerequisite,
                    "terminal parent cannot receive a closure obligation");
  return record_open_obligation(state, parent->stable_id,
                                make_parent_closure_obligation(state, *parent, assessment));
}

TransitionResult ResearchLifecycle::record_repair_action(const ResearchState& state, ProofRepairAction action) {
  if (action.stable_id.empty()) action.refresh_id();
  TransitionCommand command;
  command.kind = TransitionKind::RecordRepairAction;
  command.repair_action = std::move(action);
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::invalidate_dependency(const ResearchState& state, const StableId& dependency_id) {
  TransitionCommand command;
  command.kind = TransitionKind::InvalidateDependency;
  command.target_id = dependency_id;
  return apply_command(state, std::move(command));
}

TransitionResult ResearchLifecycle::consume_resources(const ResearchState& state, ResourceUsage usage) {
  TransitionCommand command;
  command.kind = TransitionKind::ConsumeResources;
  command.resources = usage;
  return apply_command(state, std::move(command));
}

ReplayResult ResearchLifecycle::replay(const ResearchProblem& problem,
                                       const std::vector<TransitionRecord>& ordered_log) {
  ReplayResult result;
  auto initialized = initialize(problem);
  if (!initialized.initialized()) {
    result.reason = "cannot replay an invalid/unsupported/unknown ResearchProblem";
    result.state = initialized.state;
    return result;
  }
  ResearchState current = initialized.state;
  for (const auto& expected : ordered_log) {
    if (expected.sequence != current.transition_log.size() || expected.before_state_id != current.stable_id) {
      result.reason = "transition log sequence or before-state identity mismatch";
      result.state = current;
      return result;
    }
    auto applied = apply_command(current, expected.command);
    if (!applied.applied()) {
      result.reason = "replayed transition was rejected: " + applied.reason;
      result.state = applied.state;
      return result;
    }
    if (applied.state.stable_id != expected.after_state_id ||
        applied.state.transition_log.back().audit_canonical() != expected.audit_canonical()) {
      result.reason = "replayed transition after-state identity mismatch";
      result.state = applied.state;
      return result;
    }
    current = std::move(applied.state);
  }
  result.success = true;
  result.reason = result.success ? "replay reproduced the ordered lifecycle" : "replay digest mismatch";
  result.state = std::move(current);
  result.replay_digest = result.state.replay_identity();
  return result;
}

}  // namespace opforge::research::v3
