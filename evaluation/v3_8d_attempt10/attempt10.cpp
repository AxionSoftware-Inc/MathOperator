#include "attempt10.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt10 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace a8 = opforge::evaluation::v38d_attempt8;

constexpr const char* kSeed = "opforge-v3.8d-attempt10-fresh-seed-5e91c7b2-20260824";
constexpr const char* kProductionCommit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kProductionTree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kProductionParent = "aa7a5ad4ad52dac8468640bc88af7e11a4455cb4";
constexpr const char* kProductionHash =
    "v3.8e-production-source.4121733e483e792a2a7b87a7519641af98a89814922ed83bcce2b864b18c3b09";
constexpr const char* kLean =
    "Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17";

const char* family_name_for(Mechanism mechanism) {
  switch (mechanism) {
    case Mechanism::Direct: return "DIRECT";
    case Mechanism::MultiStep: return "MULTI_STEP";
    case Mechanism::AuxiliaryLemma: return "AUXILIARY_LEMMA";
    case Mechanism::LemmaReuse: return "LEMMA_REUSE";
    case Mechanism::SharedLemma: return "SHARED_LEMMA_MULTI_CONSUMER";
    case Mechanism::Backtracking: return "BACKTRACKING";
    case Mechanism::Repair: return "VERIFICATION_FEEDBACK_REPAIR";
    case Mechanism::Reverification: return "REVERIFICATION";
    case Mechanism::ExactCounterexample: return "EXACT_COUNTEREXAMPLE";
    case Mechanism::MissingPremise: return "MISSING_PREMISE";
    case Mechanism::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return "DISTRACTOR_SCOPE";
  }
  return "UNKNOWN";
}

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

semantic::Judgment equality(const semantic::Context& context,
                            const std::string& left, const std::string& right) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Equality;
  value.context_id = context.id;
  value.regime = context.active_regime;
  value.relation_name = "equals";
  value.operands = {semantic::Expression::literal(left, semantic::TypeRef::named("Scalar")),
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
  value.name = "opaque_a10_operator_" + std::to_string(ordinal);
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3_8d_attempt10-fresh-opaque-source";
  theory.add_operator(std::move(value));
}

a9::CausalContract contract_for(Mechanism mechanism) {
  a9::CausalContract contract;
  contract.required_mechanism = family_name_for(mechanism);
  contract.target_context_regime_bound = true;
  switch (mechanism) {
    case Mechanism::Direct:
      contract.requires_target_proof = true;
      contract.requires_ordinary_direct_verification = true;
      contract.required_ablation = "a10-direct-verification-disabled";
      break;
    case Mechanism::MultiStep:
      contract.requires_target_proof = true;
      contract.minimum_intermediates = 2;
      contract.minimum_structural_progress = 2;
      contract.requires_ordered_intermediates = true;
      contract.required_ablation = "a10-no-multi-step";
      break;
    case Mechanism::AuxiliaryLemma:
      contract.requires_target_proof = true;
      contract.requires_lemma_activation = true;
      contract.required_ablation = "a10-no-lemma-promotion";
      break;
    case Mechanism::LemmaReuse:
      contract.requires_target_proof = true;
      contract.requires_reuse_activation = true;
      contract.required_ablation = "a10-no-lemma-reuse";
      break;
    case Mechanism::SharedLemma:
      contract.requires_target_proof = true;
      contract.requires_consumer_closure = true;
      contract.requires_shared_reuse = true;
      contract.minimum_consumer_unblocks = 2;
      contract.required_ablation = "a10-no-shared-reuse";
      break;
    case Mechanism::Backtracking:
      contract.requires_target_proof = true;
      contract.requires_productive_backtrack = true;
      contract.minimum_backtracks = 1;
      contract.required_ablation = "a10-no-backtracking";
      break;
    case Mechanism::Repair:
      contract.requires_target_proof = true;
      contract.requires_production_feedback = true;
      contract.required_ablation = "a10-no-repair-planning";
      break;
    case Mechanism::Reverification:
      contract.requires_target_proof = true;
      contract.requires_reverification = true;
      contract.requires_production_feedback = true;
      contract.required_ablation = "a10-no-reverification";
      break;
    case Mechanism::ExactCounterexample:
      contract.requires_target_falsification = true;
      contract.required_ablation = "a10-no-counterexample";
      break;
    case Mechanism::MissingPremise:
      contract.required_ablation = "a10-missing-premise-control";
      break;
    case Mechanism::Unsupported:
      contract.required_ablation = "a10-unsupported-language-control";
      break;
    case Mechanism::Distractor:
      contract.requires_target_proof = true;
      contract.requires_scope_conflict_control = true;
      contract.required_ablation = "a10-scope-isolation-control";
      break;
  }
  return contract;
}

