#include "opforge/v3_9/model.hpp"

#include <cassert>
#include <map>

using namespace opforge::v3_9::algebra;
using namespace opforge::v3_9::model;
using opforge::v3_9::proof::Equality;

namespace {

TermPtr product(const TermPtr& left, const TermPtr& right) {
  return Term::compose(left, right);
}

void test_rational_matrix_arithmetic() {
  Matrix matrix = Matrix::zero(2, 2);
  matrix.at(0, 0) = Rational(1);
  matrix.at(1, 1) = Rational(2);
  const auto inverse = matrix.inverse();
  assert(inverse.has_value());
  assert(inverse->at(1, 1) == Rational(1, 2));
  const auto identity = matrix.multiply(*inverse);
  assert(identity.has_value());
  assert(*identity == Matrix::identity(2));
}

void test_exact_counterexample_for_one_sided_zero_product() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto zero = Term::zero(type);
  ModelSearchRequest request;
  request.target = {product(b, a), zero, "target"};
  request.premises = {{product(a, b), zero, "premise"}};
  request.dimensions = {{"H", 2}};
  request.max_models = 10000;
  const auto result = find_counterexample(request);
  assert(result.status == SearchStatus::Found);
  assert(result.certificate.has_value());
  assert(replay(*result.certificate));
  assert(result.certificate->model.assignments.at("A").canonical() !=
         result.certificate->model.assignments.at("B").canonical());
}

void test_exact_self_adjoint_product_failure_and_tamper_rejection() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto product_ab = product(a, b);
  ModelSearchRequest request;
  request.target = {Term::adjoint(product_ab), product_ab, "target"};
  request.premises = {{Term::adjoint(a), a, "self-adjoint-A"},
                      {Term::adjoint(b), b, "self-adjoint-B"}};
  request.dimensions = {{"H", 2}};
  const auto result = find_counterexample(request);
  assert(result.found());
  assert(replay(*result.certificate));
  auto tampered = *result.certificate;
  tampered.target_right = tampered.target_left;
  assert(!replay(tampered));
}

void test_exact_infinite_unilateral_shift_counterexample() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto type = Type::operator_type(h, h, field);
  const auto a = Term::symbol("S", type);
  const auto identity = Term::identity(h, field);
  ModelSearchRequest request;
  request.target = {product(a, Term::adjoint(a)), identity, "coisometry"};
  request.premises = {{product(Term::adjoint(a), a), identity, "isometry"}};
  const auto result = find_infinite_counterexample(request);
  assert(result.found());
  assert(result.certificate->infinite_model.has_value());
  assert(replay(*result.certificate));
  auto tampered = *result.certificate;
  tampered.infinite_model->assignments["S"] = InfiniteOperatorKind::UnilateralShift;
  tampered.target = {identity, product(a, Term::adjoint(a)), "reversed"};
  assert(replay(tampered));
  tampered.target = {product(a, a), identity, "invalid"};
  assert(!replay(tampered));
}

}  // namespace

int main() {
  test_rational_matrix_arithmetic();
  test_exact_counterexample_for_one_sided_zero_product();
  test_exact_self_adjoint_product_failure_and_tamper_rejection();
  test_exact_infinite_unilateral_shift_counterexample();
}

