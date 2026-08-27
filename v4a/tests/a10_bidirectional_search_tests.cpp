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
  std::cerr << "A10.2 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState state_for(const Equality& target, const ProofContext& context,
                             SearchBudget budget = {32, 0, 32, 0}) {
  BoundedSearchState state;
  state.target = target;
  state.context = context;
  state.regime_id = "regime-A10.2";
  state.evidence_state_digest = "evidence-A10.2-v0";
  state.strategy = strategy_contract(StrategyKind::BidirectionalProof);
  state.budget = budget;
  return state;
}

void test_strategy_is_registered() {
  const auto strategy = strategy_contract(StrategyKind::BidirectionalProof);
  require(strategy.valid(), "bidirectional strategy contract is invalid");
  require(strategy.id == "proof-bidirectional-v1", "bidirectional strategy ID is unstable");
  require(std::string(to_string(StrategyKind::BidirectionalProof)) == "bidirectional-proof",
          "bidirectional strategy serialization is unstable");
}

void test_typed_frontiers_meet_and_replay_certificate() {
  const auto h = Type::space("H-A10.2-chain");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.2", op);
  const auto b = Term::symbol("B-A10.2", op);
  const auto c = Term::symbol("C-A10.2", op);
  ProofContext context;
  context.regime_id = "regime-A10.2";
  context.add_equality({a, b, "A-to-B"});
  context.add_equality({b, c, "B-to-C"});

  const auto state = state_for({a, c, "chain"}, context);
  const auto result = bidirectional_prove(state);
  const auto repeated = bidirectional_prove(state);
  require(result.found(), "typed forward/backward search did not find the chain");
  require(result.meeting.has_value() && result.meeting->valid(),
          "search returned no valid typed frontier meeting");
  require(result.meeting->forward.direction == FrontierDirection::Forward &&
              result.meeting->backward.direction == FrontierDirection::Backward,
          "frontier directions were not preserved");
  require(result.certificate.has_value(), "found search result omitted proof certificate");
  require(replay(*result.certificate, context), "search certificate failed independent replay");
  require(result.usage.steps > 0 && result.usage.frontier_nodes >= 3,
          "search usage did not account for bidirectional expansion");
  require(repeated.found() && repeated.meeting.has_value() &&
              repeated.meeting->canonical() == result.meeting->canonical(),
          "repeated frontier search changed its meeting record");
  require(repeated.certificate->steps.size() == result.certificate->steps.size(),
          "repeated frontier search changed certificate length");
  for (std::size_t index = 0; index < result.certificate->steps.size(); ++index) {
    require(repeated.certificate->steps[index].rule == result.certificate->steps[index].rule &&
                repeated.certificate->steps[index].conclusion.canonical() ==
                    result.certificate->steps[index].conclusion.canonical(),
            "repeated frontier search changed certificate content");
  }
}

void test_wrong_type_fact_is_not_a_frontier_edge() {
  const auto h = Type::space("H-A10.2-typed");
  const auto k = Type::space("K-A10.2-typed");
  const auto h_op = Type::operator_type(h, h, "Q");
  const auto k_op = Type::operator_type(k, k, "Q");
  const auto a = Term::symbol("A-A10.2-typed", h_op);
  const auto b = Term::symbol("B-A10.2-typed", h_op);
  const auto u = Term::symbol("U-A10.2-typed", k_op);
  const auto v = Term::symbol("V-A10.2-typed", k_op);
  ProofContext context;
  context.regime_id = "regime-A10.2";
  context.add_equality({a, b, "valid-edge"});
  context.facts.push_back(Fact::equality_fact({a, u, "ill-typed-edge"}));
  context.facts.push_back(Fact::equality_fact({u, v, "different-domain-edge"}));

  const auto result = bidirectional_prove(
      state_for({a, Term::symbol("C-A10.2-typed", h_op), "missing"}, context));
  require(result.status == BidirectionalStatus::Exhausted && result.exhausted(),
          "unrelated typed component was not reported as exhausted");
  require(!result.certificate.has_value(), "unresolved typed search emitted a certificate");
}

void test_budget_end_is_not_proof() {
  const auto h = Type::space("H-A10.2-budget");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.2-budget", op);
  const auto b = Term::symbol("B-A10.2-budget", op);
  const auto c = Term::symbol("C-A10.2-budget", op);
  ProofContext context;
  context.regime_id = "regime-A10.2";
  context.add_equality({a, b, "A-to-B"});
  context.add_equality({b, c, "B-to-C"});

  const auto result = bidirectional_prove(
      state_for({a, c, "budgeted-chain"}, context, {1, 0, 8, 0}));
  require(result.status == BidirectionalStatus::BudgetEnded,
          "step exhaustion was not reported as budget-ended");
  require(!result.found() && !result.certificate.has_value(),
          "budget-ended search was promoted to proof");
}

void test_wrong_strategy_is_rejected() {
  const auto h = Type::space("H-A10.2-strategy");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.2-strategy", op);
  const auto b = Term::symbol("B-A10.2-strategy", op);
  ProofContext context;
  context.regime_id = "regime-A10.2";
  context.add_equality({a, b, "A-to-B"});
  auto state = state_for({a, b, "wrong-strategy"}, context);
  state.strategy = strategy_contract(StrategyKind::ForwardProof);
  const auto result = bidirectional_prove(state);
  require(result.status == BidirectionalStatus::Invalid,
          "wrong strategy contract was accepted by bidirectional executor");
}

}  // namespace

int main() {
  test_strategy_is_registered();
  test_typed_frontiers_meet_and_replay_certificate();
  test_wrong_type_fact_is_not_a_frontier_edge();
  test_budget_end_is_not_proof();
  test_wrong_strategy_is_rejected();
}
