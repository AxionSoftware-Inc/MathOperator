#include "opforge/v4a/property_rules.hpp"

#include <cassert>
#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::property;
using namespace opforge::v4a::proof;
namespace property_rules = opforge::v4a::property_rules;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A8.2 test failure: " << message << "\n";
  std::abort();
}

TermPtr product(const TermPtr& left, const TermPtr& right) {
  return Term::compose(left, right);
}

void add_commutation(ProofContext& context, const TermPtr& left, const TermPtr& right,
                     const std::string& label) {
  context.add_equality({product(left, right), product(right, left), label});
}

void test_explicit_judgments_and_evaluator_boundary() {
  const auto h = Type::space("H-A8-explicit");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-explicit", op);

  ProofContext context;
  const auto normal = PropertyJudgment::premise(
      PropertyKind::Normal, a, PropertyStatus::Affirmed, "premise:normal");
  require(context.add_property(normal), "normal premise was rejected");
  const auto found = property_rules::find(PropertyKind::Normal, a, context);
  require(found.has_value(), "explicit normal premise was not found");
  require(found->canonical() == normal.canonical(), "explicit normal premise changed");
  require(property_rules::replay(*found, context), "explicit normal premise replay failed");

  const auto evaluator = PropertyJudgment::evaluator_declaration(
      PropertyKind::SelfAdjoint, a, PropertyStatus::Affirmed, "evaluator-only");
  require(context.add_property(evaluator), "evaluator declaration was rejected");
  require(!property_rules::find(PropertyKind::SelfAdjoint, a, context).has_value(),
          "evaluator declaration was treated as authoritative");
  require(!property_rules::replay(evaluator, context), "evaluator declaration replayed");
  require(!prove({Term::adjoint(a), a, "evaluator-cannot-prove"}, context).proved(),
          "evaluator declaration produced a proof");
}

void test_self_adjoint_normal_and_adjoint_closure() {
  const auto h = Type::space("H-A8-adjoint");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-adjoint", op);
  ProofContext context;
  const auto self_adjoint = PropertyJudgment::premise(
      PropertyKind::SelfAdjoint, a, PropertyStatus::Affirmed, "premise:self-adjoint");
  require(context.add_property(self_adjoint), "self-adjoint premise was rejected");

  const auto normal = property_rules::find(PropertyKind::Normal, a, context);
  require(normal.has_value(), "self-adjoint did not derive normality");
  require(normal->provenance == PropertyProvenance::Derived,
          "normality did not carry derived provenance");
  require(normal->derivation_rule == "self-adjoint-implies-normal",
          "unexpected self-adjoint to normal rule");
  require(property_rules::replay(*normal, context), "derived normality replay failed");
  auto tampered = *normal;
  tampered.derivation_rule = "tampered-rule";
  require(!property_rules::replay(tampered, context), "tampered normality replayed");

  const auto self_adjoint_proof = prove({Term::adjoint(a), a, "explicit-self-adjoint"}, context);
  require(self_adjoint_proof.proved(), "explicit self-adjoint premise did not prove goal");
  require(replay(self_adjoint_proof.certificate, context),
          "explicit self-adjoint proof replay failed");

  const auto adjoint = Term::adjoint(a);
  const auto adjoint_normal = property_rules::find(PropertyKind::Normal, adjoint, context);
  require(adjoint_normal.has_value(), "adjoint normality was not derived");
  require(adjoint_normal->derivation_rule == "adjoint-preserves-normality",
          "unexpected adjoint normality rule");
  require(property_rules::replay(*adjoint_normal, context),
          "adjoint normality replay failed");

  const auto adjoint_self = property_rules::find(PropertyKind::SelfAdjoint, adjoint, context);
  require(adjoint_self.has_value(), "adjoint self-adjointness was not derived");
  require(adjoint_self->derivation_rule == "adjoint-preserves-self-adjoint",
          "unexpected adjoint self-adjoint rule");
  require(property_rules::replay(*adjoint_self, context),
          "adjoint self-adjointness replay failed");
}

