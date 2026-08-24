#pragma once

#include "opforge/research/v3/artifact.hpp"
#include "opforge/research/v3/feedback.hpp"
#include "opforge/research/v3/failure.hpp"
#include "opforge/research/v3/goal.hpp"
#include "opforge/research/v3/lemma.hpp"
#include "opforge/research/v3/proof_repair.hpp"
#include "opforge/research/v3/strategy.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class TransitionKind {
  AddSubgoal,
  RecordGoalDependency,
  RecordStructuralSolution,
  RecordOpenObligation,
  AttachProofPlan,
  RecordVerificationFeedback,
  RecordFailure,
  RecordStrategyAttempt,
  AcceptVerifiedLemma,
  InvalidateDependency,
  RecordLemmaCandidate,
  PromoteLemma,
  RecordLemmaReuse,
  RecordRepairAction,
  ConsumeResources
};

enum class TransitionStatus {
  Applied,
  InvalidPrerequisite,
  EpistemicViolation,
  ResourceBudgetEnded,
  ReplayIntegrityFailure
};

const char* to_string(TransitionKind value);
const char* to_string(TransitionStatus value);

// A typed command makes replay execute the same production transitions rather
// than replaying a precomputed snapshot. The canonical form is deterministic.
struct TransitionCommand {
  TransitionKind kind{TransitionKind::AddSubgoal};
  StableId target_id;
  std::optional<GoalRecord> goal;
  std::optional<semantic::ProofObligation> obligation;
  std::optional<ProofPlanRecord> proof_plan;
  std::optional<VerificationFeedback> feedback;
  std::optional<FailureRecord> failure;
  std::optional<StrategyAttempt> strategy_attempt;
  std::optional<DerivedLemma> lemma;
  std::optional<LemmaRecord> lemma_record;
  std::optional<LemmaPromotionEvidence> promotion_evidence;
  std::optional<LemmaConsumerReference> lemma_consumer;
  std::optional<ProofRepairAction> repair_action;
  std::vector<StableId> dependencies;
  ResourceUsage resources;

  std::string canonical() const;
};

struct TransitionRecord {
  std::size_t sequence{0};
  StableId before_state_id;
  StableId after_state_id;
  TransitionCommand command;

  std::string canonical() const;
  std::string audit_canonical() const;
};

}  // namespace opforge::research::v3
