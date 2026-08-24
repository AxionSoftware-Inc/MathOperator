#include "opforge/research/v3/strategy_planner.hpp"

#include "opforge/research/v3/validation.hpp"

#include <algorithm>
#include <array>
#include <string_view>

namespace opforge::research::v3 {
namespace {

using semantic::ExpressionPtr;

const GoalRecord* primary_goal(const ResearchState& state) {
  if (!state.active_goals.empty()) return &state.active_goals.front();
  if (!state.unresolved_goals.empty()) return &state.unresolved_goals.front();
  return nullptr;
}

const GoalRecord* goal_with_id(const ResearchState& state, const StableId& goal_id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto found = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.stable_id == goal_id;
    });
    return found == goals.end() ? nullptr : &*found;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  return find(state.unresolved_goals);
}

bool unsafe_fact(const semantic::Judgment& fact) {
  if (fact.status == semantic::EpistemicStatus::NumericalSupport ||
      fact.status == semantic::EpistemicStatus::Falsified) return true;
  return fact.kind == semantic::JudgmentKind::Analogy ||
         fact.kind == semantic::JudgmentKind::Approximation ||
         fact.kind == semantic::JudgmentKind::Correspondence;
}

bool trusted_status(const semantic::Judgment& fact) {
  return fact.status == semantic::EpistemicStatus::StructuralDerivation ||
         fact.status == semantic::EpistemicStatus::SymbolicVerification ||
         fact.status == semantic::EpistemicStatus::FormalVerification;
}

StableId fact_id(const semantic::Judgment& fact) {
  return fact.id.empty() ? semantic::deterministic_id("v3.3-trusted-fact", fact.canonical()) : fact.id;
}

std::vector<const semantic::Judgment*> trusted_facts(const ResearchState& state) {
  std::vector<const semantic::Judgment*> result;
  const auto add = [&](const auto& facts) {
    for (const auto& fact : facts) {
      if (!unsafe_fact(fact) && trusted_status(fact)) result.push_back(&fact);
    }
  };
  add(state.problem.knowledge.axioms);
  add(state.problem.knowledge.trusted_facts);
  add(state.problem.knowledge.derived_trusted_facts);
  add(state.problem.theory.facts);
  for (const auto& rule : state.problem.theory.rewrite_rules) {
    if (!unsafe_fact(rule.judgment) && trusted_status(rule.judgment)) result.push_back(&rule.judgment);
  }
  std::vector<StableId> visible_assumptions;
  for (const auto& assumption : state.problem.context.assumptions) visible_assumptions.push_back(assumption.id);
  for (const auto* lemma : state.lemma_repository.available_trusted(
           state.problem.context, state.problem.context.active_regime, visible_assumptions,
           state.problem.policy.enable_evidence_preserving_closure
               ? evidence_preserving_branch_scope(state.problem) : state.stable_id)) {
    if (lemma && !unsafe_fact(lemma->statement) &&
        (trusted_status(lemma->statement) || lemma->trusted)) result.push_back(&lemma->statement);
  }
  return result;
}

void collect_operator_ids(const ExpressionPtr& expression, std::vector<StableId>& result) {
  if (!expression) return;
  if (expression->kind == semantic::ExpressionKind::OperatorReference ||
      expression->kind == semantic::ExpressionKind::IndexedOperatorReference ||
      expression->kind == semantic::ExpressionKind::ParameterizedOperatorReference) {
    result.push_back(expression->reference_id);
  }
  for (const auto& child : expression->children) collect_operator_ids(child, result);
}

std::size_t expression_depth(const ExpressionPtr& expression) {
  if (!expression) return 0;
  std::size_t result = 1;
  for (const auto& child : expression->children) result = std::max(result, 1 + expression_depth(child));
  return result;
}

bool has_composition(const ExpressionPtr& expression) {
  if (!expression) return false;
  if (expression->kind == semantic::ExpressionKind::Composition) return true;
  return std::any_of(expression->children.begin(), expression->children.end(), has_composition);
}

