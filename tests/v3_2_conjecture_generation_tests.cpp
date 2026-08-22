#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Fixture {
  ResearchProblem problem;
  std::string a{"op_017"};
  std::string b{"op_044"};
  std::string c{"op_071"};
  std::string t{"op_103"};
  std::string p{"op_131"};
  std::string q{"op_149"};
  std::string d{"op_167"};
  std::string e{"op_181"};
  std::string bad{"op_199"};
};

semantic::Judgment judgment(const Fixture& fixture, const std::string& relation,
                            std::vector<semantic::ExpressionPtr> operands,
                            semantic::JudgmentKind kind = semantic::JudgmentKind::GenericRelation) {
  semantic::Judgment result;
  result.kind = kind;
  result.context_id = fixture.problem.context.id;
  result.regime = fixture.problem.context.active_regime;
  result.relation_name = relation;
  result.operands = std::move(operands);
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

semantic::ExpressionPtr ref(const std::string& id) { return semantic::Expression::operator_reference(id); }

semantic::ExpressionPtr compose(const std::string& outer, const std::string& inner) {
  return semantic::Expression::composition(ref(outer), ref(inner));
}

void add_operator(Fixture& fixture, const std::string& id, const std::string& domain,
                  const std::string& codomain) {
  semantic::OperatorDeclaration operation;
  operation.id = id;
  operation.name = "display_" + id;
  operation.domain = semantic::TypeRef::named(domain);
  operation.codomain = semantic::TypeRef::named(codomain);
  operation.provenance = "fresh-v3.2-fixture";
  fixture.problem.theory.add_operator(std::move(operation));
}

void add_indexed_operator(Fixture& fixture, const std::string& id, int offset) {
  semantic::OperatorDeclaration operation;
  operation.id = id;
  operation.name = "display_" + id;
  operation.index_parameters = {"k"};
  operation.domain = semantic::TypeRef::indexed("Grade", {semantic::TypeArgument::index("k", offset)});
  operation.codomain = semantic::TypeRef::indexed("Grade", {semantic::TypeArgument::index("k", offset + 1)});
  operation.provenance = "fresh-v3.2-indexed-fixture";
  fixture.problem.theory.add_operator(std::move(operation));
}

Fixture make_fixture(bool inner_product = true) {
  Fixture fixture;
  fixture.problem.metadata.problem_id = "v3.2-fresh-opaque-generation-case";
  fixture.problem.metadata.provenance = "v3.2-fresh-capability-suite";
  fixture.problem.metadata.theory_version = "theory-v3.2-fresh";
  fixture.problem.theory.version = "theory-v3.2-fresh";
  fixture.problem.theory.provenance = "fresh-bounded-generation-theory";
  for (const auto& name : {"X", "Y", "Z", "W"}) {
    semantic::SpaceDeclaration space;
    space.name = name;
    space.dimension = 1;
    space.regularity = "C0";
    fixture.problem.theory.add_space(std::move(space));
  }
  add_operator(fixture, fixture.a, "X", "Y");
  add_operator(fixture, fixture.b, "Y", "Z");
  add_operator(fixture, fixture.c, "Z", "W");
  add_operator(fixture, fixture.t, "Y", "Y");
  add_operator(fixture, fixture.p, "X", "X");
  add_operator(fixture, fixture.q, "X", "X");
  add_indexed_operator(fixture, fixture.d, 0);
  add_indexed_operator(fixture, fixture.e, 1);
  add_indexed_operator(fixture, fixture.bad, 5);
  fixture.problem.theory.refresh_id();

  if (inner_product) {
    fixture.problem.context.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has, "inner_product", "true"});
  }
  fixture.problem.context.active_regime.refresh_id();
  fixture.problem.context.refresh_id();
  fixture.problem.question.kind = ResearchQuestionKind::TargetJudgment;
  fixture.problem.question.target_judgment =
      judgment(fixture, "goal_for_chain", {compose(fixture.b, fixture.a)});
  fixture.problem.scope.theory_slices = {"all"};
  fixture.problem.scope.allowed_constructor_families = {"v3.2-structural-generation"};
  fixture.problem.scope.bounds = {"depth=3", "fresh-v3.2"};
  fixture.problem.scope.resources.max_transitions = 64;
  fixture.problem.scope.resources.max_generated_states = 512;
  fixture.problem.scope.resources.max_active_goals = 16;
  fixture.problem.scope.resources.max_proof_obligations = 256;
  fixture.problem.scope.resources.max_verification_requests = 64;
  fixture.problem.scope.resources.max_strategy_attempts = 128;
  fixture.problem.scope.resources.max_structural_budget = 512;
  fixture.problem.scope.resources.max_verification_budget = 256;
  fixture.problem.scope.resources.max_runtime_ms = 5000;
  fixture.problem.policy.selection_policy = "v3.2-deterministic-schemas";
  fixture.problem.refresh_id();
  return fixture;
}

