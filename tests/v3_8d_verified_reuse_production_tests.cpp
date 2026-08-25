#include "opforge/research/v3.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Requirement {
  std::string name;
  std::string branch_scope;
};

struct Fixture {
  ResearchProblem problem;
  ResearchState state;
  StableId root_id;
  std::vector<StableId> lemma_ids;
};

semantic::OperatorDeclaration op(const std::string& id) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "verified-reuse-development-" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3.8d-verified-reuse-development";
  return value;
}

semantic::Judgment defined(const ResearchProblem& problem, semantic::ExpressionPtr expression) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Definedness;
  value.context_id = problem.context.id;
  value.regime = problem.context.active_regime;
  value.relation_name = "defined";
  value.operands = {std::move(expression)};
  value.status = semantic::EpistemicStatus::StructuralCandidate;
  value.refresh_id();
  return value;
}

const GoalRecord* goal_by_id(const ResearchState& state, const StableId& id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(), [&](const auto& goal) {
      return goal.stable_id == id;
    });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

ResearchProblem root_problem(const std::vector<Requirement>& requirements,
                             bool composite_target) {
  ResearchProblem value;
  value.metadata.problem_id = "v3.8d-verified-reuse-development-root-" +
                              std::to_string(requirements.size()) +
                              (composite_target ? "-composite" : "-atomic");
  value.metadata.provenance = "fresh-development-only-verified-reuse-fixture";
  value.metadata.theory_version = "v3.8d-verified-reuse-development-theory";
  value.theory.version = value.metadata.theory_version;
  value.theory.provenance = "fresh-development-only-verified-reuse-theory";
  value.theory.add_operator(op("reuse_target"));
  value.theory.add_operator(op("reuse_bridge"));
  for (const auto& requirement : requirements)
    value.theory.add_operator(op("reuse_" + requirement.name));
  value.theory.refresh_id();
  value.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       "verified-reuse-development-domain", "scalar"});
  value.context.active_regime.refresh_id();
  value.context.refresh_id();

  value.question.kind = ResearchQuestionKind::TargetJudgment;
  value.question.target_judgment = composite_target
      ? defined(value, semantic::Expression::composition(
                           semantic::Expression::operator_reference("reuse_bridge"),
                           semantic::Expression::operator_reference("reuse_target")))
      : defined(value, semantic::Expression::operator_reference("reuse_target"));
  for (const auto& requirement : requirements) {
    const auto prerequisite = defined(
        value, semantic::Expression::operator_reference("reuse_" + requirement.name));
    auto trusted = prerequisite;
    trusted.status = semantic::EpistemicStatus::SymbolicVerification;
    trusted.refresh_id();
    value.knowledge.trusted_facts.push_back(std::move(trusted));
    value.knowledge.goal_dependencies.push_back(
        {*value.question.target_judgment, prerequisite, GoalDependencyKind::SharedLemma,
         requirement.branch_scope});
  }
  value.question.subject = "fresh verified-reuse dependency closure target";
  value.question.relation = "defined";
  value.scope.theory_slices = {"verified-reuse-development-slice"};
  value.scope.allowed_constructor_families = {"v3.3-strategy"};
  value.scope.bounds = {"verified-reuse-development"};
  value.scope.resources.max_transitions = 512;
  value.scope.resources.max_generated_states = 1024;
  value.scope.resources.max_active_goals = 64;
  value.scope.resources.max_proof_obligations = 128;
  value.scope.resources.max_verification_requests = 128;
  value.scope.resources.max_strategy_attempts = 128;
  value.scope.resources.max_structural_budget = 512;
  value.scope.resources.max_verification_budget = 128;
  value.scope.resources.max_runtime_ms = 10000;
  value.policy.enable_evidence_preserving_closure = true;
  value.policy.selection_policy = "verified-reuse-development-selection";
  value.relation_contracts.push_back(
      RelationContract::alias("defined", "defined", "development typed relation"));
  value.refresh_id();
  return value;
}

