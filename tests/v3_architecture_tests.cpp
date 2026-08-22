#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cassert>
#include <string>
#include <vector>

namespace {

opforge::semantic::Judgment sample_judgment(const std::string& name) {
  opforge::semantic::Judgment judgment;
  judgment.kind = opforge::semantic::JudgmentKind::GenericRelation;
  judgment.relation_name = name;
  judgment.legacy_payload = "architecture-test";
  judgment.refresh_id();
  return judgment;
}

opforge::research::v3::ResearchProblem sample_problem() {
  using namespace opforge::research::v3;
  ResearchProblem problem;
  problem.metadata.problem_id = "v3-architecture-problem";
  problem.metadata.provenance = "unit-test-fixture";
  problem.metadata.theory_version = "test-theory-1";
  problem.question.kind = ResearchQuestionKind::Existence;
  problem.question.subject = "bounded structural object";
  problem.question.requested_objects = {"object", "obstruction"};
  problem.scope.allowed_constructor_families = {"composition", "auxiliary-lemma"};
  problem.scope.bounds = {"depth=2", "objects=8"};
  problem.scope.resources.max_transitions = 8;
  problem.scope.resources.max_generated_states = 16;
  problem.scope.resources.max_active_goals = 16;
  problem.scope.resources.max_proof_obligations = 16;
  problem.scope.resources.max_runtime_ms = 500;
  problem.policy.selection_policy = "structural-only-placeholder";
  problem.knowledge.axioms.push_back(sample_judgment("axiom-A"));
  problem.knowledge.forbidden_assumptions.push_back(sample_judgment("forbidden-B"));
  problem.refresh_id();
  return problem;
}

}  // namespace

int main() {
  using namespace opforge::research::v3;

  auto problem_a = sample_problem();
  auto problem_b = sample_problem();
  assert(problem_a.stable_id == problem_b.stable_id);
  assert(problem_a.serialize() == problem_b.serialize());
  std::string reason;
  assert(problem_a.valid(&reason));
  problem_b.policy.allow_runtime_llm = true;
  assert(!problem_b.valid(&reason));
  assert(reason.find("LLM") != std::string::npos);

  ResearchState state_a;
  state_a.problem = problem_a;
  GoalRecord goal_a;
  goal_a.judgment = sample_judgment("goal-A");
  goal_a.refresh_id();
  state_a.active_goals.push_back(goal_a);
  state_a.refresh_id();
  ResearchState state_b = state_a;
  std::reverse(state_b.active_goals.begin(), state_b.active_goals.end());
  state_b.refresh_id();
  assert(state_a.replay_identity() == state_b.replay_identity());
  assert(state_a.serialize() == state_b.serialize());

  Conjecture conjecture;
  conjecture.statement = sample_judgment("candidate-A");
  conjecture.required_context = problem_a.context;
  conjecture.regime = problem_a.context.active_regime;
  conjecture.generation_reason = "bounded structural placeholder";
  conjecture.refresh_id();
  const auto conjecture_id = conjecture.stable_id;
  conjecture.status = ConjectureStatus::Open;
  conjecture.evidence = EvidenceStatus::Unknown;
  assert(conjecture.stable_id == conjecture_id);
  assert(to_string(conjecture.status) != std::string("falsified"));
  assert(to_string(conjecture.evidence) == std::string("unknown"));
  state_a.generated_conjectures.push_back(conjecture);
  GoalRecord open_goal;
  open_goal.judgment = sample_judgment("open-goal");
  open_goal.status = GoalStatus::Unresolved;
  open_goal.refresh_id();
  state_a.unresolved_goals.push_back(open_goal);
  state_a.refresh_id();
  assert(state_a.termination != ResearchTermination::Falsified);

  Strategy strategy;
  strategy.family = StrategyFamily::AuxiliaryLemma;
  strategy.intended_effect = "reduce one open obligation";
  strategy.prerequisites = {"fact-A"};
  strategy.refresh_id();

  FailureRecord failure;
  failure.state_id = state_a.stable_id;
  failure.strategy_id = strategy.stable_id;
  failure.assumptions = {"assumption-A"};
  failure.scope_id = "scope-1";
  failure.reason = FailureReason::MissingPremise;
  failure.detail = "the required premise is not trusted";
  failure.refresh_id();
  state_a.failure_memory.remember(failure);
  assert(state_a.exact_strategy_attempt_blocked(strategy.stable_id, {"assumption-A"}, "scope-1"));
  assert(!state_a.exact_strategy_attempt_blocked(strategy.stable_id, {"assumption-B"}, "scope-1"));
  assert(!state_a.exact_strategy_attempt_blocked(strategy.stable_id, {"assumption-A"}, "scope-2"));

  VerificationFeedback feedback;
  feedback.request_id = "verification-request-1";
  feedback.obligation_id = "obligation-1";
  feedback.kind = VerificationFeedbackKind::MissingPremise;
  feedback.detail = "a premise is missing";
  feedback.safe_diagnostics = {"missing-premise"};
  feedback.refresh_id();
  assert(feedback.safe_for_discovery());
  assert(feedback.canonical().find("gold") == std::string::npos);
  assert(feedback.canonical().find("scorer") == std::string::npos);

  ResearchTrace trace_a;
  trace_a.add_node({"", TraceNodeKind::Problem, problem_a.stable_id});
  trace_a.add_node({"", TraceNodeKind::Conjecture, conjecture.stable_id});
  trace_a.add_edge({"", problem_a.stable_id, conjecture.stable_id, TraceEdgeKind::GeneratedFrom});
  ResearchTrace trace_b;
  trace_b.add_node({"", TraceNodeKind::Conjecture, conjecture.stable_id});
  trace_b.add_node({"", TraceNodeKind::Problem, problem_a.stable_id});
  trace_b.add_edge({"", problem_a.stable_id, conjecture.stable_id, TraceEdgeKind::GeneratedFrom});
  assert(trace_a.replay_identity() == trace_b.replay_identity());

  // A proposed artifact has no API path that silently enters trusted facts.
  assert(state_a.problem.knowledge.derived_trusted_facts.empty());
  assert(state_a.generated_conjectures.front().status == ConjectureStatus::Open);

  // These are architecture-only checks; no strategy executor, search engine,
  // numeric oracle, or runtime LLM is invoked.
  return 0;
}