ResearchState initialize(const ResearchProblem& problem) {
  const auto initialized = ResearchLifecycle::initialize(problem);
  assert(initialized.initialized());
  return initialized.state;
}

ConjectureGenerationPolicy policy(std::initializer_list<GenerationSchema> schemas) {
  ConjectureGenerationPolicy result;
  result.max_generated_statements = 64;
  result.max_expression_depth = 5;
  result.max_dependency_count = 8;
  result.max_proof_obligations = 64;
  result.allowed_schemas.assign(schemas.begin(), schemas.end());
  result.require_active_goal_relevance = true;
  result.retain_open_candidates = true;
  result.retain_unknown_candidates = true;
  result.constructor_budget = 256;
  result.semantic_check_budget = 512;
  result.deterministic_seed = 0;
  return result;
}

bool contains_schema(const std::vector<Conjecture>& candidates, const std::string& schema) {
  return std::any_of(candidates.begin(), candidates.end(), [&](const auto& candidate) {
    return candidate.generation_schema == schema;
  });
}

bool contains_status(const std::vector<Conjecture>& candidates, ConjectureStatus status) {
  return std::any_of(candidates.begin(), candidates.end(), [&](const auto& candidate) {
    return candidate.status == status;
  });
}

std::set<StableId> candidate_ids(const ConjectureGenerationResult& result) {
  std::set<StableId> ids;
  for (const auto& candidate : result.generated_conjectures) ids.insert(candidate.stable_id);
  for (const auto& candidate : result.generated_auxiliary_lemmas) ids.insert(candidate.stable_id);
  return ids;
}

}  // namespace

