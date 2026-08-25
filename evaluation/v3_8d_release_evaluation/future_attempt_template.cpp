#include "future_attempt_template.hpp"

#include <algorithm>
#include <functional>

namespace opforge::evaluation::v38d_release {

namespace {

using research::v3::GoalDependencyKind;
using research::v3::StrategyFamily;

bool has_strategy(const FutureAttemptCase& item, StrategyFamily family) {
  const auto& allowed = item.policy.control.strategy_policy.allowed_families;
  return std::find(allowed.begin(), allowed.end(), family) != allowed.end();
}

bool scope_allows(const FutureAttemptCase& item, const std::string& constructor) {
  const auto& allowed = item.problem.scope.allowed_constructor_families;
  return allowed.empty() ||
      std::find(allowed.begin(), allowed.end(), constructor) != allowed.end() ||
      std::find(allowed.begin(), allowed.end(), "v3.3-strategy") != allowed.end();
}

bool has_composition(const research::v3::ResearchProblem& problem) {
  if (!problem.question.target_judgment ||
      problem.question.target_judgment->operands.empty()) return false;
  const auto& root = problem.question.target_judgment->operands.front();
  std::function<bool(const semantic::ExpressionPtr&)> visit = [&](const auto& expression) {
    if (!expression) return false;
    if (expression->kind == semantic::ExpressionKind::Composition) return true;
    for (const auto& child : expression->children)
      if (visit(child)) return true;
    return false;
  };
  return visit(root);
}

bool compatible_verified_fact(const research::v3::ResearchProblem& problem,
                              const semantic::Judgment& prerequisite) {
  const auto matches = [&](const auto& fact) {
    return fact.canonical() == prerequisite.canonical() &&
        fact.context_id == problem.context.id &&
        fact.regime.canonical() == problem.context.active_regime.canonical() &&
        (fact.status == semantic::EpistemicStatus::SymbolicVerification ||
         fact.status == semantic::EpistemicStatus::FormalVerification);
  };
  return std::any_of(problem.knowledge.trusted_facts.begin(),
                     problem.knowledge.trusted_facts.end(), matches) ||
      std::any_of(problem.knowledge.derived_trusted_facts.begin(),
                  problem.knowledge.derived_trusted_facts.end(), matches);
}

void issue(FutureAttemptPreflightResult& result, const std::string& case_id,
           const std::string& detail) {
  result.valid = false;
  result.errors.push_back(case_id + ": " + detail);
}

}  // namespace

FutureAttemptPreflightResult preflight_future_attempt(
    const std::vector<FutureAttemptCase>& cases) {
  FutureAttemptPreflightResult result;
  for (const auto& item : cases) {
    const auto case_id = item.problem.metadata.problem_id.empty()
        ? item.problem.stable_id : item.problem.metadata.problem_id;
    std::string reason;
    if (!item.problem.valid(&reason)) issue(result, case_id, "problem invalid: " + reason);
    if (!item.policy.valid(&reason)) issue(result, case_id, "policy invalid: " + reason);
    if (item.contract != evidence::contract_for(item.contract.family))
      issue(result, case_id, "non-canonical family contract");

    if (!item.contract.requires_causal_proof) continue;
    if (item.policy.control.strategy_policy.allowed_families.empty()) {
      issue(result, case_id, "positive family has no allowed strategy route");
      continue;
    }

    switch (item.contract.family) {
      case evidence::DiagnosticFamily::MultiStep:
        if (!has_composition(item.problem)) issue(result, case_id, "MULTI_STEP target has no composition route");
        if (!has_strategy(item, StrategyFamily::AuxiliaryLemma) &&
            !has_strategy(item, StrategyFamily::DecomposeTarget))
          issue(result, case_id, "MULTI_STEP lacks a composition-capable constructor");
        if (!scope_allows(item, "v3.2-structural-generation") &&
            !scope_allows(item, "composition_decomposition"))
          issue(result, case_id, "MULTI_STEP constructors are blocked by scope");
        break;
      case evidence::DiagnosticFamily::AuxiliaryLemma:
        if (!has_composition(item.problem)) issue(result, case_id, "AUXILIARY_LEMMA target has no lemma route");
        if (!has_strategy(item, StrategyFamily::AuxiliaryLemma) ||
            !scope_allows(item, "v3.2-structural-generation"))
          issue(result, case_id, "AUXILIARY_LEMMA requires the v3.2 structural-generation constructor");
        break;
      case evidence::DiagnosticFamily::VerifiedReuse: {
        bool dependency_route = false;
        for (const auto& declaration : item.problem.knowledge.goal_dependencies) {
          if (declaration.kind != GoalDependencyKind::SharedLemma) continue;
          dependency_route = dependency_route ||
              compatible_verified_fact(item.problem, declaration.prerequisite);
        }
        if (!dependency_route)
          issue(result, case_id, "VERIFIED_REUSE lacks a compatible verified/trusted reusable lemma");
        break;
      }
      case evidence::DiagnosticFamily::Backtrack:
        if (!has_composition(item.problem)) issue(result, case_id, "BACKTRACK has no reachable route-A target topology");
        if (item.policy.control.max_backtracks == 0 ||
            item.policy.control.max_alternatives_per_state < 2 ||
            item.policy.control.strategy_policy.allowed_families.size() < 2)
          issue(result, case_id, "BACKTRACK requires a genuine failure/block and a distinct alternate route");
        if (!scope_allows(item, "v3.2-structural-generation") &&
            !scope_allows(item, "direct_structural_step"))
          issue(result, case_id, "BACKTRACK routes are blocked by scope");
        break;
      case evidence::DiagnosticFamily::ProofRepair:
      case evidence::DiagnosticFamily::Reverification: {
        const bool premise = std::any_of(
            item.problem.knowledge.goal_dependencies.begin(),
            item.problem.knowledge.goal_dependencies.end(), [](const auto& declaration) {
              return declaration.kind == GoalDependencyKind::VerificationPremise;
            });
        if (!premise || !item.policy.enable_repair_handoff ||
            !item.policy.repair.repair_planning_enabled)
          issue(result, case_id, "verification family lacks a repair setup and route");
        if (item.contract.family == evidence::DiagnosticFamily::ProofRepair &&
            item.policy.repair.max_repair_plans == 0)
          issue(result, case_id, "PROOF_REPAIR has no repair-plan capacity");
        break;
      }
      default:
        if (!item.problem.question.target_judgment)
          issue(result, case_id, "positive family has no declared target");
        break;
    }
  }
  return result;
}

FutureAttemptReport run_future_attempt_template(
    const std::vector<FutureAttemptCase>& frozen_cases) {
  FutureAttemptReport report;
  std::vector<ReleaseScientificCaseRecord> records;
  report.cases.reserve(frozen_cases.size());
  records.reserve(frozen_cases.size());
  for (const auto& item : frozen_cases) {
    report.cases.push_back(evaluate_release_case(item.problem, item.policy,
                                                 item.contract, item.provenance));
    records.push_back(report.cases.back().record());
  }
  report.aggregate = ReleaseScorer::score(records);
  return report;
}

}  // namespace opforge::evaluation::v38d_release
