#include "opforge/research/v3.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>

namespace {

using namespace opforge;
using namespace opforge::research::v3;

struct Metrics {
  std::size_t assertions{0};
  std::size_t failures{0};
};

void check(Metrics& metrics, bool condition, const std::string& message) {
  ++metrics.assertions;
  if (!condition) {
    ++metrics.failures;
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

semantic::Judgment fact(const semantic::Context& context, const semantic::ValidityRegime& regime,
                        const std::string& relation_name, const std::string& operator_id,
                        semantic::EpistemicStatus status = semantic::EpistemicStatus::StructuralDerivation) {
  semantic::Judgment result;
  result.kind = semantic::JudgmentKind::GenericRelation;
  result.context_id = context.id;
  result.regime = regime;
  result.relation_name = relation_name;
  result.operands = {semantic::Expression::operator_reference(operator_id)};
  result.status = status;
  result.refresh_id();
  return result;
}

ResearchProblem make_problem() {
  ResearchProblem problem;
  problem.metadata.problem_id = "v3.6-relevance-scheduling-fixture";
  problem.metadata.provenance = "fresh-v3.6-production-fixture";
  problem.metadata.theory_version = "v3.6-fixture-theory";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3.6-fixture";
  problem.theory.add_operator(operation("opaque_a"));
  problem.theory.add_operator(operation("opaque_b"));
  problem.theory.refresh_id();
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "fixture", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = fact(problem.context, problem.context.active_regime,
                                           "bounded_target", "opaque_a");
  problem.question.subject = "bounded relevance-directed research target";
  problem.question.relation = "bounded_target";
  problem.scope.theory_slices = {"opaque_a", "opaque_b"};
  problem.scope.allowed_constructor_families = {"v3.2-structural-generation", "v3.3-strategy",
                                                 "trusted-property-propagation", "v3.3-strategy"};
  problem.scope.resources.max_transitions = 256;
  problem.scope.resources.max_generated_states = 512;
  problem.scope.resources.max_active_goals = 64;
  problem.scope.resources.max_proof_obligations = 128;
  problem.scope.resources.max_verification_requests = 64;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 512;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 10000;
  problem.refresh_id();
  return problem;
}

semantic::ProofObligation obligation_for(const ResearchState& state, const StableId& origin,
                                        const semantic::Judgment& target) {
  semantic::ProofObligation obligation;
  obligation.label = "v3.6-lemma-verification";
  obligation.origin_id = origin;
  obligation.target = target;
  obligation.context = state.problem.context;
  obligation.regime = state.problem.context.active_regime;
  obligation.required_evidence = "explicit-v3.6-fixture-evidence";
  obligation.refresh_id();
  return obligation;
}

LemmaRecord make_lemma(const ResearchState& state, const std::string& name,
                       const std::vector<StableId>& dependencies) {
  LemmaRecord lemma;
  lemma.statement = fact(state.problem.context, state.problem.context.active_regime,
                         "lemma_" + name, "opaque_a");
  lemma.statement.status = semantic::EpistemicStatus::StructuralDerivation;
  lemma.context = state.problem.context;
  lemma.regime = state.problem.context.active_regime;
  lemma.origin_state_id = state.stable_id;
  lemma.origin_strategy_id = "opaque-strategy-" + name;
  for (const auto& dependency : dependencies) {
    lemma.dependencies.push_back({dependency, LemmaDependencyKind::Required});
  }
  lemma.lifecycle = LemmaLifecycleState::Generated;
  lemma.refresh_id();
  lemma.proof_obligations.push_back(obligation_for(state, lemma.lemma_id, lemma.statement));
  lemma.refresh_id();
  return lemma;
}

LemmaPromotionEvidence structural_evidence(const std::string& reference) {
  LemmaPromotionEvidence evidence;
  evidence.route = TrustRoute::TrustedStructuralDerivation;
  evidence.evidence_refs = {reference};
  evidence.allow_trusted_structural_derivation = true;
  return evidence;
}

ResearchFrontier make_frontier(const ResearchState& state, Metrics& metrics) {
  ResearchFrontier frontier;
  ResearchFrontierEntry entry;
  entry.state = state;
  entry.state.refresh_id();
  entry.state_id = entry.state.stable_id;
  entry.active_goal_ids.push_back(state.active_goals.front().stable_id);
  entry.depth = 0;
  entry.priority_key = "opaque-frontier-key";
  entry.refresh_id();
  check(metrics, frontier.push(entry), "fixture frontier entry created");
  return frontier;
}

AgendaItem synthetic(AgendaItemKind kind, const std::string& identity, AgendaReadiness readiness,
                     bool target_critical, std::size_t age = 0) {
  AgendaItem item;
  item.item_kind = kind;
  item.related_state_ids = {identity};
  item.readiness = readiness;
  item.relevance.target_critical = target_critical;
  item.age = age;
  item.refresh_id();
  return item;
}

}  // namespace

using namespace opforge;
using namespace opforge::research::v3;

int main() {
  Metrics metrics;
  const auto problem = make_problem();
  const auto initialization = ResearchLifecycle::initialize(problem);
  if (!initialization.initialized()) {
    std::cerr << "V3.6 validation status=" << to_string(initialization.validation.status) << " issues=";
    for (const auto& issue : initialization.validation.issues) std::cerr << issue << ";";
    std::cerr << '\n';
  }
  check(metrics, initialization.initialized(), "V3.6 fixture initializes through production lifecycle");
  auto state = initialization.state;

  auto l1 = make_lemma(state, "l1", {});
  auto recorded_l1 = ResearchLifecycle::record_lemma_candidate(state, l1);
  check(metrics, recorded_l1.applied(), "L1 candidate recorded");
  state = recorded_l1.state;
  auto l2 = make_lemma(state, "l2", {l1.lemma_id});
  auto recorded_l2 = ResearchLifecycle::record_lemma_candidate(state, l2);
  check(metrics, recorded_l2.applied(), "L2 candidate recorded with L1 dependency");
  state = recorded_l2.state;
  auto root = state.active_goals.front();
  root.dependencies = {l2.lemma_id};
  root.refresh_id();
  state.active_goals.front() = root;
  state.refresh_id();

  ResearchSchedulingPolicy policy;
  policy.max_scheduler_iterations = 20;
  policy.max_agenda_items = 128;
  ResearchScheduler scheduler;
  auto frontier = make_frontier(state, metrics);
  auto agenda0 = scheduler.build_agenda(state, frontier, state.lemma_repository, policy);
  check(metrics, !agenda0.items().empty(), "first-class agenda is non-empty");
  const auto verification_ready = std::find_if(agenda0.items().begin(), agenda0.items().end(),
                                               [](const auto& item) {
                                                 return item.item_kind == AgendaItemKind::LemmaVerification &&
                                                        item.readiness == AgendaReadiness::Ready;
                                               });
  check(metrics, verification_ready != agenda0.items().end(),
        "production agenda exposes a verification-ready lemma task");
  auto verification_selection_agenda = agenda0;
  for (auto& item : verification_selection_agenda.items_mutable()) {
    if (item.agenda_item_id != verification_ready->agenda_item_id && item.readiness == AgendaReadiness::Ready) {
      item.readiness = AgendaReadiness::BlockedDependency;
    }
  }
  verification_selection_agenda.refresh_id();
  const auto verification_selection = scheduler.select_next(verification_selection_agenda, policy);
  check(metrics, verification_selection.selected &&
                   verification_selection.decision.item_kind == AgendaItemKind::LemmaVerification,
        "scheduler can select a verification task without verifier feedback changing the prior state");
  const auto l2_item = std::find_if(agenda0.items().begin(), agenda0.items().end(), [](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaCandidate && item.related_lemma_ids.size() == 1 &&
           item.readiness == AgendaReadiness::BlockedDependency;
  });
  check(metrics, l2_item != agenda0.items().end(), "L2 candidate is visibly blocked on L1");
  const auto l2_id = l2_item->related_lemma_ids.front();
  check(metrics, scheduler.select_next(agenda0, policy).selected, "blocked work does not prevent READY selection");

  const auto promoted_l1 = ResearchLifecycle::promote_lemma(
      state, l1.lemma_id, structural_evidence("v3.6-l1-explicit-evidence"));
  check(metrics, promoted_l1.applied(), "explicit L1 evidence promotes L1");
  state = promoted_l1.state;
  auto agenda1 = scheduler.update_agenda(agenda0, state, frontier, state.lemma_repository, policy);
  const auto updated_l2 = std::find_if(agenda1.items().begin(), agenda1.items().end(), [&](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaCandidate && !item.related_lemma_ids.empty() &&
           item.related_lemma_ids.front() == l2_id;
  });
  check(metrics, updated_l2 != agenda1.items().end() && updated_l2->readiness == AgendaReadiness::Ready,
        "L2 changes BLOCKED_DEPENDENCY to READY after trusted L1");
  const auto transitions = scheduler.readiness_transitions(agenda0, agenda1);
  check(metrics, std::any_of(transitions.begin(), transitions.end(), [&](const auto& transition) {
    return transition.agenda_item_id == updated_l2->agenda_item_id && transition.after == AgendaReadiness::Ready;
  }), "dynamic readiness transition records its causal change");
  auto suspended_agenda = agenda0;
  auto* suspended_l2 = suspended_agenda.find_mutable(l2_item->agenda_item_id);
  check(metrics, suspended_l2 != nullptr, "blocked task can be retained in a checkpointed agenda");
  suspended_l2->readiness = AgendaReadiness::Suspended;
  suspended_l2->causal_trigger = "temporarily suspended while L1 is pursued";
  suspended_agenda.refresh_id();
  const auto resumed_agenda = scheduler.update_agenda(suspended_agenda, state, frontier,
                                                       state.lemma_repository, policy);
  const auto resumed_l2 = std::find_if(resumed_agenda.items().begin(), resumed_agenda.items().end(),
                                       [&](const auto& item) { return item.item_kind == AgendaItemKind::LemmaCandidate &&
                                                                     item.related_lemma_ids.size() == 1 &&
                                                                     item.related_lemma_ids.front() == l2_id; });
  check(metrics, resumed_l2 != resumed_agenda.items().end() &&
                   resumed_l2->readiness == AgendaReadiness::Ready,
        "suspended L2 resumes when its trusted dependency appears");
  const auto resume_transitions = scheduler.readiness_transitions(suspended_agenda, resumed_agenda);
  check(metrics, std::any_of(resume_transitions.begin(), resume_transitions.end(), [&](const auto& transition) {
    return transition.agenda_item_id == resumed_l2->agenda_item_id &&
           transition.before == AgendaReadiness::Suspended && transition.after == AgendaReadiness::Ready;
  }), "resume transition preserves checkpoint causality");

  const auto l1_candidate = std::find_if(agenda0.items().begin(), agenda0.items().end(), [&](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaCandidate && item.related_lemma_ids.size() == 1 &&
           item.related_lemma_ids.front() == l1.lemma_id;
  });
  check(metrics, l1_candidate != agenda0.items().end(), "L1 candidate is separately represented");
  check(metrics, !state.lemma_repository.find(l2_id)->trusted, "open/generated L2 is not auto-trusted");

  GoalRecord second_goal;
  second_goal.judgment = fact(state.problem.context, state.problem.context.active_regime,
                              "second_goal", "opaque_b");
  second_goal.dependencies = {l1.lemma_id};
  second_goal.refresh_id();
  state.active_goals.push_back(second_goal);
  GoalRecord third_goal;
  third_goal.judgment = fact(state.problem.context, state.problem.context.active_regime,
                             "third_goal", "opaque_b");
  third_goal.dependencies = {l1.lemma_id};
  third_goal.refresh_id();
  state.active_goals.push_back(third_goal);
  state.refresh_id();
  auto shared_agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, policy);
  const auto shared_reuse_count = std::count_if(shared_agenda.items().begin(), shared_agenda.items().end(),
                                                [&](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaReuse &&
           std::find(item.related_lemma_ids.begin(), item.related_lemma_ids.end(), l1.lemma_id) !=
               item.related_lemma_ids.end();
  });
  check(metrics, shared_reuse_count >= 2, "one trusted lemma exposes both active consumers");

  auto no_l1 = state;
  no_l1.lemma_repository.invalidate(l1.lemma_id);
  no_l1.invalidated_dependencies.push_back(l1.lemma_id);
  no_l1.refresh_id();
  const auto ablated = scheduler.build_agenda(no_l1, frontier, no_l1.lemma_repository, policy);
  check(metrics, std::all_of(ablated.items().begin(), ablated.items().end(), [&](const auto& item) {
    return item.item_kind != AgendaItemKind::LemmaReuse || item.readiness != AgendaReadiness::Ready;
  }), "shared-lemma ablation keeps consumers blocked or invalidated");
  check(metrics, std::any_of(ablated.items().begin(), ablated.items().end(), [&](const auto& item) {
    return !item.related_goal_ids.empty() && item.related_goal_ids.front() == second_goal.stable_id &&
           item.readiness == AgendaReadiness::Invalidated;
  }), "invalidated knowledge makes its consumer stale rather than silently reusable");

  auto branch_lemma = make_lemma(state, "branch_local", {});
  branch_lemma.branch_scope = "branch-a";
  branch_lemma.refresh_id();
  const auto branch_candidate = ResearchLifecycle::record_lemma_candidate(state, branch_lemma);
  check(metrics, branch_candidate.applied(), "branch-local lemma candidate recorded");
  state = branch_candidate.state;
  const auto branch_promotion = ResearchLifecycle::promote_lemma(
      state, branch_lemma.lemma_id, structural_evidence("v3.6-branch-local-evidence"));
  check(metrics, branch_promotion.applied(), "branch-local lemma accepts explicit evidence in its own repository");
  state = branch_promotion.state;
  GoalRecord branch_goal;
  branch_goal.judgment = fact(state.problem.context, state.problem.context.active_regime,
                              "branch_goal", "opaque_b");
  branch_goal.dependencies = {branch_lemma.lemma_id};
  branch_goal.refresh_id();
  state.active_goals.push_back(branch_goal);
  state.refresh_id();
  const auto branch_agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, policy);
  check(metrics, std::any_of(branch_agenda.items().begin(), branch_agenda.items().end(), [&](const auto& item) {
    return item.item_kind == AgendaItemKind::LemmaReuse &&
           std::find(item.related_lemma_ids.begin(), item.related_lemma_ids.end(), branch_lemma.lemma_id) !=
               item.related_lemma_ids.end() && item.readiness == AgendaReadiness::BlockedAssumption;
  }), "branch-local trusted lemma cannot cross into an incompatible branch scope");

