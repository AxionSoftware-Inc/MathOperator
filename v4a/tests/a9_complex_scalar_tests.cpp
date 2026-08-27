#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.3 test failure: " << message << "\n";
  std::abort();
}

ComplexMatrix complex_shear() {
  auto result = ComplexMatrix::zero(2, 2);
  result.set(0, 0, Rational(1));
  result.set(0, 1, Rational(0), Rational(1));
  result.set(1, 1, Rational(1));
  return result;
}

void test_exact_complex_arithmetic_and_adjoint() {
  const ComplexRational imaginary(Rational(0), Rational(1));
  require((imaginary * imaginary) == ComplexRational(Rational(-1)),
          "i squared was not exactly -1");
  require(imaginary.conjugate() == ComplexRational(Rational(0), Rational(-1)),
          "complex conjugation was incorrect");
  const auto inverse_i = imaginary.inverse();
  require(inverse_i.has_value() && *inverse_i == ComplexRational(Rational(0), Rational(-1)),
          "complex inverse of i was incorrect");

  const auto matrix = complex_shear();
  const auto adjoint = matrix.adjoint();
  require(adjoint.at(1, 0) == ComplexRational(Rational(0), Rational(-1)),
          "complex adjoint did not conjugate the imaginary entry");
  const auto inverse = matrix.inverse();
  require(inverse.has_value(), "complex matrix inverse was rejected");
  const auto identity = matrix.multiply(*inverse);
  require(identity.has_value() && *identity == ComplexMatrix::identity(2),
          "complex matrix inverse did not produce exact identity");
}

void test_complex_model_evaluates_typed_operator_terms() {
  const auto h = Type::space("H-A9.3-model");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A9.3-model", op);
  std::string reason;
  const auto declaration = declare({a}, {{"H-A9.3-model", 2}}, &reason);
  require(reason.empty(), "complex model declaration was rejected");
  const auto assigned = assign_complex(
      declaration, {{a->name(), complex_shear()}});
  require(assigned.valid, "complex model assignment was rejected");
  const ComplexModel model{declaration, assigned.assignment};

  const auto adjoint = evaluate_complex(Term::adjoint(a), model);
  require(adjoint.valid && !adjoint.value.scalar &&
              adjoint.value.matrix_value.at(1, 0) ==
                  ComplexRational(Rational(0), Rational(-1)),
          "complex evaluation used transpose instead of conjugate-transpose");
  const auto inverse = evaluate_complex(Term::inverse(a), model);
  require(inverse.valid && !inverse.value.scalar &&
              inverse.value.matrix_value.at(0, 1) ==
                  ComplexRational(Rational(0), Rational(-1)),
          "complex inverse evaluation was incorrect");
  const auto scaled = evaluate_complex(Term::scale(Term::scalar("2", "C"), a), model);
  require(scaled.valid && scaled.value.matrix_value.at(0, 1) ==
                              ComplexRational(Rational(0), Rational(2)),
          "complex scalar multiplication was not exact");
  const auto scalar = evaluate_complex(Term::scalar("3/2", "C"), model);
  require(scalar.valid && scalar.value.scalar &&
              scalar.value.scalar_value == ComplexRational(Rational(3, 2)),
          "complex rational scalar literal was not evaluated exactly");

  const auto wrong_op = Type::operator_type(h, h, "Q");
  const auto wrong_term = Term::symbol("A-A9.3-wrong-field", wrong_op);
  const auto wrong_declaration = declare({wrong_term}, {{"H-A9.3-model", 2}}, &reason);
  const auto wrong_assignment = assign_complex(
      wrong_declaration, {{wrong_term->name(), complex_shear()}});
  require(!wrong_assignment.valid, "non-C operator was accepted by complex backend");
}

void test_complex_evaluation_trace_replay_rejects_tampering() {
  const auto h = Type::space("H-A9.3-trace");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A9.3-trace", op);
  std::string reason;
  const auto declaration = declare({a}, {{"H-A9.3-trace", 2}}, &reason);
  const auto assigned = assign_complex(
      declaration, {{a->name(), complex_shear()}});
  require(assigned.valid, "trace assignment was rejected");
  const ComplexModel model{declaration, assigned.assignment};
  const auto term = Term::compose(Term::adjoint(a), a);
  const auto trace = evaluate_complex_trace(term, model);
  require(trace.result.valid, "complex evaluation trace had no exact result");
  require(replay_complex(trace, term, model, &reason) && reason.empty(),
          "complex evaluation trace did not replay");

  auto changed_model = model;
  changed_model.assignment.operators.at(a->name()).set(0, 1, Rational(2));
  require(!replay_complex(trace, term, changed_model, &reason),
          "complex trace accepted a changed assignment");
  auto changed_result = trace;
  changed_result.result.value.matrix_value.set(0, 0, Rational(99));
  require(!replay_complex(changed_result, term, model, &reason),
          "complex trace accepted a tampered result");
}

}  // namespace

int main() {
  test_exact_complex_arithmetic_and_adjoint();
  test_complex_model_evaluates_typed_operator_terms();
  test_complex_evaluation_trace_replay_rejects_tampering();
}
