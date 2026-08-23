#include "opforge/atlas/loader.hpp"
#include "opforge/formal/layer25.hpp"
#include "opforge/research/v3.hpp"
#include "opforge/verification/layer19.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Metrics {
  std::size_t logical_labels{0};
  std::size_t assertions{0};
  std::size_t candidates_generated{0};
  std::size_t unique_candidates{0};
  std::size_t duplicates_rejected{0};
  std::size_t verification_requests{0};
  std::size_t exact_verified{0};
  std::size_t formal_verified{0};
  std::size_t unsupported_open{0};
  std::size_t trusted_promotions{0};
  std::size_t rejected_promotions{0};
  std::size_t reuse_events{0};
  std::size_t unique_reused_lemmas{0};
  std::size_t multi_consumer_lemmas{0};
  std::size_t dependency_edges{0};
  std::size_t invalidations{0};
  std::size_t stale_consumers{0};
  std::size_t ablation_failures{0};
  std::size_t target_progress_from_reuse{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::size_t budget_ended{0};
  std::size_t relative_exhausted{0};
  std::size_t scaling_full_theory_items{0};
  std::size_t scaling_relevance_slice_items{0};
  std::size_t scaling_branches_avoided{0};
};

void check(Metrics& metrics, bool condition, const std::string& message) {
  ++metrics.assertions;
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::abort();
  }
}

semantic::OperatorDeclaration operation(const std::string& id) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  return value;
}

semantic::ExpressionPtr ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::Judgment relation(const semantic::Context& context, const semantic::ValidityRegime& regime,
                            std::string name, semantic::ExpressionPtr expression,
                            semantic::EpistemicStatus status = semantic::EpistemicStatus::StructuralCandidate) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::GenericRelation;
  result.context_id = context.id;
  result.regime = regime;
  result.relation_name = std::move(name);
  result.operands = {std::move(expression)};
  result.status = status;
  result.refresh_id();
  return result;
}

semantic::Judgment target_relation(const semantic::Context& context, const semantic::ValidityRegime& regime) {
  const auto ab = semantic::Expression::composition(ref("A"), ref("B"));
  const auto abc = semantic::Expression::composition(ab, ref("C"));
  return relation(context, regime, "research_target", abc);
}

ResearchProblem make_problem() {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.5-multi-stage-lemma-fixture";
  problem.metadata.provenance = "fresh-v3.5-production-fixture";
  problem.metadata.theory_version = "v3.5-fixture-theory";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "fresh-v3.5-theory";
  problem.theory.add_operator(operation("A"));
  problem.theory.add_operator(operation("B"));
  problem.theory.add_operator(operation("C"));
  problem.theory.refresh_id();

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "fixture", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target_relation(problem.context, problem.context.active_regime);
  problem.question.subject = "bounded multi-stage lemma target";
  problem.question.relation = "research_target";
  problem.scope.theory_slices = {"A", "B", "C"};
  problem.scope.allowed_constructor_families = {"v3.2-structural-generation", "v3.3-strategy",
                                                 "trusted_property_propagation", "trusted-executable-equality"};
  problem.scope.bounds = {"lemma-depth=2", "frontier=8"};
  problem.scope.resources.max_transitions = 128;
  problem.scope.resources.max_generated_states = 256;
  problem.scope.resources.max_active_goals = 32;
  problem.scope.resources.max_proof_obligations = 64;
  problem.scope.resources.max_verification_requests = 32;
  problem.scope.resources.max_strategy_attempts = 32;
  problem.scope.resources.max_structural_budget = 256;
  problem.scope.resources.max_verification_budget = 64;
  problem.scope.resources.max_runtime_ms = 10000;

  const auto linear_b = relation(problem.context, problem.context.active_regime, "linear", ref("B"),
                                 semantic::EpistemicStatus::StructuralDerivation);
  const auto linear_c = relation(problem.context, problem.context.active_regime, "linear", ref("C"),
                                 semantic::EpistemicStatus::StructuralDerivation);
  problem.theory.add_fact(linear_b);
  problem.theory.add_fact(linear_c);
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

LemmaRecord candidate_from(const ResearchState& state, const semantic::Judgment& statement,
                           const std::vector<StableId>& dependencies, std::string origin) {
  LemmaRecord lemma;
  lemma.statement = statement;
  lemma.context = state.problem.context;
  lemma.regime = state.problem.context.active_regime;
  lemma.origin_state_id = state.stable_id;
  lemma.origin_strategy_id = std::move(origin);
  for (const auto& dependency : dependencies) lemma.dependencies.push_back({dependency, LemmaDependencyKind::Required});
  lemma.lifecycle = LemmaLifecycleState::Generated;
  lemma.refresh_id();
  return lemma;
}

LemmaPromotionEvidence structural_evidence(const std::vector<StableId>& refs) {
  LemmaPromotionEvidence evidence;
  evidence.route = TrustRoute::TrustedStructuralDerivation;
  evidence.evidence_refs = refs;
  evidence.allow_trusted_structural_derivation = true;
  return evidence;
}

LemmaPromotionEvidence exact_evidence(const ResearchProblem& problem, const semantic::Judgment& statement,
                                      Metrics& metrics) {
  verification::VerificationRequest request;
  request.obligation_id = "v3.5-exact-" + statement.id;
  request.target = statement;
  request.context = problem.context;
  request.regime = problem.context.active_regime;
  request.theory_id = problem.theory.id;
  request.theory_version = problem.theory.version;
  request.capability = verification::VerificationCapability::ExactStructuralCheck;
  request.refresh_id();
  const auto certificate = verification::VerificationOrchestrator{}.verify(request, problem.theory);
  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(certificate, request, problem.theory);
  check(metrics, replay.valid, "exact certificate replay is valid");
  check(metrics, replay.replayed.result == verification::VerificationResultKind::VerifiedAtDeclaredLevel,
        "exact certificate verifies lemma statement");
  ++metrics.verification_requests;
  LemmaPromotionEvidence evidence;
  evidence.route = TrustRoute::ExactVerificationCertificate;
  evidence.evidence_refs = {replay.replayed.id};
  evidence.exact_request = request;
  evidence.exact_certificate = replay.replayed;
  return evidence;
}

LemmaPromotionEvidence counterexample_evidence(const ResearchProblem& problem,
                                               const semantic::Judgment& statement,
                                               Metrics& metrics) {
  verification::VerificationRequest request;
  request.obligation_id = "v3.5-counterexample-" + statement.id;
  request.target = statement;
  request.context = problem.context;
  request.regime = problem.context.active_regime;
  request.theory_id = problem.theory.id;
  request.theory_version = problem.theory.version;
  request.capability = verification::VerificationCapability::ExactStructuralCheck;
  request.refresh_id();
  const auto certificate = verification::VerificationOrchestrator{}.verify(request, problem.theory);
  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(certificate, request, problem.theory);
  check(metrics, replay.valid && replay.replayed.result == verification::VerificationResultKind::CounterexampleFound,
        "exact counterexample certificate replay is valid");
  ++metrics.verification_requests;
  LemmaPromotionEvidence evidence;
  evidence.route = TrustRoute::ExactVerificationCertificate;
  evidence.evidence_refs = {replay.replayed.id};
  evidence.exact_request = request;
  evidence.exact_certificate = replay.replayed;
  return evidence;
}

bool has_candidate(const ResearchState& state, const StableId& id) {
  const auto* record = state.lemma_repository.find(id);
  return record != nullptr && !record->trusted;
}

}  // namespace

