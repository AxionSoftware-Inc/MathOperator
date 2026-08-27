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

TermPtr power(const TermPtr& value, const Type& space, int exponent) {
  if (exponent == 0) return Term::identity(space);
  TermPtr result = value;
  for (int index = 1; index < exponent; ++index) result = Term::compose(result, value);
  return result;
}

TermPtr polynomial(const TermPtr& value, const Type& space) {
  const auto identity = Term::identity(space);
  return Term::add(
      Term::add(power(value, space, 8), Term::scale(Term::scalar("-4"), power(value, space, 6))),
      Term::add(Term::scale(Term::scalar("3"), power(value, space, 4)),
                Term::add(Term::scale(Term::scalar("-2"), power(value, space, 2)),
                          Term::scale(Term::scalar("5"), identity))));
}

void test_nested_grouping_and_similarity_chain() {
  const auto h = Type::space("H-A7-similarity");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-similarity", op);
  const auto b = Term::symbol("B-A7-similarity", op);
  const auto c = Term::symbol("C-A7-similarity", op);
  const auto s = Term::symbol("S-A7-similarity", op);
  const auto r = Term::symbol("R-A7-similarity", op);
  const auto identity = Term::identity(h);

  // Identities and parentheses are deliberately inserted into both
  // conjugations. The normalized factor boundary must still be recognized.
  const auto b_conjugate = product({s, identity, a, Term::inverse(s), identity});
  const auto c_conjugate = product({r, identity, b, Term::inverse(r), identity});
  ProofContext context;
  context.add_invertible(s, "S-invertible");
  context.add_invertible(r, "R-invertible");
  context.add_equality({b, b_conjugate, "first-conjugation"});
  context.add_equality({c, c_conjugate, "second-conjugation"});
  context.add_equality({polynomial(a, h), Term::zero(op), "degree-eight-polynomial"});

  const auto target = Equality{polynomial(c, h), Term::zero(op), "transported-chain"};
  const auto result = prove(target, context);
  assert(result.proved());
  assert(replay(result.certificate, context));
}

}  // namespace

int main() {
  test_nested_grouping_and_similarity_chain();
}
