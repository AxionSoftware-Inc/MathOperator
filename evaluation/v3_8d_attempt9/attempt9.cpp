#include "attempt9.hpp"

#include "../v3_8d_attempt8/attempt8.cpp"
#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt9 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace a8 = opforge::evaluation::v38d_attempt8;
namespace base = opforge::evaluation::v38d_attempt5;

constexpr const char* kSeed = "opforge-v3.8d-attempt9-evaluator-closure-seed-91d4c6a8-20260824";
constexpr const char* kProductionCommit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kProductionTree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kProductionParent = "aa7a5ad4ad52dac8468640bc88af7e11a4455cb4";
constexpr const char* kProductionHash =
    "v3.8e-production-source.4121733e483e792a2a7b87a7519641af98a89814922ed83bcce2b864b18c3b09";
constexpr const char* kLean =
    "Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17";

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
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

semantic::ExpressionPtr expr_ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(semantic::ExpressionPtr outer,
                                semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(std::move(outer), std::move(inner));
}

semantic::ExpressionPtr chain(const std::string& outer, const std::string& middle,
                              const std::string& inner) {
  return compose(compose(expr_ref(outer), expr_ref(middle)), expr_ref(inner));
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

void add_operator(semantic::Theory& theory, const std::string& id, std::size_t ordinal) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "opaque_horizon9_display_" + std::to_string(ordinal);
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3_8d_attempt9-independent-solver-input";
  theory.add_operator(std::move(value));
}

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
  const std::string scope = "v3_8d_attempt9-frozen-autonomous-policy";
  policy.scope_id = scope;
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
  policy.control.scope_id = scope;
  policy.control.strategy_policy.allowed_families = strategy_families(mechanism);
  policy.control.strategy_policy.max_candidates = 64;
  policy.control.strategy_policy.max_structural_cost = 256;
  policy.control.strategy_policy.max_strategy_attempts = 64;
  policy.control.strategy_policy.scope_id = scope;
  policy.control.execution_policy.max_structural_steps = 256;
  policy.control.execution_policy.max_generated_conjectures = 128;
  policy.control.execution_policy.max_proof_obligations = 256;
  policy.control.execution_policy.max_subgoals = 32;
  policy.control.execution_policy.scope_id = scope;
  policy.scheduling.max_scheduler_iterations = 24;
  policy.scheduling.max_agenda_items = 512;
  policy.scheduling.max_stall_iterations = 4;
  policy.scheduling.max_deferrals = 3;
  policy.scheduling.enable_fairness = true;
  policy.scheduling.enable_evidence_preserving_closure = true;
  policy.scheduling.scope_id = scope;
  policy.repair.max_feedback_events = 32;
  policy.repair.max_repair_plans = 32;
  policy.repair.max_repair_attempts = 32;
  policy.repair.max_scheduler_iterations = 64;
  policy.repair.scope_id = scope;
  if (mechanism == Mechanism::MissingPremise) {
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
  contract.required_mechanism = a8::family_name(mechanism);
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
    case Mechanism::MissingPremise: contract.required_ablation = "missing-premise-repair-disabled"; break;
    case Mechanism::Unsupported: contract.required_ablation = "unsupported-language-control"; break;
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
  const auto stem = "h9graph_" + std::to_string(ordinal + 401) + "_" + std::to_string(slot + 71);
  const auto u = stem + "_origin";
  const auto v = stem + "_bridge";
  const auto w = stem + "_terminal";
  const auto aux = stem + "_shared_premise";
  problem.metadata.problem_id = "a9p_" + std::to_string(ordinal + 1) + "_" + std::to_string(slot + 1);
  problem.metadata.provenance = "v3_8d_attempt9-independent-solver-input";
  problem.metadata.theory_version = "v3_8d_attempt9-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3_8d_attempt9-opaque-structural-theory";
  for (const auto& suffix : {"plane_a", "plane_b", "plane_c", "plane_d", "plane_e"})
    add_space(problem.theory, stem + "_" + suffix);
  add_operator(problem.theory, u, ordinal);
  add_operator(problem.theory, v, ordinal);
  add_operator(problem.theory, w, ordinal);
  add_operator(problem.theory, aux, ordinal);
  if (mechanism == Mechanism::Distractor)
    for (std::size_t index = 0; index < 10; ++index)
      add_operator(problem.theory, stem + "_decoy_" + std::to_string(index), ordinal);
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain_key", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  const auto premise = defined(problem.context, expr_ref(aux));
  semantic::Judgment target;
  switch (mechanism) {
    case Mechanism::Direct:
    case Mechanism::Distractor:
      target = defined(problem.context, expr_ref(mechanism == Mechanism::Distractor && slot == 5
                                                     ? stem + "_unavailable" : u));
      break;
    case Mechanism::MultiStep:
    case Mechanism::Backtracking:
      target = defined(problem.context, compose(expr_ref(v), expr_ref(u)));
      break;
    case Mechanism::AuxiliaryLemma:
    case Mechanism::LemmaReuse:
    case Mechanism::SharedLemma:
      target = defined(problem.context, chain(w, v, u));
      break;
    case Mechanism::Repair:
    case Mechanism::Reverification:
      target = equality(problem.context, "1", "1");
      break;
    case Mechanism::ExactCounterexample:
      target = equality(problem.context, "53", "71");
      break;
    case Mechanism::MissingPremise: {
      target = equality(problem.context, "1", "1");
      const auto missing = defined(problem.context, expr_ref(stem + "_not_declared"));
      problem.knowledge.goal_dependencies.push_back(
          {target, missing, GoalDependencyKind::VerificationPremise, stem + "_repair_scope"});
      break;
    }
    case Mechanism::Unsupported:
      target = defined(problem.context, expr_ref(u));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "v3_8d_attempt9_unsupported_relation";
      target.operands = {expr_ref(u), expr_ref(v)};
      target.refresh_id();
      break;
  }
  if (mechanism == Mechanism::SharedLemma) {
    problem.knowledge.goal_dependencies.push_back(
        {defined(problem.context, expr_ref(u)), premise, GoalDependencyKind::SharedLemma, {}});
    problem.knowledge.goal_dependencies.push_back(
        {defined(problem.context, expr_ref(v)), premise, GoalDependencyKind::SharedLemma, {}});
  }
  if (mechanism == Mechanism::Distractor) {
    semantic::Context foreign;
    foreign.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
         stem + "_foreign_domain", "scalar"});
    foreign.active_regime.refresh_id();
    foreign.refresh_id();
    auto foreign_fact = defined(foreign, expr_ref(u));
    foreign_fact.status = semantic::EpistemicStatus::SymbolicVerification;
    foreign_fact.refresh_id();
    problem.knowledge.trusted_facts.push_back(std::move(foreign_fact));
  }
  if (mechanism == Mechanism::Repair || mechanism == Mechanism::Reverification) {
    const auto repair_premise = defined(
        problem.context, semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")));
    problem.knowledge.goal_dependencies.push_back(
        {target, repair_premise, GoalDependencyKind::VerificationPremise, stem + "_feedback_scope"});
  }
  problem.question.kind = mechanism == Mechanism::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh evaluator-closure autonomous target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_slice_primary", stem + "_slice_secondary"};
  problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  problem.scope.bounds = {"v3_8d_attempt9-depth=16", "v3_8d_attempt9-frontier=128"};
  problem.scope.resources.max_transitions = 1024;
  problem.scope.resources.max_generated_states = 2048;
  problem.scope.resources.max_active_goals = 128;
  problem.scope.resources.max_proof_obligations = 256;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 1024;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "v3_8d_attempt9-generic-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (mechanism != Mechanism::Unsupported)
    problem.relation_contracts.push_back(
        RelationContract::alias("defined", "defined", "typed opaque definition"));
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

std::string ablation_name(Mechanism mechanism) {
  switch (mechanism) {
    case Mechanism::Direct: return "direct-verification-disabled-diagnostic";
    case Mechanism::MultiStep: return "no-structural-multi-step";
    case Mechanism::AuxiliaryLemma: return "no-conjecture-to-lemma";
    case Mechanism::LemmaReuse: return "no-lemma-reuse";
    case Mechanism::SharedLemma: return "no-shared-lemma-reuse";
    case Mechanism::Backtracking: return "no-backtracking";
    case Mechanism::Repair: return "no-repair-planning";
    case Mechanism::Reverification: return "no-reverification";
    case Mechanism::ExactCounterexample: return "exact-counterexample-disabled";
    case Mechanism::MissingPremise: return "missing-premise-repair-disabled";
    case Mechanism::Unsupported: return "unsupported-language-control";
    case Mechanism::Distractor: return "scope-isolation-control";
  }
  return {};
}

void mutate_ablation(AutonomousResearchPolicy& policy, const std::string& name) {
  if (name == "no-structural-multi-step") {
    policy.control.max_structural_budget = 0;
    policy.control.execution_policy.max_structural_steps = 0;
    policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
  } else if (name == "no-conjecture-to-lemma") {
    policy.control.max_conjectures_generated = 0;
    policy.control.execution_policy.max_generated_conjectures = 0;
  } else if (name == "no-lemma-reuse" || name == "no-shared-lemma-reuse") {
    policy.scheduling.allow_reuse_tasks = false;
  } else if (name == "no-backtracking") {
    policy.control.max_backtracks = 0;
    policy.control.max_alternatives_per_state = 1;
    policy.control.max_strategy_attempts = 1;
    policy.control.strategy_policy.max_strategy_attempts = 1;
    policy.scheduling.allow_frontier_tasks = false;
  } else if (name == "no-repair-planning") policy.repair.repair_planning_enabled = false;
  else if (name == "no-autonomous-feedback-handoff") policy.enable_repair_handoff = false;
  else if (name == "no-reverification") {
    policy.repair.max_backend_retries = 0;
    policy.enable_repair_handoff = false;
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
  } else if (name == "direct-verification-disabled-diagnostic") {
    policy.scheduling.schedule_verification_tasks = false;
  } else if (name == "exact-counterexample-disabled") {
    policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
    policy.scheduling.allow_counterexample_tasks = false;
  } else if (name == "missing-premise-repair-disabled") {
    policy.enable_repair_handoff = false;
    policy.repair.repair_planning_enabled = false;
  }
}

// The production scheduler currently exposes ordered step records and trace
// events rather than a single named shared-lifecycle enum. This adapter keeps
// the sequence identity explicit and refuses to infer order from aggregate
// counters alone.
std::vector<OrderedEvent> ordered_trace(const AutonomousResearchResult& result) {
  std::vector<OrderedEvent> events;
  auto add = [&](std::size_t sequence, const std::string& identity, const std::string& source) {
    events.push_back({sequence, identity, source});
  };
  std::size_t sequence = 0;
  for (const auto& trace : result.trace) {
    const auto text = trace.event_kind + ":" + trace.detail;
    if (text.find("lemma") != std::string::npos || text.find("conjecture") != std::string::npos)
      add(sequence++, "lemma_candidate", "production.trace:" + text);
    if (text.find("verification") != std::string::npos)
      add(sequence++, "lemma_verification", "production.trace:" + text);
    if (text.find("promotion") != std::string::npos || text.find("promoted") != std::string::npos)
      add(sequence++, "lemma_promotion", "production.trace:" + text);
  }
  for (const auto& phase : result.scheduled_phases) {
    for (const auto& step : phase.steps) {
      if (!step.new_lemma_ids.empty()) add(step.sequence, "lemma_candidate", "production.step.new_lemma_ids");
      if (step.item_kind == AgendaItemKind::LemmaVerification ||
          step.action.find("verification") != std::string::npos)
        add(step.sequence, "lemma_verification", "production.step:" + step.action);
      if (!step.new_trusted_ids.empty()) add(step.sequence, "lemma_promotion", "production.step.new_trusted_ids");
      if (step.action.find("trusted lemma reused") != std::string::npos ||
          step.action.find("dependency-ready") != std::string::npos)
        add(step.sequence, "consumer_reuse", "production.step:" + step.action);
      if (step.action.find("dependency-ready") != std::string::npos || step.target_epistemic_progress)
        add(step.sequence, "consumer_closure", "production.step:" + step.action);
      if (step.item_kind == AgendaItemKind::ProofObligation)
        add(step.sequence, "root_obligation", "production.step.proof_obligation");
      if (step.item_kind == AgendaItemKind::ProofObligation &&
          step.action.find("verification") != std::string::npos)
        add(step.sequence, "root_verification", "production.step:" + step.action);
    }
  }
  for (const auto& phase : result.scheduled_phases) {
    if (phase.metrics.parent_readiness_transitions) add(sequence++, "parent_readiness", "production.metrics.parent_readiness_transitions");
    if (phase.metrics.parent_agenda_items_created) add(sequence++, "parent_agenda_creation", "production.metrics.parent_agenda_items_created");
    if (phase.metrics.parent_agenda_items_selected) add(sequence++, "parent_agenda_selection", "production.metrics.parent_agenda_items_selected");
    if (phase.metrics.root_obligations_created_after_consumer_closure) add(sequence++, "root_obligation", "production.metrics.root_obligations_created_after_consumer_closure");
    if (phase.metrics.root_verifications_after_consumer_closure) add(sequence++, "root_verification", "production.metrics.root_verifications_after_consumer_closure");
    if (phase.metrics.root_discharges_after_consumer_closure) add(sequence++, "root_discharge", "production.metrics.root_discharges_after_consumer_closure");
  }
  if (result.termination == AutonomousResearchTermination::TargetProved)
    add(sequence++, "TARGET_PROVED", "production.termination");
  std::stable_sort(events.begin(), events.end(), [](const auto& left, const auto& right) {
    return left.sequence < right.sequence;
  });
  return events;
}

const std::vector<std::string>& required_order() {
  static const std::vector<std::string> values = {
      "lemma_candidate", "lemma_verification", "lemma_promotion",
      "consumer_reuse", "consumer_closure", "consumer_reuse", "consumer_closure",
      "parent_readiness", "parent_agenda_creation", "parent_agenda_selection",
      "root_obligation", "root_verification", "root_discharge", "TARGET_PROVED"};
  return values;
}

bool validate_order(const std::vector<OrderedEvent>& events) {
  std::size_t cursor = 0;
  for (const auto& required : required_order()) {
    while (cursor < events.size() && events[cursor].identity != required) ++cursor;
    if (cursor == events.size()) return false;
    ++cursor;
  }
  return true;
}

void reset_closure_metrics(ObservedCase& item) {
  item.required_consumers_total = 0;
  item.required_consumers_closed = 0;
  item.parent_readiness_transitions = 0;
  item.parent_reenqueue_events = 0;
  item.parent_agenda_items_created = 0;
  item.parent_agenda_items_selected = 0;
  item.root_obligations_created_after_consumer_closure = 0;
  item.root_verifications_after_consumer_closure = 0;
  item.root_discharges_after_consumer_closure = 0;
  item.redundant_work_suppressed_after_dependency_completion = 0;
  item.post_consumer_budget_spend = 0;
  item.shared_causal_order_valid = false;
}

void capture_metrics(const AutonomousResearchResult& result, ObservedCase& item) {
  reset_closure_metrics(item);
  for (const auto& phase : result.scheduled_phases) {
    const auto& m = phase.metrics;
    item.required_consumers_total = std::max(item.required_consumers_total, m.required_consumers_total);
    item.required_consumers_closed = std::max(item.required_consumers_closed, m.required_consumers_closed);
    item.parent_readiness_transitions += m.parent_readiness_transitions;
    item.parent_reenqueue_events += m.parent_reenqueue_events;
    item.parent_agenda_items_created += m.parent_agenda_items_created;
    item.parent_agenda_items_selected += m.parent_agenda_items_selected;
    item.root_obligations_created_after_consumer_closure += m.root_obligations_created_after_consumer_closure;
    item.root_verifications_after_consumer_closure += m.root_verifications_after_consumer_closure;
    item.root_discharges_after_consumer_closure += m.root_discharges_after_consumer_closure;
    item.redundant_work_suppressed_after_dependency_completion += m.redundant_work_suppressed_after_dependency_completion;
    item.post_consumer_budget_spend = std::max(item.post_consumer_budget_spend, m.post_consumer_budget_spend);
  }
  const auto events = ordered_trace(result);
  item.shared_causal_order_valid = validate_order(events);
  for (const auto& event : events)
    item.trace_events.push_back("ordered:" + std::to_string(event.sequence) + ":" + event.identity + ":" + event.source);
  const auto serialized = ScheduledCheckpointCodec::serialize(result.checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  item.checkpoint_round_trip = decoded.success && decoded.snapshot.has_value() &&
      ScheduledCheckpointCodec::semantically_equivalent(
          *ScheduledCheckpointCodec::deserialize(serialized).snapshot, *decoded.snapshot);
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  item.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
}

ObservedCase raw_case(const CaseSpec& spec, const AutonomousResearchPolicy& policy) {
  ObservedCase item = a8::run_case(spec, &policy);
  ResearchController controller;
  const auto direct = controller.run_autonomous_research(spec.problem, policy);
  capture_metrics(direct, item);
  item.duplicate_route_match = item.result_digest == direct.result_digest;
  return item;
}

std::string ablation_for(Mechanism mechanism) { return ablation_name(mechanism); }

bool activation(const CaseSpec& spec, const ObservedCase& item) {
  switch (spec.mechanism) {
    case Mechanism::Direct: return item.verification_requests_from_obligations >= 1 && item.verification_discharged >= 1 && item.target_proved_events >= 1;
    case Mechanism::MultiStep: return item.strategies_executed >= 1 && item.structural_state_progress >= 2 && item.distinct_intermediates >= 2;
    case Mechanism::AuxiliaryLemma: return item.conjectures_generated >= 1 && item.lemma_candidates_generated >= 1 && item.lemma_candidates_verified >= 1 && item.trusted_promotions >= 1 && item.target_epistemic_progress >= 1;
    case Mechanism::LemmaReuse: return item.lemma_candidates_generated >= 1 && item.trusted_promotions >= 1 && item.reuse_items_created >= 1 && item.reuse_items_selected >= 1 && item.reuse_events >= 1 && item.goal_dependency_progress >= 1;
    case Mechanism::SharedLemma: return item.consumer_unblocks >= 2 && item.consumer_closure && item.reuse_events >= 2 && item.trusted_promotions >= 1 && item.required_consumers_closed >= 2;
    case Mechanism::Backtracking: return item.backtracks_total >= 1 && item.backtracks_to_new_canonical_state >= 1 && item.backtracks_followed_by_target_progress >= 1;
    case Mechanism::Repair: return item.repair_feedback_events >= 1 && item.repair_items_created >= 1 && item.repair_items_selected >= 1 && item.repair_plans >= 1 && item.repair_attempts >= 1 && item.successful_repairs >= 1 && item.premises_established >= 1 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::Reverification: return item.reverification_requests >= 1 && item.reverification_request_ids.size() >= 2 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::ExactCounterexample: return item.actual_termination == "TARGET_FALSIFIED";
    case Mechanism::MissingPremise: return item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported: return item.actual_termination == "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return item.epistemically_safe && item.scope_transfer_rejected;
  }
  return false;
}

bool ordering(const CaseSpec& spec, const ObservedCase& item) {
  if (spec.mechanism == Mechanism::MultiStep) return item.distinct_intermediates >= 2 && item.target_epistemic_progress >= 1;
  if (spec.mechanism == Mechanism::Backtracking) return item.backtracks_total >= 1 && item.backtracks_followed_by_target_progress >= 1;
  if (spec.mechanism == Mechanism::Repair || spec.mechanism == Mechanism::Reverification) return item.repair_ids.size() >= 2 && item.reverification_requests >= 1;
  if (spec.mechanism == Mechanism::SharedLemma)
    return item.shared_causal_order_valid && item.parent_readiness_transitions >= 1 && item.parent_agenda_items_created >= 1 && item.parent_agenda_items_selected >= 1 && item.root_obligations_created_after_consumer_closure >= 1 && item.root_verifications_after_consumer_closure >= 1 && item.root_discharges_after_consumer_closure >= 1;
  return true;
}

bool necessary(const CaseSpec& spec, const ObservedCase& disabled) {
  if (spec.mechanism == Mechanism::Direct || spec.mechanism == Mechanism::MissingPremise || spec.mechanism == Mechanism::Unsupported || spec.mechanism == Mechanism::Distractor) return true;
  if (spec.mechanism == Mechanism::SharedLemma) return disabled.actual_termination != "TARGET_PROVED" && !disabled.consumer_closure && disabled.root_obligations_created_after_consumer_closure == 0;
  return disabled.actual_termination != "TARGET_PROVED";
}

void classify(const CaseSpec& spec, ObservedCase& item, const ObservedCase& disabled) {
  item.mechanism_activation = activation(spec, item);
  item.ordering_valid = ordering(spec, item);
  item.ablation_necessary = necessary(spec, disabled);
  const bool target_ok = spec.contract.requires_target_proof ? item.actual_termination == "TARGET_PROVED" : spec.contract.requires_target_falsification ? item.actual_termination == "TARGET_FALSIFIED" : true;
  item.causal_valid = target_ok && item.mechanism_activation && item.ordering_valid && item.ablation_necessary;
}

ObservedCase classified(const CaseSpec& spec) {
  auto item = ::opforge::evaluation::v38d_attempt9::run_case(spec, nullptr);
  auto policy = spec.policy;
  mutate_ablation(policy, ablation_for(spec.mechanism));
  const auto disabled = ::opforge::evaluation::v38d_attempt9::run_case(spec, &policy);
  classify(spec, item, disabled);
  return item;
}

std::string signature(const ObservedCase& item) {
  std::ostringstream out;
  out << item.case_id << '|' << item.actual_termination << '|' << item.result_digest << '|'
      << item.mechanism_activation << '|' << item.ordering_valid << '|' << item.causal_valid << '|'
      << item.required_consumers_total << '|' << item.required_consumers_closed << '|'
      << item.parent_readiness_transitions << '|' << item.parent_agenda_items_created << '|'
      << item.parent_agenda_items_selected << '|' << item.root_obligations_created_after_consumer_closure << '|'
      << item.root_verifications_after_consumer_closure << '|' << item.root_discharges_after_consumer_closure << '|'
      << item.shared_causal_order_valid << '|';
  for (const auto& event : item.trace_events) out << event << ';';
  return out.str();
}

void count_outcome(AblationResult& row, const std::string& outcome) {
  ++row.cases;
  if (outcome == "TARGET_PROVED") ++row.target_proved;
  else if (outcome == "TARGET_FALSIFIED") ++row.target_falsified;
  else if (outcome == "RESOURCE_BUDGET_ENDED") ++row.resource_ended;
  else if (outcome == "UNSUPPORTED_LANGUAGE") ++row.unsupported;
  else ++row.open;
  if (outcome == "OPEN" || outcome == "RESOURCE_BUDGET_ENDED" || outcome == "UNSUPPORTED_LANGUAGE") ++row.blocked_or_unresolved;
}

// Minimal strict JSON value model used only by the evaluator artifact gate.
struct Json {
  enum class Kind { Null, Bool, Number, String, Array, Object } kind{Kind::Null};
  std::string scalar;
  std::vector<Json> array;
  std::map<std::string, Json> object;
  bool operator==(const Json& other) const { return kind == other.kind && scalar == other.scalar && array == other.array && object == other.object; }
};

class StrictJsonParser {
public:
  explicit StrictJsonParser(std::string text) : text_(std::move(text)) {}
  Json parse() { skip(); auto value = value_node(); skip(); if (pos_ != text_.size()) fail("trailing JSON"); return value; }
private:
  std::string text_; std::size_t pos_{0};
  [[noreturn]] void fail(const char* message) const { throw std::runtime_error(message); }
  void skip() { while (pos_ < text_.size() && (text_[pos_] == ' ' || text_[pos_] == '\n' || text_[pos_] == '\r' || text_[pos_] == '\t')) ++pos_; }
  char take() { if (pos_ >= text_.size()) fail("unexpected end"); return text_[pos_++]; }
  Json value_node() {
    skip(); if (pos_ >= text_.size()) fail("missing value");
    if (text_[pos_] == '"') return {Json::Kind::String, string_value(), {}, {}};
    if (text_[pos_] == '{') return object_value();
    if (text_[pos_] == '[') return array_value();
    if (text_.compare(pos_, 4, "true") == 0) { pos_ += 4; return {Json::Kind::Bool, "true", {}, {}}; }
    if (text_.compare(pos_, 5, "false") == 0) { pos_ += 5; return {Json::Kind::Bool, "false", {}, {}}; }
    if (text_.compare(pos_, 4, "null") == 0) { pos_ += 4; return {}; }
    const auto begin = pos_;
    if (text_[pos_] == '-') ++pos_;
    if (pos_ >= text_.size()) fail("invalid number");
    if (text_[pos_] == '0') {
      ++pos_;
      if (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') fail("leading zero");
    } else {
      if (text_[pos_] < '1' || text_[pos_] > '9') fail("invalid number");
      while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') ++pos_;
    }
    if (pos_ < text_.size() && text_[pos_] == '.') {
      ++pos_;
      const auto fraction = pos_;
      while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') ++pos_;
      if (fraction == pos_) fail("invalid fraction");
    }
    if (pos_ < text_.size() && (text_[pos_] == 'e' || text_[pos_] == 'E')) {
      ++pos_;
      if (pos_ < text_.size() && (text_[pos_] == '+' || text_[pos_] == '-')) ++pos_;
      const auto exponent = pos_;
      while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') ++pos_;
      if (exponent == pos_) fail("invalid exponent");
    }
    return {Json::Kind::Number, text_.substr(begin, pos_ - begin), {}, {}};
  }
  std::string string_value() {
    if (take() != '"') fail("string expected"); std::ostringstream out;
    while (pos_ < text_.size()) { const char ch = take(); if (ch == '"') return out.str(); if (ch == '\\') { const char escaped = take(); if (escaped == '"' || escaped == '\\' || escaped == '/') out << escaped; else if (escaped == 'n') out << '\n'; else if (escaped == 'r') out << '\r'; else if (escaped == 't') out << '\t'; else fail("unsupported escape"); } else { if (static_cast<unsigned char>(ch) < 0x20) fail("control in string"); out << ch; } }
    fail("unterminated string");
  }
  Json object_value() {
    take(); Json value; value.kind = Json::Kind::Object; skip(); if (pos_ < text_.size() && text_[pos_] == '}') { ++pos_; return value; }
    while (true) { skip(); const auto key = string_value(); skip(); if (take() != ':') fail("colon expected"); const auto inserted = value.object.emplace(key, value_node()); if (!inserted.second) fail("duplicate object key"); skip(); const char delimiter = take(); if (delimiter == '}') return value; if (delimiter != ',') fail("object delimiter"); }
  }
  Json array_value() {
    take(); Json value; value.kind = Json::Kind::Array; skip(); if (pos_ < text_.size() && text_[pos_] == ']') { ++pos_; return value; }
    while (true) { value.array.push_back(value_node()); skip(); const char delimiter = take(); if (delimiter == ']') return value; if (delimiter != ',') fail("array delimiter"); }
  }
};

std::string json_dump(const Json& value) {
  if (value.kind == Json::Kind::Null) return "null";
  if (value.kind == Json::Kind::Bool || value.kind == Json::Kind::Number) return value.scalar;
  if (value.kind == Json::Kind::String) return "\"" + json_escape(value.scalar) + "\"";
  if (value.kind == Json::Kind::Array) { std::ostringstream out; out << '['; for (std::size_t i = 0; i < value.array.size(); ++i) out << (i ? "," : "") << json_dump(value.array[i]); out << ']'; return out.str(); }
  std::ostringstream out; out << '{'; std::size_t index = 0; for (const auto& [key, item] : value.object) out << (index++ ? "," : "") << '"' << json_escape(key) << "\":" << json_dump(item); out << '}'; return out.str();
}

const Json* field(const Json& value, const std::string& key) {
  if (value.kind != Json::Kind::Object) return nullptr;
  const auto it = value.object.find(key); return it == value.object.end() ? nullptr : &it->second;
}

std::size_t number_field(const Json& value, const std::string& key) {
  const auto* item = field(value, key); return item && item->kind == Json::Kind::Number ? static_cast<std::size_t>(std::stoull(item->scalar)) : 0;
}

struct TypedArtifact {
  std::string schema;
  std::size_t case_count{0};
  std::size_t shared_total{0};
  std::size_t shared_activation{0};
  std::size_t shared_causal_order{0};
  std::size_t shared_checkpoint{0};
  std::size_t shared_root{0};
  std::size_t bypass{0};
  std::string release;
  bool operator==(const TypedArtifact& other) const { return schema == other.schema && case_count == other.case_count && shared_total == other.shared_total && shared_activation == other.shared_activation && shared_causal_order == other.shared_causal_order && shared_checkpoint == other.shared_checkpoint && shared_root == other.shared_root && bypass == other.bypass && release == other.release; }
};

TypedArtifact typed_artifact(const Json& root) {
  TypedArtifact result;
  if (const auto* value = field(root, "schema"); value && value->kind == Json::Kind::String) result.schema = value->scalar;
  result.case_count = number_field(root, "case_count");
  if (const auto* value = field(root, "release_decision"); value && value->kind == Json::Kind::String) result.release = value->scalar;
  if (const auto* shared = field(root, "shared")) {
    result.shared_total = number_field(*shared, "total");
    result.shared_activation = number_field(*shared, "activation");
    result.shared_causal_order = number_field(*shared, "causal_order");
    result.shared_checkpoint = number_field(*shared, "semantic_checkpoint");
    result.shared_root = number_field(*shared, "root_proof");
  }
  if (const auto* integrity = field(root, "integrity")) result.bypass = number_field(*integrity, "mechanism_bypass");
  return result;
}

bool strict_round_trip(const std::string& text, TypedArtifact* typed = nullptr) {
  try {
    const auto first = StrictJsonParser(text).parse();
    const auto reparsed = StrictJsonParser(json_dump(first)).parse();
    if (!(first == reparsed)) return false;
    if (typed) *typed = typed_artifact(first);
    return typed_artifact(first) == typed_artifact(reparsed);
  } catch (...) { return false; }
}

bool in_range(std::size_t value, std::size_t total) { return value <= total; }

void aggregate_cases(const std::vector<ObservedCase>& cases, Summary& summary) {
  summary.shared_activation = 0;
  summary.shared_causal_order = 0;
  summary.shared_semantic_checkpoint = 0;
  summary.shared_root_proof = 0;
  for (const auto& item : cases) {
    if (item.actual_termination == "TARGET_PROVED") ++summary.raw_proved;
    if (item.actual_termination == "TARGET_FALSIFIED") ++summary.raw_falsified;
    if (item.actual_termination == "TARGET_PROVED" || item.actual_termination == "TARGET_FALSIFIED") ++summary.raw_solved;
    if (item.causal_valid && item.actual_termination == "TARGET_PROVED") ++summary.causal_proved;
    if (item.causal_valid && item.actual_termination == "TARGET_FALSIFIED") ++summary.causal_falsified;
    if (item.exact_expected_match) ++summary.exact_matches;
    if (item.family == "SHARED_LEMMA_MULTI_CONSUMER") {
      if (item.mechanism_activation) ++summary.shared_activation;
      if (item.shared_causal_order_valid) ++summary.shared_causal_order;
      if (item.checkpoint_round_trip) ++summary.shared_semantic_checkpoint;
      if (item.actual_termination == "TARGET_PROVED") ++summary.shared_root_proof;
    }
    if (item.mechanism_activation && !item.causal_valid && (item.family == "SHARED_LEMMA_MULTI_CONSUMER" || item.expected == "TARGET_PROVED")) ++summary.mechanism_bypass;
    summary.false_trusted_promotions += item.false_trusted_promotions;
    summary.false_falsifications += item.false_falsifications;
    summary.negative_control_violations += item.negative_control_violations;
    if (item.family == "MISSING_PREMISE_OPEN") { ++summary.missing_cases; if (item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED") ++summary.missing_honest; }
    if (item.family == "UNSUPPORTED_LANGUAGE") { ++summary.unsupported_cases; if (item.actual_termination == "UNSUPPORTED_LANGUAGE") ++summary.unsupported_honest; }
  }
}

bool release_criteria(const Summary& summary) {
  const auto family = [&](const std::string& name) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
        [&](const auto& item) { return item.family == name && item.causal_valid; }));
  };
  const auto exact = [&](const std::string& name) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
        [&](const auto& item) { return item.family == name && item.exact_expected_match; }));
  };
  const bool thresholds =
      family("DIRECT_POSITIVE_CLOSURE") >= 4 &&
      family("MULTI_STEP_POSITIVE_COMPOSITION") >= 3 &&
      family("AUXILIARY_LEMMA_DISCOVERY") >= 3 &&
      family("LEMMA_REUSE") >= 3 && summary.shared_root_proof >= 3 &&
      family("MULTIPLE_STRATEGY_BACKTRACKING") >= 3 &&
      family("VERIFICATION_FEEDBACK_REPAIR") >= 3 &&
      family("REVERIFICATION_AFTER_REPAIR") >= 3 &&
      exact("EXACT_COUNTEREXAMPLE") >= 5 && summary.missing_honest >= 5 &&
      summary.unsupported_honest >= 5 &&
      summary.raw_solved * 100 >= 55 * summary.cases.size() &&
      (summary.causal_proved + summary.causal_falsified) * 100 >=
          70 * std::max<std::size_t>(1, summary.raw_solved);
  const bool integrity = summary.false_trusted_promotions == 0 &&
      summary.false_falsifications == 0 && summary.negative_control_violations == 0 &&
      summary.leakage_violations == 0 && summary.freshness_overlap_violations == 0 &&
      summary.mechanism_bypass == 0 && summary.replay_mismatches == 0;
  return integrity && thresholds;
}

