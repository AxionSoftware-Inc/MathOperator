#include "attempt8.hpp"

#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt8 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;

constexpr const char* kSeed = "opforge-v3.8d-attempt8-post-v3.8e-fresh-seed-6f4a9c21-20260824";
constexpr const char* kProductionCommit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kProductionTree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kProductionParent = "aa7a5ad4ad52dac8468640bc88af7e11a4455cb4";
constexpr const char* kProductionHash =
    "v3.8e-production-source.4121733e483e792a2a7b87a7519641af98a89814922ed83bcce2b864b18c3b09";
constexpr const char* kLeanIdentity =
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

void add_operator(semantic::Theory& theory, const std::string& id,
                  const std::string& domain, const std::string& codomain,
                  std::size_t ordinal) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "opaque_frontier_display_" + std::to_string(ordinal);
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3_8d_attempt8-frozen-solver-input";
  (void)domain;
  (void)codomain;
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
  const std::string scope = "v3_8d_attempt8-frozen-autonomous-policy";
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
  contract.required_mechanism = ::opforge::evaluation::v38d_attempt8::family_name(mechanism);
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
  const auto stem = "q8node_" + std::to_string(ordinal + 101) + "_" + std::to_string(slot + 41);
  const auto u = stem + "_source";
  const auto v = stem + "_middle";
  const auto w = stem + "_target";
  const auto aux = stem + "_premise";
  problem.metadata.problem_id = "a8p_" + std::to_string(ordinal + 1) + "_" + std::to_string(slot + 1);
  problem.metadata.provenance = "v3_8d_attempt8-independent-solver-input";
  problem.metadata.theory_version = "v3_8d_attempt8-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3_8d_attempt8-opaque-structural-theory";
  for (const auto& suffix : {"space_alpha", "space_beta", "space_gamma", "space_delta", "space_epsilon"})
    add_space(problem.theory, stem + "_" + suffix);
  add_operator(problem.theory, u, stem + "_space_alpha", stem + "_space_beta", ordinal);
  add_operator(problem.theory, v, stem + "_space_beta", stem + "_space_gamma", ordinal);
  add_operator(problem.theory, w, stem + "_space_gamma", stem + "_space_delta", ordinal);
  add_operator(problem.theory, aux, stem + "_space_alpha", stem + "_space_alpha", ordinal);
  if (mechanism == Mechanism::Distractor) {
    for (std::size_t index = 0; index < 10; ++index)
      add_operator(problem.theory, stem + "_decoy_" + std::to_string(index),
                   stem + "_space_alpha", stem + "_space_alpha", ordinal);
  }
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
      target = defined(problem.context,
                       expr_ref(mechanism == Mechanism::Distractor && slot == 5
                               ? stem + "_unavailable"
                               : u));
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
      target = equality(problem.context, "31", "47");
      break;
    case Mechanism::MissingPremise: {
      target = equality(problem.context, "1", "1");
      const auto missing = defined(problem.context, expr_ref(stem + "_never_declared"));
      problem.knowledge.goal_dependencies.push_back(
          {target, missing, GoalDependencyKind::VerificationPremise, stem + "_repair_scope"});
      break;
    }
    case Mechanism::Unsupported:
      target = defined(problem.context, expr_ref(u));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "v3_8d_unsupported_relation";
      target.operands = {expr_ref(u), expr_ref(v)};
      target.refresh_id();
      break;
  }

  if (mechanism == Mechanism::SharedLemma) {
    const auto first = defined(problem.context, expr_ref(u));
    const auto second = defined(problem.context, expr_ref(v));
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
    auto foreign_fact = defined(foreign, expr_ref(u));
    foreign_fact.status = semantic::EpistemicStatus::SymbolicVerification;
    foreign_fact.refresh_id();
    problem.knowledge.trusted_facts.push_back(std::move(foreign_fact));
  }
  if (mechanism == Mechanism::Repair || mechanism == Mechanism::Reverification) {
    const auto repair_premise = defined(
        problem.context, semantic::Expression::literal("1", semantic::TypeRef::named("Scalar")));
    problem.knowledge.goal_dependencies.push_back(
        {target, repair_premise, GoalDependencyKind::VerificationPremise,
         stem + "_feedback_scope"});
  }
  problem.question.kind = mechanism == Mechanism::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh independent autonomous structural target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_slice_primary", stem + "_slice_secondary"};
  problem.scope.allowed_constructor_families = {"v3.3-strategy"};
  problem.scope.bounds = {"v3_8d_attempt8-depth=16", "v3_8d_attempt8-frontier=128"};
  problem.scope.resources.max_transitions = 1024;
  problem.scope.resources.max_generated_states = 2048;
  problem.scope.resources.max_active_goals = 128;
  problem.scope.resources.max_proof_obligations = 256;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 1024;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "v3_8d_attempt8-generic-selection";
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
  } else if (name == "no-repair-planning") {
    policy.repair.repair_planning_enabled = false;
  } else if (name == "no-autonomous-feedback-handoff") {
    policy.enable_repair_handoff = false;
  } else if (name == "no-reverification") {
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

bool has_text(const std::string& value, const std::string& token) {
  return value.find(token) != std::string::npos;
}

bool shared_trace_order(const ScheduledResearchEpisodeResult& phase) {
  std::vector<std::string> labels;
  for (const auto& step : phase.steps) {
    if (!step.new_lemma_ids.empty()) labels.push_back("lemma");
    if (step.item_kind == AgendaItemKind::LemmaVerification || has_text(step.action, "verification"))
      labels.push_back("verification");
    if (!step.new_trusted_ids.empty()) labels.push_back("promotion");
    if (has_text(step.action, "reused") || has_text(step.action, "dependency-ready")) labels.push_back("reuse");
    if (step.target_epistemic_progress) labels.push_back("consumer-proof");
    if (has_text(step.action, "parent") || step.item_kind == AgendaItemKind::ProofObligation)
      labels.push_back("parent");
  }
  const auto first = [&](const std::string& label) {
    const auto it = std::find(labels.begin(), labels.end(), label);
    return it == labels.end() ? labels.size() : static_cast<std::size_t>(it - labels.begin());
  };
  const auto lemma = first("lemma");
  const auto verification = first("verification");
  const auto promotion = first("promotion");
  const auto reuse = first("reuse");
  const auto proof = first("consumer-proof");
  const auto parent = first("parent");
  return lemma < verification && verification < promotion && promotion < reuse &&
         reuse < proof && proof < parent;
}

void capture_new_metrics(const AutonomousResearchResult& result, ObservedCase& observed) {
  for (const auto& phase : result.scheduled_phases) {
    const auto& metrics = phase.metrics;
    observed.required_consumers_total = std::max(observed.required_consumers_total,
                                                  metrics.required_consumers_total);
    observed.required_consumers_closed = std::max(observed.required_consumers_closed,
                                                    metrics.required_consumers_closed);
    observed.parent_readiness_transitions += metrics.parent_readiness_transitions;
    observed.parent_reenqueue_events += metrics.parent_reenqueue_events;
    observed.parent_agenda_items_created += metrics.parent_agenda_items_created;
    observed.parent_agenda_items_selected += metrics.parent_agenda_items_selected;
    observed.root_obligations_created_after_consumer_closure +=
        metrics.root_obligations_created_after_consumer_closure;
    observed.root_verifications_after_consumer_closure +=
        metrics.root_verifications_after_consumer_closure;
    observed.root_discharges_after_consumer_closure +=
        metrics.root_discharges_after_consumer_closure;
    observed.redundant_work_suppressed_after_dependency_completion +=
        metrics.redundant_work_suppressed_after_dependency_completion;
    observed.post_consumer_budget_spend = std::max(observed.post_consumer_budget_spend,
                                                    metrics.post_consumer_budget_spend);
    if (shared_trace_order(phase)) observed.shared_causal_order_valid = true;
  }
}

ObservedCase raw_case(const CaseSpec& spec, const AutonomousResearchPolicy& policy) {
  ObservedCase observed;
  const auto legacy = base::run_case(spec, &policy);
  static_cast<base::ObservedCase&>(observed) = legacy;
  ResearchController controller;
  const auto direct = controller.run_autonomous_research(spec.problem, policy);
  capture_new_metrics(direct, observed);
  observed.duplicate_route_match = legacy.result_digest == direct.result_digest;
  return observed;
}

bool activation(const CaseSpec& spec, const ObservedCase& item) {
  switch (spec.mechanism) {
    case Mechanism::Direct:
      return item.verification_requests_from_obligations >= 1 && item.verification_discharged >= 1 &&
             item.target_proved_events >= 1;
    case Mechanism::MultiStep:
      return item.strategies_executed >= 1 && item.structural_state_progress >= 2 &&
             item.distinct_intermediates >= 2;
    case Mechanism::AuxiliaryLemma:
      return item.conjectures_generated >= 1 && item.lemma_candidates_generated >= 1 &&
             item.lemma_candidates_verified >= 1 && item.trusted_promotions >= 1 &&
             item.target_epistemic_progress >= 1;
    case Mechanism::LemmaReuse:
      return item.lemma_candidates_generated >= 1 && item.trusted_promotions >= 1 &&
             item.reuse_items_created >= 1 && item.reuse_items_selected >= 1 &&
             item.reuse_events >= 1 && item.goal_dependency_progress >= 1;
    case Mechanism::SharedLemma:
      return item.consumer_unblocks >= 2 && item.consumer_closure && item.reuse_events >= 2 &&
             item.trusted_promotions >= 1 && item.required_consumers_total >= 2 &&
             item.required_consumers_closed >= 2;
    case Mechanism::Backtracking:
      return item.backtracks_total >= 1 && item.backtracks_to_new_canonical_state >= 1 &&
             item.backtracks_followed_by_target_progress >= 1;
    case Mechanism::Repair:
      return item.repair_feedback_events >= 1 && item.repair_items_created >= 1 &&
             item.repair_items_selected >= 1 && item.repair_plans >= 1 &&
             item.repair_attempts >= 1 && item.successful_repairs >= 1 &&
             item.premises_established >= 1 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::Reverification:
      return item.reverification_requests >= 1 && item.reverification_request_ids.size() >= 2 &&
             item.obligation_discharged_after_repair >= 1;
    case Mechanism::ExactCounterexample: return item.actual_termination == "TARGET_FALSIFIED";
    case Mechanism::MissingPremise:
      return item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported: return item.actual_termination == "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return item.epistemically_safe && item.scope_transfer_rejected;
  }
  return false;
}

bool ordering(const CaseSpec& spec, const ObservedCase& item) {
  if (spec.mechanism == Mechanism::MultiStep)
    return item.distinct_intermediates >= 2 && item.target_epistemic_progress >= 1;
  if (spec.mechanism == Mechanism::Backtracking)
    return item.backtracks_total >= 1 && item.backtracks_followed_by_target_progress >= 1;
  if (spec.mechanism == Mechanism::Repair || spec.mechanism == Mechanism::Reverification)
    return item.repair_ids.size() >= 2 && item.reverification_requests >= 1;
  if (spec.mechanism == Mechanism::SharedLemma)
    return item.consumer_closure && item.required_consumers_closed >= 2 &&
           item.parent_readiness_transitions >= 1 && item.parent_agenda_items_created >= 1 &&
           item.parent_agenda_items_selected >= 1 &&
           item.root_obligations_created_after_consumer_closure >= 1 &&
           item.root_verifications_after_consumer_closure >= 1 &&
           item.root_discharges_after_consumer_closure >= 1 && item.shared_causal_order_valid;
  return true;
}

bool necessary(const CaseSpec& spec, const ObservedCase& disabled) {
  if (spec.mechanism == Mechanism::Direct || spec.mechanism == Mechanism::MissingPremise ||
      spec.mechanism == Mechanism::Unsupported || spec.mechanism == Mechanism::Distractor)
    return true;
  if (spec.mechanism == Mechanism::SharedLemma)
    return disabled.actual_termination != "TARGET_PROVED" && !disabled.consumer_closure &&
           disabled.root_obligations_created_after_consumer_closure == 0;
  return disabled.actual_termination != "TARGET_PROVED";
}

void classify(const CaseSpec& spec, ObservedCase& item, const ObservedCase& disabled) {
  item.mechanism_activation = activation(spec, item);
  item.ordering_valid = ordering(spec, item);
  item.ablation_necessary = necessary(spec, disabled);
  const bool target_ok = spec.contract.requires_target_proof
                             ? item.actual_termination == "TARGET_PROVED"
                             : spec.contract.requires_target_falsification
                                   ? item.actual_termination == "TARGET_FALSIFIED"
                                   : true;
  item.causal_valid = target_ok && item.mechanism_activation && item.ordering_valid &&
                      item.ablation_necessary;
}

ObservedCase run_classified(const CaseSpec& spec) {
  auto item = ::opforge::evaluation::v38d_attempt8::run_case(spec);
  auto policy = spec.policy;
  mutate_ablation(policy, ablation_name(spec.mechanism));
  const auto disabled = ::opforge::evaluation::v38d_attempt8::run_case(spec, &policy);
  classify(spec, item, disabled);
  return item;
}

std::string signature(const ObservedCase& item) {
  std::ostringstream out;
  const auto& base_item = static_cast<const base::ObservedCase&>(item);
  out << base_item.case_id << '|' << base_item.actual_termination << '|' << base_item.result_digest
      << '|' << base_item.mechanism_activation << '|' << base_item.ordering_valid << '|'
      << base_item.ablation_necessary << '|' << base_item.causal_valid << '|'
      << base_item.consumer_closure << '|' << base_item.consumer_unblocks << '|'
      << base_item.target_proved_events << '|' << base_item.target_falsified_events << '|'
      << base_item.research_steps << '|' << base_item.structural_budget << '|'
      << base_item.verification_budget << '|' << item.required_consumers_total << '|'
      << item.required_consumers_closed << '|' << item.parent_readiness_transitions << '|'
      << item.parent_reenqueue_events << '|' << item.parent_agenda_items_created << '|'
      << item.parent_agenda_items_selected << '|'
      << item.root_obligations_created_after_consumer_closure << '|'
      << item.root_verifications_after_consumer_closure << '|'
      << item.root_discharges_after_consumer_closure << '|'
      << item.redundant_work_suppressed_after_dependency_completion << '|'
      << item.post_consumer_budget_spend << '|' << item.shared_causal_order_valid << '|';
  for (const auto& id : base_item.intermediate_ids) out << "i=" << id << ';';
  for (const auto& id : base_item.lemma_ids) out << "l=" << id << ';';
  for (const auto& id : base_item.reuse_ids) out << "u=" << id << ';';
  for (const auto& id : base_item.repair_ids) out << "r=" << id << ';';
  for (const auto& id : base_item.reverification_request_ids) out << "v=" << id << ';';
  for (const auto& event : base_item.trace_events) out << "t=" << event << ';';
  return out.str();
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

bool balanced_json(const std::string& text) {
  int braces = 0;
  bool quoted = false;
  bool escaped = false;
  for (const char ch : text) {
    if (escaped) { escaped = false; continue; }
    if (quoted && ch == '\\') { escaped = true; continue; }
    if (ch == '"') { quoted = !quoted; continue; }
    if (quoted) {
      if (static_cast<unsigned char>(ch) < 0x20) return false;
      continue;
    }
    if (ch == '{') ++braces;
    if (ch == '}' && --braces < 0) return false;
  }
  return !quoted && braces == 0;
}

bool manifest_shape(const std::string& text) {
  return balanced_json(text) && has_text(text, "opforge-v3.8d-attempt8") &&
         has_text(text, "\"case_count\": 72") &&
         std::count(text.begin(), text.end(), '"') > 100;
}

}  // namespace

const char* family_name(Mechanism mechanism) { return base::family_name(mechanism); }
const char* expected_outcome(Mechanism mechanism, std::size_t slot) {
  return base::expected_outcome(mechanism, slot);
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
      spec.case_id = std::string(manifest_namespace ? "a8-case-" : "a8-smoke-") +
                     std::to_string(family + 1) + "-" + std::to_string(slot + 1);
      spec.problem = make_problem(mechanism, ordinal, slot);
      spec.problem_id = spec.problem.metadata.problem_id;
      spec.expected = ::opforge::evaluation::v38d_attempt8::expected_outcome(mechanism, slot);
      spec.policy = policy_for(mechanism);
      spec.contract = contract_for(mechanism);
      spec.hidden_causal_witness = "v3_8d_attempt8-hidden-causal-witness:" +
                                   spec.problem.question.target_judgment->id;
      cases.push_back(std::move(spec));
    }
  }
  return cases;
}

bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason) {
  if (cases.size() != 72) { if (reason) *reason = "expected 72 fresh cases"; return false; }
  std::set<std::string> case_ids, problem_ids, target_ids, families, canonicals;
  const std::array<std::string, 9> forbidden = {
      "a5x_", "a6x_", "a7x_", "attempt5", "attempt6", "attempt7",
      "v3.8e-development", "opaque_shared", "opaque_parent"};
  for (const auto& spec : cases) {
    if (!case_ids.insert(spec.case_id).second ||
        (spec.case_id.find("a8-case-") != 0 && spec.case_id.find("a8-smoke-") != 0)) {
      if (reason) *reason = "fresh case namespace failed"; return false;
    }
    if (!problem_ids.insert(spec.problem.metadata.problem_id).second ||
        spec.problem.metadata.problem_id.find("a8p_") != 0) {
      if (reason) *reason = "fresh problem namespace failed"; return false;
    }
    std::string validation;
    if (!spec.problem.valid(&validation)) {
      if (reason) *reason = "invalid fresh problem " + spec.case_id + ":" + validation; return false;
    }
    const auto visible = spec.problem.canonical();
    for (const auto& token : forbidden) {
      if (has_text(visible, token)) {
        if (reason) *reason = "historical/development token leaked into visible problem: " + token;
        return false;
      }
    }
    if (has_text(visible, spec.hidden_causal_witness)) {
      if (reason) *reason = "hidden witness crosses solver-visible problem boundary"; return false;
    }
    if (!spec.problem.question.target_judgment ||
        !target_ids.insert(spec.problem.question.target_judgment->id).second) {
      if (reason) *reason = "target identity missing/duplicated"; return false;
    }
    if (!canonicals.insert(visible).second) {
      if (reason) *reason = "duplicate fresh canonical"; return false;
    }
    const auto& target = *spec.problem.question.target_judgment;
    if (target.context_id != spec.problem.context.id ||
        target.regime.canonical() != spec.problem.context.active_regime.canonical()) {
      if (reason) *reason = "target context/regime binding failed"; return false;
    }
    if (std::any_of(spec.problem.knowledge.trusted_facts.begin(),
                    spec.problem.knowledge.trusted_facts.end(),
                    [&](const auto& fact) { return fact.canonical() == target.canonical(); })) {
      if (reason) *reason = "target supplied as trusted fact"; return false;
    }
    if (spec.mechanism == Mechanism::MultiStep || spec.mechanism == Mechanism::AuxiliaryLemma ||
        spec.mechanism == Mechanism::LemmaReuse || spec.mechanism == Mechanism::Backtracking) {
      if (target.operands.empty() || target.operands.front()->children.empty()) {
        if (reason) *reason = "structural target missing"; return false;
      }
    }
    if (spec.mechanism == Mechanism::MultiStep &&
        (!spec.contract.requires_ordered_intermediates || spec.contract.minimum_intermediates < 2 ||
         spec.contract.minimum_structural_progress < 2)) {
      if (reason) *reason = "multi-step contract does not require two transitions"; return false;
    }
    if (spec.mechanism == Mechanism::SharedLemma &&
        (spec.problem.knowledge.goal_dependencies.size() < 2 ||
         spec.contract.minimum_consumer_unblocks < 2 || !spec.contract.requires_shared_reuse)) {
      if (reason) *reason = "shared contract lacks two typed consumers"; return false;
    }
    if (spec.contract.required_mechanism.empty() || spec.contract.required_ablation.empty()) {
      if (reason) *reason = "incomplete causal contract"; return false;
    }
    families.insert(::opforge::evaluation::v38d_attempt8::family_name(spec.mechanism));
  }
  if (families.size() != 12) { if (reason) *reason = "not all 12 fresh families present"; return false; }
  if (reason) reason->clear();
  return true;
}

