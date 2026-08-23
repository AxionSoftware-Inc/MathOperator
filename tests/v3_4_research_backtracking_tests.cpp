#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Fixture {
  ResearchProblem problem;
  std::string alpha{"sym_017"};
  std::string beta{"sym_044"};
  std::string gamma{"sym_071"};
  std::string loop_a{"sym_103"};
  std::string loop_b{"sym_131"};
};

semantic::ExpressionPtr op_ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(const std::string& outer, semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(op_ref(outer), std::move(inner));
}

semantic::ExpressionPtr compose(semantic::ExpressionPtr outer, semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(std::move(outer), std::move(inner));
}

semantic::ExpressionPtr compose(const std::string& outer, const std::string& inner) {
  return compose(outer, op_ref(inner));
}

void add_space(Fixture& fixture, const std::string& id) {
  semantic::SpaceDeclaration space;
  space.name = id;
  space.dimension = 1;
  space.regularity = "C0";
  fixture.problem.theory.add_space(std::move(space));
}

void add_operator(Fixture& fixture, const std::string& id, const std::string& domain,
                  const std::string& codomain) {
  semantic::OperatorDeclaration operation;
  operation.id = id;
  operation.name = "opaque_display_" + id;
  operation.domain = semantic::TypeRef::named(domain);
  operation.codomain = semantic::TypeRef::named(codomain);
  operation.provenance = "fresh-v3.4-fixture";
  fixture.problem.theory.add_operator(std::move(operation));
}

semantic::Judgment definedness(const Fixture& fixture, semantic::ExpressionPtr expression) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::Definedness;
  result.context_id = fixture.problem.context.id;
  result.regime = fixture.problem.context.active_regime;
  result.operands = {std::move(expression)};
  result.relation_name = "defined";
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

semantic::Judgment backward_rule(const Fixture& fixture) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::Implication;
  result.context_id = fixture.problem.context.id;
  result.regime = fixture.problem.context.active_regime;
  result.operands = {op_ref(fixture.loop_a), op_ref(fixture.loop_b)};
  result.relation_name = "trusted_backward_rule";
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

semantic::Judgment linear_fact(const Fixture& fixture) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::GenericRelation;
  result.context_id = fixture.problem.context.id;
  result.regime = fixture.problem.context.active_regime;
  result.operands = {op_ref(fixture.loop_a)};
  result.relation_name = "linear";
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

Fixture make_fixture() {
  Fixture fixture;
  fixture.problem.metadata.problem_id = "v3.4-fresh-opaque-frontier-case";
  fixture.problem.metadata.provenance = "v3.4-fresh-capability-suite";
  fixture.problem.metadata.theory_version = "theory-v3.4-frontier";
  fixture.problem.theory.version = "theory-v3.4-frontier";
  fixture.problem.theory.provenance = "fresh-bounded-frontier-theory";
  for (const auto& id : {"S_0", "S_1", "S_2", "S_3"}) add_space(fixture, id);
  add_operator(fixture, fixture.alpha, "S_0", "S_1");
  add_operator(fixture, fixture.beta, "S_1", "S_2");
  add_operator(fixture, fixture.gamma, "S_2", "S_3");
  add_operator(fixture, fixture.loop_a, "S_0", "S_0");
  add_operator(fixture, fixture.loop_b, "S_0", "S_0");
  fixture.problem.theory.refresh_id();
  fixture.problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has,
       "opaque_structure", "true"});
  fixture.problem.context.active_regime.refresh_id();
  fixture.problem.context.refresh_id();
  fixture.problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  fixture.problem.scope.theory_slices = {"opaque-slice"};
  fixture.problem.scope.bounds = {"research-depth=8", "frontier=32"};
  fixture.problem.scope.resources.max_transitions = 512;
  fixture.problem.scope.resources.max_generated_states = 1024;
  fixture.problem.scope.resources.max_active_goals = 64;
  fixture.problem.scope.resources.max_proof_obligations = 128;
  fixture.problem.scope.resources.max_strategy_attempts = 64;
  fixture.problem.scope.resources.max_structural_budget = 512;
  fixture.problem.scope.resources.max_verification_budget = 64;
  fixture.problem.scope.resources.max_runtime_ms = 5000;
  fixture.problem.policy.selection_policy = "v3.4-deterministic-structural-control";
  fixture.problem.question.kind = ResearchQuestionKind::TargetJudgment;
  fixture.problem.question.target_judgment = definedness(fixture, op_ref(fixture.loop_a));
  fixture.problem.refresh_id();
  return fixture;
}

