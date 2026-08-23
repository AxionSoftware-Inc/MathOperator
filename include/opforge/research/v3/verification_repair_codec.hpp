#pragma once

#include "opforge/research/v3/verification_repair_episode.hpp"

#include <optional>
#include <string>

namespace opforge::research::v3 {

// V3.7 checkpoint extension. It stores canonical semantic snapshots only;
// evaluator state and executable callbacks are not part of the wire format.
struct VerificationRepairCheckpoint {
  StableId checkpoint_id;
  ResearchProblem problem;
  ResearchState state;
  ResearchFrontier frontier;
  ResearchAgenda agenda;
  ResearchSchedulingPolicy scheduling_policy;
  ProofRepairPolicy repair_policy;
  std::vector<VerificationFeedback> feedback_events;
  std::size_t scheduler_iteration{0};

  void refresh_id();
  std::string canonical() const;
};

struct VerificationRepairCheckpointSnapshot {
  std::string problem_canonical;
  std::string state_canonical;
  std::string frontier_canonical;
  std::string agenda_canonical;
  std::string scheduling_policy_canonical;
  std::string repair_policy_canonical;
  std::string feedback_canonical;
  std::size_t scheduler_iteration{0};
  StableId integrity_digest;

  std::string canonical() const;
};

struct VerificationRepairCheckpointDeserializationResult {
  bool success{false};
  std::string error;
  std::optional<VerificationRepairCheckpointSnapshot> snapshot;
};

class VerificationRepairCheckpointCodec {
public:
  static std::string serialize(const VerificationRepairCheckpoint& checkpoint);
  static VerificationRepairCheckpointDeserializationResult deserialize(const std::string& payload);
  static bool semantically_equivalent(const VerificationRepairCheckpointSnapshot& left,
                                      const VerificationRepairCheckpointSnapshot& right);
};

}  // namespace opforge::research::v3
