#pragma once

#include <cstddef>
#include <set>
#include <string>

namespace opforge::v4a::scheduler {

struct WorkIdentity {
  std::string target_digest;
  std::string context_digest;
  std::string regime_digest;
  std::string strategy_id;
  std::string evidence_state_digest;
  std::string dependency_digest;

  std::string canonical() const;
};

enum class Admission { Execute, Suppressed };

struct ScheduleDecision {
  Admission admission{Admission::Execute};
  std::string key;
  std::string reason;

  bool execute() const { return admission == Admission::Execute; }
};

class EvidenceSensitiveScheduler {
 public:
  ScheduleDecision admit(const WorkIdentity& identity) const;
  void record_unresolved(const WorkIdentity& identity);
  void clear(const WorkIdentity& identity);
  std::size_t unresolved_count() const { return unresolved_keys_.size(); }

 private:
  std::set<std::string> unresolved_keys_;
};

const char* to_string(Admission admission);

}  // namespace opforge::v4a::scheduler