bool has_nested_composition(const ExpressionPtr& expression) {
  if (!expression || expression->kind != semantic::ExpressionKind::Composition || expression->children.size() != 2)
    return false;
  return expression->children[0]->kind == semantic::ExpressionKind::Composition ||
         expression->children[1]->kind == semantic::ExpressionKind::Composition ||
         has_nested_composition(expression->children[0]) || has_nested_composition(expression->children[1]);
}

void collect_nested(const ExpressionPtr& expression, std::vector<ExpressionPtr>& result) {
  if (!expression) return;
  if (expression->kind == semantic::ExpressionKind::Composition && expression->children.size() == 2) {
    for (const auto& child : expression->children) {
      if (child && child->kind == semantic::ExpressionKind::Composition) result.push_back(child);
    }
  }
  for (const auto& child : expression->children) collect_nested(child, result);
}

semantic::Judgment definedness(const ResearchState& state, ExpressionPtr expression) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::Definedness;
  result.context_id = state.problem.context.id;
  result.regime = state.problem.context.active_regime;
  result.operands = {std::move(expression)};
  result.relation_name = "defined";
  result.status = semantic::EpistemicStatus::StructuralCandidate;
  result.refresh_id();
  return result;
}

bool target_type_valid(const ResearchState& state, const GoalRecord& goal, bool* unknown = nullptr) {
  bool saw_unknown = false;
  for (const auto& operand : goal.judgment.operands) {
    const auto checked = semantic::type_check(operand, state.problem.theory, state.problem.context);
    if (checked.status == semantic::TypeCheckStatus::Invalid) return false;
    if (checked.status == semantic::TypeCheckStatus::Unknown) saw_unknown = true;
  }
  if (unknown) *unknown = saw_unknown;
  return !saw_unknown;
}

bool has_property(const std::vector<const semantic::Judgment*>& facts, const std::vector<StableId>& operator_ids,
                  const std::string& property, std::vector<StableId>* supporting = nullptr) {
  for (const auto* fact : facts) {
    if (!fact || fact->relation_name != property || fact->operands.empty()) continue;
    std::vector<StableId> fact_ids;
    collect_operator_ids(fact->operands.front(), fact_ids);
    if (std::any_of(fact_ids.begin(), fact_ids.end(), [&](const auto& id) {
          return std::find(operator_ids.begin(), operator_ids.end(), id) != operator_ids.end();
        })) {
      if (supporting) supporting->push_back(fact_id(*fact));
      return true;
    }
  }
  return false;
}

std::optional<semantic::Judgment> backward_premise(const ResearchState& state, const GoalRecord& goal,
                                                   StableId* rule_id) {
  if (goal.judgment.operands.empty()) return std::nullopt;
  const auto facts = trusted_facts(state);
  for (const auto* fact : facts) {
    if (fact->kind != semantic::JudgmentKind::Implication || fact->operands.size() != 2) continue;
    if (fact->context_id != state.problem.context.id ||
        fact->regime.canonical() != state.problem.context.active_regime.canonical()) continue;
    if (fact->operands[0]->canonical() != goal.judgment.operands.front()->canonical()) continue;
    if (rule_id) *rule_id = fact_id(*fact);
    return definedness(state, fact->operands[1]);
  }
  for (const auto& rule : state.problem.theory.rewrite_rules) {
    const auto& fact = rule.judgment;
    if (fact.kind != semantic::JudgmentKind::Implication || fact.operands.size() != 2) continue;
    if (rule.direction == semantic::RewriteDirection::Forward) continue;
    if (fact.context_id != state.problem.context.id ||
        fact.regime.canonical() != state.problem.context.active_regime.canonical()) continue;
    if (fact.operands[0]->canonical() != goal.judgment.operands.front()->canonical()) continue;
    if (rule_id) *rule_id = rule.id;
    return definedness(state, fact.operands[1]);
  }
  return std::nullopt;
}

