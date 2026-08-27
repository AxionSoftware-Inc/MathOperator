#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.2 test failure: " << message << "\n";
  std::abort();
}

FiniteFieldMatrix shear(const FiniteField& field) {
  auto result = FiniteFieldMatrix::zero(field, 2, 2);
  result.set(0, 0, 1);
  result.set(0, 1, 1);
  result.set(1, 1, 1);
  return result;
}

void test_prime_field_and_matrix_arithmetic_are_exact() {
  const FiniteField field(5);
  require(field.valid() && field.canonical() == "F5",
          "prime finite field was not constructed");
  require(!FiniteField(1).valid() && !FiniteField(4).valid(),
          "non-prime modulus was accepted");

  const FiniteFieldElement two(field, 2);
  const FiniteFieldElement minus_one(field, -1);
  require((two + minus_one).value() == 1, "finite-field addition did not reduce modulo p");
  require((two * FiniteFieldElement(field, 3)).value() == 1,
          "finite-field multiplication did not reduce modulo p");
  require(two.inverse().has_value() && two.inverse()->value() == 3,
          "finite-field inverse was incorrect");
  require(!FiniteFieldElement(field, 0).inverse().has_value(),
          "zero received a finite-field inverse");

  const auto matrix = shear(field);
  const auto inverse = matrix.inverse();
  require(inverse.has_value(), "invertible finite-field matrix was rejected");
  const auto identity = matrix.multiply(*inverse);
  require(identity.has_value() && *identity == FiniteFieldMatrix::identity(field, 2),
          "finite-field matrix inverse did not replay to identity");
  require(matrix.add(FiniteFieldMatrix::identity(FiniteField(7), 2)) == std::nullopt,
          "matrices from different finite fields were combined");
}

void test_finite_field_model_is_field_sensitive() {
  const auto field = FiniteField(5);
  const auto h = Type::space("H-A9.2-evaluation");
  const auto op = Type::operator_type(h, h, "F5");
  const auto a = Term::symbol("A-A9.2-evaluation", op);
  std::string reason;
  const auto declaration = declare({a}, {{"H-A9.2-evaluation", 2}}, &reason);
  require(reason.empty(), "finite-field declaration was rejected");
  const auto assigned = assign_finite_field(
      declaration, field, {{a->name(), shear(field)}});
  require(assigned.valid, "finite-field assignment was rejected");
  FiniteFieldModel model{field, declaration, assigned.assignment};

  const auto scalar = evaluate_finite_field(Term::scalar("7", "F5"), model);
  require(scalar.valid && scalar.value.scalar && scalar.value.scalar_value.value() == 2,
          "finite-field scalar literal was not reduced exactly");
  const auto fraction = evaluate_finite_field(Term::scalar("1/2", "F5"), model);
  require(fraction.valid && fraction.value.scalar && fraction.value.scalar_value.value() == 3,
          "finite-field rational literal did not use the field inverse");
  require(!evaluate_finite_field(Term::scalar("1/5", "F5"), model).valid,
          "zero finite-field denominator was accepted");

  const auto sum = Term::add(Term::scalar("4", "F5"), Term::scalar("4", "F5"));
  const auto sum_result = evaluate_finite_field(sum, model);
  require(sum_result.valid && sum_result.value.scalar && sum_result.value.scalar_value.value() == 3,
          "finite-field scalar addition was incorrect");

  const auto scaled = Term::scale(Term::scalar("2", "F5"), a);
  const auto scaled_result = evaluate_finite_field(scaled, model);
  require(scaled_result.valid && !scaled_result.value.scalar &&
              scaled_result.value.matrix_value.at(0, 1).value() == 2,
          "finite-field operator scalar multiplication was incorrect");

  const auto product = Term::compose(a, Term::adjoint(a));
  const auto product_result = evaluate_finite_field(product, model);
  require(product_result.valid && !product_result.value.scalar,
          "finite-field operator composition was not evaluated");

  const auto wrong_field_type = Type::operator_type(h, h, "Q");
  const auto wrong_field_term = Term::symbol("A-A9.2-wrong-field", wrong_field_type);
  std::string wrong_reason;
  const auto wrong_declaration = declare({wrong_field_term},
                                         {{"H-A9.2-evaluation", 2}}, &wrong_reason);
  const auto wrong_assignment = assign_finite_field(
      wrong_declaration, field, {{wrong_field_term->name(), shear(field)}});
  require(!wrong_assignment.valid, "wrong scalar field assignment was accepted");
}

void test_finite_field_trace_replay_is_independent_and_tamper_evident() {
  const auto field = FiniteField(7);
  const auto h = Type::space("H-A9.2-trace");
  const auto op = Type::operator_type(h, h, "F7");
  const auto a = Term::symbol("A-A9.2-trace", op);
  std::string reason;
  const auto declaration = declare({a}, {{"H-A9.2-trace", 2}}, &reason);
  const auto assigned = assign_finite_field(
      declaration, field, {{a->name(), shear(field)}});
  require(assigned.valid, "trace assignment was rejected");
  FiniteFieldModel model{field, declaration, assigned.assignment};
  const auto term = Term::compose(a, Term::adjoint(a));
  const auto trace = evaluate_finite_field_trace(term, model);
  require(trace.result.valid, "finite-field trace did not contain a result");
  require(replay_finite_field(trace, term, model, &reason) && reason.empty(),
          "finite-field trace did not replay");

  auto changed_model = model;
  changed_model.assignment.operators.at(a->name()).set(0, 0, 6);
  require(!replay_finite_field(trace, term, changed_model, &reason),
          "finite-field trace accepted a changed assignment");

  auto changed_result = trace;
  changed_result.result.value.matrix_value.set(0, 0, 6);
  require(!replay_finite_field(changed_result, term, model, &reason),
          "finite-field trace accepted a tampered result");

  const auto wrong_field = FiniteField(5);
  auto wrong_model = model;
  wrong_model.field = wrong_field;
  require(!replay_finite_field(trace, term, wrong_model, &reason),
          "finite-field trace accepted a changed modulus");
}

}  // namespace

int main() {
  test_prime_field_and_matrix_arithmetic_are_exact();
  test_finite_field_model_is_field_sensitive();
  test_finite_field_trace_replay_is_independent_and_tamper_evident();
}
