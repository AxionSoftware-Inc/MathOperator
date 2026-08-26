#include "opforge/v4a/normalization.hpp"

#include <cassert>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::normalization;

namespace {

void expect_same(const TermPtr& actual, const TermPtr& expected) {
  assert(actual);
  assert(expected);
  assert(actual->canonical() == expected->canonical());
}

void test_typed_distributive_normalization() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  const auto c = Term::symbol("C", operator_type);
  const auto source = Term::compose(Term::add(a, b), c);
  const auto expected = Term::add(Term::compose(a, c), Term::compose(b, c));

  const auto result = normalize(source);
  assert(result.valid());
  expect_same(result.term, expected);
  assert(result.changed());
  assert(replay(source, result));
}

void test_neutral_elements_and_adjoint_reversal() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto identity = Term::identity(h);
  const auto source = Term::compose(identity, Term::add(a, Term::zero(operator_type)));
  const auto result = normalize(source);
  assert(result.valid());
  expect_same(result.term, a);

  const auto b = Term::symbol("B", operator_type);
  const auto adjoint_source = Term::adjoint(Term::compose(a, b));
  const auto adjoint_result = normalize(adjoint_source);
  expect_same(adjoint_result.term, Term::compose(Term::adjoint(b), Term::adjoint(a)));
}

void test_commutator_expansion_and_disabled_law() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  const auto commutator_result = normalize(Term::commutator(a, b));
  const auto expected = Term::add(Term::compose(a, b),
                                  Term::scale(Term::scalar("-1"), Term::compose(b, a)));
  expect_same(commutator_result.term, expected);

  auto disabled = NormalizationTheory::operator_algebra();
  disabled.addition_commutative = false;
  const auto source = Term::add(a, b);
  const auto disabled_result = normalize(source, disabled);
  expect_same(disabled_result.term, source);
  assert(!disabled_result.changed());
}

}  // namespace

int main() {
  test_typed_distributive_normalization();
  test_neutral_elements_and_adjoint_reversal();
  test_commutator_expansion_and_disabled_law();
}