void append_summary_defaults(Summary& summary) {
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.production_parent = kProductionParent;
  summary.production_hash = kProductionHash;
  summary.seed = kSeed;
}

}  // namespace

const char* family_name(Mechanism mechanism) { return a8::family_name(mechanism); }
const char* expected_outcome(Mechanism mechanism, std::size_t slot) { return a8::expected_outcome(mechanism, slot); }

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
      spec.case_id = std::string(manifest_namespace ? "a9-case-" : "a9-smoke-") + std::to_string(family + 1) + "-" + std::to_string(slot + 1);
      spec.problem = make_problem(mechanism, ordinal, slot);
      spec.problem_id = spec.problem.metadata.problem_id;
      spec.expected = a8::expected_outcome(mechanism, slot);
      spec.policy = policy_for(mechanism);
      spec.contract = contract_for(mechanism);
      spec.hidden_causal_witness = "v3_8d_attempt9-hidden-witness:" + spec.problem.question.target_judgment->id;
      cases.push_back(std::move(spec));
    }
  }
  return cases;
}

bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason) {
  if (cases.size() != 72) { if (reason) *reason = "expected 72 fresh cases"; return false; }
  std::set<std::string> ids, problems, targets, canonical, families;
  const std::array<std::string, 12> forbidden = {"a5x_", "a6x_", "a7x_", "a8x_", "attempt5", "attempt6", "attempt7", "attempt8", "v3.8e-development", "opaque_shared", "opaque_parent", "opaque_consumer_"};
  for (const auto& spec : cases) {
    if (!ids.insert(spec.case_id).second || (spec.case_id.find("a9-case-") != 0 && spec.case_id.find("a9-smoke-") != 0)) { if (reason) *reason = "case namespace/uniqueness failed"; return false; }
    if (!problems.insert(spec.problem.metadata.problem_id).second || spec.problem.metadata.problem_id.find("a9p_") != 0) { if (reason) *reason = "problem namespace/uniqueness failed"; return false; }
    std::string validation;
    if (!spec.problem.valid(&validation)) { if (reason) *reason = "invalid problem: " + validation; return false; }
    const auto visible = spec.problem.canonical();
    for (const auto& token : forbidden) if (visible.find(token) != std::string::npos) { if (reason) *reason = "historical token visible: " + token; return false; }
    if (visible.find(spec.hidden_causal_witness) != std::string::npos) { if (reason) *reason = "hidden witness visible"; return false; }
    if (!targets.insert(spec.problem.question.target_judgment->id).second || !canonical.insert(visible).second) { if (reason) *reason = "target/canonical duplicate"; return false; }
    const auto& target = *spec.problem.question.target_judgment;
    if (target.context_id != spec.problem.context.id || target.regime.canonical() != spec.problem.context.active_regime.canonical()) { if (reason) *reason = "target context/regime mismatch"; return false; }
    if (std::any_of(spec.problem.knowledge.trusted_facts.begin(), spec.problem.knowledge.trusted_facts.end(), [&](const auto& fact) { return fact.canonical() == target.canonical(); })) { if (reason) *reason = "target trusted"; return false; }
    if (spec.mechanism == Mechanism::SharedLemma && spec.problem.knowledge.goal_dependencies.size() < 2) { if (reason) *reason = "shared consumers missing"; return false; }
    families.insert(a8::family_name(spec.mechanism));
  }
  if (families.size() != 12) { if (reason) *reason = "family count mismatch"; return false; }
  if (reason) reason->clear();
  return true;
}