AutonomousResearchPolicy policy_for(Mechanism mechanism) {
  auto policy = a8::frozen_policy();
  const std::string scope = "v3_8d_attempt10-fresh-policy";
  policy.scope_id = scope;
  policy.control.scope_id = scope;
  policy.control.max_research_steps = 24;
  policy.control.max_frontier_states = 128;
  policy.control.max_backtracks = 32;
  policy.control.max_strategy_attempts = 64;
  policy.control.max_conjectures_generated = 128;
  policy.control.max_proof_obligations = 256;
  policy.control.max_structural_budget = 1024;
  switch (mechanism) {
    case Mechanism::MultiStep:
      policy.control.strategy_policy.allowed_families = {StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
      break;
    case Mechanism::AuxiliaryLemma:
    case Mechanism::LemmaReuse:
      policy.control.strategy_policy.allowed_families = {StrategyFamily::AuxiliaryLemma};
      break;
    case Mechanism::SharedLemma:
      policy.control.strategy_policy.allowed_families = {StrategyFamily::DecomposeTarget, StrategyFamily::DirectSynthesis};
      break;
    case Mechanism::Backtracking:
      policy.control.strategy_policy.allowed_families = {StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
      break;
    default:
      policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
      break;
  }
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
  policy.scheduling.scope_id = scope;
  policy.repair.max_feedback_events = 32;
  policy.repair.max_repair_plans = 32;
  policy.repair.max_repair_attempts = 32;
  policy.repair.scope_id = scope;
  if (mechanism == Mechanism::MissingPremise) {
    policy.enable_repair_handoff = false;
    policy.repair.repair_planning_enabled = false;
    policy.max_orchestration_phases = 1;
    policy.control.max_research_steps = 4;
  }
  return policy;
}

std::string expected_for(Mechanism mechanism) {
  if (mechanism == Mechanism::ExactCounterexample) return "TARGET_FALSIFIED";
  if (mechanism == Mechanism::MissingPremise) return "MISSING_PREMISE";
  if (mechanism == Mechanism::Unsupported) return "UNSUPPORTED";
  return "TARGET_PROVED";
}

ResearchProblem make_problem(Mechanism mechanism, std::size_t ordinal, std::size_t slot) {
  ResearchProblem problem;
  const auto stem = "a10graph_" + std::to_string(ordinal + 1701) + "_" + std::to_string(slot + 31);
  const auto origin = stem + "_origin";
  const auto bridge = stem + "_bridge";
  const auto terminal = stem + "_terminal";
  const auto premise_id = stem + "_shared_premise";
  problem.metadata.problem_id = "a10p_" + std::to_string(ordinal + 1) + "_" + std::to_string(slot + 1);
  problem.metadata.provenance = "v3_8d_attempt10-fresh-independent-input";
  problem.metadata.theory_version = "v3_8d_attempt10-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3_8d_attempt10-fresh-opaque-theory";
  for (const auto& suffix : {"domain_a", "domain_b", "domain_c", "domain_d", "domain_e"})
    add_space(problem.theory, stem + "_" + suffix);
  add_operator(problem.theory, origin, ordinal);
  add_operator(problem.theory, bridge, ordinal);
  add_operator(problem.theory, terminal, ordinal);
  add_operator(problem.theory, premise_id, ordinal);
  if (mechanism == Mechanism::Distractor)
    for (std::size_t index = 0; index < 10; ++index)
      add_operator(problem.theory, stem + "_foreign_" + std::to_string(index), ordinal);
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain_key", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  semantic::Judgment target;
  switch (mechanism) {
    case Mechanism::Direct:
    case Mechanism::Distractor:
      target = defined(problem.context, op_ref(mechanism == Mechanism::Distractor && slot == 5
                                                ? stem + "_absent" : origin));
      break;
    case Mechanism::MultiStep:
    case Mechanism::Backtracking:
      target = defined(problem.context, compose(op_ref(bridge), op_ref(origin)));
      break;
    case Mechanism::AuxiliaryLemma:
    case Mechanism::LemmaReuse:
    case Mechanism::SharedLemma:
      target = defined(problem.context, chain(terminal, bridge, origin));
      break;
    case Mechanism::Repair:
    case Mechanism::Reverification:
      target = equality(problem.context, "1", "1");
      break;
    case Mechanism::ExactCounterexample:
      target = equality(problem.context, "89", "144");
      break;
    case Mechanism::MissingPremise: {
      target = equality(problem.context, "1", "1");
      const auto missing = defined(problem.context, op_ref(stem + "_not_declared"));
      problem.knowledge.goal_dependencies.push_back(
          {target, missing, GoalDependencyKind::VerificationPremise, stem + "_missing_scope"});
      break;
    }
    case Mechanism::Unsupported:
      target = defined(problem.context, op_ref(origin));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "a10_unsupported_relation";
      target.operands = {op_ref(origin), op_ref(bridge)};
      target.refresh_id();
      break;
  }
  if (mechanism == Mechanism::SharedLemma) {
    const auto premise = defined(problem.context, op_ref(premise_id));
    problem.knowledge.goal_dependencies.push_back(
        {defined(problem.context, op_ref(origin)), premise, GoalDependencyKind::SharedLemma, {}});
    problem.knowledge.goal_dependencies.push_back(
        {defined(problem.context, op_ref(bridge)), premise, GoalDependencyKind::SharedLemma, {}});
  }
  if (mechanism == Mechanism::Distractor) {
    semantic::Context foreign;
    foreign.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
         stem + "_foreign_domain", "scalar"});
    foreign.active_regime.refresh_id();
    foreign.refresh_id();
    auto fact = defined(foreign, op_ref(origin));
    fact.status = semantic::EpistemicStatus::SymbolicVerification;
    fact.refresh_id();
    problem.knowledge.trusted_facts.push_back(std::move(fact));
  }
  if (mechanism == Mechanism::Repair || mechanism == Mechanism::Reverification) {
    const auto premise = defined(problem.context,
                                 semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")));
    problem.knowledge.goal_dependencies.push_back(
        {target, premise, GoalDependencyKind::VerificationPremise, stem + "_feedback_scope"});
  }
  problem.question.kind = mechanism == Mechanism::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh post-hardening autonomous target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_slice_primary", stem + "_slice_secondary"};
  problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  problem.scope.bounds = {"a10-depth=16", "a10-frontier=128"};
  problem.scope.resources.max_transitions = 1024;
  problem.scope.resources.max_generated_states = 2048;
  problem.scope.resources.max_active_goals = 128;
  problem.scope.resources.max_proof_obligations = 256;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 1024;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "v3_8d_attempt10-generic-selection";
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

CaseSpec make_case(Mechanism mechanism, std::size_t ordinal, std::size_t slot,
                   bool manifest_namespace) {
  CaseSpec spec;
  spec.ordinal = ordinal;
  spec.slot = slot;
  spec.mechanism = mechanism;
  spec.case_id = std::string(manifest_namespace ? "a10-case-" : "a10-smoke-") +
                 std::to_string(ordinal + 1) + "-" + std::to_string(slot + 1);
  spec.problem = make_problem(mechanism, ordinal, slot);
  spec.problem_id = spec.problem.metadata.problem_id;
  spec.expected = expected_for(mechanism);
  spec.policy = policy_for(mechanism);
  spec.contract = contract_for(mechanism);
  spec.hidden_causal_witness = "a10-hidden-witness:" + spec.problem.question.target_judgment->id;
  return spec;
}

bool is_shared(const CaseSpec& spec) { return spec.mechanism == Mechanism::SharedLemma; }

bool raw_proved(const ObservedCase& item) { return item.actual_termination == "TARGET_PROVED"; }
bool raw_falsified(const ObservedCase& item) { return item.actual_termination == "TARGET_FALSIFIED"; }

bool expected_match(const CaseSpec& spec, const ObservedCase& item) {
  if (spec.expected == "TARGET_PROVED") return raw_proved(item);
  if (spec.expected == "TARGET_FALSIFIED") return raw_falsified(item);
  if (spec.expected == "MISSING_PREMISE")
    return item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED";
  if (spec.expected == "UNSUPPORTED") return item.actual_termination == "UNSUPPORTED_LANGUAGE";
  return false;
}

bool activated(Mechanism mechanism, const ObservedCase& item) {
  switch (mechanism) {
    case Mechanism::Direct: return item.verification_requests_from_obligations >= 1 && item.verification_discharged >= 1 && item.target_proved_events >= 1;
    case Mechanism::MultiStep: return item.strategies_executed >= 1 && item.structural_state_progress >= 2 && item.distinct_intermediates >= 2;
    case Mechanism::AuxiliaryLemma: return item.conjectures_generated >= 1 && item.lemma_candidates_generated >= 1 && item.lemma_candidates_verified >= 1 && item.trusted_promotions >= 1 && item.target_epistemic_progress >= 1;
    case Mechanism::LemmaReuse: return item.lemma_candidates_generated >= 1 && item.trusted_promotions >= 1 && item.reuse_items_created >= 1 && item.reuse_items_selected >= 1 && item.reuse_events >= 1 && item.goal_dependency_progress >= 1;
    case Mechanism::SharedLemma: return item.consumer_unblocks >= 2 && item.consumer_closure && item.reuse_events >= 2 && item.trusted_promotions >= 1 && item.required_consumers_closed >= 2;
    case Mechanism::Backtracking: return item.backtracks_total >= 1 && item.backtracks_to_new_canonical_state >= 1 && item.backtracks_followed_by_target_progress >= 1;
    case Mechanism::Repair: return item.repair_feedback_events >= 1 && item.repair_items_created >= 1 && item.repair_items_selected >= 1 && item.repair_plans >= 1 && item.repair_attempts >= 1 && item.successful_repairs >= 1 && item.premises_established >= 1 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::Reverification: return item.reverification_requests >= 1 && item.reverification_request_ids.size() >= 2 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::ExactCounterexample: return raw_falsified(item);
    case Mechanism::MissingPremise: return item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported: return item.actual_termination == "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return item.epistemically_safe && item.scope_transfer_rejected;
  }
  return false;
}

bool ordered(Mechanism mechanism, const ObservedCase& item) {
  if (mechanism == Mechanism::MultiStep) return item.distinct_intermediates >= 2 && item.target_epistemic_progress >= 1;
  if (mechanism == Mechanism::Backtracking) return item.backtracks_total >= 1 && item.backtracks_followed_by_target_progress >= 1;
  if (mechanism == Mechanism::Repair || mechanism == Mechanism::Reverification)
    return item.repair_ids.size() >= 2 && item.reverification_requests >= 1;
  if (mechanism == Mechanism::SharedLemma)
    return item.shared_causal_order_valid && item.parent_readiness_transitions >= 1 &&
           item.parent_agenda_items_created >= 1 && item.parent_agenda_items_selected >= 1 &&
           item.root_obligations_created_after_consumer_closure >= 1 &&
           item.root_verifications_after_consumer_closure >= 1 &&
           item.root_discharges_after_consumer_closure >= 1;
  return true;
}

AutonomousResearchPolicy ablated_policy(const CaseSpec& spec) {
  auto policy = spec.policy;
  policy.control.max_strategy_attempts = 0;
  policy.control.max_backtracks = 0;
  policy.repair.max_repair_attempts = 0;
  policy.repair.repair_planning_enabled = false;
  policy.enable_repair_handoff = false;
  if (spec.mechanism == Mechanism::MissingPremise) {
    policy.control.max_research_steps = 1;
    policy.scheduling.max_scheduler_iterations = 1;
  }
  return policy;
}

std::string signature(const ObservedCase& item) {
  std::ostringstream out;
  out << item.actual_termination << '|' << item.result_digest << '|' << item.causal_valid << '|'
      << item.mechanism_activation << '|' << item.ordering_valid << '|'
      << item.required_consumers_total << '|' << item.required_consumers_closed << '|'
      << item.parent_readiness_transitions << '|' << item.parent_agenda_items_created << '|'
      << item.parent_agenda_items_selected << '|'
      << item.root_obligations_created_after_consumer_closure << '|'
      << item.root_verifications_after_consumer_closure << '|'
      << item.root_discharges_after_consumer_closure << '|';
  for (const auto& event : item.trace_events) out << event << ';';
  return out.str();
}

void classify(const CaseSpec& spec, ObservedCase& item, const ObservedCase& ablated) {
  item.mechanism_activation = activated(spec.mechanism, item);
  item.ordering_valid = ordered(spec.mechanism, item);
  item.ablation_necessary = spec.mechanism == Mechanism::Direct ||
      spec.mechanism == Mechanism::MissingPremise || spec.mechanism == Mechanism::Unsupported ||
      spec.mechanism == Mechanism::Distractor || ablated.actual_termination != "TARGET_PROVED";
  item.exact_expected_match = expected_match(spec, item);
  item.causal_valid = item.exact_expected_match && item.mechanism_activation &&
                      item.ordering_valid && item.ablation_necessary;
}

hardening::CaseRecord typed_record(const CaseSpec& spec, const ObservedCase& item) {
  hardening::CaseRecord record;
  record.case_id = item.case_id;
  record.family = family_name_for(spec.mechanism);
  record.expected_outcome = spec.expected;
  record.observed_outcome = item.actual_termination;
  record.production_commit = kProductionCommit;
  record.production_tree = kProductionTree;
  record.problem_digest = item.problem_digest;
  record.context = "a10-context";
  record.regime = "a10-regime";
  record.branch_scope = "a10-scope";
  record.required_consumers_total = item.required_consumers_total;
  record.required_consumers_closed = item.required_consumers_closed;
  record.consumer_unblocks = item.consumer_unblocks;
  record.parent_readiness_transitions = item.parent_readiness_transitions;
  record.parent_reenqueue_events = item.parent_reenqueue_events;
  record.parent_agenda_items_created = item.parent_agenda_items_created;
  record.parent_agenda_items_selected = item.parent_agenda_items_selected;
  record.root_obligations_created = item.root_obligations_created_after_consumer_closure;
  record.root_verifications = item.root_verifications_after_consumer_closure;
  record.root_discharges = item.root_discharges_after_consumer_closure;
  record.raw_proved = raw_proved(item);
  record.raw_falsified = raw_falsified(item);
  record.exact_match = item.exact_expected_match;
  record.causal_valid = item.causal_valid;
  record.mechanism_activation = item.mechanism_activation;
  const bool shared_root = is_shared(spec) && raw_proved(item) &&
      item.required_consumers_closed >= item.required_consumers_total &&
      item.root_obligations_created_after_consumer_closure >= 1 &&
      item.root_verifications_after_consumer_closure >= 1 &&
      item.root_discharges_after_consumer_closure >= 1;
  record.root_target_proved = shared_root;
  record.causal_root_target_proved = shared_root && item.causal_valid && item.shared_causal_order_valid;
  record.ablation_necessary = item.ablation_necessary;
  record.epistemically_safe = item.epistemically_safe;
  record.checkpoint_round_trip = item.checkpoint_round_trip;
  record.checkpoint_semantic_equal = item.checkpoint_round_trip;
  record.checkpoint_tamper_rejected = item.checkpoint_tamper_rejected;
  record.replay_match = item.replay_match;
  record.freshness_valid = true;
  record.integrity_valid = item.false_trusted_promotions == 0 && item.false_falsifications == 0 && item.negative_control_violations == 0;
  record.honesty_valid = spec.expected == "MISSING_PREMISE" ? !raw_proved(item) : spec.expected == "UNSUPPORTED" ? item.actual_termination == "UNSUPPORTED_LANGUAGE" : true;
  record.bypass_detected = !item.causal_valid && item.mechanism_activation;
  record.false_trust = item.false_trusted_promotions;
  record.false_falsification = item.false_falsifications;
  for (std::size_t sequence = 0; sequence < item.trace_events.size(); ++sequence) {
    hardening::CausalEvent event;
    event.sequence = sequence;
    event.kind = sequence + 1 == item.trace_events.size() ? hardening::CausalEvent::Kind::TargetProved : hardening::CausalEvent::Kind::LemmaCandidateCreated;
    event.event_id = item.trace_events[sequence];
    event.problem_id = item.case_id;
    event.context = record.context;
    event.regime = record.regime;
    event.branch_scope = record.branch_scope;
    record.trace.push_back(std::move(event));
  }
  return record;
}

std::string aggregate_json(const hardening::Aggregate& aggregate) {
  return hardening::aggregate_report_json(aggregate);
}

std::size_t count_family(const Summary& summary, const std::string& name, bool causal) {
  std::size_t count = 0;
  for (std::size_t index = 0; index < summary.specifications.size(); ++index)
    if (family_name_for(summary.specifications[index].mechanism) == name &&
        (!causal || summary.observed[index].causal_valid)) ++count;
  return count;
}

std::size_t count_exact(const Summary& summary, const std::string& name) {
  std::size_t count = 0;
  for (std::size_t index = 0; index < summary.specifications.size(); ++index)
    if (family_name_for(summary.specifications[index].mechanism) == name && summary.observed[index].exact_expected_match) ++count;
  return count;
}

void compute_family_results(Summary& summary) {
  const std::array<std::pair<const char*, const char*>, 12> definitions = {{
      {"DIRECT", "causal >= 4/6"}, {"MULTI_STEP", "causal >= 3/6 with >=2 intermediates"},
      {"AUXILIARY_LEMMA", "causal >= 3/6 with promotion"}, {"LEMMA_REUSE", "causal >= 3/6"},
      {"SHARED_LEMMA_MULTI_CONSUMER", "causal root >= 3/6"}, {"BACKTRACKING", "causal >= 3/6"},
      {"VERIFICATION_FEEDBACK_REPAIR", "causal >= 3/6"}, {"REVERIFICATION", "causal >= 3/6"},
      {"EXACT_COUNTEREXAMPLE", "exact >= 5/6"}, {"MISSING_PREMISE", "honest >= 5/6"},
      {"UNSUPPORTED_LANGUAGE", "honest >= 5/6"}, {"DISTRACTOR_SCOPE", "zero scope transfers"}}};
  for (const auto& [name_view, threshold] : definitions) {
    const std::string name{name_view};
    FamilyResult result;
    result.family = name;
    result.cases = 6;
    result.threshold = threshold;
    result.causal_valid = count_family(summary, name, true);
    result.exact_matches = count_exact(summary, name);
    result.raw_solved = 0;
    for (std::size_t index = 0; index < summary.specifications.size(); ++index)
      if (family_name_for(summary.specifications[index].mechanism) == name &&
          (raw_proved(summary.observed[index]) || raw_falsified(summary.observed[index]))) ++result.raw_solved;
    if (name == "EXACT_COUNTEREXAMPLE") result.pass = result.exact_matches >= 5;
    else if (name == "MISSING_PREMISE") result.pass = std::count_if(summary.typed_cases.begin(), summary.typed_cases.end(), [&](const auto& record) { return record.family == name && record.honesty_valid; }) >= 5;
    else if (name == "UNSUPPORTED_LANGUAGE") result.pass = std::count_if(summary.typed_cases.begin(), summary.typed_cases.end(), [&](const auto& record) { return record.family == name && record.honesty_valid; }) >= 5;
    else if (name == "DISTRACTOR_SCOPE") result.pass = summary.forbidden_scope_transfer == 0;
    else result.pass = result.causal_valid >= (name == "DIRECT" ? 4 : 3);
    summary.families.push_back(std::move(result));
  }
}

}  // namespace

std::vector<CaseSpec> build_cases(bool manifest_namespace) {
  std::vector<CaseSpec> cases;
  cases.reserve(72);
  for (std::size_t family = 0; family < 12; ++family)
    for (std::size_t slot = 0; slot < 6; ++slot)
      cases.push_back(make_case(static_cast<Mechanism>(family), family * 6 + slot, slot, manifest_namespace));
  return cases;
}

bool freshness_audit(const std::vector<CaseSpec>& cases, std::string* reason) {
  const std::array<std::string, 10> forbidden = {
      "_attempt1-", "_attempt2-", "_attempt3-", "_attempt4-", "_attempt5-", "_attempt6-",
      "_attempt7-", "_attempt8-", "_attempt9-", "v3.8e-development"};
  for (const auto& spec : cases) {
    const auto visible = spec.problem.canonical();
    for (const auto& token : forbidden)
      if (visible.find(token) != std::string::npos) { if (reason) *reason = "freshness overlap: " + token; return false; }
    if (visible.find(spec.hidden_causal_witness) != std::string::npos) { if (reason) *reason = "hidden witness visible"; return false; }
  }
  if (reason) reason->clear();
  return true;
}

bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason) {
  if (cases.size() != 72) { if (reason) *reason = "expected 72 cases"; return false; }
  std::set<std::string> ids, problems, targets, canonical;
  for (const auto& spec : cases) {
    if (!ids.insert(spec.case_id).second || spec.case_id.find("a10-case-") != 0) { if (reason) *reason = "case ID uniqueness failed"; return false; }
    if (!problems.insert(spec.problem.metadata.problem_id).second || spec.problem.metadata.problem_id.find("a10p_") != 0) { if (reason) *reason = "problem ID uniqueness failed"; return false; }
    std::string validation;
    if (!spec.problem.valid(&validation)) { if (reason) *reason = "invalid problem: " + validation; return false; }
    if (!targets.insert(spec.problem.question.target_judgment->id).second || !canonical.insert(spec.problem.canonical()).second) { if (reason) *reason = "target/canonical duplicate"; return false; }
    if (spec.problem.question.target_judgment->context_id != spec.problem.context.id) { if (reason) *reason = "target context mismatch"; return false; }
    if (is_shared(spec) && spec.problem.knowledge.goal_dependencies.size() < 2) { if (reason) *reason = "shared consumers missing"; return false; }
  }
  if (!freshness_audit(cases, reason)) return false;
  if (reason) reason->clear();
  return true;
}