AutonomousResearchPolicy policy() {
  AutonomousResearchPolicy value;
  value.scope_id = "v3.8d-verified-reuse-development-policy";
  value.max_orchestration_phases = 2;
  value.control.enable_autonomous_goal_bootstrap = true;
  value.control.max_research_steps = 24;
  value.control.max_frontier_states = 64;
  value.control.max_backtracks = 16;
  value.control.max_strategy_attempts = 48;
  value.control.max_conjectures_generated = 64;
  value.control.max_active_goals = 64;
  value.control.max_proof_obligations = 128;
  value.control.max_structural_budget = 512;
  value.control.max_alternatives_per_state = 8;
  value.control.max_state_depth = 12;
  value.control.scope_id = value.scope_id;
  value.control.strategy_policy.allowed_families = {StrategyFamily::AuxiliaryLemma};
  value.control.strategy_policy.max_candidates = 32;
  value.control.strategy_policy.max_structural_cost = 128;
  value.control.strategy_policy.max_strategy_attempts = 48;
  value.control.strategy_policy.scope_id = value.scope_id;
  value.control.execution_policy.max_structural_steps = 128;
  value.control.execution_policy.max_generated_conjectures = 64;
  value.control.execution_policy.max_proof_obligations = 64;
  value.control.execution_policy.max_subgoals = 16;
  value.control.execution_policy.scope_id = value.scope_id;
  value.scheduling.max_scheduler_iterations = 24;
  value.scheduling.max_agenda_items = 256;
  value.scheduling.max_stall_iterations = 4;
  value.scheduling.max_deferrals = 4;
  value.scheduling.enable_evidence_preserving_closure = true;
  value.scheduling.scope_id = value.scope_id;
  return value;
}

Fixture boot_root(const std::vector<Requirement>& requirements,
                  bool composite_target = false) {
  Fixture fixture;
  fixture.problem = root_problem(requirements, composite_target);
  const auto initialized = ResearchLifecycle::initialize(fixture.problem);
  if (!initialized.initialized()) return fixture;
  const auto bootstrap = GoalAgendaBootstrapper{}.materialize(
      initialized.state, policy().control, policy().scheduling);
  fixture.state = bootstrap.state;
  for (const auto& goal : fixture.state.active_goals) {
    if (goal.judgment.canonical() == fixture.problem.question.target_judgment->canonical()) {
      fixture.root_id = goal.stable_id;
      break;
    }
  }
  for (const auto& declaration : fixture.problem.knowledge.goal_dependencies) {
    LemmaRecord expected;
    expected.statement = declaration.prerequisite;
    expected.context = fixture.problem.context;
    expected.regime = fixture.problem.context.active_regime;
    for (const auto& assumption : fixture.problem.context.assumptions)
      expected.assumption_scope.push_back(assumption.id);
    expected.branch_scope = declaration.branch_scope.empty()
                                ? evidence_preserving_branch_scope(fixture.problem)
                                : declaration.branch_scope;
    expected.refresh_id();
    fixture.lemma_ids.push_back(expected.lemma_id);
  }
  return fixture;
}

bool promote(Fixture& fixture, const StableId& lemma_id) {
  const auto* lemma = fixture.state.lemma_repository.find(lemma_id);
  if (!lemma || lemma->proof_obligations.empty()) return false;
  const auto dispatch = dispatch_proof_obligation(fixture.state, lemma->proof_obligations.front());
  if (!dispatch.accepted_evidence) return false;
  LemmaPromotionEvidence evidence;
  evidence.route = TrustRoute::ExactVerificationCertificate;
  evidence.evidence_refs = {dispatch.certificate.id};
  evidence.exact_request = dispatch.request;
  evidence.exact_certificate = dispatch.certificate;
  const auto promoted = ResearchLifecycle::promote_lemma(fixture.state, lemma_id, std::move(evidence));
  if (!promoted.applied()) return false;
  fixture.state = promoted.state;
  return true;
}

TransitionResult reuse(const Fixture& fixture, const StableId& lemma_id,
                       const StableId& goal_id, const StableId& branch_scope,
                       const std::string& strategy = "verified-reuse-development-consumer") {
  LemmaConsumerReference consumer;
  consumer.state_id = fixture.state.stable_id;
  consumer.goal_id = goal_id;
  consumer.strategy_id = strategy;
  consumer.branch_scope = branch_scope;
  return ResearchLifecycle::record_lemma_reuse(fixture.state, lemma_id, std::move(consumer));
}

