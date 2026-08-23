#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <set>
#include <string>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Fixture {
  ResearchProblem problem;
  std::string a{"op_017"};
  std::string b{"op_044"};
  std::string c{"op_071"};
  std::string p{"op_103"};
  std::string q{"op_131"};
};

semantic::ExpressionPtr op_ref(const std::string& id) { return semantic::Expression::operator_reference(id); }

semantic::ExpressionPtr compose(const std::string& outer, const std::string& inner) {
  return semantic::Expression::composition(op_ref(outer), op_ref(inner));
}

void add_space(Fixture& fixture, const std::string& name) {
  semantic::SpaceDeclaration space;
  space.name = name;
  space.dimension = 1;
  space.regularity = "C0";
  fixture.problem.theory.add_space(std::move(space));
}

void add_operator(Fixture& fixture, const std::string& id, const std::string& domain, const std::string& codomain) {
  semantic::OperatorDeclaration operation;
  operation.id = id;
  operation.name = "display_" + id;
  operation.domain = semantic::TypeRef::named(domain);
  operation.codomain = semantic::TypeRef::named(codomain);
  operation.provenance = "fresh-v3.3-fixture";
  fixture.problem.theory.add_operator(std::move(operation));
}

semantic::Judgment judgment(const Fixture& fixture, semantic::JudgmentKind kind,
                            std::vector<semantic::ExpressionPtr> operands, std::string relation = "defined") {
  semantic::Judgment result;
  result.kind = kind;
  result.context_id = fixture.problem.context.id;
  result.regime = fixture.problem.context.active_regime;
  result.operands = std::move(operands);
  result.relation_name = std::move(relation);
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

Fixture make_fixture() {
  Fixture fixture;
  fixture.problem.metadata.problem_id = "v3.3-fresh-opaque-strategy-case";
  fixture.problem.metadata.provenance = "v3.3-fresh-capability-suite";
  fixture.problem.metadata.theory_version = "theory-v3.3-fresh";
  fixture.problem.theory.version = "theory-v3.3-fresh";
  fixture.problem.theory.provenance = "fresh-bounded-strategy-theory";
  for (const auto& name : {"X", "Y", "Z", "W"}) add_space(fixture, name);
  add_operator(fixture, fixture.a, "X", "Y");
  add_operator(fixture, fixture.b, "Y", "Z");
  add_operator(fixture, fixture.c, "Z", "W");
  add_operator(fixture, fixture.p, "X", "X");
  add_operator(fixture, fixture.q, "X", "X");
  fixture.problem.theory.refresh_id();
  fixture.problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has, "inner_product", "true"});
  fixture.problem.context.active_regime.refresh_id();
  fixture.problem.context.refresh_id();
  fixture.problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  fixture.problem.scope.theory_slices = {"all"};
  fixture.problem.scope.bounds = {"strategy-depth=3", "single-step"};
  fixture.problem.scope.resources.max_transitions = 64;
  fixture.problem.scope.resources.max_generated_states = 256;
  fixture.problem.scope.resources.max_active_goals = 32;
  fixture.problem.scope.resources.max_proof_obligations = 64;
  fixture.problem.scope.resources.max_strategy_attempts = 32;
  fixture.problem.scope.resources.max_structural_budget = 256;
  fixture.problem.scope.resources.max_verification_budget = 64;
  fixture.problem.scope.resources.max_runtime_ms = 5000;
  fixture.problem.policy.selection_policy = "v3.3-lexicographic-structural-selection-v1";
  fixture.problem.question.kind = ResearchQuestionKind::TargetJudgment;
  fixture.problem.question.target_judgment = judgment(fixture, semantic::JudgmentKind::Definedness, {op_ref(fixture.p)});
  fixture.problem.refresh_id();
  return fixture;
}

ResearchState initialize(const ResearchProblem& problem) {
  const auto initialized = ResearchLifecycle::initialize(problem);
  assert(initialized.initialized());
  return initialized.state;
}

StrategyPolicy only(std::initializer_list<StrategyFamily> families) {
  StrategyPolicy policy;
  policy.allowed_families.assign(families.begin(), families.end());
  return policy;
}

StrategySelectionResult select(const ResearchState& state, const StrategyPolicy& policy = {}) {
  const auto candidates = StrategyPlanner{}.enumerate(state, policy);
  return StrategySelector{}.select(state, candidates);
}

const StrategyCandidate* find_candidate(const StrategyCandidateSet& set, StrategyFamily family) {
  const auto found = std::find_if(set.candidates.begin(), set.candidates.end(),
                                 [&](const auto& candidate) { return candidate.family == family; });
  return found == set.candidates.end() ? nullptr : &*found;
}

