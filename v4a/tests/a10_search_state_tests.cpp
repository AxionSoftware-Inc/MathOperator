#include "opforge/v4a/research.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;
using namespace opforge::v4a::research;
using namespace opforge::v4a::scheduler;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A10.1 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState state_fixture() {
  const auto h = Type::space("H-A10.1");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.1", op);
  BoundedSearchState state;
  state.target = {Term::compose(a, a), Term::zero(op), "target"};
  state.context.regime_id = "regime-A10.1";
  state.context.refresh_id();
  state.regime_id = "regime-A10.1";
  state.evidence_state_digest = "evidence-A10.1-v0";
  state.strategy = strategy_contract(StrategyKind::ExactFiniteModel);
  state.budget = {64, 128, 32, 8};
  state.usage = {2, 4, 3, 1};
  return state;
}

void test_strategy_contracts_are_explicit_and_deterministic() {
  const auto forward = strategy_contract(StrategyKind::ForwardProof);
  const auto backward = strategy_contract(StrategyKind::BackwardProof);
  const auto finite = strategy_contract(StrategyKind::ExactFiniteModel);
  const auto infinite = strategy_contract(StrategyKind::ExactInfiniteModel);
  require(forward.valid() && backward.valid() && finite.valid() && infinite.valid(),
          "built-in strategy contracts are invalid");
  require(forward.emits_proof && !forward.emits_counterexample,
          "forward proof contract lost its output boundary");
  require(finite.emits_counterexample && finite.requires_model_budget,
          "finite model contract lost its model-budget boundary");
  require(forward.canonical() == strategy_contract(StrategyKind::ForwardProof).canonical(),
          "strategy contract canonical form is not deterministic");
  require(std::string(to_string(StrategyKind::ExactFiniteModel)) == "exact-finite-model",
          "strategy kind serialization is unstable");
}

void test_state_validates_target_evidence_and_bounds() {
  auto state = state_fixture();
  std::string reason;
  require(state.valid(&reason) && reason.empty(), "valid bounded search state was rejected");
  require(state.canonical().find("evidence-A10.1-v0") != std::string::npos,
          "state canonical form omitted evidence state");
  require(state.canonical().find("models=128") != std::string::npos,
          "state canonical form omitted model budget");

  auto missing_evidence = state;
  missing_evidence.evidence_state_digest.clear();
  require(!missing_evidence.valid(), "missing evidence digest was accepted");
  auto mismatched_regime = state;
  mismatched_regime.regime_id = "different-regime-A10.1";
  require(!mismatched_regime.valid(), "context/state regime mismatch was accepted");
  auto over_budget = state;
  over_budget.usage.models = over_budget.budget.max_models + 1;
  require(!over_budget.valid(), "over-budget search usage was accepted");
  auto zero_model_budget = state;
  zero_model_budget.budget.max_models = 0;
  require(!zero_model_budget.valid(), "finite model strategy accepted zero model budget");
  auto forged_strategy = state;
  forged_strategy.strategy.id = "proof-forward-v1";
  forged_strategy.strategy.emits_proof = true;
  forged_strategy.strategy.emits_counterexample = false;
  require(!forged_strategy.valid(), "forged strategy contract was accepted");
}

void test_work_identity_carries_research_state_dimensions() {
  auto state = state_fixture();
  const auto identity = state.work_identity();
  require(identity.target_digest == state.target.canonical(),
          "work identity lost target digest");
  require(identity.context_digest == state.context.canonical(),
          "work identity lost canonical context");
  require(identity.strategy_id == state.strategy.canonical(),
          "work identity lost strategy contract");
  EvidenceSensitiveScheduler scheduler;
  scheduler.record_unresolved(identity);
  require(scheduler.admit(identity).admission == Admission::Suppressed,
          "identical research state was not suppressible");
  auto changed = state;
  changed.evidence_state_digest = "evidence-A10.1-v1";
  require(scheduler.admit(changed.work_identity()).admission == Admission::Execute,
          "changed evidence did not reopen research state");
}

}  // namespace

int main() {
  test_strategy_contracts_are_explicit_and_deterministic();
  test_state_validates_target_evidence_and_bounds();
  test_work_identity_carries_research_state_dimensions();
}