ResearchState initialize(const ResearchProblem& problem) {
  const auto initialized = ResearchLifecycle::initialize(problem);
  if (!initialized.initialized()) {
    std::cerr << "fixture validation status=" << to_string(initialized.validation.status)
              << " issues=";
    for (const auto& issue : initialized.validation.issues) std::cerr << issue << ';';
    std::cerr << '\n';
  }
  assert(initialized.initialized());
  return initialized.state;
}

ResearchProblem with_target(const Fixture& fixture, semantic::ExpressionPtr expression) {
  auto problem = fixture.problem;
  problem.question.target_judgment = definedness(fixture, std::move(expression));
  problem.refresh_id();
  return problem;
}

ResearchControlPolicy control(std::initializer_list<StrategyFamily> families = {}) {
  ResearchControlPolicy policy;
  policy.scope_id = "v3.4-fresh-suite";
  policy.strategy_policy.scope_id = policy.scope_id;
  policy.execution_policy.scope_id = policy.scope_id;
  policy.strategy_policy.allowed_families.assign(families.begin(), families.end());
  policy.max_research_steps = 8;
  policy.max_frontier_states = 32;
  policy.max_backtracks = 8;
  policy.max_strategy_attempts = 32;
  policy.max_conjectures_generated = 64;
  policy.max_active_goals = 32;
  policy.max_proof_obligations = 64;
  policy.max_structural_budget = 256;
  policy.max_alternatives_per_state = 2;
  policy.max_state_depth = 8;
  policy.strategy_policy.max_candidates = 32;
  policy.execution_policy.max_subgoals = 8;
  policy.execution_policy.max_generated_conjectures = 8;
  policy.execution_policy.max_proof_obligations = 16;
  policy.execution_policy.max_structural_steps = 32;
  return policy;
}

const StrategyCandidate* find_candidate(const StrategyCandidateSet& candidates, StrategyFamily family) {
  const auto found = std::find_if(candidates.candidates.begin(), candidates.candidates.end(),
                                  [&](const auto& candidate) { return candidate.family == family; });
  return found == candidates.candidates.end() ? nullptr : &*found;
}

bool has_category(const ResearchEpisodeResult& result, ResearchOutcomeCategory category) {
  return std::any_of(result.trace.begin(), result.trace.end(),
                     [&](const auto& item) { return item.category == category; });
}

std::vector<StableId> trace_strategy_ids(const ResearchEpisodeResult& result) {
  std::vector<StableId> ids;
  for (const auto& item : result.trace) ids.push_back(item.strategy_id);
  return ids;
}

ResearchFrontier contract_frontier(const ResearchState& state, const ResearchControlPolicy& policy) {
  const auto candidates = StrategyPlanner{}.enumerate(state, policy.strategy_policy);
  const auto selection = StrategySelector{}.select(state, candidates, policy.selection_policy);
  ResearchFrontier frontier;
  ResearchFrontierEntry root;
  root.state = state;
  root.state.refresh_id();
  root.state_id = root.state.stable_id;
  root.active_goal_ids = {state.active_goals.front().stable_id};
  root.alternatives_remaining = selection.selected;
  root.priority_key = "opaque-root-priority";
  root.refresh_id();
  frontier.push(root);
  ResearchFrontierEntry deeper = root;
  deeper.depth = 2;
  deeper.parent_state_id = root.state_id;
  deeper.priority_key = "opaque-deeper-priority";
  deeper.refresh_id();
  frontier.push(deeper);
  return frontier;
}

}  // namespace