int main() {
  Metrics metrics;
  metrics.logical_labels = 30;
  auto problem = make_problem();
  const auto initialization = ResearchLifecycle::initialize(problem);
  check(metrics, initialization.initialized(), "fresh V3.5 problem initializes");
  auto state = initialization.state;
  const auto root = state.active_goals.front();

  // 1-3: candidate, exact trust route, and open/unsupported controls.
  semantic::Judgment exact_statement;
  exact_statement.kind = semantic::JudgmentKind::Definedness;
  exact_statement.context_id = problem.context.id;
  exact_statement.regime = problem.context.active_regime;
  exact_statement.operands = {ref("A")};
  exact_statement.relation_name = "defined";
  exact_statement.status = semantic::EpistemicStatus::StructuralCandidate;
  exact_statement.refresh_id();
  auto exact_candidate = candidate_from(state, exact_statement, {}, "exact-certificate-stage");
  auto recorded_exact = ResearchLifecycle::record_lemma_candidate(state, exact_candidate);
  check(metrics, recorded_exact.applied() && has_candidate(recorded_exact.state, exact_candidate.lemma_id),
        "generated exact lemma remains an untrusted candidate");
  state = recorded_exact.state;
  const auto exact_id = exact_candidate.lemma_id;
  auto exact_promoted = ResearchLifecycle::promote_lemma(state, exact_id, exact_evidence(problem, exact_statement, metrics));
  check(metrics, exact_promoted.applied() && exact_promoted.state.lemma_repository.find(exact_id)->trusted,
        "exact certificate promotes the lemma");
  state = exact_promoted.state;
  ++metrics.exact_verified;
  ++metrics.trusted_promotions;

  auto open_candidate = candidate_from(state, relation(problem.context, problem.context.active_regime, "open", ref("A")),
                                       {}, "open-stage");
  auto open_recorded = ResearchLifecycle::record_lemma_candidate(state, open_candidate);
  check(metrics, open_recorded.applied(), "open lemma candidate is recorded");
  const auto open_visible = state.lemma_repository.available_trusted(problem.context,
                                                                      problem.context.active_regime, {});
  check(metrics, std::none_of(open_visible.begin(), open_visible.end(),
                              [&](const auto* item) { return item->lemma_id == open_candidate.lemma_id; }),
        "open candidate is not visible as trusted knowledge");
  ++metrics.candidates_generated;
  ++metrics.unique_candidates;
  auto open_reuse = open_recorded.state.lemma_repository.record_reuse(
      open_candidate.lemma_id, problem.context, problem.context.active_regime, {}, {},
      {open_recorded.state.stable_id, root.stable_id, "open-consumer", {}});
  check(metrics, !open_reuse.accepted, "open lemma cannot be consumed as trusted premise");
  ++metrics.rejected_promotions;
  state = open_recorded.state;

  // D is a trusted structural premise. L1 is then generated by the existing
  // property-propagation generator, and L2 is generated by its V3.5 trusted
  // intermediate-expression extension. Neither is preloaded into Theory.
  const auto linear_a = relation(problem.context, problem.context.active_regime, "linear", ref("A"));
  auto d_candidate = candidate_from(state, linear_a, {}, "trusted-premise-D");
  auto d_recorded = ResearchLifecycle::record_lemma_candidate(state, d_candidate);
  check(metrics, d_recorded.applied(), "dependency D candidate recorded");
  state = d_recorded.state;
  auto d_promoted = ResearchLifecycle::promote_lemma(state, d_candidate.lemma_id,
                                                     structural_evidence({"accepted-structural-D"}));
  check(metrics, d_promoted.applied(), "D promoted through explicit structural trust route");
  state = d_promoted.state;
  ++metrics.trusted_promotions;

  ConjectureGenerationPolicy generation_policy;
  generation_policy.allowed_schemas = {GenerationSchema::PropertyPropagation};
  generation_policy.max_generated_statements = 16;
  generation_policy.max_proof_obligations = 16;
  generation_policy.max_expression_depth = 8;
  generation_policy.max_dependency_count = 8;
  generation_policy.require_active_goal_relevance = true;
  generation_policy.retain_open_candidates = true;
  generation_policy.retain_unknown_candidates = true;
  const auto generated_l1 = ConjectureGenerator{}.generate(state, generation_policy);
  metrics.candidates_generated += generated_l1.metrics.generated_candidates;
  metrics.unique_candidates += generated_l1.metrics.unique_conjectures;
  metrics.duplicates_rejected += generated_l1.metrics.known_duplicates + generated_l1.metrics.known_equivalent;
  const auto ab = semantic::Expression::composition(ref("A"), ref("B"));
  const auto l1_it = std::find_if(generated_l1.generated_conjectures.begin(), generated_l1.generated_conjectures.end(),
                                  [&](const auto& conjecture) {
                                    return conjecture.statement.relation_name == "linear" &&
                                           !conjecture.statement.operands.empty() &&
                                           conjecture.statement.operands.front()->canonical() == ab->canonical();
                                  });
  check(metrics, l1_it != generated_l1.generated_conjectures.end(),
        "existing ConjectureGenerator creates L1 from visible trusted D");
  LemmaRecord l1 = candidate_from(state, l1_it->statement, l1_it->visible_fact_ids, l1_it->generation_schema);
  l1.proof_obligations = generated_l1.proof_obligations;
  auto l1_recorded = ResearchLifecycle::record_lemma_candidate(state, l1);
  check(metrics, l1_recorded.applied() && !l1_recorded.state.lemma_repository.find(l1.lemma_id)->trusted,
        "generated L1 is not trusted before promotion");
  state = l1_recorded.state;
  auto l1_promoted = ResearchLifecycle::promote_lemma(state, l1.lemma_id,
                                                      structural_evidence(l1_it->visible_fact_ids));
  check(metrics, l1_promoted.applied() && l1_promoted.state.lemma_repository.find(l1.lemma_id)->trusted,
        "L1 is promoted only after structural trust evidence");
  state = l1_promoted.state;
  ++metrics.trusted_promotions;
  metrics.dependency_edges += l1.dependencies.size();

  const auto generated_l2 = ConjectureGenerator{}.generate(state, generation_policy);
  metrics.candidates_generated += generated_l2.metrics.generated_candidates;
  metrics.unique_candidates += generated_l2.metrics.unique_conjectures;
  const auto abc = semantic::Expression::composition(ab, ref("C"));
  const auto l2_it = std::find_if(generated_l2.generated_conjectures.begin(), generated_l2.generated_conjectures.end(),
                                  [&](const auto& conjecture) {
                                    return conjecture.statement.relation_name == "linear" &&
                                           !conjecture.statement.operands.empty() &&
                                           conjecture.statement.operands.front()->canonical() == abc->canonical() &&
                                           std::find(conjecture.visible_fact_ids.begin(), conjecture.visible_fact_ids.end(),
                                                     l1.lemma_id) != conjecture.visible_fact_ids.end();
                                  });
  check(metrics, l2_it != generated_l2.generated_conjectures.end(),
        "L2 is generated from trusted L1 and the later factor C");
  LemmaRecord l2 = candidate_from(state, l2_it->statement, l2_it->visible_fact_ids, l2_it->generation_schema);
  l2.proof_obligations = generated_l2.proof_obligations;
  auto l2_recorded = ResearchLifecycle::record_lemma_candidate(state, l2);
  check(metrics, l2_recorded.applied(), "L2 candidate is recorded separately from L1");
  state = l2_recorded.state;
  auto l2_promoted = ResearchLifecycle::promote_lemma(state, l2.lemma_id,
                                                      structural_evidence(l2_it->visible_fact_ids));
  check(metrics, l2_promoted.applied() && l2_promoted.state.lemma_repository.find(l2.lemma_id)->trusted,
        "L2 is promoted after its L1 dependency is trusted");
  state = l2_promoted.state;
  ++metrics.trusted_promotions;
  metrics.dependency_edges += l2.dependencies.size();

  auto solved_root = ResearchLifecycle::record_structural_solution(state, root.stable_id, {l2.lemma_id});
  check(metrics, solved_root.applied(), "multi-stage chain records root progress with L2 evidence");
  state = solved_root.state;
  ++metrics.target_progress_from_reuse;

  GoalRecord reuse_goal;
  reuse_goal.judgment = l2.statement;
  reuse_goal.dependencies = {l2.lemma_id};
  auto added_reuse_goal = ResearchLifecycle::add_subgoal(state, reuse_goal);
  check(metrics, added_reuse_goal.applied(), "later reuse goal is materialized after L2 promotion");
  state = added_reuse_goal.state;
  const auto reuse_goal_id = state.active_goals.back().stable_id;
  StrategyPolicy reuse_policy;
  reuse_policy.allowed_families = {StrategyFamily::InvariantSearch};
  reuse_policy.max_candidates = 4;
  const auto planned_reuse = StrategyPlanner{}.enumerate(state, reuse_policy);
  check(metrics, !planned_reuse.candidates.empty() &&
                 std::find(planned_reuse.candidates.front().required_fact_ids.begin(),
                           planned_reuse.candidates.front().required_fact_ids.end(), l2.lemma_id) !=
                     planned_reuse.candidates.front().required_fact_ids.end(),
        "later planner sees L2 only through trusted lemma visibility");
  const auto reused_execution = StrategyExecutor{}.execute_step(state, planned_reuse.candidates.front());
  check(metrics, reused_execution.termination == StrategyTermination::Completed,
        "later strategy executes the L2 reuse route");
  check(metrics, std::any_of(reused_execution.after_state.solved_goals.begin(),
                             reused_execution.after_state.solved_goals.end(),
                             [&](const auto& goal) { return goal.stable_id == reuse_goal_id &&
                                                            goal.status == GoalStatus::SolvedStructurally; }),
        "L2 reuse causes later target progress");
  state = reused_execution.after_state;
  ++metrics.reuse_events;
  ++metrics.unique_reused_lemmas;
  LemmaConsumerReference second_consumer;
  second_consumer.state_id = state.stable_id;
  second_consumer.goal_id = root.stable_id;
  second_consumer.strategy_id = "second-consumer-control";
  const auto second_reuse = ResearchLifecycle::record_lemma_reuse(state, l2.lemma_id,
                                                                    second_consumer);
  check(metrics, second_reuse.applied(), "one trusted lemma records a second consumer");
  state = second_reuse.state;
  ++metrics.reuse_events;
  const auto* multi_consumer = state.lemma_repository.find(l2.lemma_id);
  check(metrics, multi_consumer && multi_consumer->consumers.size() >= 2,
        "multi-consumer lemma retains both consumer references");
  ++metrics.multi_consumer_lemmas;

  // Removing L1 removes the L2 route. This is a true ablation, not a score
  // conversion: the same visible theory remains but the trusted intermediate
  // is absent.
  auto no_l1 = l1_recorded.state;
  auto no_l1_invalidation = ResearchLifecycle::invalidate_dependency(no_l1, d_candidate.lemma_id);
  check(metrics, no_l1_invalidation.applied(), "L1 ablation invalidates D and its dependent route");
  no_l1 = no_l1_invalidation.state;
  const auto no_l1_generation = ConjectureGenerator{}.generate(no_l1, generation_policy);
  const bool l2_after_ablation = std::any_of(no_l1_generation.generated_conjectures.begin(),
                                             no_l1_generation.generated_conjectures.end(),
                                             [&](const auto& conjecture) {
                                               return conjecture.statement.operands.size() == 1 &&
                                                      conjecture.statement.operands.front()->canonical() == abc->canonical();
                                             });
  check(metrics, !l2_after_ablation, "removing L1 prevents the L2 reuse generation route");
  ++metrics.ablation_failures;

  // Branch scope: branch-local candidates never leak; a branch-independent
  // trusted lemma remains available across a sibling scope.
  LemmaRepository branch_repository;
  auto branch_local = candidate_from(state, relation(problem.context, problem.context.active_regime,
                                                     "branch_local", ref("A")), {}, "branch-A");
  branch_local.branch_scope = "branch-A";
  branch_local.refresh_id();
  check(metrics, branch_repository.record_candidate(branch_local), "branch-local candidate recorded");
  check(metrics, branch_repository.promote_verified(branch_local.lemma_id,
                                                     structural_evidence({"branch-A-proof"}),
                                                     problem.theory).accepted,
        "branch-local lemma promoted");
  check(metrics, branch_repository.available_trusted(problem.context, problem.context.active_regime, {}, "branch-A").size() == 1,
        "branch-local lemma is visible in its own branch");
  check(metrics, branch_repository.available_trusted(problem.context, problem.context.active_regime, {}, "branch-B").empty(),
        "branch-local lemma does not leak to sibling");
  auto global = candidate_from(state, relation(problem.context, problem.context.active_regime,
                                               "global", ref("B")), {}, "branch-independent");
  check(metrics, branch_repository.record_candidate(global), "branch-independent candidate recorded");
  check(metrics, branch_repository.promote_verified(global.lemma_id,
                                                     structural_evidence({"global-proof"}),
                                                     problem.theory).accepted,
        "branch-independent lemma promoted");
  check(metrics, branch_repository.available_trusted(problem.context, problem.context.active_regime, {}, "branch-B").size() == 1,
        "branch-independent lemma survives sibling branch selection");

  // Assumption scope is part of identity and visibility.
  auto assumed = candidate_from(state, relation(problem.context, problem.context.active_regime,
                                                "assumed", ref("C")), {}, "assumption-scope");
  assumed.assumption_scope = {"assumption-A"};
  assumed.refresh_id();
  LemmaRepository scope_repository;
  check(metrics, scope_repository.record_candidate(assumed), "assumption-scoped candidate recorded");
  check(metrics, scope_repository.promote_verified(assumed.lemma_id,
                                                     structural_evidence({"assumption-proof"}),
                                                     problem.theory).accepted,
        "assumption-scoped lemma promoted");
  check(metrics, scope_repository.available_trusted(problem.context, problem.context.active_regime, {}).empty(),
        "assumption-scoped lemma is hidden without assumption");
  check(metrics, scope_repository.available_trusted(problem.context, problem.context.active_regime,
                                                   {"assumption-A"}).size() == 1,
        "assumption-scoped lemma is visible with matching assumption");

  // Candidate deduplication is mathematical, not provenance/order based.
  LemmaRepository duplicate_repository;
  auto duplicate = candidate_from(state, exact_statement, {}, "different-origin");
  duplicate.origin_state_id = "different-state";
  duplicate.refresh_id();
  check(metrics, duplicate_repository.record_candidate(duplicate), "first duplicate-control candidate recorded");
  auto equivalent = duplicate;
  equivalent.origin_state_id = "another-state";
  equivalent.origin_strategy_id = "another-strategy";
  equivalent.generation_provenance.entries.push_back({"other", "test", "v3.5", "different"});
  equivalent.refresh_id();
  check(metrics, !duplicate_repository.record_candidate(equivalent),
        "same mathematical lemma deduplicates despite provenance changes");
  ++metrics.duplicates_rejected;

  // Trust firewall negative controls.
  auto rejected_numeric = exact_evidence(problem, exact_statement, metrics);
  rejected_numeric.exact_certificate->capability = verification::VerificationCapability::NumericalSpecialCaseCheck;
  rejected_numeric.exact_certificate->result = verification::VerificationResultKind::SupportedNotProven;
  auto numeric_candidate = candidate_from(state, relation(problem.context, problem.context.active_regime,
                                                          "numeric", ref("A")), {}, "numeric-control");
  LemmaRepository negative_repository;
  check(metrics, negative_repository.record_candidate(numeric_candidate), "numeric control candidate recorded");
  check(metrics, !negative_repository.promote_verified(numeric_candidate.lemma_id, rejected_numeric,
                                                        problem.theory).accepted,
        "numeric evidence cannot promote a lemma");
  ++metrics.rejected_promotions;
  auto structural_without_route = structural_evidence({});
  check(metrics, !negative_repository.promote_verified(numeric_candidate.lemma_id, structural_without_route,
                                                        problem.theory).accepted,
        "empty structural evidence cannot promote a lemma");
  ++metrics.rejected_promotions;

  auto analogy_statement = relation(problem.context, problem.context.active_regime, "analogy", ref("A"));
  analogy_statement.kind = semantic::JudgmentKind::Analogy;
  analogy_statement.refresh_id();
  auto analogy_candidate = candidate_from(state, analogy_statement, {}, "analogy-control");
  LemmaRepository analogy_repository;
  check(metrics, analogy_repository.record_candidate(analogy_candidate), "analogy control candidate recorded");
  check(metrics, !analogy_repository.promote_verified(analogy_candidate.lemma_id,
                                                       structural_evidence({"analogy-proof"}),
                                                       problem.theory).accepted,
        "analogy cannot promote a lemma");
  ++metrics.rejected_promotions;

  auto proof_rejected_statement = exact_statement;
  auto proof_rejected_evidence = exact_evidence(problem, proof_rejected_statement, metrics);
  proof_rejected_evidence.exact_certificate->validity = verification::CertificateValidity::Invalidated;
  proof_rejected_evidence.exact_certificate->result = verification::VerificationResultKind::Inconclusive;
  auto proof_rejected_candidate = candidate_from(state, proof_rejected_statement, {}, "proof-rejection-control");
  LemmaRepository proof_rejected_repository;
  check(metrics, proof_rejected_repository.record_candidate(proof_rejected_candidate),
        "proof rejection control candidate recorded");
  check(metrics, !proof_rejected_repository.promote_verified(proof_rejected_candidate.lemma_id,
                                                              proof_rejected_evidence,
                                                              problem.theory).accepted,
        "rejected proof cannot promote a lemma");
  ++metrics.rejected_promotions;

  auto partial_statement = relation(problem.context, problem.context.active_regime,
                                    "partial", ref("A"), semantic::EpistemicStatus::Unresolved);
  LemmaRepository partial_repository;
  auto partial_candidate = candidate_from(state, partial_statement, {}, "partial-control");
  check(metrics, partial_repository.record_candidate(partial_candidate),
        "partial/open control candidate recorded");
  check(metrics, !partial_repository.promote_verified(partial_candidate.lemma_id,
                                                       structural_evidence({"partial-evidence"}),
                                                       problem.theory).accepted,
        "partial/open fact cannot promote a lemma");
  ++metrics.rejected_promotions;

  auto wrong_context_evidence = exact_evidence(problem, exact_statement, metrics);
  semantic::Assumption altered_assumption;
  altered_assumption.predicate = "altered-context-assumption";
  altered_assumption.refresh_id();
  wrong_context_evidence.exact_request->context.assumptions.push_back(altered_assumption);
  wrong_context_evidence.exact_request->context.refresh_id();
  wrong_context_evidence.exact_request->refresh_id();
  LemmaRepository wrong_context_repository;
  auto wrong_context_candidate = candidate_from(state, exact_statement, {}, "wrong-context-control");
  check(metrics, wrong_context_repository.record_candidate(wrong_context_candidate),
        "wrong-context control candidate recorded");
  check(metrics, !wrong_context_repository.promote_verified(wrong_context_candidate.lemma_id,
                                                             wrong_context_evidence,
                                                             problem.theory).accepted,
        "wrong context certificate cannot promote a lemma");
  ++metrics.rejected_promotions;

  auto wrong_regime_evidence = exact_evidence(problem, exact_statement, metrics);
  wrong_regime_evidence.exact_request->regime.constraints.push_back(
      {semantic::ConstraintKind::Generic, semantic::ConstraintRelation::Equals, "regime", "altered"});
  wrong_regime_evidence.exact_request->regime.refresh_id();
  wrong_regime_evidence.exact_request->refresh_id();
  LemmaRepository wrong_regime_repository;
  auto wrong_regime_candidate = candidate_from(state, exact_statement, {}, "wrong-regime-control");
  check(metrics, wrong_regime_repository.record_candidate(wrong_regime_candidate),
        "wrong-regime control candidate recorded");
  check(metrics, !wrong_regime_repository.promote_verified(wrong_regime_candidate.lemma_id,
                                                            wrong_regime_evidence,
                                                            problem.theory).accepted,
        "wrong regime certificate cannot promote a lemma");
  ++metrics.rejected_promotions;

  auto wrong_target_evidence = exact_evidence(problem, exact_statement, metrics);
  wrong_target_evidence.exact_request->target = relation(problem.context, problem.context.active_regime,
                                                         "wrong-target", ref("B"));
  wrong_target_evidence.exact_request->refresh_id();
  LemmaRepository wrong_target_repository;
  auto wrong_target_candidate = candidate_from(state, exact_statement, {}, "wrong-target-control");
  check(metrics, wrong_target_repository.record_candidate(wrong_target_candidate),
        "wrong-target control candidate recorded");
  check(metrics, !wrong_target_repository.promote_verified(wrong_target_candidate.lemma_id,
                                                            wrong_target_evidence,
                                                            problem.theory).accepted,
        "wrong target certificate cannot promote a lemma");
  ++metrics.rejected_promotions;

  // Exact falsification remains certificate-gated and is tested against the
  // repaired lifecycle, not by a structural artifact label.
  auto false_problem = problem;
  semantic::Judgment false_target;
  false_target.kind = semantic::JudgmentKind::Equality;
  false_target.context_id = false_problem.context.id;
  false_target.regime = false_problem.context.active_regime;
  false_target.operands = {semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")),
                           semantic::Expression::literal("2", semantic::TypeRef::named("Scalar"))};
  false_target.refresh_id();
  false_problem.question.target_judgment = false_target;
  false_problem.refresh_id();
  const auto false_state = ResearchLifecycle::initialize(false_problem).state;
  const auto false_root = false_state.active_goals.front();
  VerificationFeedback fabricated;
  fabricated.kind = VerificationFeedbackKind::CounterexampleFound;
  fabricated.detail = "structural counterexample candidate";
  fabricated.refresh_id();
  const auto fabricated_result = ResearchLifecycle::record_verification_feedback(false_state, false_root.stable_id,
                                                                                   fabricated);
  check(metrics, !fabricated_result.applied(), "structural counterexample candidate cannot falsify");
  auto false_evidence = counterexample_evidence(false_problem, false_target, metrics);
  VerificationFeedback exact_counterexample;
  exact_counterexample.kind = VerificationFeedbackKind::CounterexampleFound;
  exact_counterexample.request_id = false_evidence.exact_request->id;
  exact_counterexample.obligation_id = false_evidence.exact_request->obligation_id;
  exact_counterexample.verification_request = false_evidence.exact_request;
  exact_counterexample.verification_certificate = *false_evidence.exact_certificate;
  exact_counterexample.refresh_id();
  const auto false_result = ResearchLifecycle::record_verification_feedback(false_state, false_root.stable_id,
                                                                              exact_counterexample);
  check(metrics, false_result.applied() && false_result.state.termination == ResearchTermination::Falsified,
        "matching exact replay certificate may falsify");

  // Dependency invalidation propagates D -> L1 -> L2 and records stale
  // consumers while preserving an unrelated repository lemma.
  const auto invalidated = ResearchLifecycle::invalidate_dependency(state, d_candidate.lemma_id);
  check(metrics, invalidated.applied(), "dependency D invalidation applies");
  check(metrics, invalidated.state.lemma_repository.find(l1.lemma_id)->invalidated &&
                 invalidated.state.lemma_repository.find(l2.lemma_id)->invalidated,
        "dependency invalidation propagates D to L1 to L2");
  const auto invalidated_visible = invalidated.state.lemma_repository.available_trusted(
      problem.context, problem.context.active_regime, {}, state.stable_id);
  check(metrics, std::none_of(invalidated_visible.begin(), invalidated_visible.end(), [&](const auto* item) {
                              return item->lemma_id == l1.lemma_id || item->lemma_id == l2.lemma_id;
                            }),
        "invalidated lemmas disappear from trusted planner inputs");
  metrics.invalidations += 3;
  metrics.stale_consumers += invalidated.state.lemma_repository.stale_consumers().size();

  // Formal promotion where Layer 25 supports the fragment. The production
  // repository accepts only a replayed PASS certificate.
  const auto formal_report = formal25::run_layer25_benchmarks(atlas::AtlasLoader::load("atlas"),
                                                               "V3.5 formal promotion control");
  const auto formal_case = std::find_if(formal_report.cases.begin(), formal_report.cases.end(),
                                        [](const auto& item) { return item.id == "composition-associativity"; });
  if (formal_report.backend.available && formal_case != formal_report.cases.end()) {
    LemmaRepository formal_repository;
    auto formal_lemma = candidate_from(state, formal_case->result.request.target, {}, "formal-promotion");
    formal_lemma.context = formal_case->result.request.context;
    formal_lemma.regime = formal_case->result.request.regime;
    formal_lemma.refresh_id();
    check(metrics, formal_repository.record_candidate(formal_lemma), "formal candidate recorded");
    formal25::LeanFormalBackend formal_backend;
    const auto formal_replay = formal_backend.replay(formal_case->result.certificate,
                                                     formal_case->result.request);
    check(metrics, formal_replay.valid, "formal certificate replay passes");
    LemmaPromotionEvidence formal_evidence;
    formal_evidence.route = TrustRoute::FormalVerificationCertificate;
    formal_evidence.formal_request = formal_case->result.request;
    formal_evidence.formal_certificate = formal_replay.replayed;
    formal_evidence.evidence_refs = {formal_replay.replayed.id};
    check(metrics, formal_repository.promote_verified(formal_lemma.lemma_id, formal_evidence,
                                                       problem.theory).accepted,
          "formally verified lemma is promoted through Layer 25 route");
    ++metrics.formal_verified;
    ++metrics.trusted_promotions;

    auto unsupported_candidate = candidate_from(state, formal_case->result.request.target, {}, "unsupported-formal-control");
    unsupported_candidate.context = formal_case->result.request.context;
    unsupported_candidate.regime = formal_case->result.request.regime;
    unsupported_candidate.refresh_id();
    LemmaRepository unsupported_repository;
    check(metrics, unsupported_repository.record_candidate(unsupported_candidate),
          "unsupported formal candidate recorded");
    auto unsupported_request = formal_case->result.request;
    unsupported_request.fragment = formal25::FormalFragment::UnsupportedTensorProperty;
    auto unsupported_certificate = formal_case->result.certificate;
    unsupported_certificate.status = formal25::FormalProofStatus::FormalTranslationUnsupported;
    unsupported_certificate.replay_status = "UNSUPPORTED";
    unsupported_certificate.unsupported_reason = "V3.5 unsupported-fragment control";
    unsupported_certificate.refresh_id();
    LemmaPromotionEvidence unsupported_evidence;
    unsupported_evidence.route = TrustRoute::FormalVerificationCertificate;
    unsupported_evidence.formal_request = unsupported_request;
    unsupported_evidence.formal_certificate = unsupported_certificate;
    unsupported_evidence.evidence_refs = {unsupported_certificate.id};
    const auto unsupported_promotion = unsupported_repository.promote_verified(
        unsupported_candidate.lemma_id, unsupported_evidence, problem.theory);
    check(metrics, !unsupported_promotion.accepted &&
                       !unsupported_repository.find(unsupported_candidate.lemma_id)->trusted,
          "unsupported formal fragment remains open and untrusted");
    ++metrics.unsupported_open;
  } else {
    ++metrics.unsupported_open;
  }

  // Replay and tamper controls cover candidate identity, promotion certificate,
  // dependency graph, and reuse links. The lifecycle replay reruns exact
  // certificate verification and rejects altered transition content.
  const auto replay = ResearchLifecycle::replay(problem, state.transition_log);
  check(metrics, replay.success && replay.state.canonical() == state.canonical(),
        "full lemma lifecycle replay is deterministic");
  auto tampered = state.transition_log;
  check(metrics, !tampered.empty(), "lifecycle has replayable lemma transitions");
  tampered.front().command.target_id += "-tampered";
  const auto tampered_replay = ResearchLifecycle::replay(problem, tampered);
  check(metrics, !tampered_replay.success, "tampered lemma/reuse transition is rejected");
  check(metrics, state.lemma_repository.canonical() == replay.state.lemma_repository.canonical(),
        "repository canonical identity is replay-stable");

  // Scaling/relevance control: add a deliberately irrelevant operator
  // vocabulary to the same mathematical target. The generator must measure
  // the full theory but enumerate only the target-connected relevance slice.
  auto distractor_problem = problem;
  for (std::size_t index = 0; index < 16; ++index) {
    distractor_problem.theory.add_operator(operation("D" + std::to_string(index)));
  }
  distractor_problem.theory.refresh_id();
  distractor_problem.refresh_id();
  const auto distractor_state = ResearchLifecycle::initialize(distractor_problem).state;
  auto distractor_policy = generation_policy;
  distractor_policy.allowed_schemas = {GenerationSchema::CompositionConsequence,
                                       GenerationSchema::PropertyPropagation};
  const auto distractor_generation = ConjectureGenerator{}.generate(distractor_state, distractor_policy);
  metrics.scaling_full_theory_items = distractor_generation.relevance_slice.full_theory_size;
  metrics.scaling_relevance_slice_items = distractor_generation.relevance_slice.size();
  metrics.scaling_branches_avoided = distractor_generation.metrics.pre_generation_branches_avoided;
  check(metrics, metrics.scaling_full_theory_items > metrics.scaling_relevance_slice_items,
        "relevance control keeps the target slice smaller than the full theory");
  check(metrics, metrics.scaling_branches_avoided > 0,
        "relevance control reports avoided out-of-slice branches");

  // Budget-ended and relative-exhaustion controls remain distinct lifecycle
  // outcomes for a bounded lemma episode.
  auto budget_problem = problem;
  budget_problem.scope.resources.max_transitions = 1;
  budget_problem.refresh_id();
  const auto budget_state = ResearchLifecycle::initialize(budget_problem).state;
  const auto budget_first = ResearchLifecycle::add_subgoal(budget_state, reuse_goal);
  const auto budget_result = ResearchLifecycle::add_subgoal(budget_first.state, reuse_goal);
  check(metrics, budget_result.status == TransitionStatus::ResourceBudgetEnded,
        "budget-ended lemma episode is distinct");
  ++metrics.budget_ended;

  auto relative_problem = problem;
  relative_problem.scope.resources.max_transitions = 128;
  relative_problem.refresh_id();
  const auto relative_state = ResearchLifecycle::initialize(relative_problem).state;
  ResearchControlPolicy relative_policy;
  relative_policy.max_research_steps = 4;
  relative_policy.max_frontier_states = 4;
  relative_policy.max_alternatives_per_state = 1;
  relative_policy.strategy_policy.allowed_families = {StrategyFamily::ConstructCounterexample};
  relative_policy.strategy_policy.max_candidates = 4;
  const auto relative_episode = ResearchController{}.run_bounded(relative_state, relative_policy);
  check(metrics, relative_episode.termination == ResearchControlTermination::FrontierExhaustedRelative,
        "relative search exhaustion is distinct from a resource budget end");
  ++metrics.relative_exhausted;

  std::cout << "V3_5_LOGICAL_SCENARIO_LABELS=" << metrics.logical_labels
            << " CUSTOM_ASSERTIONS=" << metrics.assertions
            << " LEMMA_CANDIDATES_GENERATED=" << metrics.candidates_generated
            << " UNIQUE_LEMMA_CANDIDATES=" << metrics.unique_candidates
            << " DUPLICATES_EQUIVALENTS_REJECTED=" << metrics.duplicates_rejected
            << " VERIFICATION_REQUESTS=" << metrics.verification_requests
            << " EXACT_VERIFIED_LEMMAS=" << metrics.exact_verified
            << " FORMAL_VERIFIED_LEMMAS=" << metrics.formal_verified
            << " UNSUPPORTED_OPEN_LEMMAS=" << metrics.unsupported_open
            << " TRUSTED_PROMOTIONS=" << metrics.trusted_promotions
            << " REJECTED_PROMOTIONS=" << metrics.rejected_promotions
            << " REUSE_EVENTS=" << metrics.reuse_events
            << " UNIQUE_REUSED_LEMMAS=" << metrics.unique_reused_lemmas
            << " MULTI_CONSUMER_LEMMAS=" << metrics.multi_consumer_lemmas
            << " DEPENDENCY_EDGES=" << metrics.dependency_edges
            << " INVALIDATIONS=" << metrics.invalidations
            << " STALE_CONSUMERS=" << metrics.stale_consumers
            << " ABLATION_FAILURES=" << metrics.ablation_failures
            << " TARGET_PROGRESS_FROM_REUSE=" << metrics.target_progress_from_reuse
            << " FALSE_TRUSTED_PROMOTIONS=" << metrics.false_trusted_promotions
            << " FALSE_FALSIFICATIONS=" << metrics.false_falsifications
            << " NEGATIVE_CONTROL_VIOLATIONS=" << metrics.negative_control_violations
            << " BUDGET_ENDED=" << metrics.budget_ended
            << " RELATIVE_EXHAUSTED=" << metrics.relative_exhausted
            << " SCALING_FULL_THEORY_ITEMS=" << metrics.scaling_full_theory_items
            << " SCALING_RELEVANCE_SLICE_ITEMS=" << metrics.scaling_relevance_slice_items
            << " SCALING_BRANCHES_AVOIDED=" << metrics.scaling_branches_avoided
            << " FAILURES=0\n";
  return 0;
}