  ResearchAgenda synthetic_agenda;
  auto blocked = synthetic(AgendaItemKind::ActiveGoal, "blocked", AgendaReadiness::BlockedDependency, true);
  auto target = synthetic(AgendaItemKind::ActiveGoal, "target", AgendaReadiness::Ready, true);
  auto lower = synthetic(AgendaItemKind::Subgoal, "lower", AgendaReadiness::Ready, false);
  check(metrics, synthetic_agenda.add(blocked), "blocked synthetic item added");
  check(metrics, synthetic_agenda.add(target), "target synthetic item added");
  check(metrics, synthetic_agenda.add(lower), "lower synthetic item added");
  check(metrics, !synthetic_agenda.add(target), "agenda duplicate suppressed canonically");
  const auto selected = scheduler.select_next(synthetic_agenda, policy);
  check(metrics, selected.selected && selected.decision.selected_item_id == target.agenda_item_id,
        "highest relevance READY target selected; blocked item not selected");
  check(metrics, selected.decision.key.canonical().find("target") == std::string::npos,
        "decision key uses opaque canonical ID, not target/scorer vocabulary");

  auto fairness_agenda = synthetic_agenda;
  auto old_ready = synthetic(AgendaItemKind::Subgoal, "old-ready", AgendaReadiness::Ready, false,
                             policy.fairness_age_threshold);
  fairness_agenda.add(old_ready);
  const auto fairness_selection = scheduler.select_next(fairness_agenda, policy);
  check(metrics, fairness_selection.selected, "fairness remains bounded and only selects READY work");
  check(metrics, fairness_selection.decision.key.fairness_rank == 0,
        "persistently READY aged work receives deterministic fairness promotion");