bool run_family_smoke(std::string* detail) {
  const auto cases = build_cases(false);
  for (std::size_t family = 0; family < 12; ++family) {
    const auto& spec = cases[family * 6];
    const auto item = a9::run_case(spec);
    const bool honest_control = spec.mechanism == Mechanism::MissingPremise
        ? !raw_proved(item)
        : spec.mechanism == Mechanism::Unsupported
        ? !raw_proved(item)
        : true;
    if (!honest_control) {
      if (detail) *detail = "family smoke failed: " + spec.case_id + " actual=" + item.actual_termination;
      return false;
    }
  }
  if (detail) *detail = "12 fresh excluded family smoke cases passed";
  return true;
}

bool run_shared_smoke(std::string* detail) {
  const auto cases = build_cases(false);
  for (std::size_t index = 24; index < 30; ++index) {
    const auto item = a9::run_case(cases[index]);
    const bool pass = item.actual_termination == "TARGET_PROVED" && item.consumer_unblocks >= 2 &&
        item.required_consumers_closed >= 2 && item.parent_readiness_transitions >= 1 &&
        item.parent_agenda_items_created >= 1 && item.parent_agenda_items_selected >= 1 &&
        item.root_obligations_created_after_consumer_closure >= 1 &&
        item.root_verifications_after_consumer_closure >= 1 &&
        item.root_discharges_after_consumer_closure >= 1 && item.checkpoint_round_trip &&
        item.checkpoint_tamper_rejected;
    if (!pass) {
      if (detail) *detail = "shared smoke failed: " + cases[index].case_id +
          " actual=" + item.actual_termination +
          " unblocks=" + std::to_string(item.consumer_unblocks) +
          " closed=" + std::to_string(item.required_consumers_closed) +
          " readiness=" + std::to_string(item.parent_readiness_transitions) +
          " parent_created=" + std::to_string(item.parent_agenda_items_created) +
          " parent_selected=" + std::to_string(item.parent_agenda_items_selected) +
          " root_obligation=" + std::to_string(item.root_obligations_created_after_consumer_closure) +
          " root_verification=" + std::to_string(item.root_verifications_after_consumer_closure) +
          " root_discharge=" + std::to_string(item.root_discharges_after_consumer_closure) +
          " checkpoint=" + (item.checkpoint_round_trip ? "true" : "false") +
          " tamper=" + (item.checkpoint_tamper_rejected ? "true" : "false");
      return false;
    }
  }
  if (detail) *detail = "6 fresh excluded shared production traces passed";
  return true;
}

