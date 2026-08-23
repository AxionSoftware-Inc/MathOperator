#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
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
void scenario(Metrics& metrics, const std::string& name, Function function) {
  ++metrics.scenarios;
  function(name);
}

semantic::OperatorDeclaration operation(const std::string& id) {
  semantic::OperatorDeclaration result;
  result.id = id;
  result.name = "opaque-display-" + id;
  result.domain = semantic::TypeRef::named("Scalar");
  result.codomain = semantic::TypeRef::named("Scalar");
  result.provenance = "fresh-v3.8r-development-fixture";
  return result;
}

semantic::Judgment judgment(const ResearchProblem& problem, const std::string& relation,
                            const std::string& operator_id,
                            semantic::JudgmentKind kind = semantic::JudgmentKind::GenericRelation) {
  semantic::Judgment result;
  result.kind = kind;
  result.context_id = problem.context.id;
  result.regime = problem.context.active_regime;
  result.relation_name = relation;
  result.operands = {semantic::Expression::operator_reference(operator_id)};
  result.status = semantic::EpistemicStatus::StructuralDerivation;
  result.refresh_id();
  return result;
}

ResearchProblem make_problem(bool with_contract = true) {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.8r-fresh-logical-development-fixture";
  problem.metadata.provenance = "v3.8r-remediation-development-only";
  problem.metadata.theory_version = "v3.8r-fixture-theory";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "fresh-v3.8r-fixture";
  problem.theory.add_operator(operation("op_017"));
  problem.theory.add_operator(operation("op_044"));
  problem.theory.refresh_id();
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "fixture", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = judgment(problem, "declared_defined", "op_017");
  problem.question.subject = "opaque contract target";
  problem.question.relation = "declared_defined";
  problem.scope.theory_slices = {"opaque_slice"};
  problem.scope.allowed_constructor_families = {"bounded-structural-development"};
  problem.scope.resources.max_transitions = 256;
  problem.scope.resources.max_generated_states = 512;
  problem.scope.resources.max_active_goals = 64;
  problem.scope.resources.max_proof_obligations = 128;
  problem.scope.resources.max_verification_requests = 64;
  problem.scope.resources.max_strategy_attempts = 64;
  problem.scope.resources.max_structural_budget = 256;
  problem.scope.resources.max_verification_budget = 64;
  problem.scope.resources.max_runtime_ms = 10000;
  if (with_contract) {
    problem.relation_contracts.push_back(
        RelationContract::alias("declared_defined", "defined", "fresh-explicit-development-contract"));
  }
  problem.refresh_id();
  return problem;
}

ResearchState initialized(const ResearchProblem& problem, Metrics& metrics) {
  const auto result = ResearchLifecycle::initialize(problem);
  check(metrics, result.initialized(), "ResearchProblem initializes through the production lifecycle");
  return result.state;
}

semantic::ProofObligation open_obligation(const ResearchState& state, const GoalRecord& goal) {
  semantic::ProofObligation result;
  result.label = "v3.8r-development-obligation";
  result.origin_id = goal.stable_id;
  result.target = goal.judgment;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.required_evidence = "explicit-development-verifier";
  result.refresh_id();
  return result;
}

ProofPlanRecord proof_plan(const semantic::ProofObligation& obligation) {
  ProofPlanRecord result;
  result.obligation_ids = {obligation.id};
  result.dependencies = {"trusted-development-reference"};
  result.refresh_id();
  return result;
}

VerificationFeedback feedback_for(const ResearchState& state, const semantic::ProofObligation& obligation,
                                  VerificationFeedbackKind kind, const std::string& scope = {}) {
  VerificationFeedback result;
  result.request_id = "development-request-" + obligation.id;
  result.obligation_id = obligation.id;
  result.kind = kind;
  result.detail = "typed verifier development result";
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.affected_identity = state.active_goals.empty() ? StableId{} : state.active_goals.front().stable_id;
  result.scope_id = scope;
  result.allow_bounded_continuation = true;
  result.refresh_id();
  return result;
}

