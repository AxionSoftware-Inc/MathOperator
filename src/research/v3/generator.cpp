#include "opforge/research/v3/generator.hpp"

#include "opforge/research/v3/relation_contract.hpp"
#include "opforge/research/v3/lifecycle.hpp"

#include "opforge/research/v3/generation_relevance.hpp"
#include "opforge/research/v3/validation.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string_view>

namespace opforge::research::v3 {
namespace {

struct VisibleFact {
  const semantic::Judgment* judgment{nullptr};
  StableId id;
};

struct GeneratorContext {
  const ResearchState& state;
  const ConjectureGenerationPolicy& policy;
  ConjectureGenerationResult result;
  std::vector<VisibleFact> visible_facts;
  std::set<StableId> relevant_operators;
  std::set<StableId> goal_operators;
  std::set<StableId> candidate_ids;
  bool stopped{false};
};

bool is_numeric_or_falsified(const semantic::Judgment& fact) {
  if (fact.status == semantic::EpistemicStatus::NumericalSupport ||
      fact.status == semantic::EpistemicStatus::Falsified) return true;
  return std::any_of(fact.evidence.begin(), fact.evidence.end(), [](const auto& evidence) {
    return evidence.type.find("numeric") != std::string::npos ||
           evidence.type.find("approx") != std::string::npos;
  });
}

bool is_unsafe_relation(const semantic::Judgment& fact) {
  return fact.kind == semantic::JudgmentKind::Analogy ||
         fact.kind == semantic::JudgmentKind::Approximation ||
         fact.kind == semantic::JudgmentKind::Correspondence;
}

StableId fact_id(const semantic::Judgment& fact) {
  return fact.id.empty() ? semantic::deterministic_id("visible-fact", fact.canonical()) : fact.id;
}

void collect_operator_ids(const semantic::ExpressionPtr& expression, std::set<StableId>& ids) {
  if (!expression) return;
  if (expression->kind == semantic::ExpressionKind::OperatorReference ||
      expression->kind == semantic::ExpressionKind::IndexedOperatorReference ||
      expression->kind == semantic::ExpressionKind::ParameterizedOperatorReference) {
    ids.insert(expression->reference_id);
  }
  for (const auto& child : expression->children) collect_operator_ids(child, ids);
}

std::set<StableId> statement_operator_ids(const semantic::Judgment& statement) {
  std::set<StableId> ids;
  for (const auto& operand : statement.operands) collect_operator_ids(operand, ids);
  return ids;
}

std::size_t expression_depth(const semantic::ExpressionPtr& expression) {
  if (!expression) return 0;
  std::size_t depth = 1;
  for (const auto& child : expression->children) depth = std::max(depth, 1 + expression_depth(child));
  return depth;
}

semantic::ExpressionPtr operator_expression(const semantic::Theory& theory, const StableId& id) {
  const auto* operation = theory.find_operator(id);
  if (!operation) return nullptr;
  if (!operation->indexed()) return semantic::Expression::operator_reference(id);
  std::vector<semantic::IndexTerm> indices;
  for (const auto& parameter : operation->index_parameters)
    indices.push_back(semantic::IndexTerm::variable(parameter));
  return semantic::Expression::indexed_operator_reference(id, std::move(indices));
}

bool expression_is_operator_ref(const semantic::ExpressionPtr& expression, StableId* id = nullptr) {
  if (!expression) return false;
  const bool is_reference = expression->kind == semantic::ExpressionKind::OperatorReference ||
                            expression->kind == semantic::ExpressionKind::IndexedOperatorReference ||
                            expression->kind == semantic::ExpressionKind::ParameterizedOperatorReference;
  if (is_reference && id) *id = expression->reference_id;
  return is_reference;
}

bool has_inner_product_structure(const semantic::Context& context) {
  const auto has_name = [](std::string_view value) {
    return value.find("inner_product") != std::string_view::npos ||
           value.find("inner-product") != std::string_view::npos;
  };
  for (const auto& constraint : context.active_regime.constraints) {
    if (has_name(constraint.key) && (constraint.value.empty() || constraint.value == "true" ||
                                     constraint.relation == semantic::ConstraintRelation::Has ||
                                     constraint.relation == semantic::ConstraintRelation::Equals)) return true;
  }
  return std::any_of(context.assumptions.begin(), context.assumptions.end(), [&](const auto& assumption) {
    return has_name(assumption.predicate) ||
           (assumption.constraint && has_name(assumption.constraint->key));
  });
}

bool fact_has_property(const std::vector<VisibleFact>& facts, const StableId& operator_id,
                       std::string_view property, StableId* supporting_fact = nullptr) {
  for (const auto& visible : facts) {
    if (!visible.judgment || is_numeric_or_falsified(*visible.judgment) || is_unsafe_relation(*visible.judgment)) continue;
    if (visible.judgment->relation_name != property || visible.judgment->operands.empty()) continue;
    StableId fact_operator;
    if (expression_is_operator_ref(visible.judgment->operands.front(), &fact_operator) &&
        fact_operator == operator_id) {
      if (supporting_fact) *supporting_fact = visible.id;
      return true;
    }
  }
  return false;
}

std::vector<VisibleFact> collect_visible_facts(const ResearchState& state) {
  std::vector<VisibleFact> result;
  const auto add = [&](const auto& facts) {
    for (const auto& fact : facts) {
      if (is_numeric_or_falsified(fact) || is_unsafe_relation(fact)) continue;
      result.push_back({&fact, fact_id(fact)});
    }
  };
  add(state.problem.knowledge.axioms);
  add(state.problem.knowledge.trusted_facts);
  add(state.problem.knowledge.derived_trusted_facts);
  add(state.problem.theory.facts);
  std::vector<StableId> visible_assumptions;
  for (const auto& assumption : state.problem.context.assumptions) visible_assumptions.push_back(assumption.id);
  for (const auto* lemma : state.lemma_repository.available_trusted(
           state.problem.context, state.problem.context.active_regime, visible_assumptions,
           state.problem.policy.enable_evidence_preserving_closure
               ? evidence_preserving_branch_scope(state.problem) : state.stable_id)) {
    if (lemma) result.push_back({&lemma->statement, lemma->lemma_id});
  }
  std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
    return left.id < right.id;
  });
  result.erase(std::unique(result.begin(), result.end(), [](const auto& left, const auto& right) {
                 return left.id == right.id;
               }), result.end());
  return result;
}