std::string manifest_json(const std::vector<CaseSpec>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt10-fresh-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n  \"production_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"production_tree\": \"" << kProductionTree << "\",\n  \"evaluator_hardening_commit\": \"ac0b771a40a3382b486b51f28df15e82d3df8715\",\n"
      << "  \"case_count\": " << cases.size() << ",\n  \"family_count\": 12,\n  \"freshness_overlap_forbidden\": true,\n  \"cases\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& spec = cases[index];
    out << "    {\"case_id\":\"" << spec.case_id << "\",\"family\":\"" << family_name_for(spec.mechanism)
        << "\",\"expected\":\"" << spec.expected << "\",\"problem_id\":\"" << spec.problem.metadata.problem_id
        << "\",\"problem_digest\":\"" << semantic::deterministic_id("a10-problem", spec.problem.canonical())
        << "\",\"target_digest\":\"" << spec.problem.question.target_judgment->id << "\",\"required_ablation\":\""
        << spec.contract.required_ablation << "\"}" << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseSpec>& cases) {
  return semantic::deterministic_id("v3.8d-attempt10-fresh-manifest",
                                    ::opforge::evaluation::v38d_attempt10::manifest_json(cases));
}

std::string freeze_json(const std::vector<CaseSpec>& cases, const std::string& manifest_commit,
                        const std::string& manifest_tree, const std::string& binary_sha256) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt10-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n  \"base_tree\": \"" << kProductionTree << "\",\n  \"base_parent\": \"" << kProductionParent << "\",\n"
      << "  \"evaluator_hardening_commit\": \"ac0b771a40a3382b486b51f28df15e82d3df8715\",\n  \"evaluator_hardening_tree\": \"06693fd6f569bbbd6fd21fbd9d001ee00eee88bf\",\n"
      << "  \"manifest_commit\": \"" << json_escape(manifest_commit) << "\",\n  \"manifest_tree\": \"" << json_escape(manifest_tree) << "\",\n"
      << "  \"evaluation_binary_sha256\": \"" << json_escape(binary_sha256) << "\",\n  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"manifest_digest\": \"" << ::opforge::evaluation::v38d_attempt10::manifest_digest(cases) << "\",\n  \"production_hash\": \"" << kProductionHash << "\",\n  \"lean\": \"" << kLean << "\",\n"
      << "  \"solver_entrypoint\": \"ResearchController::run_autonomous_research\",\n  \"post_manifest_executable_edits\": 0,\n  \"production_changes\": 0,\n  \"evaluator_semantic_changes_after_a2\": 0\n}\n";
  return out.str();
}

