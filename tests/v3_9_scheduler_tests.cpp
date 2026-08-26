#include "opforge/v3_9/scheduler.hpp"

#include <cassert>

using namespace opforge::v3_9::scheduler;

namespace {

WorkIdentity work(std::string evidence = "e0", std::string strategy = "proof") {
  return {"target-1", "context-1", "regime-1", std::move(strategy), std::move(evidence)};
}

void test_identical_unresolved_work_is_suppressed() {
  EvidenceSensitiveScheduler scheduler;
  const auto first = scheduler.admit(work());
  assert(first.admission == Admission::Execute);
  scheduler.record_unresolved(work());
  const auto repeated = scheduler.admit(work());
  assert(repeated.admission == Admission::Suppressed);
  assert(scheduler.unresolved_count() == 1);
}

void test_changed_evidence_or_strategy_reopens_work() {
  EvidenceSensitiveScheduler scheduler;
  scheduler.record_unresolved(work());
  assert(scheduler.admit(work("e1")).admission == Admission::Execute);
  assert(scheduler.admit(work("e1")).admission == Admission::Execute);
  scheduler.record_unresolved(work("e1"));
  assert(scheduler.admit(work("e1")).admission == Admission::Suppressed);
  assert(scheduler.admit(work("e0", "model")).admission == Admission::Execute);
  scheduler.clear(work("e1"));
  assert(scheduler.admit(work("e1")).admission == Admission::Execute);
}

}  // namespace

int main() {
  test_identical_unresolved_work_is_suppressed();
  test_changed_evidence_or_strategy_reopens_work();
}