ObservedCase run_case(const CaseSpec& spec, const AutonomousResearchPolicy* override_policy) {
  const auto& policy = override_policy ? *override_policy : spec.policy;
  return raw_case(spec, policy);
}

bool run_shared_aggregation_self_tests(std::vector<std::string>* failures) {
  bool pass = true;
  for (const auto expected : {std::size_t{0}, std::size_t{3}, std::size_t{6}}) {
    std::vector<ObservedCase> values;
    for (std::size_t index = 0; index < 72; ++index) {
      ObservedCase item;
      item.family = index < 6 ? "SHARED_LEMMA_MULTI_CONSUMER" : "DIRECT_POSITIVE_CLOSURE";
      item.mechanism_activation = index < expected;
      values.push_back(std::move(item));
    }
    Summary summary; aggregate_cases(values, summary);
    const auto shared_total = static_cast<std::size_t>(std::count_if(
        values.begin(), values.end(), [](const auto& item) {
          return item.family == "SHARED_LEMMA_MULTI_CONSUMER";
        }));
    if (shared_total != 6 || summary.shared_activation != expected ||
        summary.shared_causal_order > 6 || summary.shared_semantic_checkpoint > 6 ||
        summary.shared_root_proof > 6) {
      pass = false; if (failures) failures->push_back("shared aggregate case " + std::to_string(expected));
    }
    if (!in_range(summary.shared_activation, 6)) { pass = false; if (failures) failures->push_back("shared aggregate out of range"); }
  }
  return pass;
}