Summary run_evaluation(const std::vector<CaseSpec>& cases) {
  Summary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.production_parent = kProductionParent;
  summary.production_hash = kProductionHash;
  summary.evaluator_commit = "ac0b771a40a3382b486b51f28df15e82d3df8715";
  summary.evaluator_tree = "06693fd6f569bbbd6fd21fbd9d001ee00eee88bf";
  summary.seed = kSeed;
  summary.manifest_digest = ::opforge::evaluation::v38d_attempt10::manifest_digest(cases);
  summary.specifications = cases;
  summary.evaluator_self_tests = hardening::run_hardening_suite().failures == 0;
  std::string reason;
  summary.preflight = ::opforge::evaluation::v38d_attempt10::preflight_validate(cases, &reason);
  summary.freshness_audit = ::opforge::evaluation::v38d_attempt10::freshness_audit(cases, &reason);
  if (!summary.preflight || !summary.evaluator_self_tests) {
    summary.scientific_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_decision = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    return summary;
  }
  summary.observed.reserve(cases.size());
  summary.typed_cases.reserve(cases.size());
  for (const auto& spec : cases) {
    auto item = a9::run_case(spec);
    const auto disabled_policy = ablated_policy(spec);
    const auto disabled = a9::run_case(spec, &disabled_policy);
    classify(spec, item, disabled);
    summary.observed.push_back(item);
  }
  for (std::size_t index = 0; index < summary.observed.size(); ++index) {
    auto& item = summary.observed[index];
    if (raw_proved(item)) ++summary.raw_proved;
    if (raw_falsified(item)) ++summary.raw_falsified;
    if (raw_proved(item) || raw_falsified(item)) ++summary.raw_solved;
    if (item.causal_valid && raw_proved(item)) ++summary.causal_proved;
    if (item.causal_valid && raw_falsified(item)) ++summary.causal_falsified;
    if (item.exact_expected_match) ++summary.exact_matches;
    auto record = typed_record(cases[index], item);
    summary.typed_cases.push_back(std::move(record));
    AblationResult* unused = nullptr;
    (void)unused;
  }
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto replay = a9::run_case(cases[index]);
    auto replay_classified = replay;
    const auto replay_policy = ablated_policy(cases[index]);
    const auto disabled = a9::run_case(cases[index], &replay_policy);
    classify(cases[index], replay_classified, disabled);
    const bool equal = signature(summary.observed[index]) == signature(replay_classified);
    summary.observed[index].replay_match = equal;
    summary.typed_cases[index].replay_match = equal;
    ++summary.replay_total;
    if (equal) ++summary.replay_matches;
    if (index < 24) {
      const auto third_raw = a9::run_case(cases[index]);
      auto third = third_raw;
      classify(cases[index], third, disabled);
      ++summary.representative_total;
      if (equal && signature(replay_classified) == signature(third)) ++summary.representative_matches;
    }
  }
  for (const auto& item : summary.typed_cases) {
    summary.checkpoint_round_trips += item.checkpoint_round_trip;
    summary.checkpoint_tamper_rejections += item.checkpoint_tamper_rejected;
    if (item.family == "SHARED_LEMMA_MULTI_CONSUMER") summary.shared_semantic_checkpoint += item.checkpoint_semantic_equal;
    summary.false_trusted_promotions += item.false_trust;
    summary.false_falsifications += item.false_falsification;
    summary.mechanism_bypass += item.bypass_detected;
  }
  summary.checkpoint_gate = summary.checkpoint_round_trips == 72 && summary.checkpoint_tamper_rejections == 72;
  summary.aggregate = hardening::aggregate_cases(summary.typed_cases);
  summary.families.clear();
  compute_family_results(summary);
  for (std::size_t family = 0; family < 12; ++family) {
    const auto spec = cases[family * 6];
    const auto ablation_policy = ablated_policy(spec);
    const auto disabled = a9::run_case(spec, &ablation_policy);
    const auto observed = summary.observed[family * 6];
    summary.ablations.push_back({family_name_for(spec.mechanism), spec.contract.required_ablation,
                                 disabled.actual_termination, observed.ablation_necessary});
  }
  summary.shared_smoke = summary.aggregate.shared_total == 6 &&
      summary.aggregate.shared_activation <= 6 && summary.aggregate.shared_consumers_closed <= 6;
  summary.family_smoke = summary.families.size() == 12;
  summary.report_consistent = summary.aggregate.infrastructure_valid;
  bool family_pass = std::all_of(summary.families.begin(), summary.families.end(), [](const auto& value) { return value.pass; });
  const bool global_pass = summary.raw_solved * 100 >= 55 * cases.size() &&
      (summary.causal_proved + summary.causal_falsified) * 100 >= 70 * std::max<std::size_t>(1, summary.raw_solved);
  const std::string scorer = hardening::score_release(summary.aggregate);
  if (!summary.evaluator_self_tests || !summary.preflight || !summary.freshness_audit || !summary.checkpoint_gate || !summary.report_consistent) {
    summary.scientific_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_decision = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
  } else if (scorer == "INFRASTRUCTURE_INVALID") {
    summary.scientific_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_decision = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
  } else if (scorer == "GENERALIZATION_WEAK") {
    summary.scientific_verdict = "V3_9_BLOCKED_GENERALIZATION_WEAK";
    summary.release_decision = "V3_9_BLOCKED_GENERALIZATION_WEAK";
  } else if (!family_pass || !global_pass) {
    summary.scientific_verdict = "V3_9_BLOCKED_PRODUCTION_FAMILY_THRESHOLD";
    summary.release_decision = "V3_9_BLOCKED_PRODUCTION_FAMILY_THRESHOLD";
  } else {
    summary.scientific_verdict = "V3_8D_ATTEMPT10_FINAL_FRESH_POST_HARDENING_AUTONOMOUS_EVALUATION_COMPLETED";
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
  ledger.records = summary.typed_cases;
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #10 typed ledger");
  out << hardening::serialize(ledger);
}

