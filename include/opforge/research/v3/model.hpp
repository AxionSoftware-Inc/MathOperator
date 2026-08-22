#pragma once

#include "opforge/semantic/core.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::research::v3 {

using StableId = std::string;

struct ResourceBudget {
  std::size_t max_strategy_steps{0};
  std::size_t max_conjectures{0};
  std::size_t max_proof_obligations{0};
  std::size_t max_runtime_ms{0};

  std::string canonical() const;
};

struct ResourceUsage {
  std::size_t strategy_steps{0};
  std::size_t conjectures{0};
  std::size_t proof_obligations{0};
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
  UnresolvedOpen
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
