#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;
using opforge::v4a::proof::Equality;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.1 test failure: " << message << "\n";
  std::abort();
}

Matrix shear() {
  Matrix result = Matrix::zero(2, 2);
  result.at(0, 0) = Rational(1);
  result.at(0, 1) = Rational(1);
  result.at(1, 1) = Rational(1);
  return result;
}

void test_declaration_and_assignment_are_independent() {
  const auto h = Type::space("H-A9.1-declaration");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.1-declaration", op);
  const auto b = Term::symbol("B-A9.1-declaration", op);
  std::string reason;
  const auto declaration = declare({a, b}, {{"H-A9.1-declaration", 2}}, &reason);
  require(reason.empty(), "valid roots did not produce a declaration");
  require(declaration.operator_types.size() == 2,
          "declaration did not record every typed operator symbol");
  require(declaration.operator_types.at(a->name()) == op,
          "declaration lost the operator type");
  require(declaration.dimension(h).value_or(0) == 2,
          "declaration lost the finite space dimension");

  const auto complete = assign(declaration, {{a->name(), Matrix::identity(2)},
                                             {b->name(), shear()}});
  require(complete.valid, "complete assignment was rejected");
  require(validate(declaration, complete.assignment, &reason) && reason.empty(),
          "complete assignment did not validate independently");

  const auto missing = assign(declaration, {{a->name(), Matrix::identity(2)}});
  require(!missing.valid, "incomplete assignment was accepted");
  const auto wrong_shape = assign(declaration, {{a->name(), Matrix::identity(1)},
                                               {b->name(), shear()}});
  require(!wrong_shape.valid, "wrong-shaped assignment was accepted");
  const auto extra = assign(declaration, {{a->name(), Matrix::identity(2)},
                                         {b->name(), shear()},
                                         {"C-A9.1-extra", Matrix::identity(2)}});
  require(!extra.valid, "assignment containing an undeclared symbol was accepted");

  const auto evaluated = evaluate(a, declaration, complete.assignment);
  require(evaluated.valid && !evaluated.value.scalar &&
              evaluated.value.matrix_value == Matrix::identity(2),
          "separated declaration/assignment evaluation failed");
}

void test_evaluation_trace_replays_against_separated_inputs() {
  const auto h = Type::space("H-A9.1-trace");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.1-trace", op);
  std::string reason;
  const auto declaration = declare({a}, {{"H-A9.1-trace", 2}}, &reason);
  const auto complete = assign(declaration, {{a->name(), shear()}});
  require(complete.valid, "trace assignment was rejected");
  const auto term = Term::compose(a, Term::adjoint(a));
  const auto trace = evaluate_trace(term, declaration, complete.assignment);
  require(trace.result.valid && !trace.result.value.scalar,
          "evaluation trace did not contain an exact matrix result");
  require(replay(trace, term, declaration, complete.assignment, &reason) && reason.empty(),
          "evaluation trace did not replay");

  auto changed_assignment = complete.assignment;
  changed_assignment.operators.at(a->name()).at(0, 0) = Rational(2);
  require(!replay(trace, term, declaration, changed_assignment, &reason),
          "trace replay accepted a changed assignment");

  auto changed_result = trace;
  changed_result.result.value.matrix_value.at(0, 0) = Rational(99);
  require(!replay(changed_result, term, declaration, complete.assignment, &reason),
          "trace replay accepted a tampered exact result");
  require(!replay(trace, a, declaration, complete.assignment, &reason),
          "trace replay accepted a different term");

  const auto incomplete_trace = evaluate_trace(a, declaration, assign(declaration, {}).assignment);
  require(!incomplete_trace.result.valid, "trace evaluated with an incomplete assignment");
  require(!replay(incomplete_trace, a, declaration, assign(declaration, {}).assignment, &reason),
          "invalid trace replay was accepted");
}

void test_counterexample_certificate_carries_and_checks_split_evidence() {
  const auto h = Type::space("H-A9.1-certificate");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.1-certificate", op);
  const auto b = Term::symbol("B-A9.1-certificate", op);
  const auto zero = Term::zero(op);
  std::string reason;
  ModelSearchRequest request;
  request.target = {Term::compose(b, a), zero, "target"};
  request.premises = {{Term::compose(a, b), zero, "premise"}};
  request.dimensions = {{"H-A9.1-certificate", 2}};
  request.max_models = 10000;
  const auto result = find_counterexample(request);
  require(result.found(), "split-evidence counterexample search did not find a witness");
  require(result.certificate->declaration.operator_types.size() == 2,
          "counterexample certificate omitted its model declaration");
  require(result.certificate->assignment.operators.size() == 2,
          "counterexample certificate omitted its model assignment");
  require(result.certificate->left_evaluation.has_value() &&
              result.certificate->right_evaluation.has_value(),
          "counterexample certificate omitted evaluation traces");
  require(replay(*result.certificate, &reason),
          "counterexample certificate with split evidence did not replay");

  auto changed_assignment = *result.certificate;
  changed_assignment.assignment.operators.at(a->name()).at(0, 0) = Rational(7);
  require(!replay(changed_assignment, &reason),
          "counterexample replay accepted a changed separated assignment");

  auto changed_legacy_view = *result.certificate;
  changed_legacy_view.model.assignments.at(a->name()).at(0, 0) = Rational(7);
  require(!replay(changed_legacy_view, &reason),
          "counterexample replay accepted a changed compatibility model view");
}

}  // namespace

int main() {
  test_declaration_and_assignment_are_independent();
  test_evaluation_trace_replays_against_separated_inputs();
  test_counterexample_certificate_carries_and_checks_split_evidence();
}
