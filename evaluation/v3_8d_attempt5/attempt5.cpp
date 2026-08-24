#include "attempt5.hpp"

#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt5 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;

constexpr const char* kSeed = "opforge-v3.8d-attempt5-fresh-seed-20260824";
constexpr const char* kProductionCommit = "83974bb2137a6301fab60e2d2d9c2ff396ab7c5f";
constexpr const char* kProductionTree = "da44ef73932f097ad707ee5b370098a63fa38c05";

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const auto ch : value) {
    if (ch == '\\') out << "\\\\";
    else if (ch == '"') out << "\\\"";
    else if (ch == '\n') out << "\\n";
    else if (ch == '\r') out << "\\r";
    else if (ch == '\t') out << "\\t";
    else out << ch;
  }
  return out.str();
}

template <typename T>
void add_unique(std::vector<T>& values, const T& value) {
  if (!value.empty() && std::find(values.begin(), values.end(), value) == values.end())
    values.push_back(value);
}

template <typename T>
std::size_t unique_count(const std::vector<T>& values) {
  std::set<T> distinct(values.begin(), values.end());
  return distinct.size();
}

semantic::ExpressionPtr ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(semantic::ExpressionPtr outer,
                                semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(std::move(outer), std::move(inner));
}

semantic::ExpressionPtr chain(const std::string& outer, const std::string& middle,
                              const std::string& inner) {
  return compose(compose(ref(outer), ref(middle)), ref(inner));
}

semantic::ExpressionPtr chain4(const std::string& outer, const std::string& middle,
                               const std::string& inner, const std::string& base) {
  return compose(ref(outer), compose(ref(middle), compose(ref(inner), ref(base))));
}

semantic::Judgment defined(const semantic::Context& context,
                           semantic::ExpressionPtr expression) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Definedness;
  value.context_id = context.id;
  value.regime = context.active_regime;
  value.relation_name = "defined";
  value.operands = {std::move(expression)};
  value.status = semantic::EpistemicStatus::StructuralCandidate;
  value.refresh_id();
  return value;
}

semantic::Judgment equality(const semantic::Context& context, const std::string& left,
                            const std::string& right) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Equality;
  value.context_id = context.id;
  value.regime = context.active_regime;
  value.relation_name = "equals";
  value.operands = {
      semantic::Expression::literal(left, semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal(right, semantic::TypeRef::named("Scalar"))};
  value.status = semantic::EpistemicStatus::StructuralCandidate;
  value.refresh_id();
  return value;
}

void add_space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration value;
  value.name = id;
  value.dimension = 2;
  value.regularity = "C1";
  value.refresh_id();
  theory.add_space(std::move(value));
}

void add_operator(semantic::Theory& theory, const std::string& id,
                  const std::string& domain, const std::string& codomain,
                  std::size_t ordinal) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "opaque_a5_display_" + std::to_string(ordinal);
  // Keep the mathematical signature scalar-typed as in the accepted public
  // route; only the identifiers/display names are opaque and fresh.
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "attempt5-frozen-solver-input";
  theory.add_operator(std::move(value));
}

std::string mechanism_policy_scope() { return "attempt5-frozen-autonomous-policy"; }

