#include "opforge/research/v3/strategy_models.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string values(std::string tag, const std::vector<T>& input, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(input.size());
  for (const auto& item : input) result.push_back(function(item));
  return list(std::move(tag), std::move(result), sort_values);
}

}  // namespace

const char* to_string(StrategyPreconditionStatus value) {
  switch (value) {
    case StrategyPreconditionStatus::Valid: return "VALID";
    case StrategyPreconditionStatus::Open: return "OPEN";
    case StrategyPreconditionStatus::Unsupported: return "UNSUPPORTED";
    case StrategyPreconditionStatus::Invalid: return "INVALID";
  }
  return "UNKNOWN";
}

const char* to_string(StrategySelectionStatus value) {
  switch (value) {
    case StrategySelectionStatus::Selected: return "SELECTED";
    case StrategySelectionStatus::TiedAlternatives: return "TOP_EQUIVALENT_STRATEGIES";
    case StrategySelectionStatus::NoAdmissibleStrategy: return "NO_ADMISSIBLE_STRATEGY";
    case StrategySelectionStatus::BudgetEnded: return "BUDGET_ENDED";
  }
  return "UNKNOWN";
}

bool StrategyPolicy::allows(StrategyFamily family) const {
  return allowed_families.empty() ||
         std::find(allowed_families.begin(), allowed_families.end(), family) != allowed_families.end();
}

std::string StrategyPolicy::canonical() const {
  std::vector<std::string> families;
  for (const auto family : allowed_families) families.emplace_back(to_string(family));
  return list("strategy_policy", {list("families", families), std::to_string(max_candidates),
                                   std::to_string(max_structural_cost),
                                   std::to_string(max_subgoals_per_candidate),
                                   std::to_string(max_strategy_attempts), scope_id,
                                   std::to_string(deterministic_seed)}, false);
}

std::string StrategySelectionPolicy::canonical() const {
  return list("strategy_selection_policy", {std::to_string(max_alternatives),
                                              retain_tied_alternatives ? "retain_ties" : "drop_ties",
                                              allow_open_selection ? "allow_open" : "reject_open",
                                              allow_unsupported_selection ? "allow_unsupported" : "reject_unsupported",
                                              policy_id}, false);
}

std::string StrategyExecutionPolicy::canonical() const {
  return list("strategy_execution_policy", {std::to_string(max_subgoals),
                                              std::to_string(max_generated_conjectures),
                                              std::to_string(max_proof_obligations),
                                              std::to_string(max_structural_steps),
                                              allow_safe_verification_requests ? "safe_verification" : "no_verification",
                                              scope_id, std::to_string(deterministic_seed)}, false);
}

std::string StrategyCandidate::identity_canonical() const {
  return list("strategy_candidate_identity", {
      to_string(family), values("goals", applicable_goal_ids, [](const auto& value) { return value; }),
      values("required_facts", required_fact_ids, [](const auto& value) { return value; }),
      values("constructors", required_constructors, [](const auto& value) { return value; }),
      values("subgoal_shapes", generated_subgoal_shapes,
             [](const auto& value) { return value.canonical(); }),
      expected_structural_effect, std::to_string(estimated_structural_cost),
      std::to_string(proof_obligation_impact), std::to_string(dependency_reduction),
      std::to_string(unresolved_goal_coverage), values("assumptions", assumptions,
                                                        [](const auto& value) { return value; })}, false);
}

void StrategyCandidate::refresh_id() {
  stable_id = semantic::deterministic_id("v3.3-strategy-candidate", identity_canonical());
}

std::string StrategyCandidate::canonical() const {
  return list("strategy_candidate", {identity_canonical(), to_string(precondition),
                                      std::to_string(unsupported_prerequisites),
                                      affects_active_goal ? "affects_goal" : "not_goal_relevant",
                                      trusted_semantic_applicability ? "trusted_applicability" : "no_trusted_applicability",
                                      constructor_applicable ? "constructor_applicable" : "constructor_unavailable",
                                      failure_memory_blocked ? "failure_memory_blocked" : "not_failure_memory_blocked",
                                      values("open_or_unsupported", open_or_unsupported_prerequisites,
                                             [](const auto& value) { return value; }),
                                      provenance.canonical(), resource_estimate.canonical()}, false);
}