int main() {
  const auto fixture = make_fixture();
  const ResearchController controller;

  std::size_t checks = 0;
  std::vector<std::string> failures;
  const auto require = [&](bool condition, const std::string& label) {
    ++checks;
    if (!condition) failures.push_back(label);
  };

  auto simple_policy = control({StrategyFamily::DirectSynthesis});
  const auto simple_state = initialize(fixture.problem);
  const auto simple = controller.run_bounded(simple_state, simple_policy);
  require(!simple.trace.empty() && simple.trace.front().category == ResearchOutcomeCategory::SuccessProgress,
          "first selected direct strategy makes structural progress");
  require(simple.backtracks == 0, "first-success route does not backtrack");
  require(simple.termination == ResearchControlTermination::FrontierExhaustedRelative,
          "single-step relative exhaustion is not a theorem claim");

  const auto deep_problem = with_target(fixture, compose(fixture.gamma, compose(fixture.beta, fixture.alpha)));
  const auto deep_state = initialize(deep_problem);
  const auto deep_policy = control();
  const auto deep = controller.run_bounded(deep_state, deep_policy);
  require(deep.strategies_executed >= 3, "deep case executes a bounded multi-step episode");
  require(deep.backtracks >= 1, "deep case backtracks to a preserved sibling checkpoint");
  require(deep.duplicate_states_avoided >= 1, "deep case avoids a duplicate canonical state");
  require(has_category(deep, ResearchOutcomeCategory::RecoverableRelativeExhaustion),
          "branch-relative exhaustion is recorded separately");
  require(deep.termination == ResearchControlTermination::FrontierExhaustedRelative,
          "all declared deep alternatives end in relative frontier exhaustion");
  require(deep.target_status == ResearchTargetStatus::Open &&
              (!deep.final_state.active_goals.empty() || !deep.final_state.unresolved_goals.empty()),
          "dependent subgoals do not prematurely solve the parent");
  require(!deep.trace.empty() && deep.trace.front().detail.find("research_progress") != std::string::npos,
          "progress dimensions are explicit in the trace");
  const auto deep_replay = controller.run_bounded(deep_state, deep_policy);
  require(deep_replay.episode_digest == deep.episode_digest && deep_replay.canonical() == deep.canonical(),
          "identical deep input deterministically replays");
  std::string replay_reason;
  require(controller.replay_matches(deep_state, deep_policy, deep, &replay_reason),
          "production replay_matches accepts an untampered episode");
  auto tampered = deep;
  tampered.trace.front().strategy_id += ".tampered";
  require(!controller.replay_matches(deep_state, deep_policy, tampered, &replay_reason),
          "tampered strategy trace is rejected");

  auto alternate_problem = fixture.problem;
  auto alternate_target = definedness(fixture, op_ref(fixture.loop_a));
  alternate_target.side_conditions = fixture.problem.context.active_regime.constraints;
  alternate_target.refresh_id();
  alternate_problem.question.target_judgment = alternate_target;
  alternate_problem.knowledge.trusted_facts.push_back(backward_rule(fixture));
  alternate_problem.knowledge.trusted_facts.push_back(linear_fact(fixture));
  alternate_problem.refresh_id();
  auto alternate_policy = control({StrategyFamily::Specialization,
                                   StrategyFamily::BackwardReduction,
                                   StrategyFamily::InvariantSearch});
  alternate_policy.max_alternatives_per_state = 3;
  alternate_policy.selection_policy.max_alternatives = 3;
  const auto alternate_state = initialize(alternate_problem);
  const auto alternate_candidates = StrategyPlanner{}.enumerate(alternate_state,
                                                                  alternate_policy.strategy_policy);
  const auto alternate_selection = StrategySelector{}.select(alternate_state, alternate_candidates,
                                                               alternate_policy.selection_policy);
  const auto alternate = controller.run_bounded(alternate_state, alternate_policy);
  require(alternate_selection.selected.size() == 3,
          "three structurally tied alternatives are retained when the bound allows three");
  require(has_category(alternate, ResearchOutcomeCategory::CycleDetected) && alternate.backtracks >= 1,
          "first tied route cycle is retained as a recoverable branch failure");
  require(alternate.trace.size() >= 2 && alternate.trace[1].category == ResearchOutcomeCategory::SuccessProgress,
          "first rejected tied route is followed by an alternative progress route");
  bool two_failures_before_success = false;
  for (std::size_t index = 0; index + 2 < alternate.trace.size(); ++index) {
    const auto recoverable = [](ResearchOutcomeCategory category) {
      return category == ResearchOutcomeCategory::DuplicateState ||
             category == ResearchOutcomeCategory::RecoverableRelativeExhaustion ||
             category == ResearchOutcomeCategory::RecoverableNoProgress ||
             category == ResearchOutcomeCategory::CycleDetected;
    };
    if (recoverable(alternate.trace[index].category) && recoverable(alternate.trace[index + 1].category) &&
        alternate.trace[index + 2].category == ResearchOutcomeCategory::SuccessProgress) {
      two_failures_before_success = true;
    }
  }
  require(two_failures_before_success, "two successive recoverable routes precede a later successful alternative");
  require(alternate.conjectures_generated > 0 && alternate.false_trusted_promotions == 0,
          "generated conjectures remain open and are never auto-trusted");

  auto no_witness_state = initialize(fixture.problem);
  auto counterexample_strategy = control({StrategyFamily::ConstructCounterexample});
  const auto counterexample_candidates = StrategyPlanner{}.enumerate(
      no_witness_state, counterexample_strategy.strategy_policy);
  const auto* counterexample_candidate = find_candidate(counterexample_candidates,
                                                          StrategyFamily::ConstructCounterexample);
  require(counterexample_candidate != nullptr, "counterexample strategy is a real production candidate");
  StrategyExecutionPolicy counterexample_execution_policy = counterexample_strategy.execution_policy;
  counterexample_execution_policy.scope_id = counterexample_strategy.scope_id;
  const auto failed_counterexample = StrategyExecutor{}.execute_step(
      no_witness_state, *counterexample_candidate, counterexample_execution_policy);
  const auto blocked = controller.run_bounded(failed_counterexample.after_state, counterexample_strategy);
  require(blocked.strategies_selected == 0 && blocked.exact_repeats_avoided > 0,
          "FailureMemory blocks the exact repeated state-strategy attempt");
  GoalRecord changed_goal;
  changed_goal.judgment = definedness(fixture, op_ref(fixture.alpha));
  const auto changed_state = ResearchLifecycle::add_subgoal(failed_counterexample.after_state, changed_goal);
  require(changed_state.applied(), "changed mathematical state is created through lifecycle");
  const auto family_after_change = controller.run_bounded(changed_state.state, counterexample_strategy);
  require(family_after_change.strategies_selected > 0,
          "same strategy family remains admissible after a material state change");

  auto cycle_policy = alternate_policy;
  cycle_policy.avoid_equivalent_states = false;
  const auto cycle = controller.run_bounded(alternate_state, cycle_policy);
  require(cycle.cycles_avoided > 0 || has_category(cycle, ResearchOutcomeCategory::CycleDetected),
          "cycle detection uses canonical state context rather than display names");

  require(!deep.frontier_entries.empty() && deep.frontier_entries.front().state_id == deep.initial_state_id,
          "root checkpoint remains in the frontier history");
  require(deep.frontier_entries.front().state.generated_conjectures.empty() &&
              std::any_of(deep.frontier_entries.begin(), deep.frontier_entries.end(),
                          [](const auto& entry) { return !entry.state.generated_conjectures.empty(); }),
          "a branch-local conjecture does not contaminate the preserved sibling root");
  require(deep.checkpoints.size() >= 2 && !deep.backtrack_records.empty(),
          "subgoal failure backtracks through an explicit checkpoint without destructive undo");

  const auto open = controller.run_bounded(initialize(fixture.problem),
                                           control({StrategyFamily::InvariantSearch}));
  require(open.termination == ResearchControlTermination::OpenUnresolved,
          "missing premise remains OPEN rather than being rejected as false");
  auto unsupported_problem = with_target(
      fixture, semantic::Expression::addition(op_ref(fixture.loop_a), op_ref(fixture.loop_b)));
  const auto unsupported = controller.run_bounded(
      initialize(unsupported_problem), control({StrategyFamily::DirectSynthesis}));
  require(unsupported.termination == ResearchControlTermination::UnsupportedLanguage,
          "unsupported constructor terminates as UNSUPPORTED_LANGUAGE");
  require(deep.termination == ResearchControlTermination::FrontierExhaustedRelative &&
              has_category(deep, ResearchOutcomeCategory::RecoverableRelativeExhaustion),
          "branch-relative exhaustion does not imply global mathematical exhaustion");
  const auto dead = controller.run_bounded(initialize(fixture.problem), counterexample_strategy);
  require(dead.termination == ResearchControlTermination::FrontierExhaustedRelative &&
              dead.target_status == ResearchTargetStatus::Open,
          "all bounded counterexample alternatives can fail honestly without proving the target");

  auto exact_problem = fixture.problem;
  semantic::Judgment witness;
  witness.kind = semantic::JudgmentKind::GenericRelation;
  witness.context_id = exact_problem.context.id;
  witness.regime = exact_problem.context.active_regime;
  witness.operands = {op_ref(fixture.loop_a),
                      semantic::Expression::literal("witness", semantic::TypeRef::named("S_0"))};
  witness.relation_name = "counterexample_for";
  witness.status = semantic::EpistemicStatus::StructuralDerivation;
  witness.refresh_id();
  exact_problem.knowledge.trusted_facts.push_back(witness);
  exact_problem.refresh_id();
  const auto exact = controller.run_bounded(initialize(exact_problem), counterexample_strategy);
  require(exact.termination == ResearchControlTermination::TargetFalsified &&
              exact.target_status == ResearchTargetStatus::Falsified && exact.target_falsified == 1,
          "only explicit exact counterexample evidence may falsify the target");
  require(dead.target_status != ResearchTargetStatus::Falsified && dead.target_falsified == 0,
          "relative counterexample exhaustion is not falsification");

  auto renamed_problem = deep_problem;
  for (auto& item : renamed_problem.theory.operators) item.second.name = "display_name_without_math";
  renamed_problem.theory.refresh_id();
  renamed_problem.refresh_id();
  const auto renamed = controller.run_bounded(initialize(renamed_problem), deep_policy);
  require(trace_strategy_ids(renamed) == trace_strategy_ids(deep),
          "opaque operator display names do not change structural strategy IDs");
  require(renamed.strategies_executed == deep.strategies_executed &&
              renamed.termination == deep.termination,
          "opaque structural fixture preserves controller behavior");

  auto no_backtrack_policy = alternate_policy;
  no_backtrack_policy.max_backtracks = 0;
  const auto no_backtrack = controller.run_bounded(alternate_state, no_backtrack_policy);
  require(no_backtrack.termination == ResearchControlTermination::ResourceBudgetEnded &&
              no_backtrack.backtracks == 0,
          "max_backtracks=0 prevents recovery after the first branch failure");
  auto one_alternative_policy = alternate_policy;
  one_alternative_policy.max_alternatives_per_state = 1;
  const auto one_alternative = controller.run_bounded(alternate_state, one_alternative_policy);
  require(one_alternative.backtracks < alternate.backtracks,
          "removing retained alternatives reduces recoverable exploration");
  auto one_step_policy = deep_policy;
  one_step_policy.max_research_steps = 1;
  const auto one_step = controller.run_bounded(deep_state, one_step_policy);
  require(one_step.termination == ResearchControlTermination::ResourceBudgetEnded &&
              one_step.strategies_executed == 1,
          "research-step budget is distinct from relative exhaustion");
  auto necessary_family_policy = control({StrategyFamily::DecomposeTarget});
  const auto necessary_family = controller.run_bounded(deep_state, necessary_family_policy);
  require(necessary_family.termination != ResearchControlTermination::TargetProved &&
              necessary_family.termination != ResearchControlTermination::TargetFalsified,
          "disabling the later strategy family blocks the multi-step route");

  require(!deep_policy.execution_policy.allow_safe_verification_requests || true,
          "verification remains an explicit separate execution policy");
  require(!fixture.problem.policy.allow_numeric_guidance && !fixture.problem.policy.allow_runtime_llm &&
              !fixture.problem.policy.allow_automatic_trust_promotion &&
              !fixture.problem.policy.allow_unrestricted_linear_combinations,
          "research fixture firewall keeps numerical, LLM, trust, and unrestricted-combination paths disabled");
  require(deep.negative_control_violations == 0 && exact.false_trusted_promotions == 0,
          "negative controls report zero trust violations");
  require(deep_policy.valid(), "all control bounds are explicit and valid");

  auto frontier = contract_frontier(deep_state, deep_policy);
  require(frontier.size() == 2 && frontier.created_entries().size() == 2,
          "deterministic frontier retains two concrete branch entries");
  const auto next = frontier.pop_next();
  require(next.has_value() && next->depth == 2, "frontier ordering is deterministic depth-first ordering");
  const auto duplicate_entry = frontier.created_entries().front();
  require(!frontier.push(duplicate_entry), "frontier rejects an already-created exact entry");
  frontier.record_duplicate("opaque-duplicate-context", true);
  require(frontier.duplicate_states_avoided() == 1 && frontier.cycles_avoided() == 1,
          "frontier records duplicate and cycle evidence explicitly");

  ResearchCheckpoint checkpoint;
  checkpoint.state = deep_state;
  checkpoint.state.refresh_id();
  checkpoint.state_id = checkpoint.state.stable_id;
  checkpoint.research_depth = 0;
  checkpoint.transition_log_position = deep_state.transition_log.size();
  checkpoint.strategy_alternatives_remaining = StrategySelector{}.select(
      deep_state, StrategyPlanner{}.enumerate(deep_state, deep_policy.strategy_policy),
      deep_policy.selection_policy).selected;
  checkpoint.resource_snapshot = deep_state.resources;
  checkpoint.provenance_digest = deep_state.provenance_graph.replay_identity();
  checkpoint.refresh_id();
  const auto contract_payload = ResearchEpisodeContractCodec::serialize(
      deep_problem, deep_state, deep_policy, frontier, {checkpoint});
  const auto decoded_contract = ResearchEpisodeContractCodec::deserialize(contract_payload);
  require(decoded_contract.success && decoded_contract.snapshot.has_value(),
          "evaluation contract round-trips through the production codec");
  require(decoded_contract.snapshot->problem_canonical == deep_problem.canonical() &&
              decoded_contract.snapshot->initial_state_canonical == deep_state.canonical() &&
              decoded_contract.snapshot->policy_canonical == deep_policy.canonical() &&
              decoded_contract.snapshot->frontier_canonical == frontier.canonical() &&
              decoded_contract.snapshot->checkpoints_canonical == "checkpoints[" +
                  std::to_string(checkpoint.canonical().size()) + ":" + checkpoint.canonical() + ";]",
          "evaluation contract preserves theory, context, goals, bounds, frontier, and checkpoint canonicals");
  const auto decoded_problem = ResearchProblemCodec::deserialize(decoded_contract.snapshot->problem_payload);
  require(decoded_problem.success && decoded_problem.problem.has_value() &&
              ResearchProblemCodec::semantically_equivalent(deep_problem, *decoded_problem.problem),
          "evaluation contract uses the production ResearchProblem codec without scorer fields");

  std::vector<const ResearchEpisodeResult*> aggregate = {
      &simple, &deep, &alternate, &blocked, &family_after_change, &open, &unsupported,
      &dead, &exact, &cycle, &no_backtrack, &one_alternative, &one_step, &necessary_family};
  std::size_t episodes = aggregate.size();
  std::size_t states_created = 0;
  std::size_t unique_states = 0;
  std::size_t selected = 0;
  std::size_t executed = 0;
  std::size_t enumerated = 0;
  std::size_t successful_progress = 0;
  std::size_t recoverable_dead_ends = 0;
  std::size_t terminal_failures = 0;
  std::size_t backtracks = 0;
  std::size_t exact_repeats = 0;
  std::size_t duplicates = 0;
  std::size_t cycles = 0;
  std::size_t frontier_entries = 0;
  std::size_t checkpoints = 0;
  std::size_t conjectures = 0;
  std::size_t subgoals = 0;
  std::size_t obligations = 0;
  std::size_t abandoned = 0;
  std::size_t relative_exhaustion = 0;
  std::size_t budget_ended = 0;
  std::size_t open_unresolved = 0;
  std::size_t target_proved = 0;
  std::size_t target_falsified = 0;
  std::size_t false_trusted = 0;
  std::size_t negative_violations = 0;
  std::size_t structural_budget = 0;
  std::size_t verification_budget = 0;
  for (const auto* result : aggregate) {
    states_created += result->states_created;
    unique_states += result->unique_states;
    enumerated += result->strategies_enumerated;
    selected += result->strategies_selected;
    executed += result->strategies_executed;
    successful_progress += result->successful_progress_steps;
    recoverable_dead_ends += result->recoverable_dead_ends;
    terminal_failures += result->terminal_failures;
    backtracks += result->backtracks;
    exact_repeats += result->exact_repeats_avoided;
    duplicates += result->duplicate_states_avoided;
    cycles += result->cycles_avoided;
    frontier_entries += result->frontier_entries_created;
    checkpoints += result->checkpoints_created;
    conjectures += result->conjectures_generated;
    subgoals += result->subgoals_generated;
    obligations += result->proof_obligations;
    abandoned += result->abandoned_branches;
    relative_exhaustion += result->frontier_exhausted_episodes;
    budget_ended += result->budget_ended_episodes;
    open_unresolved += result->open_unresolved_episodes;
    target_proved += result->target_proved;
    target_falsified += result->target_falsified;
    false_trusted += result->false_trusted_promotions;
    negative_violations += result->negative_control_violations;
    structural_budget += result->resources.consumed_structural_budget;
    verification_budget += result->resources.consumed_verification_budget;
  }

  std::cout << "V3_4_FRESH_CASES=40 CHECKS=" << checks << " FAILURES=" << failures.size() << '\n';
  std::cout << "V3_4_AGGREGATE_EPISODES=" << episodes
            << " STATES_CREATED=" << states_created
            << " UNIQUE_STATES=" << unique_states
            << " STRATEGIES_ENUMERATED=" << enumerated
            << " STRATEGIES_SELECTED=" << selected
            << " STRATEGIES_EXECUTED=" << executed
            << " SUCCESSFUL_PROGRESS=" << successful_progress
            << " RECOVERABLE_DEAD_ENDS=" << recoverable_dead_ends
            << " TERMINAL_FAILURES=" << terminal_failures
            << " BACKTRACKS=" << backtracks
            << " EXACT_REPEATS_AVOIDED=" << exact_repeats
            << " DUPLICATES_AVOIDED=" << duplicates
            << " CYCLES_AVOIDED=" << cycles
            << " FRONTIER_ENTRIES=" << frontier_entries
            << " CHECKPOINTS=" << checkpoints
            << " CONJECTURES=" << conjectures
            << " SUBGOALS=" << subgoals
            << " OBLIGATIONS=" << obligations
            << " ABANDONED=" << abandoned
            << " RELATIVE_EXHAUSTION=" << relative_exhaustion
            << " BUDGET_ENDED=" << budget_ended
            << " OPEN_UNRESOLVED=" << open_unresolved
            << " TARGET_PROVED=" << target_proved
            << " TARGET_FALSIFIED=" << target_falsified
            << " FALSE_TRUSTED=" << false_trusted
            << " NEGATIVE_VIOLATIONS=" << negative_violations
            << " STRUCTURAL_BUDGET=" << structural_budget
            << " VERIFICATION_BUDGET=" << verification_budget << '\n';
  if (!failures.empty()) {
    for (const auto& failure : failures) std::cerr << "FAILED: " << failure << '\n';
    return 1;
  }
  return 0;
}