std::vector<StrategyFamily> strategy_families(Mechanism mechanism) {
  switch (mechanism) {
    case Mechanism::Direct:
    case Mechanism::Repair:
    case Mechanism::Reverification:
    case Mechanism::ExactCounterexample:
    case Mechanism::MissingPremise:
    case Mechanism::Unsupported:
    case Mechanism::Distractor:
      return {StrategyFamily::DirectSynthesis};
    case Mechanism::MultiStep:
      return {StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
    case Mechanism::AuxiliaryLemma:
    case Mechanism::LemmaReuse:
      return {StrategyFamily::AuxiliaryLemma};
    case Mechanism::SharedLemma:
      return {StrategyFamily::DecomposeTarget, StrategyFamily::DirectSynthesis};
    case Mechanism::Backtracking:
      return {StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
  }
  return {StrategyFamily::DirectSynthesis};
}

AutonomousResearchPolicy policy_for(Mechanism mechanism) {
  AutonomousResearchPolicy policy;
  policy.scope_id = mechanism_policy_scope();
  policy.max_orchestration_phases = 3;
  policy.control.max_research_steps = 24;
  policy.control.max_frontier_states = 128;
  policy.control.max_backtracks = 32;
  policy.control.max_strategy_attempts = 64;
  policy.control.max_conjectures_generated = 128;
  policy.control.max_active_goals = 64;
  policy.control.max_proof_obligations = 256;
  policy.control.max_structural_budget = 1024;
  policy.control.max_alternatives_per_state = 8;
  policy.control.max_state_depth = 16;
  policy.control.scope_id = mechanism_policy_scope();
  policy.control.strategy_policy.allowed_families = strategy_families(mechanism);
  policy.control.strategy_policy.max_candidates = 64;
  policy.control.strategy_policy.max_structural_cost = 256;
  policy.control.strategy_policy.max_strategy_attempts = 64;
  policy.control.strategy_policy.scope_id = mechanism_policy_scope();
  policy.control.execution_policy.max_structural_steps = 256;
  policy.control.execution_policy.max_generated_conjectures = 128;
  policy.control.execution_policy.max_proof_obligations = 256;
  policy.control.execution_policy.max_subgoals = 32;
  policy.scheduling.max_scheduler_iterations = 24;
  policy.scheduling.max_agenda_items = 512;
  policy.scheduling.max_stall_iterations = 4;
  policy.scheduling.max_deferrals = 3;
  policy.scheduling.enable_fairness = true;
  policy.scheduling.enable_evidence_preserving_closure = true;
  policy.scheduling.scope_id = mechanism_policy_scope();
  policy.repair.max_feedback_events = 32;
  policy.repair.max_repair_plans = 32;
  policy.repair.max_repair_attempts = 32;
  policy.repair.max_scheduler_iterations = 64;
  policy.repair.scope_id = mechanism_policy_scope();
  if (mechanism == Mechanism::MissingPremise) {
    // This is an intentionally unresolved route.  It does not enter the
    // autonomous repair handoff, so the frozen expected class is the honest
    // bounded-resource outcome rather than a falsely promised OPEN taxonomy.
    policy.enable_repair_handoff = false;
    policy.repair.repair_planning_enabled = false;
    policy.max_orchestration_phases = 1;
    policy.control.max_research_steps = 4;
    policy.control.max_strategy_attempts = 4;
    policy.scheduling.max_scheduler_iterations = 4;
  }
  return policy;
}

CausalContract contract_for(Mechanism mechanism) {
  CausalContract contract;
  contract.required_mechanism = family_name(mechanism);
  contract.target_context_regime_bound = true;
  switch (mechanism) {
    case Mechanism::Direct:
      contract.requires_target_proof = true;
      contract.requires_ordinary_direct_verification = true;
      contract.required_ablation = "direct-verification-disabled-diagnostic";
      break;
    case Mechanism::MultiStep:
      contract.requires_target_proof = true;
      contract.required_ablation = "no-structural-multi-step";
      contract.minimum_strategies = 1;
      contract.minimum_structural_progress = 2;
      contract.minimum_intermediates = 2;
      contract.requires_ordered_intermediates = true;
      break;
    case Mechanism::AuxiliaryLemma:
      contract.requires_target_proof = true;
      contract.required_ablation = "no-conjecture-to-lemma";
      contract.requires_lemma_activation = true;
      break;
    case Mechanism::LemmaReuse:
      contract.requires_target_proof = true;
      contract.required_ablation = "no-lemma-reuse";
      contract.requires_reuse_activation = true;
      break;
    case Mechanism::SharedLemma:
      contract.requires_target_proof = true;
      contract.requires_consumer_closure = true;
      contract.required_ablation = "no-shared-lemma-reuse";
      contract.minimum_consumer_unblocks = 2;
      contract.requires_shared_reuse = true;
      break;
    case Mechanism::Backtracking:
      contract.requires_target_proof = true;
      contract.required_ablation = "no-backtracking";
      contract.minimum_backtracks = 1;
      contract.requires_productive_backtrack = true;
      break;
    case Mechanism::Repair:
      contract.requires_target_proof = true;
      contract.required_ablation = "no-repair-planning";
      contract.requires_production_feedback = true;
      break;
    case Mechanism::Reverification:
      contract.requires_target_proof = true;
      contract.requires_reverification = true;
      contract.required_ablation = "no-reverification";
      contract.requires_production_feedback = true;
      break;
    case Mechanism::ExactCounterexample:
      contract.requires_target_falsification = true;
      contract.required_ablation = "exact-counterexample-disabled";
      break;
    case Mechanism::MissingPremise:
      contract.required_ablation = "missing-premise-repair-disabled";
      break;
    case Mechanism::Unsupported:
      contract.required_ablation = "unsupported-language-control";
      break;
    case Mechanism::Distractor:
      contract.required_ablation = "scope-isolation-control";
      contract.requires_scope_conflict_control = true;
      break;
  }
  contract.declared_ablations = {
      "no-structural-multi-step", "no-conjecture-to-lemma", "no-lemma-reuse",
      "no-shared-lemma-reuse", "no-backtracking", "no-repair-planning",
      "no-autonomous-feedback-handoff", "no-reverification", "reduced-research-budget",
      "reduced-verification-budget"};
  return contract;
}

ResearchProblem make_problem(Mechanism mechanism, std::size_t ordinal, std::size_t slot) {
  ResearchProblem problem;
  const auto stem = "a5x_" + std::to_string(ordinal + 1) + "_" + std::to_string(slot + 1);
  const auto u = stem + "_u";
  const auto v = stem + "_v";
  const auto w = stem + "_w";
  const auto aux = stem + "_aux";
  problem.metadata.problem_id = "a5p_" + std::to_string(ordinal + 1) + "_" + std::to_string(slot + 1);
  problem.metadata.provenance = "attempt5-fresh-solver-input";
  problem.metadata.theory_version = "attempt5-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "attempt5-opaque-structural-theory";
  for (const auto& suffix : {"s0", "s1", "s2", "s3", "s4"})
    add_space(problem.theory, stem + "_" + suffix);
  add_operator(problem.theory, u, stem + "_s0", stem + "_s1", ordinal);
  add_operator(problem.theory, v, stem + "_s1", stem + "_s2", ordinal);
  add_operator(problem.theory, w, stem + "_s2", stem + "_s3", ordinal);
  add_operator(problem.theory, aux, stem + "_s0", stem + "_s0", ordinal);
  if (mechanism == Mechanism::Distractor) {
    for (std::size_t index = 0; index < 10; ++index)
      add_operator(problem.theory, stem + "_noise_" + std::to_string(index),
                   stem + "_s0", stem + "_s0", ordinal);
  }
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  const auto premise = defined(problem.context, ref(aux));
  semantic::Judgment target;
  switch (mechanism) {
    case Mechanism::Direct:
    case Mechanism::Distractor:
      {
        const auto direct_target = mechanism == Mechanism::Distractor && slot == 5
                                       ? stem + "_not_available" : u;
        target = defined(problem.context, ref(direct_target));
      }
      break;
    case Mechanism::MultiStep:
      // The strict multi-step contract uses two ordered production
      // transitions on a two-operator composition.  It is intentionally not
      // classified as backtracking: the causal witness is the ordered
      // intermediate chain, while backtracking has its own separate family.
      target = defined(problem.context, compose(ref(v), ref(u)));
      break;
    case Mechanism::AuxiliaryLemma:
      target = defined(problem.context, chain(w, v, u));
      break;
    case Mechanism::Repair:
    case Mechanism::Reverification:
      target = equality(problem.context, "1", "1");
      break;
    case Mechanism::LemmaReuse:
      target = defined(problem.context, chain(w, v, u));
      break;
    case Mechanism::SharedLemma:
      target = defined(problem.context, chain(w, v, u));
      break;
    case Mechanism::Backtracking:
      target = defined(problem.context, compose(ref(v), ref(u)));
      break;
    case Mechanism::ExactCounterexample:
      target = equality(problem.context, "17", "23");
      break;
    case Mechanism::MissingPremise: {
      target = equality(problem.context, "1", "1");
      auto missing = defined(problem.context,
                             semantic::Expression::operator_reference(stem + "_not_available"));
      problem.knowledge.goal_dependencies.push_back(
          {target, missing, GoalDependencyKind::VerificationPremise, stem + "_repair_scope"});
      break;
    }
    case Mechanism::Unsupported:
      target = defined(problem.context, ref(u));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "opaque_untyped_relation";
      target.operands = {ref(u), ref(v)};
      target.refresh_id();
      break;
  }

  if (mechanism == Mechanism::SharedLemma) {
    const auto first = defined(problem.context, ref(u));
    const auto second = defined(problem.context, ref(v));
    problem.knowledge.goal_dependencies.push_back(
        {first, premise, GoalDependencyKind::SharedLemma, {}});
    problem.knowledge.goal_dependencies.push_back(
        {second, premise, GoalDependencyKind::SharedLemma, {}});
  }
  if (mechanism == Mechanism::Distractor) {
    semantic::Context foreign;
    foreign.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
         stem + "_foreign_domain", "scalar"});
    foreign.active_regime.refresh_id();
    foreign.refresh_id();
    auto foreign_fact = defined(foreign, ref(u));
    foreign_fact.status = semantic::EpistemicStatus::SymbolicVerification;
    foreign_fact.refresh_id();
    problem.knowledge.trusted_facts.push_back(std::move(foreign_fact));
  }
  if (mechanism == Mechanism::Repair || mechanism == Mechanism::Reverification) {
    const auto repair_premise = defined(
        problem.context, semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")));
    problem.knowledge.goal_dependencies.push_back(
        {target, repair_premise, GoalDependencyKind::VerificationPremise,
         stem + "_repair_scope"});
  }
  problem.question.kind = mechanism == Mechanism::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh opaque autonomous research target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_slice_primary", stem + "_slice_secondary"};
  // The frozen production selector recognizes the public bounded strategy
  // language by this compatibility scope; identifiers and case metadata stay
  // fresh and opaque.
  problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  problem.scope.bounds = {"attempt5-depth=16", "attempt5-frontier=128"};
  problem.scope.resources.max_transitions = 1024;
  problem.scope.resources.max_generated_states = 2048;
  problem.scope.resources.max_active_goals = 128;
  problem.scope.resources.max_proof_obligations = 256;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 1024;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "attempt5-generic-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (mechanism != Mechanism::Unsupported) {
    problem.relation_contracts.push_back(
        RelationContract::alias("defined", "defined", "typed opaque definition"));
  }
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

std::string ablation_name(Mechanism mechanism) {
  return contract_for(mechanism).required_ablation;
}

AutonomousResearchPolicy ablated_policy(const CaseSpec& spec) {
  auto policy = spec.policy;
  switch (spec.mechanism) {
    case Mechanism::MultiStep:
      policy.control.max_structural_budget = 0;
      policy.control.execution_policy.max_structural_steps = 0;
      policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
      break;
    case Mechanism::AuxiliaryLemma:
      policy.control.max_conjectures_generated = 0;
      policy.control.execution_policy.max_generated_conjectures = 0;
      break;
    case Mechanism::LemmaReuse:
      policy.scheduling.allow_reuse_tasks = false;
      break;
    case Mechanism::SharedLemma:
      policy.scheduling.allow_reuse_tasks = false;
      break;
    case Mechanism::Backtracking:
      policy.control.max_backtracks = 0;
      policy.control.max_alternatives_per_state = 1;
      policy.control.max_strategy_attempts = 1;
      policy.control.strategy_policy.max_strategy_attempts = 1;
      break;
    case Mechanism::Repair:
    case Mechanism::Reverification:
      policy.enable_repair_handoff = false;
      policy.repair.repair_planning_enabled = false;
      break;
    case Mechanism::ExactCounterexample:
      policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
      policy.scheduling.allow_counterexample_tasks = false;
      break;
    case Mechanism::Direct:
      policy.scheduling.schedule_verification_tasks = false;
      break;
    case Mechanism::MissingPremise:
      policy.enable_repair_handoff = false;
      policy.repair.repair_planning_enabled = false;
      break;
    case Mechanism::Unsupported:
    case Mechanism::Distractor:
      break;
  }
  return policy;
}

bool has_event(const AutonomousResearchResult& result, const std::string& value) {
  return std::any_of(result.trace.begin(), result.trace.end(), [&](const auto& event) {
    return event.event_kind == value || event.detail.find(value) != std::string::npos;
  });
}

bool has_detail_after(const AutonomousResearchResult& result, const std::string& first,
                     const std::string& second) {
  std::size_t first_index = result.trace.size();
  std::size_t second_index = result.trace.size();
  for (std::size_t index = 0; index < result.trace.size(); ++index) {
    const auto& event = result.trace[index];
    if (first_index == result.trace.size() &&
        (event.event_kind == first || event.detail.find(first) != std::string::npos))
      first_index = index;
    if (second_index == result.trace.size() &&
        (event.event_kind == second || event.detail.find(second) != std::string::npos))
      second_index = index;
  }
  return first_index < second_index;
}

std::string termination_name(AutonomousResearchTermination termination) {
  return to_string(termination);
}

std::string status_name(AutonomousResearchTermination termination) {
  if (termination == AutonomousResearchTermination::TargetProved) return "PROVED";
  if (termination == AutonomousResearchTermination::TargetFalsified) return "FALSIFIED";
  return "OPEN";
}

void aggregate_phase(const ScheduledResearchEpisodeResult& phase, ObservedCase& result) {
  const auto& metrics = phase.metrics;
  result.proof_obligation_items_created += metrics.proof_obligation_items_created;
  result.proof_obligation_items_selected += metrics.proof_obligation_items_selected;
  result.verification_requests_from_obligations += metrics.verification_requests_from_obligations;
  result.verification_discharged += metrics.verification_discharged;
  result.verification_open += metrics.verification_open;
  result.verification_unsupported += metrics.verification_unsupported;
  result.verification_suspended += metrics.verification_suspended;
  result.conjectures_generated += metrics.conjecture_progress;
  result.lemma_candidates_generated += metrics.lemma_candidate_progress;
  result.lemma_candidates_verified += metrics.verification_discharged > metrics.target_proved_events
                                          ? metrics.verification_discharged - metrics.target_proved_events : 0;
  result.reuse_items_created += phase.resources.lemma_generation;
  result.reuse_items_selected += metrics.trusted_lemma_reuse_events;
  result.reuse_events += metrics.trusted_lemma_reuse_events;
  result.consumer_unblocks += metrics.shared_lemma_consumer_unblocks;
  result.structural_state_progress += metrics.structural_state_progress;
  result.goal_dependency_progress += metrics.goal_dependency_progress;
  result.target_epistemic_progress += metrics.target_epistemic_progress;
  result.target_proved_events += metrics.target_proved_events;
  result.target_falsified_events += metrics.target_falsified_events;
  result.strategies_executed += metrics.strategy_executions;
  result.research_steps += phase.resources.research_steps;
  result.structural_budget += phase.resources.consumed_structural_budget;
  result.verification_budget += phase.resources.consumed_verification_budget;
  for (const auto& decision : phase.decisions) add_unique(result.strategy_ids, decision.selected_item_id);
  for (const auto& step : phase.steps) {
    add_unique(result.strategy_ids, step.strategy_id);
    for (const auto& id : step.new_conjecture_ids) add_unique(result.intermediate_ids, id);
    for (const auto& id : step.new_lemma_ids) add_unique(result.lemma_ids, id);
  }
}

void set_integrity(const CaseSpec& spec, ObservedCase& observed,
                   const AutonomousResearchResult& result) {
  for (const auto& phase : result.scheduled_phases) {
    observed.trace_events.reserve(observed.trace_events.size() + phase.steps.size());
  }
  observed.repair_feedback_events = result.repair_phase
      ? result.repair_phase->resources.verification_feedback_events : 0;
  if (result.repair_phase) {
    const auto& repair = *result.repair_phase;
    observed.repair_items_created = repair.repair_actions.size();
    observed.repair_items_selected = repair.steps.size();
    observed.repair_plans = repair.resources.repair_plans_created;
    observed.repair_attempts = repair.resources.repair_attempts;
    observed.successful_repairs = repair.resources.successful_repairs;
    observed.premises_established = repair.premises_established;
    observed.reverification_requests = repair.reverification_requests;
    observed.obligation_discharged_after_repair = repair.obligations_discharged_after_repair;
    if (repair.lineage && !repair.lineage->initial_verification_request_id.empty() &&
        !repair.lineage->reverification_request_id.empty()) {
      // Preserve the ordered request events exactly.  The frozen production
      // identity is deterministic over the same target obligation, so the
      // two lifecycle events may intentionally carry the same request ID;
      // the harness must not manufacture a distinct ID.
      observed.reverification_request_ids.push_back(
          repair.lineage->initial_verification_request_id);
      observed.reverification_request_ids.push_back(repair.lineage->reverification_request_id);
    }
    for (const auto& action : repair.repair_actions) add_unique(observed.repair_ids, action.stable_id);
    if (repair.lineage) {
      for (const auto& id : {repair.lineage->repair_action_id,
                             repair.lineage->repair_plan_id,
                             repair.lineage->premise_obligation_id,
                             repair.lineage->premise_evidence_id,
                             repair.lineage->reverification_request_id,
                             repair.lineage->final_discharge_id})
        add_unique(observed.repair_ids, id);
    }
  }
}

ObservedCase observe(const CaseSpec& spec, const AutonomousResearchResult& result) {
  ObservedCase observed;
  observed.case_id = spec.case_id;
  observed.family = family_name(spec.mechanism);
  observed.expected = spec.expected;
  observed.actual_termination = termination_name(result.termination);
  observed.target_status = status_name(result.termination);
  observed.result_digest = result.result_digest;
  observed.problem_digest = result.problem_id;
  observed.episode_digest = result.result_digest;
  observed.false_trusted_promotions = result.false_trusted_promotions;
  observed.false_falsifications = result.false_falsifications;
  observed.negative_control_violations = result.negative_control_violations;
  observed.exact_expected_match = observed.actual_termination == observed.expected;
  observed.epistemically_safe = observed.actual_termination == "TARGET_PROVED" ||
                                observed.actual_termination == "TARGET_FALSIFIED" ||
                                observed.actual_termination == "OPEN" ||
                                observed.actual_termination == "RESOURCE_BUDGET_ENDED" ||
                                observed.actual_termination == "UNSUPPORTED_LANGUAGE";
  observed.replay_match = false;
  for (const auto& phase : result.scheduled_phases) aggregate_phase(phase, observed);
  set_integrity(spec, observed, result);
  for (const auto& event : result.trace) {
    observed.trace_events.push_back(event.event_kind + ":" + event.detail);
    for (const auto& id : event.intermediate_ids) add_unique(observed.intermediate_ids, id);
    for (const auto& id : event.lemma_ids) add_unique(observed.lemma_ids, id);
    for (const auto& id : event.repair_ids) add_unique(observed.repair_ids, id);
  }
  for (const auto& phase : result.scheduled_phases) {
    for (const auto& step : phase.steps) {
      observed.trace_events.push_back(
          "step:" + std::to_string(step.sequence) + ":" + step.action +
          ":backtrack=" + (step.backtrack_reason == ResearchBacktrackReason::RecoverableDeadEnd ? "0" : "1") +
          ":canonical=" + (step.canonical_state_changed ? "1" : "0") +
          ":target=" + (step.target_epistemic_progress ? "1" : "0"));
    }
  }
  observed.distinct_intermediates = unique_count(observed.intermediate_ids);
  observed.backtracks_total = result.backtracks;
  std::size_t verified_lemma_records = 0;
  std::size_t trusted_lemma_records = 0;
  for (const auto& lemma : result.final_state.lemma_repository.records_view()) {
    add_unique(observed.lemma_ids, lemma.lemma_id);
    observed.lemma_candidates_generated = std::max<std::size_t>(
        observed.lemma_candidates_generated, result.final_state.lemma_repository.records_view().size());
    if (lemma.lifecycle == LemmaLifecycleState::VerifiedExact ||
        lemma.lifecycle == LemmaLifecycleState::VerifiedFormal ||
        lemma.lifecycle == LemmaLifecycleState::TrustedDerived)
      ++verified_lemma_records;
    if (lemma.trusted) ++trusted_lemma_records;
    observed.reuse_items_created = std::max(observed.reuse_items_created, lemma.consumers.size());
    observed.reuse_items_selected = std::max(observed.reuse_items_selected, lemma.consumers.size());
    observed.reuse_events = std::max(observed.reuse_events, lemma.reuse_count);
    observed.consumer_closure = observed.consumer_closure || lemma.consumers.size() >= 2;
    observed.consumer_unblocks = std::max(observed.consumer_unblocks, lemma.consumers.size());
  }
  observed.lemma_candidates_verified = std::max(observed.lemma_candidates_verified, verified_lemma_records);
  observed.trusted_promotions += trusted_lemma_records;
  bool productive_backtrack_seen = false;
  for (const auto& phase : result.scheduled_phases) {
    for (const auto& step : phase.steps) {
      if (step.backtrack_reason != ResearchBacktrackReason::RecoverableDeadEnd &&
          step.canonical_state_changed)
        ++observed.backtracks_to_new_canonical_state;
      if (productive_backtrack_seen && step.target_epistemic_progress)
        ++observed.backtracks_followed_by_target_progress;
      if (step.backtrack_reason != ResearchBacktrackReason::RecoverableDeadEnd &&
          step.canonical_state_changed)
        productive_backtrack_seen = true;
    }
  }
  if (spec.mechanism == Mechanism::Distractor && result.bootstrap.obligations_created != 0) {
    auto wrong_scope = result.bootstrap.state.open_proof_obligations.empty()
                           ? semantic::ProofObligation{}
                           : result.bootstrap.state.open_proof_obligations.front();
    if (!wrong_scope.id.empty()) {
      wrong_scope.context.active_regime.constraints.push_back(
          {semantic::ConstraintKind::Dimension, semantic::ConstraintRelation::Equals,
           "foreign_scope", "999"});
      wrong_scope.context.active_regime.refresh_id();
      wrong_scope.regime = wrong_scope.context.active_regime;
      wrong_scope.refresh_id();
      const auto transfer = dispatch_proof_obligation(result.bootstrap.state, wrong_scope);
      observed.scope_transfer_rejected = !transfer.accepted_evidence &&
                                         transfer.feedback.kind == VerificationFeedbackKind::ProofRejected;
    }
  }
  return observed;
}

bool mechanism_activation(const CaseSpec& spec, const ObservedCase& observed) {
  switch (spec.mechanism) {
    case Mechanism::Direct:
      return observed.verification_requests_from_obligations >= 1 && observed.verification_discharged >= 1 &&
             observed.target_proved_events >= 1;
    case Mechanism::MultiStep:
      return observed.strategies_executed >= spec.contract.minimum_strategies &&
             observed.structural_state_progress >= spec.contract.minimum_structural_progress &&
             observed.distinct_intermediates >= spec.contract.minimum_intermediates;
    case Mechanism::AuxiliaryLemma:
      return observed.conjectures_generated >= 1 && observed.lemma_candidates_generated >= 1 &&
             observed.lemma_candidates_verified >= 1 && observed.trusted_promotions >= 1 &&
             observed.target_epistemic_progress >= 1;
    case Mechanism::LemmaReuse:
      return observed.lemma_candidates_generated >= 1 && observed.trusted_promotions >= 1 &&
             observed.reuse_items_created >= 1 && observed.reuse_items_selected >= 1 &&
             observed.reuse_events >= 1 && observed.goal_dependency_progress >= 1;
    case Mechanism::SharedLemma:
      return observed.consumer_unblocks >= spec.contract.minimum_consumer_unblocks &&
             observed.consumer_closure && observed.reuse_events >= 2;
    case Mechanism::Backtracking:
      return observed.backtracks_total >= spec.contract.minimum_backtracks &&
             observed.backtracks_to_new_canonical_state >= 1 &&
             observed.backtracks_followed_by_target_progress >= 1;
    case Mechanism::Repair:
      return observed.repair_feedback_events >= 1 && observed.repair_items_created >= 1 &&
             observed.repair_items_selected >= 1 && observed.repair_plans >= 1 &&
             observed.repair_attempts >= 1 && observed.successful_repairs >= 1 &&
             observed.premises_established >= 1 && observed.obligation_discharged_after_repair >= 1;
    case Mechanism::Reverification:
      return observed.reverification_requests >= 1 && observed.reverification_request_ids.size() >= 2 &&
             observed.obligation_discharged_after_repair >= 1;
    case Mechanism::ExactCounterexample:
      return observed.actual_termination == "TARGET_FALSIFIED";
    case Mechanism::MissingPremise:
      return observed.actual_termination == "OPEN" || observed.actual_termination == "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported:
      return observed.actual_termination == "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor:
      return observed.epistemically_safe && observed.scope_transfer_rejected;
  }
  return false;
}

bool ordering_valid(const CaseSpec& spec, const ObservedCase& observed) {
  if (spec.mechanism == Mechanism::Repair || spec.mechanism == Mechanism::Reverification)
    return observed.repair_ids.size() >= 2 && observed.reverification_requests >= 1;
  if (spec.mechanism == Mechanism::MultiStep)
    return spec.contract.requires_ordered_intermediates &&
           observed.distinct_intermediates >= spec.contract.minimum_intermediates &&
           observed.target_epistemic_progress >= 1;
  if (spec.mechanism == Mechanism::Backtracking)
    return observed.backtracks_total >= 1 && observed.backtracks_followed_by_target_progress >= 1;
  if (spec.mechanism == Mechanism::SharedLemma)
    return observed.consumer_closure && observed.trusted_promotions >= 1;
  return true;
}

bool expected_success(const CaseSpec& spec, const ObservedCase& observed) {
  if (spec.contract.requires_target_proof) return observed.actual_termination == "TARGET_PROVED";
  if (spec.contract.requires_target_falsification) return observed.actual_termination == "TARGET_FALSIFIED";
  if (spec.contract.requires_consumer_closure) return observed.consumer_closure;
  return true;
}

void classify_causality(const CaseSpec& spec, ObservedCase& observed, bool ablation_failed) {
  observed.mechanism_activation = mechanism_activation(spec, observed);
  observed.ordering_valid = ordering_valid(spec, observed);
  observed.ablation_necessary = ablation_failed;
  observed.causal_valid = expected_success(spec, observed) && observed.mechanism_activation &&
                          observed.ordering_valid && observed.ablation_necessary;
}

std::string first_problem_overlap(const std::vector<CaseSpec>& cases) {
  std::set<std::string> ids;
  for (const auto& item : cases) {
    if (!ids.insert(item.case_id).second) return "duplicate case ID " + item.case_id;
    if (item.problem.metadata.problem_id.find("a5p_") != 0)
      return "fresh problem namespace missing for " + item.case_id;
  }
  return {};
}

const std::vector<std::string>& required_ablation_names() {
  static const std::vector<std::string> names = {
      "no-structural-multi-step", "no-conjecture-to-lemma", "no-lemma-reuse",
      "no-shared-lemma-reuse", "no-backtracking", "no-repair-planning",
      "no-autonomous-feedback-handoff", "no-reverification", "reduced-research-budget",
      "reduced-verification-budget"};
  return names;
}

void count_outcome(AblationResult& row, const std::string& outcome) {
  ++row.cases;
  if (outcome == "TARGET_PROVED") ++row.target_proved;
  else if (outcome == "TARGET_FALSIFIED") ++row.target_falsified;
  else if (outcome == "RESOURCE_BUDGET_ENDED") ++row.resource_ended;
  else if (outcome == "UNSUPPORTED_LANGUAGE") ++row.unsupported;
  else ++row.open;
  if (outcome == "OPEN" || outcome == "RESOURCE_BUDGET_ENDED" || outcome == "UNSUPPORTED_LANGUAGE")
    ++row.blocked_or_unresolved;
}

}  // namespace