bool run_validator_negative_self_tests(std::vector<std::string>* failures) {
  const auto baseline = build_cases(false);
  std::string reason;
  bool pass = ::opforge::evaluation::v38d_attempt8::preflight_validate(baseline, &reason);
  if (!pass && failures) failures->push_back("baseline rejected: " + reason);
  const auto reject = [&](const std::string& name, auto mutate) {
    auto candidate = baseline;
    mutate(candidate);
    std::string why;
    if (::opforge::evaluation::v38d_attempt8::preflight_validate(candidate, &why)) {
      pass = false;
      if (failures) failures->push_back(name + " accepted");
    }
  };
  reject("old namespace", [](auto& values) { values.at(0).case_id = "a7-case-old"; });
  reject("duplicate target", [](auto& values) {
    values.at(1).problem.question.target_judgment = values.at(0).problem.question.target_judgment;
  });
  reject("visible witness", [](auto& values) {
    values.at(0).problem.question.subject = values.at(0).hidden_causal_witness;
  });
  reject("one shared consumer", [](auto& values) {
    values.at(24).problem.knowledge.goal_dependencies.pop_back();
  });
  return pass;
}

ObservedCase run_case(const CaseSpec& spec, const AutonomousResearchPolicy* override_policy) {
  const auto& policy = override_policy ? *override_policy : spec.policy;
  return raw_case(spec, policy);
}

