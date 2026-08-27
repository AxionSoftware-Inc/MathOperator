#include "opforge/v4a/model.hpp"

#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A9.7 test failure: " << message << "\n";
  std::abort();
}

ExactCounterexampleCertificate certificate_fixture() {
  const auto h = Type::space("H-A9.7-trust");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A9.7-trust", op);
  const auto b = Term::symbol("B-A9.7-trust", op);
  ModelSearchRequest request;
  request.target = {Term::compose(b, a), Term::zero(op), "target"};
  request.premises = {{Term::compose(a, b), Term::zero(op), "premise"}};
  request.dimensions = {{"H-A9.7-trust", 2}};
  request.policy.family = MatrixFamily::SparseBoundedEntries;
  request.policy.max_nonzero_entries = 1;
  request.policy.max_candidates_per_symbol = 64;
  request.max_models = 10000;
  const auto result = find_counterexample(request);
  require(result.found(), "fixture search did not find an exact witness");
  require(replay(*result.certificate), "fixture certificate did not replay");
  return *result.certificate;
}

void test_wrong_target_and_stale_trace_are_rejected() {
  auto tampered = certificate_fixture();
  std::swap(tampered.target.left, tampered.target.right);
  require(!replay(tampered), "wrong target was accepted");

  tampered = certificate_fixture();
  tampered.left_evaluation->term_digest = tampered.target.right->canonical();
  require(!replay(tampered), "stale evaluation trace was accepted");
}

void test_incomplete_assignment_and_missing_trace_are_rejected() {
  auto tampered = certificate_fixture();
  tampered.assignment.operators.erase(tampered.assignment.operators.begin());
  require(!replay(tampered), "incomplete assignment was accepted");

  tampered = certificate_fixture();
  tampered.left_evaluation.reset();
  require(!replay(tampered), "incomplete evaluation evidence was accepted");
}

void test_entry_domain_and_exact_value_tampering_are_rejected() {
  auto tampered = certificate_fixture();
  tampered.entry_values.push_back(Rational(2));
  require(!replay(tampered), "tampered entry domain was accepted");

  tampered = certificate_fixture();
  tampered.target_left.at(0, 0) = Rational(1, 0);
  require(!replay(tampered), "non-exact target value was accepted");

  tampered = certificate_fixture();
  tampered.assignment.operators.begin()->second.at(0, 0) = Rational(1, 0);
  require(!replay(tampered), "non-exact assignment value was accepted");
}

}  // namespace

int main() {
  test_wrong_target_and_stale_trace_are_rejected();
  test_incomplete_assignment_and_missing_trace_are_rejected();
  test_entry_domain_and_exact_value_tampering_are_rejected();
}
