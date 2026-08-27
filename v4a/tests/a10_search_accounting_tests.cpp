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
  std::cerr << "A10.6 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState state_for(const Equality& target, const ProofContext& context,
                             SearchBudget budget) {
  BoundedSearchState state;
  state.target = target;
  state.context = context;
  state.regime_id = context.regime_id;
  state.evidence_state_digest = "evidence-A10.6-v0";
  state.strategy = strategy_contract(StrategyKind::BidirectionalProof);
  state.budget = budget;
  return state;
}

void test_exhaustion_is_distinct_from_budget_end() {
  const auto h = Type::space("H-A10.6-exhausted");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.6-exhausted", op);
  const auto b = Term::symbol("B-A10.6-exhausted", op);
  const auto c = Term::symbol("C-A10.6-exhausted", op);
  ProofContext context;
  context.regime_id = "regime-A10.6-exhausted";
  context.add_equality({a, b, "A-to-B"});

  const auto result = bidirectional_prove(
      state_for({a, c, "no-route"}, context, {32, 0, 32, 0}));
  require(result.exhausted() && !result.budget_ended(),
          "finite frontier exhaustion was conflated with budget exhaustion");
  require(!result.found() && !result.certificate.has_value(),
          "exhausted search emitted a proof certificate");
  require(result.accounting_valid(), "exhausted search usage violated its budget");
  require(result.remaining_steps() > 0 && result.remaining_frontier_nodes() > 0,
          "exhausted search lost remaining-resource accounting");
  require(std::string(to_string(result.status)) == "exhausted",
          "exhausted status serialization is unstable");
}

void test_budget_ended_is_distinct_and_bounded() {
  const auto h = Type::space("H-A10.6-budget");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.6-budget", op);
  const auto b = Term::symbol("B-A10.6-budget", op);
  const auto c = Term::symbol("C-A10.6-budget", op);
  ProofContext context;
  context.regime_id = "regime-A10.6-budget";
  context.add_equality({a, b, "A-to-B"});
  context.add_equality({b, c, "B-to-C"});

  const auto result = bidirectional_prove(
      state_for({a, c, "budgeted"}, context, {1, 0, 8, 0}));
  require(result.budget_ended() && !result.exhausted(),
          "step budget exhaustion was not reported distinctly");
  require(result.accounting_valid() && result.remaining_steps() == 0,
          "budget-ended result did not account for consumed steps");
  require(!result.found(), "budget-ended result was promoted to proof");
  require(std::string(to_string(result.status)) == "budget-ended",
          "budget-ended status serialization is unstable");
}

void test_unknown_state_cannot_be_treated_as_proof() {
  BidirectionalSearchResult result;
  result.status = BidirectionalStatus::Unknown;
  result.budget = {8, 0, 8, 0};
  result.usage = {2, 0, 3, 0};
  result.reason = "proof kernel did not replay a candidate meeting";
  require(result.unknown() && !result.found() && result.accounting_valid(),
          "unknown research state lost its non-proof boundary");
  require(std::string(to_string(result.status)) == "unknown",
          "unknown status serialization is unstable");
}

void test_invalid_state_is_not_accounted_as_a_search_result() {
  const auto h = Type::space("H-A10.6-invalid");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.6-invalid", op);
  const auto scalar = Term::scalar("1");
  ProofContext context;
  context.regime_id = "regime-A10.6-invalid";
  const auto result = bidirectional_prove(
      state_for({a, scalar, "ill-typed"}, context, {8, 0, 8, 0}));
  require(result.status == BidirectionalStatus::Invalid && !result.accounting_valid(),
          "invalid search input was reported as a bounded outcome");
}

}  // namespace

int main() {
  test_exhaustion_is_distinct_from_budget_end();
  test_budget_ended_is_distinct_and_bounded();
  test_unknown_state_cannot_be_treated_as_proof();
  test_invalid_state_is_not_accounted_as_a_search_result();
}