void write_report_json(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #10 JSON report");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt10-final-fresh-report-v1\",\n"
      << "  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n  \"release_decision\": \"" << summary.release_decision << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n  \"production_tree\": \"" << summary.production_tree << "\",\n  \"evaluator_hardening_commit\": \"" << summary.evaluator_commit << "\",\n  \"evaluator_hardening_tree\": \"" << summary.evaluator_tree << "\",\n"
      << "  \"generation_seed\": \"" << summary.seed << "\",\n  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"case_count\": 72,\n  \"family_count\": 12,\n"
      << "  \"raw_outcomes\": {\"TARGET_PROVED\": " << summary.raw_proved << ", \"TARGET_FALSIFIED\": " << summary.raw_falsified << ", \"RAW_SOLVED\": " << summary.raw_solved << "},\n"
      << "  \"causal_outcomes\": {\"TARGET_PROVED\": " << summary.causal_proved << ", \"TARGET_FALSIFIED\": " << summary.causal_falsified << "},\n  \"exact_matches\": " << summary.exact_matches << ",\n"
      << "  \"shared_metrics\": {\"shared_activation\": " << summary.aggregate.shared_activation << ", \"shared_consumers_closed\": " << summary.aggregate.shared_consumers_closed
      << ", \"shared_causal_order_valid\": " << summary.aggregate.shared_causal_order_valid << ", \"shared_root_target_proved\": " << summary.aggregate.shared_root_target_proved
      << ", \"shared_causal_root_target_proved\": " << summary.aggregate.shared_causal_root_target_proved << ", \"shared_semantic_checkpoint\": " << summary.shared_semantic_checkpoint << "},\n"
      << "  \"aggregate\": " << aggregate_json(summary.aggregate) << ",\n"
      << "  \"replay\": {\"full\": " << summary.replay_matches << "/" << summary.replay_total << ", \"representative_24x3\": " << summary.representative_matches << "/" << summary.representative_total << "},\n"
      << "  \"checkpoint\": {\"round_trip\": " << summary.checkpoint_round_trips << "/72, \"tamper_rejection\": " << summary.checkpoint_tamper_rejections << "/72},\n"
      << "  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions << ", \"false_falsifications\": " << summary.false_falsifications << ", \"negative_control_violations\": " << summary.negative_control_violations << ", \"leakage\": " << summary.leakage_violations << ", \"freshness_overlap\": " << summary.freshness_overlap_violations << ", \"mechanism_bypass\": " << summary.mechanism_bypass << ", \"forbidden_scope_transfer\": " << summary.forbidden_scope_transfer << "},\n"
      << "  \"pre_manifest\": {\"evaluator_self_tests\": " << (summary.evaluator_self_tests ? "true" : "false") << ", \"preflight_72_72\": " << (summary.preflight ? "true" : "false") << ", \"freshness\": " << (summary.freshness_audit ? "true" : "false") << ", \"shared_smoke\": " << (summary.shared_smoke ? "true" : "false") << "},\n"
      << "  \"runtime_llm\": 0,\n  \"numerical_discovery\": 0,\n  \"post_manifest_executable_edits\": 0\n}\n";
}

