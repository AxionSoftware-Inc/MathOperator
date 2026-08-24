#include "opforge/research/v3/strategy_executor.hpp"

#include "opforge/research/v3/generator.hpp"
#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/relation_contract.hpp"

#include <algorithm>

namespace opforge::research::v3 {
namespace {

FailureReason precondition_failure(const StrategyCandidate& candidate) {
  if (candidate.failure_memory_blocked) return FailureReason::DuplicateState;
  if (candidate.precondition == StrategyPreconditionStatus::Unsupported) {
    return candidate.constructor_applicable ? FailureReason::UnsupportedLanguage
                                            : FailureReason::UnsupportedConstructor;
  }
  if (candidate.precondition == StrategyPreconditionStatus::Open) return FailureReason::MissingPremise;
  return FailureReason::InvalidStrategyPrecondition;
}

FailureRecord make_failure(const ResearchState& state, const StrategyCandidate& candidate,
                           FailureReason reason, const std::string& detail, const std::string& scope_id) {
  FailureRecord failure;
  failure.strategy_id = candidate.stable_id;
  failure.state_id = state.stable_id;
  failure.assumptions = candidate.assumptions;
  failure.reason = reason;
  failure.detail = detail;
  failure.scope_id = scope_id;
  failure.replay_key = state.strategy_context_id();
  failure.provenance = candidate.provenance;
  failure.refresh_id();
  return failure;
}

semantic::ProofObligation obligation_for(const ResearchState& state, const StrategyCandidate& candidate,
                                        const semantic::Judgment& target, const std::string& label,
                                        const std::string& reason) {
  semantic::ProofObligation obligation;
  obligation.label = label;
  obligation.target = target;
  obligation.context = state.problem.context;
  obligation.regime = state.problem.context.active_regime;
  obligation.reason = reason;
  obligation.dependency_ids = candidate.required_fact_ids;
  obligation.origin_id = candidate.stable_id;
  obligation.required_evidence = "exact-or-formal-verification";
  obligation.provenance = candidate.provenance;
  obligation.refresh_id();
  return obligation;
}

StrategyConstructionArtifact artifact_for(const StrategyCandidate& candidate, std::string kind,
                                          std::vector<std::string> components) {
  StrategyConstructionArtifact artifact;
  artifact.family = candidate.family;
  artifact.kind = std::move(kind);
  artifact.canonical_components = std::move(components);
  artifact.provenance = candidate.provenance;
  artifact.refresh_id();
  return artifact;
}

std::vector<semantic::Judgment> target_requests(const StrategyCandidate& candidate) {
  return candidate.generated_subgoal_shapes;
}

}  // namespace

StrategyExecutionResult StrategyExecutor::execute_step(const ResearchState& state,
                                                       const StrategyCandidate& candidate,
                                                       const StrategyExecutionPolicy& policy) const {
  StrategyExecutionResult result;
  ResearchState current = state;
  current.refresh_id();
  result.before_state_id = current.stable_id;
  result.strategy_candidate_id = candidate.stable_id;
  result.selected_goal_ids = candidate.applicable_goal_ids;
  result.consumed_trusted_facts = candidate.required_fact_ids;
  result.strategy_selection_digest_before_verification =
      semantic::deterministic_id("v3.3-selection-before-verification", candidate.canonical());
  std::vector<semantic::Judgment> selected_goal_judgments;
  for (const auto& goal : current.active_goals) {
    if (std::find(candidate.applicable_goal_ids.begin(), candidate.applicable_goal_ids.end(),
                  goal.stable_id) != candidate.applicable_goal_ids.end()) {
      selected_goal_judgments.push_back(goal.judgment);
    }
  }

  std::optional<FailureReason> final_failure;
  std::string final_failure_detail;

  const auto record_failure = [&](FailureReason reason, const std::string& detail) {
    auto failure = make_failure(current, candidate, reason, detail, policy.scope_id);
    const auto transition = ResearchLifecycle::record_failure(current, failure);
    result.failures.push_back(failure);
    final_failure = reason;
    final_failure_detail = detail;
    if (transition.applied()) current = transition.state;
  };

  const auto finalize = [&](StrategyTermination termination) {
    result.termination = termination;
    StrategyAttempt attempt;
    attempt.strategy_id = candidate.stable_id;
    attempt.state_id = result.before_state_id;
    attempt.consumed_facts = result.consumed_trusted_facts;
    for (const auto& goal : result.generated_subgoals) attempt.generated_subgoals.push_back(goal.stable_id);
    for (const auto& artifact : result.construction_artifacts) attempt.output_artifacts.push_back(artifact.stable_id);
    attempt.termination = termination;
    attempt.failure_reason = final_failure;
    attempt.replay_information = candidate.canonical() + "|" + policy.canonical();
    attempt.resources = result.resources;
    attempt.resources.strategy_attempts = 1;
    attempt.refresh_id();
    const auto attempt_transition = ResearchLifecycle::record_strategy_attempt(current, attempt);
    if (attempt_transition.applied()) current = attempt_transition.state;

    ResourceUsage usage = result.resources;
    // RecordStrategyAttempt is the single lifecycle owner of attempt-count
    // accounting. FailureMemory records a failed attempt but must not count it
    // a second time.
    usage.strategy_attempts = 0;
    const auto resource_transition = ResearchLifecycle::consume_resources(current, usage);
    if (resource_transition.applied()) {
      current = resource_transition.state;
    } else if (resource_transition.status == TransitionStatus::ResourceBudgetEnded) {
      result.termination = StrategyTermination::BudgetEnded;
    }
    result.after_state = current;
    result.provenance.add_node({"", TraceNodeKind::StrategyAttempt, candidate.stable_id});
    for (const auto& goal : result.generated_subgoals) {
      result.provenance.add_node({"", TraceNodeKind::Goal, goal.stable_id});
      result.provenance.add_edge({"", candidate.stable_id, goal.stable_id, TraceEdgeKind::ReducesTo});
    }
    for (const auto& artifact : result.construction_artifacts) {
      result.provenance.add_node({"", TraceNodeKind::Construction, artifact.stable_id});
      result.provenance.add_edge({"", candidate.stable_id, artifact.stable_id, TraceEdgeKind::GeneratedFrom});
    }
    result.execution_digest = semantic::deterministic_id("v3.3-execution", result.canonical());
    return result;
  };

  if (candidate.precondition != StrategyPreconditionStatus::Valid) {
    record_failure(precondition_failure(candidate),
                   candidate.open_or_unsupported_prerequisites.empty()
                       ? "strategy precondition is not VALID"
                       : candidate.open_or_unsupported_prerequisites.front());
    return finalize(StrategyTermination::Failed);
  }
  if (candidate.estimated_structural_cost > policy.max_structural_steps) {
    record_failure(FailureReason::ResourceBudgetEnded, "strategy execution structural-step budget ended");
    return finalize(StrategyTermination::BudgetEnded);
  }
  if (candidate.generated_subgoal_shapes.size() > policy.max_subgoals) {
    record_failure(FailureReason::ResourceBudgetEnded, "strategy execution subgoal budget ended");
    return finalize(StrategyTermination::BudgetEnded);
  }

  result.resources.consumed_structural_budget = candidate.estimated_structural_cost;

  const auto add_subgoals = [&]() -> bool {
    for (const auto& shape : candidate.generated_subgoal_shapes) {
      if (result.generated_subgoals.size() >= policy.max_subgoals) return false;
      GoalRecord goal;
      goal.judgment = shape;
      goal.dependencies = candidate.required_fact_ids;
      if (candidate.applicable_goal_ids.size() == 1) {
        goal.parent_goal_id = candidate.applicable_goal_ids.front();
        goal.parent_dependency_kind = GoalDependencyKind::Decomposition;
        goal.parent_aggregation = GoalDependencyAggregation::AllOf;
      }
      goal.reason = candidate.expected_structural_effect;
      const auto added = ResearchLifecycle::add_subgoal(current, goal);
      if (!added.applied()) return false;
      current = added.state;
      const auto& created = current.active_goals.back();
      result.generated_subgoals.push_back(created);
      auto obligation = obligation_for(current, candidate, created.judgment,
                                      "strategy-step-obligation", candidate.expected_structural_effect);
      if (result.proof_obligations.size() >= policy.max_proof_obligations) return false;
      const auto opened = ResearchLifecycle::record_open_obligation(current, created.stable_id, obligation);
      if (!opened.applied()) return false;
      current = opened.state;
      result.proof_obligations.push_back(obligation);
    }
    return true;
  };

  if (candidate.family == StrategyFamily::InvariantSearch && !candidate.required_fact_ids.empty() &&
      current.lemma_repository.find(candidate.required_fact_ids.front()) != nullptr) {
    for (const auto& goal_id : candidate.applicable_goal_ids) {
      const auto solved = ResearchLifecycle::record_structural_solution(current, goal_id,
                                                                         candidate.required_fact_ids);
      if (!solved.applied()) {
        record_failure(FailureReason::NoProgress, "trusted invariant lemma could not update the lifecycle");
        return finalize(StrategyTermination::Failed);
      }
      current = solved.state;
      LemmaConsumerReference consumer;
      consumer.state_id = current.stable_id;
      consumer.goal_id = goal_id;
      consumer.strategy_id = candidate.stable_id;
      const auto reused = ResearchLifecycle::record_lemma_reuse(
          current, candidate.required_fact_ids.front(), std::move(consumer));
      if (!reused.applied()) {
        record_failure(FailureReason::NoProgress, "trusted invariant lemma reuse audit failed");
        return finalize(StrategyTermination::Failed);
      }
      current = reused.state;
    }
    return finalize(StrategyTermination::Completed);
  }

  if (candidate.family == StrategyFamily::DirectSynthesis ||
      candidate.family == StrategyFamily::AuxiliaryLemma ||
      candidate.family == StrategyFamily::InvariantSearch) {
    ConjectureGenerationPolicy generation_policy;
    generation_policy.max_generated_statements = policy.max_generated_conjectures;
    generation_policy.max_proof_obligations = policy.max_proof_obligations;
    generation_policy.max_expression_depth = 6;
    generation_policy.require_active_goal_relevance = true;
    generation_policy.retain_open_candidates = true;
    generation_policy.retain_unknown_candidates = true;
    generation_policy.constructor_budget = policy.max_structural_steps;
    generation_policy.semantic_check_budget = policy.max_structural_steps * 4;
    if (candidate.family == StrategyFamily::AuxiliaryLemma) {
      generation_policy.allowed_schemas = {GenerationSchema::DecompositionLemma};
    } else if (candidate.family == StrategyFamily::InvariantSearch) {
      bool inverse = std::find(candidate.required_constructors.begin(), candidate.required_constructors.end(),
                               "inverse") != candidate.required_constructors.end();
      generation_policy.allowed_schemas = {inverse ? GenerationSchema::InverseConsequence
                                                   : GenerationSchema::PropertyPropagation};
    } else {
      generation_policy.allowed_schemas = {GenerationSchema::CompositionConsequence};
    }
    const auto generated = ConjectureGenerator{}.generate(current, generation_policy);
    result.conjecture_requests = target_requests(candidate);
    result.generated_conjectures = generated.generated_conjectures;
    result.generated_conjectures.insert(result.generated_conjectures.end(), generated.generated_auxiliary_lemmas.begin(),
                                        generated.generated_auxiliary_lemmas.end());
    result.proof_obligations.insert(result.proof_obligations.end(), generated.proof_obligations.begin(),
                                    generated.proof_obligations.end());
    const auto materialized = ConjectureGenerator{}.materialize(current, generated);
    if (materialized.applied) current = materialized.state;
    if (candidate.family == StrategyFamily::AuxiliaryLemma) {
      // An auxiliary strategy creates a typed dependency edge from its
      // originating goal to the generated lemma identity. The edge does not
      // trust or prove either statement; it merely makes later verification
      // and reuse causally visible to the scheduler.
      for (const auto& lemma_id : materialized.generated_lemma_ids) {
        for (const auto& judgment : selected_goal_judgments) {
          const auto goal = std::find_if(current.active_goals.begin(), current.active_goals.end(),
                                         [&](const auto& value) {
                                           return value.judgment.canonical() == judgment.canonical();
                                         });
          if (goal == current.active_goals.end()) continue;
          const auto linked = ResearchLifecycle::record_goal_dependency(
              current, goal->stable_id, lemma_id);
          if (linked.applied()) current = linked.state;
        }
      }
    }
    // A target-shaped structural construction changes the lifecycle to
    // SolvedStructurally, while its generated proof obligation remains open.
    // No generated status or string match can close the target here.
    const auto target_conjecture = std::find_if(
        result.generated_conjectures.begin(), result.generated_conjectures.end(),
        [](const auto& conjecture) { return conjecture.target_restatement; });
    if (target_conjecture != result.generated_conjectures.end()) {
      for (const auto& goal_id : candidate.applicable_goal_ids) {
        const auto goal = std::find_if(current.active_goals.begin(), current.active_goals.end(),
                                       [&](const auto& item) { return item.stable_id == goal_id; });
        if (goal == current.active_goals.end() ||
            !judgments_equivalent_under_contract(current.problem, target_conjecture->statement,
                                                 goal->judgment)) {
          continue;
        }
        const auto solved = ResearchLifecycle::record_structural_solution(
            current, goal_id, target_conjecture->dependencies);
        if (solved.applied()) current = solved.state;
      }
    }
    if (generated.termination == GenerationTermination::BudgetEnded) {
      record_failure(FailureReason::ResourceBudgetEnded, "V3.2 bounded generation budget ended");
      return finalize(StrategyTermination::BudgetEnded);
    }
    if (result.generated_conjectures.empty()) {
      record_failure(FailureReason::SearchSpaceExhaustedRelative,
                     "no retained conjecture was produced in the declared V3.2 relative scope");
      return finalize(StrategyTermination::SearchExhaustedRelative);
    }
    return finalize(StrategyTermination::Completed);
  }

  if (candidate.family == StrategyFamily::ConstructCounterexample) {
    const GoalRecord* goal = nullptr;
    for (const auto& item : current.active_goals) {
      if (std::find(candidate.applicable_goal_ids.begin(), candidate.applicable_goal_ids.end(), item.stable_id) !=
          candidate.applicable_goal_ids.end()) {
        goal = &item;
        break;
      }
    }
    bool found = false;
    if (goal) {
      for (const auto& fact : current.problem.knowledge.trusted_facts) {
        if (fact.relation_name != "counterexample_for" || fact.operands.size() < 2) continue;
        if (!goal->judgment.operands.empty() &&
            fact.operands.front()->canonical() == goal->judgment.operands.front()->canonical()) {
          // This is a structural witness candidate only. Exactness belongs to
          // the Layer-19 certificate/replay path, never to this constructor.
          result.construction_artifacts.push_back(artifact_for(candidate, "counterexample_candidate",
                                                               {fact.canonical()}));
          found = true;
          break;
        }
      }
    }
    if (found) return finalize(StrategyTermination::Completed);
    record_failure(FailureReason::SearchSpaceExhaustedRelative,
                   "exact counterexample fragment exhausted; theorem truth is not inferred");
    return finalize(StrategyTermination::SearchExhaustedRelative);
  }

  if (candidate.family == StrategyFamily::EquivalentReformulation) {
    result.construction_artifacts.push_back(artifact_for(candidate, "trusted_equivalent_reformulation",
                                                         candidate.required_fact_ids));
    // V3.5's only new execution effect is a trusted lemma reuse.  Legacy
    // equality facts retain their previous subgoal behavior; a repository
    // lemma may close the matching goal structurally and records an explicit
    // consumer edge for the later-stage audit.
    if (!candidate.required_fact_ids.empty() &&
        current.lemma_repository.find(candidate.required_fact_ids.front()) != nullptr) {
      for (const auto& goal_id : candidate.applicable_goal_ids) {
        const auto solved = ResearchLifecycle::record_structural_solution(
            current, goal_id, candidate.required_fact_ids);
        if (!solved.applied()) {
          record_failure(FailureReason::NoProgress, "trusted lemma reuse could not update the lifecycle");
          return finalize(StrategyTermination::Failed);
        }
        current = solved.state;
        LemmaConsumerReference consumer;
        consumer.state_id = current.stable_id;
        consumer.goal_id = goal_id;
        consumer.strategy_id = candidate.stable_id;
        const auto reused = ResearchLifecycle::record_lemma_reuse(
            current, candidate.required_fact_ids.front(), std::move(consumer));
        if (!reused.applied()) {
          record_failure(FailureReason::NoProgress, "trusted lemma reuse audit could not be recorded");
          return finalize(StrategyTermination::Failed);
        }
        current = reused.state;
      }
      return finalize(StrategyTermination::Completed);
    }
    if (!add_subgoals()) {
      record_failure(FailureReason::NoProgress, "equivalent reformulation produced no valid lifecycle update");
      return finalize(StrategyTermination::Failed);
    }
    return finalize(StrategyTermination::Completed);
  }

  if (candidate.family == StrategyFamily::Specialization) {
    result.construction_artifacts.push_back(artifact_for(candidate, "context_specialization",
                                                         {candidate.expected_structural_effect}));
    if (!add_subgoals()) {
      record_failure(FailureReason::NoProgress, "specialization produced no valid lifecycle update");
      return finalize(StrategyTermination::Failed);
    }
    return finalize(StrategyTermination::Completed);
  }

  if (candidate.family == StrategyFamily::Generalization) {
    result.construction_artifacts.push_back(artifact_for(candidate, "trusted_generalization_request",
                                                         candidate.required_fact_ids));
    if (!add_subgoals()) {
      record_failure(FailureReason::NoProgress, "generalization relation did not produce a valid subgoal");
      return finalize(StrategyTermination::Failed);
    }
    return finalize(StrategyTermination::Completed);
  }

  if (candidate.family == StrategyFamily::ContradictionAttempt) {
    record_failure(FailureReason::UnsupportedLanguage,
                   "contradiction attempt is unsupported without an explicit trusted contradiction fragment");
    return finalize(StrategyTermination::Failed);
  }

  if (candidate.family == StrategyFamily::BackwardReduction ||
      candidate.family == StrategyFamily::DecomposeTarget ||
      candidate.family == StrategyFamily::IntroduceIntermediateObject) {
    if (!add_subgoals()) {
      record_failure(FailureReason::NoProgress, "strategy could not materialize its bounded subgoals through lifecycle APIs");
      return finalize(StrategyTermination::Failed);
    }
    return finalize(StrategyTermination::Completed);
  }

  record_failure(FailureReason::UnsupportedLanguage, "strategy family has no faithful executor implementation");
  return finalize(StrategyTermination::Failed);
}

}  // namespace opforge::research::v3
