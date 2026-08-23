#include "opforge/research/v3/research_control_codec.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

std::string field(const std::string& name, const std::string& value) {
  return std::to_string(name.size()) + ":" + name + std::to_string(value.size()) + ":" + value;
}

bool read_length(const std::string& payload, std::size_t* cursor, std::string* value) {
  const auto delimiter = payload.find(':', *cursor);
  if (delimiter == std::string::npos) return false;
  std::size_t length = 0;
  try {
    length = std::stoull(payload.substr(*cursor, delimiter - *cursor));
  } catch (...) {
    return false;
  }
  *cursor = delimiter + 1;
  if (*cursor + length > payload.size()) return false;
  *value = payload.substr(*cursor, length);
  *cursor += length;
  return true;
}

}  // namespace

std::string ResearchEpisodeContractSnapshot::canonical() const {
  return list("research_episode_contract_snapshot", {problem_payload, problem_canonical,
                                                        initial_state_canonical, policy_canonical,
                                                        frontier_canonical, checkpoints_canonical}, false);
}

std::string ResearchEpisodeContractCodec::serialize(
    const ResearchProblem& problem, const ResearchState& initial_state,
    const ResearchControlPolicy& policy, const ResearchFrontier& frontier,
    const std::vector<ResearchCheckpoint>& checkpoints) {
  std::vector<std::string> checkpoint_values;
  checkpoint_values.reserve(checkpoints.size());
  for (const auto& checkpoint : checkpoints) checkpoint_values.push_back(checkpoint.canonical());
  return "opforge-v3.4-contract|" +
         field("problem_payload", ResearchProblemCodec::serialize(problem)) +
         field("problem_canonical", problem.canonical()) +
         field("initial_state", initial_state.canonical()) +
         field("control_policy", policy.canonical()) +
         field("frontier", frontier.canonical()) +
         field("checkpoints", list("checkpoints", std::move(checkpoint_values), false));
}

ResearchEpisodeContractDeserializationResult ResearchEpisodeContractCodec::deserialize(
    const std::string& payload) {
  ResearchEpisodeContractDeserializationResult result;
  const std::string prefix = "opforge-v3.4-contract|";
  if (payload.rfind(prefix, 0) != 0) {
    result.error = "invalid V3.4 contract prefix";
    return result;
  }
  std::size_t cursor = prefix.size();
  ResearchEpisodeContractSnapshot snapshot;
  for (std::size_t index = 0; index < 6; ++index) {
    std::string name;
    std::string value;
    if (!read_length(payload, &cursor, &name) || !read_length(payload, &cursor, &value)) {
      result.error = "truncated V3.4 contract field";
      return result;
    }
    if (name == "problem_payload") snapshot.problem_payload = std::move(value);
    else if (name == "problem_canonical") snapshot.problem_canonical = std::move(value);
    else if (name == "initial_state") snapshot.initial_state_canonical = std::move(value);
    else if (name == "control_policy") snapshot.policy_canonical = std::move(value);
    else if (name == "frontier") snapshot.frontier_canonical = std::move(value);
    else if (name == "checkpoints") snapshot.checkpoints_canonical = std::move(value);
    else {
      result.error = "unknown V3.4 contract field: " + name;
      return result;
    }
  }
  if (cursor != payload.size() || snapshot.problem_payload.empty() || snapshot.initial_state_canonical.empty() ||
      snapshot.policy_canonical.empty() || snapshot.frontier_canonical.empty() ||
      snapshot.checkpoints_canonical.empty()) {
    result.error = "incomplete V3.4 contract snapshot";
    return result;
  }
  result.success = true;
  result.snapshot = std::move(snapshot);
  return result;
}

bool ResearchEpisodeContractCodec::semantically_equivalent(
    const ResearchEpisodeContractSnapshot& left,
    const ResearchEpisodeContractSnapshot& right) {
  return left.canonical() == right.canonical();
}

}  // namespace opforge::research::v3