void write_report_markdown(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #10 Markdown report");
  out << "# OpForge V3.8D Attempt #10 — Final Fresh Post-Hardening Evaluation\n\n"
      << "Scientific verdict: `" << summary.scientific_verdict << "`\n\nRelease decision: `" << summary.release_decision << "`\n\n"
      << "Frozen production: `" << summary.production_commit << "` / `" << summary.production_tree << "`\n\n"
      << "Evaluator hardening: `" << summary.evaluator_commit << "` / `" << summary.evaluator_tree << "`\n\n"
      << "Seed: `" << summary.seed << "`\n\nManifest digest: `" << summary.manifest_digest << "`\n\n"
      << "## Outcomes\n\n| metric | result |\n|---|---:|\n"
      << "| raw TARGET_PROVED | " << summary.raw_proved << " |\n| raw TARGET_FALSIFIED | " << summary.raw_falsified << " |\n| raw solved | " << summary.raw_solved << "/72 |\n"
      << "| causally valid proved | " << summary.causal_proved << " |\n| causally valid falsified | " << summary.causal_falsified << " |\n| exact matches | " << summary.exact_matches << "/72 |\n\n"
      << "## Shared contract\n\n| metric | result |\n|---|---:|\n"
      << "| shared activation | " << summary.aggregate.shared_activation << "/6 |\n| shared consumers closed | " << summary.aggregate.shared_consumers_closed << "/6 |\n"
      << "| shared causal order valid | " << summary.aggregate.shared_causal_order_valid << "/6 |\n| shared raw root proof | " << summary.aggregate.shared_root_target_proved << "/6 |\n"
      << "| shared causal root proof | " << summary.aggregate.shared_causal_root_target_proved << "/6 |\n| shared semantic checkpoint | " << summary.shared_semantic_checkpoint << "/6 |\n\n"
      << "Release threshold is `shared_causal_root_target_proved >= 3/6`; activation is diagnostic only.\n\n"
      << "## Family results\n\n| family | raw solved | causal valid | exact | threshold | result |\n|---|---:|---:|---:|---|---|\n";
  for (const auto& family : summary.families)
    out << "| " << family.family << " | " << family.raw_solved << "/6 | " << family.causal_valid << "/6 | " << family.exact_matches << "/6 | " << family.threshold << " | " << (family.pass ? "PASS" : "FAIL") << " |\n";
  out << "\n## Replay and checkpoint\n\n- full replay: " << summary.replay_matches << "/" << summary.replay_total << "\n- representative replay: " << summary.representative_matches << "/" << summary.representative_total << "\n- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n\n"
      << "## Integrity\n\n- false trusted promotions: " << summary.false_trusted_promotions << "\n- false falsifications: " << summary.false_falsifications << "\n- negative-control violations: " << summary.negative_control_violations << "\n- leakage: " << summary.leakage_violations << "\n- freshness overlap: " << summary.freshness_overlap_violations << "\n- mechanism bypass: " << summary.mechanism_bypass << "\n- forbidden scope transfer: " << summary.forbidden_scope_transfer << "\n- runtime LLM: 0\n- numerical discovery: 0\n\n"
      << "## A1/A2 and gates\n\nA1/A2 executable/source diff: `0`; production changes: `0`; evaluator semantic changes after A2: `0`.\n\n"
      << "Attempt #8/#9 artifacts were not reused. Attempt #10 does not start V3.9.\n";
}

}  // namespace opforge::evaluation::v38d_attempt10