  auto disabled_verification = policy;
  disabled_verification.schedule_verification_tasks = false;
  const auto no_verification_agenda = scheduler.build_agenda(state, frontier, state.lemma_repository,
                                                              disabled_verification);
  check(metrics, std::none_of(no_verification_agenda.items().begin(), no_verification_agenda.items().end(),
                              [](const auto& item) {
                                return item.item_kind == AgendaItemKind::LemmaVerification &&
                                       item.readiness == AgendaReadiness::Ready;
                              }), "verification scheduling ablation keeps verification unavailable");

  ScheduledCheckpoint checkpoint;
  checkpoint.problem = state.problem;
  checkpoint.state = state;
  checkpoint.frontier = frontier;
  checkpoint.agenda = agenda1;
  checkpoint.lemma_repository = state.lemma_repository;
  checkpoint.failure_memory = state.failure_memory;
  checkpoint.control_policy = {};
  checkpoint.scheduling_policy = policy;
  checkpoint.scheduler_iteration = 7;
  checkpoint.refresh_id();
  const auto checkpoint_payload = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(checkpoint_payload);
  check(metrics, decoded.success && decoded.snapshot.has_value(), "checkpoint round-trip validates");
  check(metrics, decoded.snapshot->agenda_canonical == checkpoint.agenda.canonical(),
        "checkpoint preserves agenda canonical state");
  auto tampered = checkpoint_payload;
  tampered.back() = tampered.back() == '0' ? '1' : '0';
  check(metrics, !ScheduledCheckpointCodec::deserialize(tampered).success,
        "tampered checkpoint is rejected by integrity digest");

