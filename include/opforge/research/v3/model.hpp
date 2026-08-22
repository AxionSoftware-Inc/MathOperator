#pragma once

#include "opforge/semantic/core.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::research::v3 {

using StableId = std::string;

struct ResourceBudget {
  std::size_t max_transitions{0};
  std::size_t max_generated_states{0};
  std::size_t max_active_goals{0};
  std::size_t max_proof_obligations{0};
  std::size_t max_verification_requests{0};
  std::size_t max_strategy_attempts{0};
  std::size_t max_structural_budget{0};
  std::size_t max_verification_budget{0};
  std::size_t max_runtime_ms{0};

  std::string canonical() const;
};

struct ResourceUsage {
  std::size_t transitions{0};
  std::size_t generated_states{0};
  std::size_t active_goals{0};
  std::size_t proof_obligations{0};
  std::size_t verification_requests{0};
  std::size_t strategy_attempts{0};
  std::size_t consumed_structural_budget{0};
  std::size_t consumed_verification_budget{0};
  std::size_t runtime_ms{0};

  std::string canonical() const;
};

struct ResearchMetadata {
  std::string problem_id;
  std::string provenance;
  std::string theory_version;
  std::vector<std::string> allowed_constructor_families;
  std::vector<std::string> bounds;
  ResourceBudget resources;

  std::string canonical() const;
};

enum class ResearchQuestionKind {
  TargetJudgment,
  Existence,
  Equivalence,
  Implication,
  Construction,
  Obstruction,
  Classification,
  OpenEnded
};

const char* to_string(ResearchQuestionKind value);

enum class ResearchTermination {
  Active,
  Proved,
  Falsified,
  SearchExhaustedRelative,
  ResourceBudgetEnded,
  UnsupportedLanguage,
  UnresolvedOpen,
  InvalidProblem
};

const char* to_string(ResearchTermination value);

enum class FailureReason {
  TypeMismatch,
  MissingPremise,
  UnsupportedLanguage,
  UnsupportedConstructor,
  Contradiction,
  SearchSpaceExhaustedRelative,
  ResourceBudgetEnded,
  ProofObligationUnsupported,
  FormalProofRejected,
  CounterexampleFound,
  NoProgress,
  DuplicateState,
  InvalidStrategyPrecondition
};

const char* to_string(FailureReason value);

}  // namespace opforge::research::v3
