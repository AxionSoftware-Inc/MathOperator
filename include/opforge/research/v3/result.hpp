#pragma once

#include "opforge/research/v3/state.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class LifecycleTermination {
  Proved,
  Falsified,
  OpenUnresolved,
  Unsupported,
  InvalidProblem,
  ExhaustedRelativeScope,
  ResourceBudgetEnded
};

const char* to_string(LifecycleTermination value);

struct ResultBundle {
  StableId problem_identity;
  StableId final_state_identity;
  LifecycleTermination termination{LifecycleTermination::OpenUnresolved};
  std::vector<GoalRecord> solved_goals;
  std::vector<GoalRecord> unresolved_goals;
  std::vector<DerivedLemma> accepted_lemmas;
  std::vector<Conjecture> conjectures;
  std::vector<FailureRecord> failures;
  std::vector<semantic::ProofObligation> open_proof_obligations;
  std::vector<StableId> verification_evidence_references;
  StableId provenance_trace_digest;
  ResourceUsage resources;
  StableId replay_digest;

  static ResultBundle from_state(const ResearchState& state);
  std::string canonical() const;
  std::string serialize() const { return canonical(); }
};

}  // namespace opforge::research::v3