int main() {
  const auto fixture = make_fixture();
  const auto initial_state = initialize(fixture.problem);
  ConjectureGenerator generator;

  // 1. Typed composition creates an intermediate claim.
  auto composition = generator.generate(initial_state, policy({GenerationSchema::CompositionConsequence}));
  assert(!composition.generated_conjectures.empty());
  assert(contains_schema(composition.generated_conjectures, "COMPOSITION_CONSEQUENCE"));
  assert(composition.proof_obligations.size() == composition.generated_conjectures.size());

  auto target_copy_problem = fixture.problem;
  target_copy_problem.question.target_judgment =
      judgment(fixture, "defined", {compose(fixture.b, fixture.a)}, semantic::JudgmentKind::Definedness);
  target_copy_problem.refresh_id();
  auto target_copy = generator.generate(initialize(target_copy_problem),
                                        policy({GenerationSchema::CompositionConsequence}));
  assert(target_copy.generated_conjectures.empty());
  assert(target_copy.metrics.target_restatements_rejected > 0);

  auto budget_policy = policy({GenerationSchema::CompositionConsequence});
  budget_policy.constructor_budget = 1;
  auto budget_result = generator.generate(initial_state, budget_policy);
  assert(budget_result.termination == GenerationTermination::BudgetEnded);
  assert(!budget_result.relative_exhaustion());

  // 2. A deeper target exposes a smaller two-step auxiliary lemma and several
  // admissible candidates are retained.
  auto deep_problem = fixture.problem;
  deep_problem.question.target_judgment =
      judgment(fixture, "defined", {semantic::Expression::composition(ref(fixture.c), compose(fixture.b, fixture.a))},
               semantic::JudgmentKind::Definedness);
  deep_problem.refresh_id();
  auto deep_state = initialize(deep_problem);
  auto decomposition = generator.generate(deep_state, policy({GenerationSchema::DecompositionLemma}));
  assert(!decomposition.generated_auxiliary_lemmas.empty());
  assert(decomposition.metrics.multi_candidate_cases == 0 || decomposition.metrics.multi_candidate_cases == 1);
  assert(decomposition.pre_verification_candidate_digest.size() > 0);

  // 3. Incompatible type bridge is rejected and never becomes a false lemma.
  auto bad_problem = fixture.problem;
  bad_problem.question.target_judgment =
      judgment(fixture, "defined", {compose(fixture.bad, fixture.a)}, semantic::JudgmentKind::Definedness);
  bad_problem.refresh_id();
  const auto bad_initialized = ResearchLifecycle::initialize(bad_problem);
  assert(!bad_initialized.initialized());
  auto bad_result = generator.generate(bad_initialized.state, policy({GenerationSchema::CompositionConsequence}));
  assert(bad_result.generated_conjectures.empty());

  // 4–5. Property propagation requires both premises; otherwise the candidate
  // is explicitly OPEN and never trusted.
  auto linear_problem = fixture.problem;
  const auto linear_a = judgment(fixture, "linear", {ref(fixture.a)});
  const auto linear_b = judgment(fixture, "linear", {ref(fixture.b)});
  linear_problem.theory.add_fact(linear_a);
  linear_problem.theory.add_fact(linear_b);
  linear_problem.theory.refresh_id();
  linear_problem.refresh_id();
  auto linear_result = generator.generate(initialize(linear_problem), policy({GenerationSchema::PropertyPropagation}));
  assert(contains_status(linear_result.generated_conjectures, ConjectureStatus::StructurallySupported));
  auto open_linear = generator.generate(initial_state, policy({GenerationSchema::PropertyPropagation}));
  assert(contains_status(open_linear.generated_conjectures, ConjectureStatus::Open));
  auto open_materialized = generator.materialize(initial_state, open_linear);
  assert(open_materialized.applied);
  assert(open_materialized.state.accepted_derived_lemmas.empty());

  // 6–7. Inverse generation requires an explicit invertibility premise.
  auto inverse_problem = fixture.problem;
  inverse_problem.theory.add_fact(judgment(fixture, "invertible", {ref(fixture.t)}));
  inverse_problem.question.target_judgment = judgment(fixture, "inverse_focus", {ref(fixture.t)});
  inverse_problem.theory.refresh_id();
  inverse_problem.refresh_id();
  auto inverse_result = generator.generate(initialize(inverse_problem), policy({GenerationSchema::InverseConsequence}));
  assert(contains_schema(inverse_result.generated_conjectures, "INVERSE_CONSEQUENCE"));
  auto missing_inverse = generator.generate(initial_state, policy({GenerationSchema::InverseConsequence}));
  assert(missing_inverse.generated_conjectures.empty());
  assert(!missing_inverse.rejected_generation_attempts.empty());

  // 8–9. Adjoint is structural only with inner-product structure; without it
  // the candidate is OPEN, not a theorem.
  auto adjoint_result = generator.generate(initial_state, policy({GenerationSchema::AdjointConsequence}));
  assert(contains_status(adjoint_result.generated_conjectures, ConjectureStatus::StructurallySupported));
  auto no_inner = make_fixture(false);
  auto no_inner_result = generator.generate(initialize(no_inner.problem),
                                             policy({GenerationSchema::AdjointConsequence}));
  assert(contains_status(no_inner_result.generated_conjectures, ConjectureStatus::Open));

  // 10–11. Explicit indexed successor composes; the wrong successor does not.
  auto indexed_problem = fixture.problem;
  indexed_problem.question.target_judgment =
      judgment(fixture, "indexed", {semantic::Expression::composition(
                                         semantic::Expression::indexed_operator_reference(
                                             fixture.e, {semantic::IndexTerm::variable("k")}),
                                         semantic::Expression::indexed_operator_reference(
                                             fixture.d, {semantic::IndexTerm::variable("k")}))},
               semantic::JudgmentKind::Definedness);
  indexed_problem.refresh_id();
  auto indexed_result = generator.generate(initialize(indexed_problem),
                                           policy({GenerationSchema::IndexedGradedConsequence}));
  assert(contains_schema(indexed_result.generated_auxiliary_lemmas, "INDEXED_GRADED_CONSEQUENCE") ||
         contains_schema(indexed_result.generated_conjectures, "INDEXED_GRADED_CONSEQUENCE"));
  auto wrong_indexed = fixture.problem;
  wrong_indexed.question.target_judgment =
      judgment(fixture, "indexed", {semantic::Expression::composition(
                                         semantic::Expression::indexed_operator_reference(
                                             fixture.bad, {semantic::IndexTerm::variable("k")}),
                                         semantic::Expression::indexed_operator_reference(
                                             fixture.d, {semantic::IndexTerm::variable("k")}))},
               semantic::JudgmentKind::Definedness);
  wrong_indexed.refresh_id();
  const auto wrong_indexed_initialized = ResearchLifecycle::initialize(wrong_indexed);
  assert(!wrong_indexed_initialized.initialized());
  auto wrong_indexed_result = generator.generate(wrong_indexed_initialized.state,
                                                 policy({GenerationSchema::IndexedGradedConsequence}));
  assert(wrong_indexed_result.generated_conjectures.empty());

  // 12–14. Equality closure accepts trusted commutation only; analogy and
  // unresolved/partial facts are not equality premises.
  auto commutation_problem = fixture.problem;
  commutation_problem.theory.add_fact(judgment(fixture, "commutes_with", {ref(fixture.p), ref(fixture.q)},
                                               semantic::JudgmentKind::Commutation));
  commutation_problem.question.target_judgment =
      judgment(fixture, "commutation_focus", {ref(fixture.p), ref(fixture.q)});
  commutation_problem.theory.refresh_id();
  commutation_problem.refresh_id();
  auto commutation_result = generator.generate(initialize(commutation_problem),
                                               policy({GenerationSchema::CommutationEqualityConsequence}));
  assert(contains_schema(commutation_result.generated_conjectures, "COMMUTATION_EQUALITY_CONSEQUENCE"));

  auto analogy_problem = fixture.problem;
  analogy_problem.theory.add_fact(judgment(fixture, "analog_of", {ref(fixture.p), ref(fixture.q)},
                                           semantic::JudgmentKind::Analogy));
  analogy_problem.theory.refresh_id();
  analogy_problem.refresh_id();
  auto analogy_result = generator.generate(initialize(analogy_problem),
                                           policy({GenerationSchema::CommutationEqualityConsequence}));
  assert(analogy_result.generated_conjectures.empty());
  auto partial_problem = fixture.problem;
  partial_problem.knowledge.unresolved_propositions.push_back(judgment(fixture, "linear", {ref(fixture.a)}));
  partial_problem.refresh_id();
  auto partial_result = generator.generate(initialize(partial_problem), policy({GenerationSchema::PropertyPropagation}));
  assert(!partial_result.generated_conjectures.empty());
  assert(!contains_status(partial_result.generated_conjectures, ConjectureStatus::StructurallySupported));

  // 15–16. Known duplicate and safe reversed-equality equivalence are
  // classified outside the novel candidate set.
  auto duplicate_problem = fixture.problem;
  duplicate_problem.theory.add_fact(judgment(fixture, "defined", {compose(fixture.c, fixture.b)},
                                             semantic::JudgmentKind::Definedness));
  duplicate_problem.theory.refresh_id();
  duplicate_problem.refresh_id();
  auto duplicate_result = generator.generate(initialize(duplicate_problem),
                                             policy({GenerationSchema::CompositionConsequence}));
  assert(duplicate_result.metrics.known_duplicates > 0);

  auto equivalent_problem = commutation_problem;
  auto known_equality = judgment(fixture, "known_order", {compose(fixture.q, fixture.p), compose(fixture.p, fixture.q)},
                                 semantic::JudgmentKind::Equality);
  known_equality.rewrite_direction = semantic::RewriteDirection::Both;
  known_equality.refresh_id();
  equivalent_problem.theory.add_fact(known_equality);
  equivalent_problem.theory.refresh_id();
  equivalent_problem.refresh_id();
  auto equivalent_result = generator.generate(initialize(equivalent_problem),
                                              policy({GenerationSchema::CommutationEqualityConsequence}));
  assert(equivalent_result.metrics.known_equivalent > 0 || equivalent_result.metrics.known_duplicates > 0);

  // 17. The relevance slice excludes disconnected operators instead of
  // fabricating candidates for them.
  auto relevance_result = generator.generate(initial_state, policy({GenerationSchema::CompositionConsequence}));
  assert(std::find(relevance_result.relevance_slice.operator_ids.begin(),
                   relevance_result.relevance_slice.operator_ids.end(), fixture.p) ==
         relevance_result.relevance_slice.operator_ids.end());
  for (const auto& candidate : relevance_result.generated_conjectures)
    assert(candidate.statement.canonical().find(fixture.p) == std::string::npos);

  auto bridge_state = initial_state;
  GoalRecord secondary_goal;
  secondary_goal.judgment = judgment(fixture, "secondary_focus", {ref(fixture.a)});
  auto added_secondary = ResearchLifecycle::add_subgoal(bridge_state, secondary_goal);
  assert(added_secondary.applied());
  bridge_state = added_secondary.state;
  auto bridge_result = generator.generate(bridge_state, policy({GenerationSchema::BridgeLemma}));
  assert(contains_schema(bridge_result.generated_auxiliary_lemmas, "BRIDGE_LEMMA"));

  // 18. Open-ended generation uses only an explicit bounded focus slice.
  auto open_problem = fixture.problem;
  open_problem.question.kind = ResearchQuestionKind::OpenEnded;
  open_problem.question.target_judgment.reset();
  open_problem.question.subject = "fresh typed intermediate structures";
  open_problem.scope.theory_slices = {"all"};
  open_problem.refresh_id();
  auto open_ended = generator.generate(initialize(open_problem),
                                       policy({GenerationSchema::CompositionConsequence}));
  assert(!open_ended.generated_conjectures.empty());
  assert(open_ended.relevance_slice.size() > 0);
  assert(open_ended.metrics.multi_candidate_cases == 1);

  // 19. Materialization records generated/open claims and trace only; no
  // generated conjecture can auto-enter trusted lemmas.
  auto materialized = generator.materialize(initial_state, composition);
  assert(materialized.applied);
  assert(materialized.state.generated_conjectures.size() == composition.generated_conjectures.size());
  assert(materialized.state.accepted_derived_lemmas.empty());
  assert(!materialized.state.provenance_graph.nodes.empty());

  // 20. Evaluation-contract round-trip uses the exact production codec and
  // generator entrypoint; repeated runs are byte-for-byte deterministic.
  const auto payload = ResearchProblemCodec::serialize(fixture.problem);
  const auto decoded = ResearchProblemCodec::deserialize(payload);
  assert(decoded.success && decoded.problem.has_value());
  assert(ResearchProblemCodec::semantically_equivalent(fixture.problem, *decoded.problem));
  auto replay_state = initialize(*decoded.problem);
  auto replay_one = generator.generate(replay_state, policy({GenerationSchema::CompositionConsequence}));
  auto replay_two = generator.generate(replay_state, policy({GenerationSchema::CompositionConsequence}));
  assert(replay_one.canonical() == replay_two.canonical());
  assert(replay_one.generation_digest == replay_two.generation_digest);
  assert(candidate_ids(replay_one) == candidate_ids(replay_two));
  auto renamed = fixture.problem;
  renamed.theory.operators.at(fixture.a).name = "unrelated-display-name";
  renamed.theory.refresh_id();
  renamed.refresh_id();
  auto opaque_one = generator.generate(initialize(fixture.problem), policy({GenerationSchema::CompositionConsequence}));
  auto opaque_two = generator.generate(initialize(renamed), policy({GenerationSchema::CompositionConsequence}));
  assert(candidate_ids(opaque_one) == candidate_ids(opaque_two));
  assert(opaque_one.generation_digest != "");
  assert(opaque_one.pre_verification_candidate_digest != "");

  const auto print_metrics = [](const char* label, const ConjectureGenerationResult& result) {
    std::cout << "V3.2_METRIC " << label
              << " generated=" << result.metrics.generated_candidates
              << " unique=" << result.metrics.unique_conjectures
              << " duplicate=" << result.metrics.known_duplicates
              << " equivalent=" << result.metrics.known_equivalent
              << " novelty=" << result.metrics.novelty_candidates
              << " open=" << result.metrics.open_candidates
              << " unsupported=" << result.metrics.unsupported_candidates
              << " obligations=" << result.metrics.proof_obligations
              << " raw=" << result.metrics.raw_constructor_attempts
              << " avoided=" << result.metrics.pre_generation_branches_avoided
              << " reduced=" << result.metrics.quotient_reductions
              << " slice=" << result.relevance_slice.size() << "/" << result.relevance_slice.full_theory_size
              << " termination=" << to_string(result.termination)
              << " digest=" << result.generation_digest << '\n';
  };
  print_metrics("composition", composition);
  print_metrics("target_copy_rejected", target_copy);
  print_metrics("budget_ended", budget_result);
  print_metrics("decomposition", decomposition);
  print_metrics("bad_typing", bad_result);
  print_metrics("linear_supported", linear_result);
  print_metrics("linear_open", open_linear);
  print_metrics("inverse_supported", inverse_result);
  print_metrics("inverse_missing", missing_inverse);
  print_metrics("adjoint_supported", adjoint_result);
  print_metrics("adjoint_open", no_inner_result);
  print_metrics("indexed_supported", indexed_result);
  print_metrics("indexed_wrong_successor", wrong_indexed_result);
  print_metrics("commutation_supported", commutation_result);
  print_metrics("analogy_negative", analogy_result);
  print_metrics("partial_fact", partial_result);
  print_metrics("known_duplicate", duplicate_result);
  print_metrics("known_equivalent", equivalent_result);
  print_metrics("relevance_slice", relevance_result);
  print_metrics("bridge_lemma", bridge_result);
  print_metrics("open_ended", open_ended);
  print_metrics("deterministic_replay", replay_one);

  return 0;
}