bool contains_family(const std::vector<StrategyCandidate>& candidates, StrategyFamily family) {
  return std::any_of(candidates.begin(), candidates.end(),
                     [&](const auto& candidate) { return candidate.family == family; });
}

semantic::Judgment implication(const Fixture& fixture) {
  return judgment(fixture, semantic::JudgmentKind::Implication, {op_ref(fixture.b), op_ref(fixture.a)}, "trusted_backward_rule");
}

semantic::Judgment linear_fact(const Fixture& fixture, const std::string& id) {
  return judgment(fixture, semantic::JudgmentKind::GenericRelation, {op_ref(id)}, "linear");
}

semantic::Judgment equality_fact(const Fixture& fixture) {
  auto result = judgment(fixture, semantic::JudgmentKind::Equality,
                         {compose(fixture.q, fixture.p), compose(fixture.p, fixture.q)}, "trusted_equality");
  result.rewrite_direction = semantic::RewriteDirection::Both;
  result.refresh_id();
  return result;
}

}  // namespace

int main() {
  // 1. A simple target prefers direct synthesis under the declared ordering.
  auto fixture = make_fixture();
  auto simple_state = initialize(fixture.problem);
  const auto simple_candidates = StrategyPlanner{}.enumerate(simple_state, only({StrategyFamily::DirectSynthesis,
                                                                                   StrategyFamily::ConstructCounterexample}));
  const auto simple_selection = StrategySelector{}.select(simple_state, simple_candidates);
  assert(simple_selection.status == StrategySelectionStatus::Selected);
  assert(simple_selection.selected.size() == 1);
  assert(simple_selection.selected.front().family == StrategyFamily::DirectSynthesis);
  assert(simple_selection.rationale.find("lexicographic structural ordering") != std::string::npos);

  // 2. A deeper target makes decomposition cheaper than direct synthesis.
  auto deep_problem = fixture.problem;
  deep_problem.question.target_judgment = judgment(fixture, semantic::JudgmentKind::Definedness,
                                                   {semantic::Expression::composition(op_ref(fixture.c),
                                                                                       compose(fixture.b, fixture.a))});
  deep_problem.refresh_id();
  auto deep_state = initialize(deep_problem);
  const auto deep_candidates = StrategyPlanner{}.enumerate(deep_state, only({StrategyFamily::DirectSynthesis,
                                                                               StrategyFamily::DecomposeTarget}));
  const auto deep_selection = StrategySelector{}.select(deep_state, deep_candidates);
  assert(deep_selection.selected.front().family == StrategyFamily::DecomposeTarget);
  assert(deep_selection.selected.front().estimated_structural_cost < 9);

  // 3. With decomposition disabled, the missing intermediate is requested as
  // an auxiliary lemma through the existing V3.2 generator.
  const auto auxiliary_selection = select(deep_state, only({StrategyFamily::DirectSynthesis,
                                                             StrategyFamily::AuxiliaryLemma}));
  assert(auxiliary_selection.selected.front().family == StrategyFamily::AuxiliaryLemma);
  const auto auxiliary_candidates = StrategyPlanner{}.enumerate(deep_state, only({StrategyFamily::AuxiliaryLemma}));
  const auto auxiliary_execution = StrategyExecutor{}.execute_step(deep_state, *find_candidate(auxiliary_candidates,
                                                                                                  StrategyFamily::AuxiliaryLemma));
  assert(auxiliary_execution.termination == StrategyTermination::Completed);
  assert(!auxiliary_execution.generated_conjectures.empty());
  assert(auxiliary_execution.after_state.accepted_derived_lemmas.empty());

  // 4–5. Only an explicit trusted implication enables backward reduction.
  auto backward_problem = fixture.problem;
  backward_problem.question.target_judgment = judgment(fixture, semantic::JudgmentKind::Definedness, {op_ref(fixture.b)});
  backward_problem.knowledge.trusted_facts.push_back(implication(fixture));
  backward_problem.refresh_id();
  auto backward_state = initialize(backward_problem);
  const auto backward_candidates = StrategyPlanner{}.enumerate(backward_state, only({StrategyFamily::BackwardReduction}));
  assert(find_candidate(backward_candidates, StrategyFamily::BackwardReduction) != nullptr);
  const auto backward_execution = StrategyExecutor{}.execute_step(backward_state,
                                                                    *find_candidate(backward_candidates, StrategyFamily::BackwardReduction));
  assert(backward_execution.termination == StrategyTermination::Completed);
  assert(backward_execution.generated_subgoals.size() == 1);
  const auto no_rule = StrategyPlanner{}.enumerate(simple_state, only({StrategyFamily::BackwardReduction}));
  assert(no_rule.candidates.empty());
  assert(!no_rule.rejected.empty() && no_rule.rejected.front().precondition == StrategyPreconditionStatus::Unsupported);

  // 6–7. Exact equality can reformulate; analogy cannot.
  auto equivalence_problem = fixture.problem;
  equivalence_problem.question.target_judgment = equality_fact(fixture);
  equivalence_problem.knowledge.trusted_facts.push_back(equality_fact(fixture));
  equivalence_problem.refresh_id();
  auto equivalence_state = initialize(equivalence_problem);
  const auto equivalence_candidates = StrategyPlanner{}.enumerate(equivalence_state,
                                                                   only({StrategyFamily::EquivalentReformulation}));
  assert(find_candidate(equivalence_candidates, StrategyFamily::EquivalentReformulation) != nullptr);
  auto analogy_problem = fixture.problem;
  auto analogy = equality_fact(fixture);
  analogy.kind = semantic::JudgmentKind::Analogy;
  analogy.relation_name = "analog_of";
  analogy.refresh_id();
  analogy_problem.question.target_judgment = equality_fact(fixture);
  analogy_problem.knowledge.trusted_facts.push_back(analogy);
  analogy_problem.refresh_id();
  const auto analogy_candidates = StrategyPlanner{}.enumerate(initialize(analogy_problem),
                                                               only({StrategyFamily::EquivalentReformulation}));
  assert(analogy_candidates.candidates.empty());

  // 8. Invariant search uses only trusted vocabulary.
  auto invariant_problem = fixture.problem;
  invariant_problem.question.target_judgment = judgment(fixture, semantic::JudgmentKind::Definedness,
                                                        {compose(fixture.b, fixture.a)});
  invariant_problem.knowledge.trusted_facts = {linear_fact(fixture, fixture.a), linear_fact(fixture, fixture.b)};
  invariant_problem.refresh_id();
  auto invariant_state = initialize(invariant_problem);
  const auto invariant_candidates = StrategyPlanner{}.enumerate(invariant_state, only({StrategyFamily::InvariantSearch}));
  assert(find_candidate(invariant_candidates, StrategyFamily::InvariantSearch) != nullptr);

  // 9. Existing inverse/adjoint grammar can expose an intermediate object.
  auto intermediate_problem = fixture.problem;
  intermediate_problem.question.target_judgment = judgment(fixture, semantic::JudgmentKind::Definedness,
                                                            {semantic::Expression::adjoint(op_ref(fixture.p))});
  intermediate_problem.refresh_id();
  const auto intermediate_candidates = StrategyPlanner{}.enumerate(initialize(intermediate_problem),
                                                                    only({StrategyFamily::IntroduceIntermediateObject}));
  assert(find_candidate(intermediate_candidates, StrategyFamily::IntroduceIntermediateObject) != nullptr);

  // 10–11. Exact counterexample evidence is an artifact, while an empty exact
  // relative search remains non-theorem evidence.
  auto counterexample_problem = fixture.problem;
  counterexample_problem.knowledge.trusted_facts.push_back(
      judgment(fixture, semantic::JudgmentKind::GenericRelation,
               {op_ref(fixture.p), semantic::Expression::literal("witness", semantic::TypeRef::named("X"))},
               "counterexample_for"));
  counterexample_problem.refresh_id();
  auto counterexample_state = initialize(counterexample_problem);
  const auto counterexample_candidates = StrategyPlanner{}.enumerate(counterexample_state,
                                                                       only({StrategyFamily::ConstructCounterexample}));
  const auto counterexample_execution = StrategyExecutor{}.execute_step(counterexample_state,
                                                                          *find_candidate(counterexample_candidates,
                                                                                          StrategyFamily::ConstructCounterexample));
  assert(counterexample_execution.termination == StrategyTermination::Completed);
  assert(!counterexample_execution.construction_artifacts.empty());
  assert(counterexample_execution.after_state.solved_goals.empty());
  const auto failed_counterexample_candidates = StrategyPlanner{}.enumerate(simple_state,
                                                                               only({StrategyFamily::ConstructCounterexample}));
  const auto failed_counterexample_execution = StrategyExecutor{}.execute_step(simple_state,
                                                                                *find_candidate(failed_counterexample_candidates,
                                                                                                StrategyFamily::ConstructCounterexample));
  assert(failed_counterexample_execution.termination == StrategyTermination::SearchExhaustedRelative);
  assert(std::none_of(failed_counterexample_execution.after_state.solved_goals.begin(),
                      failed_counterexample_execution.after_state.solved_goals.end(),
                      [](const auto& goal) { return goal.status == GoalStatus::Falsified; }));

  // 12–13. Open premises and unsupported constructors remain explicit.
  auto open_invariant = StrategyPlanner{}.enumerate(simple_state, only({StrategyFamily::InvariantSearch}));
  assert(open_invariant.candidates.empty() && !open_invariant.rejected.empty());
  assert(open_invariant.rejected.front().precondition == StrategyPreconditionStatus::Open);
  StrategySelectionPolicy open_policy;
  open_policy.allow_open_selection = true;
  const auto open_selection = StrategySelector{}.select(simple_state, open_invariant, open_policy);
  assert(open_selection.status == StrategySelectionStatus::Selected);
  assert(open_selection.selected.front().precondition == StrategyPreconditionStatus::Open);
  auto unsupported_problem = fixture.problem;
  unsupported_problem.question.target_judgment = judgment(
      fixture, semantic::JudgmentKind::Definedness,
      {semantic::Expression::addition(op_ref(fixture.p), op_ref(fixture.q))});
  unsupported_problem.refresh_id();
  const auto unsupported_direct = StrategyPlanner{}.enumerate(initialize(unsupported_problem),
                                                               only({StrategyFamily::DirectSynthesis}));
  assert(unsupported_direct.candidates.empty());
  assert(unsupported_direct.rejected.front().precondition == StrategyPreconditionStatus::Unsupported);

  // 14. Structurally tied alternatives are retained, not collapsed to one.
  const auto tied = StrategyPlanner{}.enumerate(deep_state, only({StrategyFamily::DecomposeTarget,
                                                                   StrategyFamily::IntroduceIntermediateObject}));
  const auto tied_selection = StrategySelector{}.select(deep_state, tied);
  assert(tied_selection.status == StrategySelectionStatus::TiedAlternatives);
  assert(tied_selection.selected.size() == 2);

  // 15–16. Failure memory blocks the exact repeated attempt but not the same
  // family after the mathematical state changes.
  auto failure_policy = only({StrategyFamily::ConstructCounterexample});
  failure_policy.scope_id = StrategyExecutionPolicy{}.scope_id;
  const auto blocked = StrategyPlanner{}.enumerate(failed_counterexample_execution.after_state, failure_policy);
  assert(blocked.candidates.empty() && blocked.rejected.front().failure_memory_blocked);
  auto changed = ResearchLifecycle::add_subgoal(failed_counterexample_execution.after_state,
                                                 failed_counterexample_execution.after_state.active_goals.front());
  assert(!changed.applied());  // duplicate root is not a state change
  GoalRecord changed_goal;
  changed_goal.judgment = judgment(fixture, semantic::JudgmentKind::Definedness, {op_ref(fixture.a)});
  const auto changed_result = ResearchLifecycle::add_subgoal(failed_counterexample_execution.after_state,
                                                              changed_goal);
  assert(changed_result.applied());
  const auto family_allowed_again = StrategyPlanner{}.enumerate(changed_result.state, failure_policy);
  assert(find_candidate(family_allowed_again, StrategyFamily::ConstructCounterexample) != nullptr);
  // 17. Execution budget is distinct from relative search exhaustion.
  const auto deep_decompose = find_candidate(deep_candidates, StrategyFamily::DecomposeTarget);
  StrategyExecutionPolicy tight;
  tight.max_structural_steps = 1;
  const auto budget_execution = StrategyExecutor{}.execute_step(deep_state, *deep_decompose, tight);
  assert(budget_execution.termination == StrategyTermination::BudgetEnded);
  assert(failed_counterexample_execution.termination == StrategyTermination::SearchExhaustedRelative);
  assert(failed_counterexample_execution.after_state.resources.strategy_attempts == 1);
  auto exhausted_attempt_state = deep_state;
  exhausted_attempt_state.resources.strategy_attempts = fixture.problem.scope.resources.max_strategy_attempts;
  exhausted_attempt_state.refresh_id();
  const auto exhausted_attempt_candidates = StrategyPlanner{}.enumerate(exhausted_attempt_state,
                                                                          only({StrategyFamily::DecomposeTarget}));
  assert(StrategySelector{}.select(exhausted_attempt_state, exhausted_attempt_candidates).status ==
         StrategySelectionStatus::BudgetEnded);

  // 18–20. Opaque IDs, production codec, deterministic replay, and trust
  // separation.
  auto renamed = fixture.problem;
  renamed.theory.operators.at(fixture.a).name = "unrelated-display-name";
  renamed.theory.refresh_id();
  renamed.refresh_id();
  const auto opaque_one = select(initialize(fixture.problem), only({StrategyFamily::DirectSynthesis}));
  const auto opaque_two = select(initialize(renamed), only({StrategyFamily::DirectSynthesis}));
  assert(opaque_one.selected.front().stable_id == opaque_two.selected.front().stable_id);
  const auto payload = ResearchProblemCodec::serialize(fixture.problem);
  const auto decoded = ResearchProblemCodec::deserialize(payload);
  assert(decoded.success && decoded.problem.has_value());
  assert(ResearchProblemCodec::semantically_equivalent(fixture.problem, *decoded.problem));
  const auto replay_state = initialize(*decoded.problem);
  const auto replay_candidates_one = StrategyPlanner{}.enumerate(replay_state);
  const auto replay_candidates_two = StrategyPlanner{}.enumerate(replay_state);
  const auto replay_selection_one = StrategySelector{}.select(replay_state, replay_candidates_one);
  const auto replay_selection_two = StrategySelector{}.select(replay_state, replay_candidates_two);
  assert(replay_candidates_one.canonical() == replay_candidates_two.canonical());
  assert(replay_selection_one.canonical() == replay_selection_two.canonical());
  if (!replay_selection_one.selected.empty()) {
    const auto execution_one = StrategyExecutor{}.execute_step(replay_state, replay_selection_one.selected.front());
    const auto execution_two = StrategyExecutor{}.execute_step(replay_state, replay_selection_two.selected.front());
    assert(execution_one.canonical() == execution_two.canonical());
    assert(execution_one.after_state.accepted_derived_lemmas.empty());
  }

  StrategyMetrics metrics;
  metrics.capability_cases = 20;
  metrics.strategy_candidates_enumerated = deep_candidates.candidates.size() + deep_candidates.rejected.size();
  metrics.admissible_candidates = deep_candidates.candidates.size();
  metrics.invalid_candidates = std::count_if(deep_candidates.rejected.begin(), deep_candidates.rejected.end(),
                                             [](const auto& item) { return item.precondition == StrategyPreconditionStatus::Invalid; });
  metrics.open_candidates = std::count_if(deep_candidates.rejected.begin(), deep_candidates.rejected.end(),
                                          [](const auto& item) { return item.precondition == StrategyPreconditionStatus::Open; });
  metrics.unsupported_candidates = std::count_if(deep_candidates.rejected.begin(), deep_candidates.rejected.end(),
                                                 [](const auto& item) { return item.precondition == StrategyPreconditionStatus::Unsupported; });
  metrics.selected_strategies = 1;
  metrics.tied_alternatives = tied_selection.selected.size();
  metrics.executed_steps = 5;
  metrics.generated_subgoals = auxiliary_execution.generated_subgoals.size() + backward_execution.generated_subgoals.size();
  metrics.generated_conjectures = auxiliary_execution.generated_conjectures.size();
  metrics.proof_obligations = auxiliary_execution.proof_obligations.size() + backward_execution.proof_obligations.size();
  metrics.failures = failed_counterexample_execution.failures.size() + budget_execution.failures.size();
  metrics.exact_repeat_attempts_avoided = 1;
  metrics.policy_ablation_outcomes = 2;
  metrics.raw_structural_work = deep_candidates.raw_structural_work;
  metrics.branches_avoided = deep_candidates.branches_avoided;
  metrics.budget_ended = 1;
  metrics.relative_exhaustion = 1;
  metrics.false_trusted_promotions = 0;
  metrics.negative_control_violations = 0;
  std::cout << "V3.3_STRATEGY_METRICS cases=" << metrics.capability_cases
            << " enumerated=" << metrics.strategy_candidates_enumerated
            << " admissible=" << metrics.admissible_candidates
            << " invalid=" << metrics.invalid_candidates
            << " open=" << metrics.open_candidates
            << " unsupported=" << metrics.unsupported_candidates
            << " selected=" << metrics.selected_strategies
            << " ties=" << metrics.tied_alternatives
            << " executed=" << metrics.executed_steps
            << " subgoals=" << metrics.generated_subgoals
            << " conjectures=" << metrics.generated_conjectures
            << " obligations=" << metrics.proof_obligations
            << " failures=" << metrics.failures
            << " repeats_avoided=" << metrics.exact_repeat_attempts_avoided
            << " budget_ended=" << metrics.budget_ended
            << " relative_exhaustion=" << metrics.relative_exhaustion
            << " false_trusted=" << metrics.false_trusted_promotions
            << " negative_violations=" << metrics.negative_control_violations
            << " digest=" << semantic::deterministic_id("v3.3-strategy-metrics", metrics.canonical()) << '\n';
  return 0;
}
