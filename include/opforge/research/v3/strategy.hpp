#pragma once

#include "opforge/research/v3/failure.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class StrategyFamily {
  DirectSynthesis,
  DecomposeTarget,
  BackwardReduction,
  AuxiliaryLemma,
  ContradictionAttempt,
  Specialization,
  Generalization,
  InvariantSearch,
  EquivalentReformulation,
  ConstructCounterexample,
  IntroduceIntermediateObject
};

enum class StrategyTermination {
  NotTerminated,
  Completed,
  Failed,
  Abandoned,
  BudgetEnded,
  SearchExhaustedRelative
};

const char* to_string(StrategyFamily value);
const char* to_string(StrategyTermination value);

struct Strategy {
  StableId stable_id;
  StrategyFamily family{StrategyFamily::DirectSynthesis};
  std::vector<StableId> prerequisites;
  std::string intended_effect;
  std::vector<std::string> generated_subgoal_kinds;
  ResourceBudget resource_budget;

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

struct StrategyAttempt {
  StableId stable_id;
  StableId strategy_id;
  StableId state_id;
  std::vector<StableId> consumed_facts;
  std::vector<StableId> generated_subgoals;
  std::vector<StableId> output_artifacts;
  StrategyTermination termination{StrategyTermination::NotTerminated};
  std::optional<FailureReason> failure_reason;
  std::string replay_information;
  ResourceUsage resources;

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
