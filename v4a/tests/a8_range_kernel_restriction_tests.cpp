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
  std::cerr << "A8.5 test failure: " << message << "\n";
  std::abort();
}

void expect_property(PropertyKind kind, const TermPtr& term, const ProofContext& context,
                     PropertyKind expected_kind, const Type& related_space,
                     const char* rule) {
  const auto result = property_rules::find(kind, term, context);
  if (!result) {
    std::cerr << "A8.5 missing property subject="
              << (term ? term->canonical() : "null") << " expected-rule=" << rule << "\n";
    std::abort();
  }
  require(result->kind == expected_kind, "unexpected property kind");
  require(result->related_space.has_value(), "space-bearing judgment omitted related space");
  require(*result->related_space == related_space, "space-bearing judgment changed related space");
  require(result->provenance == PropertyProvenance::Premise ||
              result->derivation_rule == rule,
          "unexpected property derivation rule");
  require(property_rules::replay(*result, context), "space-bearing property replay failed");
}

void test_restriction_constructor_is_typed_but_contextually_guarded() {
  const auto h = Type::space("H-A8.5-restriction");
  const auto m = Type::space("M-A8.5-restriction");
  const auto op = Type::operator_type(h, h, "C");
  const auto t = Term::symbol("T-A8.5-restriction", op);
  const auto restricted = Term::restriction(t, m);
  const auto restricted_type = infer_type(restricted);

  require(restricted_type.status == TypeStatus::Valid,
          "well-formed restriction was not typed");
  require(restricted_type.type.is_operator(), "restriction did not produce an operator type");
  require(restricted_type.type.domain() == m, "restriction domain is not the selected subspace");
  require(restricted_type.type.codomain() == h,
          "restriction codomain changed the original codomain");

  const auto malformed = Term::restriction(t, Type::unknown());
  require(infer_type(malformed).status != TypeStatus::Valid,
          "restriction with unknown subspace was accepted");
  require(infer_type(Term::restriction(Term::scalar("1", "C"), m)).status ==
              TypeStatus::Invalid,
          "scalar restriction child was accepted");

  ProofContext missing;
  require(!property_rules::find(PropertyKind::Restriction, restricted, missing).has_value(),
          "restriction property was derived without subspace inclusion evidence");
  missing.add_subspace_inclusion(m, h, "M-in-H");
  const auto result = property_rules::find(PropertyKind::Restriction, restricted, missing);
  require(result.has_value(), "restriction property was not derived from inclusion evidence");
  require(result->derivation_rule == "restriction-from-explicit-inclusion",
          "unexpected explicit-inclusion restriction rule");
  require(result->related_space.has_value() && *result->related_space == m,
          "restriction judgment lost its subspace");
  require(property_rules::replay(*result, missing), "restriction replay failed");
}

void test_range_kernel_and_invariant_relations_are_structured() {
  const auto h = Type::space("H-A8.5-properties");
  const auto r = Type::space("R-A8.5-range");
  const auto k = Type::space("K-A8.5-kernel");
  const auto op = Type::operator_type(h, h, "C");
  const auto t = Term::symbol("T-A8.5-properties", op);
  ProofContext context;
  context.add_range_containment(t, r, "range-T-in-R");
  context.add_kernel_equality(t, k, "kernel-T-equals-K");
  context.add_invariant_subspace(t, k, "T-preserves-K");

  expect_property(PropertyKind::Range, t, context, PropertyKind::Range, r,
                  "range-T-in-R");
  expect_property(PropertyKind::Kernel, t, context, PropertyKind::Kernel, k,
                  "kernel-T-equals-K");
  expect_property(PropertyKind::InvariantSubspace, t, context,
                  PropertyKind::InvariantSubspace, k, "T-preserves-K");

  require(!property_rules::find(PropertyKind::Range,
                                Term::symbol("U-A8.5-unrelated", op), context)
               .has_value(),
          "range relation leaked to an unrelated operator");

  const auto direct = Term::symbol("S-A8.5-direct", op);
  ProofContext direct_context;
  require(direct_context.add_property(PropertyJudgment::premise_on_space(
              PropertyKind::Range, direct, r, PropertyStatus::Affirmed,
              "direct-range-premise")),
          "direct space-bearing range premise was rejected");
  expect_property(PropertyKind::Range, direct, direct_context, PropertyKind::Range, r,
                  "direct-range-premise");
}