std::string StrategyCandidateSet::canonical() const {
  return list("strategy_candidate_set", {
      values("candidates", candidates, [](const auto& value) { return value.canonical(); }),
      values("rejected", rejected, [](const auto& value) { return value.canonical(); }),
      std::to_string(branches_avoided), std::to_string(raw_structural_work), scope_id, candidate_digest}, false);
}

std::string StrategyDecisionKey::canonical() const {
  return list("strategy_decision_key", {std::to_string(precondition_rank), std::to_string(goal_relevance_rank),
                                         std::to_string(unsupported_prerequisites),
                                         std::to_string(dependency_reduction),
                                         std::to_string(proof_obligation_impact),
                                         std::to_string(trusted_applicability_rank),
                                         std::to_string(structural_cost), canonical_strategy_id}, false);
}

std::string StrategyDecisionRecord::canonical() const {
  return list("strategy_decision", {candidate_id, key.canonical(), selected ? "selected" : "not_selected",
                                     tied ? "tied" : "not_tied",
                                     values("signals", signals, [](const auto& value) { return value; }, false)}, false);
}

std::string StrategySelectionResult::canonical() const {
  return list("strategy_selection", {to_string(status),
                                      values("selected", selected,
                                             [](const auto& value) { return value.canonical(); }),
                                      values("ties", tied_strategy_ids,
                                             [](const auto& value) { return value; }),
                                      values("decisions", decisions,
                                             [](const auto& value) { return value.canonical(); }),
                                      values("unavailable", unavailable,
                                             [](const auto& value) { return value.canonical(); }),
                                      rationale, selection_digest, pre_verification_selection_digest}, false);
}

void StrategyConstructionArtifact::refresh_id() {
  stable_id = semantic::deterministic_id("v3.3-construction-artifact", canonical());
}

std::string StrategyConstructionArtifact::canonical() const {
  return list("strategy_construction", {stable_id, to_string(family), kind,
                                         values("components", canonical_components,
                                                [](const auto& value) { return value; }, false),
                                         provenance.canonical()}, false);
}

std::string StrategyExecutionResult::canonical() const {
  return list("strategy_execution", {
      before_state_id, strategy_candidate_id,
      values("selected_goals", selected_goal_ids, [](const auto& value) { return value; }),
      values("consumed_facts", consumed_trusted_facts, [](const auto& value) { return value; }),
      values("subgoals", generated_subgoals, [](const auto& value) { return value.canonical(); }),
      values("requests", conjecture_requests, [](const auto& value) { return value.canonical(); }),
      values("conjectures", generated_conjectures, [](const auto& value) { return value.canonical(); }),
      values("artifacts", construction_artifacts, [](const auto& value) { return value.canonical(); }),
      values("obligations", proof_obligations, [](const auto& value) { return value.canonical(); }),
      values("failures", failures, [](const auto& value) { return value.canonical(); }),
      values("verification_requests", safe_verification_requests,
             [](const auto& value) { return value.canonical(); }),
      resources.canonical(), after_state.canonical(), to_string(termination), provenance.canonical(),
      strategy_selection_digest_before_verification, verification_was_invoked ? "verification_invoked" : "no_verification",
      execution_digest}, false);
}

std::string StrategyMetrics::canonical() const {
  return list("strategy_metrics", {std::to_string(capability_cases),
                                    std::to_string(strategy_candidates_enumerated),
                                    std::to_string(admissible_candidates), std::to_string(invalid_candidates),
                                    std::to_string(open_candidates), std::to_string(unsupported_candidates),
                                    std::to_string(selected_strategies), std::to_string(tied_alternatives),
                                    std::to_string(executed_steps), std::to_string(generated_subgoals),
                                    std::to_string(generated_conjectures), std::to_string(proof_obligations),
                                    std::to_string(failures), std::to_string(exact_repeat_attempts_avoided),
                                    std::to_string(policy_ablation_outcomes), std::to_string(raw_structural_work),
                                    std::to_string(branches_avoided), std::to_string(budget_ended),
                                    std::to_string(relative_exhaustion), std::to_string(false_trusted_promotions),
                                    std::to_string(negative_control_violations)}, false);
}

}  // namespace opforge::research::v3
