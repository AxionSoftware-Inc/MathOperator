#pragma once

#include "opforge/research/v3/conjecture.hpp"
#include "opforge/research/v3/artifact.hpp"
#include "opforge/research/v3/feedback.hpp"
#include "opforge/research/v3/goal.hpp"
#include "opforge/research/v3/lemma.hpp"
#include "opforge/research/v3/problem.hpp"
#include "opforge/research/v3/proof_repair.hpp"
#include "opforge/research/v3/strategy.hpp"
#include "opforge/research/v3/trace.hpp"
#include "opforge/research/v3/transition.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

struct ResearchState {
  StableId stable_id;
  ResearchProblem problem;
  std::vector<GoalRecord> active_goals;
  std::vector<GoalRecord> solved_goals;
  std::vector<GoalRecord> unresolved_goals;
  std::vector<Conjecture> generated_conjectures;
  std::vector<DerivedLemma> accepted_derived_lemmas;
  std::vector<Conjecture> rejected_conjectures;
  std::vector<semantic::Judgment> falsified_claims;
  std::vector<StrategyAttempt> attempted_strategies;
  FailureMemory failure_memory;
  std::vector<semantic::ProofObligation> open_proof_obligations;
  std::vector<VerificationFeedback> evidence;
  std::vector<ProofRepairAction> pending_repairs;
  std::vector<ProofRepairAction> repair_history;
  RepairResourceUsage repair_resources;
  std::vector<ProofPlanRecord> proof_plans;
  std::vector<semantic::Judgment> forbidden_assumptions;
  std::vector<StableId> trusted_knowledge_references;
  std::vector<StableId> invalidated_dependencies;
  // Empty V3.5 repositories are omitted from the legacy canonical projection
  // so V3.1-V3.4 state identities remain compatible.
  LemmaRepository lemma_repository;
  std::vector<TransitionRecord> transition_log;
  ResearchTrace provenance_graph;
  ResourceUsage resources;
  ResearchTermination termination{ResearchTermination::Active};

  void refresh_id();
  std::string canonical() const;
  std::string serialize() const { return canonical(); }
  StableId replay_identity() const;
  StableId strategy_context_id() const;
  bool exact_strategy_attempt_blocked(const StableId& strategy_id,
                                      const std::vector<StableId>& assumptions,
                                      const std::string& scope_id) const;
};

}  // namespace opforge::research::v3
