#include "opforge/v4a/scheduler.hpp"

namespace opforge::v4a::scheduler {

std::string WorkIdentity::canonical() const {
  auto result = "work(target=" + target_digest + ",context=" + context_digest +
         ",regime=" + regime_digest + ",strategy=" + strategy_id +
         ",evidence=" + evidence_state_digest;
  if (!dependency_digest.empty()) result += ",dependency=" + dependency_digest;
  return result + ")";
}

ScheduleDecision EvidenceSensitiveScheduler::admit(const WorkIdentity& identity) const {
  const auto key = identity.canonical();
  if (unresolved_keys_.count(key) != 0)
    return {Admission::Suppressed, key,
            "identical unresolved work has no changed evidence state"};
  return {Admission::Execute, key, "work identity is new or evidence state changed"};
}

void EvidenceSensitiveScheduler::record_unresolved(const WorkIdentity& identity) {
  unresolved_keys_.insert(identity.canonical());
}

void EvidenceSensitiveScheduler::clear(const WorkIdentity& identity) {
  unresolved_keys_.erase(identity.canonical());
}

const char* to_string(Admission admission) {
  switch (admission) {
    case Admission::Execute: return "execute";
    case Admission::Suppressed: return "suppressed";
  }
  return "unknown";
}

}  // namespace opforge::v4a::scheduler
