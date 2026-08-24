#pragma once

#include "opforge/research/v3/result.hpp"
#include "opforge/research/v3/validation.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

struct InitializationResult {
  ValidationResult validation;
  ResearchState state;

  bool initialized() const { return validation.status == ValidationStatus::Valid; }
};

struct TransitionResult {
  TransitionStatus status{TransitionStatus::InvalidPrerequisite};
  std::string reason;
  ResearchState state;

  bool applied() const { return status == TransitionStatus::Applied; }
};

struct ReplayResult {
  bool success{false};
  std::string reason;
  ResearchState state;
  StableId replay_digest;
};

class ResearchLifecycle {
public:
  static InitializationResult initialize(const ResearchProblem& problem);

  static TransitionResult add_subgoal(const ResearchState& state, GoalRecord goal);
  static TransitionResult record_goal_dependency(const ResearchState& state,
                                                 const StableId& goal_id,
                                                 StableId dependency_id);
  static TransitionResult record_structural_solution(const ResearchState& state,
                                                      const StableId& goal_id,
                                                      std::vector<StableId> evidence_refs);
  static TransitionResult record_open_obligation(const ResearchState& state,
                                                 const StableId& goal_id,
                                                 semantic::ProofObligation obligation);
  static TransitionResult attach_proof_plan(const ResearchState& state,
                                            const StableId& goal_id,
                                            ProofPlanRecord proof_plan);
  static TransitionResult record_verification_feedback(const ResearchState& state,
                                                       const StableId& goal_id,
                                                       VerificationFeedback feedback);
  static TransitionResult record_failure(const ResearchState& state, FailureRecord failure);
  static TransitionResult record_strategy_attempt(const ResearchState& state, StrategyAttempt attempt);
  static TransitionResult accept_verified_lemma(const ResearchState& state, DerivedLemma lemma);
  static TransitionResult record_lemma_candidate(const ResearchState& state, LemmaRecord lemma);
  static TransitionResult promote_lemma(const ResearchState& state, const StableId& lemma_id,
                                        LemmaPromotionEvidence evidence);
  static TransitionResult record_lemma_reuse(const ResearchState& state, const StableId& lemma_id,
                                             LemmaConsumerReference consumer);
  // Materialize a parent proof obligation only after its declared child
  // closure is ready.  The resulting state still requires ordinary
  // verification; this helper never marks the parent proved.
  static TransitionResult materialize_ready_parent_obligation(
      const ResearchState& state, const StableId& parent_goal_id);
  static TransitionResult record_repair_action(const ResearchState& state, ProofRepairAction action);
  static TransitionResult invalidate_dependency(const ResearchState& state, const StableId& dependency_id);
  static TransitionResult consume_resources(const ResearchState& state, ResourceUsage usage);

  static ReplayResult replay(const ResearchProblem& problem,
                             const std::vector<TransitionRecord>& ordered_log);
  static ResultBundle result(const ResearchState& state) { return ResultBundle::from_state(state); }
};

}  // namespace opforge::research::v3