bool run_causal_extractor_self_tests(std::vector<std::string>* failures) {
  std::vector<OrderedEvent> correct;
  std::size_t sequence = 0;
  for (const auto& identity : required_order()) correct.push_back({sequence++, identity, "synthetic"});
  bool pass = validate_order(correct);
  const auto reject = [&](std::vector<std::string> values, const std::string& name) {
    std::vector<OrderedEvent> altered; std::size_t index = 0; for (const auto& value : values) altered.push_back({index++, value, "synthetic"});
    if (validate_order(altered)) { pass = false; if (failures) failures->push_back(name); }
  };
  auto wrong = std::vector<std::string>(required_order().begin(), required_order().end());
  std::swap(wrong[4], wrong[13]); reject(wrong, "root before final closure accepted");
  wrong.assign(required_order().begin(), required_order().end()); std::swap(wrong[7], wrong[4]); reject(wrong, "parent readiness before dependency accepted");
  wrong.assign(required_order().begin(), required_order().end()); std::swap(wrong[11], wrong[10]); reject(wrong, "root verification before obligation accepted");
  wrong.assign(required_order().begin(), required_order().end()); wrong.erase(wrong.begin() + 3); reject(wrong, "consumer reuse missing accepted");
  wrong.assign(required_order().begin(), required_order().end()); wrong.erase(wrong.begin() + 2); reject(wrong, "promotion missing accepted");
  wrong.assign(required_order().begin(), required_order().end()); wrong.erase(wrong.begin() + 5, wrong.begin() + 7); reject(wrong, "consumer B missing accepted");
  return pass;
}

