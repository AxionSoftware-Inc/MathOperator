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
  std::cerr << "A8.4 test failure: " << message << "\n";
  std::abort();
}

TermPtr product(const TermPtr& left, const TermPtr& right) {
  return Term::compose(left, right);
}

bool has_dependency(const PropertyJudgment& judgment, const std::string& fragment) {
  for (const auto& dependency : judgment.dependencies) {
    if (dependency.find(fragment) != std::string::npos) return true;
  }
  return false;
}

void expect_bounded(const TermPtr& term, const ProofContext& context, const char* rule) {
  const auto result = property_rules::find(PropertyKind::Bounded, term, context);
  if (!result) {
    std::cerr << "A8.4 missing boundedness subject="
              << (term ? term->canonical() : "null") << " expected-rule=" << rule << "\n";
    std::abort();
  }
  require(result->derivation_rule == rule || result->provenance == PropertyProvenance::Premise,
          "unexpected boundedness derivation rule");
  require(property_rules::replay(*result, context), "boundedness judgment replay failed");
  if (result->provenance == PropertyProvenance::Derived &&
      std::string(rule) != "canonical-bounded-operator")
    require(has_dependency(*result, "side("), "derived boundedness omitted regime dependency");
}

void test_hilbert_closes_bounded_operator_constructors() {
  const auto h = Type::space("H-A8.4-hilbert");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.4-hilbert", op);
  const auto b = Term::symbol("B-A8.4-hilbert", op);
  ProofContext context;
  context.add_hilbert_space("Hilbert-A8.4");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, a, PropertyStatus::Affirmed, "bounded-A")),
          "bounded A premise was rejected");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, b, PropertyStatus::Affirmed, "bounded-B")),
          "bounded B premise was rejected");

  expect_bounded(Term::add(a, b), context, "bounded-addition-closure");
  expect_bounded(product(a, b), context, "bounded-composition-closure");
  expect_bounded(Term::commutator(a, b), context, "bounded-commutator-closure");
  expect_bounded(Term::scale(Term::scalar("2", "C"), a), context,
                 "bounded-scalar-multiplication-closure");
  expect_bounded(Term::adjoint(a), context, "hilbert-adjoint-preserves-bounded");
}

void test_banach_closure_does_not_leak_into_hilbert_only_rules() {
  const auto h = Type::space("H-A8.4-banach");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.4-banach", op);
  const auto b = Term::symbol("B-A8.4-banach", op);
  ProofContext context;
  context.add_banach_algebra("Banach-A8.4");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, a, PropertyStatus::Affirmed, "bounded-A")),
          "Banach bounded A premise was rejected");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, b, PropertyStatus::Affirmed, "bounded-B")),
          "Banach bounded B premise was rejected");

  expect_bounded(Term::add(a, b), context, "bounded-addition-closure");
  expect_bounded(product(a, b), context, "bounded-composition-closure");
  expect_bounded(Term::commutator(a, b), context, "bounded-commutator-closure");
  expect_bounded(Term::scale(Term::scalar("-3", "C"), a), context,
                 "bounded-scalar-multiplication-closure");
  require(!property_rules::find(PropertyKind::Bounded, Term::adjoint(a), context).has_value(),
          "Banach-only context enabled Hilbert adjoint boundedness");
}