std::optional<StableId> trusted_equivalence(const ResearchState& state, const GoalRecord& goal) {
  if (goal.judgment.kind != semantic::JudgmentKind::Equality || goal.judgment.operands.size() != 2) return std::nullopt;
  const auto facts = trusted_facts(state);
  for (const auto* fact : facts) {
    if (fact->kind != semantic::JudgmentKind::Equality || fact->operands.size() != 2) continue;
    if (fact->context_id != goal.judgment.context_id ||
        fact->regime.canonical() != goal.judgment.regime.canonical()) continue;
    const bool same = fact->operands[0]->canonical() == goal.judgment.operands[0]->canonical() &&
                      fact->operands[1]->canonical() == goal.judgment.operands[1]->canonical();
    const bool reversed = fact->operands[0]->canonical() == goal.judgment.operands[1]->canonical() &&
                          fact->operands[1]->canonical() == goal.judgment.operands[0]->canonical();
    if (same || reversed) return fact_id(*fact);
  }
  return std::nullopt;
}

std::string family_constructor(StrategyFamily family) {
  switch (family) {
    case StrategyFamily::DirectSynthesis: return "direct_structural_step";
    case StrategyFamily::DecomposeTarget: return "composition_decomposition";
    case StrategyFamily::BackwardReduction: return "trusted_backward_rule";
    case StrategyFamily::AuxiliaryLemma: return "v3.2-structural-generation";
    case StrategyFamily::ContradictionAttempt: return "trusted_contradiction_fragment";
    case StrategyFamily::Specialization: return "context_specialization";
    case StrategyFamily::Generalization: return "trusted_generalization_relation";
    case StrategyFamily::InvariantSearch: return "trusted_property_propagation";
    case StrategyFamily::EquivalentReformulation: return "trusted_executable_equality";
    case StrategyFamily::ConstructCounterexample: return "exact_structural_counterexample";
    case StrategyFamily::IntroduceIntermediateObject: return "typed_intermediate_object";
  }
  return "unknown";
}

bool constructor_supported(const ResearchState& state, const std::string& constructor) {
  const auto& allowed = state.problem.scope.allowed_constructor_families;
  if (allowed.empty()) return true;
  return std::find(allowed.begin(), allowed.end(), constructor) != allowed.end() ||
         std::find(allowed.begin(), allowed.end(), "v3.3-strategy") != allowed.end();
}

StrategyCandidate base_candidate(const ResearchState& state, const GoalRecord& goal, StrategyFamily family) {
  StrategyCandidate candidate;
  candidate.family = family;
  candidate.applicable_goal_ids = {goal.stable_id};
  candidate.affects_active_goal = true;
  candidate.unresolved_goal_coverage = 1;
  candidate.required_constructors = {family_constructor(family)};
  candidate.assumptions = {goal.stable_id};
  candidate.provenance.entries.push_back({state.problem.stable_id, "research_problem", state.problem.theory.version,
                                          std::string("v3.3|strategy|") + to_string(family)});
  return candidate;
}

void finalize_candidate(const ResearchState& state, const StrategyPolicy& policy, StrategyCandidate& candidate) {
  candidate.assumptions.insert(candidate.assumptions.end(), candidate.required_fact_ids.begin(),
                               candidate.required_fact_ids.end());
  candidate.resource_estimate.strategy_attempts = 1;
  candidate.resource_estimate.consumed_structural_budget = candidate.estimated_structural_cost;
  candidate.refresh_id();
  if (candidate.estimated_structural_cost > policy.max_structural_cost) {
    candidate.precondition = StrategyPreconditionStatus::Invalid;
    candidate.open_or_unsupported_prerequisites.push_back("estimated structural cost exceeds policy");
  }
  if (state.exact_strategy_attempt_blocked(candidate.stable_id, candidate.assumptions, policy.scope_id)) {
    candidate.failure_memory_blocked = true;
    candidate.precondition = StrategyPreconditionStatus::Invalid;
    candidate.open_or_unsupported_prerequisites.push_back("exact canonical strategy attempt is in FailureMemory");
  }
}