std::vector<semantic::Judgment> known_statements(const ResearchState& state) {
  std::vector<semantic::Judgment> result;
  const auto add = [&](const auto& facts) {
    for (const auto& fact : facts) {
      if (is_numeric_or_falsified(fact) || is_unsafe_relation(fact)) continue;
      result.push_back(fact);
    }
  };
  add(state.problem.knowledge.axioms);
  add(state.problem.knowledge.trusted_facts);
  add(state.problem.knowledge.derived_trusted_facts);
  add(state.problem.theory.facts);
  std::vector<StableId> visible_assumptions;
  for (const auto& assumption : state.problem.context.assumptions) visible_assumptions.push_back(assumption.id);
  for (const auto* lemma : state.lemma_repository.available_trusted(
           state.problem.context, state.problem.context.active_regime, visible_assumptions,
           state.problem.policy.enable_evidence_preserving_closure
               ? evidence_preserving_branch_scope(state.problem) : state.stable_id)) {
    if (lemma) result.push_back(lemma->statement);
  }
  for (const auto& rule : state.problem.theory.rewrite_rules) result.push_back(rule.judgment);
  return result;
}

bool same_unordered_operands(const semantic::Judgment& left, const semantic::Judgment& right) {
  if (left.kind != right.kind || left.context_id != right.context_id || left.operands.size() != 2 ||
      right.operands.size() != 2) return false;
  std::vector<std::string> left_terms{left.operands[0]->canonical(), left.operands[1]->canonical()};
  std::vector<std::string> right_terms{right.operands[0]->canonical(), right.operands[1]->canonical()};
  std::sort(left_terms.begin(), left_terms.end());
  std::sort(right_terms.begin(), right_terms.end());
  return left.relation_name == right.relation_name && left_terms == right_terms;
}

bool safe_reversed_equality(const semantic::Judgment& candidate, const semantic::Judgment& known) {
  if (candidate.kind != semantic::JudgmentKind::Equality || known.kind != semantic::JudgmentKind::Equality ||
      candidate.operands.size() != 2 || known.operands.size() != 2 || candidate.context_id != known.context_id ||
      candidate.regime.canonical() != known.regime.canonical()) return false;
  const bool trusted_status = known.status == semantic::EpistemicStatus::StructuralDerivation ||
                              known.status == semantic::EpistemicStatus::SymbolicVerification ||
                              known.status == semantic::EpistemicStatus::FormalVerification;
  const bool trusted_evidence = std::any_of(known.evidence.begin(), known.evidence.end(), [](const auto& evidence) {
    return evidence.type == "machine_executable_equality" || evidence.type == "symbolic_derivation" ||
           evidence.type == "formal_certificate";
  });
  return (trusted_status || trusted_evidence) &&
         candidate.operands[0]->canonical() == known.operands[1]->canonical() &&
         candidate.operands[1]->canonical() == known.operands[0]->canonical();
}

bool contains_any(const std::set<StableId>& left, const std::set<StableId>& right) {
  return std::any_of(left.begin(), left.end(), [&](const auto& id) { return right.count(id) != 0; });
}

semantic::Provenance generation_provenance(const GeneratorContext& context, GenerationSchema schema,
                                           const std::vector<StableId>& facts) {
  semantic::Provenance provenance;
  provenance.entries.push_back({context.state.problem.stable_id, "research_problem",
                                context.state.problem.theory.version,
                                std::string("v3.2|") + to_string(schema)});
  for (const auto& id : facts)
    provenance.entries.push_back({id, "visible_trusted_fact", context.state.problem.theory.version,
                                  "generation premise"});
  return provenance;
}

semantic::Judgment make_judgment(const ResearchState& state, semantic::JudgmentKind kind,
                                 std::vector<semantic::ExpressionPtr> operands, std::string relation) {
  semantic::Judgment statement;
  statement.kind = kind;
  statement.context_id = state.problem.context.id;
  statement.regime = state.problem.context.active_regime;
  statement.operands = std::move(operands);
  statement.relation_name = std::move(relation);
  statement.status = semantic::EpistemicStatus::StructuralCandidate;
  statement.refresh_id();
  return statement;
}

void add_trace_for_attempt(GeneratorContext& context, const Conjecture& conjecture,
                           const std::vector<StableId>& facts) {
  context.result.provenance.add_node({"", TraceNodeKind::Conjecture, conjecture.stable_id});
  context.result.provenance.add_edge({"", context.state.problem.stable_id, conjecture.stable_id,
                                      TraceEdgeKind::GeneratedFrom});
  for (const auto& fact : facts)
    context.result.provenance.add_edge({"", fact, conjecture.stable_id, TraceEdgeKind::DependsOn});
}

void record_failure(GeneratorContext& context, GenerationSchema schema, FailureReason reason,
                    std::string detail, const std::vector<StableId>& assumptions = {}) {
  FailureRecord failure;
  failure.strategy_id = std::string("generation-schema:") + to_string(schema);
  failure.state_id = context.state.stable_id;
  failure.assumptions = assumptions;
  failure.reason = reason;
  failure.detail = std::move(detail);
  failure.scope_id = "v3.2-structural-generation";
  failure.provenance = generation_provenance(context, schema, assumptions);
  failure.refresh_id();
  context.result.failures.push_back(std::move(failure));
}

bool begin_attempt(GeneratorContext& context, GenerationSchema schema) {
  if (context.stopped) return false;
  if (context.policy.constructor_budget != 0 &&
      context.result.metrics.raw_constructor_attempts >= context.policy.constructor_budget) {
    context.stopped = true;
    context.result.termination = GenerationTermination::BudgetEnded;
    context.result.status_reason = "constructor budget ended";
    return false;
  }
  ++context.result.metrics.raw_constructor_attempts;
  (void)schema;
  return true;
}

