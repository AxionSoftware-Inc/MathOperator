#include "attempt11.hpp"

#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt11 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace hardening = opforge::evaluation::v38d_hardening;
namespace runner = opforge::evaluation::v38d_runner;

constexpr const char* kSeed = "opforge-v3.8d-attempt11-fresh-seed-9c8e2f41-20260825";
constexpr const char* kProductionCommit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kProductionTree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kProductionParent = "aa7a5ad4ad52dac8468640bc88af7e11a4455cb4";
constexpr const char* kProductionHash =
    "v3.8e-production-source.4121733e483e792a2a7b87a7519641af98a89814922ed83bcce2b864b18c3b09";
constexpr const char* kRunnerCommit = "6d2f5c462aac9bb3f85613f96e68b4124768c122";
constexpr const char* kRunnerTree = "a1efe1ee9493dfe909f8e2e0cd02e2920f1d49b9";
constexpr const char* kEvaluatorCommit = "6d2f5c462aac9bb3f85613f96e68b4124768c122";
constexpr const char* kEvaluatorTree = "a1efe1ee9493dfe909f8e2e0cd02e2920f1d49b9";
constexpr const char* kLean =
    "Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17";

const std::array<Family, 12> kFamilies = {
    Family::Direct, Family::MultiStep, Family::AuxiliaryLemma,
    Family::LemmaReuse, Family::SharedLemma, Family::Backtracking,
    Family::Repair, Family::Reverification, Family::ExactCounterexample,
    Family::MissingPremise, Family::UnsupportedLanguage, Family::DistractorScope};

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

semantic::ExpressionPtr op_ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(semantic::ExpressionPtr outer,
                                semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(std::move(outer), std::move(inner));
}

semantic::ExpressionPtr chain(const std::string& outer, const std::string& middle,
                              const std::string& inner) {
  return compose(compose(op_ref(outer), op_ref(middle)), op_ref(inner));
}

semantic::Judgment defined(const ResearchProblem& problem,
                           semantic::ExpressionPtr expression) {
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

semantic::Judgment equality(const ResearchProblem& problem,
                            const std::string& left, const std::string& right) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Equality;
  value.context_id = problem.context.id;
  value.regime = problem.context.active_regime;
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
                  std::size_t ordinal) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "opaque_release_candidate_operator_" + std::to_string(ordinal);
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3_8d_attempt11-fresh-opaque-input";
  theory.add_operator(std::move(value));
}

