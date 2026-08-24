#pragma once

#include "opforge/research/v3/scheduler.hpp"
#include "opforge/research/v3/strategy_planner.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class GoalBootstrapClass {
  ImmediatelyVerificationReady,
  StructuralResearchRequired,
  DecompositionRequired,
  LemmaDependencyWorkRequired,
  Unsupported,
  Invalid,
  BlockedByExplicitDependency
};

const char* to_string(GoalBootstrapClass value);

struct GoalBootstrapDecision {
  StableId goal_id;
  GoalBootstrapClass classification{GoalBootstrapClass::Invalid};
  std::vector<StableId> dependency_ids;
  std::vector<StableId> candidate_ids;
  std::vector<StableId> obligation_ids;
  std::string reason;

  std::string canonical() const;
};

struct GoalBootstrapResult {
  ResearchState state;
  ResearchFrontier frontier;
  ResearchAgenda agenda;
  std::vector<GoalBootstrapDecision> decisions;
  std::size_t obligations_created{0};
  std::size_t frontier_entries_created{0};
  std::string bootstrap_digest;

  void refresh_digest();
  std::string canonical() const;
};

class GoalAgendaBootstrapper {
public:
  GoalBootstrapResult materialize(const ResearchState& initialized_state,
                                  const ResearchControlPolicy& control_policy = {},
                                  const ResearchSchedulingPolicy& scheduling_policy = {}) const;
};

}  // namespace opforge::research::v3
