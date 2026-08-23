#include "opforge/research/v3.hpp"
#include "opforge/verification/layer19.hpp"

#include <algorithm>
#include <cassert>
#include <string>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

semantic::Judgment fact(const std::string& name, const semantic::Context& context) {
  semantic::Judgment judgment;
  judgment.context_id = context.id;
  judgment.relation_name = name;
  judgment.legacy_payload = "v3.1-lifecycle-fixture";
  judgment.refresh_id();
  return judgment;
}

ResearchProblem make_problem() {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.1-lifecycle-small-case";
  problem.metadata.provenance = "v3.1-production-lifecycle-test";
  problem.metadata.theory_version = "theory-v3.1-test";
  problem.theory.version = "theory-v3.1-test";
  problem.theory.provenance = "synthetic-lifecycle-theory";
  semantic::SpaceDeclaration x;
  x.name = "X";
  x.dimension = 1;
  x.regularity = "C0";
  x.refresh_id();
  problem.theory.add_space(x);
  problem.theory.refresh_id();

  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::Existence;
  problem.question.subject = "a bounded object related to X";
  problem.question.relation = "definedness";
  problem.question.requested_objects = {"object", "obstruction"};
  problem.scope.theory_slices = {"synthetic"};
  problem.scope.allowed_constructor_families = {"composition", "auxiliary-lemma"};
  problem.scope.bounds = {"depth=1", "objects=8"};
  problem.scope.resources.max_transitions = 32;
  problem.scope.resources.max_generated_states = 64;
  problem.scope.resources.max_active_goals = 16;
  problem.scope.resources.max_proof_obligations = 16;
  problem.scope.resources.max_verification_requests = 8;
  problem.scope.resources.max_strategy_attempts = 8;
  problem.scope.resources.max_structural_budget = 32;
  problem.scope.resources.max_verification_budget = 16;
  problem.scope.resources.max_runtime_ms = 5000;
  problem.policy.selection_policy = "structural-only-placeholder";

  const auto trusted = fact("trusted-A", problem.context);
  problem.knowledge.trusted_facts = {trusted};
  problem.knowledge.forbidden_assumptions = {fact("forbidden-B", problem.context)};
  problem.refresh_id();
  return problem;
}

GoalRecord root_goal(const ResearchState& state) {
  assert(!state.active_goals.empty());
  return state.active_goals.front();
}

}  // namespace

