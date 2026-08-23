#pragma once

#include "opforge/research/v3/generation.hpp"
#include "opforge/research/v3/strategy.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class StrategyPreconditionStatus { Valid, Open, Unsupported, Invalid };
enum class StrategySelectionStatus { Selected, TiedAlternatives, NoAdmissibleStrategy, BudgetEnded };

const char* to_string(StrategyPreconditionStatus value);
const char* to_string(StrategySelectionStatus value);

struct StrategyPolicy {
  std::vector<StrategyFamily> allowed_families;
  std::size_t max_candidates{32};
  std::size_t max_structural_cost{64};
  std::size_t max_subgoals_per_candidate{8};
  std::size_t max_strategy_attempts{32};
  std::string scope_id{"v3.3-strategy-enumeration"};
  std::uint64_t deterministic_seed{0};

  bool allows(StrategyFamily family) const;
  std::string canonical() const;
};

struct StrategySelectionPolicy {
  std::size_t max_alternatives{2};
  bool retain_tied_alternatives{true};
  bool allow_open_selection{false};
  bool allow_unsupported_selection{false};
  std::string policy_id{"v3.3-lexicographic-structural-selection-v1"};

  std::string canonical() const;
};

struct StrategyExecutionPolicy {
  std::size_t max_subgoals{8};
  std::size_t max_generated_conjectures{8};
  std::size_t max_proof_obligations{16};
  std::size_t max_structural_steps{32};
  bool allow_safe_verification_requests{true};
  std::string scope_id{"v3.3-bounded-execution"};
  std::uint64_t deterministic_seed{0};

  std::string canonical() const;
};

struct StrategyCandidate {
  StableId stable_id;
  StrategyFamily family{StrategyFamily::DirectSynthesis};
  StrategyPreconditionStatus precondition{StrategyPreconditionStatus::Invalid};
  std::vector<StableId> required_fact_ids;
  std::vector<std::string> required_constructors;
  std::vector<StableId> applicable_goal_ids;
  std::string expected_structural_effect;
  std::vector<semantic::Judgment> generated_subgoal_shapes;
  std::size_t estimated_structural_cost{0};
  std::size_t proof_obligation_impact{0};
  std::size_t dependency_reduction{0};
  std::size_t unresolved_goal_coverage{0};
  std::size_t unsupported_prerequisites{0};
  bool affects_active_goal{false};
  bool trusted_semantic_applicability{false};
  bool constructor_applicable{false};
  bool failure_memory_blocked{false};
  std::vector<std::string> open_or_unsupported_prerequisites;
  std::vector<StableId> assumptions;
  semantic::Provenance provenance;
  ResourceUsage resource_estimate;

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

struct StrategyCandidateSet {
  std::vector<StrategyCandidate> candidates;
  std::vector<StrategyCandidate> rejected;
  std::size_t branches_avoided{0};
  std::size_t raw_structural_work{0};
  std::string scope_id;
  std::string candidate_digest;

  std::string canonical() const;
};

struct StrategyDecisionKey {
  int precondition_rank{3};
  int goal_relevance_rank{0};
  std::size_t unsupported_prerequisites{0};
  std::size_t dependency_reduction{0};
  std::size_t proof_obligation_impact{0};
  int trusted_applicability_rank{0};
  std::size_t structural_cost{0};
  StableId canonical_strategy_id;

  std::string canonical() const;
};

struct StrategyDecisionRecord {
  StableId candidate_id;
  StrategyDecisionKey key;
  bool selected{false};
  bool tied{false};
  std::vector<std::string> signals;

  std::string canonical() const;
};

struct StrategySelectionResult {
  StrategySelectionStatus status{StrategySelectionStatus::NoAdmissibleStrategy};
  std::vector<StrategyCandidate> selected;
  std::vector<StableId> tied_strategy_ids;
  std::vector<StrategyDecisionRecord> decisions;
  std::vector<StrategyCandidate> unavailable;
  std::string rationale;
  std::string selection_digest;
  std::string pre_verification_selection_digest;

  std::string canonical() const;
};

struct StrategyConstructionArtifact {
  StableId stable_id;
  StrategyFamily family{StrategyFamily::DirectSynthesis};
  std::string kind;
  std::vector<std::string> canonical_components;
  semantic::Provenance provenance;

  void refresh_id();
  std::string canonical() const;
};

struct StrategyExecutionResult {
  StableId before_state_id;
  StableId strategy_candidate_id;
  std::vector<StableId> selected_goal_ids;
  std::vector<StableId> consumed_trusted_facts;
  std::vector<GoalRecord> generated_subgoals;
  std::vector<semantic::Judgment> conjecture_requests;
  std::vector<Conjecture> generated_conjectures;
  std::vector<StrategyConstructionArtifact> construction_artifacts;
  std::vector<semantic::ProofObligation> proof_obligations;
  std::vector<FailureRecord> failures;
  std::vector<semantic::ProofObligation> safe_verification_requests;
  ResourceUsage resources;
  ResearchState after_state;
  StrategyTermination termination{StrategyTermination::NotTerminated};
  ResearchTrace provenance;
  std::string strategy_selection_digest_before_verification;
  bool verification_was_invoked{false};
  std::string execution_digest;

  std::string canonical() const;
};

struct StrategyMetrics {
  std::size_t capability_cases{0};
  std::size_t strategy_candidates_enumerated{0};
  std::size_t admissible_candidates{0};
  std::size_t invalid_candidates{0};
  std::size_t open_candidates{0};
  std::size_t unsupported_candidates{0};
  std::size_t selected_strategies{0};
  std::size_t tied_alternatives{0};
  std::size_t executed_steps{0};
  std::size_t generated_subgoals{0};
  std::size_t generated_conjectures{0};
  std::size_t proof_obligations{0};
  std::size_t failures{0};
  std::size_t exact_repeat_attempts_avoided{0};
  std::size_t policy_ablation_outcomes{0};
  std::size_t raw_structural_work{0};
  std::size_t branches_avoided{0};
  std::size_t budget_ended{0};
  std::size_t relative_exhaustion{0};
  std::size_t false_trusted_promotions{0};
  std::size_t negative_control_violations{0};

  std::string canonical() const;
};

}  // namespace opforge::research::v3