void test_recursive_normality_and_self_adjoint_property() {
  const auto h = Type::space("H-A8-recursive");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-recursive", op);
  const auto b = Term::symbol("B-A8-recursive", op);
  const auto product_ab = product(a, b);
  ProofContext context;
  context.add_hilbert_space("Hilbert-regime");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Normal, a, PropertyStatus::Affirmed, "normal-A")),
          "normal A premise was rejected");
  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Normal, b, PropertyStatus::Affirmed, "normal-B")),
          "normal B premise was rejected");
  add_commutation(context, a, b, "AB-BA");

  const auto normal_product = property_rules::find(PropertyKind::Normal, product_ab, context);
  require(normal_product.has_value(), "commuting product normality was not derived");
  require(normal_product->derivation_rule == "commuting-normal-composition",
          "unexpected commuting product rule");
  require(property_rules::replay(*normal_product, context),
          "commuting product normality replay failed");
  const auto target = Equality{product(Term::adjoint(product_ab), product_ab),
                               product(product_ab, Term::adjoint(product_ab)),
                               "normal-product"};
  const auto product_proof = prove(target, context);
  require(product_proof.proved(), "normal product proof was not accepted");
  require(replay(product_proof.certificate, context), "normal product proof replay failed");

  context.add_equality({product(a, a), a, "A-idempotent"});
  const auto self_adjoint_a = property_rules::find(PropertyKind::SelfAdjoint, a, context);
  require(self_adjoint_a.has_value(), "normal idempotent did not derive self-adjointness");
  require(self_adjoint_a->derivation_rule == "normal-idempotent-self-adjoint",
          "unexpected normal idempotent rule");
  require(property_rules::replay(*self_adjoint_a, context),
          "normal idempotent replay failed");
  const auto self_adjoint_proof = prove({Term::adjoint(a), a, "self-adjoint"}, context);
  require(self_adjoint_proof.proved(), "normal idempotent proof was not accepted");
  require(replay(self_adjoint_proof.certificate, context),
          "normal idempotent proof replay failed");
}

void test_positive_and_negative_boundaries() {
  const auto h = Type::space("H-A8-positive");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-positive", op);
  ProofContext context;
  context.add_hilbert_space("Hilbert-regime");

  const auto positive = PropertyJudgment::premise(
      PropertyKind::Positive, a, PropertyStatus::Affirmed, "premise:positive");
  require(context.add_property(positive), "positive premise was rejected");
  const auto adjoint_positive = property_rules::find(PropertyKind::Positive, Term::adjoint(a), context);
  require(adjoint_positive.has_value(), "adjoint positivity was not derived");
  require(adjoint_positive->derivation_rule == "adjoint-preserves-positive",
          "unexpected adjoint positivity rule");
  require(property_rules::replay(*adjoint_positive, context),
          "adjoint positivity replay failed");

  const auto square = product(Term::adjoint(a), a);
  const auto square_positive = property_rules::find(PropertyKind::Positive, square, context);
  require(square_positive.has_value(), "A* A positivity was not derived");
  require(square_positive->derivation_rule == "adjoint-product-positive",
          "unexpected A* A positivity rule");
  require(property_rules::replay(*square_positive, context),
          "A* A positivity replay failed");

  const auto arbitrary = Term::symbol("B-A8-not-positive", op);
  require(!property_rules::find(PropertyKind::Positive, arbitrary, context).has_value(),
          "arbitrary operator was incorrectly marked positive");

  ProofContext wrong_regime;
  wrong_regime.add_side_condition(SideCondition::hilbert_space(
      SideConditionState::Incompatible, "not-Hilbert"));
  require(wrong_regime.add_property(PropertyJudgment::premise(
              PropertyKind::Normal, a, PropertyStatus::Affirmed, "normal-A")),
          "wrong-regime normal A premise was rejected");
  require(wrong_regime.add_property(PropertyJudgment::premise(
              PropertyKind::Normal, arbitrary, PropertyStatus::Affirmed, "normal-B")),
          "wrong-regime normal B premise was rejected");
  add_commutation(wrong_regime, a, arbitrary, "commutes");
  require(!property_rules::find(PropertyKind::Normal, square, wrong_regime).has_value(),
          "incompatible Hilbert regime enabled normal closure");
}

}  // namespace

int main() {
  test_explicit_judgments_and_evaluator_boundary();
  test_self_adjoint_normal_and_adjoint_closure();
  test_recursive_normality_and_self_adjoint_property();
  test_positive_and_negative_boundaries();
}
