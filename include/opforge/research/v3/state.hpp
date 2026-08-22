#pragma once

#include "opforge/research/v3/conjecture.hpp"
#include "opforge/research/v3/feedback.hpp"
#include "opforge/research/v3/problem.hpp"
#include "opforge/research/v3/strategy.hpp"
#include "opforge/research/v3/trace.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

struct ResearchState {
  StableId stable_id;
  ResearchProblem problem;
  std::vector<semantic::Judgment> active_goals;
  std::vector<semantic::Judgment> solved_goals;
  std::vector<semantic::Judgment> unresolved_goals;
  std::vector<Conjecture> generated_conjectures;
  std::vector<semantic::Judgment> accepted_derived_lemmas;
  std::vector<Conjecture> rejected_conjectures;
  std::vector<semantic::Judgment> falsified_claims;
  std::vector<StrategyAttempt> attempted_strategies;
  FailureMemory failure_memory;
  std::vector<semantic::ProofObligation> open_proof_obligations;
  std::vector<VerificationFeedback> evidence;
  ResearchTrace provenance_graph;
  ResourceUsage resources;
  ResearchTermination termination{ResearchTermination::Active};

  void refresh_id();
  std::string canonical() const;
  std::string serialize() const { return canonical(); }
  StableId replay_identity() const;
  bool exact_strategy_attempt_blocked(const StableId& strategy_id,
                                      const std::vector<StableId>& assumptions,
                                      const std::string& scope_id) const;
};

}  // namespace opforge::research::v3
