#include "opforge/v4a/proof.hpp"

#include <cassert>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;

namespace {

TermPtr product(std::initializer_list<TermPtr> factors) {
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

TermPtr subtract(const TermPtr& left, const TermPtr& right) {
  return Term::add(left, Term::scale(Term::scalar("-1"), right));
}

void expect_proved(const Equality& target, const ProofContext& context) {
  const auto result = prove(target, context);
  if (!result.proved()) {
    std::cerr << "proof failure: " << result.reason << " target=" << target.canonical() << "\n";
    const auto left = opforge::v4a::normalization::normalize(target.left);
    const auto right = opforge::v4a::normalization::normalize(target.right);
    std::cerr << "normalized left=" << (left.term ? left.term->canonical() : left.reason)
              << "\nnormalized right=" << (right.term ? right.term->canonical() : right.reason) << "\n";
  }
  assert(result.status == ProofStatus::Proved);
  assert(replay(result.certificate, context));
}

void test_commutation_and_idempotent_rewrite() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto c = Term::symbol("C", type);
  ProofContext context;
  context.add_equality({product({a, b}), product({b, a}), "AB-BA"});
  context.add_equality({product({a, c}), product({c, a}), "AC-CA"});
  expect_proved({product({a, product({b, c})}), product({product({b, c}), a}), "target"}, context);

  const auto p = Term::symbol("P", type);
  const auto q = Term::symbol("Q", type);
  const auto pq = product({p, q});
  const auto r = subtract(Term::add(p, q), pq);
  ProofContext idempotent;
  idempotent.add_equality({power(p, h, 2), p, "P2-P"});
  idempotent.add_equality({power(q, h, 2), q, "Q2-Q"});
  idempotent.add_equality({pq, product({q, p}), "PQ-QP"});
  expect_proved({power(r, h, 2), r, "R2-R"}, idempotent);
}

void test_linear_relation_rewrite() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto c = Term::symbol("C", type);
  ProofContext context;
  context.add_equality({subtract(product({a, b}), product({b, a})), c, "commutator-is-C"});
  context.add_equality({product({a, c}), product({c, a}), "AC-CA"});
  const auto b_squared = power(b, h, 2);
  expect_proved({subtract(product({a, b_squared}), product({b_squared, a})),
                 Term::add(product({c, b}), product({b, c})), "target"}, context);
}

void test_inverse_witness_and_adjoint_law() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto n = Term::symbol("N", type);
  const auto identity = Term::identity(h);
  const auto one_minus_n = subtract(identity, n);
  const auto candidate = Term::add(Term::add(identity, n), power(n, h, 2));
  ProofContext nilpotent;
  nilpotent.add_equality({power(n, h, 3), Term::zero(type), "N3-zero"});
  expect_proved({Term::inverse(one_minus_n), candidate, "geometric-inverse"}, nilpotent);

  const auto a = Term::symbol("A", type);
  ProofContext invertible;
  invertible.add_invertible(a, "A-invertible");
  expect_proved({Term::adjoint(Term::inverse(a)), Term::inverse(Term::adjoint(a)),
                 "adjoint-inverse"}, invertible);
}

void test_self_adjoint_commuting_product() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A3", type);
  const auto b = Term::symbol("B3", type);
  const auto product_ab = product({a, b});
  ProofContext context;
  context.add_equality({Term::adjoint(a), a, "self-adjoint-left"});
  context.add_equality({Term::adjoint(b), b, "self-adjoint-right"});
  context.add_equality({product({a, b}), product({b, a}), "commutation"});
  assert(prove({Term::adjoint(a), a, "self-adjoint-premise"}, context).proved());
  expect_proved({Term::adjoint(product_ab), product_ab, "self-adjoint-product"}, context);

  ProofContext non_commuting;
  non_commuting.add_equality({Term::adjoint(a), a, "self-adjoint-left"});
  non_commuting.add_equality({Term::adjoint(b), b, "self-adjoint-right"});
  assert(!prove({Term::adjoint(product_ab), product_ab, "missing-commutation"}, non_commuting).proved());
}

void test_generic_invertibility_and_finite_dimension_laws() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A4", type);
  const auto b = Term::symbol("B4", type);
  const auto identity = Term::identity(h);

  ProofContext invertible_idempotent;
  invertible_idempotent.add_equality({product({a, a}), a, "idempotent"});
  invertible_idempotent.add_invertible(a, "invertible");
  expect_proved({a, identity, "invertible-idempotent"}, invertible_idempotent);

  ProofContext finite;
  finite.finite_dimensional = true;
  finite.add_equality({product({a, b}), identity, "one-sided-inverse"});
  expect_proved({product({b, a}), identity, "finite-dimensional-inverse"}, finite);

  ProofContext general;
  general.add_equality({product({a, b}), identity, "one-sided-inverse"});
  assert(!prove({product({b, a}), identity, "without-finite-dimension"}, general).proved());
}

}  // namespace

int main() {
  test_commutation_and_idempotent_rewrite();
  test_linear_relation_rewrite();
  test_inverse_witness_and_adjoint_law();
  test_self_adjoint_commuting_product();
  test_generic_invertibility_and_finite_dimension_laws();
}