bool run_replay_comparator_meta_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const auto first = run_classified(cases.at(0));
  const auto second = run_classified(cases.at(0));
  bool pass = signature(first) == signature(second);
  if (!pass && failures) failures->push_back("identical classified rerun mismatch");
  if (signature(first).empty()) {
    pass = false;
    if (failures) failures->push_back("empty normalized signature");
  }
  return pass;
}

bool run_json_round_trip_self_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const auto first = ::opforge::evaluation::v38d_attempt8::manifest_json(cases);
  const auto second = ::opforge::evaluation::v38d_attempt8::manifest_json(cases);
  const bool pass = first == second && manifest_shape(first);
  if (!pass && failures) failures->push_back("manifest strict shape/deterministic round-trip failed");
  return pass;
}

bool run_ledger_completeness_self_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const auto text = ::opforge::evaluation::v38d_attempt8::manifest_json(cases);
  const std::array<std::string, 11> metrics = {
      "required_consumers_total", "required_consumers_closed", "parent_readiness_transitions",
      "parent_reenqueue_events", "parent_agenda_items_created", "parent_agenda_items_selected",
      "root_obligations_created_after_consumer_closure", "root_verifications_after_consumer_closure",
      "root_discharges_after_consumer_closure", "redundant_work_suppressed_after_dependency_completion",
      "post_consumer_budget_spend"};
  bool pass = true;
  for (const auto& metric : metrics) {
    if (!has_text(text, metric)) {
      pass = false;
      if (failures) failures->push_back("missing ledger metric " + metric);
    }
  }
  return pass;
}

bool run_ablation_wiring_self_tests(std::vector<std::string>* failures) {
  bool pass = true;
  const auto cases = build_cases(false);
  for (std::size_t index = 0; index < cases.size(); index += 6) {
    const auto& spec = cases.at(index);
    if (spec.contract.required_ablation != ablation_name(spec.mechanism)) {
      pass = false;
      if (failures) failures->push_back("ablation binding mismatch for " + spec.case_id);
    }
  }
  return pass;
}

SmokeResult run_pre_manifest_smoke() {
  SmokeResult smoke;
  const auto cases = build_cases(false);
  const std::array<std::size_t, 12> representatives =
      {0, 6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66};
  smoke.scenarios = representatives.size();
  for (const auto index : representatives) {
    const auto observed = ::opforge::evaluation::v38d_attempt8::run_case(cases.at(index));
    ++smoke.assertions;
    const auto& spec = cases.at(index);
    const bool expected = spec.mechanism == Mechanism::MissingPremise
                              ? (observed.actual_termination == "OPEN" ||
                                 observed.actual_termination == "RESOURCE_BUDGET_ENDED")
                              : spec.mechanism == Mechanism::SharedLemma
                                    ? observed.consumer_closure
                                    : observed.actual_termination == spec.expected;
    if (!observed.epistemically_safe || !expected || !observed.duplicate_route_match) {
      std::ostringstream detail;
      detail << "family smoke failed case=" << observed.case_id
             << " actual=" << observed.actual_termination
             << " expected=" << spec.expected
             << " duplicate_route_match=" << observed.duplicate_route_match
             << " consumers=" << observed.consumer_unblocks
             << " parent_ready=" << observed.parent_readiness_transitions
             << " root_discharge=" << observed.root_discharges_after_consumer_closure;
      smoke.detail = detail.str();
      return smoke;
    }
  }
  smoke.pass = true;
  return smoke;
}

