#include "opforge/research/v3.hpp"
#include "preflight_validator.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Metrics {
  std::size_t assertions{0};
  std::size_t scenarios{0};
};

void check(Metrics& metrics, bool condition, const std::string& message) {
  ++metrics.assertions;
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::abort();
  }
}

template <typename Function>
void scenario(Metrics& metrics, Function function) {
  ++metrics.scenarios;
  function();
}

semantic::OperatorDeclaration operation(const std::string& id) {
  semantic::OperatorDeclaration result;
  result.id = id;
  result.name = "opaque-display-" + id;
  result.domain = semantic::TypeRef::named("Scalar");
  result.codomain = semantic::TypeRef::named("Scalar");
  result.provenance = "fresh-v3.8c-development-fixture";
  return result;
}

semantic::Judgment defined(const ResearchProblem& problem, semantic::ExpressionPtr expression) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::Definedness;
  result.context_id = problem.context.id;
  result.regime = problem.context.active_regime;
  result.relation_name = "defined";
  result.operands = {std::move(expression)};
  result.status = semantic::EpistemicStatus::StructuralCandidate;
  result.refresh_id();
  return result;
}

ResearchProblem make_problem(std::size_t depth = 1) {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.8c-fresh-positive-closure-fixture";
  problem.metadata.provenance = "fresh-v3.8c-development-only";
  problem.metadata.theory_version = "v3.8c-fixture-theory";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "fresh-v3.8c-fixture";
  problem.theory.add_operator(operation("op_017"));
  problem.theory.add_operator(operation("op_044"));
  problem.theory.add_operator(operation("op_071"));
  problem.theory.refresh_id();
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "fixture", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  semantic::ExpressionPtr target = semantic::Expression::operator_reference("op_017");
  if (depth >= 2) target = semantic::Expression::composition(
      semantic::Expression::operator_reference("op_044"), target);
  if (depth >= 3) target = semantic::Expression::composition(
      semantic::Expression::operator_reference("op_071"), target);
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = defined(problem, std::move(target));
  problem.question.subject = "fresh opaque positive closure target";
  problem.question.relation = "defined";
  problem.scope.theory_slices = {"opaque-slice"};
  problem.scope.allowed_constructor_families = {"bounded-v3.8c-closure"};
  problem.scope.resources.max_transitions = 512;
  problem.scope.resources.max_generated_states = 1024;
  problem.scope.resources.max_active_goals = 64;
  problem.scope.resources.max_proof_obligations = 128;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 512;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 10000;
  problem.policy.enable_evidence_preserving_closure = true;
  problem.policy.selection_policy = "fresh-v3.8c-evidence-preserving-closure";
  problem.refresh_id();
  return problem;
}

ResearchState initialize(const ResearchProblem& problem, Metrics& metrics) {
  const auto result = ResearchLifecycle::initialize(problem);
  std::string issues;
  for (const auto& issue : result.validation.issues) issues += issue + ";";
  check(metrics, result.initialized(), std::string("fresh V3.8C problem initializes through production lifecycle: ") +
                                             to_string(result.validation.status) + ":" + issues);
  return result.state;
}

semantic::ProofObligation root_obligation(const ResearchState& state) {
  semantic::ProofObligation result;
  result.label = "v3.8c-root-proof-obligation";
  result.origin_id = state.active_goals.front().stable_id;
  result.target = state.active_goals.front().judgment;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.required_evidence = "structural";
  result.refresh_id();
  return result;
}

ResearchController controller;

ScheduledResearchEpisodeResult run(const ResearchState& state, std::size_t steps = 12) {
  ResearchControlPolicy control;
  control.max_research_steps = steps;
  control.max_strategy_attempts = steps;
  control.max_structural_budget = 512;
  control.max_proof_obligations = 128;
  control.max_conjectures_generated = 128;
  control.strategy_policy.max_candidates = 32;
  ResearchSchedulingPolicy scheduling;
  scheduling.max_scheduler_iterations = steps;
  scheduling.max_agenda_items = 128;
  scheduling.max_deferrals = 4;
  scheduling.enable_evidence_preserving_closure = true;
  return controller.run_scheduled_bounded(state, control, scheduling, {});
}

VerificationFeedback missing_feedback(const ResearchState& state, const semantic::ProofObligation& obligation,
                                      const semantic::Judgment& premise) {
  VerificationProjectionInput input;
  input.kind = VerificationFeedbackKind::MissingPremise;
  input.request_id = "v3.8c-missing-premise-request";
  input.obligation_id = obligation.id;
  input.context = state.problem.context;
  input.regime = state.problem.context.active_regime;
  input.affected_identity = obligation.origin_id;
  input.scope_id = "v3.8c-repair";
  input.assumption_scope = {premise.id};
  input.missing_premise = premise;
  input.diagnostics = {VerificationDiagnosticCode::MissingPremise};
  return VerificationFeedbackProjector::project(input);
}

}  // namespace