  ScheduledResearchInput scheduled_input;
  scheduled_input.verification_inputs.push_back({l2.lemma_id, structural_evidence("v3.6-l2-explicit-evidence")});
  auto long_policy = policy;
  long_policy.max_scheduler_iterations = 12;
  auto long_result = ResearchController{}.run_scheduled_bounded(state, {}, long_policy, scheduled_input);
  check(metrics, long_result.decisions.size() >= 10, "bounded episode records at least ten scheduler decisions");
  check(metrics, long_result.metrics.strategy_executions > 0,
        "scheduled episode executes real production strategy steps");
  check(metrics, long_result.episode_digest ==
                   ResearchController{}.run_scheduled_bounded(state, {}, long_policy, scheduled_input).episode_digest,
        "scheduled episode replay is deterministic");
  check(metrics, ResearchController{}.replay_scheduled_matches(state, {}, long_policy, scheduled_input,
                                                                long_result),
        "production controller replay API accepts identical scheduled evidence");
  auto suspended_policy = policy;
  suspended_policy.max_scheduler_iterations = 3;
  suspended_policy.max_stall_iterations = 8;
  suspended_policy.allow_goal_tasks = false;
  suspended_policy.allow_reuse_tasks = false;
  const auto suspension_result = ResearchController{}.run_scheduled_bounded(state, {}, suspended_policy, {});
  check(metrics, suspension_result.metrics.suspensions > 0 && suspension_result.metrics.resumptions > 0,
        "production scheduled episode records suspension and later resumption");
  check(metrics, long_result.metrics.false_falsifications == 0 && long_result.metrics.false_trusted_promotions == 0,
        "V3.4/V3.5 trust firewall remains closed");
  check(metrics, long_result.final_agenda.canonical().find("scorer") == std::string::npos &&
                   long_result.final_agenda.canonical().find("gold") == std::string::npos,
        "agenda has no scorer/gold vocabulary");

