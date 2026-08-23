#include "opforge/research/v3/generation_relevance.hpp"

#include <algorithm>
#include <set>

namespace opforge::research::v3 {

void GenerationRelevanceAnalyzer::collect_expression_ids(const semantic::ExpressionPtr& expression,
                                                          std::set<StableId>& operator_ids) {
  if (!expression) return;
  if (expression->kind == semantic::ExpressionKind::OperatorReference ||
      expression->kind == semantic::ExpressionKind::IndexedOperatorReference ||
      expression->kind == semantic::ExpressionKind::ParameterizedOperatorReference) {
    operator_ids.insert(expression->reference_id);
  }
  for (const auto& child : expression->children) collect_expression_ids(child, operator_ids);
}

GenerationRelevanceSlice GenerationRelevanceAnalyzer::analyze(const ResearchState& state) const {
  GenerationRelevanceSlice slice;
  const auto& problem = state.problem;
  slice.full_theory_size = problem.theory.operators.size() + problem.theory.facts.size() +
                           problem.theory.rewrite_rules.size();

  std::set<StableId> operator_ids;
  for (const auto& goal : state.active_goals) {
    slice.goal_ids.push_back(goal.stable_id);
    for (const auto& operand : goal.judgment.operands) collect_expression_ids(operand, operator_ids);
  }
  for (const auto& goal : state.unresolved_goals) {
    slice.goal_ids.push_back(goal.stable_id);
    for (const auto& operand : goal.judgment.operands) collect_expression_ids(operand, operator_ids);
  }
  for (const auto& obligation : state.open_proof_obligations) {
    slice.goal_ids.push_back(obligation.origin_id);
    for (const auto& operand : obligation.target.operands) collect_expression_ids(operand, operator_ids);
  }
  if (problem.question.target_judgment) {
    for (const auto& operand : problem.question.target_judgment->operands)
      collect_expression_ids(operand, operator_ids);
  }

  std::vector<semantic::Judgment> visible_facts;
  visible_facts.insert(visible_facts.end(), problem.knowledge.axioms.begin(), problem.knowledge.axioms.end());
  visible_facts.insert(visible_facts.end(), problem.knowledge.trusted_facts.begin(), problem.knowledge.trusted_facts.end());
  visible_facts.insert(visible_facts.end(), problem.knowledge.derived_trusted_facts.begin(),
                       problem.knowledge.derived_trusted_facts.end());
  visible_facts.insert(visible_facts.end(), problem.theory.facts.begin(), problem.theory.facts.end());
  std::vector<StableId> visible_assumptions;
  for (const auto& assumption : problem.context.assumptions) visible_assumptions.push_back(assumption.id);
  for (const auto* lemma : state.lemma_repository.available_trusted(
      problem.context, problem.context.active_regime, visible_assumptions,
      problem.policy.enable_evidence_preserving_closure
          ? evidence_preserving_branch_scope(problem) : state.stable_id)) {
    if (lemma) visible_facts.push_back(lemma->statement);
  }

  std::set<StableId> fact_ids;
  for (const auto& fact : visible_facts) {
    std::set<StableId> fact_operators;
    for (const auto& operand : fact.operands) collect_expression_ids(operand, fact_operators);
    const bool related = operator_ids.empty() ||
                         std::any_of(fact_operators.begin(), fact_operators.end(), [&](const auto& id) {
                           return operator_ids.count(id) != 0;
                         });
    if (!related) continue;
    const auto fact_id = fact.id.empty() ? semantic::deterministic_id("visible-fact", fact.canonical()) : fact.id;
    fact_ids.insert(fact_id);
    operator_ids.insert(fact_operators.begin(), fact_operators.end());
  }

  // An open-ended problem may have no target expression. Its explicit scope
  // is the only permitted fallback slice; absent a slice, use the complete
  // visible operator vocabulary rather than hidden benchmark metadata.
  if (operator_ids.empty()) {
    for (const auto& [id, operation] : problem.theory.operators) {
      const bool in_scope = problem.scope.theory_slices.empty() ||
                            std::any_of(problem.scope.theory_slices.begin(), problem.scope.theory_slices.end(),
                                        [&](const auto& token) {
                                          return token == "all" || token == id ||
                                                 id.find(token) != std::string::npos ||
                                                 operation.name.find(token) != std::string::npos;
                                        });
      if (in_scope) operator_ids.insert(id);
    }
  }

  // Include facts that become relevant after the first operator expansion.
  for (const auto& fact : visible_facts) {
    std::set<StableId> fact_operators;
    for (const auto& operand : fact.operands) collect_expression_ids(operand, fact_operators);
    if (!std::any_of(fact_operators.begin(), fact_operators.end(), [&](const auto& id) {
          return operator_ids.count(id) != 0;
        })) continue;
    const auto fact_id = fact.id.empty() ? semantic::deterministic_id("visible-fact", fact.canonical()) : fact.id;
    fact_ids.insert(fact_id);
    operator_ids.insert(fact_operators.begin(), fact_operators.end());
  }

  slice.operator_ids.assign(operator_ids.begin(), operator_ids.end());
  slice.fact_ids.assign(fact_ids.begin(), fact_ids.end());
  std::sort(slice.goal_ids.begin(), slice.goal_ids.end());
  slice.goal_ids.erase(std::unique(slice.goal_ids.begin(), slice.goal_ids.end()), slice.goal_ids.end());
  return slice;
}

}  // namespace opforge::research::v3