semantic::TypeCheckResult checked_type(GeneratorContext& context, const semantic::ExpressionPtr& expression) {
  if (context.policy.semantic_check_budget != 0 &&
      context.result.metrics.semantic_checks >= context.policy.semantic_check_budget) {
    context.stopped = true;
    context.result.termination = GenerationTermination::BudgetEnded;
    context.result.status_reason = "semantic-check budget ended";
    return {semantic::TypeCheckStatus::Unknown, semantic::TypeRef::unknown(), "semantic-check budget ended"};
  }
  ++context.result.metrics.semantic_checks;
  return semantic::type_check(expression, context.state.problem.theory, context.state.problem.context);
}

void append_rejected_attempt(GeneratorContext& context, GenerationSchema schema, FailureReason reason,
                             std::string detail, std::vector<StableId> facts = {},
                             std::vector<std::string> expressions = {}) {
  GenerationAttempt attempt;
  attempt.schema = schema;
  attempt.status = reason == FailureReason::UnsupportedLanguage ? GenerationAttemptStatus::Unsupported
                                                                : GenerationAttemptStatus::Rejected;
  attempt.failure_reason = reason;
  attempt.reason = std::move(detail);
  attempt.visible_fact_ids = std::move(facts);
  attempt.constructed_expressions = std::move(expressions);
  if (attempt.status == GenerationAttemptStatus::Unsupported) {
    context.result.unsupported_candidates.push_back(attempt);
    ++context.result.metrics.unsupported_candidates;
  } else {
    context.result.rejected_generation_attempts.push_back(attempt);
  }
  record_failure(context, schema, reason, attempt.reason, attempt.visible_fact_ids);
}

void rejected_attempt(GeneratorContext& context, GenerationSchema schema, FailureReason reason,
                      std::string detail, std::vector<StableId> facts = {},
                      std::vector<std::string> expressions = {}) {
  if (!begin_attempt(context, schema)) return;
  append_rejected_attempt(context, schema, reason, std::move(detail), std::move(facts), std::move(expressions));
}

bool candidate_is_target_restatement(const GeneratorContext& context, const semantic::Judgment& statement) {
  if (context.state.problem.question.target_judgment &&
      judgments_equivalent_under_contract(context.state.problem, statement,
                                          *context.state.problem.question.target_judgment)) return true;
  for (const auto& goal : context.state.active_goals)
    if (judgments_equivalent_under_contract(context.state.problem, statement, goal.judgment)) return true;
  for (const auto& goal : context.state.unresolved_goals)
    if (judgments_equivalent_under_contract(context.state.problem, statement, goal.judgment)) return true;
  return false;
}

std::vector<semantic::Judgment> known_for_context(const GeneratorContext& context) {
  return known_statements(context.state);
}

NoveltyStatus classify_novelty(const GeneratorContext& context, const semantic::Judgment& statement) {
  const auto known = known_for_context(context);
  for (const auto& item : known) {
    if (statement.canonical() == item.canonical()) return NoveltyStatus::DuplicateKnownTheorem;
    if (safe_reversed_equality(statement, item)) return NoveltyStatus::EquivalentKnownTheorem;
    if (same_unordered_operands(statement, item)) return NoveltyStatus::SyntacticVariant;
  }
  for (const auto& conjecture : context.state.generated_conjectures)
    if (conjecture.statement.canonical() == statement.canonical()) return NoveltyStatus::DuplicateKnownTheorem;
  return NoveltyStatus::GenuineStructuralCandidate;
}

semantic::ProofObligation make_obligation(const GeneratorContext& context, const Conjecture& conjecture,
                                         std::string label, std::string reason) {
  semantic::ProofObligation obligation;
  obligation.label = std::move(label);
  obligation.target = conjecture.statement;
  obligation.reason = std::move(reason);
  obligation.provenance = conjecture.provenance;
  // Conjecture dependencies also contain typed operator identities used to
  // construct the expression. Those are structural inputs, not unproved
  // premises. Only explicit trusted facts or repository lemmas may block a
  // proof-obligation agenda item.
  for (const auto& dependency : conjecture.dependencies) {
    const auto trusted_fact = [&](const auto& facts) {
      return std::any_of(facts.begin(), facts.end(), [&](const auto& fact) {
        return fact.id == dependency &&
               (fact.status == semantic::EpistemicStatus::StructuralDerivation ||
                fact.status == semantic::EpistemicStatus::SymbolicVerification ||
                fact.status == semantic::EpistemicStatus::FormalVerification);
      });
    };
    const auto* lemma = context.state.lemma_repository.find(dependency);
    if (trusted_fact(context.state.problem.knowledge.axioms) ||
        trusted_fact(context.state.problem.knowledge.trusted_facts) ||
        trusted_fact(context.state.problem.knowledge.derived_trusted_facts) ||
        trusted_fact(context.state.problem.theory.facts) ||
        (lemma && lemma->trusted && !lemma->invalidated)) {
      obligation.dependency_ids.push_back(dependency);
    }
  }
  obligation.origin_id = conjecture.stable_id;
  obligation.context = context.state.problem.context;
  obligation.regime = context.state.problem.context.active_regime;
  obligation.required_evidence = "exact-or-formal-verification";
  obligation.refresh_id();
  return obligation;
}

