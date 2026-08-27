#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.6 test failure: " << message << "\n";
  std::abort();
}

ModelSearchRequest universally_equal_request() {
  const auto h = Type::space("H-A9.6-bound");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.6-bound", op);
  ModelSearchRequest request;
  request.target = {Term::add(a, a), Term::scale(Term::scalar("2", "Q"), a),
                    "universal-equality"};
  request.dimensions = {{"H-A9.6-bound", 2}};
  request.max_models = 10000;
  return request;
}

void test_bound_limited_and_complete_coverage_are_distinct() {
  auto bounded = universally_equal_request();
  bounded.max_models = 1;
  const auto bound_result = find_counterexample(bounded);
  require(bound_result.status == SearchStatus::NotFound &&
              bound_result.coverage == SearchCoverage::BoundLimited,
          "search bound exhaustion was not classified as bound-limited");
  require(bound_result.reason.find("bound exhausted") != std::string::npos,
          "bound-limited result lost its reason");

  const auto complete_result = find_counterexample(universally_equal_request());
  require(complete_result.status == SearchStatus::NotFound &&
              complete_result.coverage == SearchCoverage::CompleteFiniteEnumeration,
          "complete finite enumeration was not distinguished from bound exhaustion");
  require(complete_result.models_checked > 1,
          "complete enumeration did not report checked models");
}

void test_found_certificate_carries_search_provenance() {
  const auto h = Type::space("H-A9.6-witness");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.6-witness", op);
  const auto b = Term::symbol("B-A9.6-witness", op);
  ModelSearchRequest request;
  request.target = {Term::compose(b, a), Term::zero(op), "target"};
  request.premises = {{Term::compose(a, b), Term::zero(op), "premise"}};
  request.dimensions = {{"H-A9.6-witness", 2}};
  request.policy.family = MatrixFamily::SparseBoundedEntries;
  request.policy.max_nonzero_entries = 1;
  request.policy.max_candidates_per_symbol = 64;
  request.max_models = 10000;
  const auto result = find_counterexample(request);
  require(result.found() && result.coverage == SearchCoverage::WitnessFound,
          "found witness did not carry witness coverage");
  require(result.certificate->coverage == SearchCoverage::WitnessFound,
          "certificate coverage did not identify a witness");
  require(result.certificate->entry_values.size() == request.entry_values.size(),
          "certificate omitted entry-domain provenance");
  require(result.certificate->search_bound == request.max_models &&
              result.certificate->models_checked == result.models_checked,
          "certificate omitted search-bound provenance");
  require(replay(*result.certificate), "provenance-bearing certificate did not replay");

  auto wrong_coverage = *result.certificate;
  wrong_coverage.coverage = SearchCoverage::CompleteFiniteEnumeration;
  require(!replay(wrong_coverage), "tampered coverage was accepted by replay");
  auto wrong_bound = *result.certificate;
  wrong_bound.search_bound = wrong_bound.models_checked == 0
                                 ? 1
                                 : wrong_bound.models_checked - 1;
  require(!replay(wrong_bound), "tampered bound accounting was accepted by replay");
}

void test_candidate_cap_is_complete_only_for_the_requested_policy() {
  auto request = universally_equal_request();
  request.policy.family = MatrixFamily::SparseBoundedEntries;
  request.policy.max_nonzero_entries = 0;
  request.policy.max_candidates_per_symbol = 1;
  const auto result = find_counterexample(request);
  require(result.status == SearchStatus::NotFound &&
              result.coverage == SearchCoverage::CompleteFiniteEnumeration,
          "candidate-cap-limited finite space was misclassified");
  require(std::string(to_string(result.coverage)) == "complete-finite-enumeration",
          "coverage string is not stable");
}

}  // namespace

int main() {
  test_bound_limited_and_complete_coverage_are_distinct();
  test_found_certificate_carries_search_provenance();
  test_candidate_cap_is_complete_only_for_the_requested_policy();
}