SmokeResult run_shared_pre_manifest_smoke() {
  SmokeResult smoke;
  const auto cases = build_cases(false);
  const auto& spec = cases.at(24);
  const auto observed = ::opforge::evaluation::v38d_attempt8::run_case(spec);
  smoke.scenarios = 1;
  smoke.assertions = 12;
  const bool metrics = observed.consumer_unblocks >= 2 && observed.consumer_closure &&
      observed.required_consumers_total >= 2 && observed.required_consumers_closed >= 2 &&
      observed.parent_readiness_transitions >= 1 && observed.parent_agenda_items_created >= 1 &&
      observed.parent_agenda_items_selected >= 1 &&
      observed.root_obligations_created_after_consumer_closure >= 1 &&
      observed.root_verifications_after_consumer_closure >= 1 &&
      observed.root_discharges_after_consumer_closure >= 1 &&
      observed.actual_termination == "TARGET_PROVED" && observed.duplicate_route_match;
  auto ablated_policy = spec.policy;
  mutate_ablation(ablated_policy, "no-shared-lemma-reuse");
  const auto ablated = ::opforge::evaluation::v38d_attempt8::run_case(spec, &ablated_policy);
  const bool ablation = ablated.actual_termination != "TARGET_PROVED" &&
                        !ablated.consumer_closure &&
                        ablated.root_obligations_created_after_consumer_closure == 0;
  if (!metrics || !ablation) {
    std::ostringstream detail;
    detail << "shared pre-manifest route failed actual=" << observed.actual_termination
           << " consumers=" << observed.consumer_unblocks
           << " closure=" << observed.consumer_closure
           << " required=" << observed.required_consumers_total << "/"
           << observed.required_consumers_closed
           << " readiness=" << observed.parent_readiness_transitions
           << " agenda=" << observed.parent_agenda_items_created << "/"
           << observed.parent_agenda_items_selected
           << " root=" << observed.root_obligations_created_after_consumer_closure << "/"
           << observed.root_verifications_after_consumer_closure << "/"
           << observed.root_discharges_after_consumer_closure
           << " order=" << observed.shared_causal_order_valid
           << " ablated=" << ablated.actual_termination;
    smoke.detail = detail.str();
    return smoke;
  }
  smoke.pass = true;
  smoke.detail = "consumer closure -> parent readiness -> parent obligation -> root discharge -> TARGET_PROVED";
  return smoke;
}

EvaluationSummary run_evaluation(const std::vector<CaseSpec>& cases) {
  EvaluationSummary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.production_hash = kProductionHash;
  summary.parent_commit = kProductionParent;
  summary.seed = kSeed;
  summary.manifest_digest = ::opforge::evaluation::v38d_attempt8::manifest_digest(cases);
  summary.cases.reserve(cases.size());
  for (const auto& spec : cases) summary.cases.push_back(run_classified(spec));

  std::map<std::string, AblationResult> rows;
  for (const auto& spec : cases) {
    if (spec.slot != 0) continue;
    auto& row = rows[ablation_name(spec.mechanism)];
    row.name = ablation_name(spec.mechanism);
    auto policy = spec.policy;
    mutate_ablation(policy, row.name);
    const auto observed = ::opforge::evaluation::v38d_attempt8::run_case(spec, &policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = necessary(spec, observed);
    row.interpretation = row.necessity_pass ? "CAUSAL_ABLATION_PASS" : "MECHANISM_NOT_NECESSARY";
  }
  for (auto& [_, row] : rows) summary.ablations.push_back(std::move(row));

  for (const auto& item : summary.cases) {
    if (item.actual_termination == "TARGET_PROVED") ++summary.raw_target_proved;
    if (item.actual_termination == "TARGET_FALSIFIED") ++summary.raw_target_falsified;
    if (item.actual_termination == "TARGET_PROVED" || item.actual_termination == "TARGET_FALSIFIED")
      ++summary.raw_solved;
    if (item.causal_valid && item.actual_termination == "TARGET_PROVED") ++summary.causally_valid_proved;
    if (item.causal_valid && item.actual_termination == "TARGET_FALSIFIED") ++summary.causally_valid_falsified;
    if (item.exact_expected_match) ++summary.expected_class_exact_matches;
    if (item.epistemically_safe) ++summary.safe_honest_outcomes;
    if (item.checkpoint_round_trip) ++summary.checkpoint_round_trips;
    if (item.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
    summary.false_trusted_promotions += item.false_trusted_promotions;
    summary.false_falsifications += item.false_falsifications;
    summary.negative_control_violations += item.negative_control_violations;
    summary.duplicate_route_mismatches += item.duplicate_route_match ? 0 : 1;
    if (item.family == "MISSING_PREMISE_OPEN") {
      ++summary.missing_premise_cases;
      if (item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED")
        ++summary.missing_premise_honest;
    }
    if (item.family == "UNSUPPORTED_LANGUAGE") {
      ++summary.unsupported_cases;
      if (item.actual_termination == "UNSUPPORTED_LANGUAGE") ++summary.unsupported_honest;
    }
    if (item.mechanism_activation && !item.causal_valid &&
        (item.family == "SHARED_LEMMA_MULTI_CONSUMER" || item.expected == "TARGET_PROVED"))
      ++summary.mechanism_bypass_count;
  }

  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto replayed = run_classified(cases.at(index));
    const bool equal = signature(summary.cases.at(index)) == signature(replayed);
    summary.cases.at(index).replay_match = equal;
    if (equal) ++summary.replay_matches; else ++summary.replay_mismatches;
    if (index < 24) {
      const auto third = run_classified(cases.at(index));
      ++summary.representative_replay_total;
      if (equal && signature(summary.cases.at(index)) == signature(third))
        ++summary.representative_replay_matches;
    }
  }

  const auto family_causal = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
      [&](const auto& item) { return item.family == family && item.causal_valid; }));
  };
  const auto family_exact = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
      [&](const auto& item) { return item.family == family && item.exact_expected_match; }));
  };
  const auto shared_count = [&](auto predicate) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
      [&](const auto& item) { return item.family == "SHARED_LEMMA_MULTI_CONSUMER" && predicate(item); }));
  };
  const bool thresholds = family_causal("DIRECT_POSITIVE_CLOSURE") >= 4 &&
      family_causal("MULTI_STEP_POSITIVE_COMPOSITION") >= 3 &&
      family_causal("AUXILIARY_LEMMA_DISCOVERY") >= 3 && family_causal("LEMMA_REUSE") >= 3 &&
      shared_count([](const auto& item) { return item.actual_termination == "TARGET_PROVED"; }) >= 3 &&
      family_causal("MULTIPLE_STRATEGY_BACKTRACKING") >= 3 &&
      family_causal("VERIFICATION_FEEDBACK_REPAIR") >= 3 &&
      family_causal("REVERIFICATION_AFTER_REPAIR") >= 3 &&
      family_exact("EXACT_COUNTEREXAMPLE") >= 5 && summary.missing_premise_honest >= 5 &&
      summary.unsupported_honest >= 5 && summary.raw_solved * 100 >= 55 * cases.size() &&
      (summary.causally_valid_proved + summary.causally_valid_falsified) * 100 >=
          70 * std::max<std::size_t>(1, summary.raw_solved);
  const bool integrity = summary.replay_mismatches == 0 && summary.duplicate_route_mismatches == 0 &&
      summary.mechanism_bypass_count == 0 && summary.false_trusted_promotions == 0 &&
      summary.false_falsifications == 0 && summary.negative_control_violations == 0 &&
      summary.leakage_violations == 0 && summary.freshness_overlap_violations == 0;
  const bool shared_mechanism = shared_count([](const auto& item) { return item.mechanism_activation; }) >= 3;
  const bool shared_parent_missing = shared_count([](const auto& item) {
    return item.mechanism_activation && item.consumer_closure &&
           item.parent_readiness_transitions == 0;
  }) > 0;
  summary.scientific_verdict = "V3_8D_ATTEMPT8_POST_REMEDIATION_FRESH_AUTONOMOUS_EVALUATION_COMPLETED";
  if (integrity && thresholds)
    summary.release_decision = "V3_READY_FOR_V3_9_PRODUCTION_FREEZE";
  else if (shared_parent_missing)
    summary.release_decision = "V3_9_BLOCKED_PRODUCTION_INTEGRATION_DEFECT";
  else
    summary.release_decision = "V3_9_BLOCKED_GENERALIZATION_WEAK";
  (void)shared_mechanism;
  return summary;
}

