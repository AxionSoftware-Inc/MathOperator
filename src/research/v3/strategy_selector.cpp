#include "opforge/research/v3/strategy_selector.hpp"

#include <algorithm>
#include <tuple>

namespace opforge::research::v3 {
namespace {

StrategyDecisionKey key_for(const StrategyCandidate& candidate) {
  StrategyDecisionKey key;
  key.precondition_rank = candidate.precondition == StrategyPreconditionStatus::Valid ? 0 :
                          candidate.precondition == StrategyPreconditionStatus::Open ? 1 :
                          candidate.precondition == StrategyPreconditionStatus::Unsupported ? 2 : 3;
  key.goal_relevance_rank = candidate.affects_active_goal ? 1 : 0;
  key.unsupported_prerequisites = candidate.unsupported_prerequisites;
  key.dependency_reduction = candidate.dependency_reduction;
  key.proof_obligation_impact = candidate.proof_obligation_impact;
  key.trusted_applicability_rank = candidate.trusted_semantic_applicability ? 1 : 0;
  key.structural_cost = candidate.estimated_structural_cost;
  key.canonical_strategy_id = candidate.stable_id;
  return key;
}

bool better_without_id(const StrategyDecisionKey& left, const StrategyDecisionKey& right) {
  return std::tie(left.precondition_rank, left.goal_relevance_rank,
                  left.unsupported_prerequisites, left.dependency_reduction,
                  left.proof_obligation_impact, left.trusted_applicability_rank,
                  left.structural_cost) ==
         std::tie(right.precondition_rank, right.goal_relevance_rank,
                  right.unsupported_prerequisites, right.dependency_reduction,
                  right.proof_obligation_impact, right.trusted_applicability_rank,
                  right.structural_cost);
}

bool better(const StrategyDecisionKey& left, const StrategyDecisionKey& right) {
  if (left.precondition_rank != right.precondition_rank) return left.precondition_rank < right.precondition_rank;
  if (left.goal_relevance_rank != right.goal_relevance_rank) return left.goal_relevance_rank > right.goal_relevance_rank;
  if (left.unsupported_prerequisites != right.unsupported_prerequisites)
    return left.unsupported_prerequisites < right.unsupported_prerequisites;
  if (left.dependency_reduction != right.dependency_reduction)
    return left.dependency_reduction > right.dependency_reduction;
  if (left.proof_obligation_impact != right.proof_obligation_impact)
    return left.proof_obligation_impact > right.proof_obligation_impact;
  if (left.trusted_applicability_rank != right.trusted_applicability_rank)
    return left.trusted_applicability_rank > right.trusted_applicability_rank;
  if (left.structural_cost != right.structural_cost) return left.structural_cost < right.structural_cost;
  return left.canonical_strategy_id < right.canonical_strategy_id;
}

std::vector<std::string> signals_for(const StrategyCandidate& candidate, const StrategyDecisionKey& key) {
  return {"precondition_rank=" + std::to_string(key.precondition_rank),
          "goal_relevance=" + std::to_string(key.goal_relevance_rank),
          "unsupported_prerequisites=" + std::to_string(key.unsupported_prerequisites),
          "dependency_reduction=" + std::to_string(key.dependency_reduction),
          "proof_obligation_impact=" + std::to_string(key.proof_obligation_impact),
          "trusted_semantic_applicability=" + std::to_string(key.trusted_applicability_rank),
          "estimated_structural_cost=" + std::to_string(key.structural_cost),
          "family=" + std::string(to_string(candidate.family)),
          "canonical_strategy_id=" + candidate.stable_id};
}

}  // namespace

StrategySelectionResult StrategySelector::select(const ResearchState& state,
                                                 const StrategyCandidateSet& candidates,
                                                 const StrategySelectionPolicy& policy) const {
  StrategySelectionResult result;
  result.pre_verification_selection_digest = candidates.candidate_digest;
  if (state.problem.scope.resources.max_strategy_attempts != 0 &&
      state.resources.strategy_attempts >= state.problem.scope.resources.max_strategy_attempts) {
    result.status = StrategySelectionStatus::BudgetEnded;
    result.rationale = "strategy-attempt resource budget is already exhausted";
    result.selection_digest = semantic::deterministic_id("v3.3-selection", result.canonical());
    return result;
  }

  std::vector<StrategyCandidate> admissible = candidates.candidates;
  if (policy.allow_open_selection || policy.allow_unsupported_selection) {
    for (const auto& candidate : candidates.rejected) {
      const bool explicitly_allowed =
          (candidate.precondition == StrategyPreconditionStatus::Open && policy.allow_open_selection) ||
          (candidate.precondition == StrategyPreconditionStatus::Unsupported && policy.allow_unsupported_selection);
      if (explicitly_allowed) admissible.push_back(candidate);
    }
  }
  std::sort(admissible.begin(), admissible.end(), [&](const auto& left, const auto& right) {
    return better(key_for(left), key_for(right));
  });
  result.unavailable = candidates.rejected;

  for (const auto& candidate : candidates.rejected) {
    const auto key = key_for(candidate);
    result.decisions.push_back({candidate.stable_id, key, false, false, signals_for(candidate, key)});
  }
  for (const auto& candidate : admissible) {
    const auto key = key_for(candidate);
    result.decisions.push_back({candidate.stable_id, key, false, false, signals_for(candidate, key)});
  }

  if (admissible.empty()) {
    result.status = StrategySelectionStatus::NoAdmissibleStrategy;
    result.rationale = "no VALID strategy candidate remains after structural precondition filtering";
    result.selection_digest = semantic::deterministic_id("v3.3-selection", result.canonical());
    return result;
  }

  const auto best_key = key_for(admissible.front());
  std::vector<StrategyCandidate> ties;
  for (const auto& candidate : admissible) {
    if (better_without_id(key_for(candidate), best_key)) ties.push_back(candidate);
  }
  const bool multiple = ties.size() > 1;
  if (multiple && policy.retain_tied_alternatives) {
    result.status = StrategySelectionStatus::TiedAlternatives;
    const auto limit = policy.max_alternatives == 0 ? ties.size() : std::min(policy.max_alternatives, ties.size());
    result.selected.assign(ties.begin(), ties.begin() + static_cast<std::ptrdiff_t>(limit));
    for (const auto& candidate : ties) result.tied_strategy_ids.push_back(candidate.stable_id);
  } else {
    result.status = StrategySelectionStatus::Selected;
    result.selected.push_back(admissible.front());
  }

  for (auto& decision : result.decisions) {
    const bool chosen = std::any_of(result.selected.begin(), result.selected.end(),
                                    [&](const auto& candidate) { return candidate.stable_id == decision.candidate_id; });
    decision.selected = chosen;
    decision.tied = multiple && std::find(result.tied_strategy_ids.begin(), result.tied_strategy_ids.end(),
                                          decision.candidate_id) != result.tied_strategy_ids.end();
  }

  const auto& first = result.selected.front();
  result.rationale = "selected " + std::string(to_string(first.family)) +
                     " by lexicographic structural ordering: active-goal relevance, " +
                     "unsupported-prerequisite count, dependency/proof-obligation impact, " +
                     "trusted applicability, bounded cost, canonical ID";
  if (multiple) result.rationale += "; structurally tied alternatives retained";
  result.selection_digest = semantic::deterministic_id("v3.3-selection", result.canonical());
  return result;
}

}  // namespace opforge::research::v3
