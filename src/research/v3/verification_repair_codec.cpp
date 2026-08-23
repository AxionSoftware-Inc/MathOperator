#include "opforge/research/v3/verification_repair_codec.hpp"

#include <algorithm>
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

std::string feedback_canonical(const std::vector<VerificationFeedback>& feedback) {
  std::vector<std::string> values;
  values.reserve(feedback.size());
  for (const auto& item : feedback) values.push_back(item.canonical());
  return list("feedback", std::move(values));
}

std::string field(const std::string& name, const std::string& value) {
  return std::to_string(name.size()) + ":" + name + std::to_string(value.size()) + ":" + value;
}

struct Fields {
  std::string problem;
  std::string state;
  std::string frontier;
  std::string agenda;
  std::string scheduling_policy;
  std::string repair_policy;
  std::string feedback;
  std::size_t iteration{0};
};

std::string payload(const Fields& fields) {
  return list("v3.7_checkpoint_payload", {
      fields.problem, fields.state, fields.frontier, fields.agenda,
      fields.scheduling_policy, fields.repair_policy, fields.feedback,
      std::to_string(fields.iteration)}, false);
}

bool read_length(std::string_view input, std::size_t* cursor, std::string* value) {
  const auto delimiter = input.find(':', *cursor);
  if (delimiter == std::string_view::npos) return false;
  std::size_t length = 0;
  try {
    length = static_cast<std::size_t>(std::stoull(std::string(input.substr(*cursor, delimiter - *cursor))));
  } catch (...) {
    return false;
  }
  *cursor = delimiter + 1;
  if (length > input.size() - *cursor) return false;
  *value = std::string(input.substr(*cursor, length));
  *cursor += length;
  return true;
}

}  // namespace

void VerificationRepairCheckpoint::refresh_id() {
  checkpoint_id = semantic::deterministic_id("v3.7-verification-repair-checkpoint", canonical());
}

std::string VerificationRepairCheckpoint::canonical() const {
  return list("v3.7_checkpoint", {problem.canonical(), state.canonical(), frontier.canonical(), agenda.canonical(),
                                    scheduling_policy.canonical(), repair_policy.canonical(),
                                    feedback_canonical(feedback_events), std::to_string(scheduler_iteration)}, false);
}

std::string VerificationRepairCheckpointSnapshot::canonical() const {
  return payload({problem_canonical, state_canonical, frontier_canonical, agenda_canonical,
                  scheduling_policy_canonical, repair_policy_canonical, feedback_canonical,
                  scheduler_iteration});
}

std::string VerificationRepairCheckpointCodec::serialize(const VerificationRepairCheckpoint& checkpoint) {
  Fields fields{checkpoint.problem.canonical(), checkpoint.state.canonical(), checkpoint.frontier.canonical(),
                checkpoint.agenda.canonical(), checkpoint.scheduling_policy.canonical(),
                checkpoint.repair_policy.canonical(), feedback_canonical(checkpoint.feedback_events),
                checkpoint.scheduler_iteration};
  const auto digest = semantic::deterministic_id("v3.7-checkpoint-integrity", payload(fields));
  return "opforge-v3.7-checkpoint|" + field("problem", fields.problem) + field("state", fields.state) +
         field("frontier", fields.frontier) + field("agenda", fields.agenda) +
         field("scheduling_policy", fields.scheduling_policy) + field("repair_policy", fields.repair_policy) +
         field("feedback", fields.feedback) + field("iteration", std::to_string(fields.iteration)) +
         field("integrity", digest);
}

VerificationRepairCheckpointDeserializationResult VerificationRepairCheckpointCodec::deserialize(
    const std::string& serialized) {
  VerificationRepairCheckpointDeserializationResult result;
  constexpr std::string_view prefix = "opforge-v3.7-checkpoint|";
  if (serialized.rfind(prefix, 0) != 0) {
    result.error = "invalid V3.7 checkpoint prefix";
    return result;
  }
  Fields fields;
  std::string supplied_digest;
  std::size_t cursor = prefix.size();
  for (std::size_t index = 0; index < 9; ++index) {
    std::string name;
    std::string value;
    if (!read_length(serialized, &cursor, &name) || !read_length(serialized, &cursor, &value)) {
      result.error = "truncated V3.7 checkpoint field";
      return result;
    }
    if (name == "problem") fields.problem = std::move(value);
    else if (name == "state") fields.state = std::move(value);
    else if (name == "frontier") fields.frontier = std::move(value);
    else if (name == "agenda") fields.agenda = std::move(value);
    else if (name == "scheduling_policy") fields.scheduling_policy = std::move(value);
    else if (name == "repair_policy") fields.repair_policy = std::move(value);
    else if (name == "feedback") fields.feedback = std::move(value);
    else if (name == "iteration") {
      try { fields.iteration = static_cast<std::size_t>(std::stoull(value)); }
      catch (...) { result.error = "invalid V3.7 checkpoint iteration"; return result; }
    } else if (name == "integrity") supplied_digest = std::move(value);
    else {
      result.error = "unknown V3.7 checkpoint field: " + name;
      return result;
    }
  }
  if (cursor != serialized.size() || fields.problem.empty() || fields.state.empty() || fields.frontier.empty() ||
      fields.agenda.empty() || fields.scheduling_policy.empty() || fields.repair_policy.empty() ||
      fields.feedback.empty() || supplied_digest.empty()) {
    result.error = "incomplete V3.7 checkpoint";
    return result;
  }
  const auto expected = semantic::deterministic_id("v3.7-checkpoint-integrity", payload(fields));
  if (expected != supplied_digest) {
    result.error = "V3.7 checkpoint integrity digest mismatch";
    return result;
  }
  VerificationRepairCheckpointSnapshot snapshot;
  snapshot.problem_canonical = std::move(fields.problem);
  snapshot.state_canonical = std::move(fields.state);
  snapshot.frontier_canonical = std::move(fields.frontier);
  snapshot.agenda_canonical = std::move(fields.agenda);
  snapshot.scheduling_policy_canonical = std::move(fields.scheduling_policy);
  snapshot.repair_policy_canonical = std::move(fields.repair_policy);
  snapshot.feedback_canonical = std::move(fields.feedback);
  snapshot.scheduler_iteration = fields.iteration;
  snapshot.integrity_digest = std::move(supplied_digest);
  result.success = true;
  result.snapshot = std::move(snapshot);
  return result;
}

bool VerificationRepairCheckpointCodec::semantically_equivalent(
    const VerificationRepairCheckpointSnapshot& left,
    const VerificationRepairCheckpointSnapshot& right) {
  return left.canonical() == right.canonical();
}

}  // namespace opforge::research::v3
