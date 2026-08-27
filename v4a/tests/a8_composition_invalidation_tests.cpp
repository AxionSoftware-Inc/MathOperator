#include "opforge/v4a/property_rules.hpp"

#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::property;
using namespace opforge::v4a::proof;
namespace property_rules = opforge::v4a::property_rules;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A8.6 test failure: " << message << "\n";
  std::abort();
}

TermPtr compose(const TermPtr& outer, const TermPtr& inner) {
  return Term::compose(outer, inner);
}

void add_premise(ProofContext& context, PropertyKind kind, const TermPtr& term,
                 const char* evidence) {
  require(context.add_property(PropertyJudgment::premise(
              kind, term, PropertyStatus::Affirmed, evidence)),
          "property premise was rejected");
}

void add_space_premise(ProofContext& context, PropertyKind kind, const TermPtr& term,
                       const Type& space, const char* evidence) {
  require(context.add_property(PropertyJudgment::premise_on_space(
              kind, term, space, PropertyStatus::Affirmed, evidence)),
          "space-bearing property premise was rejected");
}

void expect_rule(PropertyKind kind, const TermPtr& term, const ProofContext& context,
                 const char* rule) {
  const auto result = property_rules::find(kind, term, context);
  if (!result) {
    std::cerr << "A8.6 missing property subject="
              << (term ? term->canonical() : "null") << " expected-rule=" << rule << "\n";
    std::abort();
  }
  require(result->derivation_rule == rule || result->provenance == PropertyProvenance::Premise,
          "unexpected property composition rule");
  require(property_rules::replay(*result, context), "composed property replay failed");
}

void test_generic_composition_closure() {
  const auto h = Type::space("H-A8.6-composition");
  const auto m = Type::space("M-A8.6-composition");
  const auto op = Type::operator_type(h, h, "C");
  const auto outer = Term::symbol("A-A8.6-composition", op);
  const auto inner = Term::symbol("B-A8.6-composition", op);
  const auto product = compose(outer, inner);
  ProofContext context;
  context.add_hilbert_space("Hilbert-A8.6-composition");

  add_premise(context, PropertyKind::SelfAdjoint, outer, "self-adjoint-A");
  add_premise(context, PropertyKind::SelfAdjoint, inner, "self-adjoint-B");
  expect_rule(PropertyKind::SelfAdjoint, Term::add(outer, inner), context,
              "self-adjoint-addition-closure");

  add_premise(context, PropertyKind::Positive, outer, "positive-A");
  add_premise(context, PropertyKind::Positive, inner, "positive-B");
  expect_rule(PropertyKind::Positive, Term::add(outer, inner), context,
              "positive-addition-closure");

  add_premise(context, PropertyKind::Isometric, outer, "isometric-A");
  add_premise(context, PropertyKind::Isometric, inner, "isometric-B");
  expect_rule(PropertyKind::Isometric, product, context,
              "hilbert-isometric-composition-closure");

  add_premise(context, PropertyKind::Unitary, outer, "unitary-A");
  add_premise(context, PropertyKind::Unitary, inner, "unitary-B");
  expect_rule(PropertyKind::Unitary, product, context, "unitary-composition-closure");

  add_premise(context, PropertyKind::Injective, outer, "injective-A");
  add_premise(context, PropertyKind::Injective, inner, "injective-B");
  expect_rule(PropertyKind::Injective, product, context, "injective-composition-closure");

  add_premise(context, PropertyKind::Surjective, outer, "surjective-A");
  add_premise(context, PropertyKind::Surjective, inner, "surjective-B");
  expect_rule(PropertyKind::Surjective, product, context, "surjective-composition-closure");

  add_premise(context, PropertyKind::Invertible, outer, "invertible-A");
  add_premise(context, PropertyKind::Invertible, inner, "invertible-B");
  expect_rule(PropertyKind::Invertible, product, context, "invertible-composition-closure");

  const auto invariant_outer = Term::symbol("S-A8.6-composition", op);
  const auto invariant_inner = Term::symbol("R-A8.6-composition", op);
  const auto invariant_product = compose(invariant_outer, invariant_inner);
  ProofContext invariant_context;
  invariant_context.add_invariant_subspace(invariant_outer, m, "S-preserves-M");
  invariant_context.add_invariant_subspace(invariant_inner, m, "R-preserves-M");
  const auto invariant = property_rules::find(
      PropertyKind::InvariantSubspace, invariant_product, invariant_context);
  require(invariant.has_value(), "invariant-subspace composition was not derived");
  require(invariant->derivation_rule == "invariant-subspace-composition-closure",
          "unexpected invariant-subspace composition rule");
  require(invariant->related_space.has_value() && *invariant->related_space == m,
          "invariant-subspace composition lost its space");
  require(property_rules::replay(*invariant, invariant_context),
          "invariant-subspace composition replay failed");
}

