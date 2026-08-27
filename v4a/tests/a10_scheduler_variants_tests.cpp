#include "opforge/v4a/research.hpp"

#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::research;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A10.7 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState state_fixture(StrategyKind strategy = StrategyKind::ForwardProof) {
  const auto h = Type::space("H-A10.7-scheduler-variants");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.7-scheduler-variants", op);
  BoundedSearchState state;
  state.target = {a, a, "scheduler-variants-target"};
  state.context.regime_id = "regime-A10.7-scheduler-variants";
  state.context.refresh_id();
  state.regime_id = state.context.regime_id;
  state.evidence_state_digest = "evidence-A10.7-v1";
  state.strategy = strategy_contract(strategy);
  state.budget = {16, 0, 16, 0};
  return state;
}

void test_identical_unresolved_state_is_coalesced_then_suppressed() {
  const auto state = state_fixture();
  ResearchSchedulerCoordinator coordinator;
  const auto first = coordinator.admit(state);
  const auto duplicate = coordinator.admit(state);
  require(first.admission == ResearchAdmission::Execute,
          "first repeated-state request was not executed");
  require(duplicate.admission == ResearchAdmission::Coalesced,
          "identical in-flight state was not coalesced");
  require(coordinator.complete_unresolved(first.key),
          "repeated-state unresolved completion failed");
  require(coordinator.admit(state).admission == ResearchAdmission::Suppressed,
          "identical completed unresolved state was not suppressed");
}

void test_changed_evidence_state_reopens_independent_work() {
  const auto state = state_fixture();
  auto changed = state;
  changed.evidence_state_digest = "evidence-A10.7-v2";

  ResearchSchedulerCoordinator coordinator;
  const auto first = coordinator.admit(state);
  const auto reopened = coordinator.admit(changed);
  require(first.execute(), "base evidence state was not executed");
  require(reopened.execute(), "changed evidence state was incorrectly suppressed");
  require(first.key.work.evidence_state_digest !=
              reopened.key.work.evidence_state_digest,
          "changed evidence did not change the scheduler work identity");
  require(first.key.canonical() != reopened.key.canonical(),
          "changed evidence did not create a distinct dependency-aware key");
  require(coordinator.in_flight_count() == 2,
          "changed evidence was incorrectly merged into the old in-flight group");
  require(coordinator.complete_unresolved(first.key),
          "base evidence unresolved completion failed");
  require(coordinator.complete_unresolved(reopened.key),
          "changed evidence unresolved completion failed");
  require(coordinator.admit(state).admission == ResearchAdmission::Suppressed,
          "base evidence state was not suppressed after completion");
  require(coordinator.admit(changed).admission == ResearchAdmission::Suppressed,
          "changed evidence state was not suppressed after completion");
}

void test_alternative_strategy_is_a_distinct_research_route() {
  const auto forward = state_fixture(StrategyKind::ForwardProof);
  auto backward = forward;
  backward.strategy = strategy_contract(StrategyKind::BackwardProof);

  ResearchSchedulerCoordinator coordinator;
  const auto forward_request = coordinator.admit(forward);
  const auto backward_request = coordinator.admit(backward);
  require(forward_request.execute(), "forward strategy was not executed");
  require(backward_request.execute(), "alternative strategy was incorrectly suppressed");
  require(forward_request.key.work.strategy_id != backward_request.key.work.strategy_id,
          "alternative strategies share one scheduler identity");
  require(forward_request.key.canonical() != backward_request.key.canonical(),
          "alternative strategies share one dependency-aware key");
  require(coordinator.complete_unresolved(forward_request.key),
          "forward strategy unresolved completion failed");
  require(coordinator.complete_unresolved(backward_request.key),
          "backward strategy unresolved completion failed");
  require(coordinator.admit(backward).admission == ResearchAdmission::Suppressed,
          "completed alternative strategy was not suppressed independently");
}

}  // namespace

int main() {
  test_identical_unresolved_state_is_coalesced_then_suppressed();
  test_changed_evidence_state_reopens_independent_work();
  test_alternative_strategy_is_a_distinct_research_route();
}