bool root_has_dependency(const Fixture& fixture, const StableId& dependency) {
  const auto* root = goal_by_id(fixture.state, fixture.root_id);
  return root && std::find(root->dependencies.begin(), root->dependencies.end(), dependency) !=
                     root->dependencies.end();
}

bool root_is_blocked_by(const Fixture& fixture, const StableId& dependency) {
  ResearchAgenda agenda = ResearchScheduler{}.build_agenda(
      fixture.state, ResearchFrontier{}, fixture.state.lemma_repository, policy().scheduling);
  return std::any_of(agenda.items().begin(), agenda.items().end(), [&](const auto& item) {
    return std::find(item.related_goal_ids.begin(), item.related_goal_ids.end(), fixture.root_id) !=
               item.related_goal_ids.end() &&
           item.readiness == AgendaReadiness::BlockedDependency &&
           std::find(item.blocked_by_ids.begin(), item.blocked_by_ids.end(), dependency) !=
               item.blocked_by_ids.end();
  });
}

LemmaRecord unrelated_lemma(const Fixture& fixture, const StableId& branch_scope) {
  LemmaRecord lemma;
  lemma.statement = defined(
      fixture.problem, semantic::Expression::operator_reference("reuse_bridge"));
  lemma.context = fixture.problem.context;
  lemma.regime = fixture.problem.context.active_regime;
  lemma.origin_state_id = fixture.state.stable_id;
  lemma.origin_strategy_id = "verified-reuse-development-unrelated";
  lemma.branch_scope = branch_scope;
  semantic::ProofObligation obligation;
  obligation.label = "verified-reuse-development-unrelated-verification";
  obligation.origin_id = "unrelated-lemma-origin";
  obligation.target = lemma.statement;
  obligation.context = lemma.context;
  obligation.regime = lemma.regime;
  obligation.required_evidence = "exact-or-formal-verification";
  obligation.refresh_id();
  lemma.proof_obligations = {std::move(obligation)};
  lemma.refresh_id();
  return lemma;
}

ResearchProblem multi_consumer_problem() {
  auto value = root_problem({}, true);
  value.theory.add_operator(op("reuse_consumer_a"));
  value.theory.add_operator(op("reuse_consumer_b"));
  value.theory.add_operator(op("reuse_shared"));
  value.theory.refresh_id();
  const auto shared = defined(value, semantic::Expression::operator_reference("reuse_shared"));
  const auto consumer_a = defined(value, semantic::Expression::operator_reference("reuse_consumer_a"));
  const auto consumer_b = defined(value, semantic::Expression::operator_reference("reuse_consumer_b"));
  value.question.target_judgment = defined(
      value, semantic::Expression::composition(
                 semantic::Expression::operator_reference("reuse_consumer_a"),
                 semantic::Expression::composition(
                     semantic::Expression::operator_reference("reuse_consumer_b"),
                     semantic::Expression::operator_reference("reuse_target"))));
  value.knowledge.goal_dependencies = {
      {consumer_a, shared, GoalDependencyKind::SharedLemma, "verified-reuse-multi-branch"},
      {consumer_b, shared, GoalDependencyKind::SharedLemma, "verified-reuse-multi-branch"}};
  value.refresh_id();
  return value;
}

}  // namespace