void test_invariant_restriction_route_and_stale_evidence() {
  const auto h = Type::space("H-A8.5-invariant");
  const auto m = Type::space("M-A8.5-invariant");
  const auto op = Type::operator_type(h, h, "C");
  const auto t = Term::symbol("T-A8.5-invariant", op);
  const auto restricted = Term::restriction(t, m);
  ProofContext context;
  context.add_subspace_inclusion(m, h, "M-in-H");

  const auto inclusion_only = property_rules::find(PropertyKind::Restriction, restricted, context);
  require(inclusion_only.has_value(), "inclusion-only restriction was not recognized");
  require(inclusion_only->derivation_rule == "restriction-from-explicit-inclusion",
          "inclusion-only route used an invariant rule");

  context.add_invariant_subspace(t, m, "T-preserves-M");
  require(!property_rules::replay(*inclusion_only, context),
          "stale inclusion-only restriction replayed after evidence changed");
  const auto invariant_restriction =
      property_rules::find(PropertyKind::Restriction, restricted, context);
  require(invariant_restriction.has_value(), "invariant restriction was not derived");
  require(invariant_restriction->derivation_rule == "restriction-to-invariant-subspace",
          "invariant restriction used the generic inclusion rule");
  require(property_rules::replay(*invariant_restriction, context),
          "invariant restriction replay failed");
}

void test_missing_incompatible_and_untrusted_space_evidence_fails_closed() {
  const auto h = Type::space("H-A8.5-negative");
  const auto m = Type::space("M-A8.5-negative");
  const auto op = Type::operator_type(h, h, "C");
  const auto t = Term::symbol("T-A8.5-negative", op);
  const auto restricted = Term::restriction(t, m);

  const auto malformed =
      PropertyJudgment::premise(PropertyKind::Range, t, PropertyStatus::Affirmed, "missing-target-space");
  require(!malformed.valid(), "range judgment without a target space was accepted");

  ProofContext evaluator_only;
  require(evaluator_only.add_property(PropertyJudgment::evaluator_declaration_on_space(
              PropertyKind::Range, t, m, PropertyStatus::Affirmed, "evaluator-range")),
          "evaluator range declaration was rejected");
  require(!property_rules::find(PropertyKind::Range, t, evaluator_only).has_value(),
          "evaluator-only range declaration became proof evidence");
  require(evaluator_only.add_property(PropertyJudgment::unknown_on_space(
              PropertyKind::Kernel, t, m, "kernel-unknown")),
          "unknown kernel judgment was rejected");
  require(!property_rules::find(PropertyKind::Kernel, t, evaluator_only).has_value(),
          "unknown kernel judgment became proof evidence");

  const auto w = Type::space("W-A8.5-rectangular");
  const auto rectangular =
      Term::symbol("A-A8.5-rectangular", Type::operator_type(h, w, "C"));
  ProofContext invalid_invariant;
  invalid_invariant.add_invariant_subspace(rectangular, m, "not-an-endomorphism");
  require(!property_rules::find(PropertyKind::InvariantSubspace, rectangular,
                                invalid_invariant)
               .has_value(),
          "rectangular map was marked as preserving an invariant subspace");

  ProofContext incompatible;
  incompatible.add_space_relation(SpaceRelation::inclusion(
      m, h, SideConditionState::Incompatible, "M-not-in-H"));
  require(!property_rules::find(PropertyKind::Restriction, restricted, incompatible).has_value(),
          "incompatible inclusion enabled restriction");

  ProofContext explicit_missing;
  explicit_missing.add_space_relation(SpaceRelation::inclusion(
      m, h, SideConditionState::Missing, "M-in-H-not-established"));
  require(!property_rules::find(PropertyKind::Restriction, restricted, explicit_missing)
               .has_value(),
          "explicitly missing inclusion enabled restriction");

  ProofContext wrong_ambient;
  wrong_ambient.add_subspace_inclusion(m, w, "M-in-W");
  require(!property_rules::find(PropertyKind::Restriction, restricted, wrong_ambient).has_value(),
          "inclusion into a different ambient space enabled restriction");
}

}  // namespace

int main() {
  test_restriction_constructor_is_typed_but_contextually_guarded();
  test_range_kernel_and_invariant_relations_are_structured();
  test_invariant_restriction_route_and_stale_evidence();
  test_missing_incompatible_and_untrusted_space_evidence_fails_closed();
}