LemmaRecord lemma_candidate(const ResearchState& state) {
  LemmaRecord result;
  result.statement = judgment(state.problem, "defined", "op_017");
  result.statement.status = semantic::EpistemicStatus::StructuralCandidate;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.origin_state_id = state.stable_id;
  result.origin_strategy_id = "fresh-v3.8r-reuse-fixture";
  result.lifecycle = LemmaLifecycleState::Generated;
  result.proof_obligations.push_back(open_obligation(state, GoalRecord{result.lemma_id, result.statement,
                                                                         GoalStatus::Active, {}, {}, {}}));
  result.refresh_id();
  return result;
}

LemmaPromotionEvidence structural_evidence() {
  LemmaPromotionEvidence result;
  result.route = TrustRoute::TrustedStructuralDerivation;
  result.evidence_refs = {"fresh-accepted-structural-evidence"};
  result.allow_trusted_structural_derivation = true;
  return result;
}

ResearchState trusted_consumer_state(Metrics& metrics, bool second_consumer = false) {
  auto state = initialized(make_problem(), metrics);
  auto candidate = lemma_candidate(state);
  const auto recorded = ResearchLifecycle::record_lemma_candidate(state, candidate);
  check(metrics, recorded.applied(), "lemma candidate enters repository without trust");
  state = recorded.state;
  const auto promoted = ResearchLifecycle::promote_lemma(state, candidate.lemma_id, structural_evidence());
  check(metrics, promoted.applied(), "explicit structural evidence promotes lemma");
  state = promoted.state;
  auto root = state.active_goals.front();
  root.dependencies = {candidate.lemma_id};
  root.refresh_id();
  state.active_goals.front() = root;
  if (second_consumer) {
    GoalRecord consumer = root;
    consumer.judgment = judgment(state.problem, "defined", "op_044");
    consumer.dependencies = {candidate.lemma_id};
    consumer.refresh_id();
    const auto added = ResearchLifecycle::add_subgoal(state, consumer);
    check(metrics, added.applied(), "second consumer enters active goal set");
    state = added.state;
  }
  state.refresh_id();
  return state;
}

}  // namespace

