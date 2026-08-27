#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.4 test failure: " << message << "\n";
  std::abort();
}

ModelSearchRequest sparse_request() {
  const auto h = Type::space("H-A9.4-sparse");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.4-sparse", op);
  const auto b = Term::symbol("B-A9.4-sparse", op);
  const auto zero = Term::zero(op);
  ModelSearchRequest request;
  request.target = {Term::compose(b, a), zero, "target"};
  request.premises = {{Term::compose(a, b), zero, "premise"}};
  request.dimensions = {{"H-A9.4-sparse", 2}};
  request.policy.family = MatrixFamily::SparseBoundedEntries;
  request.policy.max_nonzero_entries = 1;
  request.policy.max_candidates_per_symbol = 64;
  request.max_models = 10000;
  return request;
}

void test_sparse_family_finds_and_replays_a_bounded_witness() {
  const auto request = sparse_request();
  const auto result = find_counterexample(request);
  require(result.found(), "sparse model family did not find a witness");
  require(result.certificate->search_policy.family == MatrixFamily::SparseBoundedEntries,
          "counterexample certificate lost sparse search policy");
  require(result.certificate->search_policy.max_nonzero_entries == 1,
          "counterexample certificate lost sparsity bound");
  require(result.certificate->models_checked == result.models_checked &&
              result.certificate->models_checked <= result.certificate->search_bound,
          "counterexample certificate lost bounded search accounting");
  require(replay(*result.certificate), "sparse counterexample did not replay");
}

void test_sparse_search_is_deterministic_and_cap_is_honest() {
  const auto first = find_counterexample(sparse_request());
  const auto second = find_counterexample(sparse_request());
  require(first.found() && second.found(), "repeat sparse search did not find witnesses");
  require(first.models_checked == second.models_checked,
          "repeat sparse searches checked different model counts");
  require(first.certificate->canonical() == second.certificate->canonical(),
          "repeat sparse searches produced different certificates");

  auto capped = sparse_request();
  capped.policy.max_candidates_per_symbol = 1;
  const auto capped_result = find_counterexample(capped);
  require(!capped_result.found() && capped_result.status == SearchStatus::NotFound,
          "candidate cap was ignored or misclassified");
  require(capped_result.models_checked <= capped.max_models,
          "capped search exceeded its model bound");
}

void test_dense_default_policy_remains_compatible() {
  auto request = sparse_request();
  request.policy = ModelSearchPolicy{};
  request.max_models = 10000;
  const auto result = find_counterexample(request);
  require(result.found(), "dense default policy regressed existing exact search");
  require(result.certificate->search_policy.family == MatrixFamily::Dense,
          "dense default policy was not recorded");
  require(replay(*result.certificate), "dense compatibility certificate did not replay");
}

}  // namespace

int main() {
  test_sparse_family_finds_and_replays_a_bounded_witness();
  test_sparse_search_is_deterministic_and_cap_is_honest();
  test_dense_default_policy_remains_compatible();
}