void test_contradiction_invalidates_direct_and_composed_judgments() {
  const auto h = Type::space("H-A8.6-invalidation");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.6-invalidation", op);
  const auto b = Term::symbol("B-A8.6-invalidation", op);
  const auto product = compose(a, b);
  ProofContext context;
  context.add_hilbert_space("Hilbert-A8.6-invalidation");
  add_premise(context, PropertyKind::Normal, a, "normal-A");
  add_premise(context, PropertyKind::Normal, b, "normal-B");
  context.add_equality({compose(a, b), compose(b, a), "commutation-AB"});

  const auto normal_product = property_rules::find(PropertyKind::Normal, product, context);
  require(normal_product.has_value(), "normal composition was not derived before invalidation");
  require(property_rules::replay(*normal_product, context),
          "normal composition did not replay before invalidation");

  require(context.add_property(PropertyJudgment::premise(
              PropertyKind::Normal, a, PropertyStatus::Refuted, "refuted-normal-A")),
          "refuted normal premise was rejected");
  require(!property_rules::find(PropertyKind::Normal, a, context).has_value(),
          "contradictory direct normality remained trusted");
  require(!property_rules::find(PropertyKind::Normal, product, context).has_value(),
          "contradictory child normality remained trusted in composition");
  require(!property_rules::replay(*normal_product, context),
          "stale normal composition replayed after contradiction");

  ProofContext evaluator_control;
  add_premise(evaluator_control, PropertyKind::Normal, a, "normal-premise");
  require(evaluator_control.add_property(PropertyJudgment::evaluator_declaration(
              PropertyKind::Normal, a, PropertyStatus::Refuted, "evaluator-refutation")),
          "evaluator refutation was rejected");
  require(property_rules::find(PropertyKind::Normal, a, evaluator_control).has_value(),
          "evaluator-only refutation invalidated trusted premise");
}

void test_derived_cache_and_space_composition_invalidate() {
  const auto h = Type::space("H-A8.6-cache");
  const auto m = Type::space("M-A8.6-cache");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8.6-cache", op);
  const auto b = Term::symbol("B-A8.6-cache", op);
  const auto product = compose(a, b);

  ProofContext forged;
  const auto fake = PropertyJudgment::derived(
      PropertyKind::Normal, a, PropertyStatus::Affirmed, "forged-cache-entry");
  require(forged.add_property(fake), "derived cache entry was rejected unexpectedly");
  require(!property_rules::find(PropertyKind::Normal, a, forged).has_value(),
          "unreplayable derived cache entry became trusted");
  require(!property_rules::replay(fake, forged), "unreplayable derived cache entry replayed");

  ProofContext context;
  context.add_invariant_subspace(a, m, "A-preserves-M");
  context.add_invariant_subspace(b, m, "B-preserves-M");
  const auto invariant = property_rules::find(PropertyKind::InvariantSubspace, product, context);
  require(invariant.has_value(), "invariant composition was not created for cache test");
  context.add_space_relation(SpaceRelation::invariant_subspace(
      a, m, SideConditionState::Incompatible, "A-no-longer-preserves-M"));
  require(!property_rules::find(PropertyKind::InvariantSubspace, product, context).has_value(),
          "incompatible invariant premise did not invalidate composition");
  require(!property_rules::replay(*invariant, context),
          "stale invariant composition replayed after contradiction");

  ProofContext space_conflict;
  add_space_premise(space_conflict, PropertyKind::Range, a, m, "range-premise");
  require(space_conflict.add_property(PropertyJudgment::premise_on_space(
              PropertyKind::Range, a, m, PropertyStatus::Refuted, "range-refuted")),
          "refuted range premise was rejected");
  require(!property_rules::find(PropertyKind::Range, a, space_conflict).has_value(),
          "contradictory range judgments remained trusted");
}

}  // namespace

int main() {
  test_generic_composition_closure();
  test_contradiction_invalidates_direct_and_composed_judgments();
  test_derived_cache_and_space_composition_invalidate();
}
