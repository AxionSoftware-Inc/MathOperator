#include "remediation_fixtures.hpp"

#include <string>

namespace opforge::evaluation::v38d_forensic_remediation {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace ev = v38d_evidence;
namespace release = v38d_release;

semantic::ExpressionPtr ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(semantic::ExpressionPtr outer,
                                semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(std::move(outer), std::move(inner));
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

void add_space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration value;
  value.name = id;
  value.dimension = 2;
  value.regularity = "C1";
  value.refresh_id();
  theory.add_space(std::move(value));
}

void add_operator(semantic::Theory& theory, const std::string& id) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "forensic_remediation_" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3_8d-forensic-remediation-development-fixture";
  theory.add_operator(std::move(value));
}

AutonomousResearchPolicy policy_for(DevelopmentFamily family) {
  AutonomousResearchPolicy value;
  value.scope_id = "v3_8d-forensic-remediation-development-policy";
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
  value.control.scope_id = value.scope_id;
  value.control.strategy_policy.max_candidates = 64;
  value.control.strategy_policy.max_structural_cost = 256;
  value.control.strategy_policy.max_strategy_attempts = 64;
  value.control.strategy_policy.scope_id = value.scope_id;
  value.control.execution_policy.max_structural_steps = 256;
  value.control.execution_policy.max_generated_conjectures = 128;
  value.control.execution_policy.max_proof_obligations = 256;
  value.control.execution_policy.max_subgoals = 32;
  value.control.execution_policy.scope_id = value.scope_id;
  value.scheduling.max_scheduler_iterations = 24;
  value.scheduling.max_agenda_items = 512;
  value.scheduling.max_stall_iterations = 4;
  value.scheduling.max_deferrals = 3;
  value.scheduling.enable_fairness = true;
  value.scheduling.enable_evidence_preserving_closure = true;
  value.scheduling.scope_id = value.scope_id;
  value.repair.max_feedback_events = 32;
  value.repair.max_repair_plans = 32;
  value.repair.max_repair_attempts = 32;
  value.repair.max_scheduler_iterations = 64;
  value.repair.scope_id = value.scope_id;

  switch (family) {
    case DevelopmentFamily::MultiStep:
      value.control.strategy_policy.allowed_families = {
          StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
      break;
    case DevelopmentFamily::AuxiliaryLemma:
      value.control.strategy_policy.allowed_families = {StrategyFamily::AuxiliaryLemma};
      break;
    case DevelopmentFamily::VerifiedReuse:
      value.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
      break;
    case DevelopmentFamily::Backtrack:
      value.control.strategy_policy.allowed_families = {
          StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
      break;
  }
  return value;
}

}  // namespace

release::FutureAttemptCase make_case(DevelopmentFamily family) {
  const auto tag = family == DevelopmentFamily::MultiStep ? "multi" :
      family == DevelopmentFamily::AuxiliaryLemma ? "aux" :
      family == DevelopmentFamily::VerifiedReuse ? "reuse" : "backtrack";
  const auto stem = std::string("forensic_dev_") + tag;
  const auto origin = stem + "_origin";
  const auto bridge = stem + "_bridge";
  const auto parent = stem + "_parent";

  ResearchProblem problem;
  problem.metadata.problem_id = stem + "_problem";
  problem.metadata.provenance = "v3_8d-forensic-remediation-development-input";
  problem.metadata.theory_version = "v3_8d-forensic-remediation-development-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = problem.metadata.provenance;
  for (const auto& suffix : {"a", "b", "c", "d"}) add_space(problem.theory, stem + "_space_" + suffix);
  add_operator(problem.theory, origin);
  add_operator(problem.theory, bridge);
  add_operator(problem.theory, parent);

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  semantic::Judgment target = defined(problem, compose(ref(bridge), ref(origin)));
  if (family == DevelopmentFamily::AuxiliaryLemma)
    target = defined(problem, compose(ref(parent), target.operands.front()));
  if (family == DevelopmentFamily::VerifiedReuse) {
    const auto prerequisite = defined(problem, ref(origin));
    auto trusted = prerequisite;
    trusted.status = semantic::EpistemicStatus::SymbolicVerification;
    trusted.refresh_id();
    problem.knowledge.trusted_facts.push_back(trusted);
    problem.knowledge.goal_dependencies.push_back(
        {target, trusted, GoalDependencyKind::SharedLemma, "forensic-reuse-branch"});
  }

  problem.question.kind = ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "development-only forensic remediation route";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_primary", stem + "_secondary"};
  problem.scope.allowed_constructor_families =
      family == DevelopmentFamily::AuxiliaryLemma
          ? std::vector<std::string>{"v3.2-structural-generation"}
          : std::vector<std::string>{"v3.3-strategy"};
  problem.scope.bounds = {"forensic-depth=16", "forensic-frontier=128"};
  problem.scope.resources.max_transitions = 1024;
  problem.scope.resources.max_generated_states = 2048;
  problem.scope.resources.max_active_goals = 128;
  problem.scope.resources.max_proof_obligations = 256;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 1024;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "forensic-remediation-structural-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  problem.relation_contracts.push_back(
      RelationContract::alias("defined", "defined", "forensic typed relation"));
  problem.theory.refresh_id();
  problem.refresh_id();

  const auto family_contract = family == DevelopmentFamily::MultiStep
      ? ev::DiagnosticFamily::MultiStep
      : family == DevelopmentFamily::AuxiliaryLemma ? ev::DiagnosticFamily::AuxiliaryLemma
      : family == DevelopmentFamily::VerifiedReuse ? ev::DiagnosticFamily::VerifiedReuse
      : ev::DiagnosticFamily::Backtrack;
  return {problem, policy_for(family), ev::contract_for(family_contract), development_provenance()};
}

std::vector<release::FutureAttemptCase> build_corrected_cases() {
  return {make_case(DevelopmentFamily::MultiStep),
          make_case(DevelopmentFamily::AuxiliaryLemma),
          make_case(DevelopmentFamily::VerifiedReuse),
          make_case(DevelopmentFamily::Backtrack)};
}

release::EvaluationProvenance development_provenance() {
  return {"forensic-baseline-production-identity",
          "forensic-baseline-production-tree",
          "forensic-remediation-parent",
          "forensic-tested-production-identity",
          "forensic-tested-production-tree",
          "forensic-tested-production-identity",
          "forensic-tested-production-tree",
          "forensic-development-harness",
          "forensic-development-harness-tree",
          "forensic-development-fixture-manifest"};
}

}  // namespace opforge::evaluation::v38d_forensic_remediation
