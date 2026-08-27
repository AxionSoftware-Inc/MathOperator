#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.5 test failure: " << message << "\n";
  std::abort();
}

ModelSearchRequest request_for(const char* space_name, const char* symbol_name,
                               MatrixFamily family, std::size_t dimension) {
  const auto space = Type::space(space_name);
  const auto op = Type::operator_type(space, space, "Q");
  const auto symbol = Term::symbol(symbol_name, op);
  const auto zero = Term::zero(op);
  ModelSearchRequest request;
  request.target = {Term::compose(symbol, symbol), zero, "target"};
  request.dimensions = {{space_name, dimension}};
  request.policy.family = family;
  request.policy.max_candidates_per_symbol = 128;
  request.max_models = 10000;
  return request;
}

void test_projection_family_is_exact_and_structured() {
  auto request = request_for("H-A9.5-projection", "P-A9.5-projection",
                             MatrixFamily::Projection, 2);
  const auto space = Type::space("H-A9.5-projection");
  const auto op = Type::operator_type(space, space, "Q");
  const auto p = Term::symbol("P-A9.5-projection", op);
  request.target = {Term::compose(p, p), Term::identity(space), "projection-target"};
  const auto result = find_counterexample(request);
  require(result.found(), "projection family did not find a separating model");
  require(result.certificate->search_policy.family == MatrixFamily::Projection,
          "projection family was not recorded in the certificate");
  const auto& matrix = result.certificate->model.assignments.at(p->name());
  require(matrix.at(0, 1).is_zero() && matrix.at(1, 0).is_zero(),
          "projection family emitted off-diagonal entries");
  const auto square = matrix.multiply(matrix);
  require(square.has_value() && *square == matrix,
          "projection family emitted a non-idempotent matrix");
  require(replay(*result.certificate), "projection certificate did not replay");
}

void test_nilpotent_family_is_bounded_and_exact() {
  const auto request = request_for("H-A9.5-nilpotent", "N-A9.5-nilpotent",
                                   MatrixFamily::Nilpotent, 3);
  const auto result = find_counterexample(request);
  require(result.found(), "nilpotent family did not find a separating model");
  const auto& matrix = result.certificate->model.assignments.at("N-A9.5-nilpotent");
  for (std::size_t row = 0; row < matrix.rows(); ++row)
    for (std::size_t column = 0; column <= row; ++column)
      require(matrix.at(row, column).is_zero(),
              "nilpotent family emitted a non-strictly-upper entry");
  const auto square = matrix.multiply(matrix);
  require(square.has_value() && square->at(0, 2).is_zero() == false,
          "nilpotent family did not provide the expected nonzero square witness");
  require(result.certificate->search_bound == request.max_models &&
              result.certificate->models_checked <= request.max_models,
          "nilpotent certificate lost bounded search accounting");
  require(replay(*result.certificate), "nilpotent certificate did not replay");
}

void test_weighted_shift_family_is_exact_and_deterministic() {
  const auto request = request_for("H-A9.5-weighted", "W-A9.5-weighted",
                                   MatrixFamily::WeightedShift, 3);
  const auto first = find_counterexample(request);
  const auto second = find_counterexample(request);
  require(first.found() && second.found(),
          "weighted-shift family did not find a separating model");
  require(first.certificate->canonical() == second.certificate->canonical(),
          "weighted-shift search was not deterministic");
  const auto& matrix = first.certificate->model.assignments.at("W-A9.5-weighted");
  require(matrix.at(1, 0).is_zero() && matrix.at(2, 0).is_zero() &&
              matrix.at(2, 1).is_zero(),
          "weighted-shift family emitted entries outside the shift band");
  require(matrix.at(0, 1).is_zero() == false && matrix.at(1, 2).is_zero() == false,
          "weighted-shift family did not include both weights");
  require(replay(*first.certificate), "weighted-shift certificate did not replay");
}

void test_structured_family_policy_is_visible_and_unknown_is_fail_closed() {
  auto request = request_for("H-A9.5-policy", "A-A9.5-policy",
                             MatrixFamily::Nilpotent, 3);
  request.policy.max_candidates_per_symbol = 0;
  const auto invalid = find_counterexample(request);
  require(invalid.status == SearchStatus::Invalid && !invalid.found(),
          "zero candidate cap was not rejected");
  require(to_string(MatrixFamily::Projection) == std::string("projection") &&
              to_string(MatrixFamily::Nilpotent) == std::string("nilpotent") &&
              to_string(MatrixFamily::WeightedShift) == std::string("weighted-shift"),
          "structured family names are not stable");
}

}  // namespace

int main() {
  test_projection_family_is_exact_and_structured();
  test_nilpotent_family_is_bounded_and_exact();
  test_weighted_shift_family_is_exact_and_deterministic();
  test_structured_family_policy_is_visible_and_unknown_is_fail_closed();
}