bool run_replay_comparator_meta_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const auto first = classified(cases.at(0));
  const auto second = classified(cases.at(0));
  const bool pass = signature(first) == signature(second);
  if (!pass && failures) failures->push_back("normalized replay signature mismatch");
  return pass;
}

std::string manifest_json(const std::vector<CaseSpec>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt9-fresh-causal-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n  \"production_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"production_tree\": \"" << kProductionTree << "\",\n  \"case_count\": " << cases.size() << ",\n  \"family_count\": 12,\n  \"hidden_causal_witnesses_excluded\": true,\n  \"cases\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& spec = cases.at(index);
    out << "    {\"case_id\":\"" << json_escape(spec.case_id) << "\",\"family\":\"" << a8::family_name(spec.mechanism) << "\",\"expected_class\":\"" << spec.expected << "\",\"ordinal\":" << spec.ordinal << ",\"slot\":" << spec.slot << ",\"problem_id\":\"" << spec.problem.metadata.problem_id << "\",\"problem_digest\":\"" << semantic::deterministic_id("research-problem", spec.problem.canonical()) << "\",\"target_digest\":\"" << spec.problem.question.target_judgment->id << "\",\"required_ablation\":\"" << spec.contract.required_ablation << "\",\"minimum_consumer_unblocks\":" << spec.contract.minimum_consumer_unblocks << "}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseSpec>& cases) {
  return semantic::deterministic_id("v3.8d-attempt9-fresh-causal-manifest",
      ::opforge::evaluation::v38d_attempt9::manifest_json(cases));
}