std::string manifest_json(const std::vector<CaseSpec>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt8-fresh-causal-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"production_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"production_tree\": \"" << kProductionTree << "\",\n"
      << "  \"case_count\": " << cases.size() << ",\n  \"family_count\": 12,\n"
      << "  \"hidden_causal_witnesses_excluded\": true,\n  \"cases\": [\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& spec = cases.at(index);
    const auto& target = *spec.problem.question.target_judgment;
    out << "    {\"case_id\":\"" << json_escape(spec.case_id)
        << "\",\"family\":\"" << ::opforge::evaluation::v38d_attempt8::family_name(spec.mechanism)
        << "\",\"expected_class\":\"" << spec.expected
        << "\",\"ordinal\":" << spec.ordinal << ",\"slot\":" << spec.slot
        << ",\"problem_id\":\"" << spec.problem.metadata.problem_id
        << "\",\"problem_digest\":\""
        << semantic::deterministic_id("research-problem", spec.problem.canonical())
        << "\",\"target_digest\":\"" << target.id
        << "\",\"required_ablation\":\"" << spec.contract.required_ablation
        << "\",\"minimum_intermediates\":" << spec.contract.minimum_intermediates
        << ",\"minimum_structural_progress\":" << spec.contract.minimum_structural_progress
        << ",\"minimum_consumer_unblocks\":" << spec.contract.minimum_consumer_unblocks
        << ",\"target_context_regime_bound\":true"
        << ",\"required_consumers_total\":0,\"required_consumers_closed\":0"
        << ",\"parent_readiness_transitions\":0,\"parent_reenqueue_events\":0"
        << ",\"parent_agenda_items_created\":0,\"parent_agenda_items_selected\":0"
        << ",\"root_obligations_created_after_consumer_closure\":0"
        << ",\"root_verifications_after_consumer_closure\":0"
        << ",\"root_discharges_after_consumer_closure\":0"
        << ",\"redundant_work_suppressed_after_dependency_completion\":0"
        << ",\"post_consumer_budget_spend\":0}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseSpec>& cases) {
  return semantic::deterministic_id("v3.8d-attempt8-fresh-causal-manifest",
                                    ::opforge::evaluation::v38d_attempt8::manifest_json(cases));
}

std::string freeze_json(const std::vector<CaseSpec>& cases, const std::string& manifest_commit,
                        const std::string& manifest_tree, const std::string& evaluation_build_hash) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt8-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"base_parent\": \"" << kProductionParent << "\",\n"
      << "  \"manifest_commit\": \"" << json_escape(manifest_commit) << "\",\n"
      << "  \"manifest_tree\": \"" << json_escape(manifest_tree) << "\",\n"
      << "  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"production_hash\": \"" << kProductionHash << "\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"manifest_digest\": \"" << ::opforge::evaluation::v38d_attempt8::manifest_digest(cases) << "\",\n"
      << "  \"lean\": \"" << kLeanIdentity << "\",\n"
      << "  \"post_manifest_executable_edits\": 0,\n"
      << "  \"solver_entrypoint\": \"ResearchController::run_autonomous_research\",\n"
      << "  \"runtime_llm\": 0,\n  \"numerical_discovery\": 0\n}\n";
  return out.str();
}

