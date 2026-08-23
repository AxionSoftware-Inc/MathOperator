#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <cstddef>
#include <sstream>
#include <string_view>
#include <utility>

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

struct SnapshotFields {
  std::string problem;
  std::string state;
  std::string frontier;
  std::string agenda;
  std::string repository;
  std::string failure_memory;
  std::string resources;
  std::string control_policy;
  std::string scheduling_policy;
  std::size_t iteration{0};
};

std::string snapshot_payload(const SnapshotFields& fields) {
  return list("scheduled_checkpoint_payload", {
      fields.problem, fields.state, fields.frontier, fields.agenda, fields.repository,
      fields.failure_memory, fields.resources, fields.control_policy,
      fields.scheduling_policy, std::to_string(fields.iteration)}, false);
}

bool read_length(std::string_view payload, std::size_t* cursor, std::string* value) {
  const auto delimiter = payload.find(':', *cursor);
  if (delimiter == std::string_view::npos) return false;
  std::size_t length = 0;
  try {
    length = static_cast<std::size_t>(std::stoull(std::string(payload.substr(*cursor, delimiter - *cursor))));
  } catch (...) {
    return false;
  }
  *cursor = delimiter + 1;
  if (length > payload.size() - *cursor) return false;
  *value = std::string(payload.substr(*cursor, length));
  *cursor += length;
  return true;
}

}  // namespace

void ScheduledCheckpoint::refresh_id() {
  checkpoint_id = semantic::deterministic_id("v3.6-scheduled-checkpoint", canonical());
}

std::string ScheduledCheckpoint::canonical() const {
  return list("scheduled_checkpoint", {
      problem.canonical(), state.canonical(), frontier.canonical(), agenda.canonical(),
      lemma_repository.canonical(), failure_memory.canonical(), resources.canonical(),
      std::to_string(scheduler_iteration), control_policy.canonical(), scheduling_policy.canonical()}, false);
}

std::string ScheduledCheckpointSnapshot::canonical() const {
  return snapshot_payload({problem_canonical, state_canonical, frontier_canonical, agenda_canonical,
                            lemma_repository_canonical, failure_memory_canonical, resources_canonical,
                            control_policy_canonical, scheduling_policy_canonical, scheduler_iteration});
}

std::string ScheduledCheckpointCodec::serialize(const ScheduledCheckpoint& checkpoint) {
  SnapshotFields fields{checkpoint.problem.canonical(), checkpoint.state.canonical(), checkpoint.frontier.canonical(),
                        checkpoint.agenda.canonical(), checkpoint.lemma_repository.canonical(),
                        checkpoint.failure_memory.canonical(), checkpoint.resources.canonical(),
                        checkpoint.control_policy.canonical(), checkpoint.scheduling_policy.canonical(),
                        checkpoint.scheduler_iteration};
  const auto digest = semantic::deterministic_id("v3.6-checkpoint-integrity", snapshot_payload(fields));
  return "opforge-v3.6-checkpoint|" +
         field("problem", fields.problem) + field("state", fields.state) +
         field("frontier", fields.frontier) + field("agenda", fields.agenda) +
         field("repository", fields.repository) + field("failure_memory", fields.failure_memory) +
         field("resources", fields.resources) + field("control_policy", fields.control_policy) +
         field("scheduling_policy", fields.scheduling_policy) +
         field("iteration", std::to_string(fields.iteration)) + field("integrity", digest);
}

ScheduledCheckpointDeserializationResult ScheduledCheckpointCodec::deserialize(const std::string& payload) {
  ScheduledCheckpointDeserializationResult result;
  constexpr std::string_view prefix = "opforge-v3.6-checkpoint|";
  if (payload.rfind(prefix, 0) != 0) {
    result.error = "invalid V3.6 checkpoint prefix";
    return result;
  }
  std::size_t cursor = prefix.size();
  SnapshotFields fields;
  std::string supplied_digest;
  for (std::size_t index = 0; index < 11; ++index) {
    std::string name;
    std::string value;
    if (!read_length(payload, &cursor, &name) || !read_length(payload, &cursor, &value)) {
      result.error = "truncated V3.6 checkpoint field";
      return result;
    }
    if (name == "problem") fields.problem = std::move(value);
    else if (name == "state") fields.state = std::move(value);
    else if (name == "frontier") fields.frontier = std::move(value);
    else if (name == "agenda") fields.agenda = std::move(value);
    else if (name == "repository") fields.repository = std::move(value);
    else if (name == "failure_memory") fields.failure_memory = std::move(value);
    else if (name == "resources") fields.resources = std::move(value);
    else if (name == "control_policy") fields.control_policy = std::move(value);
    else if (name == "scheduling_policy") fields.scheduling_policy = std::move(value);
    else if (name == "iteration") {
      try { fields.iteration = static_cast<std::size_t>(std::stoull(value)); }
      catch (...) { result.error = "invalid V3.6 checkpoint iteration"; return result; }
    } else if (name == "integrity") supplied_digest = std::move(value);
    else {
      result.error = "unknown V3.6 checkpoint field: " + name;
      return result;
    }
  }
  if (cursor != payload.size() || fields.problem.empty() || fields.state.empty() || fields.frontier.empty() ||
      fields.agenda.empty() || fields.control_policy.empty() || fields.scheduling_policy.empty() || supplied_digest.empty()) {
    result.error = "incomplete V3.6 checkpoint";
    return result;
  }
  const auto expected = semantic::deterministic_id("v3.6-checkpoint-integrity", snapshot_payload(fields));
  if (expected != supplied_digest) {
    result.error = "V3.6 checkpoint integrity digest mismatch";
    return result;
  }
  ScheduledCheckpointSnapshot snapshot;
  snapshot.problem_canonical = std::move(fields.problem);
  snapshot.state_canonical = std::move(fields.state);
  snapshot.frontier_canonical = std::move(fields.frontier);
  snapshot.agenda_canonical = std::move(fields.agenda);
  snapshot.lemma_repository_canonical = std::move(fields.repository);
  snapshot.failure_memory_canonical = std::move(fields.failure_memory);
  snapshot.resources_canonical = std::move(fields.resources);
  snapshot.control_policy_canonical = std::move(fields.control_policy);
  snapshot.scheduling_policy_canonical = std::move(fields.scheduling_policy);
  snapshot.scheduler_iteration = fields.iteration;
  snapshot.integrity_digest = std::move(supplied_digest);
  result.success = true;
  result.snapshot = std::move(snapshot);
  return result;
}

bool ScheduledCheckpointCodec::semantically_equivalent(const ScheduledCheckpointSnapshot& left,
                                                       const ScheduledCheckpointSnapshot& right) {
  return left.canonical() == right.canonical();
}

}  // namespace opforge::research::v3