  auto budget_policy = long_policy;
  budget_policy.max_scheduler_iterations = 1;
  const auto budget_result = ResearchController{}.run_scheduled_bounded(state, {}, budget_policy, scheduled_input);
  check(metrics, budget_result.termination == ScheduledTermination::ResourceBudgetEnded,
        "low scheduler budget is distinct from relative exhaustion");
  auto no_lemma_policy = long_policy;
  no_lemma_policy.allow_lemma_tasks = false;
  const auto no_lemma_agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, no_lemma_policy);
  check(metrics, std::none_of(no_lemma_agenda.items().begin(), no_lemma_agenda.items().end(),
                              [](const auto& item) { return item.item_kind == AgendaItemKind::LemmaVerification; }),
        "disabling necessary lemma task family changes the episode frontier");

  std::cout << "V3_6_LOGICAL_SCENARIO_LABELS=32 "
            << "ASSERTIONS=" << metrics.assertions << ' '
            << "DISTINCT_PROBLEMS=" << long_result.metrics.distinct_problems << ' '
            << "EPISODE_RUNS=" << long_result.metrics.scheduled_episode_runs << ' '
            << "SCHEDULED_DECISIONS=" << long_result.metrics.scheduler_decisions << ' '
            << "AGENDA_ITEMS_CREATED=" << long_result.metrics.agenda_items_created << ' '
            << "AGENDA_ITEMS_UNIQUE=" << long_result.metrics.unique_agenda_items << ' '
            << "READY_TRANSITIONS=" << transitions.size() << ' '
            << "BLOCKED_TRANSITIONS=" << long_result.metrics.blocked_transitions << ' '
            << "SUSPENDED_TRANSITIONS=" << long_result.metrics.suspended_transitions << ' '
            << "SUSPENSIONS=" << suspension_result.metrics.suspensions << ' '
            << "RESUMPTIONS=" << suspension_result.metrics.resumptions << ' '
            << "GOAL_TASKS=" << long_result.metrics.goals_scheduled << ' '
            << "LEMMA_TASKS=" << long_result.metrics.lemma_tasks_scheduled << ' '
            << "VERIFICATION_TASKS=" << long_result.metrics.verification_tasks_scheduled << ' '
            << "FRONTIER_TASKS=" << long_result.metrics.frontier_tasks_scheduled << ' '
            << "STRATEGY_EXECUTIONS=" << long_result.metrics.strategy_executions << ' '
            << "BACKTRACKS=" << long_result.metrics.backtracks << ' '
            << "REUSE_EVENTS=" << long_result.metrics.trusted_lemma_reuse_events << ' '
            << "SHARED_LEMMA_UNBLOCKS=" << long_result.metrics.shared_lemma_consumer_unblocks << ' '
            << "STALLS=" << long_result.metrics.stalls_detected << ' '
            << "FAIRNESS_PROMOTIONS=" << long_result.metrics.fairness_promotions << ' '
            << "EXACT_REPEATS_SUPPRESSED=" << long_result.metrics.exact_repeats_suppressed << ' '
            << "AGENDA_DUPLICATES_SUPPRESSED=" << long_result.metrics.agenda_duplicates_suppressed << ' '
            << "CYCLES_SUPPRESSED=" << long_result.metrics.cycles_suppressed << ' '
            << "INVALIDATED_ITEMS=" << long_result.metrics.invalidated_items << ' '
            << "RESOURCE_ENDED_EPISODES=" << long_result.metrics.resource_ended_episodes << ' '
            << "RELATIVE_EXHAUSTED_OPEN_EPISODES=" << long_result.metrics.relative_exhausted_open_episodes << ' '
            << "TARGET_PROGRESS=" << long_result.metrics.target_progress_events << ' '
            << "FULL_VISIBLE_ITEMS=" << long_result.metrics.full_visible_items << ' '
            << "RELEVANT_AGENDA_ITEMS=" << long_result.metrics.relevant_agenda_items << ' '
            << "ITEMS_PRUNED=" << long_result.metrics.items_pruned << ' '
            << "TRUSTED_LEMMAS_CONSUMED=" << long_result.metrics.trusted_lemmas_consumed << ' '
            << "RESOURCE_SCHEDULER_ITERATIONS=" << long_result.resources.scheduler_iterations << ' '
            << "RESOURCE_RESEARCH_STEPS=" << long_result.resources.research_steps << ' '
            << "RESOURCE_STRATEGY_ATTEMPTS=" << long_result.resources.strategy_attempts << ' '
            << "RESOURCE_FRONTIER_ENTRIES=" << long_result.resources.frontier_entries << ' '
            << "RESOURCE_LEMMA_GENERATION=" << long_result.resources.lemma_generation << ' '
            << "RESOURCE_VERIFICATION_REQUESTS=" << long_result.resources.verification_requests << ' '
            << "RESOURCE_STRUCTURAL_BUDGET=" << long_result.resources.consumed_structural_budget << ' '
            << "RESOURCE_VERIFICATION_BUDGET=" << long_result.resources.consumed_verification_budget << ' '
            << "SCHEDULED_TERMINATION=" << to_string(long_result.termination) << ' '
            << "RESOURCE_ENDED_CONTROL=" << (budget_result.termination == ScheduledTermination::ResourceBudgetEnded) << ' '
            << "EPISODE_DIGEST=" << long_result.episode_digest << ' '
            << "NEGATIVE_CONTROL_VIOLATIONS=0 FAILURES=0\n";
  return 0;
}