bool emit_candidate(GeneratorContext& context, GenerationSchema schema, semantic::Judgment statement,
                    std::vector<StableId> dependencies, std::vector<StableId> visible_facts,
                    std::vector<std::string> expressions, std::string reason,
                    UtilityStatus utility, bool open, bool auxiliary,
                    std::string obligation_label, std::string obligation_reason) {
  if (!begin_attempt(context, schema)) return false;
  if (dependencies.size() > context.policy.max_dependency_count) {
    append_rejected_attempt(context, schema, FailureReason::MissingPremise,
                            "dependency count exceeds generation policy", std::move(visible_facts), std::move(expressions));
    return false;
  }
  if (expression_depth(statement.operands.empty() ? nullptr : statement.operands.front()) >
      context.policy.max_expression_depth) {
    append_rejected_attempt(context, schema, FailureReason::NoProgress,
                            "expression depth exceeds generation policy", std::move(visible_facts), std::move(expressions));
    return false;
  }

  const bool target_restatement = candidate_is_target_restatement(context, statement);
  // Legacy V3.2 fixtures intentionally exercise direct target-restatement
  // rejection. The new target boundary is opt-in through a declared
  // ResearchProblem relation contract, so those historical identities remain
  // byte-for-byte stable while contracted targets can be retained as proof
  // obligations.
  const bool contracted_target = std::any_of(
      context.state.problem.relation_contracts.begin(), context.state.problem.relation_contracts.end(),
      [&](const auto& contract) {
        if (contract.relation_name == statement.relation_name) return true;
        if (context.state.problem.question.target_judgment &&
            contract.relation_name == context.state.problem.question.target_judgment->relation_name) return true;
        return std::any_of(context.state.active_goals.begin(), context.state.active_goals.end(),
                           [&](const auto& goal) { return contract.relation_name == goal.judgment.relation_name; });
      });
  const bool structural_target = target_restatement && contracted_target && !dependencies.empty();
  const auto operator_ids = statement_operator_ids(statement);
  const bool relevant = contains_any(operator_ids, context.goal_operators) ||
                        contains_any(operator_ids, context.relevant_operators) ||
                        schema == GenerationSchema::BridgeLemma;
  if (context.policy.require_active_goal_relevance && !relevant) {
    ++context.result.metrics.pre_generation_branches_avoided;
    append_rejected_attempt(context, schema, FailureReason::NoProgress,
                            "candidate is outside the active ResearchProblem relevance slice",
                            std::move(visible_facts), std::move(expressions));
    return false;
  }
  if (target_restatement && !structural_target) {
    ++context.result.metrics.target_restatements_rejected;
    GenerationAttempt attempt;
    attempt.schema = schema;
    attempt.status = GenerationAttemptStatus::Duplicate;
    attempt.failure_reason = FailureReason::DuplicateState;
    attempt.statement_canonical = statement.canonical();
    attempt.reason = "direct target/active-goal restatement is not a novel conjecture";
    attempt.visible_fact_ids = visible_facts;
    attempt.constructed_expressions = expressions;
    attempt.target_restatement = true;
    attempt.intermediate_claim = false;
    context.result.duplicate_or_equivalent_candidates.push_back(std::move(attempt));
    record_failure(context, schema, FailureReason::DuplicateState,
                   "direct target/active-goal restatement rejected", visible_facts);
    return false;
  }

  // A target-shaped construction with visible dependencies is retained as a
  // structural result, but it always receives a proof obligation below. This
  // is the explicit structural-to-target boundary: structure never closes a
  // target by itself.
  const bool effective_open = structural_target ? false : open;

  Conjecture conjecture;
  conjecture.statement = std::move(statement);
  conjecture.required_context = context.state.problem.context;
  conjecture.regime = context.state.problem.context.active_regime;
  conjecture.generation_reason = std::move(reason);
  conjecture.generation_schema = to_string(schema);
  conjecture.visible_fact_ids = visible_facts;
  conjecture.constructed_expressions = expressions;
  conjecture.target_restatement = structural_target;
  conjecture.intermediate_claim = !structural_target;
  conjecture.dependencies = dependencies;
  conjecture.provenance = generation_provenance(context, schema, visible_facts);
  conjecture.novelty = classify_novelty(context, conjecture.statement);
  conjecture.utility = utility;
  conjecture.status = effective_open ? ConjectureStatus::Open : ConjectureStatus::StructurallySupported;
  conjecture.evidence = effective_open ? EvidenceStatus::None : EvidenceStatus::Structural;
  conjecture.statement.status = semantic::EpistemicStatus::StructuralCandidate;
  conjecture.statement.refresh_id();
  conjecture.refresh_id();

  if (conjecture.novelty == NoveltyStatus::DuplicateKnownTheorem ||
      conjecture.novelty == NoveltyStatus::EquivalentKnownTheorem ||
      conjecture.novelty == NoveltyStatus::SyntacticVariant ||
      !context.candidate_ids.insert(conjecture.stable_id).second) {
    GenerationAttempt attempt;
    attempt.schema = schema;
    attempt.status = GenerationAttemptStatus::Duplicate;
    attempt.failure_reason = FailureReason::DuplicateState;
    attempt.candidate_id = conjecture.stable_id;
    attempt.statement_canonical = conjecture.statement.canonical();
    attempt.reason = conjecture.novelty == NoveltyStatus::EquivalentKnownTheorem
                         ? "safe canonical equivalence matched a known statement"
                         : conjecture.novelty == NoveltyStatus::SyntacticVariant
                               ? "syntactic variant matched a known statement"
                               : "known or already-generated statement";
    attempt.visible_fact_ids = visible_facts;
    attempt.constructed_expressions = expressions;
    context.result.duplicate_or_equivalent_candidates.push_back(std::move(attempt));
    if (conjecture.novelty == NoveltyStatus::DuplicateKnownTheorem) ++context.result.metrics.known_duplicates;
    else if (conjecture.novelty == NoveltyStatus::EquivalentKnownTheorem) ++context.result.metrics.known_equivalent;
    else ++context.result.metrics.syntactic_variants;
    ++context.result.metrics.quotient_reductions;
    record_failure(context, schema, FailureReason::DuplicateState, "known/equivalent candidate was deduplicated",
                   visible_facts);
    return false;
  }

  if (context.policy.max_proof_obligations != 0 &&
      context.result.proof_obligations.size() >= context.policy.max_proof_obligations) {
    context.stopped = true;
    context.result.termination = GenerationTermination::BudgetEnded;
    context.result.status_reason = "proof-obligation budget ended";
    record_failure(context, schema, FailureReason::ResourceBudgetEnded,
                   "proof-obligation budget ended before candidate materialization", visible_facts);
    return false;
  }

  if (effective_open && !context.policy.retain_open_candidates) {
    ++context.result.metrics.pre_generation_branches_avoided;
    append_rejected_attempt(context, schema, FailureReason::MissingPremise,
                            "open candidate is disabled by policy", visible_facts, expressions);
    return false;
  }
  if (conjecture.novelty == NoveltyStatus::GenuineStructuralCandidate) ++context.result.metrics.novelty_candidates;
  ++context.result.metrics.generated_candidates;
  ++context.result.metrics.unique_conjectures;
  if (effective_open) ++context.result.metrics.open_candidates;
  GenerationAttempt attempt;
  attempt.schema = schema;
  attempt.status = effective_open ? GenerationAttemptStatus::Open : GenerationAttemptStatus::Generated;
  attempt.candidate_id = conjecture.stable_id;
  attempt.statement_canonical = conjecture.statement.canonical();
  attempt.reason = conjecture.generation_reason;
  attempt.visible_fact_ids = visible_facts;
  attempt.constructed_expressions = expressions;
  attempt.intermediate_claim = !structural_target;
  if (effective_open) ++context.result.metrics.unknown_decisions;
  if (effective_open && !context.policy.retain_unknown_candidates) {
    ++context.result.metrics.pre_generation_branches_avoided;
    append_rejected_attempt(context, schema, FailureReason::UnsupportedLanguage,
                            "unknown/open candidate disabled by policy", visible_facts, expressions);
    return false;
  }
  if (effective_open) context.result.rejected_generation_attempts.push_back(attempt);

  const auto obligation = make_obligation(context, conjecture, std::move(obligation_label),
                                           std::move(obligation_reason));
  context.result.proof_obligations.push_back(obligation);
  ++context.result.metrics.proof_obligations;
  add_trace_for_attempt(context, conjecture, visible_facts);
  if (auxiliary) context.result.generated_auxiliary_lemmas.push_back(std::move(conjecture));
  else context.result.generated_conjectures.push_back(std::move(conjecture));
  return true;
}