int main() {
  auto problem = make_problem();
  auto validation = ResearchProblemValidator{}.validate(problem);
  assert(validation.status == ValidationStatus::Valid);
  assert(ResearchProblemValidator{}.validate(problem).canonical() == validation.canonical());

  auto initialized = ResearchLifecycle::initialize(problem);
  auto initialized_again = ResearchLifecycle::initialize(problem);
  assert(initialized.initialized());
  assert(initialized.state.stable_id == initialized_again.state.stable_id);
  assert(initialized.state.canonical() == initialized_again.state.canonical());
  assert(initialized.state.resources.generated_states == 1);
  assert(initialized.state.resources.active_goals == 1);
  assert(initialized.state.provenance_graph.replay_identity() == initialized_again.state.provenance_graph.replay_identity());
  assert(!initialized.state.forbidden_assumptions.empty());
  assert(!initialized.state.trusted_knowledge_references.empty());

  auto reordered = problem;
  std::reverse(reordered.scope.allowed_constructor_families.begin(), reordered.scope.allowed_constructor_families.end());
  std::reverse(reordered.scope.bounds.begin(), reordered.scope.bounds.end());
  std::reverse(reordered.knowledge.trusted_facts.begin(), reordered.knowledge.trusted_facts.end());
  reordered.refresh_id();
  assert(reordered.stable_id == problem.stable_id);
  assert(ResearchLifecycle::initialize(reordered).state.stable_id == initialized.state.stable_id);

  auto different_context = problem;
  different_context.context.parent_id = "different-parent";
  different_context.context.refresh_id();
  different_context.refresh_id();
  assert(different_context.stable_id != problem.stable_id);

  auto different_theory = problem;
  different_theory.theory.provenance = "different-theory";
  different_theory.theory.refresh_id();
  different_theory.refresh_id();
  assert(different_theory.stable_id != problem.stable_id);

  auto round_trip_payload = ResearchProblemCodec::serialize(problem);
  auto round_trip = ResearchProblemCodec::deserialize(round_trip_payload);
  assert(round_trip.success);
  assert(round_trip.problem.has_value());
  assert(ResearchProblemCodec::semantically_equivalent(problem, *round_trip.problem));
  assert(problem.canonical() == round_trip.problem->canonical());
  assert(ResearchProblemValidator{}.validate(*round_trip.problem).status == ValidationStatus::Valid);

  auto forbidden_problem = problem;
  forbidden_problem.knowledge.forbidden_assumptions = forbidden_problem.knowledge.trusted_facts;
  assert(ResearchProblemValidator{}.validate(forbidden_problem).status == ValidationStatus::Invalid);
  auto unknown_problem = problem;
  unknown_problem.theory.id.clear();
  assert(ResearchProblemValidator{}.validate(unknown_problem).status == ValidationStatus::Unknown);
  auto unsupported_problem = problem;
  semantic::Judgment analogy;
  analogy.context_id = unsupported_problem.context.id;
  analogy.kind = semantic::JudgmentKind::Analogy;
  analogy.relation_name = "analogy";
  analogy.refresh_id();
  unsupported_problem.question.kind = ResearchQuestionKind::TargetJudgment;
  unsupported_problem.question.target_judgment = analogy;
  assert(ResearchProblemValidator{}.validate(unsupported_problem).status == ValidationStatus::Unsupported);

  auto state = initialized.state;
  auto root = root_goal(state);
  GoalRecord subgoal;
  subgoal.judgment = fact("subgoal-A", problem.context);
  subgoal.dependencies = {"trusted-reference-A"};
  auto added = ResearchLifecycle::add_subgoal(state, subgoal);
  assert(added.applied());
  state = added.state;
  const auto subgoal_id = state.active_goals.back().stable_id;
  auto structural = ResearchLifecycle::record_structural_solution(state, subgoal_id, {"structural-evidence"});
  assert(structural.applied());
  state = structural.state;
  assert(std::any_of(state.solved_goals.begin(), state.solved_goals.end(), [&](const auto& goal) {
    return goal.stable_id == subgoal_id && goal.status == GoalStatus::SolvedStructurally;
  }));
  assert(state.termination != ResearchTermination::Proved);

  semantic::ProofObligation obligation;
  obligation.label = "root-proof-obligation";
  obligation.target = root.judgment;
  obligation.context = problem.context;
  obligation.regime = problem.context.active_regime;
  obligation.refresh_id();
  auto open = ResearchLifecycle::record_open_obligation(state, root.stable_id, obligation);
  assert(open.applied());
  state = open.state;
  ProofPlanRecord plan;
  plan.dependencies = {"trusted-reference-A"};
  plan.obligation_ids = {obligation.id};
  plan.refresh_id();
  auto planned = ResearchLifecycle::attach_proof_plan(state, root.stable_id, plan);
  assert(planned.applied());
  state = planned.state;
  assert(std::any_of(state.active_goals.begin(), state.active_goals.end(), [&](const auto& goal) {
    return goal.stable_id == root.stable_id && goal.status == GoalStatus::ProofPending;
  }));

  VerificationFeedback rejected_feedback;
  rejected_feedback.request_id = "request-rejected";
  rejected_feedback.obligation_id = obligation.id;
  rejected_feedback.kind = VerificationFeedbackKind::ProofRejected;
  rejected_feedback.detail = "proof rejected; no counterexample supplied";
  rejected_feedback.refresh_id();
  auto rejected = ResearchLifecycle::record_verification_feedback(state, root.stable_id, rejected_feedback);
  assert(rejected.applied());
  assert(std::none_of(rejected.state.solved_goals.begin(), rejected.state.solved_goals.end(), [&](const auto& goal) {
    return goal.stable_id == root.stable_id && goal.status == GoalStatus::Falsified;
  }));

  auto verified_state = initialized.state;
  auto verified_open = ResearchLifecycle::record_open_obligation(verified_state, root.stable_id, obligation);
  assert(verified_open.applied());
  verified_state = verified_open.state;
  auto verified_plan = ResearchLifecycle::attach_proof_plan(verified_state, root.stable_id, plan);
  assert(verified_plan.applied());
  verified_state = verified_plan.state;
  VerificationFeedback discharged;
  discharged.request_id = "request-discharged";
  discharged.obligation_id = obligation.id;
  discharged.kind = VerificationFeedbackKind::ObligationDischarged;
  discharged.detail = "exact certificate replay accepted";
  discharged.refresh_id();
  auto proved = ResearchLifecycle::record_verification_feedback(verified_state, root.stable_id, discharged);
  assert(proved.applied());
  assert(proved.state.termination == ResearchTermination::Proved);

  auto counterexample_problem = problem;
  counterexample_problem.question.kind = ResearchQuestionKind::TargetJudgment;
  semantic::Judgment counterexample_target;
  counterexample_target.kind = semantic::JudgmentKind::Equality;
  counterexample_target.context_id = counterexample_problem.context.id;
  counterexample_target.regime = counterexample_problem.context.active_regime;
  counterexample_target.operands = {
      semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal("2", semantic::TypeRef::named("Scalar"))};
  counterexample_target.refresh_id();
  counterexample_problem.question.target_judgment = counterexample_target;
  counterexample_problem.refresh_id();
  const auto counterexample_initialized = ResearchLifecycle::initialize(counterexample_problem);
  assert(counterexample_initialized.initialized());
  const auto counterexample_root = root_goal(counterexample_initialized.state);
  verification::VerificationRequest counterexample_request;
  counterexample_request.obligation_id = counterexample_root.stable_id;
  counterexample_request.target = counterexample_root.judgment;
  counterexample_request.context = counterexample_problem.context;
  counterexample_request.regime = counterexample_problem.context.active_regime;
  counterexample_request.theory_id = counterexample_problem.theory.id;
  counterexample_request.theory_version = counterexample_problem.theory.version;
  counterexample_request.refresh_id();
  const auto counterexample_certificate = verification::VerificationOrchestrator{}.verify(
      counterexample_request, counterexample_problem.theory);
  assert(counterexample_certificate.result == verification::VerificationResultKind::CounterexampleFound);
  assert(counterexample_certificate.counterexample_kind == verification::CounterexampleKind::Exact);

  VerificationFeedback counterexample;
  counterexample.request_id = counterexample_request.id;
  counterexample.obligation_id = counterexample_request.obligation_id;
  counterexample.kind = VerificationFeedbackKind::CounterexampleFound;
  counterexample.detail = "exact counterexample certificate";
  counterexample.verification_request = counterexample_request;
  counterexample.verification_certificate = counterexample_certificate;
  counterexample.refresh_id();
  auto falsified = ResearchLifecycle::record_verification_feedback(
      counterexample_initialized.state, counterexample_root.stable_id, counterexample);
  assert(falsified.applied());
  assert(falsified.state.termination == ResearchTermination::Falsified);

  auto unsupported_state = initialized.state;
  VerificationFeedback unsupported_feedback;
  unsupported_feedback.request_id = "request-unsupported";
  unsupported_feedback.kind = VerificationFeedbackKind::UnsupportedFormalFragment;
  unsupported_feedback.detail = "backend fragment unavailable";
  unsupported_feedback.refresh_id();
  auto unsupported = ResearchLifecycle::record_verification_feedback(unsupported_state, root.stable_id,
                                                                      unsupported_feedback);
  assert(unsupported.applied());
  assert(unsupported.state.termination == ResearchTermination::UnsupportedLanguage);

  auto lemma_state = initialized.state;
  Conjecture conjecture;
  conjecture.statement = fact("generated-conjecture", problem.context);
  conjecture.status = ConjectureStatus::Generated;
  conjecture.refresh_id();
  lemma_state.generated_conjectures.push_back(conjecture);
  lemma_state.refresh_id();
  assert(lemma_state.accepted_derived_lemmas.empty());
  assert(lemma_state.generated_conjectures.front().status == ConjectureStatus::Generated);
  DerivedLemma lemma;
  lemma.statement = fact("verified-lemma", problem.context);
  lemma.evidence_refs = {"exact-certificate-1"};
  lemma.route = TrustRoute::ExactVerificationCertificate;
  lemma.refresh_id();
  auto trusted = ResearchLifecycle::accept_verified_lemma(lemma_state, lemma);
  assert(trusted.applied());
  assert(trusted.state.accepted_derived_lemmas.size() == 1);
  assert(trusted.state.generated_conjectures.front().status == ConjectureStatus::Generated);

  auto invalidation_state = trusted.state;
  auto dependent_conjecture = conjecture;
  dependent_conjecture.dependencies = {lemma.stable_id};
  dependent_conjecture.refresh_id();
  invalidation_state.generated_conjectures.push_back(dependent_conjecture);
  GoalRecord dependent_goal;
  dependent_goal.judgment = fact("dependent-goal", problem.context);
  dependent_goal.dependencies = {lemma.stable_id};
  dependent_goal.refresh_id();
  invalidation_state.active_goals.push_back(dependent_goal);
  GoalRecord unrelated_goal;
  unrelated_goal.judgment = fact("unrelated-goal", problem.context);
  unrelated_goal.refresh_id();
  invalidation_state.active_goals.push_back(unrelated_goal);
  ProofPlanRecord dependent_plan;
  dependent_plan.dependencies = {lemma.stable_id};
  dependent_plan.refresh_id();
  invalidation_state.proof_plans.push_back(dependent_plan);
  invalidation_state.refresh_id();
  auto invalidated = ResearchLifecycle::invalidate_dependency(invalidation_state, lemma.stable_id);
  assert(invalidated.applied());
  assert(invalidated.state.accepted_derived_lemmas.front().invalidated);
  assert(invalidated.state.generated_conjectures.back().status == ConjectureStatus::InvalidatedByDependency);
  assert(invalidated.state.proof_plans.back().invalidated);
  assert(std::any_of(invalidated.state.unresolved_goals.begin(), invalidated.state.unresolved_goals.end(),
                     [&](const auto& goal) { return goal.stable_id == dependent_goal.stable_id && goal.status == GoalStatus::Invalidated; }));
  assert(std::any_of(invalidated.state.active_goals.begin(), invalidated.state.active_goals.end(),
                     [&](const auto& goal) { return goal.stable_id == unrelated_goal.stable_id && goal.status == GoalStatus::Active; }));

  auto replay_state = initialized.state;
  auto replay_added = ResearchLifecycle::add_subgoal(replay_state, subgoal);
  assert(replay_added.applied());
  replay_state = replay_added.state;
  FailureRecord failure;
  failure.strategy_id = "future-strategy-placeholder";
  failure.reason = FailureReason::MissingPremise;
  failure.scope_id = "scope-A";
  failure.refresh_id();
  auto replay_failed = ResearchLifecycle::record_failure(replay_state, failure);
  assert(replay_failed.applied());
  replay_state = replay_failed.state;
  ResourceUsage usage;
  usage.consumed_structural_budget = 2;
  usage.consumed_verification_budget = 1;
  auto replay_consumed = ResearchLifecycle::consume_resources(replay_state, usage);
  assert(replay_consumed.applied());
  replay_state = replay_consumed.state;
  auto replay = ResearchLifecycle::replay(problem, replay_state.transition_log);
  assert(replay.success);
  assert(replay.state.stable_id == replay_state.stable_id);
  assert(replay.state.canonical() == replay_state.canonical());
  assert(replay.replay_digest == replay_state.replay_identity());
  auto tampered_log = replay_state.transition_log;
  tampered_log.back().sequence += 1;
  auto tampered_replay = ResearchLifecycle::replay(problem, tampered_log);
  assert(!tampered_replay.success);
  assert(tampered_replay.reason.find("sequence") != std::string::npos);

  auto budget_problem = problem;
  budget_problem.scope.resources.max_transitions = 1;
  budget_problem.refresh_id();
  auto budget_state = ResearchLifecycle::initialize(budget_problem).state;
  auto first_budget_transition = ResearchLifecycle::add_subgoal(budget_state, subgoal);
  assert(first_budget_transition.applied());
  auto budget_end = ResearchLifecycle::record_failure(first_budget_transition.state, failure);
  assert(budget_end.status == TransitionStatus::ResourceBudgetEnded);
  assert(budget_end.state.termination == ResearchTermination::ResourceBudgetEnded);
  auto exhausted_state = initialized.state;
  exhausted_state.termination = ResearchTermination::SearchExhaustedRelative;
  exhausted_state.refresh_id();
  assert(ResultBundle::from_state(exhausted_state).termination == LifecycleTermination::ExhaustedRelativeScope);

  auto bundle = ResultBundle::from_state(proved.state);
  assert(bundle.problem_identity == problem.stable_id);
  assert(!bundle.final_state_identity.empty());
  assert(bundle.canonical().find("gold") == std::string::npos);
  assert(bundle.canonical().find("scorer") == std::string::npos);
  assert(!proved.state.problem.policy.allow_runtime_llm);
  assert(!proved.state.problem.policy.allow_numeric_guidance);
  assert(proved.state.resources.verification_requests > 0);

  return 0;
}