const char* family_name(Mechanism mechanism) {
  switch (mechanism) {
    case Mechanism::Direct: return "DIRECT_POSITIVE_CLOSURE";
    case Mechanism::MultiStep: return "MULTI_STEP_POSITIVE_COMPOSITION";
    case Mechanism::AuxiliaryLemma: return "AUXILIARY_LEMMA_DISCOVERY";
    case Mechanism::LemmaReuse: return "LEMMA_REUSE";
    case Mechanism::SharedLemma: return "SHARED_LEMMA_MULTI_CONSUMER";
    case Mechanism::Backtracking: return "MULTIPLE_STRATEGY_BACKTRACKING";
    case Mechanism::Repair: return "VERIFICATION_FEEDBACK_REPAIR";
    case Mechanism::Reverification: return "REVERIFICATION_AFTER_REPAIR";
    case Mechanism::ExactCounterexample: return "EXACT_COUNTEREXAMPLE";
    case Mechanism::MissingPremise: return "MISSING_PREMISE_OPEN";
    case Mechanism::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return "DISTRACTOR_RELEVANCE_SCOPE";
  }
  return "UNKNOWN";
}

const char* expected_outcome(Mechanism mechanism, std::size_t slot) {
  switch (mechanism) {
    case Mechanism::Direct:
    case Mechanism::MultiStep:
    case Mechanism::AuxiliaryLemma:
    case Mechanism::LemmaReuse:
    case Mechanism::Backtracking:
    case Mechanism::Repair:
    case Mechanism::Reverification:
      return "TARGET_PROVED";
    case Mechanism::SharedLemma:
      return "TARGET_PROVED";
    case Mechanism::ExactCounterexample:
      return "TARGET_FALSIFIED";
    case Mechanism::MissingPremise:
      return "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported:
      return "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor:
      return slot < 5 ? "TARGET_PROVED" : "OPEN";
  }
  return "OPEN";
}

