#pragma once

#include "opforge/research/v3/scheduling_episode.hpp"

#include <optional>
#include <string>

namespace opforge::research::v3 {

struct ScheduledCheckpoint {
  StableId checkpoint_id;
  ResearchProblem problem;
  ResearchState state;
  ResearchFrontier frontier;
  ResearchAgenda agenda;
  LemmaRepository lemma_repository;
  FailureMemory failure_memory;
  SchedulingResourceUsage resources;
  std::size_t scheduler_iteration{0};
  ResearchControlPolicy control_policy;
  ResearchSchedulingPolicy scheduling_policy;

  void refresh_id();
  std::string canonical() const;
};

struct ScheduledCheckpointSnapshot {
  std::string problem_canonical;
  std::string state_canonical;
  std::string frontier_canonical;
  std::string agenda_canonical;
  std::string lemma_repository_canonical;
  std::string failure_memory_canonical;
  std::string resources_canonical;
  std::string control_policy_canonical;
  std::string scheduling_policy_canonical;
  std::size_t scheduler_iteration{0};
  StableId integrity_digest;

  std::string canonical() const;
};

struct ScheduledCheckpointDeserializationResult {
  bool success{false};
  std::string error;
  std::optional<ScheduledCheckpointSnapshot> snapshot;
};

class ScheduledCheckpointCodec {
public:
  static std::string serialize(const ScheduledCheckpoint& checkpoint);
  static ScheduledCheckpointDeserializationResult deserialize(const std::string& payload);
  static bool semantically_equivalent(const ScheduledCheckpointSnapshot& left,
                                      const ScheduledCheckpointSnapshot& right);
};

}  // namespace opforge::research::v3
