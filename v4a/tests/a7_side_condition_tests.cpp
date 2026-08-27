#include "opforge/v4a/proof.hpp"

#include <cassert>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;

namespace {

TermPtr product(const TermPtr& left, const TermPtr& right) {
  return Term::compose(left, right);
}

void test_side_condition_states_are_explicit() {
  ProofContext missing;
  const auto missing_check = check_side_condition(
      missing, SideCondition::finite_dimensional());
  assert(missing_check.state == SideConditionState::Missing);

  missing.add_finite_dimensional("finite-premise");
  const auto satisfied = check_side_condition(
      missing, SideCondition::finite_dimensional());
  assert(satisfied.satisfied());
  assert(satisfied.reason.find("explicit") != std::string::npos);

  ProofContext incompatible;
  incompatible.add_side_condition(
      SideCondition::hilbert_space(SideConditionState::Incompatible, "non-Hilbert-control"));
  const auto incompatible_check = check_side_condition(
      incompatible, SideCondition::hilbert_space());
  assert(incompatible_check.state == SideConditionState::Incompatible);
}

void test_explicit_regime_and_invertibility_drive_proof() {
  const auto h = Type::space("H-A7-side-condition");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-side-condition", op);
  const auto b = Term::symbol("B-A7-side-condition", op);
  const auto identity = Term::identity(h);

  ProofContext finite;
  finite.add_finite_dimensional("finite-regime");
  finite.add_equality({product(a, b), identity, "one-sided-inverse"});
  const auto reverse = Equality{product(b, a), identity, "reverse-inverse"};
  const auto reverse_result = prove(reverse, finite);
  assert(reverse_result.proved());
  assert(replay(reverse_result.certificate, finite));

  ProofContext invertible;
  invertible.add_side_condition(SideCondition::invertible(a, SideConditionState::Satisfied,
                                                          "typed-invertibility"));
  const auto invertibility = prove_goal(Goal::invertible_goal(a), invertible);
  assert(invertibility.proved());
  assert(replay(invertibility.certificate, invertible));

  ProofContext absent;
  const auto unresolved = prove_goal(Goal::invertible_goal(a), absent);
  assert(!unresolved.proved());
  assert(check_side_condition(absent, SideCondition::invertible(a)).state ==
         SideConditionState::Missing);
}

}  // namespace

int main() {
  test_side_condition_states_are_explicit();
  test_explicit_regime_and_invertibility_drive_proof();
}