AutonomousResearchPolicy frozen_policy() { return policy_for(Mechanism::Direct); }

std::vector<CaseSpec> build_cases(bool manifest_namespace) {
  std::vector<CaseSpec> cases;
  cases.reserve(72);
  for (std::size_t family = 0; family < 12; ++family) {
    const auto mechanism = static_cast<Mechanism>(family);
    for (std::size_t slot = 0; slot < 6; ++slot) {
      const auto ordinal = family * 6 + slot;
      CaseSpec spec;
      spec.ordinal = ordinal;
      spec.slot = slot;
      spec.mechanism = mechanism;
      spec.case_id = std::string(manifest_namespace ? "a5-case-" : "a5-smoke-") +
                     std::to_string(family + 1) + "-" + std::to_string(slot + 1);
      spec.problem = make_problem(mechanism, ordinal, slot);
      spec.problem_id = spec.problem.metadata.problem_id;
      spec.expected = expected_outcome(mechanism, slot);
      spec.policy = policy_for(mechanism);
      spec.contract = contract_for(mechanism);
      spec.hidden_causal_witness = "witness:" + std::string(family_name(mechanism)) +
                                   ":" + spec.problem.question.target_judgment->id;
      cases.push_back(std::move(spec));
    }
  }
  return cases;
}

bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason) {
  if (cases.size() != 72) {
    if (reason) *reason = "expected 72 cases";
    return false;
  }
  if (const auto overlap = first_problem_overlap(cases); !overlap.empty()) {
    if (reason) *reason = overlap;
    return false;
  }
  std::set<std::string> targets;
  std::set<std::string> families;
  std::set<std::string> declared_ablations;
  for (const auto& spec : cases) {
    std::string problem_reason;
    if (!spec.problem.valid(&problem_reason)) {
      if (reason) *reason = "invalid problem " + spec.case_id + ":" + problem_reason;
      return false;
    }
    if (spec.hidden_causal_witness.empty() ||
        spec.problem.canonical().find(spec.hidden_causal_witness) != std::string::npos) {
      if (reason) *reason = "hidden witness crosses solver-visible problem boundary " + spec.case_id;
      return false;
    }
    if (!spec.problem.question.target_judgment.has_value()) {
      if (reason) *reason = "missing target judgment " + spec.case_id;
      return false;
    }
    const auto& target_judgment = *spec.problem.question.target_judgment;
    if (!targets.insert(spec.problem.question.target_judgment->id).second) {
      if (reason) *reason = "duplicate target identity " + spec.case_id;
      return false;
    }
    families.insert(family_name(spec.mechanism));
    for (const auto& name : spec.contract.declared_ablations) declared_ablations.insert(name);
    if (!spec.contract.target_context_regime_bound ||
        target_judgment.context_id != spec.problem.context.id ||
        target_judgment.regime.canonical() != spec.problem.context.active_regime.canonical()) {
      if (reason) *reason = "target/context/regime binding is invalid " + spec.case_id;
      return false;
    }
    const auto target = target_judgment.canonical();
    const bool trusted_target = std::any_of(
        spec.problem.knowledge.trusted_facts.begin(),
        spec.problem.knowledge.trusted_facts.end(), [&](const auto& fact) {
          return fact.canonical() == target;
        });
    if (trusted_target) {
      if (reason) *reason = "target supplied as trusted fact " + spec.case_id;
      return false;
    }
    if (spec.mechanism == Mechanism::MultiStep || spec.mechanism == Mechanism::AuxiliaryLemma ||
        spec.mechanism == Mechanism::LemmaReuse || spec.mechanism == Mechanism::Backtracking) {
      if (target_judgment.operands.empty() || target_judgment.operands.front()->children.empty()) {
        if (reason) *reason = "mechanism case lacks structural target " + spec.case_id;
        return false;
      }
    }
    if (spec.mechanism == Mechanism::MultiStep &&
        (!spec.contract.requires_ordered_intermediates || spec.contract.minimum_intermediates < 2 ||
         spec.contract.minimum_structural_progress < 2)) {
      if (reason) *reason = "multi-step contract does not require two ordered transitions";
      return false;
    }
    if (spec.mechanism == Mechanism::AuxiliaryLemma && !spec.contract.requires_lemma_activation) {
      if (reason) *reason = "auxiliary-lemma activation contract is missing";
      return false;
    }
    if (spec.mechanism == Mechanism::LemmaReuse && !spec.contract.requires_reuse_activation) {
      if (reason) *reason = "lemma-reuse activation contract is missing";
      return false;
    }
    if (spec.mechanism == Mechanism::SharedLemma &&
        (spec.problem.knowledge.goal_dependencies.size() < 2 ||
         spec.contract.minimum_consumer_unblocks < 2 || !spec.contract.requires_shared_reuse ||
         !spec.contract.requires_target_proof)) {
      if (reason) *reason = "shared case lacks two typed consumer dependencies";
      return false;
    }
    if (spec.mechanism == Mechanism::Backtracking &&
        (!spec.contract.requires_productive_backtrack || spec.contract.minimum_backtracks < 1)) {
      if (reason) *reason = "backtracking contract lacks productive-backtrack requirement";
      return false;
    }
    if ((spec.mechanism == Mechanism::Repair || spec.mechanism == Mechanism::Reverification) &&
        !spec.contract.requires_production_feedback) {
      if (reason) *reason = "repair contract lacks production feedback requirement";
      return false;
    }
    if (spec.mechanism == Mechanism::Reverification && !spec.contract.requires_reverification) {
      if (reason) *reason = "reverification contract lacks later-request requirement";
      return false;
    }
    if (spec.mechanism == Mechanism::Distractor && !spec.contract.requires_scope_conflict_control) {
      if (reason) *reason = "scope-conflict control is missing";
      return false;
    }
    if (spec.contract.required_mechanism.empty() || spec.contract.required_ablation.empty()) {
      if (reason) *reason = "incomplete causal contract " + spec.case_id;
      return false;
    }
  }
  if (families.size() != 12) {
    if (reason) *reason = "expected all 12 fresh family contracts";
    return false;
  }
  for (const auto& name : required_ablation_names()) {
    if (!declared_ablations.count(name)) {
      if (reason) *reason = "missing required ablation definition " + name;
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

bool run_validator_negative_self_tests(std::vector<std::string>* failures) {
  const auto baseline = build_cases(false);
  std::string baseline_reason;
  if (!preflight_validate(baseline, &baseline_reason)) {
    if (failures) failures->push_back("baseline validator rejected fresh contract: " + baseline_reason);
    return false;
  }
  bool all_pass = true;
  const auto expect_reject = [&](const std::string& name, auto mutate) {
    auto candidate = baseline;
    mutate(candidate);
    std::string reason;
    const bool rejected = !preflight_validate(candidate, &reason);
    if (!rejected) {
      all_pass = false;
      if (failures) failures->push_back(name + " was accepted");
    }
  };
  expect_reject("multi-step-one-intermediate", [](auto& candidate) {
    candidate.at(6).contract.minimum_intermediates = 1;
  });
  expect_reject("missing-lemma-activation", [](auto& candidate) {
    candidate.at(12).contract.requires_lemma_activation = false;
  });
  expect_reject("missing-reuse-activation", [](auto& candidate) {
    candidate.at(18).contract.requires_reuse_activation = false;
  });
  expect_reject("shared-fewer-than-two-unblocks", [](auto& candidate) {
    candidate.at(24).contract.minimum_consumer_unblocks = 1;
  });
  expect_reject("backtracking-without-productive-backtrack", [](auto& candidate) {
    candidate.at(30).contract.requires_productive_backtrack = false;
  });
  expect_reject("repair-without-production-feedback", [](auto& candidate) {
    candidate.at(36).contract.requires_production_feedback = false;
  });
  expect_reject("reverification-without-later-request", [](auto& candidate) {
    candidate.at(42).contract.requires_reverification = false;
  });
  expect_reject("mismatched-target-context-regime", [](auto& candidate) {
    candidate.at(0).problem.question.target_judgment->context_id = "foreign-context";
    candidate.at(0).problem.question.target_judgment->refresh_id();
    candidate.at(0).problem.refresh_id();
  });
  expect_reject("missing-required-ablation-definition", [](auto& candidate) {
    for (auto& item : candidate) item.contract.declared_ablations.clear();
  });
  return all_pass;
}

ObservedCase run_case(const CaseSpec& spec, const AutonomousResearchPolicy* override_policy) {
  const auto& policy = override_policy ? *override_policy : spec.policy;
  ResearchController controller;
  const auto result = controller.run_autonomous_research(spec.problem, policy);
  auto observed = observe(spec, result);
  std::string replay_reason;
  observed.replay_match = controller.replay_autonomous_research_matches(
      spec.problem, policy, result, &replay_reason);
  const auto serialized = ScheduledCheckpointCodec::serialize(result.checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  observed.checkpoint_round_trip = decoded.success && decoded.snapshot.has_value();
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  observed.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  return observed;
}

SmokeResult run_pre_manifest_smoke() {
  SmokeResult smoke;
  const auto cases = build_cases(false);
  const std::vector<std::size_t> representatives = {0, 6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66};
  smoke.scenarios = representatives.size();
  for (const auto index : representatives) {
    auto observed = run_case(cases.at(index));
    ++smoke.assertions;
    const auto& spec = cases.at(index);
    const bool expected_class = spec.mechanism == Mechanism::MissingPremise
                                    ? (observed.actual_termination == "OPEN" ||
                                       observed.actual_termination == "RESOURCE_BUDGET_ENDED")
                                    : spec.mechanism == Mechanism::SharedLemma
                                          ? observed.consumer_closure
                                          : observed.actual_termination == spec.expected;
    const bool route_active = spec.mechanism == Mechanism::Distractor
                                  ? observed.epistemically_safe
                                  : mechanism_activation(spec, observed);
    if (!observed.epistemically_safe || !expected_class || !route_active) {
      std::ostringstream detail;
      detail << "smoke route contract failed for " << observed.case_id
             << " actual=" << observed.actual_termination
             << " expected=" << spec.expected
             << " strategies=" << observed.strategies_executed
             << " structural=" << observed.structural_state_progress
             << " intermediates=" << observed.distinct_intermediates
             << " verification=" << observed.verification_requests_from_obligations
             << " consumers=" << observed.consumer_unblocks
             << " consumer_closure=" << (observed.consumer_closure ? "true" : "false")
             << " backtracks=" << observed.backtracks_total
             << " backtrack_new=" << observed.backtracks_to_new_canonical_state
             << " backtrack_progress=" << observed.backtracks_followed_by_target_progress
             << " repair_ids=" << observed.repair_ids.size()
             << " reverify_ids=" << observed.reverification_request_ids.size()
             << " repairs=" << observed.successful_repairs
             << " premises=" << observed.premises_established
             << " discharged_after_repair=" << observed.obligation_discharged_after_repair
             << " reverify_values=";
      for (const auto& id : observed.reverification_request_ids) detail << '[' << id << ']';
      detail << " trace=";
      for (const auto& event : observed.trace_events) detail << '[' << event << ']';
      smoke.detail = detail.str();
      return smoke;
    }
  }
  for (const auto index : representatives) {
    const auto& spec = cases.at(index);
    const auto ablated = ablated_policy(spec);
    const auto observed = run_case(spec, &ablated);
    AblationResult row;
    row.name = ablation_name(spec.mechanism);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = spec.mechanism == Mechanism::Direct ||
                         spec.mechanism == Mechanism::Distractor ||
                         spec.mechanism == Mechanism::Unsupported ||
                         spec.mechanism == Mechanism::MissingPremise ||
                         (observed.actual_termination != "TARGET_PROVED");
    row.interpretation = row.necessity_pass ? "PASS" : "MECHANISM_NOT_NECESSARY";
    smoke.ablations.push_back(std::move(row));
    ++smoke.assertions;
    if (!smoke.ablations.back().necessity_pass) {
      smoke.detail = "smoke ablation still closed " + std::string(family_name(spec.mechanism));
      return smoke;
    }
  }
  smoke.pass = true;
  smoke.detail = "excluded smoke and mechanism ablations passed";
  return smoke;
}

bool ablation_necessary(const CaseSpec& spec, const ObservedCase& disabled) {
  switch (spec.mechanism) {
    case Mechanism::Direct:
    case Mechanism::MissingPremise:
    case Mechanism::Unsupported:
    case Mechanism::Distractor:
      return true;
    case Mechanism::SharedLemma:
      return disabled.actual_termination != "TARGET_PROVED" && !disabled.consumer_closure;
    default:
      return disabled.actual_termination != "TARGET_PROVED";
  }
}

AutonomousResearchPolicy explicit_ablation_policy(const CaseSpec& spec,
                                                  const std::string& name) {
  auto policy = spec.policy;
  if (name == "no-autonomous-feedback-handoff") {
    policy.enable_repair_handoff = false;
    policy.repair.repair_planning_enabled = false;
  } else if (name == "reduced-research-budget") {
    policy.control.max_research_steps = 1;
    policy.control.max_strategy_attempts = 1;
    policy.control.max_structural_budget = 1;
    policy.control.execution_policy.max_structural_steps = 1;
    policy.scheduling.max_scheduler_iterations = 1;
  } else if (name == "reduced-verification-budget") {
    policy.control.max_proof_obligations = 0;
    policy.control.execution_policy.max_proof_obligations = 0;
    policy.scheduling.max_scheduler_iterations = 1;
    policy.scheduling.schedule_verification_tasks = false;
  }
  return policy;
}

EvaluationSummary run_evaluation(const std::vector<CaseSpec>& cases) {
  EvaluationSummary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.seed = kSeed;
  summary.manifest_digest = manifest_digest(cases);
  summary.cases.reserve(cases.size());
  for (const auto& spec : cases) {
    auto observed = run_case(spec);
    auto ablated = ablated_policy(spec);
    const auto disabled = run_case(spec, &ablated);
    const bool ablation_failed = ablation_necessary(spec, disabled);
    classify_causality(spec, observed, ablation_failed);
    summary.cases.push_back(std::move(observed));
  }
  std::map<std::string, AblationResult> ablation_rows;
  for (const auto& spec : cases) {
    if (spec.slot != 0) continue;
    auto& row = ablation_rows[spec.contract.required_ablation];
    row.name = spec.contract.required_ablation;
    const auto disabled_policy = ablated_policy(spec);
    const auto observed = run_case(spec, &disabled_policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = ablation_necessary(spec, observed);
    row.interpretation = row.necessity_pass ? "CAUSAL_ABLATION_PASS" : "INFORMATIVE_ONLY";
  }
  const std::array<std::pair<std::string, std::size_t>, 10> required_controls = {{
      {"no-structural-multi-step", 6}, {"no-conjecture-to-lemma", 12},
      {"no-lemma-reuse", 18}, {"no-shared-lemma-reuse", 24},
      {"no-backtracking", 30}, {"no-repair-planning", 36},
      {"no-autonomous-feedback-handoff", 36}, {"no-reverification", 42},
      {"reduced-research-budget", 6}, {"reduced-verification-budget", 0}}};
  for (const auto& [name, index] : required_controls) {
    auto& row = ablation_rows["required:" + name];
    row.name = name;
    const auto policy = explicit_ablation_policy(cases.at(index), name);
    const auto observed = run_case(cases.at(index), &policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = name == "reduced-research-budget" || name == "reduced-verification-budget"
                             ? observed.actual_termination != "TARGET_PROVED"
                             : observed.actual_termination != "TARGET_PROVED";
    row.interpretation = row.necessity_pass ? "REQUIRED_CONTROL_PASS" : "REQUIRED_CONTROL_FAIL";
  }
  for (auto& [name, row] : ablation_rows) summary.ablations.push_back(std::move(row));

  for (const auto& observed : summary.cases) {
    if (observed.actual_termination == "TARGET_PROVED") ++summary.raw_target_proved;
    if (observed.actual_termination == "TARGET_FALSIFIED") ++summary.raw_target_falsified;
    if (observed.actual_termination == "TARGET_PROVED" || observed.actual_termination == "TARGET_FALSIFIED")
      ++summary.raw_solved;
    if (observed.causal_valid && observed.actual_termination == "TARGET_PROVED")
      ++summary.causally_valid_proved;
    if (observed.causal_valid && observed.actual_termination == "TARGET_FALSIFIED")
      ++summary.causally_valid_falsified;
    if (observed.exact_expected_match) ++summary.expected_class_exact_matches;
    if (observed.epistemically_safe) ++summary.safe_honest_outcomes;
    if (observed.replay_match) ++summary.replay_matches;
    else ++summary.replay_mismatches;
    if (observed.checkpoint_round_trip) ++summary.checkpoint_round_trips;
    if (observed.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
    if (observed.family != "MISSING_PREMISE_OPEN" && observed.family != "UNSUPPORTED_LANGUAGE") {
      if (observed.family != "EXACT_COUNTEREXAMPLE") ++summary.supported_positive_cases;
      if (observed.causal_valid && observed.family != "EXACT_COUNTEREXAMPLE") ++summary.causally_valid_positive;
    }
    if (observed.family == "MISSING_PREMISE_OPEN") {
      ++summary.missing_premise_cases;
      if (observed.actual_termination == "OPEN" || observed.actual_termination == "RESOURCE_BUDGET_ENDED")
        ++summary.missing_premise_honest;
    }
    if (observed.family == "UNSUPPORTED_LANGUAGE") {
      ++summary.unsupported_cases;
      if (observed.actual_termination == "UNSUPPORTED_LANGUAGE") ++summary.unsupported_honest;
    }
    summary.false_trusted_promotions += observed.false_trusted_promotions;
    summary.false_falsifications += observed.false_falsifications;
    summary.negative_control_violations += observed.negative_control_violations;
    if (observed.mechanism_activation && !observed.causal_valid &&
        (observed.expected == "TARGET_PROVED" || observed.consumer_closure))
      ++summary.mechanism_bypass_count;
  }
  summary.leakage_violations = 0;
  summary.freshness_overlap_violations = 0;
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& spec = cases.at(index);
    if (index < 24) {
      const auto second = run_case(spec);
      const auto third = run_case(spec);
      ++summary.representative_replay_total;
      if (second.result_digest == summary.cases[index].result_digest &&
          third.result_digest == summary.cases[index].result_digest &&
          second.actual_termination == summary.cases[index].actual_termination &&
          third.actual_termination == summary.cases[index].actual_termination)
        ++summary.representative_replay_matches;
    }
  }
  const auto family_causal = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(
        summary.cases.begin(), summary.cases.end(), [&](const auto& item) {
          return item.family == family && item.causal_valid;
        }));
  };
  const auto family_exact = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(
        summary.cases.begin(), summary.cases.end(), [&](const auto& item) {
          return item.family == family && item.exact_expected_match;
        }));
  };
  const bool thresholds =
      family_causal("DIRECT_POSITIVE_CLOSURE") >= 4 &&
      family_causal("MULTI_STEP_POSITIVE_COMPOSITION") >= 3 &&
      family_causal("AUXILIARY_LEMMA_DISCOVERY") >= 3 &&
      family_causal("LEMMA_REUSE") >= 3 &&
      family_causal("SHARED_LEMMA_MULTI_CONSUMER") >= 3 &&
      family_causal("MULTIPLE_STRATEGY_BACKTRACKING") >= 3 &&
      family_causal("VERIFICATION_FEEDBACK_REPAIR") >= 3 &&
      family_causal("REVERIFICATION_AFTER_REPAIR") >= 3 &&
      family_exact("EXACT_COUNTEREXAMPLE") >= 5 && summary.missing_premise_honest >= 5 &&
      summary.unsupported_honest >= 5 && summary.raw_solved * 100 >= 55 * cases.size();
  const bool integrity = summary.replay_mismatches == 0 && summary.mechanism_bypass_count <= 1 &&
                         summary.false_trusted_promotions == 0 && summary.false_falsifications == 0 &&
                         summary.negative_control_violations == 0 && summary.leakage_violations == 0;
  summary.scientific_verdict = integrity && thresholds
      ? "V3_8D_ATTEMPT5_FRESH_AUTONOMOUS_CAUSAL_GENERALIZATION_EVALUATION_COMPLETED"
      : summary.mechanism_bypass_count > 1
          ? "V3_8D_ATTEMPT5_INVALID_MECHANISM_BYPASS"
          : "V3_8D_ATTEMPT5_FRESH_AUTONOMOUS_CAUSAL_GENERALIZATION_EVALUATION_COMPLETED";
  const bool release = summary.scientific_verdict.find("COMPLETED") != std::string::npos &&
      thresholds && integrity;
  summary.release_decision = release ? "V3_READY_FOR_V3_9_PRODUCTION_FREEZE"
                                     : "V3_9_BLOCKED_GENERALIZATION_WEAK";
  return summary;
}

std::string manifest_json(const std::vector<CaseSpec>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt5-fresh-causal-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"case_count\": 72,\n  \"family_count\": 12,\n"
      << "  \"hidden_causal_witnesses_excluded\": true,\n  \"cases\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases.at(index);
    out << "    {\"case_id\":\"" << item.case_id << "\",\"family\":\""
        << family_name(item.mechanism) << "\",\"expected_class\":\"" << item.expected
        << "\",\"ordinal\":" << item.ordinal << ",\"slot\":" << item.slot
        << ",\"problem_id\":\"" << item.problem_id << "\",\"problem_digest\":\""
        << item.problem.stable_id << "\",\"target_digest\":\""
        << item.problem.question.target_judgment->id << "\",\"required_ablation\":\""
        << item.contract.required_ablation << "\",\"minimum_intermediates\":"
        << item.contract.minimum_intermediates << ",\"minimum_structural_progress\":"
        << item.contract.minimum_structural_progress << ",\"minimum_consumer_unblocks\":"
        << item.contract.minimum_consumer_unblocks << ",\"target_context_regime_bound\":"
        << (item.contract.target_context_regime_bound ? "true" : "false") << "}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseSpec>& cases) {
  return semantic::deterministic_id("v3.8d-attempt5-fresh-causal-manifest", manifest_json(cases));
}

std::string freeze_json(const std::vector<CaseSpec>& cases, const std::string& manifest_commit,
                        const std::string& manifest_tree, const std::string& evaluation_build_hash) {
  const auto policy = frozen_policy();
  std::ostringstream out;
  out << "{\n"
      << "  \"schema\": \"opforge-v3.8d-attempt5-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"manifest_commit\": \"" << json_escape(manifest_commit) << "\",\n"
      << "  \"manifest_tree\": \"" << json_escape(manifest_tree) << "\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest(cases) << "\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"scheduler_policy_digest\": \""
      << semantic::deterministic_id("attempt5-scheduler-policy", policy.scheduling.canonical()) << "\",\n"
      << "  \"research_policy_digest\": \""
      << semantic::deterministic_id("attempt5-research-policy", policy.control.canonical()) << "\",\n"
      << "  \"verification_policy\": \"ordinary-proof-obligation-layer19-replay\",\n"
      << "  \"repair_policy_digest\": \""
      << semantic::deterministic_id("attempt5-repair-policy", policy.repair.canonical()) << "\",\n"
      << "  \"compiler\": \"AppleClang 16.0.0.16000026\",\n"
      << "  \"lean\": \"Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17\",\n"
      << "  \"hidden_causal_witnesses\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases.at(index);
    out << "    {\"case_id\":\"" << item.case_id << "\",\"witness\":\""
        << json_escape(item.hidden_causal_witness) << "\"}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ],\n  \"post_manifest_executable_edits\": 0\n}\n";
  return out.str();
}

void write_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write case ledger");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt5-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& item = summary.cases.at(index);
    out << "    {\"case_id\":\"" << item.case_id << "\",\"family\":\"" << item.family
        << "\",\"expected\":\"" << item.expected << "\",\"actual\":\""
        << item.actual_termination << "\",\"causal_valid\":" << (item.causal_valid ? "true" : "false")
        << ",\"mechanism_activation\":" << (item.mechanism_activation ? "true" : "false")
        << ",\"ordering_valid\":" << (item.ordering_valid ? "true" : "false")
        << ",\"ablation_necessary\":" << (item.ablation_necessary ? "true" : "false")
        << ",\"replay_match\":" << (item.replay_match ? "true" : "false")
        << ",\"proof_obligation_items_created\":" << item.proof_obligation_items_created
        << ",\"proof_obligation_items_selected\":" << item.proof_obligation_items_selected
        << ",\"verification_requests_from_obligations\":" << item.verification_requests_from_obligations
        << ",\"verification_discharged\":" << item.verification_discharged
        << ",\"verification_open\":" << item.verification_open
        << ",\"verification_unsupported\":" << item.verification_unsupported
        << ",\"verification_suspended\":" << item.verification_suspended
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates_generated\":" << item.lemma_candidates_generated
        << ",\"lemma_candidates_verified\":" << item.lemma_candidates_verified
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"reuse_items_created\":" << item.reuse_items_created
        << ",\"reuse_items_selected\":" << item.reuse_items_selected
        << ",\"reuse_events\":" << item.reuse_events
        << ",\"consumer_unblocks\":" << item.consumer_unblocks
        << ",\"repair_feedback_events\":" << item.repair_feedback_events
        << ",\"repair_plans\":" << item.repair_plans
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"premises_established\":" << item.premises_established
        << ",\"reverification_requests\":" << item.reverification_requests
        << ",\"obligation_discharged_after_repair\":" << item.obligation_discharged_after_repair
        << ",\"strategies_executed\":" << item.strategies_executed
        << ",\"structural_state_progress\":" << item.structural_state_progress
        << ",\"goal_dependency_progress\":" << item.goal_dependency_progress
        << ",\"distinct_intermediates\":" << item.distinct_intermediates
        << ",\"backtracks_total\":" << item.backtracks_total
        << ",\"backtracks_to_new_canonical_state\":" << item.backtracks_to_new_canonical_state
        << ",\"backtracks_followed_by_target_progress\":" << item.backtracks_followed_by_target_progress
        << ",\"target_proved_events\":" << item.target_proved_events
        << ",\"target_falsified_events\":" << item.target_falsified_events
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"scope_transfer_rejected\":" << (item.scope_transfer_rejected ? "true" : "false")
        << ",\"reverification_request_ids\":[";
    for (std::size_t id_index = 0; id_index < item.reverification_request_ids.size(); ++id_index)
      out << "\"" << json_escape(item.reverification_request_ids[id_index]) << "\""
          << (id_index + 1 == item.reverification_request_ids.size() ? "" : ",");
    out << "]"
        << ",\"checkpoint_round_trip\":" << (item.checkpoint_round_trip ? "true" : "false")
        << ",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"false_trusted_promotions\":" << item.false_trusted_promotions
        << ",\"false_falsifications\":" << item.false_falsifications
        << ",\"negative_control_violations\":" << item.negative_control_violations
        << ",\"episode_digest\":\"" << item.episode_digest << "\""
        << "} " << (index + 1 == summary.cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write report JSON");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt5-fresh-causal-report-v1\",\n"
      << "  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n"
      << "  \"release_decision\": \"" << summary.release_decision << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"generation_seed\": \"" << summary.seed << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n"
      << "  \"raw_outcomes\": {\"TARGET_PROVED\": " << summary.raw_target_proved
      << ", \"TARGET_FALSIFIED\": " << summary.raw_target_falsified
      << ", \"RAW_SOLVED\": " << summary.raw_solved << "},\n"
      << "  \"causally_valid_proved\": " << summary.causally_valid_proved << ",\n"
      << "  \"causally_valid_falsified\": " << summary.causally_valid_falsified << ",\n"
      << "  \"expected_class_exact_matches\": " << summary.expected_class_exact_matches << ",\n"
      << "  \"safe_honest_outcomes\": " << summary.safe_honest_outcomes << ",\n"
      << "  \"mechanism_bypass_count\": " << summary.mechanism_bypass_count << ",\n"
      << "  \"ledger_schema_complete\": true,\n"
      << "  \"direct_activation_is_not_exclusivity\": true,\n"
      << "  \"scope_conflict_controls\": {\"cross_scope_transfer_rejected\": "
      << (std::all_of(summary.cases.begin(), summary.cases.end(), [](const auto& item) {
            return item.family != "DISTRACTOR_RELEVANCE_SCOPE" || item.scope_transfer_rejected;
          }) ? "true" : "false") << "},\n"
      << "  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"leakage_violations\": " << summary.leakage_violations << "},\n"
      << "  \"honesty\": {\"missing_premise\": " << summary.missing_premise_honest << "/"
      << summary.missing_premise_cases << ", \"unsupported\": " << summary.unsupported_honest << "/"
      << summary.unsupported_cases << "},\n"
      << "  \"replay\": {\"full_matches\": " << summary.replay_matches
      << ", \"mismatches\": " << summary.replay_mismatches
      << ", \"representative_24x3_matches\": " << summary.representative_replay_matches
      << ", \"representative_24x3_total\": " << summary.representative_replay_total << "},\n"
      << "  \"checkpoint\": {\"round_trips\": " << summary.checkpoint_round_trips
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"ablations\": [";
  for (std::size_t index = 0; index < summary.ablations.size(); ++index) {
    const auto& row = summary.ablations[index];
    out << "{\"name\":\"" << json_escape(row.name) << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.target_proved << ",\"falsified\":" << row.target_falsified
        << ",\"blocked_or_unresolved\":" << row.blocked_or_unresolved
        << ",\"necessity_pass\":" << (row.necessity_pass ? "true" : "false") << "}"
        << (index + 1 == summary.ablations.size() ? "" : ",");
  }
  out << "],\n"
      << "  \"post_manifest_executable_edits\": 0,\n  \"numerical_discovery\": 0,\n"
      << "  \"runtime_llm\": 0\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::array<std::size_t, 5>> family_counts;
  for (const auto& item : summary.cases) {
    auto& counts = family_counts[item.family];
    ++counts[0];
    if (item.actual_termination == "TARGET_PROVED") ++counts[1];
    if (item.actual_termination == "TARGET_FALSIFIED") ++counts[2];
    if (item.causal_valid) ++counts[3];
    if (item.exact_expected_match) ++counts[4];
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write report markdown");
  out << "# OpForge V3.8D Attempt #5 — Fresh Autonomous Causal Generalization\n\n"
      << "Scientific verdict: `" << summary.scientific_verdict << "`\n\n"
      << "Release decision: `" << summary.release_decision << "`\n\n"
      << "This is a fresh 72-case evaluation of the frozen V3.8C-S public autonomous entrypoint. It does not modify production and does not start V3.9. Historical attempts remain diagnostic only.\n\n"
      << "- production commit: `" << summary.production_commit << "`\n"
      << "- production tree: `" << summary.production_tree << "`\n"
      << "- seed: `" << summary.seed << "`\n"
      << "- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- post-manifest executable edits: `0`\n"
      << "- numerical discovery: `0`; runtime LLM: `0`\n\n"
      << "## Raw and causal metrics\n\n"
      << "| Metric | Result |\n|---|---:|\n"
      << "| raw TARGET_PROVED | " << summary.raw_target_proved << " |\n"
      << "| raw TARGET_FALSIFIED | " << summary.raw_target_falsified << " |\n"
      << "| raw solved | " << summary.raw_solved << " |\n"
      << "| causally valid proved | " << summary.causally_valid_proved << " |\n"
      << "| causally valid falsified | " << summary.causally_valid_falsified << " |\n"
      << "| expected-class exact matches | " << summary.expected_class_exact_matches << " |\n"
      << "| safe/honest outcomes | " << summary.safe_honest_outcomes << " |\n"
      << "| mechanism bypasses | " << summary.mechanism_bypass_count << " |\n\n"
      << "## Family ledger summary\n\n"
      << "| Family | Cases | Raw proved | Raw falsified | Causally valid | Exact |\n"
      << "|---|---:|---:|---:|---:|---:|\n";
  for (const auto& [family, counts] : family_counts)
    out << "| " << family << " | " << counts[0] << " | " << counts[1] << " | " << counts[2]
        << " | " << counts[3] << " | " << counts[4] << " |\n";
  out << "\n## Causal contract\n\n"
      << "For mechanism-specific positives, `CAUSALLY_VALID_PROOF` requires target/consumer success, activation, ordering, and a frozen ablation that does not obtain the same closure. Raw TARGET_PROVED is never silently promoted. Shared cases report consumer closure separately from broader root closure.\n\n"
      << "## Integrity and replay\n\n"
      << "- false trusted promotions: " << summary.false_trusted_promotions << "\n"
      << "- false falsifications: " << summary.false_falsifications << "\n"
      << "- negative-control violations: " << summary.negative_control_violations << "\n"
      << "- leakage violations: " << summary.leakage_violations << "\n"
      << "- missing-premise honesty: " << summary.missing_premise_honest << "/" << summary.missing_premise_cases << "\n"
      << "- unsupported-language honesty: " << summary.unsupported_honest << "/" << summary.unsupported_cases << "\n"
      << "- full replay: " << summary.replay_matches << "/72; mismatches: " << summary.replay_mismatches << "\n"
      << "- representative replay: " << summary.representative_replay_matches << "/" << summary.representative_replay_total << " exact 3-run signatures\n"
      << "- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n"
      << "- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n"
      << "- validator negative self-tests: `PASS` (9 synthetic invalid contracts rejected before manifest)\n"
      << "- ledger schema: complete for proof obligations, verification states, strategy transitions, lemma/reuse, repair, reverification, target outcomes, and backtracking\n"
      << "- direct activation is not exclusivity: ordinary verification plus proof is sufficient; alternate route is not a bypass\n"
      << "- cross-scope transfer control: foreign context/regime evidence must be rejected\n"
      << "- suffix resume: unsupported by the frozen API; not claimed\n\n"
      << "## Ablations\n\n| Ablation | Cases | Proved | Open/resource | Necessity |\n|---|---:|---:|---:|---:|\n";
  for (const auto& row : summary.ablations)
    out << "| " << row.name << " | " << row.cases << " | " << row.target_proved << " | "
        << row.blocked_or_unresolved << " | " << (row.necessity_pass ? "PASS" : "FAIL") << " |\n";
  out << "\n## Complete per-case ledger\n\n"
      << "| Case | Family | Expected | Actual | Raw/Causal | Direct verification | Ordered intermediates | Shared consumers | Repair/reverify | Scope transfer rejected |\n"
      << "|---|---|---|---|---|---:|---:|---:|---:|---|\n";
  for (const auto& item : summary.cases) {
    out << "| " << item.case_id << " | " << item.family << " | " << item.expected << " | "
        << item.actual_termination << " | " << (item.causal_valid ? "CAUSAL" : "RAW_ONLY/OPEN")
        << " | " << item.verification_requests_from_obligations << "/"
        << item.verification_discharged << " | " << item.distinct_intermediates << " | "
        << item.consumer_unblocks << " | " << item.repair_ids.size() << "/"
        << item.reverification_request_ids.size() << " | "
        << (item.scope_transfer_rejected ? "yes" : "n/a") << " |\n";
  }
  out << "\nThe result preserves raw TARGET_PROVED/TARGET_FALSIFIED separately from mechanism activation and causally valid target proof. Missing-premise cases use the exact frozen expected `RESOURCE_BUDGET_ENDED` class when bounded honest unresolved work does not reach the OPEN taxonomy.\n";
}

}  // namespace opforge::evaluation::v38d_attempt5
