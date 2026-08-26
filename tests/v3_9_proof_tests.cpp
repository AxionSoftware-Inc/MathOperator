#include "opforge/v3_9/proof.hpp"

#include <cassert>
#include <iostream>

using namespace opforge::v3_9::algebra;
using namespace opforge::v3_9::proof;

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
    const auto left = opforge::v3_9::normalization::normalize(target.left);
    const auto right = opforge::v3_9::normalization::normalize(target.right);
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

void test_complement_substitution_and_half_scalar_witness() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto identity = Term::identity(h);
  const auto p = Term::symbol("P5", type);
  const auto q = Term::symbol("Q5", type);
  ProofContext complement;
  complement.add_equality({product({p, p}), p, "idempotent"});
  complement.add_equality({q, Term::add(identity, Term::scale(Term::scalar("-1"), p)),
                           "complement"});
  expect_proved({product({q, q}), q, "complement-idempotent"}, complement);
  expect_proved({product({p, q}), Term::zero(type), "left-zero"}, complement);
  expect_proved({product({q, p}), Term::zero(type), "right-zero"}, complement);

  const auto a = Term::symbol("A5", type);
  const auto b = Term::symbol("B5", type);
  const auto sum = Term::add(a, b);
  ProofContext involutions;
  involutions.add_equality({product({a, a}), identity, "A-involution"});
  involutions.add_equality({product({b, b}), identity, "B-involution"});
  involutions.add_equality({product({a, b}), Term::scale(Term::scalar("-1"), product({b, a})),
                            "anti-commutation"});
  expect_proved({Term::inverse(sum), Term::scale(Term::scalar("1/2"), sum),
                 "rational-inverse-witness"}, involutions);
}

void test_commutation_with_invertible_sum() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A6", type);
  const auto b = Term::symbol("B6", type);
  const auto c = Term::symbol("C6", type);
  const auto sum = Term::add(b, c);
  ProofContext context;
  context.add_equality({product({a, b}), product({b, a}), "AB-BA"});
  context.add_equality({product({a, c}), product({c, a}), "AC-CA"});
  context.add_invertible(sum, "B-plus-C-invertible");
  expect_proved({product({a, Term::inverse(sum)}),
                 product({Term::inverse(sum), a}), "inverse-sum-commutes"}, context);
}

void test_resolvent_identity_from_invertibility_facts() {
  const auto h = Type::space("H");
  const std::string field = "C";
  const auto type = Type::operator_type(h, h, field);
  const auto scalar_type = Type::scalar(field);
  const auto a = Term::symbol("A7", type);
  const auto lambda = Term::symbol("lambda7", scalar_type);
  const auto mu = Term::symbol("mu7", scalar_type);
  const auto identity = Term::identity(h, field);
  const auto lambda_term = Term::add(
      a, Term::scale(lambda, Term::scale(Term::scalar("-1", field), identity)));
  const auto mu_term = Term::add(
      a, Term::scale(mu, Term::scale(Term::scalar("-1", field), identity)));
  const auto lambda_inverse = Term::inverse(lambda_term);
  const auto mu_inverse = Term::inverse(mu_term);
  const auto coefficient = Term::add(
      lambda, Term::scale(Term::scalar("-1", field), mu));
  ProofContext context;
  context.add_invertible(lambda_term, "lambda-resolvent");
  context.add_invertible(mu_term, "mu-resolvent");
  expect_proved({
      Term::add(lambda_inverse,
                Term::scale(Term::scalar("-1", field), mu_inverse)),
      Term::scale(coefficient, product({lambda_inverse, mu_inverse})),
                 "resolvent"},
      context);
}

void test_banach_commutator_contradiction() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto type = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A8", type);
  const auto b = Term::symbol("B8", type);
  const auto identity = Term::identity(h, field);
  ProofContext context;
  context.banach_algebra = true;
  context.add_equality({Term::add(product({a, b}),
                                  Term::scale(Term::scalar("-1", field), product({b, a}))),
                        identity, "commutator-is-identity"});
  const auto target = Equality{Term::zero(type), identity, "contradiction"};
  expect_proved(target, context);
  const auto goal = Goal::contradiction_goal(target);
  const auto result = prove_goal(goal, context);
  assert(result.proved());
  assert(replay(result.certificate, context));
}

void test_general_semantic_closures() {
  const auto h = Type::space("H-general");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-general", op);
  const auto b = Term::symbol("B-general", op);
  const auto c = Term::symbol("C-general", op);
  ProofContext commuting;
  commuting.hilbert_space = true;
  for (const auto& value : {a, b, c})
    commuting.add_equality({product({Term::adjoint(value), value}),
                            product({value, Term::adjoint(value)}), "normal"});
  commuting.add_equality({product({a, b}), product({b, a}), "AB-commutes"});
  commuting.add_equality({product({a, c}), product({c, a}), "AC-commutes"});
  commuting.add_equality({product({b, c}), product({c, b}), "BC-commutes"});
  const auto nested_sum = Term::add(Term::add(a, b), c);
  expect_proved({product({Term::adjoint(nested_sum), nested_sum}),
                 product({nested_sum, Term::adjoint(nested_sum)}), "nested-normal-sum"},
                commuting);
  const auto three_factor_product = product({a, b, c});
  expect_proved({product({Term::adjoint(three_factor_product), three_factor_product}),
                 product({three_factor_product, Term::adjoint(three_factor_product)}),
                 "three-factor-normal-product"},
                commuting);

  const auto n = Term::symbol("N-general", op);
  ProofContext nilpotent;
  nilpotent.hilbert_space = true;
  nilpotent.add_equality({power(n, h, 4), Term::zero(op), "higher-power-nilpotence"});
  nilpotent.add_equality({product({Term::adjoint(n), n}),
                          product({n, Term::adjoint(n)}), "normal"});
  expect_proved({power(n, h, 2), Term::zero(op), "derived-power-zero"}, nilpotent);
}

void test_degree_independent_similarity_transport() {
  const auto h = Type::space("H-similarity");
  const auto op = Type::operator_type(h, h);
  const auto s = Term::symbol("S-similarity", op);
  const auto a = Term::symbol("A-similarity", op);
  const auto b = Term::symbol("B-similarity", op);
  const auto identity = Term::identity(h);
  const auto polynomial = [&](const TermPtr& value) {
    return Term::add(
        Term::add(power(value, h, 6), Term::scale(Term::scalar("-3"), power(value, h, 4))),
        Term::add(Term::scale(Term::scalar("2"), power(value, h, 2)),
                  Term::scale(Term::scalar("-1"), identity)));
  };
  ProofContext context;
  context.add_invertible(s, "similarity-invertible");
  context.add_equality({b, product({s, a, Term::inverse(s)}), "similarity-relation"});
  context.add_equality({polynomial(a), Term::zero(op), "polynomial-premise"});
  expect_proved({polynomial(b), Term::zero(op), "transported-polynomial"}, context);
}

}  // namespace

int main() {
  test_commutation_and_idempotent_rewrite();
  test_linear_relation_rewrite();
  test_inverse_witness_and_adjoint_law();
  test_self_adjoint_commuting_product();
  test_generic_invertibility_and_finite_dimension_laws();
  test_complement_substitution_and_half_scalar_witness();
  test_commutation_with_invertible_sum();
  test_resolvent_identity_from_invertibility_facts();
  test_banach_commutator_contradiction();
  test_general_semantic_closures();
  test_degree_independent_similarity_transport();
}

