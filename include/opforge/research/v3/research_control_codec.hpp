#pragma once

#include "opforge/research/v3/research_frontier.hpp"
#include "opforge/research/v3/serialization.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

// This contract snapshot deliberately preserves canonical production
// projections rather than inventing a second mathematical parser for
// ResearchState. ResearchProblem is decoded through the existing production
// codec; state/frontier/checkpoint projections are replay-checked canonicals.
struct ResearchEpisodeContractSnapshot {
  std::string problem_payload;
  std::string problem_canonical;
  std::string initial_state_canonical;
  std::string policy_canonical;
  std::string frontier_canonical;
  std::string checkpoints_canonical;

  std::string canonical() const;
};

struct ResearchEpisodeContractDeserializationResult {
  bool success{false};
  std::string error;
  std::optional<ResearchEpisodeContractSnapshot> snapshot;
};

class ResearchEpisodeContractCodec {
public:
  static std::string serialize(const ResearchProblem& problem,
                               const ResearchState& initial_state,
                               const ResearchControlPolicy& policy,
                               const ResearchFrontier& frontier,
                               const std::vector<ResearchCheckpoint>& checkpoints);
  static ResearchEpisodeContractDeserializationResult deserialize(const std::string& payload);
  static bool semantically_equivalent(const ResearchEpisodeContractSnapshot& left,
                                      const ResearchEpisodeContractSnapshot& right);
};

}  // namespace opforge::research::v3
