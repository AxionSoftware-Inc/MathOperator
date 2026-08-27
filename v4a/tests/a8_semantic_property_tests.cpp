#include "opforge/v4a/property_rules.hpp"

#include <cassert>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::property;
using namespace opforge::v4a::proof;
namespace property_rules = opforge::v4a::property_rules;

namespace {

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
  assert(context.add_property(normal));
  const auto found = property_rules::find(PropertyKind::Normal, a, context);
  assert(found.has_value());
  assert(found->canonical() == normal.canonical());
  assert(property_rules::replay(*found, context));

  const auto evaluator = PropertyJudgment::evaluator_declaration(
      PropertyKind::SelfAdjoint, a, PropertyStatus::Affirmed, "evaluator-only");
  assert(context.add_property(evaluator));
  assert(!property_rules::find(PropertyKind::SelfAdjoint, a, context).has_value());
  assert(!property_rules::replay(evaluator, context));
  assert(!prove({Term::adjoint(a), a, "evaluator-cannot-prove"}, context).proved());
}

void test_self_adjoint_normal_and_adjoint_closure() {
  const auto h = Type::space("H-A8-adjoint");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-adjoint", op);
  ProofContext context;
  const auto self_adjoint = PropertyJudgment::premise(
      PropertyKind::SelfAdjoint, a, PropertyStatus::Affirmed, "premise:self-adjoint");
  assert(context.add_property(self_adjoint));

  const auto normal = property_rules::find(PropertyKind::Normal, a, context);
  assert(normal.has_value());
  assert(normal->provenance == PropertyProvenance::Derived);
  assert(normal->derivation_rule == "self-adjoint-implies-normal");
  assert(property_rules::replay(*normal, context));
  auto tampered = *normal;
  tampered.derivation_rule = "tampered-rule";
  assert(!property_rules::replay(tampered, context));

  const auto self_adjoint_proof = prove({Term::adjoint(a), a, "explicit-self-adjoint"}, context);
  assert(self_adjoint_proof.proved());
  assert(replay(self_adjoint_proof.certificate, context));

  const auto adjoint = Term::adjoint(a);
  const auto adjoint_normal = property_rules::find(PropertyKind::Normal, adjoint, context);
  assert(adjoint_normal.has_value());
  assert(adjoint_normal->derivation_rule == "adjoint-preserves-normality");
  assert(property_rules::replay(*adjoint_normal, context));

  const auto adjoint_self = property_rules::find(PropertyKind::SelfAdjoint, adjoint, context);
  assert(adjoint_self.has_value());
  assert(adjoint_self->derivation_rule == "adjoint-preserves-self-adjoint");
  assert(property_rules::replay(*adjoint_self, context));
}

void test_recursive_normality_and_self_adjoint_property() {
  const auto h = Type::space("H-A8-recursive");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-recursive", op);
  const auto b = Term::symbol("B-A8-recursive", op);
  const auto product_ab = product(a, b);
  ProofContext context;
  context.add_hilbert_space("Hilbert-regime");
  assert(context.add_property(PropertyJudgment::premise(
      PropertyKind::Normal, a, PropertyStatus::Affirmed, "normal-A")));
  assert(context.add_property(PropertyJudgment::premise(
      PropertyKind::Normal, b, PropertyStatus::Affirmed, "normal-B")));
  add_commutation(context, a, b, "AB-BA");

  const auto normal_product = property_rules::find(PropertyKind::Normal, product_ab, context);
  assert(normal_product.has_value());
  assert(normal_product->derivation_rule == "commuting-normal-composition");
  assert(property_rules::replay(*normal_product, context));
  const auto target = Equality{Term::adjoint(product_ab), product_ab, "normal-product"};
  const auto product_proof = prove(target, context);
  assert(product_proof.proved());
  assert(replay(product_proof.certificate, context));

  context.add_equality({product(a, a), a, "A-idempotent"});
  const auto self_adjoint_a = property_rules::find(PropertyKind::SelfAdjoint, a, context);
  assert(self_adjoint_a.has_value());
  assert(self_adjoint_a->derivation_rule == "normal-idempotent-self-adjoint");
  assert(property_rules::replay(*self_adjoint_a, context));
  const auto self_adjoint_proof = prove({Term::adjoint(a), a, "self-adjoint"}, context);
  assert(self_adjoint_proof.proved());
  assert(replay(self_adjoint_proof.certificate, context));
}

void test_positive_and_negative_boundaries() {
  const auto h = Type::space("H-A8-positive");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-positive", op);
  ProofContext context;
  context.add_hilbert_space("Hilbert-regime");

  const auto positive = PropertyJudgment::premise(
      PropertyKind::Positive, a, PropertyStatus::Affirmed, "premise:positive");
  assert(context.add_property(positive));
  const auto adjoint_positive = property_rules::find(PropertyKind::Positive, Term::adjoint(a), context);
  assert(adjoint_positive.has_value());
  assert(adjoint_positive->derivation_rule == "adjoint-preserves-positive");
  assert(property_rules::replay(*adjoint_positive, context));

  const auto square = product(Term::adjoint(a), a);
  const auto square_positive = property_rules::find(PropertyKind::Positive, square, context);
  assert(square_positive.has_value());
  assert(square_positive->derivation_rule == "adjoint-product-positive");
  assert(property_rules::replay(*square_positive, context));

  const auto arbitrary = Term::symbol("B-A8-not-positive", op);
  assert(!property_rules::find(PropertyKind::Positive, arbitrary, context).has_value());

  ProofContext wrong_regime;
  wrong_regime.add_side_condition(SideCondition::hilbert_space(
      SideConditionState::Incompatible, "not-Hilbert"));
  assert(wrong_regime.add_property(PropertyJudgment::premise(
      PropertyKind::Normal, a, PropertyStatus::Affirmed, "normal-A")));
  assert(wrong_regime.add_property(PropertyJudgment::premise(
      PropertyKind::Normal, arbitrary, PropertyStatus::Affirmed, "normal-B")));
  add_commutation(wrong_regime, a, arbitrary, "commutes");
  assert(!property_rules::find(PropertyKind::Normal, square, wrong_regime).has_value());
}

}  // namespace

int main() {
  test_explicit_judgments_and_evaluator_boundary();
  test_self_adjoint_normal_and_adjoint_closure();
  test_recursive_normality_and_self_adjoint_property();
  test_positive_and_negative_boundaries();
}