StrategyCandidate evaluate(const ResearchState& state, const StrategyPolicy& policy, const GoalRecord& goal,
                            StrategyFamily family, const std::vector<const semantic::Judgment*>& facts) {
  auto candidate = base_candidate(state, goal, family);
  bool unknown_type = false;
  const bool valid_type = target_type_valid(state, goal, &unknown_type);
  const auto target = goal.judgment.operands.empty() ? nullptr : goal.judgment.operands.front();
  const auto depth = expression_depth(target);
  std::vector<StableId> operators;
  for (const auto& operand : goal.judgment.operands) collect_operator_ids(operand, operators);
  candidate.estimated_structural_cost = std::max<std::size_t>(1, depth);
  candidate.proof_obligation_impact = 1;
  candidate.dependency_reduction = 0;
  candidate.constructor_applicable = true;
  candidate.trusted_semantic_applicability = false;
  candidate.precondition = valid_type ? StrategyPreconditionStatus::Valid :
                            (unknown_type ? StrategyPreconditionStatus::Open : StrategyPreconditionStatus::Invalid);
  if (!valid_type) candidate.open_or_unsupported_prerequisites.push_back(unknown_type ? "target type is UNKNOWN" : "target type is INVALID");

  const auto set_constructor_support = [&]() {
    if (!constructor_supported(state, candidate.required_constructors.front())) {
      candidate.constructor_applicable = false;
      candidate.precondition = StrategyPreconditionStatus::Unsupported;
      candidate.open_or_unsupported_prerequisites.push_back("required constructor is outside the declared scope");
    }
  };

  switch (family) {
    case StrategyFamily::DirectSynthesis:
      candidate.expected_structural_effect = "request one bounded direct structural construction";
      candidate.estimated_structural_cost = std::max<std::size_t>(1, depth * depth);
      candidate.trusted_semantic_applicability = valid_type;
      if (target && (target->kind == semantic::ExpressionKind::Addition ||
                     target->kind == semantic::ExpressionKind::ScalarMultiplication ||
                     target->kind == semantic::ExpressionKind::DirectSum)) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.constructor_applicable = false;
        candidate.open_or_unsupported_prerequisites.push_back("direct synthesis does not support unrestricted algebraic combinations");
      }
      break;
    case StrategyFamily::DecomposeTarget: {
      candidate.expected_structural_effect = "expose smaller explicit composition subgoals";
      candidate.estimated_structural_cost = 2;
      candidate.proof_obligation_impact = 2;
      if (!target || !has_nested_composition(target)) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("target has no visible nested composition");
      } else {
        std::vector<ExpressionPtr> nested;
        collect_nested(target, nested);
        for (const auto& expression : nested) candidate.generated_subgoal_shapes.push_back(definedness(state, expression));
        candidate.dependency_reduction = candidate.generated_subgoal_shapes.size();
        candidate.trusted_semantic_applicability = true;
      }
      break;
    }
    case StrategyFamily::BackwardReduction: {
      candidate.expected_structural_effect = "reduce target to trusted backward prerequisites";
      candidate.estimated_structural_cost = 2;
      StableId rule_id;
      const auto premise = backward_premise(state, goal, &rule_id);
      if (!premise) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("no trusted backward rule matches the active goal");
      } else {
        candidate.required_fact_ids.push_back(rule_id);
        candidate.assumptions.push_back(rule_id);
        candidate.generated_subgoal_shapes.push_back(*premise);
        candidate.dependency_reduction = 1;
        candidate.proof_obligation_impact = 1;
        candidate.trusted_semantic_applicability = true;
      }
      break;
    }
    case StrategyFamily::AuxiliaryLemma: {
      candidate.expected_structural_effect = "request a bounded relevant auxiliary lemma candidate";
      candidate.estimated_structural_cost = 3;
      candidate.proof_obligation_impact = 2;
      if (!target || !has_composition(target)) {
        candidate.precondition = StrategyPreconditionStatus::Open;
        candidate.open_or_unsupported_prerequisites.push_back("no visible intermediate expression is available");
      } else if (!constructor_supported(state, candidate.required_constructors.front())) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.constructor_applicable = false;
        candidate.open_or_unsupported_prerequisites.push_back("V3.2 lemma generator is outside the declared scope");
      } else {
        candidate.trusted_semantic_applicability = true;
        candidate.dependency_reduction = 1;
      }
      break;
    }
    case StrategyFamily::ContradictionAttempt:
      candidate.expected_structural_effect = "test only an explicitly represented contradiction fragment";
      candidate.estimated_structural_cost = 4;
      candidate.precondition = StrategyPreconditionStatus::Unsupported;
      candidate.open_or_unsupported_prerequisites.push_back("no trusted contradiction inference is implemented");
      break;
    case StrategyFamily::Specialization:
      candidate.expected_structural_effect = "restrict the active claim to its visible valid context/regime";
      candidate.estimated_structural_cost = 2;
      if (goal.judgment.side_conditions.empty()) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("no explicit specialisation side-condition exists");
      } else {
        const auto status = state.problem.context.satisfies(goal.judgment.side_conditions);
        if (status == semantic::RegimeCompatibility::Unknown) {
          candidate.precondition = StrategyPreconditionStatus::Open;
          candidate.open_or_unsupported_prerequisites.push_back("specialisation side-condition is UNKNOWN");
        } else if (status == semantic::RegimeCompatibility::Incompatible) {
          candidate.precondition = StrategyPreconditionStatus::Invalid;
          candidate.open_or_unsupported_prerequisites.push_back("specialisation side-condition is incompatible");
        } else {
          candidate.trusted_semantic_applicability = true;
          candidate.dependency_reduction = 1;
        }
      }
      break;
    case StrategyFamily::Generalization: {
      candidate.expected_structural_effect = "use an explicit trusted generalisation relation";
      candidate.estimated_structural_cost = 4;
      bool found = false;
      if (target) {
        for (const auto* fact : facts) {
          if (fact->relation_name != "generalizes" || fact->operands.size() != 2) continue;
          if (fact->operands[0]->canonical() == target->canonical()) {
            candidate.required_fact_ids.push_back(fact_id(*fact));
            candidate.generated_subgoal_shapes.push_back(definedness(state, fact->operands[1]));
            found = true;
            break;
          }
        }
      }
      if (!found) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("no trusted generalisation relation is available");
      } else {
        candidate.trusted_semantic_applicability = true;
        candidate.dependency_reduction = 1;
      }
      break;
    }
    case StrategyFamily::InvariantSearch: {
      candidate.expected_structural_effect = "search only the trusted bounded property vocabulary";
      candidate.estimated_structural_cost = 2;
      const std::array<std::string, 5> properties = {"linear", "invertible", "commutes_with",
                                                      "indexed_graded_compatible", "preserves"};
      std::vector<StableId> supporting;
      for (const auto& property : properties) {
        if (target) {
          for (const auto* fact : facts) {
            if (!fact || fact->relation_name != property || fact->operands.empty()) continue;
            if (fact->operands.front()->canonical() == target->canonical()) {
              supporting.push_back(fact_id(*fact));
              break;
            }
          }
        }
        if (!supporting.empty()) break;
        if (has_property(facts, operators, property, &supporting)) {
          candidate.required_fact_ids = supporting;
          candidate.trusted_semantic_applicability = true;
          candidate.dependency_reduction = 1;
          break;
        }
      }
      if (!supporting.empty() && !candidate.trusted_semantic_applicability) {
        candidate.required_fact_ids = supporting;
        candidate.trusted_semantic_applicability = true;
        candidate.dependency_reduction = 1;
      }
      if (!candidate.trusted_semantic_applicability) {
        candidate.precondition = StrategyPreconditionStatus::Open;
        candidate.open_or_unsupported_prerequisites.push_back("no trusted invariant property overlaps the goal");
      }
      break;
    }
    case StrategyFamily::EquivalentReformulation:
      candidate.expected_structural_effect = "reformulate only through trusted executable equality";
      candidate.estimated_structural_cost = 1;
      if (const auto equivalence = trusted_equivalence(state, goal)) {
        candidate.required_fact_ids.push_back(*equivalence);
        candidate.trusted_semantic_applicability = true;
        candidate.dependency_reduction = 1;
      } else {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("no trusted exact equality/equivalence matches the goal");
      }
      break;
    case StrategyFamily::ConstructCounterexample:
      candidate.expected_structural_effect = "search the exact structural witness fragment without proving the theorem";
      candidate.estimated_structural_cost = 3;
      if (!target || (goal.judgment.kind != semantic::JudgmentKind::Equality &&
                     goal.judgment.kind != semantic::JudgmentKind::Definedness &&
                     goal.judgment.kind != semantic::JudgmentKind::GenericRelation)) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("target is outside the exact counterexample fragment");
      } else {
        candidate.trusted_semantic_applicability = true;
      }
      break;
    case StrategyFamily::IntroduceIntermediateObject:
      candidate.expected_structural_effect = "construct one object from the existing trusted expression grammar";
      candidate.estimated_structural_cost = 2;
      candidate.proof_obligation_impact = 2;
      if (!target || (!has_composition(target) && target->kind != semantic::ExpressionKind::Adjoint &&
                      target->kind != semantic::ExpressionKind::InverseCandidate)) {
        candidate.precondition = StrategyPreconditionStatus::Unsupported;
        candidate.open_or_unsupported_prerequisites.push_back("no existing typed intermediate-object form is visible");
      } else {
        candidate.trusted_semantic_applicability = valid_type;
        std::vector<ExpressionPtr> nested;
        collect_nested(target, nested);
        if (!nested.empty()) {
          candidate.generated_subgoal_shapes.push_back(definedness(state, nested.front()));
          candidate.dependency_reduction = 1;
        }
      }
      break;
  }
  set_constructor_support();
  if (candidate.precondition == StrategyPreconditionStatus::Valid && candidate.generated_subgoal_shapes.size() > policy.max_subgoals_per_candidate) {
    candidate.precondition = StrategyPreconditionStatus::Invalid;
    candidate.open_or_unsupported_prerequisites.push_back("subgoal shape count exceeds policy");
  }
  finalize_candidate(state, policy, candidate);
  return candidate;
}

