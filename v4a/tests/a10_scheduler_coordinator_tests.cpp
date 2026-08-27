#include "opforge/v4a/research.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;
using namespace opforge::v4a::research;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A10.5 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState state_fixture() {
  const auto h = Type::space("H-A10.5-coordinator");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.5-coordinator", op);
  BoundedSearchState state;
  state.target = {a, a, "coordinator-target"};
  state.context.regime_id = "regime-A10.5-coordinator";
  state.context.refresh_id();
  state.regime_id = state.context.regime_id;
  state.evidence_state_digest = "base-evidence-A10.5";
  state.strategy = strategy_contract(StrategyKind::BidirectionalProof);
  state.budget = {16, 0, 16, 0};
  return state;
}

void test_in_flight_requests_are_coalesced_then_cached() {
  const auto state = state_fixture();
  ResearchSchedulerCoordinator coordinator;
  const auto first = coordinator.admit(state, {{"lemma-A-A10.5", "v0"}});
  require(first.admission == ResearchAdmission::Execute,
          "first coordinator request was not executed");
  const auto duplicate = coordinator.admit(state, {{"lemma-A-A10.5", "v0"}});
  require(duplicate.admission == ResearchAdmission::Coalesced,
          "identical in-flight request was not coalesced");
  require(duplicate.key.canonical() == first.key.canonical(),
          "coalesced request changed its canonical work key");
  require(coordinator.in_flight_count() == 1, "coordinator created duplicate in-flight groups");

  require(coordinator.complete_unresolved(first.key),
          "unresolved coordinator work was not completed");
  require(coordinator.in_flight_count() == 0 && coordinator.cached_count() == 1,
          "completed unresolved work was not moved into the cache");
  const auto repeated = coordinator.admit(state, {{"lemma-A-A10.5", "v0"}});
  require(repeated.admission == ResearchAdmission::Suppressed,
          "completed unresolved work was not suppressed");
}

void test_scheduler_uses_dependency_specific_groups_and_invalidation() {
  const auto state = state_fixture();
  ResearchSchedulerCoordinator coordinator;
  const auto a = coordinator.admit(state, {{"lemma-A-A10.5", "v0"}});
  require(a.execute(), "dependency A was not admitted");
  require(coordinator.complete_unresolved(a.key), "dependency A unresolved completion failed");

  const auto b = coordinator.admit(state, {{"lemma-B-A10.5", "v0"}});
  require(b.execute(), "independent dependency B was incorrectly suppressed");
  require(coordinator.complete_accepted(b.key), "accepted dependency B completion failed");
  require(coordinator.admit(state, {{"lemma-B-A10.5", "v0"}}).admission ==
              ResearchAdmission::Suppressed,
          "accepted work was not suppressed by the integrated coordinator");

  require(coordinator.invalidate_dependency("lemma-A-A10.5", "v1") == 1,
          "coordinator invalidation did not affect exactly dependency A");
  const auto reopened_a = coordinator.admit(state, {{"lemma-A-A10.5", "v0"}});
  require(reopened_a.admission == ResearchAdmission::Execute,
          "invalidated dependency A did not reopen at scheduler boundary");
  require(coordinator.admit(state, {{"lemma-B-A10.5", "v0"}}).admission ==
              ResearchAdmission::Suppressed,
          "unrelated dependency B reopened after A changed");
  require(coordinator.invalidate_dependency("lemma-B-A10.5", "v0") == 0,
          "unchanged dependency B digest invalidated cached work");
}

void test_dependency_order_and_invalid_state_fail_closed() {
  const auto state = state_fixture();
  ResearchSchedulerCoordinator coordinator;
  const auto first = coordinator.admit(
      state, {{"lemma-B-A10.5", "v0"}, {"lemma-A-A10.5", "v0"}});
  const auto duplicate = coordinator.admit(
      state, {{"lemma-A-A10.5", "v0"}, {"lemma-B-A10.5", "v0"}});
  require(first.execute() && duplicate.admission == ResearchAdmission::Coalesced,
          "dependency order did not identify the same in-flight group");
  require(first.key.work.dependency_digest == duplicate.key.work.dependency_digest,
          "scheduler dependency digest was not canonical");

  auto invalid_state = state;
  invalid_state.target.right = Term::scalar("1");
  const auto rejected = coordinator.admit(invalid_state, {{"lemma-A-A10.5", "v0"}});
  require(rejected.admission == ResearchAdmission::Rejected && !rejected.execute(),
          "invalid bounded state was admitted by the coordinator");
  require(!coordinator.complete_unresolved(rejected.key),
          "invalid coordinator key was marked complete");
}

}  // namespace

int main() {
  test_in_flight_requests_are_coalesced_then_cached();
  test_scheduler_uses_dependency_specific_groups_and_invalidation();
  test_dependency_order_and_invalid_state_fail_closed();
}