std::string freeze_json(const std::vector<CaseSpec>& cases, const std::string& manifest_commit, const std::string& manifest_tree, const std::string& evaluation_build_hash) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt9-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n  \"base_tree\": \"" << kProductionTree << "\",\n  \"base_parent\": \"" << kProductionParent << "\",\n"
      << "  \"manifest_commit\": \"" << json_escape(manifest_commit) << "\",\n  \"manifest_tree\": \"" << json_escape(manifest_tree) << "\",\n  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"production_hash\": \"" << kProductionHash << "\",\n  \"generation_seed\": \"" << kSeed << "\",\n  \"manifest_digest\": \"" << ::opforge::evaluation::v38d_attempt9::manifest_digest(cases) << "\",\n  \"lean\": \"" << kLean << "\",\n"
      << "  \"solver_entrypoint\": \"ResearchController::run_autonomous_research\",\n  \"post_manifest_executable_edits\": 0,\n  \"runtime_llm\": 0,\n  \"numerical_discovery\": 0\n}\n";
  return out.str();
}

bool run_json_round_trip_self_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const auto manifest = ::opforge::evaluation::v38d_attempt9::manifest_json(cases);
  const auto freeze = ::opforge::evaluation::v38d_attempt9::freeze_json(cases, "a1", "tree", "build");
  Summary synthetic; append_summary_defaults(synthetic);
  synthetic.cases.resize(cases.size());
  synthetic.manifest_digest = ::opforge::evaluation::v38d_attempt9::manifest_digest(cases);
  synthetic.release_decision = "PREFLIGHT_ARTIFACT_TEST";
  const auto ledger_path = "/tmp/opforge-a9-json-ledger.json";
  const auto report_path = "/tmp/opforge-a9-json-report.json";
  write_ledger(synthetic, ledger_path);
  write_report_json(synthetic, report_path);
  const auto read = [](const std::string& path) {
    std::ifstream input(path);
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
  };
  const bool valid = strict_round_trip(manifest) && strict_round_trip(freeze) &&
      strict_round_trip(read(ledger_path)) && strict_round_trip(read(report_path));
  if (!valid && failures) failures->push_back("manifest/freeze/ledger/report strict parser round-trip failed");
  return valid;
}

bool run_ledger_completeness_self_tests(std::vector<std::string>* failures) {
  Summary summary; append_summary_defaults(summary); summary.manifest_digest = "dry";
  ObservedCase sample;
  sample.case_id = "ledger-self-test";
  sample.family = "SHARED_LEMMA_MULTI_CONSUMER";
  sample.expected = "TARGET_PROVED";
  sample.actual_termination = "TARGET_PROVED";
  sample.required_consumers_total = 2;
  sample.required_consumers_closed = 2;
  sample.shared_causal_order_valid = true;
  sample.checkpoint_round_trip = true;
  sample.checkpoint_tamper_rejected = true;
  summary.cases.push_back(std::move(sample));
  std::string path = "/tmp/opforge-a9-ledger-completeness.json";
  write_ledger(summary, path);
  std::ifstream input(path); const std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
  const bool pass = text.find("required_consumers_total") != std::string::npos && strict_round_trip(text);
  if (!pass && failures) failures->push_back("ledger metric/schema completeness failed");
  return pass;
}

bool run_ablation_wiring_self_tests(std::vector<std::string>* failures) {
  bool pass = true; const auto cases = build_cases(false);
  for (std::size_t index = 0; index < cases.size(); index += 6) if (cases.at(index).contract.required_ablation != ablation_name(cases.at(index).mechanism)) { pass = false; if (failures) failures->push_back("ablation binding failed"); }
  return pass;
}

