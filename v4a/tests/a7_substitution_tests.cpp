#include "opforge/v4a/proof.hpp"

#include <cassert>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;

namespace {

TermPtr product(std::initializer_list<TermPtr> factors) {
  assert(factors.size() > 0);
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(result, *iterator);
  return result;
}

void test_recursive_substitution_across_all_operator_constructors() {
  const auto h = Type::space("H-A7");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7", op);
  const auto b = Term::symbol("B-A7", op);
  const auto c = Term::symbol("C-A7", op);
  const auto identity = Term::identity(h);
  const auto zero = Term::zero(op);
  const auto scalar = Term::scalar("2");

  const auto source = Term::commutator(
      Term::adjoint(product({Term::add(a, zero), c})),
      Term::inverse(Term::add(identity, Term::scale(scalar, a))));
  const auto expected = Term::commutator(
      Term::adjoint(product({Term::add(b, zero), c})),
      Term::inverse(Term::add(identity, Term::scale(scalar, b))));

  const auto result = substitute(source, a, b);
  assert(result.status == SubstitutionStatus::Applied);
  assert(result.result);
  assert(result.result->canonical() == expected->canonical());
  assert(replay(result));
}

void test_scalar_and_leaf_substitution() {
  const auto h = Type::space("H-A7-leaf");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-leaf", op);
  const auto two = Term::scalar("2");
  const auto three = Term::scalar("3");
  const auto source = Term::scale(two, a);
  const auto result = substitute(source, two, three);
  assert(result.status == SubstitutionStatus::Applied);
  assert(result.result->canonical() == Term::scale(three, a)->canonical());
  assert(replay(result));

  const auto unchanged = substitute(source, Term::symbol("missing", op), a);
  assert(unchanged.status == SubstitutionStatus::Unchanged);
  assert(unchanged.result->canonical() == source->canonical());
  assert(replay(unchanged));
}

void test_substitution_rejects_type_change() {
  const auto h = Type::space("H-A7-negative");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-negative", op);
  const auto source = Term::adjoint(a);
  const auto rejected = substitute(source, a, Term::scalar("1"));
  assert(rejected.status == SubstitutionStatus::Rejected);
  assert(!rejected.result);
  assert(!replay(rejected));
}

}  // namespace

int main() {
  test_recursive_substitution_across_all_operator_constructors();
  test_scalar_and_leaf_substitution();
  test_substitution_rejects_type_change();
}