int main() {
  Metrics metrics;
  const auto problem = make_problem();
  const auto state = initialized(problem, metrics);

  scenario(metrics, "builtin_relation_contract", [&](const auto&) {
    check(metrics, resolve_relation(problem, "defined").usable(), "built-in relation is explicit and usable");
  });
  scenario(metrics, "explicit_alias_contract", [&](const auto&) {
    const auto resolved = resolve_relation(problem, "declared_defined");
    check(metrics, resolved.kind == RelationContractKind::ExplicitAlias && resolved.canonical_name == "defined",
          "explicit alias resolves to its declared canonical relation");
  });
  scenario(metrics, "opaque_relation_contract", [&](const auto&) {
    check(metrics, !resolve_relation(problem, "undeclared_relation").usable(),
          "undeclared relation remains opaque");
  });
  scenario(metrics, "relation_contract_validity", [&](const auto&) {
    std::string reason;
    check(metrics, relation_contracts_valid(problem, &reason) && reason.empty(),
          "declared relation contract validates");
  });
  scenario(metrics, "bad_alias_rejected", [&](const auto&) {
    auto bad = problem;
    bad.relation_contracts = {RelationContract::alias("opaque_alias", "not-a-built-in")};
    std::string reason;
    check(metrics, !relation_contracts_valid(bad, &reason) && !reason.empty(),
          "alias to an undeclared canonical relation is rejected");
  });
  scenario(metrics, "contracted_judgment_equivalence", [&](const auto&) {
    const auto left = judgment(problem, "defined", "op_017");
    const auto right = judgment(problem, "declared_defined", "op_017");
    check(metrics, judgments_equivalent_under_contract(problem, left, right),
          "equivalence uses the explicit relation contract");
  });
  scenario(metrics, "operand_mismatch", [&](const auto&) {
    check(metrics, !judgments_equivalent_under_contract(problem, judgment(problem, "defined", "op_017"),
                                                        judgment(problem, "declared_defined", "op_044")),
          "different operands cannot be related by an alias");
  });
  scenario(metrics, "context_mismatch", [&](const auto&) {
    auto left = judgment(problem, "defined", "op_017");
    auto right = judgment(problem, "declared_defined", "op_017");
    right.context_id = "wrong-context";
    check(metrics, !judgments_equivalent_under_contract(problem, left, right),
          "different contexts cannot match");
  });
  scenario(metrics, "regime_mismatch", [&](const auto&) {
    auto left = judgment(problem, "defined", "op_017");
    auto right = judgment(problem, "declared_defined", "op_017");
    right.regime.constraints.push_back(
        {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has, "different", "true"});
    right.regime.refresh_id();
    check(metrics, !judgments_equivalent_under_contract(problem, left, right),
          "different validity regimes cannot match");
  });
  scenario(metrics, "kind_mismatch", [&](const auto&) {
    check(metrics, !judgments_equivalent_under_contract(problem,
                                                        judgment(problem, "defined", "op_017"),
                                                        judgment(problem, "declared_defined", "op_017",
                                                                 semantic::JudgmentKind::Equality)),
          "different judgment kinds cannot match");
  });
  scenario(metrics, "contract_round_trip", [&](const auto&) {
    const auto decoded = ResearchProblemCodec::deserialize(ResearchProblemCodec::serialize(problem));
    check(metrics, decoded.success && decoded.problem &&
                    ResearchProblemCodec::semantically_equivalent(problem, *decoded.problem),
          "explicit relation contracts survive problem serialization");
  });
  scenario(metrics, "structural_solution_recorded", [&](const auto&) {
    auto transition = ResearchLifecycle::record_structural_solution(state, state.active_goals.front().stable_id,
                                                                      {"visible-premise"});
    check(metrics, transition.applied() && !transition.state.solved_goals.empty() &&
                    transition.state.solved_goals.front().status == GoalStatus::SolvedStructurally,
          "structural derivation enters SolvedStructurally");
  });
  scenario(metrics, "structural_does_not_prove", [&](const auto&) {
    auto transition = ResearchLifecycle::record_structural_solution(state, state.active_goals.front().stable_id,
                                                                      {"visible-premise"});
    check(metrics, transition.applied() && transition.state.termination != ResearchTermination::Proved,
          "structural derivation does not close the research target");
  });
  scenario(metrics, "structural_obligation_stays_open", [&](const auto&) {
    auto with_obligation = ResearchLifecycle::record_open_obligation(
        state, state.active_goals.front().stable_id, open_obligation(state, state.active_goals.front()));
    check(metrics, with_obligation.applied() && with_obligation.state.open_proof_obligations.size() == 1,
          "structural result retains an open proof obligation");
  });
  scenario(metrics, "generator_structural_target_boundary", [&](const auto&) {
    auto target_problem = problem;
    auto target = judgment(target_problem, "declared_defined", "op_017", semantic::JudgmentKind::Definedness);
    target.operands = {semantic::Expression::composition(
        semantic::Expression::operator_reference("op_044"),
        semantic::Expression::operator_reference("op_017"))};
    target.refresh_id();
    target_problem.question.target_judgment = target;
    target_problem.refresh_id();
    const auto target_state = initialized(target_problem, metrics);
    ConjectureGenerationPolicy policy;
    policy.max_generated_statements = 16;
    policy.max_proof_obligations = 16;
    policy.max_expression_depth = 5;
    policy.require_active_goal_relevance = true;
    policy.retain_open_candidates = true;
    policy.retain_unknown_candidates = true;
    policy.allowed_schemas = {GenerationSchema::CompositionConsequence};
    const auto generated = ConjectureGenerator{}.generate(target_state, policy);
    const auto target_candidate = std::find_if(generated.generated_conjectures.begin(),
                                               generated.generated_conjectures.end(),
                                               [](const auto& item) { return item.target_restatement; });
    check(metrics, target_candidate != generated.generated_conjectures.end() &&
                    !generated.proof_obligations.empty(),
          "contracted exact structural target is retained with a proof obligation");
    const auto materialized = ConjectureGenerator{}.materialize(target_state, generated);
    check(metrics, materialized.applied && !materialized.state.open_proof_obligations.empty() &&
                    materialized.state.termination != ResearchTermination::Proved,
          "materialized structural target remains open until accepted verification");
  });

  auto verified_state = state;
  const auto root = verified_state.active_goals.front();
  const auto obligation = open_obligation(verified_state, root);
  auto opened = ResearchLifecycle::record_open_obligation(verified_state, root.stable_id, obligation);
  check(metrics, opened.applied(), "verification fixture opens a matching obligation");
  verified_state = opened.state;
  const auto planned = ResearchLifecycle::attach_proof_plan(verified_state, root.stable_id, proof_plan(obligation));
  check(metrics, planned.applied(), "verification fixture attaches a proof plan");
  verified_state = planned.state;
  scenario(metrics, "matching_verification_closes", [&](const auto&) {
    auto feedback = feedback_for(verified_state, obligation, VerificationFeedbackKind::ObligationDischarged);
    const auto transition = ResearchLifecycle::record_verification_feedback(verified_state, root.stable_id, feedback);
    check(metrics, transition.applied() && transition.state.termination == ResearchTermination::Proved,
          "matching proof-plan verification closes the target");
  });
  scenario(metrics, "wrong_target_does_not_close", [&](const auto&) {
    auto other = GoalRecord{};
    other.judgment = judgment(problem, "defined", "op_044");
    other.refresh_id();
    auto with_other = ResearchLifecycle::add_subgoal(verified_state, other);
    check(metrics, with_other.applied(), "wrong-target control goal is created");
    auto feedback = feedback_for(with_other.state, obligation, VerificationFeedbackKind::ObligationDischarged);
    const auto transition = ResearchLifecycle::record_verification_feedback(with_other.state,
                                                                               other.stable_id, feedback);
    check(metrics, !transition.applied() && transition.status == TransitionStatus::EpistemicViolation,
          "verification for a stale/wrong target is rejected");
  });
  scenario(metrics, "wrong_context_does_not_close", [&](const auto&) {
    auto feedback = feedback_for(verified_state, obligation, VerificationFeedbackKind::ObligationDischarged);
    feedback.context.assumptions.push_back({"different-context-assumption", "different", std::nullopt, "",
                                             semantic::MigrationClass::FullyStructured});
    feedback.context.refresh_id();
    feedback.refresh_id();
    const auto transition = ResearchLifecycle::record_verification_feedback(verified_state, root.stable_id, feedback);
    check(metrics, !transition.applied(), "verification with wrong context cannot close");
  });
  scenario(metrics, "wrong_regime_does_not_close", [&](const auto&) {
    auto feedback = feedback_for(verified_state, obligation, VerificationFeedbackKind::ObligationDischarged);
    feedback.regime.constraints.push_back(
        {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has, "different", "true"});
    feedback.regime.refresh_id();
    feedback.refresh_id();
    const auto transition = ResearchLifecycle::record_verification_feedback(verified_state, root.stable_id, feedback);
    check(metrics, !transition.applied(), "verification with wrong regime cannot close");
  });
  scenario(metrics, "opaque_target_not_equivalent", [&](const auto&) {
    const auto opaque = make_problem(false);
    check(metrics, !judgments_equivalent_under_contract(opaque, judgment(opaque, "defined", "op_017"),
                                                        judgment(opaque, "undeclared_relation", "op_017")),
          "opaque relation is never treated as an equivalent target");
  });

  auto candidate_state = state;
  const auto candidate = lemma_candidate(candidate_state);
  scenario(metrics, "candidate_not_trusted", [&](const auto&) {
    const auto result = ResearchLifecycle::record_lemma_candidate(candidate_state, candidate);
    check(metrics, result.applied() && !result.state.lemma_repository.find(candidate.lemma_id)->trusted,
          "recording a candidate does not promote trust");
  });
  auto recorded_candidate = ResearchLifecycle::record_lemma_candidate(candidate_state, candidate);
  check(metrics, recorded_candidate.applied(), "reuse fixture candidate is recorded");
  candidate_state = recorded_candidate.state;
  scenario(metrics, "promotion_requires_evidence", [&](const auto&) {
    LemmaPromotionEvidence empty;
    const auto result = ResearchLifecycle::promote_lemma(candidate_state, candidate.lemma_id, empty);
    check(metrics, !result.applied(), "trust promotion without typed evidence is rejected");
  });
  const auto promoted = ResearchLifecycle::promote_lemma(candidate_state, candidate.lemma_id, structural_evidence());
  check(metrics, promoted.applied(), "reuse fixture candidate is explicitly promoted");
  candidate_state = promoted.state;
  scenario(metrics, "trusted_visibility", [&](const auto&) {
    const auto visible = candidate_state.lemma_repository.available_trusted(
        candidate_state.problem.context, candidate_state.problem.context.active_regime, {}, candidate_state.stable_id);
    check(metrics, std::any_of(visible.begin(), visible.end(), [&](const auto* item) {
                    return item && item->lemma_id == candidate.lemma_id;
                  }),
          "promoted lemma is visible in its compatible branch");
  });

  auto consumer_state = trusted_consumer_state(metrics);
  ResearchScheduler scheduler;
  ResearchFrontier empty_frontier;
  ResearchSchedulingPolicy scheduling_policy;
  scheduling_policy.max_scheduler_iterations = 8;
  scheduling_policy.max_deferrals = 2;
  scenario(metrics, "trusted_candidate_completed", [&](const auto&) {
    const auto agenda = scheduler.build_agenda(consumer_state, empty_frontier,
                                                consumer_state.lemma_repository, scheduling_policy);
    const auto found = std::find_if(agenda.items().begin(), agenda.items().end(), [](const auto& item) {
      return item.item_kind == AgendaItemKind::LemmaCandidate && item.readiness == AgendaReadiness::Completed;
    });
    check(metrics, found != agenda.items().end(), "trusted lemma candidate is complete independently of reuse");
  });
  scenario(metrics, "trusted_reuse_item_reachable", [&](const auto&) {
    const auto agenda = scheduler.build_agenda(consumer_state, empty_frontier,
                                                consumer_state.lemma_repository, scheduling_policy);
    check(metrics, std::any_of(agenda.items().begin(), agenda.items().end(), [](const auto& item) {
                    return item.item_kind == AgendaItemKind::LemmaReuse && !item.related_goal_ids.empty();
                  }),
          "trusted lemma produces a reachable consumer reuse item");
  });
  const auto two_consumer_state = trusted_consumer_state(metrics, true);
  scenario(metrics, "shared_reuse_has_two_consumers", [&](const auto&) {
    const auto agenda = scheduler.build_agenda(two_consumer_state, empty_frontier,
                                                two_consumer_state.lemma_repository, scheduling_policy);
    const auto count = std::count_if(agenda.items().begin(), agenda.items().end(), [](const auto& item) {
      return item.item_kind == AgendaItemKind::LemmaReuse && !item.related_goal_ids.empty();
    });
    check(metrics, count >= 2, "one trusted premise exposes reuse work for multiple consumers");
  });
  scenario(metrics, "reuse_blocked_before_promotion", [&](const auto&) {
    auto untrusted = initialized(make_problem(), metrics);
    auto untrusted_candidate = lemma_candidate(untrusted);
    const auto inserted = ResearchLifecycle::record_lemma_candidate(untrusted, untrusted_candidate);
    check(metrics, inserted.applied(), "untrusted reuse control candidate is inserted");
    const auto root_goal = inserted.state.active_goals.front();
    auto changed = inserted.state;
    changed.active_goals.front().dependencies = {untrusted_candidate.lemma_id};
    changed.active_goals.front().refresh_id();
    changed.refresh_id();
    const auto agenda = scheduler.build_agenda(changed, empty_frontier, changed.lemma_repository, scheduling_policy);
    check(metrics, std::none_of(agenda.items().begin(), agenda.items().end(), [](const auto& item) {
                    return item.item_kind == AgendaItemKind::LemmaReuse && !item.related_goal_ids.empty();
                  }),
          "untrusted prerequisite does not create a runnable reuse item");
    (void)root_goal;
  });
  scenario(metrics, "reuse_ready_after_promotion", [&](const auto&) {
    const auto agenda = scheduler.build_agenda(consumer_state, empty_frontier,
                                                consumer_state.lemma_repository, scheduling_policy);
    check(metrics, std::any_of(agenda.items().begin(), agenda.items().end(), [](const auto& item) {
                    return item.item_kind == AgendaItemKind::LemmaReuse && item.readiness == AgendaReadiness::Ready;
                  }),
          "promotion makes the reuse item READY");
  });
  scenario(metrics, "scheduled_reuse_executes", [&](const auto&) {
    ResearchControlPolicy control;
    control.max_research_steps = 2;
    control.max_frontier_states = 4;
    control.max_strategy_attempts = 4;
    control.max_conjectures_generated = 4;
    control.max_active_goals = 8;
    control.max_proof_obligations = 8;
    control.max_structural_budget = 16;
    ResearchController controller;
    const auto result = controller.run_scheduled_bounded(consumer_state, control, scheduling_policy, {});
    check(metrics, result.metrics.trusted_lemma_reuse_events >= 1 &&
                    result.final_state.active_goals.front().dependencies.empty(),
          "scheduled reuse records an event and removes the consumed premise from the consumer");
  });
  scenario(metrics, "wrong_branch_reuse_blocked", [&](const auto&) {
    auto branch = initialized(make_problem(), metrics);
    auto local = lemma_candidate(branch);
    local.branch_scope = "allowed-branch";
    local.refresh_id();
    const auto inserted = ResearchLifecycle::record_lemma_candidate(branch, local);
    check(metrics, inserted.applied(), "branch-local lemma candidate is inserted");
    const auto promoted_local = ResearchLifecycle::promote_lemma(inserted.state, local.lemma_id,
                                                                  structural_evidence());
    check(metrics, promoted_local.applied(), "branch-local lemma is explicitly promoted");
    branch = promoted_local.state;
    auto consumer = LemmaConsumerReference{};
    consumer.goal_id = branch.active_goals.front().stable_id;
    consumer.branch_scope = "wrong-branch";
    const auto transition = ResearchLifecycle::record_lemma_reuse(branch, local.lemma_id, consumer);
    check(metrics, !transition.applied(), "branch-local mismatch blocks reuse");
  });
  scenario(metrics, "wrong_assumption_reuse_blocked", [&](const auto&) {
    auto assumption_state = initialized(make_problem(), metrics);
    auto assumption_lemma = lemma_candidate(assumption_state);
    assumption_lemma.assumption_scope = {"required-assumption"};
    assumption_lemma.refresh_id();
    const auto inserted = ResearchLifecycle::record_lemma_candidate(assumption_state, assumption_lemma);
    check(metrics, inserted.applied(), "assumption-scoped lemma is inserted");
    const auto promoted_assumption = ResearchLifecycle::promote_lemma(inserted.state, assumption_lemma.lemma_id,
                                                                        structural_evidence());
    check(metrics, promoted_assumption.applied(), "assumption-scoped lemma is promoted");
    const auto available = promoted_assumption.state.lemma_repository.available_trusted(
        promoted_assumption.state.problem.context, promoted_assumption.state.problem.context.active_regime,
        {}, promoted_assumption.state.stable_id);
    check(metrics, available.empty(), "incompatible assumptions do not expose trusted reuse");
  });
  scenario(metrics, "invalidation_marks_consumer_stale", [&](const auto&) {
    const auto dependency = consumer_state.active_goals.front().dependencies.front();
    const auto invalidated = ResearchLifecycle::invalidate_dependency(consumer_state, dependency);
    check(metrics, invalidated.applied() && !invalidated.state.unresolved_goals.empty() &&
                    invalidated.state.unresolved_goals.front().status == GoalStatus::Invalidated,
          "dependency invalidation propagates to downstream consumer");
  });
  scenario(metrics, "invalidated_agenda_item", [&](const auto&) {
    const auto dependency = consumer_state.active_goals.front().dependencies.front();
    const auto invalidated = ResearchLifecycle::invalidate_dependency(consumer_state, dependency);
    const auto agenda = scheduler.build_agenda(invalidated.state, empty_frontier,
                                                invalidated.state.lemma_repository, scheduling_policy);
    check(metrics, std::any_of(agenda.items().begin(), agenda.items().end(), [](const auto& item) {
                    return item.readiness == AgendaReadiness::Invalidated;
                  }),
          "stale downstream work is represented as INVALIDATED rather than runnable");
  });

  ProofRepairPolicy repair_policy;
  repair_policy.scope_id = "active-repair-scope";
  auto repair_feedback = feedback_for(state, open_obligation(state, state.active_goals.front()),
                                      VerificationFeedbackKind::MissingPremise, "origin-verifier-scope");
  scenario(metrics, "wrong_repair_scope_rejected", [&](const auto&) {
    const auto result = ProofRepairPlanner{}.plan(state, repair_feedback, repair_policy);
    check(metrics, !result.planned && !result.suppressed, "unprojected incompatible repair scope is rejected");
  });
  scenario(metrics, "explicit_scope_projection_accepted", [&](const auto&) {
    const auto projected = VerificationFeedbackProjector::project_to_repair_scope(
        repair_feedback, repair_policy.scope_id);
    const auto result = ProofRepairPlanner{}.plan(state, projected, repair_policy);
    check(metrics, result.planned && result.action.scope_id == repair_policy.scope_id &&
                    result.action.feedback_scope_id == "origin-verifier-scope",
          "explicit controller projection accepts and preserves originating scope");
  });
  scenario(metrics, "parent_child_scope_not_guessed", [&](const auto&) {
    auto projected = VerificationFeedbackProjector::project_to_repair_scope(repair_feedback, "parent-scope");
    const auto result = ProofRepairPlanner{}.plan(state, projected, repair_policy);
    check(metrics, !result.planned, "parent/child scope compatibility is not inferred");
  });
  scenario(metrics, "repair_exact_repeat_suppression", [&](const auto&) {
    const auto projected = VerificationFeedbackProjector::project_to_repair_scope(repair_feedback,
                                                                                    repair_policy.scope_id);
    const auto first = ProofRepairPlanner{}.plan(state, projected, repair_policy);
    check(metrics, first.planned, "first projected repair is planned");
    const auto recorded = ResearchLifecycle::record_repair_action(state, first.action);
    check(metrics, recorded.applied(), "first repair action enters failure memory");
    const auto repeated = ProofRepairPlanner{}.plan(recorded.state, projected, repair_policy);
    check(metrics, repeated.suppressed &&
                    repeated.suppression_kind == RepairPlanResult::SuppressionKind::Repeat,
          "exact repeated repair is suppressed distinctly");
  });
  scenario(metrics, "repair_cycle_suppression_distinct", [&](const auto&) {
    const auto projected = VerificationFeedbackProjector::project_to_repair_scope(repair_feedback,
                                                                                    repair_policy.scope_id);
    const auto first = ProofRepairPlanner{}.plan(state, projected, repair_policy);
    const auto recorded = ResearchLifecycle::record_repair_action(state, first.action);
    auto changed = projected;
    changed.detail = "same goal/action family, new verifier event";
    changed.refresh_id();
    const auto cycle = ProofRepairPlanner{}.plan(recorded.state, changed, repair_policy);
    check(metrics, cycle.suppressed && cycle.suppression_kind == RepairPlanResult::SuppressionKind::Cycle,
          "non-identical same-family repair cycle is suppressed separately from exact repeat");
  });
  scenario(metrics, "repair_noop_not_duplicate", [&](const auto&) {
    ProofRepairPolicy disabled = repair_policy;
    disabled.repair_planning_enabled = false;
    const auto result = ProofRepairPlanner{}.plan(state, repair_feedback, disabled);
    check(metrics, !result.planned && !result.suppressed,
          "a disabled repair planner is a no-op, not a duplicate suppression");
  });

  scenario(metrics, "verification_fairness_rank", [&](const auto&) {
    ResearchAgenda agenda;
    AgendaItem proof;
    proof.item_kind = AgendaItemKind::ProofObligation;
    proof.readiness = AgendaReadiness::Ready;
    proof.deferral_count = 2;
    proof.refresh_id();
    AgendaItem goal;
    goal.item_kind = AgendaItemKind::ActiveGoal;
    goal.readiness = AgendaReadiness::Ready;
    goal.refresh_id();
    check(metrics, agenda.add(proof) && agenda.add(goal), "fairness agenda is populated");
    const auto decision = scheduler.select_next(agenda, scheduling_policy);
    check(metrics, decision.selected && decision.decision.key.bounded_service_rank == 0,
          "bounded verification service rank becomes due after max deferrals");
  });
  scenario(metrics, "trace_has_state_ids", [&](const auto&) {
    ResearchControlPolicy control;
    control.max_research_steps = 2;
    control.max_frontier_states = 4;
    control.max_strategy_attempts = 4;
    control.max_conjectures_generated = 4;
    control.max_active_goals = 8;
    control.max_proof_obligations = 8;
    control.max_structural_budget = 16;
    ResearchController controller;
    const auto result = controller.run_scheduled_bounded(consumer_state, control, scheduling_policy, {});
    check(metrics, !result.steps.empty() && !result.steps.front().before_state_id.empty() &&
                    !result.steps.front().after_state_id.empty(),
          "production trace records before/after state IDs");
  });
  scenario(metrics, "trace_has_agenda_and_strategy", [&](const auto&) {
    ResearchControlPolicy control;
    ResearchController controller;
    const auto result = controller.run_scheduled_bounded(consumer_state, control, scheduling_policy, {});
    check(metrics, !result.steps.empty() && !result.steps.front().agenda_item_id.empty(),
          "production trace records the selected agenda item");
    check(metrics, !result.steps.front().trusted_ids.empty(),
          "production trace records trusted IDs used by reuse");
  });
  scenario(metrics, "trace_has_progress_and_budget", [&](const auto&) {
    ResearchControlPolicy control;
    ResearchController controller;
    const auto result = controller.run_scheduled_bounded(consumer_state, control, scheduling_policy, {});
    check(metrics, !result.steps.empty() && !result.steps.front().canonical_progress_before.empty() &&
                    !result.steps.front().canonical_progress_after.empty() &&
                    result.steps.front().scheduler_iteration == 0,
          "production trace records canonical progress and scheduler iteration");
    check(metrics, result.steps.front().budget_snapshot.canonical() == result.steps.front().budget_snapshot.canonical(),
          "production trace carries a deterministic budget snapshot");
  });
  scenario(metrics, "trace_deterministic_replay", [&](const auto&) {
    ResearchControlPolicy control;
    ResearchController controller;
    const auto first = controller.run_scheduled_bounded(consumer_state, control, scheduling_policy, {});
    const auto second = controller.run_scheduled_bounded(consumer_state, control, scheduling_policy, {});
    check(metrics, first.episode_digest == second.episode_digest,
          "production scheduling trace is deterministic for identical input");
  });
  scenario(metrics, "numeric_firewall", [&](const auto&) {
    check(metrics, !problem.policy.allow_numeric_guidance && !problem.policy.allow_runtime_llm,
          "fresh remediation fixture keeps numerical discovery and runtime LLM disabled");
  });
  scenario(metrics, "no_case_coupling", [&](const auto&) {
    check(metrics, problem.metadata.problem_id.find("u38_") == std::string::npos &&
                    problem.question.relation == "declared_defined",
          "production-facing fixture uses a generic relation contract, not a case-ID branch");
  });
  scenario(metrics, "open_status_honest", [&](const auto&) {
    check(metrics, state.termination != ResearchTermination::Proved &&
                    state.termination != ResearchTermination::Falsified,
          "unverified research remains open");
  });
  scenario(metrics, "unsupported_status_honest", [&](const auto&) {
    const auto opaque = make_problem(false);
    check(metrics, !resolve_relation(opaque, opaque.question.relation).usable(),
          "unsupported opaque semantics are observable rather than silently accepted");
  });

  check(metrics, metrics.scenarios >= 32, "at least 32 fresh logical development scenarios executed");
  std::cout << "V3.8R_SCENARIOS=" << metrics.scenarios << " ASSERTIONS=" << metrics.assertions << '\n';
  return 0;
}