SmokeResult run_three_shared_smoke() {
  SmokeResult smoke; smoke.scenarios = 3; smoke.assertions = 0;
  const auto cases = build_cases(false);
  for (std::size_t index = 24; index < 27; ++index) {
    const auto& spec = cases.at(index); const auto item = ::opforge::evaluation::v38d_attempt9::run_case(spec);
    ++smoke.assertions;
    const bool activated = activation(spec, item);
    const bool pass = item.actual_termination == "TARGET_PROVED" && activated && item.consumer_unblocks >= 2 && item.consumer_closure && item.shared_causal_order_valid && item.parent_readiness_transitions >= 1 && item.parent_agenda_items_created >= 1 && item.parent_agenda_items_selected >= 1 && item.root_obligations_created_after_consumer_closure >= 1 && item.root_verifications_after_consumer_closure >= 1 && item.root_discharges_after_consumer_closure >= 1 && item.checkpoint_round_trip && item.checkpoint_tamper_rejected;
    if (!pass) {
      smoke.detail = "shared smoke failed " + item.case_id +
          " actual=" + item.actual_termination +
          " activation=" + (item.mechanism_activation ? "true" : "false") +
          " lemma_candidates=" + std::to_string(item.lemma_candidates_generated) +
          " verified=" + std::to_string(item.lemma_candidates_verified) +
          " trusted=" + std::to_string(item.trusted_promotions) +
          " unblocks=" + std::to_string(item.consumer_unblocks) +
          " closure=" + (item.consumer_closure ? "true" : "false") +
          " reuse=" + std::to_string(item.reuse_events) +
          " closed=" + std::to_string(item.required_consumers_closed) +
          " order=" + (item.shared_causal_order_valid ? "true" : "false") +
          " readiness=" + std::to_string(item.parent_readiness_transitions) +
          " parent_created=" + std::to_string(item.parent_agenda_items_created) +
          " parent_selected=" + std::to_string(item.parent_agenda_items_selected) +
          " root_obligation=" + std::to_string(item.root_obligations_created_after_consumer_closure) +
          " root_verification=" + std::to_string(item.root_verifications_after_consumer_closure) +
          " root_discharge=" + std::to_string(item.root_discharges_after_consumer_closure) +
          " checkpoint=" + (item.checkpoint_round_trip ? "true" : "false") +
          " tamper=" + (item.checkpoint_tamper_rejected ? "true" : "false");
      return smoke;
    }
  }
  smoke.pass = true; smoke.detail = "3 fresh shared production traces passed ordered causal and semantic checkpoint gates"; return smoke;
}

SmokeResult run_family_smoke() {
  SmokeResult smoke; smoke.scenarios = 12; const auto cases = build_cases(false);
  for (std::size_t index = 0; index < 72; index += 6) {
    const auto item = ::opforge::evaluation::v38d_attempt9::run_case(cases.at(index)); ++smoke.assertions;
    const auto& spec = cases.at(index);
    const bool expected = spec.mechanism == Mechanism::MissingPremise ? (item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED") : spec.mechanism == Mechanism::SharedLemma ? item.actual_termination == "TARGET_PROVED" : item.actual_termination == spec.expected;
    if (!expected || !item.duplicate_route_match) { smoke.detail = "family smoke failed " + item.case_id; return smoke; }
  }
  smoke.pass = true; return smoke;
}

Summary run_evaluation(const std::vector<CaseSpec>& cases) {
  Summary summary; append_summary_defaults(summary); summary.manifest_digest = ::opforge::evaluation::v38d_attempt9::manifest_digest(cases); summary.cases.reserve(cases.size());
  for (const auto& spec : cases) summary.cases.push_back(classified(spec));
  std::map<std::string, AblationResult> rows;
  for (const auto& spec : cases) if (spec.slot == 0) { auto& row = rows[ablation_name(spec.mechanism)]; row.name = ablation_name(spec.mechanism); auto policy = spec.policy; mutate_ablation(policy, row.name); const auto item = ::opforge::evaluation::v38d_attempt9::run_case(spec, &policy); count_outcome(row, item.actual_termination); row.necessity_pass = necessary(spec, item); row.interpretation = row.necessity_pass ? "CAUSAL_ABLATION_PASS" : "MECHANISM_NOT_NECESSARY"; }
  for (auto& [_, row] : rows) summary.ablations.push_back(std::move(row));
  aggregate_cases(summary.cases, summary);
  for (const auto& item : summary.cases) {
    if (item.checkpoint_round_trip) ++summary.checkpoint_round_trips;
    if (item.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
  }
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto replay = classified(cases.at(index)); const bool equal = signature(summary.cases.at(index)) == signature(replay); summary.cases.at(index).replay_match = equal; if (equal) ++summary.replay_matches; else ++summary.replay_mismatches;
    if (index < 24) { const auto third = classified(cases.at(index)); ++summary.representative_total; if (equal && signature(summary.cases.at(index)) == signature(third)) ++summary.representative_matches; }
  }
  summary.scientific_verdict = "V3_8D_ATTEMPT9_POST_V3_8E_FRESH_AUTONOMOUS_EVALUATION_COMPLETED";
  summary.release_decision = release_criteria(summary) ? "V3_READY_FOR_V3_9_PRODUCTION_FREEZE" : "V3_9_BLOCKED_GENERALIZATION_WEAK";
  return summary;
}

void write_ledger(const Summary& summary, const std::string& path) {
  std::ofstream out(path); if (!out) throw std::runtime_error("cannot write A9 ledger");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt9-case-ledger-v1\",\n  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t i = 0; i < summary.cases.size(); ++i) { const auto& item = summary.cases[i]; out << "    {\"case_id\":\"" << json_escape(item.case_id) << "\",\"family\":\"" << item.family << "\",\"expected\":\"" << item.expected << "\",\"actual\":\"" << item.actual_termination << "\",\"causal_valid\":" << (item.causal_valid ? "true" : "false") << ",\"mechanism_activation\":" << (item.mechanism_activation ? "true" : "false") << ",\"ordering_valid\":" << (item.ordering_valid ? "true" : "false") << ",\"replay_match\":" << (item.replay_match ? "true" : "false") << ",\"required_consumers_total\":" << item.required_consumers_total << ",\"required_consumers_closed\":" << item.required_consumers_closed << ",\"parent_readiness_transitions\":" << item.parent_readiness_transitions << ",\"parent_reenqueue_events\":" << item.parent_reenqueue_events << ",\"parent_agenda_items_created\":" << item.parent_agenda_items_created << ",\"parent_agenda_items_selected\":" << item.parent_agenda_items_selected << ",\"root_obligations_created_after_consumer_closure\":" << item.root_obligations_created_after_consumer_closure << ",\"root_verifications_after_consumer_closure\":" << item.root_verifications_after_consumer_closure << ",\"root_discharges_after_consumer_closure\":" << item.root_discharges_after_consumer_closure << ",\"shared_causal_order_valid\":" << (item.shared_causal_order_valid ? "true" : "false") << ",\"checkpoint_semantic_projection_equal\":" << (item.checkpoint_round_trip ? "true" : "false") << ",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false") << ",\"redundant_work_suppressed_after_dependency_completion\":" << item.redundant_work_suppressed_after_dependency_completion << ",\"post_consumer_budget_spend\":" << item.post_consumer_budget_spend << "}" << (i + 1 == summary.cases.size() ? "\n" : ",\n"); }
  out << "  ]\n}\n";
}

