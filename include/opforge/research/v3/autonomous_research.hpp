#pragma once

#include "opforge/research/v3/goal_bootstrap.hpp"
#include "opforge/research/v3/scheduling_codec.hpp"
#include "opforge/research/v3/verification_repair_episode.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class AutonomousResearchTermination {
  TargetProved,
  TargetFalsified,
  Open,
  ResourceBudgetEnded,
  UnsupportedLanguage,
  InvalidProblem
};

enum class AutonomousStallReason {
  None,
  NoSupportedStrategy,
  BlockedDependency,
  UnsupportedLanguage,
  ResourceLimit,
  NoNewCanonicalWork,
  WaitingForVerification,
  WaitingForRepair
};

const char* to_string(AutonomousResearchTermination value);
const char* to_string(AutonomousStallReason value);

struct AutonomousResearchPolicy {
  ResearchControlPolicy control;
  ResearchSchedulingPolicy scheduling;
  ProofRepairPolicy repair;
  bool enable_repair_handoff{true};
  std::size_t max_orchestration_phases{3};
  std::string scope_id{"v3.8c-s-autonomous-research-bootstrap-v1"};

  bool valid(std::string* reason = nullptr) const;
  std::string canonical() const;
};

struct AutonomousTraceEvent {
  std::size_t iteration{0};
  std::string event_kind;
  StableId problem_id;
  StableId state_id;
  StableId goal_id;
  StableId agenda_item_id;
  StableId strategy_id;
  std::vector<StableId> intermediate_ids;
  std::vector<StableId> obligation_ids;
  std::vector<StableId> lemma_ids;
  std::vector<StableId> repair_ids;
  std::string detail;

  std::string canonical() const;
};

struct AutonomousResearchResult {
  StableId problem_id;
  StableId initial_state_id;
  StableId root_goal_id;
  GoalBootstrapResult bootstrap;
  std::vector<ScheduledResearchEpisodeResult> scheduled_phases;
  std::optional<VerificationRepairEpisodeResult> repair_phase;
  ResearchState final_state;
  ResearchFrontier final_frontier;
  ResearchAgenda final_agenda;
  AutonomousResearchTermination termination{AutonomousResearchTermination::Open};
  AutonomousStallReason stall_reason{AutonomousStallReason::None};
  std::string termination_reason;
  std::vector<AutonomousTraceEvent> trace;
  ScheduledCheckpoint checkpoint;
  std::size_t orchestration_phases{0};
  std::size_t strategy_executions{0};
  std::size_t verification_requests{0};
  std::size_t lemma_promotions{0};
  std::size_t lemma_reuse_events{0};
  std::size_t backtracks{0};
  std::size_t repairs{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::string result_digest;

  void refresh_digest();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
