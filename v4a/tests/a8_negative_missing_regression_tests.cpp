#include "opforge/v4a/property_rules.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::property;
using namespace opforge::v4a::proof;
namespace property_rules = opforge::v4a::property_rules;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A8.7 test failure: " << message << "\n";
  std::abort();
}

void add_premise(ProofContext& context, PropertyKind kind, const TermPtr& term,
                 PropertyStatus status, const char* evidence) {
  require(context.add_property(
              PropertyJudgment::premise(kind, term, status, evidence)),
          "property premise was rejected");
}

void expect_status(PropertyKind kind, const TermPtr& term, const ProofContext& context,
                   property_rules::PropertyLookupStatus expected) {
  const auto result = property_rules::inspect(kind, term, context);
  require(result.status == expected, "property lookup returned an unexpected status");
  require(std::string(property_rules::to_string(result.status)).size() > 0,
          "property lookup status has no stable string form");
  require(!result.reason.empty(), "property lookup omitted a diagnostic reason");
  if (expected == property_rules::PropertyLookupStatus::Affirmed) {
    require(result.judgment.has_value(), "affirmed lookup omitted its judgment");
    require(result.affirmed(), "affirmed lookup did not report affirmed()");
    require(property_rules::replay(*result.judgment, context),
            "affirmed lookup judgment did not replay");
  } else {
    require(!result.judgment.has_value(),
            "non-affirmed lookup exposed a positive judgment");
    require(!result.affirmed(), "non-affirmed lookup reported affirmed()");
  }
}

void test_missing_and_invalid_queries_fail_closed() {
  const auto h = Type::space("H-A8.7-missing");
  const auto other = Type::space("Other-A8.7-missing");
  const auto op = Type::operator_type(h, h, "C");
  const auto other_op = Type::operator_type(other, other, "C");
  const auto a = Term::symbol("A-A8.7-missing", op);
  const auto b = Term::symbol("B-A8.7-missing", op);
  const auto unknown_type = Term::symbol("U-A8.7-unknown-type", Type::unknown());

  ProofContext empty;
  expect_status(PropertyKind::Normal, a, empty,
                property_rules::PropertyLookupStatus::Unknown);
  expect_status(PropertyKind::Normal, unknown_type, empty,
                property_rules::PropertyLookupStatus::Unknown);
  expect_status(PropertyKind::Bounded, Term::scalar("1", "C"), empty,
                property_rules::PropertyLookupStatus::Invalid);
  expect_status(PropertyKind::Bounded, Term::compose(a, Term::symbol("W-A8.7", other_op)),
                empty, property_rules::PropertyLookupStatus::Invalid);
  expect_status(PropertyKind::Restriction, Term::restriction(a, h), empty,
                property_rules::PropertyLookupStatus::Unknown);

  add_premise(empty, PropertyKind::Normal, a, PropertyStatus::Affirmed, "normal-A");
  add_premise(empty, PropertyKind::Normal, b, PropertyStatus::Affirmed, "normal-B");
  empty.add_equality({Term::compose(a, b), Term::compose(b, a), "commutes"});
  expect_status(PropertyKind::Normal, Term::compose(a, b), empty,
                property_rules::PropertyLookupStatus::Unknown);

  empty.add_hilbert_space("Hilbert-A8.7-missing-recovery");
  expect_status(PropertyKind::Normal, Term::compose(a, b), empty,
                property_rules::PropertyLookupStatus::Affirmed);
}

void test_incompatible_domains_regimes_and_untrusted_evidence_do_not_promote() {
  const auto h = Type::space("H-A8.7-boundaries");
  const auto m = Type::space("M-A8.7-boundaries");
  const auto other = Type::space("Other-A8.7-boundaries");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.7-boundaries", op);
  const auto b = Term::symbol("B-A8.7-boundaries", op);

  ProofContext incompatible;
  incompatible.add_side_condition(
      SideCondition::hilbert_space(SideConditionState::Incompatible, "not-Hilbert"));
  add_premise(incompatible, PropertyKind::Normal, a, PropertyStatus::Affirmed,
              "normal-A");
  add_premise(incompatible, PropertyKind::Normal, b, PropertyStatus::Affirmed,
              "normal-B");
  incompatible.add_equality(
      {Term::compose(a, b), Term::compose(b, a), "commutes"});
  expect_status(PropertyKind::Normal, Term::compose(a, b), incompatible,
                property_rules::PropertyLookupStatus::Unknown);

  const auto square = Term::compose(Term::adjoint(a), a);
  expect_status(PropertyKind::Positive, square, incompatible,
                property_rules::PropertyLookupStatus::Unknown);

  ProofContext banach;
  banach.add_banach_algebra("Banach-A8.7-boundaries");
  add_premise(banach, PropertyKind::Bounded, a, PropertyStatus::Affirmed,
              "bounded-A");
  expect_status(PropertyKind::Bounded, Term::adjoint(a), banach,
                property_rules::PropertyLookupStatus::Unknown);

  const auto wrong_scalar = Term::scale(Term::scalar("2", "Q"), a);
  expect_status(PropertyKind::Bounded, wrong_scalar, banach,
                property_rules::PropertyLookupStatus::Invalid);

  const auto unrelated = Term::symbol("U-A8.7-boundaries", op);
  banach.add_range_containment(unrelated, h, "range-unrelated");
  expect_status(PropertyKind::Range, a, banach,
                property_rules::PropertyLookupStatus::Unknown);

  const auto restricted = Term::restriction(a, m);
  banach.add_subspace_inclusion(m, other, "M-in-other-space");
  expect_status(PropertyKind::Restriction, restricted, banach,
                property_rules::PropertyLookupStatus::Unknown);

  ProofContext evaluator_only;
  require(evaluator_only.add_property(PropertyJudgment::evaluator_declaration(
              PropertyKind::Normal, a, PropertyStatus::Affirmed, "evaluator-only")),
          "evaluator declaration was rejected");
  require(evaluator_only.add_property(PropertyJudgment::unknown(
              PropertyKind::Bounded, a, "not-established")),
          "unknown declaration was rejected");
  expect_status(PropertyKind::Normal, a, evaluator_only,
                property_rules::PropertyLookupStatus::Unknown);
  expect_status(PropertyKind::Bounded, a, evaluator_only,
                property_rules::PropertyLookupStatus::Unknown);
}