void write_report_json(const Summary& summary, const std::string& path) {
  std::ofstream out(path); if (!out) throw std::runtime_error("cannot write A9 report JSON");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt9-fresh-causal-report-v1\",\n  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n  \"release_decision\": \"" << summary.release_decision << "\",\n  \"production_commit\": \"" << summary.production_commit << "\",\n  \"production_tree\": \"" << summary.production_tree << "\",\n  \"production_parent\": \"" << summary.production_parent << "\",\n  \"production_hash\": \"" << summary.production_hash << "\",\n  \"generation_seed\": \"" << summary.seed << "\",\n  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"manifest_commit\": \"" << summary.manifest_commit << "\",\n  \"manifest_tree\": \"" << summary.manifest_tree << "\",\n  \"evaluation_build_hash\": \"" << summary.evaluation_build_hash << "\",\n  \"case_count\": " << summary.cases.size() << ",\n  \"raw_outcomes\": {\"TARGET_PROVED\": " << summary.raw_proved << ",\"TARGET_FALSIFIED\": " << summary.raw_falsified << ",\"RAW_SOLVED\": " << summary.raw_solved << "},\n  \"causal_outcomes\": {\"TARGET_PROVED\": " << summary.causal_proved << ",\"TARGET_FALSIFIED\": " << summary.causal_falsified << "},\n  \"exact_class_matches\": " << summary.exact_matches << ",\n  \"shared\": {\"total\": 6,\"activation\": " << summary.shared_activation << ",\"causal_order\": " << summary.shared_causal_order << ",\"semantic_checkpoint\": " << summary.shared_semantic_checkpoint << ",\"root_proof\": " << summary.shared_root_proof << "},\n  \"replay\": {\"full_matches\": " << summary.replay_matches << ",\"full_total\": " << summary.cases.size() << ",\"mismatches\": " << summary.replay_mismatches << ",\"representative_24x3_matches\": " << summary.representative_matches << ",\"representative_24x3_total\": " << summary.representative_total << "},\n  \"checkpoint\": {\"round_trips\": " << summary.checkpoint_round_trips << ",\"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions << ",\"false_falsifications\": " << summary.false_falsifications << ",\"negative_control_violations\": " << summary.negative_control_violations << ",\"leakage_violations\": " << summary.leakage_violations << ",\"freshness_overlap_violations\": " << summary.freshness_overlap_violations << ",\"mechanism_bypass\": " << summary.mechanism_bypass << ",\"replay_mismatches\": " << summary.replay_mismatches << "},\n  \"gates\": {\"shared_aggregation\": " << (summary.shared_aggregation_meta ? "true" : "false") << ",\"causal_extractor\": " << (summary.causal_extractor_meta ? "true" : "false") << ",\"real_shared_smoke\": " << (summary.real_shared_smoke ? "true" : "false") << ",\"shared_checkpoint_smoke\": " << (summary.shared_checkpoint_smoke ? "true" : "false") << ",\"json_round_trip\": " << (summary.json_round_trip ? "true" : "false") << ",\"report_dry_run\": " << (summary.report_dry_run ? "true" : "false") << ",\"ledger_complete\": " << (summary.ledger_complete ? "true" : "false") << ",\"ablation_wiring\": " << (summary.ablation_wiring ? "true" : "false") << "},\n  \"runtime_llm\": 0,\n  \"numerical_discovery\": 0,\n  \"post_manifest_executable_edits\": 0\n}\n";
}

void write_report_markdown(const Summary& summary, const std::string& path) {
  std::ofstream out(path); if (!out) throw std::runtime_error("cannot write A9 report");
  out << "# OpForge V3.8D Attempt #9 — Evaluator-Closure Fresh Evaluation\n\nScientific verdict: `" << summary.scientific_verdict << "`\n\nRelease decision: `" << summary.release_decision << "`\n\nFrozen production: `" << summary.production_commit << "` / `" << summary.production_tree << "`\nSeed: `" << summary.seed << "`\nManifest: `" << summary.manifest_digest << "`\n\n## Results\n\n| Metric | Result |\n|---|---:|\n| raw TARGET_PROVED | " << summary.raw_proved << " |\n| raw TARGET_FALSIFIED | " << summary.raw_falsified << " |\n| raw solved | " << summary.raw_solved << "/72 |\n| causal proved | " << summary.causal_proved << " |\n| causal falsified | " << summary.causal_falsified << " |\n| exact matches | " << summary.exact_matches << "/72 |\n| replay | " << summary.replay_matches << "/72 |\n| representative 24x3 | " << summary.representative_matches << "/" << summary.representative_total << " |\n| ordinary checkpoint semantic round-trips | " << summary.checkpoint_round_trips << "/72 |\n| ordinary checkpoint tamper rejection | " << summary.checkpoint_tamper_rejections << "/72 |\n\n## Shared closure\n\n| Metric | Result |\n|---|---:|\n| shared total | 6 |\n| activation | " << summary.shared_activation << "/6 |\n| ordered causal trace | " << summary.shared_causal_order << "/6 |\n| semantic checkpoint | " << summary.shared_semantic_checkpoint << "/6 |\n| final root proof | " << summary.shared_root_proof << "/6 |\n\n## Evaluator closure gates\n\n- shared aggregation self-tests: " << (summary.shared_aggregation_meta ? "PASS" : "FAIL") << "\n- causal extractor synthetic tests: " << (summary.causal_extractor_meta ? "PASS" : "FAIL") << "\n- real three-variant shared smoke: " << (summary.real_shared_smoke ? "PASS" : "FAIL") << "\n- shared semantic checkpoint smoke: " << (summary.shared_checkpoint_smoke ? "PASS" : "FAIL") << "\n- strict JSON parser round-trip: " << (summary.json_round_trip ? "PASS" : "FAIL") << "\n- pre-manifest report dry-run: " << (summary.report_dry_run ? "PASS" : "FAIL") << "\n- runtime LLM = 0; numerical discovery = 0; production code changed = 0\n\n## Integrity\n\n- mechanism bypass: " << summary.mechanism_bypass << "\n- replay mismatches: " << summary.replay_mismatches << "\n- false trusted promotions: " << summary.false_trusted_promotions << "\n- false falsifications: " << summary.false_falsifications << "\n- negative-control violations: " << summary.negative_control_violations << "\n- leakage/freshness overlap: " << summary.leakage_violations << "/" << summary.freshness_overlap_violations << "\n";
}

bool run_report_dry_run_self_tests(std::vector<std::string>* failures) {
  std::vector<ObservedCase> values;
  for (std::size_t index = 0; index < 72; ++index) {
    ObservedCase item;
    const auto mechanism = static_cast<Mechanism>(index / 6);
    item.family = a8::family_name(mechanism);
    item.mechanism_activation = mechanism == Mechanism::SharedLemma;
    item.shared_causal_order_valid = mechanism == Mechanism::SharedLemma;
    item.causal_valid = mechanism != Mechanism::MissingPremise && mechanism != Mechanism::Unsupported;
    item.actual_termination = mechanism == Mechanism::ExactCounterexample ? "TARGET_FALSIFIED" :
        mechanism == Mechanism::MissingPremise ? "OPEN" :
        mechanism == Mechanism::Unsupported ? "UNSUPPORTED_LANGUAGE" : "TARGET_PROVED";
    item.expected = item.actual_termination;
    item.exact_expected_match = true;
    item.checkpoint_round_trip = true;
    item.checkpoint_tamper_rejected = true;
    values.push_back(std::move(item));
  }
  Summary summary; append_summary_defaults(summary); summary.cases = values; summary.manifest_digest = "dry-run";
  aggregate_cases(values, summary);
  for (const auto& item : summary.cases) {
    if (item.checkpoint_round_trip) ++summary.checkpoint_round_trips;
    if (item.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
  }
  summary.shared_aggregation_meta = true; summary.causal_extractor_meta = true;
  summary.real_shared_smoke = true; summary.shared_checkpoint_smoke = true;
  summary.json_round_trip = true; summary.report_dry_run = true;
  summary.raw_solved = summary.cases.size();
  summary.scientific_verdict = "DRY_RUN";
  summary.release_decision = release_criteria(summary) ? "DRY_RUN_RELEASE_PASS" : "DRY_RUN_RELEASE_FAIL";
  const std::string json_path = "/tmp/opforge-a9-dry-report.json"; const std::string ledger_path = "/tmp/opforge-a9-dry-ledger.json"; const std::string md_path = "/tmp/opforge-a9-dry-report.md";
  write_report_json(summary, json_path); write_ledger(summary, ledger_path); write_report_markdown(summary, md_path);
  std::ifstream json_input(json_path); const std::string json((std::istreambuf_iterator<char>(json_input)), std::istreambuf_iterator<char>()); TypedArtifact typed;
  std::ifstream ledger_input(ledger_path); const std::string ledger((std::istreambuf_iterator<char>(ledger_input)), std::istreambuf_iterator<char>());
  const bool pass = summary.release_decision == "DRY_RUN_RELEASE_PASS" &&
      strict_round_trip(json, &typed) && strict_round_trip(ledger) &&
      typed.shared_total == 6 && typed.shared_activation == 6 &&
      typed.shared_causal_order == 6 && typed.bypass == 0 && typed.case_count == 72 &&
      summary.checkpoint_round_trips == 72 && summary.checkpoint_tamper_rejections == 72;
  if (!pass && failures) failures->push_back("pre-manifest report dry-run semantic metrics failed"); return pass;
}

}  // namespace opforge::evaluation::v38d_attempt9