const std::array<StrategyFamily, 11> all_families = {
    StrategyFamily::DirectSynthesis, StrategyFamily::DecomposeTarget, StrategyFamily::BackwardReduction,
    StrategyFamily::AuxiliaryLemma, StrategyFamily::Specialization, StrategyFamily::Generalization,
    StrategyFamily::InvariantSearch, StrategyFamily::EquivalentReformulation,
    StrategyFamily::ConstructCounterexample, StrategyFamily::IntroduceIntermediateObject,
    StrategyFamily::ContradictionAttempt};

}  // namespace

StrategyCandidateSet enumerate_for(const ResearchState& state, const StrategyPolicy& policy,
                                   const GoalRecord* goal) {
  StrategyCandidateSet result;
  result.scope_id = policy.scope_id;
  if (!goal) {
    result.branches_avoided = all_families.size();
    result.candidate_digest = semantic::deterministic_id("v3.3-strategy-candidates", result.canonical());
    return result;
  }
  const auto facts = trusted_facts(state);
  for (const auto family : all_families) {
    if (!policy.allows(family)) {
      ++result.branches_avoided;
      continue;
    }
    if (result.candidates.size() + result.rejected.size() >= policy.max_candidates) {
      ++result.branches_avoided;
      continue;
    }
    ++result.raw_structural_work;
    auto candidate = evaluate(state, policy, *goal, family, facts);
    if (candidate.precondition == StrategyPreconditionStatus::Valid) result.candidates.push_back(std::move(candidate));
    else result.rejected.push_back(std::move(candidate));
  }
  result.candidate_digest = semantic::deterministic_id("v3.3-strategy-candidates", result.canonical());
  return result;
}

StrategyCandidateSet StrategyPlanner::enumerate(const ResearchState& state,
                                                const StrategyPolicy& policy) const {
  return enumerate_for(state, policy, primary_goal(state));
}

StrategyCandidateSet StrategyPlanner::enumerate_for_goal(const ResearchState& state,
                                                         const StableId& goal_id,
                                                         const StrategyPolicy& policy) const {
  return enumerate_for(state, policy, goal_with_id(state, goal_id));
}

}  // namespace opforge::research::v3