void test_trusted_refutation_is_distinct_and_blocks_positive_lookup() {
  const auto h = Type::space("H-A8.7-conflict");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.7-conflict", op);

  ProofContext refuted;
  add_premise(refuted, PropertyKind::Normal, a, PropertyStatus::Refuted,
              "trusted-refutation");
  expect_status(PropertyKind::Normal, a, refuted,
                property_rules::PropertyLookupStatus::Conflicted);
  require(!property_rules::find(PropertyKind::Normal, a, refuted).has_value(),
          "find exposed a positive judgment for a refuted subject");

  ProofContext contradictory;
  add_premise(contradictory, PropertyKind::Normal, a, PropertyStatus::Affirmed,
              "affirmed-premise");
  add_premise(contradictory, PropertyKind::Normal, a, PropertyStatus::Refuted,
              "refuted-premise");
  expect_status(PropertyKind::Normal, a, contradictory,
                property_rules::PropertyLookupStatus::Conflicted);

  ProofContext evaluator_refutation;
  require(evaluator_refutation.add_property(PropertyJudgment::evaluator_declaration(
              PropertyKind::Normal, a, PropertyStatus::Refuted,
              "evaluator-refutation")),
          "evaluator refutation was rejected");
  expect_status(PropertyKind::Normal, a, evaluator_refutation,
                property_rules::PropertyLookupStatus::Unknown);

  expect_status(PropertyKind::Normal, nullptr, refuted,
                property_rules::PropertyLookupStatus::Invalid);
}

void test_status_changes_only_after_new_authoritative_evidence() {
  const auto h = Type::space("H-A8.7-recovery");
  const auto m = Type::space("M-A8.7-recovery");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.7-recovery", op);
  const auto b = Term::symbol("B-A8.7-recovery", op);
  const auto product = Term::compose(a, b);

  ProofContext context;
  add_premise(context, PropertyKind::Normal, a, PropertyStatus::Affirmed,
              "normal-A");
  add_premise(context, PropertyKind::Normal, b, PropertyStatus::Affirmed,
              "normal-B");
  context.add_equality({product, Term::compose(b, a), "commutes"});
  expect_status(PropertyKind::Normal, product, context,
                property_rules::PropertyLookupStatus::Unknown);
  context.add_hilbert_space("Hilbert-A8.7-recovery");
  expect_status(PropertyKind::Normal, product, context,
                property_rules::PropertyLookupStatus::Affirmed);

  const auto restricted = Term::restriction(a, m);
  expect_status(PropertyKind::Restriction, restricted, context,
                property_rules::PropertyLookupStatus::Unknown);
  context.add_subspace_inclusion(m, h, "M-in-H");
  expect_status(PropertyKind::Restriction, restricted, context,
                property_rules::PropertyLookupStatus::Affirmed);

  ProofContext bounded;
  add_premise(bounded, PropertyKind::Bounded, a, PropertyStatus::Affirmed,
              "bounded-A");
  expect_status(PropertyKind::Bounded, Term::adjoint(a), bounded,
                property_rules::PropertyLookupStatus::Unknown);
  bounded.add_banach_algebra("Banach-A8.7-recovery");
  expect_status(PropertyKind::Bounded, Term::adjoint(a), bounded,
                property_rules::PropertyLookupStatus::Unknown);
  bounded.add_hilbert_space("Hilbert-A8.7-recovery");
  expect_status(PropertyKind::Bounded, Term::adjoint(a), bounded,
                property_rules::PropertyLookupStatus::Affirmed);
}

}  // namespace

int main() {
  test_missing_and_invalid_queries_fail_closed();
  test_incompatible_domains_regimes_and_untrusted_evidence_do_not_promote();
  test_trusted_refutation_is_distinct_and_blocks_positive_lookup();
  test_status_changes_only_after_new_authoritative_evidence();
}