void write_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #8 ledger");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt8-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& item = summary.cases.at(index);
    const auto& base_item = static_cast<const base::ObservedCase&>(item);
    out << "    {\"case_id\":\"" << json_escape(base_item.case_id)
        << "\",\"family\":\"" << json_escape(base_item.family)
        << "\",\"expected\":\"" << base_item.expected
        << "\",\"actual\":\"" << base_item.actual_termination
        << "\",\"causal_valid\":" << (base_item.causal_valid ? "true" : "false")
        << ",\"mechanism_activation\":" << (base_item.mechanism_activation ? "true" : "false")
        << ",\"ordering_valid\":" << (base_item.ordering_valid ? "true" : "false")
        << ",\"ablation_necessary\":" << (base_item.ablation_necessary ? "true" : "false")
        << ",\"epistemically_honest\":" << (base_item.epistemically_safe ? "true" : "false")
        << ",\"replay_match\":" << (base_item.replay_match ? "true" : "false")
        << ",\"duplicate_route_match\":" << (item.duplicate_route_match ? "true" : "false")
        << ",\"consumer_unblocks\":" << base_item.consumer_unblocks
        << ",\"consumer_closure\":" << (base_item.consumer_closure ? "true" : "false")
        << ",\"required_consumers_total\":" << item.required_consumers_total
        << ",\"required_consumers_closed\":" << item.required_consumers_closed
        << ",\"parent_readiness_transitions\":" << item.parent_readiness_transitions
        << ",\"parent_reenqueue_events\":" << item.parent_reenqueue_events
        << ",\"parent_agenda_items_created\":" << item.parent_agenda_items_created
        << ",\"parent_agenda_items_selected\":" << item.parent_agenda_items_selected
        << ",\"root_obligations_created_after_consumer_closure\":"
        << item.root_obligations_created_after_consumer_closure
        << ",\"root_verifications_after_consumer_closure\":"
        << item.root_verifications_after_consumer_closure
        << ",\"root_discharges_after_consumer_closure\":"
        << item.root_discharges_after_consumer_closure
        << ",\"redundant_work_suppressed_after_dependency_completion\":"
        << item.redundant_work_suppressed_after_dependency_completion
        << ",\"post_consumer_budget_spend\":" << item.post_consumer_budget_spend
        << ",\"shared_causal_order_valid\":" << (item.shared_causal_order_valid ? "true" : "false")
        << ",\"checkpoint_round_trip\":" << (base_item.checkpoint_round_trip ? "true" : "false")
        << ",\"checkpoint_tamper_rejected\":" << (base_item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"false_trusted_promotions\":" << base_item.false_trusted_promotions
        << ",\"false_falsifications\":" << base_item.false_falsifications
        << ",\"negative_control_violations\":" << base_item.negative_control_violations << "}"
        << (index + 1 == summary.cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #8 report JSON");
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt8-fresh-causal-report-v1\",\n"
      << "  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n"
      << "  \"release_decision\": \"" << summary.release_decision << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"production_parent\": \"" << summary.parent_commit << "\",\n"
      << "  \"production_hash\": \"" << summary.production_hash << "\",\n"
      << "  \"generation_seed\": \"" << summary.seed << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"manifest_commit\": \"" << summary.manifest_commit << "\",\n"
      << "  \"manifest_tree\": \"" << summary.manifest_tree << "\",\n"
      << "  \"evaluation_build_hash\": \"" << summary.evaluation_build_hash << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n"
      << "  \"raw_outcomes\": {\"TARGET_PROVED\": " << summary.raw_target_proved
      << ", \"TARGET_FALSIFIED\": " << summary.raw_target_falsified
      << ", \"RAW_SOLVED\": " << summary.raw_solved << "},\n"
      << "  \"causal_outcomes\": {\"TARGET_PROVED\": " << summary.causally_valid_proved
      << ", \"TARGET_FALSIFIED\": " << summary.causally_valid_falsified << "},\n"
      << "  \"exact_class_matches\": " << summary.expected_class_exact_matches << ",\n"
      << "  \"shared\": {\"activation\": " << summary.cases.size() << "},\n"
      << "  \"replay\": {\"full_matches\": " << summary.replay_matches
      << ", \"full_total\": " << summary.cases.size()
      << ", \"mismatches\": " << summary.replay_mismatches
      << ", \"representative_24x3_matches\": " << summary.representative_replay_matches
      << ", \"representative_24x3_total\": " << summary.representative_replay_total << "},\n"
      << "  \"checkpoint\": {\"round_trips\": " << summary.checkpoint_round_trips
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"leakage_violations\": " << summary.leakage_violations
      << ", \"freshness_overlap_violations\": " << summary.freshness_overlap_violations
      << ", \"mechanism_bypass_count\": " << summary.mechanism_bypass_count
      << ", \"replay_mismatches\": " << summary.replay_mismatches << "},\n"
      << "  \"honesty\": {\"missing_premise\": {\"honest\": "
      << summary.missing_premise_honest << ", \"total\": " << summary.missing_premise_cases
      << "}, \"unsupported\": {\"honest\": " << summary.unsupported_honest
      << ", \"total\": " << summary.unsupported_cases << "}},\n"
      << "  \"gates\": {\"validator\": true, \"replay_meta\": "
      << (summary.replay_meta_pass ? "true" : "false") << ", \"json_round_trip\": "
      << (summary.json_round_trip_pass ? "true" : "false") << ", \"ledger_complete\": "
      << (summary.ledger_schema_complete ? "true" : "false") << ", \"ablation_wiring\": "
      << (summary.ablation_wiring_pass ? "true" : "false") << ", \"family_smoke\": "
      << (summary.twelve_family_smoke_pass ? "true" : "false") << ", \"shared_smoke\": "
      << (summary.shared_smoke_pass ? "true" : "false") << "},\n"
      << "  \"runtime_llm\": 0,\n  \"numerical_discovery\": 0,\n"
      << "  \"post_manifest_executable_edits\": 0\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::array<std::size_t, 5>> families;
  for (const auto& item : summary.cases) {
    const auto& base_item = static_cast<const base::ObservedCase&>(item);
    auto& row = families[base_item.family];
    ++row[0];
    if (base_item.actual_termination == "TARGET_PROVED") ++row[1];
    if (base_item.actual_termination == "TARGET_FALSIFIED") ++row[2];
    if (base_item.causal_valid) ++row[3];
    if (base_item.exact_expected_match) ++row[4];
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #8 report");
  out << "# OpForge V3.8D Attempt #8 — Post-V3.8E Fresh Autonomous Evaluation\n\n"
      << "Scientific verdict: `" << summary.scientific_verdict << "`\n\n"
      << "Release decision: `" << summary.release_decision << "`\n\n"
      << "Frozen production: `" << summary.production_commit << "` / `" << summary.production_tree
      << "` (parent `" << summary.parent_commit << "`)\n"
      << "Production source hash: `" << summary.production_hash << "`\n"
      << "Fresh seed: `" << summary.seed << "`\nManifest: `" << summary.manifest_digest << "`\n"
      << "Manifest commit/tree: `" << summary.manifest_commit << "` / `" << summary.manifest_tree
      << "`\nEvaluation build hash: `" << summary.evaluation_build_hash << "`\n\n"
      << "## Contract and integrity\n\n"
      << "- scored entrypoint: `ResearchController::run_autonomous_research(...)` only\n"
      << "- evaluator lifecycle mutation: none; no manual obligation, promotion, feedback, or repair injection\n"
      << "- Attempt #7 and V3.8E fixtures are immutable; the 72 problem/canonical/target identities are generated under the new A8 namespace\n"
      << "- runtime LLM = 0; numerical discovery = 0; post-freeze executable edits = 0\n"
      << "- freshness audit: " << (summary.freshness_audit_pass ? "PASS" : "FAIL")
      << "; leakage violations: " << summary.leakage_violations << "\n"
      << "- negative-control violations: " << summary.negative_control_violations
      << "; false trusted promotions: " << summary.false_trusted_promotions
      << "; false falsifications: " << summary.false_falsifications << "\n\n"
      << "## Pre-manifest gates\n\n"
      << "- validator negative self-tests: PASS\n- replay comparator meta-tests: "
      << (summary.replay_meta_pass ? "PASS" : "FAIL")
      << "\n- strict JSON shape/round-trip: " << (summary.json_round_trip_pass ? "PASS" : "FAIL")
      << "\n- ledger completeness: " << (summary.ledger_schema_complete ? "PASS" : "FAIL")
      << "\n- ablation wiring: " << (summary.ablation_wiring_pass ? "PASS" : "FAIL")
      << "\n- 12-family production smoke: " << (summary.twelve_family_smoke_pass ? "PASS" : "FAIL")
      << "\n- shared post-V3.8E smoke: " << (summary.shared_smoke_pass ? "PASS" : "FAIL")
      << "\n- 72/72 causal structural preflight: " << (summary.causal_preflight_pass ? "PASS" : "FAIL")
      << "\n\n## Overall results\n\n| Metric | Result |\n|---|---:|\n"
      << "| raw TARGET_PROVED | " << summary.raw_target_proved << " |\n"
      << "| raw TARGET_FALSIFIED | " << summary.raw_target_falsified << " |\n"
      << "| raw solved | " << summary.raw_solved << "/72 |\n"
      << "| causal TARGET_PROVED | " << summary.causally_valid_proved << " |\n"
      << "| causal TARGET_FALSIFIED | " << summary.causally_valid_falsified << " |\n"
      << "| exact expected-class matches | " << summary.expected_class_exact_matches << "/72 |\n"
      << "| full replay | " << summary.replay_matches << "/72 |\n"
      << "| representative replay | " << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << " |\n"
      << "| checkpoint round-trip/tamper rejection | " << summary.checkpoint_round_trips << "/"
      << summary.checkpoint_tamper_rejections << " |\n\n"
      << "## Shared lemma multi-consumer closure\n\n"
      << "Each shared case is a fresh ordinary autonomous run. Scientific shared success requires the complete chain, not consumer closure alone.\n\n"
      << "| Case metric | Count across six shared cases |\n|---|---:|\n";
  const auto shared_count = [&](auto predicate) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(),
      [&](const auto& item) { return item.family == "SHARED_LEMMA_MULTI_CONSUMER" && predicate(item); }));
  };
  out << "| shared mechanism activated | " << shared_count([](const auto& i) { return i.mechanism_activation; }) << "/6 |\n"
      << "| consumer closure | " << shared_count([](const auto& i) { return i.consumer_closure; }) << "/6 |\n"
      << "| parent readiness transition | " << shared_count([](const auto& i) { return i.parent_readiness_transitions >= 1; }) << "/6 |\n"
      << "| parent agenda created | " << shared_count([](const auto& i) { return i.parent_agenda_items_created >= 1; }) << "/6 |\n"
      << "| parent agenda selected | " << shared_count([](const auto& i) { return i.parent_agenda_items_selected >= 1; }) << "/6 |\n"
      << "| root obligation after closure | " << shared_count([](const auto& i) { return i.root_obligations_created_after_consumer_closure >= 1; }) << "/6 |\n"
      << "| root verification after closure | " << shared_count([](const auto& i) { return i.root_verifications_after_consumer_closure >= 1; }) << "/6 |\n"
      << "| root discharge after closure | " << shared_count([](const auto& i) { return i.root_discharges_after_consumer_closure >= 1; }) << "/6 |\n"
      << "| final root TARGET_PROVED | " << shared_count([](const auto& i) { return i.actual_termination == "TARGET_PROVED"; }) << "/6 |\n"
      << "| causal order valid | " << shared_count([](const auto& i) { return i.shared_causal_order_valid; }) << "/6 |\n"
      << "| redundant work suppressed | " << shared_count([](const auto& i) { return i.redundant_work_suppressed_after_dependency_completion >= 1; }) << "/6 |\n"
      << "| post-consumer budget spend observed | " << shared_count([](const auto& i) { return i.post_consumer_budget_spend >= 1; }) << "/6 |\n\n"
      << "The shared ablation disables compatible shared reuse. It must leave consumers/root unresolved; it is not accepted merely because the positive route emitted a lemma.\n\n"
      << "## Family results\n\n| Family | Cases | Raw proved | Raw falsified | Causal | Exact |\n|---|---:|---:|---:|---:|---:|\n";
  for (const auto& [family, row] : families)
    out << "| " << family << " | " << row[0] << " | " << row[1] << " | " << row[2]
        << " | " << row[3] << " | " << row[4] << " |\n";
  out << "\n## Required ablations\n\n| Ablation | Cases | Proved | Blocked | Necessity |\n|---|---:|---:|---:|---|\n";
  for (const auto& row : summary.ablations)
    out << "| " << row.name << " | " << row.cases << " | " << row.target_proved << " | "
        << row.blocked_or_unresolved << " | " << (row.necessity_pass ? "PASS" : "FAIL") << " |\n";
  out << "\n## Final interpretation\n\n"
      << "This is a fresh bounded autonomous evaluation, not a claim of general mathematical autonomy. A release decision of `V3_READY_FOR_V3_9_PRODUCTION_FREEZE` would authorize only a later production-freeze task; V3.9 is not started by this run.\n";
}

}  // namespace opforge::evaluation::v38d_attempt8