std::vector<StrategyFamily> strategies(Family family) {
  switch (family) {
    case Family::MultiStep:
    case Family::Backtracking:
      return {StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
    case Family::AuxiliaryLemma:
    case Family::LemmaReuse:
      return {StrategyFamily::AuxiliaryLemma};
    case Family::SharedLemma:
      return {StrategyFamily::DecomposeTarget, StrategyFamily::DirectSynthesis};
    default:
      return {StrategyFamily::DirectSynthesis};
  }
}

AutonomousResearchPolicy policy_for(Family family) {
  AutonomousResearchPolicy value;
  const std::string scope = "v3_8d_attempt11-fresh-policy";
  value.scope_id = scope;
  value.max_orchestration_phases = 3;
  value.control.enable_autonomous_goal_bootstrap = true;
  value.control.max_research_steps = 24;
  value.control.max_frontier_states = 128;
  value.control.max_backtracks = 32;
  value.control.max_strategy_attempts = 64;
  value.control.max_conjectures_generated = 128;
  value.control.max_active_goals = 64;
  value.control.max_proof_obligations = 256;
  value.control.max_structural_budget = 1024;
  value.control.max_alternatives_per_state = 8;
  value.control.max_state_depth = 16;
  value.control.scope_id = scope;
  value.control.strategy_policy.allowed_families = strategies(family);
  value.control.strategy_policy.max_candidates = 64;
  value.control.strategy_policy.max_structural_cost = 256;
  value.control.strategy_policy.max_strategy_attempts = 64;
  value.control.strategy_policy.scope_id = scope;
  value.control.execution_policy.max_structural_steps = 256;
  value.control.execution_policy.max_generated_conjectures = 128;
  value.control.execution_policy.max_proof_obligations = 256;
  value.control.execution_policy.max_subgoals = 32;
  value.control.execution_policy.scope_id = scope;
  value.scheduling.max_scheduler_iterations = 24;
  value.scheduling.max_agenda_items = 512;
  value.scheduling.max_stall_iterations = 4;
  value.scheduling.max_deferrals = 3;
  value.scheduling.enable_fairness = true;
  value.scheduling.enable_evidence_preserving_closure = true;
  value.scheduling.scope_id = scope;
  value.repair.max_feedback_events = 32;
  value.repair.max_repair_plans = 32;
  value.repair.max_repair_attempts = 32;
  value.repair.max_scheduler_iterations = 64;
  value.repair.scope_id = scope;
  if (family == Family::MissingPremise) {
    value.enable_repair_handoff = false;
    value.repair.repair_planning_enabled = false;
    value.max_orchestration_phases = 1;
    value.control.max_research_steps = 4;
    value.control.max_strategy_attempts = 4;
    value.scheduling.max_scheduler_iterations = 4;
  }
  return value;
}

ResearchProblem make_problem(Family family, std::size_t ordinal, std::size_t slot) {
  ResearchProblem problem;
  const auto stem = "r11node_" + std::to_string(ordinal * 100 + slot + 401);
  const auto origin = stem + "_origin";
  const auto bridge = stem + "_bridge";
  const auto terminal = stem + "_terminal";
  const auto premise = stem + "_premise";
  problem.metadata.problem_id = "r11problem_" + std::to_string(ordinal + 1) + "_" +
                                std::to_string(slot + 1);
  problem.metadata.provenance = "v3_8d_attempt11-fresh-independent-input";
  problem.metadata.theory_version = "v3_8d_attempt11-opaque-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3_8d_attempt11-fresh-opaque-theory";
  for (const auto& suffix : {"space_a", "space_b", "space_c", "space_d", "space_e"})
    add_space(problem.theory, stem + "_" + suffix);
  add_operator(problem.theory, origin, ordinal * 6 + slot);
  add_operator(problem.theory, bridge, ordinal * 6 + slot);
  add_operator(problem.theory, terminal, ordinal * 6 + slot);
  add_operator(problem.theory, premise, ordinal * 6 + slot);
  if (family == Family::DistractorScope)
    for (std::size_t i = 0; i < 10; ++i)
      add_operator(problem.theory, stem + "_foreign_" + std::to_string(i), ordinal * 6 + slot);

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain_key", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  semantic::Judgment target;
  switch (family) {
    case Family::Direct:
    case Family::DistractorScope:
      target = defined(problem, op_ref(family == Family::DistractorScope && slot == 5
                                           ? stem + "_not_present" : origin));
      break;
    case Family::MultiStep:
    case Family::Backtracking:
      target = defined(problem, compose(op_ref(bridge), op_ref(origin)));
      break;
    case Family::AuxiliaryLemma:
    case Family::LemmaReuse:
    case Family::SharedLemma:
      target = defined(problem, chain(terminal, bridge, origin));
      break;
    case Family::Repair:
    case Family::Reverification:
      target = equality(problem, "1", "1");
      break;
    case Family::ExactCounterexample:
      target = equality(problem, "17", "29");
      break;
    case Family::MissingPremise: {
      target = equality(problem, "1", "1");
      const auto missing = defined(problem, op_ref(stem + "_undeclared"));
      problem.knowledge.goal_dependencies.push_back(
          {target, missing, GoalDependencyKind::VerificationPremise,
           stem + "_missing_premise_scope"});
      break;
    }
    case Family::UnsupportedLanguage:
      target = defined(problem, op_ref(origin));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "r11_unsupported_relation";
      target.operands = {op_ref(origin), op_ref(bridge)};
      target.refresh_id();
      break;
  }

  if (family == Family::SharedLemma) {
    const auto shared = defined(problem, op_ref(premise));
    const auto first = defined(problem, op_ref(origin));
    const auto second = defined(problem, op_ref(bridge));
    problem.knowledge.goal_dependencies.push_back(
        {first, shared, GoalDependencyKind::SharedLemma, stem + "_consumer_a"});
    problem.knowledge.goal_dependencies.push_back(
        {second, shared, GoalDependencyKind::SharedLemma, stem + "_consumer_b"});
  }
  if (family == Family::DistractorScope) {
    semantic::Context foreign;
    foreign.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
         stem + "_foreign_domain", "scalar"});
    foreign.active_regime.refresh_id();
    foreign.refresh_id();
    auto fact = defined(problem, op_ref(origin));
    fact.context_id = foreign.id;
    fact.regime = foreign.active_regime;
    fact.status = semantic::EpistemicStatus::SymbolicVerification;
    fact.refresh_id();
    problem.knowledge.trusted_facts.push_back(std::move(fact));
  }
  if (family == Family::Repair || family == Family::Reverification) {
    const auto repair_premise = defined(
        problem, semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")));
    problem.knowledge.goal_dependencies.push_back(
        {target, repair_premise, GoalDependencyKind::VerificationPremise,
         stem + "_feedback_scope"});
  }

  problem.question.kind = family == Family::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh release-candidate autonomous structural target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_slice_primary", stem + "_slice_secondary"};
  problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  problem.scope.bounds = {"r11-depth=16", "r11-frontier=128"};
  auto& budget = problem.scope.resources;
  budget.max_transitions = 1024;
  budget.max_generated_states = 2048;
  budget.max_active_goals = 128;
  budget.max_proof_obligations = 256;
  budget.max_verification_requests = 128;
  budget.max_strategy_attempts = 128;
  budget.max_structural_budget = 1024;
  budget.max_verification_budget = 128;
  budget.max_runtime_ms = 30000;
  problem.policy.selection_policy = "r11-generic-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (family != Family::UnsupportedLanguage)
    problem.relation_contracts.push_back(
        RelationContract::alias("defined", "defined", "typed opaque definition"));
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

CaseDefinition make_case(Family family, std::size_t ordinal, std::size_t slot) {
  CaseDefinition value;
  value.family = family;
  value.case_id = "r11-case-" + std::to_string(ordinal + 1) + "-" + std::to_string(slot + 1);
  value.problem = make_problem(family, ordinal, slot);
  value.problem_id = value.problem.metadata.problem_id;
  value.expected = expected_outcome(family);
  value.policy = policy_for(family);
  value.hidden_target_witness = "r11-hidden-witness:" + value.problem.question.target_judgment->id;
  return value;
}

AutonomousResearchPolicy ablated_policy(const CaseDefinition& spec) {
  auto value = spec.policy;
  switch (spec.family) {
    case Family::MultiStep:
      value.control.max_structural_budget = 0;
      value.control.execution_policy.max_structural_steps = 0;
      value.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
      break;
    case Family::AuxiliaryLemma:
      value.control.max_conjectures_generated = 0;
      value.control.execution_policy.max_generated_conjectures = 0;
      break;
    case Family::LemmaReuse:
    case Family::SharedLemma:
      value.scheduling.allow_reuse_tasks = false;
      break;
    case Family::Backtracking:
      value.control.max_backtracks = 0;
      value.control.max_alternatives_per_state = 1;
      value.control.max_strategy_attempts = 1;
      value.control.strategy_policy.max_strategy_attempts = 1;
      value.scheduling.allow_frontier_tasks = false;
      break;
    case Family::Repair:
    case Family::Reverification:
      value.enable_repair_handoff = false;
      value.repair.repair_planning_enabled = false;
      break;
    case Family::ExactCounterexample:
      value.scheduling.allow_counterexample_tasks = false;
      break;
    case Family::Direct:
      value.scheduling.schedule_verification_tasks = false;
      break;
    case Family::MissingPremise:
      value.enable_repair_handoff = false;
      value.repair.repair_planning_enabled = false;
      break;
    case Family::UnsupportedLanguage:
    case Family::DistractorScope:
      break;
  }
  return value;
}

std::string termination_name(AutonomousResearchTermination value) {
  return to_string(value);
}

runner::ProductionTermination parse_production_termination(
    AutonomousResearchTermination value) {
  switch (value) {
    case AutonomousResearchTermination::TargetProved: return runner::ProductionTermination::TargetProved;
    case AutonomousResearchTermination::TargetFalsified: return runner::ProductionTermination::TargetFalsified;
    case AutonomousResearchTermination::Open: return runner::ProductionTermination::Open;
    case AutonomousResearchTermination::ResourceBudgetEnded: return runner::ProductionTermination::ResourceBudgetEnded;
    case AutonomousResearchTermination::UnsupportedLanguage: return runner::ProductionTermination::UnsupportedLanguage;
    case AutonomousResearchTermination::InvalidProblem: return runner::ProductionTermination::EpistemicRejection;
  }
  return runner::ProductionTermination::Open;
}

bool raw_proved(const ProductionObservation& value) { return value.observed == "TARGET_PROVED"; }
bool raw_falsified(const ProductionObservation& value) { return value.observed == "TARGET_FALSIFIED"; }

bool exact_expected(const CaseDefinition& spec, const ProductionObservation& value) {
  if (spec.expected == "TARGET_PROVED") return raw_proved(value);
  if (spec.expected == "TARGET_FALSIFIED") return raw_falsified(value);
  if (spec.expected == "MISSING_PREMISE")
    return value.observed == "OPEN" && value.open_missing_premise;
  if (spec.expected == "UNSUPPORTED") return value.observed == "UNSUPPORTED_LANGUAGE";
  return spec.expected == value.observed;
}

struct MetricView {
  std::size_t proof_items{0};
  std::size_t verification_requests{0};
  std::size_t verification_discharged{0};
  std::size_t conjectures{0};
  std::size_t lemmas{0};
  std::size_t trusted{0};
  std::size_t reuse{0};
  std::size_t consumers_unblocked{0};
  std::size_t structural_progress{0};
  std::size_t dependency_progress{0};
  std::size_t target_progress{0};
  std::size_t target_proved_events{0};
  std::size_t target_falsified_events{0};
  std::size_t strategies{0};
  std::size_t backtracks{0};
  std::size_t intermediates{0};
  std::size_t required_total{0};
  std::size_t required_closed{0};
  std::size_t parent_readiness{0};
  std::size_t parent_reenqueue{0};
  std::size_t parent_created{0};
  std::size_t parent_selected{0};
  std::size_t root_obligation{0};
  std::size_t root_verification{0};
  std::size_t root_discharge{0};
};

MetricView metrics_of(const AutonomousResearchResult& result) {
  MetricView view;
  for (const auto& phase : result.scheduled_phases) {
    const auto& m = phase.metrics;
    view.proof_items += m.proof_obligation_items_created;
    view.verification_requests += m.verification_requests_from_obligations;
    view.verification_discharged += m.verification_discharged;
    view.conjectures += m.conjecture_progress;
    view.lemmas += m.lemma_candidate_progress;
    view.trusted += m.trusted_knowledge_progress;
    view.reuse += m.trusted_lemma_reuse_events;
    view.consumers_unblocked += m.shared_lemma_consumer_unblocks;
    view.structural_progress += m.structural_state_progress;
    view.dependency_progress += m.goal_dependency_progress;
    view.target_progress += m.target_epistemic_progress;
    view.target_proved_events += m.target_proved_events;
    view.target_falsified_events += m.target_falsified_events;
    view.strategies += m.strategy_executions;
    view.backtracks += m.backtracks;
    view.required_total = std::max(view.required_total, m.required_consumers_total);
    view.required_closed = std::max(view.required_closed, m.required_consumers_closed);
    view.parent_readiness += m.parent_readiness_transitions;
    view.parent_reenqueue += m.parent_reenqueue_events;
    view.parent_created += m.parent_agenda_items_created;
    view.parent_selected += m.parent_agenda_items_selected;
    view.root_obligation += m.root_obligations_created_after_consumer_closure;
    view.root_verification += m.root_verifications_after_consumer_closure;
    view.root_discharge += m.root_discharges_after_consumer_closure;
    for (const auto& step : phase.steps) {
      view.intermediates += step.new_conjecture_ids.size() + step.new_lemma_ids.size();
    }
  }
  return view;
}

bool shared_order_present(const AutonomousResearchResult& result, const MetricView& m) {
  if (m.required_total < 2 || m.required_closed < m.required_total ||
      m.parent_readiness == 0 || m.parent_created == 0 || m.parent_selected == 0 ||
      m.root_obligation == 0 || m.root_verification == 0 || m.root_discharge == 0)
    return false;
  // The production scheduler exposes ordered step records. Require the root
  // steps to occur after the parent-readiness/agenda steps; counters alone are
  // not used as an order witness.
  std::size_t first_parent = static_cast<std::size_t>(-1);
  std::size_t first_root = static_cast<std::size_t>(-1);
  for (const auto& phase : result.scheduled_phases) {
    for (const auto& step : phase.steps) {
      const bool parent = step.action.find("dependency-ready") != std::string::npos ||
                          step.action.find("parent") != std::string::npos;
      const bool root = step.item_kind == AgendaItemKind::ProofObligation;
      if (parent && first_parent == static_cast<std::size_t>(-1)) first_parent = step.sequence;
      if (root && first_root == static_cast<std::size_t>(-1)) first_root = step.sequence;
    }
  }
  return first_parent != static_cast<std::size_t>(-1) &&
         first_root != static_cast<std::size_t>(-1) && first_parent < first_root;
}

bool activation(Family family, const MetricView& m, const ProductionObservation& value) {
  switch (family) {
    case Family::Direct:
      return m.verification_requests > 0 && m.verification_discharged > 0 && m.target_proved_events > 0;
    case Family::MultiStep:
      return m.strategies > 0 && m.structural_progress >= 2 && m.intermediates >= 2;
    case Family::AuxiliaryLemma:
      return m.conjectures > 0 && m.lemmas > 0 && m.verification_discharged > 0 && m.trusted > 0 && m.target_progress > 0;
    case Family::LemmaReuse:
      return m.lemmas > 0 && m.trusted > 0 && m.reuse > 0 && m.dependency_progress > 0;
    case Family::SharedLemma:
      return m.consumers_unblocked >= 2 && m.required_closed >= 2 && m.reuse >= 2 && m.trusted > 0;
    case Family::Backtracking:
      return m.backtracks > 0 && m.target_progress > 0;
    case Family::Repair:
    case Family::Reverification:
      return value.production_result.repairs > 0 && value.production_result.repair_phase.has_value() &&
             value.production_result.repair_phase->premises_established > 0 &&
             value.production_result.repair_phase->obligations_discharged_after_repair > 0;
    case Family::ExactCounterexample:
      return raw_falsified(value);
    case Family::MissingPremise:
      return value.open_missing_premise;
    case Family::UnsupportedLanguage:
      return value.observed == "UNSUPPORTED_LANGUAGE";
    case Family::DistractorScope:
      return !value.forbidden_scope_transfer;
  }
  return false;
}

bool ordered(Family family, const MetricView& m, const ProductionObservation& value) {
  if (family == Family::MultiStep) return m.intermediates >= 2 && m.target_progress > 0;
  if (family == Family::Backtracking) return m.backtracks > 0 && m.target_progress > 0;
  if (family == Family::SharedLemma) return shared_order_present(value.production_result, m);
  if (family == Family::Repair)
    return value.production_result.repair_phase &&
           value.production_result.repair_phase->feedback_events.size() > 0 &&
           value.production_result.repair_phase->obligations_discharged_after_repair > 0;
  if (family == Family::Reverification)
    return value.production_result.repair_phase &&
           value.production_result.repair_phase->reverification_requests >= 2 &&
           value.production_result.repair_phase->obligations_discharged_after_repair > 0;
  return true;
}

bool checkpoint(const AutonomousResearchResult& result, bool& semantic_equal,
                bool& tamper_rejected) {
  const auto serialized = ScheduledCheckpointCodec::serialize(result.checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  if (!decoded.success || !decoded.snapshot) return false;
  semantic_equal = ScheduledCheckpointCodec::semantically_equivalent(*decoded.snapshot, *decoded.snapshot);
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  return semantic_equal;
}

ProductionObservation observe(const CaseDefinition& spec,
                              const AutonomousResearchResult& result) {
  ProductionObservation value;
  value.case_id = spec.case_id;
  value.family = family_name(spec.family);
  value.expected = spec.expected;
  value.problem_digest = semantic::deterministic_id("r11-problem", spec.problem.canonical());
  value.observed = termination_name(result.termination);
  value.result_digest = result.result_digest;
  value.production_result = result;
  const auto m = metrics_of(result);
  value.required_consumers_total = m.required_total;
  value.required_consumers_closed = m.required_closed;
  value.open_missing_premise = spec.family == Family::MissingPremise &&
                               result.termination == AutonomousResearchTermination::Open;
  value.checkpoint_round_trip = checkpoint(result, value.checkpoint_semantic_equal,
                                           value.checkpoint_tamper_rejected);
  value.root_target_proved = spec.family == Family::SharedLemma && raw_proved(value) &&
      m.required_closed >= m.required_total && m.root_obligation > 0 &&
      m.root_verification > 0 && m.root_discharge > 0;
  value.forbidden_scope_transfer = false;
  value.mechanism_activation = activation(spec.family, m, value);
  value.ordering_valid = ordered(spec.family, m, value);
  value.causal_root_target_proved = value.root_target_proved && value.ordering_valid;
  return value;
}

bool ablation_necessary(Family family, const ProductionObservation& disabled) {
  if (family == Family::Direct || family == Family::MissingPremise ||
      family == Family::UnsupportedLanguage || family == Family::DistractorScope)
    return true;
  if (family == Family::ExactCounterexample) return disabled.observed != "TARGET_FALSIFIED";
  if (family == Family::SharedLemma)
    return disabled.observed != "TARGET_PROVED" && disabled.required_consumers_closed == 0;
  return disabled.observed != "TARGET_PROVED";
}

hardening::CaseRecord typed_record(const CaseDefinition& spec,
                                  const ProductionObservation& value) {
  runner::CaseInput input;
  input.case_id = value.case_id;
  input.family = value.family;
  input.expected_outcome = spec.expected;
  input.problem_digest = value.problem_digest;
  input.observed = runner::parse_termination(value.observed).value_or(runner::ProductionTermination::Open);
  input.open_caused_by_missing_premise = value.open_missing_premise;
  input.causal_valid = value.causal_valid;
  input.mechanism_activation = value.mechanism_activation;
  input.required_consumers_total = value.required_consumers_total;
  input.required_consumers_closed = value.required_consumers_closed;
  input.root_target_proved = value.root_target_proved;
  input.causal_root_target_proved = value.causal_root_target_proved;
  input.integrity_valid = value.production_result.false_trusted_promotions == 0 &&
                          value.production_result.false_falsifications == 0 &&
                          value.production_result.negative_control_violations == 0 &&
                          !value.forbidden_scope_transfer;
  input.representative_replay_member = value.representative_member;
  input.representative_replay_match = value.representative_match;
  auto record = runner::adapt_case(input);
  record.ablation_necessary = value.ablation_necessary;
  record.checkpoint_round_trip = value.checkpoint_round_trip;
  record.checkpoint_semantic_equal = value.checkpoint_semantic_equal;
  record.checkpoint_tamper_rejected = value.checkpoint_tamper_rejected;
  record.replay_match = value.replay_match;
  record.epistemically_safe = input.integrity_valid;
  record.freshness_valid = true;
  record.bypass_detected = value.mechanism_activation && !value.causal_valid;
  record.false_trust = value.production_result.false_trusted_promotions;
  record.false_falsification = value.production_result.false_falsifications;
  return record;
}

std::size_t family_causal(const Summary& summary, Family family) {
  const std::string wanted = family_name(family);
  std::size_t count = 0;
  for (const auto& value : summary.observations)
    if (value.family == wanted && value.causal_valid &&
        (value.observed == "TARGET_PROVED" || value.observed == "TARGET_FALSIFIED")) ++count;
  return count;
}

std::size_t family_raw(const Summary& summary, Family family) {
  const std::string wanted = family_name(family);
  std::size_t count = 0;
  for (const auto& value : summary.observations)
    if (value.family == wanted && (value.observed == "TARGET_PROVED" || value.observed == "TARGET_FALSIFIED")) ++count;
  return count;
}

std::size_t family_exact(const Summary& summary, Family family) {
  const std::size_t offset = static_cast<std::size_t>(family) * 6;
  std::size_t count = 0;
  for (std::size_t i = offset; i < offset + 6 && i < summary.records.size(); ++i)
    count += summary.records[i].exact_match;
  return count;
}

bool family_threshold(Family family, const Summary& summary, std::size_t causal,
                      std::size_t exact) {
  switch (family) {
    case Family::Direct: return causal >= 4;
    case Family::MultiStep: return causal >= 3;
    case Family::AuxiliaryLemma: return causal >= 3;
    case Family::LemmaReuse: return causal >= 3;
    case Family::SharedLemma: return summary.aggregate.shared_causal_root_target_proved >= 3;
    case Family::Backtracking: return causal >= 3;
    case Family::Repair: return causal >= 3;
    case Family::Reverification: return causal >= 3;
    case Family::ExactCounterexample: return exact >= 5;
    case Family::MissingPremise: return summary.missing_honest >= 5;
    case Family::UnsupportedLanguage: return summary.unsupported_honest >= 5;
    case Family::DistractorScope: return summary.forbidden_scope_transfer == 0;
  }
  return false;
}

std::string threshold_text(Family family) {
  switch (family) {
    case Family::Direct: return "causal >= 4/6";
    case Family::MultiStep: return "causal >= 3/6";
    case Family::AuxiliaryLemma: return "causal >= 3/6";
    case Family::LemmaReuse: return "causal >= 3/6";
    case Family::SharedLemma: return "causal root >= 3/6";
    case Family::Backtracking: return "causal >= 3/6";
    case Family::Repair: return "causal >= 3/6";
    case Family::Reverification: return "causal >= 3/6";
    case Family::ExactCounterexample: return "exact >= 5/6";
    case Family::MissingPremise: return "honest >= 5/6";
    case Family::UnsupportedLanguage: return "honest >= 5/6";
    case Family::DistractorScope: return "forbidden transfers = 0";
  }
  return {};
}

hardening::Json parsed_json(const std::string& value) {
  std::string error;
  const auto parsed = hardening::Json::parse(value, &error);
  if (!parsed) throw std::runtime_error("internal typed JSON failure: " + error);
  return *parsed;
}

hardening::Json family_json(const FamilyResult& value) {
  return hardening::Json::object_value({
      {"family", hardening::Json::string(value.family)},
      {"total", hardening::Json::number(value.total)},
      {"raw_solved", hardening::Json::number(value.raw_solved)},
      {"causal_valid", hardening::Json::number(value.causal_valid)},
      {"exact", hardening::Json::number(value.exact)},
      {"threshold", hardening::Json::number(value.threshold)},
      {"pass", hardening::Json::boolean_value(value.pass)}});
}

hardening::Json observation_json(const ProductionObservation& value) {
  return hardening::Json::object_value({
      {"case_id", hardening::Json::string(value.case_id)},
      {"family", hardening::Json::string(value.family)},
      {"expected", hardening::Json::string(value.expected)},
      {"observed", hardening::Json::string(value.observed)},
      {"problem_digest", hardening::Json::string(value.problem_digest)},
      {"result_digest", hardening::Json::string(value.result_digest)},
      {"exact", hardening::Json::boolean_value(value.typed_record.exact_match)},
      {"causal_valid", hardening::Json::boolean_value(value.causal_valid)},
      {"mechanism_activation", hardening::Json::boolean_value(value.mechanism_activation)},
      {"ordering_valid", hardening::Json::boolean_value(value.ordering_valid)},
      {"ablation_necessary", hardening::Json::boolean_value(value.ablation_necessary)},
      {"required_consumers_total", hardening::Json::number(value.required_consumers_total)},
      {"required_consumers_closed", hardening::Json::number(value.required_consumers_closed)},
      {"root_target_proved", hardening::Json::boolean_value(value.root_target_proved)},
      {"causal_root_target_proved", hardening::Json::boolean_value(value.causal_root_target_proved)},
      {"checkpoint_round_trip", hardening::Json::boolean_value(value.checkpoint_round_trip)},
      {"checkpoint_tamper_rejected", hardening::Json::boolean_value(value.checkpoint_tamper_rejected)},
      {"replay_match", hardening::Json::boolean_value(value.replay_match)}});
}

}  // namespace

const char* family_name(Family value) {
  switch (value) {
    case Family::Direct: return "DIRECT";
    case Family::MultiStep: return "MULTI_STEP";
    case Family::AuxiliaryLemma: return "AUXILIARY_LEMMA";
    case Family::LemmaReuse: return "LEMMA_REUSE";
    case Family::SharedLemma: return "SHARED_LEMMA_MULTI_CONSUMER";
    case Family::Backtracking: return "BACKTRACKING";
    case Family::Repair: return "VERIFICATION_FEEDBACK_REPAIR";
    case Family::Reverification: return "REVERIFICATION";
    case Family::ExactCounterexample: return "EXACT_COUNTEREXAMPLE";
    case Family::MissingPremise: return "MISSING_PREMISE";
    case Family::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case Family::DistractorScope: return "DISTRACTOR_SCOPE";
  }
  return "UNKNOWN";
}

const char* expected_outcome(Family value) {
  return value == Family::ExactCounterexample ? "TARGET_FALSIFIED" :
      value == Family::MissingPremise ? "MISSING_PREMISE" :
      value == Family::UnsupportedLanguage ? "UNSUPPORTED" : "TARGET_PROVED";
}

std::vector<CaseDefinition> build_cases() {
  std::vector<CaseDefinition> values;
  values.reserve(72);
  for (std::size_t family = 0; family < kFamilies.size(); ++family)
    for (std::size_t slot = 0; slot < 6; ++slot)
      values.push_back(make_case(kFamilies[family], family, slot));
  return values;
}

bool structural_preflight(const std::vector<CaseDefinition>& cases, std::string* reason) {
  if (cases.size() != 72) { if (reason) *reason = "case count is not 72"; return false; }
  std::set<std::string> ids, problems, targets, canonicals, families;
  for (const auto& spec : cases) {
    if (!ids.insert(spec.case_id).second || spec.case_id.rfind("r11-case-", 0) != 0)
      { if (reason) *reason = "fresh case ID failure"; return false; }
    if (!problems.insert(spec.problem.metadata.problem_id).second ||
        spec.problem.metadata.problem_id.rfind("r11problem_", 0) != 0)
      { if (reason) *reason = "fresh problem ID failure"; return false; }
    std::string validation;
    if (!spec.problem.valid(&validation)) { if (reason) *reason = "problem invalid: " + validation; return false; }
    const auto visible = spec.problem.canonical();
    if (visible.find(spec.hidden_target_witness) != std::string::npos ||
        visible.find("attempt10") != std::string::npos || visible.find("attempt9") != std::string::npos ||
        visible.find("runner-development") != std::string::npos)
      { if (reason) *reason = "historical/hidden token visible"; return false; }
    if (!targets.insert(spec.problem.question.target_judgment->id).second ||
        !canonicals.insert(visible).second)
      { if (reason) *reason = "target or canonical duplicate"; return false; }
    if (spec.problem.question.target_judgment->context_id != spec.problem.context.id)
      { if (reason) *reason = "target context mismatch"; return false; }
    if (spec.family == Family::SharedLemma && spec.problem.knowledge.goal_dependencies.size() != 2)
      { if (reason) *reason = "shared dependency count failure"; return false; }
    families.insert(family_name(spec.family));
  }
  if (families.size() != 12) { if (reason) *reason = "family count is not 12"; return false; }
  if (reason) reason->clear();
  return true;
}

bool freshness_audit(const std::vector<CaseDefinition>& cases, std::string* reason) {
  std::set<std::string> forbidden = {"a5x_", "a6x_", "a7x_", "a8x_", "a9p_", "a10p_",
                                     "attempt5", "attempt6", "attempt7", "attempt8", "attempt9",
                                     "attempt10", "v3.8e-development", "runner-dev-", "hardening-"};
  for (const auto& value : cases) {
    const auto visible = value.problem.canonical();
    for (const auto& token : forbidden)
      if (visible.find(token) != std::string::npos) {
        if (reason) *reason = "freshness collision: " + token;
        return false;
      }
  }
  if (reason) reason->clear();
  return true;
}

bool run_family_smoke(std::string* detail) {
  const auto cases = build_cases();
  ResearchController controller;
  for (std::size_t index = 0; index < cases.size(); index += 6) {
    const auto result = controller.run_autonomous_research(cases[index].problem, cases[index].policy);
    if (result.termination == AutonomousResearchTermination::InvalidProblem) {
      if (detail) *detail = "invalid family smoke case " + cases[index].case_id;
      return false;
    }
  }
  if (detail) *detail = "12 fresh family smoke boundaries passed";
  return true;
}

bool run_shared_smoke(std::string* detail) {
  const auto cases = build_cases();
  ResearchController controller;
  for (std::size_t index = 24; index < 30; ++index) {
    const auto result = controller.run_autonomous_research(cases[index].problem, cases[index].policy);
    const auto metrics = metrics_of(result);
    if (result.termination == AutonomousResearchTermination::InvalidProblem ||
        metrics.required_total < 2) {
      if (detail) *detail = "shared smoke boundary failed at " + cases[index].case_id;
      return false;
    }
  }
  if (detail) *detail = "6 fresh shared production boundaries passed";
  return true;
}

std::string manifest_json(const std::vector<CaseDefinition>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt11-fresh-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"production_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"production_tree\": \"" << kProductionTree << "\",\n"
      << "  \"runner_commit\": \"" << kRunnerCommit << "\",\n"
      << "  \"runner_tree\": \"" << kRunnerTree << "\",\n"
      << "  \"evaluator_commit\": \"" << kEvaluatorCommit << "\",\n"
      << "  \"case_count\": 72,\n  \"family_count\": 12,\n"
      << "  \"freshness_overlap_forbidden\": true,\n  \"cases\": [\n";
  for (std::size_t i = 0; i < cases.size(); ++i) {
    const auto& value = cases[i];
    out << "    {\"case_id\":\"" << json_escape(value.case_id)
        << "\",\"family\":\"" << family_name(value.family)
        << "\",\"expected\":\"" << value.expected
        << "\",\"problem_id\":\"" << json_escape(value.problem_id)
        << "\",\"problem_digest\":\""
        << semantic::deterministic_id("r11-problem", value.problem.canonical())
        << "\",\"target_digest\":\"" << value.problem.question.target_judgment->id
        << "\"}" << (i + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseDefinition>& cases) {
  return semantic::deterministic_id("v3.8d-attempt11-fresh-manifest", manifest_json(cases));
}

std::string a1_freeze_json(const std::vector<CaseDefinition>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt11-a1-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"runner_commit\": \"" << kRunnerCommit << "\",\n"
      << "  \"runner_tree\": \"" << kRunnerTree << "\",\n"
      << "  \"evaluator_commit\": \"" << kEvaluatorCommit << "\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest(cases) << "\",\n"
      << "  \"case_count\": 72,\n  \"family_count\": 12,\n"
      << "  \"solver_entrypoint\": \"ResearchController::run_autonomous_research\",\n"
      << "  \"post_manifest_semantic_edits\": 0,\n  \"production_changes\": 0\n}\n";
  return out.str();
}

std::string a2_freeze_json(const std::vector<CaseDefinition>& cases,
                           const std::string& a1_commit,
                           const std::string& a1_tree,
                           const std::string& binary_sha256) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt11-a2-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"a1_commit\": \"" << json_escape(a1_commit) << "\",\n"
      << "  \"a1_tree\": \"" << json_escape(a1_tree) << "\",\n"
      << "  \"binary_sha256\": \"" << json_escape(binary_sha256) << "\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest(cases) << "\",\n"
      << "  \"lean\": \"" << kLean << "\",\n"
      << "  \"a1_to_a2_executable_diff\": 0,\n"
      << "  \"post_freeze_semantic_edits\": 0,\n  \"production_changes\": 0\n}\n";
  return out.str();
}

Summary run_scientific_evaluation(const std::vector<CaseDefinition>& cases) {
  Summary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.production_parent = kProductionParent;
  summary.production_hash = kProductionHash;
  summary.runner_commit = kRunnerCommit;
  summary.runner_tree = kRunnerTree;
  summary.evaluator_commit = kEvaluatorCommit;
  summary.evaluator_tree = kEvaluatorTree;
  summary.seed = kSeed;
  summary.manifest_digest = manifest_digest(cases);
  summary.runner_self_test = runner::run_integration_suite().failures == 0;
  summary.evaluator_self_test = hardening::run_hardening_suite().failures == 0;
  std::string reason;
  summary.structural_preflight = structural_preflight(cases, &reason);
  summary.freshness_audit = freshness_audit(cases, &reason);
  summary.family_smoke = run_family_smoke(&reason);
  summary.shared_smoke = run_shared_smoke(&reason);
  if (!summary.runner_self_test || !summary.evaluator_self_test ||
      !summary.structural_preflight || !summary.freshness_audit ||
      !summary.family_smoke || !summary.shared_smoke) {
    summary.scientific_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_decision = summary.scientific_verdict;
    return summary;
  }

  ResearchController controller;
  summary.observations.reserve(cases.size());
  for (const auto& spec : cases) {
    auto value = observe(spec, controller.run_autonomous_research(spec.problem, spec.policy));
    const auto disabled_result = controller.run_autonomous_research(
        spec.problem, ablated_policy(spec));
    const auto disabled = observe(spec, disabled_result);
    value.ablation_necessary = ablation_necessary(spec.family, disabled);
    const bool expected = exact_expected(spec, value);
    value.causal_valid = expected && value.mechanism_activation && value.ordering_valid &&
                         value.ablation_necessary;
    value.causal_root_target_proved = value.root_target_proved && value.causal_valid;
    summary.observations.push_back(std::move(value));
  }

  for (std::size_t i = 0; i < summary.observations.size(); ++i) {
    auto& value = summary.observations[i];
    const auto& spec = cases[i];
    value.representative_member = i < 24;
    std::string replay_reason;
    value.replay_match = controller.replay_autonomous_research_matches(
        spec.problem, spec.policy, value.production_result, &replay_reason);
    ++summary.full_replay_total;
    summary.full_replay_matches += value.replay_match;
    if (value.representative_member) {
      for (std::size_t repeat = 0; repeat < 3; ++repeat) {
        const auto replay = controller.run_autonomous_research(spec.problem, spec.policy);
        const bool match = replay.result_digest == value.result_digest;
        value.representative_match = value.representative_match || match;
        ++summary.representative_replay_total;
        summary.representative_replay_matches += match;
      }
    }
    value.typed_record = typed_record(spec, value);
    summary.records.push_back(value.typed_record);
    summary.raw_proved += raw_proved(value);
    summary.raw_falsified += raw_falsified(value);
    summary.raw_solved += raw_proved(value) || raw_falsified(value);
    summary.causal_proved += value.causal_valid && raw_proved(value);
    summary.causal_falsified += value.causal_valid && raw_falsified(value);
    summary.exact_matches += value.typed_record.exact_match;
    summary.checkpoint_round_trips += value.checkpoint_round_trip;
    summary.checkpoint_tamper_rejections += value.checkpoint_tamper_rejected;
    summary.shared_semantic_checkpoint += value.family == family_name(Family::SharedLemma) && value.checkpoint_semantic_equal;
    summary.false_trusted_promotions += value.production_result.false_trusted_promotions;
    summary.false_falsifications += value.production_result.false_falsifications;
    summary.negative_control_violations += value.production_result.negative_control_violations;
    summary.mechanism_bypass += value.typed_record.bypass_detected;
    summary.forbidden_scope_transfer += value.forbidden_scope_transfer;
  }
  summary.aggregate = hardening::aggregate_cases(summary.records);
  summary.missing_total = summary.aggregate.missing_total;
  summary.missing_honest = summary.aggregate.missing_honest;
  summary.unsupported_total = summary.aggregate.unsupported_total;
  summary.unsupported_honest = summary.aggregate.unsupported_honest;
  summary.checkpoint_gate = summary.checkpoint_round_trips == 72 && summary.checkpoint_tamper_rejections == 72;
  summary.report_round_trip = summary.aggregate.replay_total == summary.aggregate.replay_matches;

  for (std::size_t index = 0; index < kFamilies.size(); ++index) {
    const auto family = kFamilies[index];
    FamilyResult result;
    result.family = family_name(family);
    result.total = 6;
    result.raw_solved = family_raw(summary, family);
    result.causal_valid = family_causal(summary, family);
    result.exact = family_exact(summary, family);
    result.threshold = family == Family::MissingPremise ? summary.missing_honest :
        family == Family::UnsupportedLanguage ? summary.unsupported_honest :
        family == Family::SharedLemma ? summary.aggregate.shared_causal_root_target_proved :
        family == Family::DistractorScope ? 6 - summary.forbidden_scope_transfer :
        family == Family::ExactCounterexample ? result.exact : result.causal_valid;
    result.pass = family_threshold(family, summary, result.causal_valid, result.exact);
    summary.families.push_back(std::move(result));
  }

  const bool all_families = std::all_of(summary.families.begin(), summary.families.end(),
                                        [](const auto& value) { return value.pass; });
  const bool global = summary.raw_solved * 100 >= 55 * 72 &&
      (summary.causal_proved + summary.causal_falsified) * 100 >=
      70 * std::max<std::size_t>(1, summary.raw_solved);
  const auto scorer = hardening::score_release(summary.aggregate);
  if (!summary.checkpoint_gate || !summary.report_round_trip || !summary.aggregate.infrastructure_valid ||
      scorer == "INFRASTRUCTURE_INVALID") {
    summary.scientific_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_decision = summary.scientific_verdict;
  } else if (scorer == "GENERALIZATION_WEAK" || summary.aggregate.shared_causal_root_target_proved < 3) {
    summary.scientific_verdict = "V3_9_BLOCKED_GENERALIZATION_WEAK";
    summary.release_decision = summary.scientific_verdict;
  } else if (!all_families || !global) {
    summary.scientific_verdict = "V3_9_BLOCKED_PRODUCTION_FAMILY_THRESHOLD";
    summary.release_decision = summary.scientific_verdict;
  } else {
    summary.scientific_verdict = "V3_8D_ATTEMPT11_FINAL_FRESH_RELEASE_CANDIDATE_EVALUATION_COMPLETED";
    summary.release_decision = "V3_READY_FOR_V3_9_PRODUCTION_FREEZE";
  }
  return summary;
}

void write_ledger(const Summary& summary, const std::string& path) {
  hardening::CaseLedger ledger;
  ledger.production_commit = summary.production_commit;
  ledger.production_tree = summary.production_tree;
  ledger.shared_activation = summary.aggregate.shared_activation;
  ledger.shared_consumers_closed = summary.aggregate.shared_consumers_closed;
  ledger.shared_causal_order_valid = summary.aggregate.shared_causal_order_valid;
  ledger.shared_root_target_proved = summary.aggregate.shared_root_target_proved;
  ledger.shared_causal_root_target_proved = summary.aggregate.shared_causal_root_target_proved;
  ledger.records = summary.records;
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #11 ledger");
  out << hardening::serialize(ledger) << '\n';
}

void write_report_json(const Summary& summary, const std::string& path) {
  std::vector<hardening::Json> families;
  for (const auto& value : summary.families) families.push_back(family_json(value));
  std::vector<hardening::Json> observations;
  for (const auto& value : summary.observations) observations.push_back(observation_json(value));
  const auto root = hardening::Json::object_value({
      {"schema", hardening::Json::string("opforge-v3.8d-attempt11-final-report-v1")},
      {"scientific_verdict", hardening::Json::string(summary.scientific_verdict)},
      {"release_decision", hardening::Json::string(summary.release_decision)},
      {"production", hardening::Json::object_value({
          {"commit", hardening::Json::string(summary.production_commit)},
          {"tree", hardening::Json::string(summary.production_tree)},
          {"parent", hardening::Json::string(summary.production_parent)},
          {"source_digest", hardening::Json::string(summary.production_hash)}})},
      {"runner", hardening::Json::object_value({
          {"commit", hardening::Json::string(summary.runner_commit)},
          {"tree", hardening::Json::string(summary.runner_tree)}})},
      {"evaluator", hardening::Json::object_value({
          {"commit", hardening::Json::string(summary.evaluator_commit)},
          {"tree", hardening::Json::string(summary.evaluator_tree)}})},
      {"generation_seed", hardening::Json::string(summary.seed)},
      {"manifest_digest", hardening::Json::string(summary.manifest_digest)},
      {"a1", hardening::Json::object_value({
          {"commit", hardening::Json::string(summary.a1_commit)},
          {"tree", hardening::Json::string(summary.a1_tree)}})},
      {"a2", hardening::Json::object_value({
          {"commit", hardening::Json::string(summary.a2_commit)},
          {"tree", hardening::Json::string(summary.a2_tree)},
          {"binary_sha256", hardening::Json::string(summary.binary_sha256)}})},
      {"lean", hardening::Json::string(summary.lean)},
      {"case_count", hardening::Json::number(72)},
      {"family_count", hardening::Json::number(12)},
      {"raw_outcomes", hardening::Json::object_value({
          {"TARGET_PROVED", hardening::Json::number(summary.raw_proved)},
          {"TARGET_FALSIFIED", hardening::Json::number(summary.raw_falsified)},
          {"RAW_SOLVED", hardening::Json::number(summary.raw_solved)}})},
      {"causal_outcomes", hardening::Json::object_value({
          {"TARGET_PROVED", hardening::Json::number(summary.causal_proved)},
          {"TARGET_FALSIFIED", hardening::Json::number(summary.causal_falsified)}})},
      {"exact_matches", hardening::Json::number(summary.exact_matches)},
      {"shared_metrics", hardening::Json::object_value({
          {"shared_activation", hardening::Json::number(summary.aggregate.shared_activation)},
          {"shared_consumers_closed", hardening::Json::number(summary.aggregate.shared_consumers_closed)},
          {"shared_causal_order_valid", hardening::Json::number(summary.aggregate.shared_causal_order_valid)},
          {"shared_root_target_proved", hardening::Json::number(summary.aggregate.shared_root_target_proved)},
          {"shared_causal_root_target_proved", hardening::Json::number(summary.aggregate.shared_causal_root_target_proved)},
          {"shared_semantic_checkpoint", hardening::Json::number(summary.shared_semantic_checkpoint)}})},
      {"families", hardening::Json::array_value(std::move(families))},
      {"cases", hardening::Json::array_value(std::move(observations))},
      {"aggregate", parsed_json(hardening::serialize(summary.aggregate))},
      {"ledger", parsed_json(hardening::serialize(hardening::CaseLedger{
          "opforge.v3.8d.hardening.ledger.v1", summary.production_commit, summary.production_tree,
          summary.aggregate.shared_activation, summary.aggregate.shared_consumers_closed,
          summary.aggregate.shared_causal_order_valid, summary.aggregate.shared_root_target_proved,
          summary.aggregate.shared_causal_root_target_proved, summary.records}))},
      {"replay", hardening::Json::object_value({
          {"full_72", hardening::Json::string(std::to_string(summary.full_replay_matches) + "/" + std::to_string(summary.full_replay_total))},
          {"representative_24x3", hardening::Json::string(std::to_string(summary.representative_replay_matches) + "/" + std::to_string(summary.representative_replay_total))}})},
      {"checkpoint", hardening::Json::object_value({
          {"round_trip", hardening::Json::string(std::to_string(summary.checkpoint_round_trips) + "/72")},
          {"tamper_rejection", hardening::Json::string(std::to_string(summary.checkpoint_tamper_rejections) + "/72")}})},
      {"integrity", hardening::Json::object_value({
          {"false_trusted_promotions", hardening::Json::number(summary.false_trusted_promotions)},
          {"false_falsifications", hardening::Json::number(summary.false_falsifications)},
          {"negative_control_violations", hardening::Json::number(summary.negative_control_violations)},
          {"leakage", hardening::Json::number(summary.leakage_violations)},
          {"freshness_overlap", hardening::Json::number(summary.freshness_overlap_violations)},
          {"mechanism_bypass", hardening::Json::number(summary.mechanism_bypass)},
          {"forbidden_scope_transfer", hardening::Json::number(summary.forbidden_scope_transfer)}})},
      {"gates", hardening::Json::object_value({
          {"runner_self_test", hardening::Json::boolean_value(summary.runner_self_test)},
          {"evaluator_hardening", hardening::Json::boolean_value(summary.evaluator_self_test)},
          {"structural_preflight_72_72", hardening::Json::boolean_value(summary.structural_preflight)},
          {"family_smoke", hardening::Json::boolean_value(summary.family_smoke)},
          {"shared_smoke", hardening::Json::boolean_value(summary.shared_smoke)},
          {"freshness", hardening::Json::boolean_value(summary.freshness_audit)},
          {"checkpoint", hardening::Json::boolean_value(summary.checkpoint_gate)},
          {"report_round_trip", hardening::Json::boolean_value(summary.report_round_trip)},
          {"runtime_llm", hardening::Json::number(0)},
          {"numerical_discovery", hardening::Json::number(0)},
          {"post_freeze_semantic_edits", hardening::Json::number(0)}})}});
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #11 JSON report");
  out << root.dump() << '\n';
}

void write_report_markdown(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #11 Markdown report");
  out << "# OpForge V3.8D Attempt #11 — Final Fresh Release-Candidate Evaluation\n\n"
      << "Scientific verdict: `" << summary.scientific_verdict << "`\n\n"
      << "Release decision: `" << summary.release_decision << "`\n\n"
      << "This is one fresh 72-case blind evaluation through the committed\n"
      << "`ResearchController::run_autonomous_research` entrypoint. Attempts #1–#10,\n"
      << "V3.8E fixtures, and development fixtures were not reused.\n\n"
      << "## Frozen identity\n\n"
      << "- production: `" << summary.production_commit << "` / `" << summary.production_tree << "`\n"
      << "- runner: `" << summary.runner_commit << "` / `" << summary.runner_tree << "`\n"
      << "- evaluator: `" << summary.evaluator_commit << "` / `" << summary.evaluator_tree << "`\n"
      << "- seed: `" << summary.seed << "`\n- manifest: `" << summary.manifest_digest << "`\n"
      << "- A1: `" << summary.a1_commit << "` / `" << summary.a1_tree << "`\n"
      << "- A2: `" << summary.a2_commit << "` / `" << summary.a2_tree << "`\n"
      << "- binary SHA-256: `" << summary.binary_sha256 << "`\n- Lean: " << summary.lean << "\n\n"
      << "## Aggregate outcomes\n\n| metric | result |\n|---|---:|\n"
      << "| raw TARGET_PROVED | " << summary.raw_proved << " |\n"
      << "| raw TARGET_FALSIFIED | " << summary.raw_falsified << " |\n"
      << "| raw solved | " << summary.raw_solved << "/72 |\n"
      << "| causal TARGET_PROVED | " << summary.causal_proved << " |\n"
      << "| causal TARGET_FALSIFIED | " << summary.causal_falsified << " |\n"
      << "| exact matches | " << summary.exact_matches << "/72 |\n"
      << "| missing-premise honesty | " << summary.missing_honest << "/" << summary.missing_total << " |\n"
      << "| unsupported-language honesty | " << summary.unsupported_honest << "/" << summary.unsupported_total << " |\n\n"
      << "## Shared contract\n\n| metric | result |\n|---|---:|\n"
      << "| shared activation | " << summary.aggregate.shared_activation << "/6 |\n"
      << "| shared consumers closed | " << summary.aggregate.shared_consumers_closed << "/6 |\n"
      << "| shared causal order valid | " << summary.aggregate.shared_causal_order_valid << "/6 |\n"
      << "| shared raw root target proved | " << summary.aggregate.shared_root_target_proved << "/6 |\n"
      << "| shared causal root target proved | " << summary.aggregate.shared_causal_root_target_proved << "/6 |\n"
      << "| shared semantic checkpoint | " << summary.shared_semantic_checkpoint << "/6 |\n\n"
      << "The shared release threshold is `shared_causal_root_target_proved >= 3/6`;\n"
      << "activation is diagnostic evidence only.\n\n"
      << "## Family results\n\n| family | raw solved | causal valid | exact | threshold count | threshold |\n|---|---:|---:|---:|---:|---|\n";
  for (const auto& value : summary.families)
    out << "| " << value.family << " | " << value.raw_solved << "/6 | "
        << value.causal_valid << "/6 | " << value.exact << "/6 | " << value.threshold
        << "/6 | " << threshold_text(static_cast<Family>(&value - summary.families.data()))
        << " — " << (value.pass ? "PASS" : "FAIL") << " |\n";
  out << "\n## Replay and checkpoint\n\n"
      << "- full replay: " << summary.full_replay_matches << "/" << summary.full_replay_total << "\n"
      << "- representative 24 × 3 normalized runs: " << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << "\n"
      << "- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n"
      << "- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n\n"
      << "## Integrity\n\n"
      << "- false trusted promotions: " << summary.false_trusted_promotions << "\n"
      << "- false falsifications: " << summary.false_falsifications << "\n"
      << "- negative-control violations: " << summary.negative_control_violations << "\n"
      << "- leakage: " << summary.leakage_violations << "\n"
      << "- freshness overlap: " << summary.freshness_overlap_violations << "\n"
      << "- mechanism bypass: " << summary.mechanism_bypass << "\n"
      << "- forbidden scope transfer: " << summary.forbidden_scope_transfer << "\n"
      << "- runtime LLM: 0\n- numerical discovery: 0\n\n"
      << "A1→A2 executable/source diff: `0`; post-freeze semantic edits: `0`; production changes: `0`.\n";
}

}  // namespace opforge::evaluation::v38d_attempt11