int main() {
  std::size_t assertions = 0;
  std::size_t failures = 0;
  const auto check = [&](bool condition, const std::string& message) {
    ++assertions;
    if (!condition) {
      ++failures;
      std::cerr << "FAIL: " << message << '\n';
    }
  };

  const auto causal_problem = root_problem({{"origin", "verified-reuse-declared-branch"}}, true);
  const auto causal = ResearchController{}.run_autonomous_research(causal_problem, policy());
  const auto& causal_steps = causal.scheduled_phases.front().steps;
  const auto has_step = [&](AgendaItemKind kind, const std::string& text) {
    return std::any_of(causal_steps.begin(), causal_steps.end(), [&](const auto& step) {
      return step.item_kind == kind && step.action.find(text) != std::string::npos;
    });
  };
  check(causal.termination == AutonomousResearchTermination::TargetProved,
        "single compatible verified reuse closes its dependency and proves the root");
  check(has_step(AgendaItemKind::LemmaVerification, "lemma promoted") &&
            has_step(AgendaItemKind::LemmaReuse, "trusted lemma reused") &&
            has_step(AgendaItemKind::ProofObligation, "Layer-19 evidence accepted"),
        "causal route contains verify -> reuse -> dependency closure -> root verification");
  for (const auto& step : causal_steps) {
    std::cout << "causal[" << step.sequence << "] kind=" << to_string(step.item_kind)
              << " readiness=" << to_string(step.readiness) << " action=" << step.action << '\n';
  }

  auto multi = boot_root({{"one", "verified-reuse-branch-one"},
                          {"two", "verified-reuse-branch-two"}});
  check(!multi.root_id.empty() && multi.lemma_ids.size() == 2,
        "multi-dependency fixture has one root and two typed lemma identities");
  check(promote(multi, multi.lemma_ids[0]) && promote(multi, multi.lemma_ids[1]),
        "both dependency lemmas promote through production verification");
  const auto first_reuse = reuse(multi, multi.lemma_ids[0], multi.root_id,
                                 "verified-reuse-branch-one");
  check(first_reuse.applied(), "first matching verified lemma records reuse");
  if (first_reuse.applied()) multi.state = first_reuse.state;
  check(!root_has_dependency(multi, multi.lemma_ids[0]) && root_has_dependency(multi, multi.lemma_ids[1]),
        "one matching reuse closes only its own dependency");
  check(root_is_blocked_by(multi, multi.lemma_ids[1]),
        "partially satisfied dependency set remains BLOCKED_DEPENDENCY");
  const auto second_reuse = reuse(multi, multi.lemma_ids[1], multi.root_id,
                                  "verified-reuse-branch-two", "verified-reuse-development-consumer-two");
  check(second_reuse.applied(), "second matching verified lemma records reuse");
  if (second_reuse.applied()) multi.state = second_reuse.state;
  const auto complete = ResearchController{}.run_scheduled_bounded(
      multi.state, policy().control, policy().scheduling, {});
  check(!root_has_dependency(multi, multi.lemma_ids[1]) &&
            complete.termination == ScheduledTermination::TargetProved,
        "all dependencies satisfied makes the parent/root ready and re-enqueued");

  auto wrong_scope = boot_root({{"origin", "verified-reuse-declared-branch"}});
  check(promote(wrong_scope, wrong_scope.lemma_ids.front()), "scope control promotes trusted lemma");
  const auto rejected_scope = reuse(wrong_scope, wrong_scope.lemma_ids.front(), wrong_scope.root_id,
                                    "foreign-branch");
  check(!rejected_scope.applied() && root_has_dependency(wrong_scope, wrong_scope.lemma_ids.front()),
        "matching lemma with wrong scope cannot discharge dependency");

  auto wrong_context = boot_root({{"origin", "verified-reuse-declared-branch"}});
  check(promote(wrong_context, wrong_context.lemma_ids.front()), "context control promotes trusted lemma");
  wrong_context.state.problem.context.parent_id = "foreign-context";
  wrong_context.state.problem.context.refresh_id();
  wrong_context.state.problem.refresh_id();
  wrong_context.state.refresh_id();
  const auto rejected_context = reuse(wrong_context, wrong_context.lemma_ids.front(), wrong_context.root_id,
                                      "verified-reuse-declared-branch");
  check(!rejected_context.applied() && root_has_dependency(wrong_context, wrong_context.lemma_ids.front()),
        "matching lemma with wrong context cannot discharge dependency");

  auto wrong_regime = boot_root({{"origin", "verified-reuse-declared-branch"}});
  check(promote(wrong_regime, wrong_regime.lemma_ids.front()), "regime control promotes trusted lemma");
  wrong_regime.state.problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Dimension, semantic::ConstraintRelation::Equals, "foreign", "77"});
  wrong_regime.state.problem.context.active_regime.refresh_id();
  wrong_regime.state.problem.context.refresh_id();
  wrong_regime.state.problem.refresh_id();
  wrong_regime.state.refresh_id();
  const auto rejected_regime = reuse(wrong_regime, wrong_regime.lemma_ids.front(), wrong_regime.root_id,
                                     "verified-reuse-declared-branch");
  check(!rejected_regime.applied() && root_has_dependency(wrong_regime, wrong_regime.lemma_ids.front()),
        "matching lemma with wrong ValidityRegime cannot discharge dependency");

  auto unverified = boot_root({{"origin", "verified-reuse-declared-branch"}});
  const auto rejected_candidate = reuse(unverified, unverified.lemma_ids.front(), unverified.root_id,
                                        "verified-reuse-declared-branch");
  check(!rejected_candidate.applied() && root_has_dependency(unverified, unverified.lemma_ids.front()),
        "candidate or unverified lemma cannot discharge dependency");

  auto idempotent = boot_root({{"origin", "verified-reuse-declared-branch"}});
  check(promote(idempotent, idempotent.lemma_ids.front()), "idempotence control promotes trusted lemma");
  const auto first = reuse(idempotent, idempotent.lemma_ids.front(), idempotent.root_id,
                           "verified-reuse-declared-branch");
  check(first.applied(), "first reuse applies once");
  if (first.applied()) idempotent.state = first.state;
  const auto duplicate = reuse(idempotent, idempotent.lemma_ids.front(), idempotent.root_id,
                               "verified-reuse-declared-branch");
  check(!duplicate.applied() &&
            idempotent.state.lemma_repository.find(idempotent.lemma_ids.front())->reuse_count == 1,
        "repeated reuse is idempotent and cannot duplicate closure/re-enqueue");

  auto unrelated = boot_root({{"origin", "verified-reuse-declared-branch"}});
  auto candidate = unrelated_lemma(unrelated, "verified-reuse-declared-branch");
  const auto recorded = ResearchLifecycle::record_lemma_candidate(unrelated.state, candidate);
  check(recorded.applied(), "unrelated control records a distinct candidate lemma");
  if (recorded.applied()) unrelated.state = recorded.state;
  check(promote(unrelated, candidate.lemma_id), "unrelated control promotes distinct trusted lemma");
  const auto unrelated_reuse = reuse(unrelated, candidate.lemma_id, unrelated.root_id,
                                     "verified-reuse-declared-branch");
  check(unrelated_reuse.applied() && root_has_dependency(unrelated, unrelated.lemma_ids.front()) &&
            root_is_blocked_by(unrelated, unrelated.lemma_ids.front()),
        "unrelated verified lemma cannot discharge the target dependency");

  const auto multi_problem = multi_consumer_problem();
  const auto initialized = ResearchLifecycle::initialize(multi_problem);
  const auto bootstrapped = GoalAgendaBootstrapper{}.materialize(
      initialized.state, policy().control, policy().scheduling);
  Fixture multi_consumer{multi_problem, bootstrapped.state};
  for (const auto& goal : multi_consumer.state.active_goals) {
    if (goal.judgment.canonical() == multi_problem.question.target_judgment->canonical()) {
      multi_consumer.root_id = goal.stable_id;
      break;
    }
  }
  const auto* shared = multi_consumer.state.lemma_repository.records_view().empty()
      ? nullptr : &multi_consumer.state.lemma_repository.records_view().front();
  check(shared != nullptr && !multi_consumer.root_id.empty(),
        "multi-consumer fixture materializes shared trusted route and root");
  if (shared) {
    const auto shared_id = shared->lemma_id;
    check(promote(multi_consumer, shared_id), "multi-consumer shared lemma promotes once");
    std::vector<StableId> consumer_ids;
    for (const auto& goal : multi_consumer.state.active_goals)
      if (goal.parent_goal_id == multi_consumer.root_id) consumer_ids.push_back(goal.stable_id);
    std::sort(consumer_ids.begin(), consumer_ids.end());
    bool all_closed = consumer_ids.size() == 2;
    for (std::size_t index = 0; index < consumer_ids.size(); ++index) {
      const auto applied = reuse(multi_consumer, shared_id, consumer_ids[index],
                                 "verified-reuse-multi-branch",
                                 "verified-reuse-multi-consumer-" + std::to_string(index));
      if (!applied.applied()) {
        all_closed = false;
        continue;
      }
      multi_consumer.state = applied.state;
      const auto* consumer = goal_by_id(multi_consumer.state, consumer_ids[index]);
      all_closed = all_closed && consumer && consumer->dependencies.empty();
    }
    check(all_closed,
          "one verified lemma closes each compatible consumer dependency independently");
  }

  std::cout << "assertions=" << assertions << " failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
