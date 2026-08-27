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

void test_divisible_power_derivation_and_replay() {
  const auto h = Type::space("H-A7-nilpotence");
  const auto op = Type::operator_type(h, h);
  const auto n = Term::symbol("N-A7-nilpotence", op);
  ProofContext context;
  context.hilbert_space = true;
  context.add_equality({product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}),
                        "N-normal"});
  context.add_equality({power(n, h, 12), Term::zero(op), "N12-zero"});

  const auto value = power(n, h, 3);
  const auto derivation = derive_power_zero(value, context);
  assert(derivation.has_value());
  assert(derivation->base->canonical() == n->canonical());
  assert(derivation->value_exponent == 3);
  assert(derivation->premise_exponent == 12);
  assert(derivation->premise.label == "N12-zero");
  assert(replay(*derivation, context));

  const auto proof = prove({value, Term::zero(op), "N3-zero"}, context);
  assert(proof.proved());
  assert(replay(proof.certificate, context));

  auto tampered = *derivation;
  tampered.premise_exponent = 6;
  assert(!replay(tampered, context));
}

void test_direct_power_and_nondivisible_power_stay_distinct() {
  const auto h = Type::space("H-A7-nilpotence-negative");
  const auto op = Type::operator_type(h, h);
  const auto n = Term::symbol("N-A7-negative", op);
  ProofContext direct;
  direct.hilbert_space = true;
  direct.add_equality({product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}),
                       "N-normal"});
  direct.add_equality({power(n, h, 5), Term::zero(op), "N5-zero"});

  const auto direct_derivation = derive_power_zero(n, direct);
  assert(direct_derivation.has_value());
  assert(direct_derivation->value_exponent == 1);
  assert(direct_derivation->premise_exponent == 5);
  assert(replay(*direct_derivation, direct));
  assert(prove({n, Term::zero(op), "N-zero"}, direct).proved());

  const auto nondivisible = power(n, h, 2);
  assert(!derive_power_zero(nondivisible, direct).has_value());
  assert(!prove({nondivisible, Term::zero(op), "N2-zero-without-divisibility"}, direct).proved());
}

}  // namespace

int main() {
  test_divisible_power_derivation_and_replay();
  test_direct_power_and_nondivisible_power_stay_distinct();
}