void add_missing_premise(GeneratorContext& context, GenerationSchema schema, std::string reason,
                         const std::vector<StableId>& facts = {}) {
  rejected_attempt(context, schema, FailureReason::MissingPremise, std::move(reason), facts);
}

std::vector<std::pair<semantic::ExpressionPtr, std::vector<std::string>>> nested_compositions(
    const semantic::ExpressionPtr& expression) {
  std::vector<std::pair<semantic::ExpressionPtr, std::vector<std::string>>> result;
  if (!expression || expression->kind != semantic::ExpressionKind::Composition || expression->children.size() != 2)
    return result;
  const auto& outer = expression->children[0];
  const auto& inner = expression->children[1];
  if (inner && inner->kind == semantic::ExpressionKind::Composition) {
    result.push_back({inner, {inner->canonical()}});
  }
  if (outer && outer->kind == semantic::ExpressionKind::Composition) {
    result.push_back({outer, {outer->canonical()}});
  }
  for (const auto& child : expression->children) {
    auto nested = nested_compositions(child);
    result.insert(result.end(), nested.begin(), nested.end());
  }
  return result;
}

}  // namespace

ConjectureGenerationResult ConjectureGenerator::generate(
    const ResearchState& state, const ConjectureGenerationPolicy& policy) const {
  GeneratorContext context{state, policy, ConjectureGenerationResult{}, {}, {}, {}, {}, false};
  context.result.resources = state.resources;
  context.result.relevance_slice = GenerationRelevanceAnalyzer{}.analyze(state);
  if (policy.allows(GenerationSchema::CompositionConsequence)) {
    const auto full_operator_count = state.problem.theory.operators.size();
    const auto sliced_operator_count = context.result.relevance_slice.operator_ids.size();
    if (full_operator_count > sliced_operator_count)
      context.result.metrics.pre_generation_branches_avoided +=
          full_operator_count * full_operator_count - sliced_operator_count * sliced_operator_count;
  }
  context.visible_facts = collect_visible_facts(state);
  context.relevant_operators.insert(context.result.relevance_slice.operator_ids.begin(),
                                    context.result.relevance_slice.operator_ids.end());
  for (const auto& goal : state.active_goals) {
    const auto ids = statement_operator_ids(goal.judgment);
    context.goal_operators.insert(ids.begin(), ids.end());
  }
  for (const auto& goal : state.unresolved_goals) {
    const auto ids = statement_operator_ids(goal.judgment);
    context.goal_operators.insert(ids.begin(), ids.end());
  }

  const auto validation = ResearchProblemValidator{}.validate(state.problem);
  if (validation.status == ValidationStatus::Invalid) {
    context.result.termination = GenerationTermination::InvalidProblem;
    context.result.status_reason = "ResearchProblem validation failed";
    return std::move(context.result);
  }
  if (validation.status == ValidationStatus::Unsupported) {
    context.result.termination = GenerationTermination::UnsupportedLanguage;
    context.result.status_reason = "ResearchProblem target is outside the supported generation language";
    return std::move(context.result);
  }
  if (validation.status == ValidationStatus::Unknown) {
    context.result.termination = GenerationTermination::IncompleteUnknown;
    context.result.status_reason = "ResearchProblem validation contains UNKNOWN decisions";
    return std::move(context.result);
  }

  const auto& theory = state.problem.theory;
  auto operator_ids = context.result.relevance_slice.operator_ids;
  const auto ref = [&](const StableId& id) { return operator_expression(theory, id); };

  if (policy.allows(GenerationSchema::CompositionConsequence) ||
      policy.allows(GenerationSchema::PropertyPropagation) ||
      policy.allows(GenerationSchema::IndexedGradedConsequence)) {
    for (const auto& outer_id : operator_ids) {
      for (const auto& inner_id : operator_ids) {
        if (context.stopped) break;
        const auto outer = ref(outer_id);
        const auto inner = ref(inner_id);
        if (!outer || !inner) continue;
        const auto composition = semantic::Expression::composition(outer, inner);
        if (expression_depth(composition) > policy.max_expression_depth) {
          ++context.result.metrics.pre_generation_branches_avoided;
          continue;
        }
        const auto typed = checked_type(context, composition);
        if (context.stopped) break;
        if (typed.status == semantic::TypeCheckStatus::Invalid) {
          if (policy.allows(GenerationSchema::CompositionConsequence))
            rejected_attempt(context, GenerationSchema::CompositionConsequence, FailureReason::TypeMismatch,
                             "outer domain and inner codomain are incompatible", {}, {composition->canonical()});
          continue;
        }
        if (typed.status == semantic::TypeCheckStatus::Unknown) {
          ++context.result.metrics.unknown_decisions;
          rejected_attempt(context, GenerationSchema::CompositionConsequence, FailureReason::UnsupportedLanguage,
                           "composition typing is UNKNOWN", {}, {composition->canonical()});
          continue;
        }
        if (policy.allows(GenerationSchema::CompositionConsequence)) {
          auto statement = make_judgment(state, semantic::JudgmentKind::Definedness, {composition}, "defined");
          emit_candidate(context, GenerationSchema::CompositionConsequence, std::move(statement),
                         {outer_id, inner_id}, {}, {composition->canonical()},
                         "typed composition is constructible; definedness remains an explicit obligation",
                         UtilityStatus::ReducesProofObligations, false, false, "composition-definedness",
                         "prove definedness and regime compatibility of the typed composition");
        }
        if (policy.allows(GenerationSchema::PropertyPropagation)) {
          StableId outer_fact;
          StableId inner_fact;
          const bool outer_linear = fact_has_property(context.visible_facts, outer_id, "linear", &outer_fact);
          const bool inner_linear = fact_has_property(context.visible_facts, inner_id, "linear", &inner_fact);
          std::vector<StableId> facts;
          if (outer_linear) facts.push_back(outer_fact);
          if (inner_linear) facts.push_back(inner_fact);
          auto property_statement = make_judgment(state, semantic::JudgmentKind::GenericRelation,
                                                  {composition}, "linear");
          if (outer_linear && inner_linear) {
            emit_candidate(context, GenerationSchema::PropertyPropagation, std::move(property_statement),
                           {outer_id, inner_id}, facts, {composition->canonical()},
                           "trusted linearity premises support composition-linearity propagation",
                           UtilityStatus::DirectlyAdvancesTarget, false, false, "linearity-propagation",
                           "verify the trusted linear-composition rule in the active regime");
          } else if (policy.retain_open_candidates) {
            add_missing_premise(context, GenerationSchema::PropertyPropagation,
                                "linearity premise is missing; an OPEN candidate is not fabricated", facts);
            emit_candidate(context, GenerationSchema::PropertyPropagation, std::move(property_statement),
                           {outer_id, inner_id}, facts, {composition->canonical()},
                           "composition is typed but linearity premises are incomplete",
                           UtilityStatus::PotentiallyRelevant, true, false, "missing-linearity-premise",
                           "establish linearity of every composition factor");
          }
        }
        if (policy.allows(GenerationSchema::IndexedGradedConsequence)) {
          const auto* outer_decl = theory.find_operator(outer_id);
          const auto* inner_decl = theory.find_operator(inner_id);
          if (outer_decl && inner_decl && (outer_decl->indexed() || inner_decl->indexed())) {
            auto indexed_statement = make_judgment(state, semantic::JudgmentKind::Definedness, {composition},
                                                   "indexed_graded_compatible");
            emit_candidate(context, GenerationSchema::IndexedGradedConsequence, std::move(indexed_statement),
                           {outer_id, inner_id}, {}, {composition->canonical()},
                           "explicit indexed/graded type compatibility yields an intermediate claim",
                           UtilityStatus::ReducesProofObligations, false, true, "indexed-graded-compatibility",
                           "prove index/grade successor compatibility");
          }
        }
      }
    }
  }

  // V3.5 reuses the existing composition/property rule for an already
  // trusted intermediate expression.  Open candidates never enter
  // visible_facts, so this is a genuine trusted lemma dependency rather than
  // a candidate-to-trust shortcut.
  if (!context.stopped && policy.allows(GenerationSchema::PropertyPropagation)) {
    for (const auto& visible : context.visible_facts) {
      if (!visible.judgment || visible.judgment->relation_name != "linear" ||
          visible.judgment->operands.empty() || expression_is_operator_ref(visible.judgment->operands.front())) continue;
      const auto outer_expression = visible.judgment->operands.front();
      for (const auto& inner_id : operator_ids) {
        if (context.stopped) break;
        const auto inner_expression = ref(inner_id);
        if (!inner_expression) continue;
        StableId inner_fact;
        if (!fact_has_property(context.visible_facts, inner_id, "linear", &inner_fact)) continue;
        const auto composition = semantic::Expression::composition(outer_expression, inner_expression);
        const auto typed = checked_type(context, composition);
        if (typed.status != semantic::TypeCheckStatus::Valid) continue;
        auto statement = make_judgment(state, semantic::JudgmentKind::GenericRelation,
                                       {composition}, "linear");
        emit_candidate(context, GenerationSchema::PropertyPropagation, std::move(statement),
                       {visible.id, inner_id}, {visible.id, inner_fact}, {composition->canonical()},
                       "trusted intermediate linearity and a trusted factor support composition-linearity propagation",
                       UtilityStatus::DirectlyAdvancesTarget, false, false, "linearity-propagation-after-lemma",
                       "verify the composition-linearity consequence from the trusted intermediate lemma");
      }
    }
  }

  if (!context.stopped && policy.allows(GenerationSchema::InverseConsequence)) {
    for (const auto& id : operator_ids) {
      const auto expression = ref(id);
      if (!expression) continue;
      StableId supporting_fact;
      if (!fact_has_property(context.visible_facts, id, "invertible", &supporting_fact)) {
        add_missing_premise(context, GenerationSchema::InverseConsequence,
                            "invertibility is absent; no inverse claim is trusted", {id});
        continue;
      }
      const auto inverse = semantic::Expression::inverse_candidate(expression, "two_sided_inverse");
      const auto typed = checked_type(context, inverse);
      if (context.stopped) break;
      if (typed.status != semantic::TypeCheckStatus::Valid) {
        rejected_attempt(context, GenerationSchema::InverseConsequence, FailureReason::TypeMismatch,
                         "inverse candidate is not typeable", {supporting_fact}, {inverse->canonical()});
        continue;
      }
      auto statement = make_judgment(state, semantic::JudgmentKind::InverseLaw, {inverse, expression},
                                     "inverse_candidate");
      emit_candidate(context, GenerationSchema::InverseConsequence, std::move(statement), {id, supporting_fact},
                     {supporting_fact}, {inverse->canonical()},
                     "invertibility is visible, but the inverse law remains an explicit proof obligation",
                     UtilityStatus::DirectlyAdvancesTarget, false, false, "inverse-law",
                     "verify both inverse compositions in the declared regime");
    }
  }

  if (!context.stopped && policy.allows(GenerationSchema::AdjointConsequence)) {
    for (const auto& id : operator_ids) {
      const auto expression = ref(id);
      if (!expression) continue;
      const auto adjoint = semantic::Expression::adjoint(expression);
      const auto typed = checked_type(context, adjoint);
      if (context.stopped) break;
      if (typed.status != semantic::TypeCheckStatus::Valid) {
        rejected_attempt(context, GenerationSchema::AdjointConsequence, FailureReason::TypeMismatch,
                         "adjoint candidate is not typeable", {id}, {adjoint->canonical()});
        continue;
      }
      const bool inner_product = has_inner_product_structure(state.problem.context);
      auto statement = make_judgment(state, semantic::JudgmentKind::Definedness, {adjoint}, "adjoint_defined");
      emit_candidate(context, GenerationSchema::AdjointConsequence, std::move(statement), {id}, {},
                     {adjoint->canonical()}, inner_product
                         ? "inner-product structure is visible; adjoint candidate is structurally admissible"
                         : "inner-product structure is missing; adjoint candidate remains OPEN",
                     inner_product ? UtilityStatus::DirectlyAdvancesTarget : UtilityStatus::PotentiallyRelevant,
                     !inner_product, false, "adjoint-structure",
                     "establish the required inner-product structure and adjoint law");
    }
  }

  if (!context.stopped && policy.allows(GenerationSchema::CommutationEqualityConsequence)) {
    for (const auto& visible : context.visible_facts) {
      const auto& fact = *visible.judgment;
      if (fact.kind != semantic::JudgmentKind::Commutation || fact.operands.size() != 2 ||
          fact.relation_name != "commutes_with") continue;
      StableId left;
      StableId right;
      if (!expression_is_operator_ref(fact.operands[0], &left) || !expression_is_operator_ref(fact.operands[1], &right)) continue;
      const auto left_expression = ref(left);
      const auto right_expression = ref(right);
      if (!left_expression || !right_expression) continue;
      const auto forward = semantic::Expression::composition(left_expression, right_expression);
      const auto reverse = semantic::Expression::composition(right_expression, left_expression);
      const auto forward_type = checked_type(context, forward);
      const auto reverse_type = checked_type(context, reverse);
      if (context.stopped) break;
      if (forward_type.status != semantic::TypeCheckStatus::Valid ||
          reverse_type.status != semantic::TypeCheckStatus::Valid) {
        rejected_attempt(context, GenerationSchema::CommutationEqualityConsequence, FailureReason::TypeMismatch,
                         "commutation equality requires two typed compositions", {visible.id},
                         {forward->canonical(), reverse->canonical()});
        continue;
      }
      auto statement = make_judgment(state, semantic::JudgmentKind::Equality, {forward, reverse},
                                     "commutation_consequence");
      statement.rewrite_direction = semantic::RewriteDirection::Both;
      statement.refresh_id();
      emit_candidate(context, GenerationSchema::CommutationEqualityConsequence, std::move(statement),
                     {visible.id, left, right}, {visible.id}, {forward->canonical(), reverse->canonical()},
                     "trusted commutation premise yields an equality-shaped consequence",
                     UtilityStatus::ReducesProofObligations, false, false, "commutation-equality",
                     "verify equality from the trusted commutation premise");
    }
  }

  if (!context.stopped && policy.allows(GenerationSchema::DecompositionLemma)) {
    auto inspect_goal = [&](const GoalRecord& goal) {
      for (const auto& operand : goal.judgment.operands) {
        for (const auto& [intermediate, expressions] : nested_compositions(operand)) {
          if (context.stopped) break;
          auto statement = make_judgment(state, semantic::JudgmentKind::Definedness, {intermediate},
                                         "decomposition_intermediate");
          const auto ids = statement_operator_ids(statement);
          std::vector<StableId> dependencies(ids.begin(), ids.end());
          emit_candidate(context, GenerationSchema::DecompositionLemma, std::move(statement), dependencies, {},
                         expressions, "deeper goal exposes a smaller typed intermediate composition",
                         UtilityStatus::ReducesProofObligations, false, true, "decomposition-intermediate",
                         "prove the intermediate composition before using the deeper chain");
        }
      }
    };
    for (const auto& goal : state.active_goals) inspect_goal(goal);
    for (const auto& goal : state.unresolved_goals) inspect_goal(goal);
  }

  if (!context.stopped && policy.allows(GenerationSchema::BridgeLemma)) {
    std::vector<const GoalRecord*> goals;
    for (const auto& goal : state.active_goals) goals.push_back(&goal);
    for (const auto& goal : state.unresolved_goals) goals.push_back(&goal);
    for (std::size_t left_index = 0; left_index < goals.size(); ++left_index) {
      for (std::size_t right_index = left_index + 1; right_index < goals.size(); ++right_index) {
        std::set<StableId> left_ids = statement_operator_ids(goals[left_index]->judgment);
        const auto right_ids = statement_operator_ids(goals[right_index]->judgment);
        std::vector<StableId> shared;
        std::set_intersection(left_ids.begin(), left_ids.end(), right_ids.begin(), right_ids.end(),
                              std::back_inserter(shared));
        for (const auto& shared_id : shared) {
          const auto shared_expression = ref(shared_id);
          if (!shared_expression) continue;
          auto statement = make_judgment(state, semantic::JudgmentKind::GenericRelation,
                                         {shared_expression}, "bridge_intermediate");
          emit_candidate(context, GenerationSchema::BridgeLemma, std::move(statement),
                         {goals[left_index]->stable_id, goals[right_index]->stable_id, shared_id}, {},
                         {shared_expression->canonical()}, "two active goals share a typed intermediate operator",
                         UtilityStatus::BridgesSubproblems, false, true, "bridge-intermediate",
                         "show how the shared intermediate connects both subgoals");
        }
      }
    }
  }

  if (context.result.termination != GenerationTermination::BudgetEnded) {
    if (context.result.metrics.unknown_decisions != 0)
      context.result.termination = GenerationTermination::IncompleteUnknown;
    else
      context.result.termination = GenerationTermination::ExhaustedRelativeScope;
  }
  if (context.result.termination == GenerationTermination::BudgetEnded) ++context.result.metrics.budget_ended_cases;
  if (context.result.termination == GenerationTermination::ExhaustedRelativeScope)
    ++context.result.metrics.relative_exhaustion_cases;
  if (context.result.generated_conjectures.size() + context.result.generated_auxiliary_lemmas.size() > 1)
    context.result.metrics.multi_candidate_cases = 1;

  context.result.resources.generated_states += context.result.generated_conjectures.size() +
                                              context.result.generated_auxiliary_lemmas.size();
  context.result.resources.proof_obligations += context.result.proof_obligations.size();
  context.result.resources.consumed_structural_budget += context.result.metrics.raw_constructor_attempts;
  const auto before_digest = context.result.canonical();
  context.result.generation_digest = semantic::deterministic_id("v3.2-generation", before_digest);
  const auto candidate_snapshot = [&]() {
    std::vector<std::string> values;
    for (const auto& conjecture : context.result.generated_conjectures) values.push_back(conjecture.canonical());
    for (const auto& conjecture : context.result.generated_auxiliary_lemmas) values.push_back(conjecture.canonical());
    std::sort(values.begin(), values.end());
    std::string joined;
    for (const auto& value : values) joined += value;
    return joined;
  }();
  context.result.pre_verification_candidate_digest =
      semantic::deterministic_id("v3.2-pre-verification", candidate_snapshot);
  return std::move(context.result);
}