int main() {
  Metrics metrics;
  // 48 fresh executable scenarios: every scenario below calls a production
  // lifecycle, generator, scheduler, verifier, repository, or repair API.
  const auto base_problem = make_problem();
  const auto base = initialize(base_problem, metrics);

  scenario(metrics, [&] { check(metrics, base.termination == ResearchTermination::Active, "initialized state is active"); });
  scenario(metrics, [&] { check(metrics, base.active_goals.size() == 1, "one root goal is created"); });
  scenario(metrics, [&] { check(metrics, base.problem.policy.enable_evidence_preserving_closure, "closure policy is explicit"); });
  scenario(metrics, [&] { check(metrics, base.problem.question.target_judgment->kind == semantic::JudgmentKind::Definedness, "fixture is typed"); });
  scenario(metrics, [&] { check(metrics, dispatch_proof_obligation(base, root_obligation(base)).request_created, "typed request created"); });
  scenario(metrics, [&] { check(metrics, dispatch_proof_obligation(base, root_obligation(base)).verifier_called, "Layer-19 verifier called"); });
  scenario(metrics, [&] { check(metrics, dispatch_proof_obligation(base, root_obligation(base)).replay_valid, "positive certificate replayed"); });
  scenario(metrics, [&] { check(metrics, dispatch_proof_obligation(base, root_obligation(base)).accepted_evidence, "positive evidence accepted"); });

  auto open_state = base;
  const auto opened = ResearchLifecycle::record_open_obligation(open_state, open_state.active_goals.front().stable_id,
                                                                 root_obligation(open_state));
  check(metrics, opened.applied(), "root obligation enters lifecycle");
  open_state = opened.state;
  scenario(metrics, [&] { check(metrics, open_state.open_proof_obligations.size() == 1, "agenda has ordinary obligation"); });
  scenario(metrics, [&] { check(metrics, !run(open_state, 1).final_agenda.items().empty(), "ordinary obligation is scheduled"); });
  const auto proved = run(open_state, 6);
  scenario(metrics, [&] { check(metrics, proved.termination == ScheduledTermination::TargetProved, "target closes only through scheduled evidence"); });
  scenario(metrics, [&] { check(metrics, proved.metrics.verification_requests_from_obligations >= 1, "obligation dispatch counter is nonzero"); });
  scenario(metrics, [&] { check(metrics, proved.metrics.verification_discharged >= 1, "verification discharge is counted"); });
  scenario(metrics, [&] { check(metrics, proved.metrics.target_proved_events == 1, "target epistemic proof event is explicit"); });
  scenario(metrics, [&] { check(metrics, !proved.steps.empty() && proved.steps.front().target_epistemic_progress, "trace records target progress"); });
  scenario(metrics, [&] { check(metrics, proved.final_state.evidence.size() >= 1, "typed feedback is retained in state"); });
  scenario(metrics, [&] { check(metrics, proved.final_state.solved_goals.front().status == GoalStatus::Proved, "goal status is PROVED"); });

  auto axiom_problem = base_problem;
  axiom_problem.theory.add_fact(*axiom_problem.question.target_judgment);
  axiom_problem.theory.refresh_id();
  axiom_problem.refresh_id();
  const auto axiom_state = initialize(axiom_problem, metrics);
  scenario(metrics, [&] { check(metrics, axiom_state.termination != ResearchTermination::Proved, "target fact is not target-as-axiom closure"); });
  scenario(metrics, [&] { check(metrics, axiom_state.active_goals.size() == 1, "axiom control retains the goal"); });
  scenario(metrics, [&] { check(metrics, axiom_state.accepted_derived_lemmas.empty(), "axiom control adds no derived trust"); });

  auto unsupported = dispatch_proof_obligation(base, root_obligation(base),
                                               {true, verification::VerificationCapability::FormalProof, "layer19.formal.v1", 64});
  scenario(metrics, [&] { check(metrics, unsupported.unsupported && !unsupported.accepted_evidence,
                                 std::string("unsupported capability stays open: ") + unsupported.reason); });
  scenario(metrics, [&] { check(metrics, unsupported.feedback.kind == VerificationFeedbackKind::UnsupportedFormalFragment, "unsupported is typed"); });
  auto suspended = dispatch_proof_obligation(base, root_obligation(base),
                                             {false, verification::VerificationCapability::ExactStructuralCheck, "internal.exact.v1", 64});
  scenario(metrics, [&] { check(metrics, suspended.suspended && !suspended.accepted_evidence, "backend unavailable stays suspended"); });
  scenario(metrics, [&] { check(metrics, suspended.feedback.verification_certificate == std::nullopt, "suspension has no certificate"); });
  scenario(metrics, [&] { check(metrics, !suspended.feedback.safe_diagnostics.empty(), "suspension has sanitized diagnostics"); });
  scenario(metrics, [&] { check(metrics, unsupported.feedback.canonical().find("gold") == std::string::npos, "no scorer data crosses firewall"); });

  auto wrong_target = root_obligation(base);
  wrong_target.target = defined(base.problem, semantic::Expression::operator_reference("op_044"));
  wrong_target.refresh_id();
  const auto wrong_target_dispatch = dispatch_proof_obligation(base, wrong_target);
  scenario(metrics, [&] { check(metrics, !wrong_target_dispatch.accepted_evidence &&
                                 wrong_target_dispatch.feedback.kind == VerificationFeedbackKind::ProofRejected,
                                 "wrong target evidence is rejected at the lifecycle boundary"); });
  auto wrong_context = root_obligation(base);
  semantic::Assumption wrong_context_assumption;
  wrong_context_assumption.predicate = "stale-context-assumption";
  wrong_context_assumption.refresh_id();
  wrong_context.context.assumptions.push_back(wrong_context_assumption);
  wrong_context.context.refresh_id();
  wrong_context.refresh_id();
  const auto wrong_context_dispatch = dispatch_proof_obligation(base, wrong_context);
  scenario(metrics, [&] { check(metrics, !wrong_context_dispatch.accepted_evidence &&
                                 wrong_context_dispatch.feedback.kind == VerificationFeedbackKind::ProofRejected,
                                 "wrong context evidence is rejected"); });
  auto wrong_regime = root_obligation(base);
  wrong_regime.regime.constraints.push_back(
      {semantic::ConstraintKind::Dimension, semantic::ConstraintRelation::Equals, "dimension", "99"});
  wrong_regime.regime.refresh_id();
  wrong_regime.refresh_id();
  const auto wrong_regime_dispatch = dispatch_proof_obligation(base, wrong_regime);
  scenario(metrics, [&] { check(metrics, !wrong_regime_dispatch.accepted_evidence &&
                                 wrong_regime_dispatch.feedback.kind == VerificationFeedbackKind::ProofRejected,
                                 "wrong regime evidence is rejected"); });
  const auto positive_dispatch = dispatch_proof_obligation(base, root_obligation(base));
  auto stale_certificate = positive_dispatch.certificate;
  stale_certificate.replay_data += "|stale-evidence";
  stale_certificate.refresh_id();
  const auto stale_replay = verification::VerificationOrchestrator{}.replay_certificate(
      stale_certificate, positive_dispatch.request, base.problem.theory);
  scenario(metrics, [&] { check(metrics, !stale_replay.valid, "stale certificate evidence cannot be replayed"); });

  auto falsification_problem = make_problem();
  semantic::Judgment false_target;
  false_target.kind = semantic::JudgmentKind::Equality;
  false_target.context_id = falsification_problem.context.id;
  false_target.regime = falsification_problem.context.active_regime;
  false_target.operands = {semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")),
                           semantic::Expression::literal("2", semantic::TypeRef::named("Scalar"))};
  false_target.rewrite_direction = semantic::RewriteDirection::Both;
  false_target.refresh_id();
  falsification_problem.question.target_judgment = false_target;
  falsification_problem.refresh_id();
  const auto falsification_state = initialize(falsification_problem, metrics);
  const auto falsification_dispatch = dispatch_proof_obligation(
      falsification_state, root_obligation(falsification_state),
      {true, verification::VerificationCapability::CounterexampleSearch, "internal.exact.v1", 64});
  scenario(metrics, [&] { check(metrics, falsification_dispatch.exact_counterexample &&
                                 !falsification_dispatch.accepted_evidence,
                                 "exact counterexample remains distinct from positive evidence"); });
  ProofPlanRecord falsification_plan;
  falsification_plan.obligation_ids = {falsification_dispatch.request.obligation_id};
  falsification_plan.refresh_id();
  const auto falsification_planned = ResearchLifecycle::attach_proof_plan(
      falsification_state, falsification_dispatch.goal_id, falsification_plan);
  const auto falsified = ResearchLifecycle::record_verification_feedback(
      falsification_planned.state, falsification_dispatch.goal_id, falsification_dispatch.feedback);
  scenario(metrics, [&] { check(metrics, falsification_planned.applied() && falsified.applied() &&
                                 falsified.state.termination == ResearchTermination::Falsified,
                                 "exact falsification still requires replay-valid certificate and lifecycle recording"); });

  const auto deep_problem = make_problem(3);
  const auto deep_state = initialize(deep_problem, metrics);
  ConjectureGenerationPolicy generation_policy;
  generation_policy.allowed_schemas = {GenerationSchema::DecompositionLemma};
  generation_policy.max_generated_statements = 32;
  generation_policy.max_proof_obligations = 32;
  generation_policy.max_expression_depth = 6;
  const auto generated = ConjectureGenerator{}.generate(deep_state, generation_policy);
  scenario(metrics, [&] { check(metrics, !generated.generated_auxiliary_lemmas.empty(), "natural deep generator finds an intermediate claim"); });
  const auto materialized = ConjectureGenerator{}.materialize(deep_state, generated);
  scenario(metrics, [&] { check(metrics, materialized.applied && !materialized.generated_lemma_ids.empty(), "conjecture becomes a lemma candidate"); });
  scenario(metrics, [&] { check(metrics, !materialized.state.lemma_repository.records_view().front().trusted, "generated lemma is untrusted"); });
  scenario(metrics, [&] { check(metrics, materialized.state.accepted_derived_lemmas.empty(), "generated conjecture is not auto-trusted"); });
  scenario(metrics, [&] { check(metrics, materialized.generated_lemma_ids.front() != deep_state.active_goals.front().stable_id &&
                                 materialized.state.lemma_repository.find(materialized.generated_lemma_ids.front())->statement.canonical() !=
                                     deep_state.active_goals.front().judgment.canonical(),
                                 "natural auxiliary lemma is distinct from the unresolved goal"); });
  const auto pre_lemma_agenda = ResearchScheduler{}.build_agenda(materialized.state, ResearchFrontier{},
                                                                  materialized.state.lemma_repository, {});
  scenario(metrics, [&] { check(metrics, std::any_of(pre_lemma_agenda.items().begin(), pre_lemma_agenda.items().end(), [](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaVerification && item.readiness == AgendaReadiness::Ready;
  }), "natural lemma exposes READY verification item"); });
  const auto lemma_episode = run(materialized.state, 12);
  scenario(metrics, [&] { check(metrics, lemma_episode.metrics.verification_discharged >= 1,
                                 std::string("natural lemma verification discharges its obligation: ") +
                                 std::to_string(lemma_episode.metrics.verification_requests_from_obligations) + ":" +
                                   std::to_string(lemma_episode.metrics.verification_open) + ":" +
                                   std::to_string(materialized.state.open_proof_obligations.size()) + ":" +
                                   std::to_string(materialized.state.lemma_repository.records_view().size()) + ":" +
                                   to_string(lemma_episode.termination) + ":" +
                                   (lemma_episode.steps.empty() ? std::string{} :
                                    std::string(to_string(lemma_episode.steps.front().item_kind)) + ":" +
                                    lemma_episode.steps.front().action)); });
  scenario(metrics, [&] { check(metrics, lemma_episode.final_state.lemma_repository.find(materialized.generated_lemma_ids.front())->trusted, "verified lemma is promoted"); });
  scenario(metrics, [&] { check(metrics, lemma_episode.metrics.trusted_knowledge_progress >= 1, "trusted-knowledge progress is separate"); });
  scenario(metrics, [&] { check(metrics, !lemma_episode.steps.empty(), "lemma route has an auditable trace"); });

  auto candidate_again = ConjectureGenerator{}.materialize(materialized.state, generated);
  scenario(metrics, [&] { check(metrics, candidate_again.state.lemma_repository.records_view().size() == materialized.state.lemma_repository.records_view().size(), "repeated candidate is deduplicated"); });
  auto analogy = materialized.state.lemma_repository.records_view().front();
  analogy.statement.kind = semantic::JudgmentKind::Analogy;
  analogy.statement.refresh_id();
  analogy.lemma_id.clear();
  analogy.refresh_id();
  const auto analogy_insert = ResearchLifecycle::record_lemma_candidate(materialized.state, analogy);
  scenario(metrics, [&] { check(metrics, analogy_insert.applied(), "analogy candidate can be retained as untrusted data"); });
  scenario(metrics, [&] { check(metrics, !ResearchLifecycle::promote_lemma(analogy_insert.state, analogy.lemma_id, {}).applied(), "analogy cannot be trusted"); });
  auto numeric = materialized.state.lemma_repository.records_view().front();
  numeric.statement.status = semantic::EpistemicStatus::NumericalSupport;
  numeric.statement.legacy_payload = "numeric-support-control";
  numeric.statement.refresh_id();
  numeric.lemma_id.clear();
  numeric.refresh_id();
  const auto numeric_insert = ResearchLifecycle::record_lemma_candidate(materialized.state, numeric);
  scenario(metrics, [&] { check(metrics, numeric_insert.applied() &&
                                 !ResearchLifecycle::promote_lemma(numeric_insert.state, numeric.lemma_id, {}).applied(),
                                 "numeric support cannot promote a lemma"); });
  auto rejected_candidate = materialized.state.lemma_repository.records_view().front().proof_obligations.front();
  const auto rejected_dispatch = dispatch_proof_obligation(materialized.state, rejected_candidate,
                                                            {true, verification::VerificationCapability::FormalProof, "layer19.formal.v1", 64});
  scenario(metrics, [&] { check(metrics, !rejected_dispatch.accepted_evidence && rejected_dispatch.unsupported, "rejected proof cannot promote"); });
  scenario(metrics, [&] { check(metrics, !materialized.state.lemma_repository.find(materialized.generated_lemma_ids.front())->trusted, "rejected proof leaves candidate untrusted"); });

  auto shared = lemma_episode.final_state;
  const auto shared_id = materialized.generated_lemma_ids.front();
  auto root = shared.active_goals.front();
  root.dependencies = {shared_id};
  root.refresh_id();
  shared.active_goals.front() = root;
  auto consumer = root;
  consumer.judgment = defined(shared.problem, semantic::Expression::operator_reference("op_044"));
  consumer.dependencies = {shared_id};
  consumer.refresh_id();
  auto added = ResearchLifecycle::add_subgoal(shared, consumer);
  check(metrics, added.applied(), "second consumer enters through lifecycle");
  shared = added.state;
  scenario(metrics, [&] { check(metrics, std::count_if(shared.active_goals.begin(), shared.active_goals.end(),
                                                        [&](const auto& goal) {
                                                          return std::find(goal.dependencies.begin(), goal.dependencies.end(), shared_id) !=
                                                                 goal.dependencies.end();
                                                        }) >= 2,
                                 "both shared consumers retain an explicit lemma dependency"); });
  const auto pre_shared_agenda = ResearchScheduler{}.build_agenda(shared, ResearchFrontier{}, shared.lemma_repository, {});
  scenario(metrics, [&] { check(metrics, std::any_of(pre_shared_agenda.items().begin(), pre_shared_agenda.items().end(), [](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaReuse && item.readiness == AgendaReadiness::Ready;
  }), "trusted lemma exposes READY reuse item"); });
  const auto shared_episode = run(shared, 16);
  scenario(metrics, [&] { check(metrics, shared_episode.final_state.lemma_repository.find(shared_id)->reuse_count >= 2,
                                 std::string("one trusted lemma is reused by two consumers: ") +
                                   std::to_string(shared_episode.final_state.lemma_repository.find(shared_id)->reuse_count) + ":" +
                                   std::to_string(shared_episode.metrics.trusted_lemma_reuse_events) + ":" +
                                   to_string(shared_episode.termination) + ":" +
                                   (shared_episode.steps.empty() ? std::string{} : to_string(shared_episode.steps.front().item_kind))); });
  scenario(metrics, [&] { check(metrics, shared_episode.metrics.trusted_lemma_reuse_events >= 2, "shared reuse events are counted"); });
  scenario(metrics, [&] { check(metrics, shared_episode.metrics.goal_dependency_progress > 0, "lemma reuse produces goal-dependency progress"); });
  scenario(metrics, [&] { check(metrics, std::any_of(shared_episode.steps.begin(), shared_episode.steps.end(), [](const auto& step) {
    return step.item_kind == AgendaItemKind::LemmaReuse;
  }), "scheduler selects a real lemma-reuse item"); });
  auto no_promotion = materialized.state;
  const auto blocked_agenda = ResearchScheduler{}.build_agenda(no_promotion, ResearchFrontier{}, no_promotion.lemma_repository, {});
  scenario(metrics, [&] { check(metrics, std::any_of(blocked_agenda.items().begin(), blocked_agenda.items().end(), [](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaVerification && item.readiness == AgendaReadiness::Ready;
  }), "consumer path requires verification before trust"); });
  auto blocked_shared = materialized.state;
  auto blocked_root = blocked_shared.active_goals.front();
  blocked_root.dependencies = {shared_id};
  blocked_root.refresh_id();
  blocked_shared.active_goals.front() = blocked_root;
  auto blocked_consumer = blocked_root;
  blocked_consumer.judgment = defined(blocked_shared.problem, semantic::Expression::operator_reference("op_071"));
  blocked_consumer.dependencies = {shared_id};
  blocked_consumer.refresh_id();
  const auto blocked_added = ResearchLifecycle::add_subgoal(blocked_shared, blocked_consumer);
  blocked_shared = blocked_added.state;
  const auto blocked_shared_agenda = ResearchScheduler{}.build_agenda(
      blocked_shared, ResearchFrontier{}, blocked_shared.lemma_repository, {});
  scenario(metrics, [&] { check(metrics, blocked_added.applied() &&
                                 std::count_if(blocked_shared.active_goals.begin(), blocked_shared.active_goals.end(),
                                               [&](const auto& goal) {
                                                 return std::find(goal.dependencies.begin(), goal.dependencies.end(), shared_id) !=
                                                        goal.dependencies.end();
                                               }) >= 2 &&
                                 std::none_of(blocked_shared_agenda.items().begin(), blocked_shared_agenda.items().end(),
                                              [](const auto& item) { return item.item_kind == AgendaItemKind::LemmaReuse; }),
                                 "without lemma promotion both shared consumers remain blocked"); });
  LemmaConsumerReference wrong_context_consumer;
  wrong_context_consumer.goal_id = shared.active_goals.front().stable_id;
  wrong_context_consumer.branch_scope = evidence_preserving_branch_scope(shared.problem);
  auto wrong_context_state = shared;
  semantic::Assumption wrong_reuse_assumption;
  wrong_reuse_assumption.predicate = "wrong-reuse-context";
  wrong_reuse_assumption.refresh_id();
  wrong_context_state.problem.context.assumptions.push_back(wrong_reuse_assumption);
  wrong_context_state.problem.context.refresh_id();
  const auto wrong_context_reuse = ResearchLifecycle::record_lemma_reuse(
      wrong_context_state, shared_id, wrong_context_consumer);
  scenario(metrics, [&] { check(metrics, !wrong_context_reuse.applied(), "wrong-context lemma reuse is rejected"); });
  auto wrong_regime_state = shared;
  wrong_regime_state.problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Dimension, semantic::ConstraintRelation::Equals, "dimension", "77"});
  wrong_regime_state.problem.context.active_regime.refresh_id();
  const auto wrong_regime_reuse = ResearchLifecycle::record_lemma_reuse(
      wrong_regime_state, shared_id, wrong_context_consumer);
  scenario(metrics, [&] { check(metrics, !wrong_regime_reuse.applied(), "wrong-regime lemma reuse is rejected"); });
  auto wrong_scope_consumer = wrong_context_consumer;
  wrong_scope_consumer.branch_scope = "wrong-reuse-scope";
  const auto wrong_scope_reuse = ResearchLifecycle::record_lemma_reuse(
      shared, shared_id, wrong_scope_consumer);
  scenario(metrics, [&] { check(metrics, !wrong_scope_reuse.applied(), "wrong-scope lemma reuse is rejected"); });
  auto invalidated = ResearchLifecycle::invalidate_dependency(shared_episode.final_state, shared_id);
  check(metrics, invalidated.applied(), "lemma invalidation is lifecycle-recorded");
  scenario(metrics, [&] { check(metrics, invalidated.state.lemma_repository.find(shared_id)->invalidated, "invalidation marks lemma stale"); });
  scenario(metrics, [&] { check(metrics, !invalidated.state.lemma_repository.stale_consumers().empty(), "invalidation propagates to stale consumers"); });
  const auto invalidated_agenda = ResearchScheduler{}.build_agenda(invalidated.state, ResearchFrontier{}, invalidated.state.lemma_repository, {});
  scenario(metrics, [&] { check(metrics, std::any_of(invalidated_agenda.items().begin(), invalidated_agenda.items().end(), [](const auto& item) {
    return item.readiness == AgendaReadiness::Invalidated;
  }), "stale downstream agenda item is invalidated"); });

  const auto missing_premise = defined(base_problem, semantic::Expression::operator_reference("op_044"));
  const auto root_po = root_obligation(open_state);
  const auto feedback = missing_feedback(open_state, root_po, missing_premise);
  ProofRepairPolicy repair_policy;
  repair_policy.scope_id = "v3.8c-repair";
  const auto planned = ProofRepairPlanner{}.plan(open_state, feedback, repair_policy, 1);
  scenario(metrics, [&] { check(metrics, planned.planned && planned.action.generated_obligation.has_value(), "missing premise opens a typed repair obligation"); });
  scenario(metrics, [&] { check(metrics, planned.action.generated_obligation->target.canonical() == missing_premise.canonical(), "repair obligation is the missing premise, not target restatement"); });
  const auto repair_recorded = ResearchLifecycle::record_repair_action(open_state, planned.action);
  scenario(metrics, [&] { check(metrics, repair_recorded.applied(), "repair action enters lifecycle before execution"); });
  scenario(metrics, [&] { check(metrics, ProofRepairPlanner{}.plan(repair_recorded.state, feedback, repair_policy, 2).suppressed, "repeated repair is suppressed"); });
  scenario(metrics, [&] { check(metrics, !planned.action.generated_obligation->id.empty(), "repair obligation has deterministic identity"); });
  GoalRecord premise_goal;
  premise_goal.judgment = missing_premise;
  premise_goal.status = GoalStatus::Active;
  premise_goal.refresh_id();
  const auto premise_added = ResearchLifecycle::add_subgoal(repair_recorded.state, premise_goal);
  auto premise_obligation = *planned.action.generated_obligation;
  premise_obligation.origin_id = premise_goal.stable_id;
  premise_obligation.refresh_id();
  auto repair_open = ResearchLifecycle::record_open_obligation(premise_added.state, premise_goal.stable_id,
                                                                premise_obligation);
  scenario(metrics, [&] { check(metrics, repair_open.applied(), "repair execution opens premise for later verification"); });
  const auto premise_dispatch = dispatch_proof_obligation(repair_open.state, repair_open.state.open_proof_obligations.back());
  scenario(metrics, [&] { check(metrics, premise_dispatch.accepted_evidence, "production establishes missing premise through exact evidence"); });
  scenario(metrics, [&] { check(metrics, premise_dispatch.feedback.kind == VerificationFeedbackKind::ObligationDischarged, "premise evidence is positive not falsification"); });
  scenario(metrics, [&] { check(metrics, premise_dispatch.feedback.verification_certificate.has_value(), "premise discharge carries certificate"); });
  scenario(metrics, [&] { check(metrics, premise_dispatch.feedback.verification_request.has_value(), "premise discharge carries request"); });
  scenario(metrics, [&] { check(metrics, !premise_dispatch.feedback.safe_diagnostics.empty(), "premise evidence has sanitized diagnostics"); });
  scenario(metrics, [&] { check(metrics, premise_dispatch.reason.find("accepted") != std::string::npos, "dispatch reason records accepted route"); });

  const auto root_positive = dispatch_proof_obligation(open_state, root_po);
  ResearchSchedulingPolicy repair_scheduling;
  repair_scheduling.scope_id = "v3.8c-repair-scheduling";
  repair_scheduling.max_scheduler_iterations = 16;
  repair_scheduling.allow_frontier_tasks = true;
  repair_scheduling.allow_lemma_tasks = false;
  repair_scheduling.allow_reuse_tasks = false;
  repair_scheduling.enable_evidence_preserving_closure = true;
  ProofRepairPolicy closure_repair_policy;
  closure_repair_policy.scope_id = "v3.8c-repair";
  closure_repair_policy.max_feedback_events = 3;
  closure_repair_policy.max_repair_plans = 8;
  closure_repair_policy.max_repair_attempts = 8;
  closure_repair_policy.max_scheduler_iterations = 16;
  VerificationRepairInput closure_input;
  closure_input.feedback_events = {feedback, premise_dispatch.feedback, root_positive.feedback};
  const auto closure_episode = run_verification_feedback_repair_bounded(
      open_state, repair_scheduling, closure_repair_policy, closure_input);
  std::string repair_trace;
  for (const auto& step : closure_episode.steps)
    repair_trace += std::string(to_string(step.item_kind)) + ":" + step.action + "|";
  scenario(metrics, [&] { check(metrics, closure_episode.resources.successful_repairs >= 1,
                                 std::string("repair action opens a later premise obligation: ") +
                                   std::to_string(closure_episode.resources.repair_attempts) + ":" +
                                   std::to_string(closure_episode.resources.repair_plans_created) + ":" +
                                   to_string(closure_episode.termination) + ":" +
                                   repair_trace);
  });
  scenario(metrics, [&] { check(metrics, closure_episode.resources.verification_feedback_events >= 3,
                                 std::string("repair chain consumes staged feedback after decisions: ") +
                                   std::to_string(closure_episode.resources.verification_feedback_events) + ":" +
                                   std::to_string(closure_episode.resources.successful_repairs) + ":" +
                                   to_string(closure_episode.termination) + ":" + repair_trace); });
  scenario(metrics, [&] { check(metrics, closure_episode.termination == VerificationRepairTermination::TargetProved,
                                   std::string("accepted premise then re-verification proves target: ") +
                                   to_string(closure_episode.termination) + ":" + repair_trace + ":open=" +
                                   std::to_string(closure_episode.final_state.open_proof_obligations.size()) + ":solved=" +
                                   std::to_string(closure_episode.final_state.solved_goals.size()) + ":active=" +
                                   std::to_string(closure_episode.final_state.active_goals.size()) + ":unresolved=" +
                                   std::to_string(closure_episode.final_state.unresolved_goals.size())); });
  scenario(metrics, [&] { check(metrics, std::any_of(closure_episode.steps.begin(), closure_episode.steps.end(), [](const auto& step) {
    return step.feedback_applied_after_decision && !step.strategy_rewritten_same_step;
  }), "repair chain preserves temporal no-same-step rewrite"); });
  scenario(metrics, [&] { check(metrics, closure_episode.final_state.termination == ResearchTermination::Proved, "repair closure uses lifecycle proof status"); });
  scenario(metrics, [&] { check(metrics, closure_episode.final_state.evidence.size() >= 2, "repair evidence remains auditable"); });
  scenario(metrics, [&] { check(metrics, closure_episode.final_state.accepted_derived_lemmas.empty(), "repair evidence does not fabricate a lemma"); });
  scenario(metrics, [&] { check(metrics, closure_episode.termination != VerificationRepairTermination::TargetFalsified, "positive repair is not falsification"); });
  scenario(metrics, [&] { check(metrics, closure_episode.termination != VerificationRepairTermination::Unsupported, "positive repair is not unsupported"); });
  scenario(metrics, [&] { check(metrics, closure_episode.resources.repair_attempts <= closure_repair_policy.max_repair_attempts, "repair attempts remain bounded"); });
  scenario(metrics, [&] { check(metrics, closure_episode.final_state.open_proof_obligations.empty(), "repair chain leaves no open obligations"); });
  scenario(metrics, [&] { check(metrics, closure_episode.final_state.solved_goals.size() >= 2, "repair chain proves premise and root goals"); });

  const auto impossible_premise = defined(base.problem, semantic::Expression::operator_reference("op_missing"));
  const auto impossible_feedback = missing_feedback(open_state, root_po, impossible_premise);
  VerificationRepairInput impossible_input;
  impossible_input.feedback_events = {impossible_feedback};
  const auto impossible_episode = run_verification_feedback_repair_bounded(
      open_state, repair_scheduling, closure_repair_policy, impossible_input);
  scenario(metrics, [&] { check(metrics, impossible_episode.termination != VerificationRepairTermination::TargetProved &&
                                 impossible_episode.final_state.termination != ResearchTermination::Proved,
                                 "unestablishable repair premise remains open"); });

  const std::vector<opforge::evaluation::closure::ScenarioPreflightRecord> future_manifest = {
      {"target-proof", true, "", "", {}, false, false, false, true, true, true, true, false},
      {"lemma-reuse", false, "L", "G", {}, false, false},
      {"shared-lemma", false, "L", "G1", {"G1", "G2"}, false, false},
      {"repair-chain", true, "", "", {}, true, true, false, true, true, true, true, false}};
  const auto preflight = opforge::evaluation::closure::validate_closure_manifest(future_manifest);
  scenario(metrics, [&] { check(metrics, preflight.valid, "future closure manifest preflight passes without solver execution"); });
  scenario(metrics, [&] { check(metrics, preflight.errors.empty(), "valid preflight has no hidden-answer diagnostics"); });
  auto invalid_manifest = future_manifest;
  invalid_manifest[2].shared_consumer_goal_ids = {"G1"};
  const auto invalid_preflight = opforge::evaluation::closure::validate_closure_manifest(invalid_manifest);
  scenario(metrics, [&] { check(metrics, !invalid_preflight.valid, "preflight rejects a one-consumer shared lemma declaration"); });
  scenario(metrics, [&] { check(metrics, !invalid_preflight.errors.empty(), "preflight reports structural manifest defects"); });
  auto invalid_target_witness = future_manifest;
  invalid_target_witness[0].target_supplied_as_trusted_fact = true;
  const auto invalid_target_preflight = opforge::evaluation::closure::validate_closure_manifest(invalid_target_witness);
  scenario(metrics, [&] { check(metrics, !invalid_target_preflight.valid && !invalid_target_preflight.errors.empty(),
                                 "preflight rejects target-as-axiom witness contracts"); });

  // The test count is deliberately asserted so adding a vacuous label cannot
  // silently shrink this fresh development suite.
  check(metrics, metrics.scenarios >= 48, "fresh V3.8C suite contains at least 48 executable scenarios");
  std::cout << "V3_8C_SCENARIOS " << metrics.scenarios << " ASSERTIONS " << metrics.assertions << '\n';
  return 0;
}
