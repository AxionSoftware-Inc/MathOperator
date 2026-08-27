#include "opforge/v4a/proof.hpp"

#include <cassert>
#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::property;
using namespace opforge::v4a::proof;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A8.1 test failure: " << message << "\n";
  std::abort();
}

void test_premise_and_derived_provenance_are_authoritative() {
  const auto h = Type::space("H-A8-schema");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-schema", op);

  const auto premise = PropertyJudgment::premise(
      PropertyKind::Normal, a, PropertyStatus::Affirmed, "premise:normal-A");
  assert(premise.valid());
  assert(premise.authoritative());
  assert(premise.usable_for_positive_reasoning());
  assert(!premise.usable_for_negative_reasoning());

  const auto derived = PropertyJudgment::derived(
      PropertyKind::SelfAdjoint, a, PropertyStatus::Affirmed,
      "normal-idempotent", {premise.canonical(), "premise:idempotent-A"},
      "derived:self-adjoint-A");
  assert(derived.valid());
  assert(derived.authoritative());
  assert(derived.usable_for_positive_reasoning());
  assert(derived.canonical().find("provenance=7:derived") != std::string::npos);
}

void test_evaluator_and_unknown_provenance_cannot_be_used_as_proof() {
  const auto h = Type::space("H-A8-boundary");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A8-boundary", op);

  const auto evaluator = PropertyJudgment::evaluator_declaration(
      PropertyKind::Positive, a, PropertyStatus::Affirmed, "external-evaluator");
  assert(evaluator.valid());
  assert(!evaluator.authoritative());
  assert(!evaluator.usable_for_positive_reasoning());

  const auto unknown = PropertyJudgment::unknown(PropertyKind::Unitary, a,
                                                 "no trusted property evidence");
  assert(unknown.valid());
  assert(!unknown.authoritative());
  assert(!unknown.usable_for_positive_reasoning());
  assert(!unknown.usable_for_negative_reasoning());
  assert(unknown.canonical() != evaluator.canonical());

  ProofContext context;
  require(context.add_property(evaluator), "evaluator declaration was rejected");
  const auto target = Equality{Term::adjoint(a), a, "evaluator-must-not-prove"};
  assert(!prove(target, context).proved());
}

void test_refutation_and_invalid_payloads_fail_closed() {
  const auto h = Type::space("H-A8-negative");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A8-negative", op);
  const auto scalar = Term::scalar("2", "Q");

  const auto refuted = PropertyJudgment::premise(
      PropertyKind::Invertible, a, PropertyStatus::Refuted, "premise:not-invertible");
  assert(refuted.valid());
  assert(refuted.authoritative());
  assert(refuted.usable_for_negative_reasoning());
  assert(!refuted.usable_for_positive_reasoning());

  const auto invalid_subject = PropertyJudgment::premise(
      PropertyKind::Normal, scalar, PropertyStatus::Affirmed, "wrong-domain");
  assert(!invalid_subject.valid());

  const auto missing_rule = PropertyJudgment::derived(
      PropertyKind::Normal, a, PropertyStatus::Affirmed, {}, {}, "missing-rule");
  assert(!missing_rule.valid());

  ProofContext context;
  require(context.add_property(refuted), "refuted premise was rejected");
  const auto id_after_valid = context.id;
  require(!context.add_property(invalid_subject), "invalid property was accepted");
  assert(context.id == id_after_valid);
  assert(context.property_judgments.size() == 1);
}

}  // namespace

int main() {
  test_premise_and_derived_provenance_are_authoritative();
  test_evaluator_and_unknown_provenance_cannot_be_used_as_proof();
  test_refutation_and_invalid_payloads_fail_closed();
}