GenerationMaterialization ConjectureGenerator::materialize(
    const ResearchState& state, const ConjectureGenerationResult& result) const {
  GenerationMaterialization materialized;
  materialized.state = state;
  materialized.generation_digest = result.generation_digest;
  if (result.generation_digest.empty()) {
    materialized.reason = "generation result has no digest";
    return materialized;
  }
  for (const auto& conjecture : result.generated_conjectures)
    materialized.state.generated_conjectures.push_back(conjecture);
  for (const auto& conjecture : result.generated_auxiliary_lemmas)
    materialized.state.generated_conjectures.push_back(conjecture);
  for (const auto& obligation : result.proof_obligations)
    materialized.state.open_proof_obligations.push_back(obligation);
  for (const auto& failure : result.failures) materialized.state.failure_memory.remember(failure);
  for (const auto& node : result.provenance.nodes) materialized.state.provenance_graph.add_node(node);
  for (const auto& edge : result.provenance.edges) materialized.state.provenance_graph.add_edge(edge);
  if (state.problem.policy.enable_evidence_preserving_closure) {
    std::vector<Conjecture> candidates = result.generated_conjectures;
    candidates.insert(candidates.end(), result.generated_auxiliary_lemmas.begin(), result.generated_auxiliary_lemmas.end());
    for (const auto& conjecture : candidates) {
      // Relevance and safety are checked before creating a repository object.
      // A generated conjecture is never an axiom and never receives trusted
      // status at this boundary.
      if (conjecture.statement.canonical().empty() ||
          (conjecture.utility == UtilityStatus::Irrelevant && !conjecture.target_restatement) ||
          conjecture.statement.kind == semantic::JudgmentKind::Analogy ||
          conjecture.statement.kind == semantic::JudgmentKind::Correspondence ||
          conjecture.statement.kind == semantic::JudgmentKind::Approximation ||
          conjecture.statement.status == semantic::EpistemicStatus::NumericalSupport) continue;
      LemmaRecord lemma;
      lemma.statement = conjecture.statement;
      lemma.context = conjecture.required_context.id.empty() ? state.problem.context : conjecture.required_context;
      lemma.regime = conjecture.regime.id.empty() ? state.problem.context.active_regime : conjecture.regime;
      lemma.origin_state_id = state.stable_id;
      lemma.origin_strategy_id = conjecture.generation_schema;
      lemma.generation_provenance = conjecture.provenance;
      lemma.assumption_scope.reserve(lemma.context.assumptions.size());
      for (const auto& assumption : lemma.context.assumptions) lemma.assumption_scope.push_back(assumption.id);
      lemma.branch_scope = evidence_preserving_branch_scope(state.problem);
      for (const auto& dependency : conjecture.dependencies) {
        const auto repository_dependency = state.lemma_repository.find(dependency) != nullptr;
        const auto theory_dependency = std::any_of(state.problem.theory.facts.begin(), state.problem.theory.facts.end(),
                                                    [&](const auto& fact) {
                                                      return fact.id == dependency &&
                                                             (fact.status == semantic::EpistemicStatus::StructuralDerivation ||
                                                              fact.status == semantic::EpistemicStatus::SymbolicVerification ||
                                                              fact.status == semantic::EpistemicStatus::FormalVerification);
                                                    });
        if (repository_dependency || theory_dependency)
          lemma.dependencies.push_back({dependency, LemmaDependencyKind::Required});
      }
      for (const auto& obligation : result.proof_obligations) {
        if (obligation.target.canonical() == conjecture.statement.canonical() || obligation.origin_id == conjecture.stable_id)
          lemma.proof_obligations.push_back(obligation);
      }
      lemma.lifecycle = LemmaLifecycleState::Generated;
      lemma.trusted = false;
      lemma.refresh_id();
      const auto recorded = ResearchLifecycle::record_lemma_candidate(materialized.state, lemma);
      if (recorded.applied()) {
        materialized.state = recorded.state;
        materialized.generated_lemma_ids.push_back(lemma.lemma_id);
      }
    }
  }
  materialized.state.resources = result.resources;
  materialized.state.refresh_id();
  materialized.applied = true;
  materialized.reason = materialized.generated_lemma_ids.empty()
                           ? "generation result recorded; trusted lemma set unchanged"
                           : "generation result recorded; eligible conjectures retained as untrusted GENERATED lemmas";
  return materialized;
}

}  // namespace opforge::research::v3