void test_missing_incompatible_and_untrusted_regimes_fail_closed() {
  const auto h = Type::space("H-A8.4-negative");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.4-negative", op);
  const auto b = Term::symbol("B-A8.4-negative", op);
  const auto sum = Term::add(a, b);

  ProofContext missing;
  require(missing.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, a, PropertyStatus::Affirmed, "bounded-A")),
          "missing-regime bounded A premise was rejected");
  require(missing.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, b, PropertyStatus::Affirmed, "bounded-B")),
          "missing-regime bounded B premise was rejected");
  require(!property_rules::find(PropertyKind::Bounded, sum, missing).has_value(),
          "bounded closure was derived without a regime");

  ProofContext incompatible;
  incompatible.add_side_condition(
      SideCondition::hilbert_space(SideConditionState::Incompatible, "not-Hilbert"));
  incompatible.add_side_condition(
      SideCondition::banach_algebra(SideConditionState::Incompatible, "not-Banach"));
  require(incompatible.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, a, PropertyStatus::Affirmed, "bounded-A")),
          "incompatible-regime bounded A premise was rejected");
  require(incompatible.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, b, PropertyStatus::Affirmed, "bounded-B")),
          "incompatible-regime bounded B premise was rejected");
  require(!property_rules::find(PropertyKind::Bounded, sum, incompatible).has_value(),
          "incompatible regimes enabled bounded closure");

  ProofContext evaluator_only;
  evaluator_only.add_hilbert_space("Hilbert-untrusted-control");
  require(evaluator_only.add_property(PropertyJudgment::evaluator_declaration(
              PropertyKind::Bounded, a, PropertyStatus::Affirmed, "evaluator-only")),
          "evaluator bounded declaration was rejected");
  require(evaluator_only.add_property(PropertyJudgment::evaluator_declaration(
              PropertyKind::Bounded, b, PropertyStatus::Affirmed, "evaluator-only")),
          "second evaluator bounded declaration was rejected");
  require(!property_rules::find(PropertyKind::Bounded, sum, evaluator_only).has_value(),
          "evaluator-only boundedness was used as proof evidence");

  const auto wrong_scalar = Term::scale(Term::scalar("2", "Q"), a);
  require(infer_type(wrong_scalar).status == TypeStatus::Invalid,
          "wrong scalar field was accepted by the type layer");
  require(!property_rules::find(PropertyKind::Bounded, wrong_scalar, missing).has_value(),
          "wrong scalar-field term received a boundedness judgment");
}

void test_canonical_and_inverse_boundedness() {
  const auto h = Type::space("H-A8.4-inverse");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.4-inverse", op);
  const auto inverse = Term::inverse(a);

  ProofContext canonical;
  expect_bounded(Term::zero(op), canonical, "canonical-bounded-operator");
  expect_bounded(Term::identity(h, "C"), canonical, "canonical-bounded-operator");

  ProofContext context;
  context.add_banach_algebra("Banach-inverse-A8.4");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Bounded, a, PropertyStatus::Affirmed, "bounded-invertible-A")),
          "bounded invertible premise was rejected");
  context.add_invertible(a, "invertible-A");
  expect_bounded(inverse, context, "bounded-inverse-of-bounded-invertible");

  auto stale = context;
  stale.facts.clear();
  stale.side_conditions.clear();
  stale.banach_algebra = false;
  stale.refresh_id();
  require(!property_rules::replay(
              *property_rules::find(PropertyKind::Bounded, inverse, context), stale),
          "bounded inverse replay survived removal of regime and invertibility evidence");
}

void test_isometry_boundedness_requires_hilbert_regime() {
  const auto h = Type::space("H-A8.4-isometry");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.4-isometry", op);
  const auto isometry_fact =
      Equality{product(Term::adjoint(a), a), Term::identity(h, "C"), "isometry-A"};

  ProofContext no_hilbert;
  no_hilbert.add_equality(isometry_fact);
  require(property_rules::find(PropertyKind::Isometric, a, no_hilbert).has_value(),
          "isometry equality premise was not recognized");
  require(!property_rules::find(PropertyKind::Bounded, a, no_hilbert).has_value(),
          "isometry was marked bounded without Hilbert regime");

  no_hilbert.add_hilbert_space("Hilbert-isometry-A8.4");
  expect_bounded(a, no_hilbert, "hilbert-isometry-is-bounded");
}

}  // namespace

int main() {
  test_hilbert_closes_bounded_operator_constructors();
  test_banach_closure_does_not_leak_into_hilbert_only_rules();
  test_missing_incompatible_and_untrusted_regimes_fail_closed();
  test_canonical_and_inverse_boundedness();
  test_isometry_boundedness_requires_hilbert_regime();
}
