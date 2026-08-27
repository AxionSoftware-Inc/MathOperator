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
  std::cerr << "A8.3 test failure: " << message << "\n";
  std::abort();
}

TermPtr product(const TermPtr& left, const TermPtr& right) {
  return Term::compose(left, right);
}

void expect_property(PropertyKind kind, const TermPtr& term, const ProofContext& context,
                     const char* rule) {
  const auto result = property_rules::find(kind, term, context);
  if (!result) {
    std::cerr << "A8.3 missing property kind=" << to_string(kind)
              << " subject=" << (term ? term->canonical() : "null")
              << " expected-rule=" << rule << "\n";
    std::abort();
  }
  require(result->derivation_rule == rule || result->provenance == PropertyProvenance::Premise,
          "unexpected property derivation rule");
  require(property_rules::replay(*result, context), "property judgment replay failed");
}

void test_isometry_implies_injectivity_but_not_surjectivity_without_finiteness() {
  const auto h = Type::space("H-A8-infinite");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-infinite", op);
  ProofContext context;
  context.add_hilbert_space("Hilbert-infinite-control");
  context.add_equality({product(Term::adjoint(a), a), Term::identity(h, "C"),
                        "isometry-A"});

  expect_property(PropertyKind::Isometric, a, context, "isometry-A");
  expect_property(PropertyKind::Injective, a, context,
                  "hilbert-isometry-implies-injective");
  require(!property_rules::find(PropertyKind::Surjective, a, context).has_value(),
          "infinite-dimensional isometry was marked surjective");
  require(!property_rules::find(PropertyKind::Unitary, a, context).has_value(),
          "infinite-dimensional isometry was marked unitary");
  require(!property_rules::find(PropertyKind::Invertible, a, context).has_value(),
          "infinite-dimensional isometry was marked invertible");
}

void test_finite_endomorphism_closure_is_explicitly_finite() {
  const auto h = Type::space("H-A8-finite");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-finite", op);
  ProofContext context;
  context.add_hilbert_space("Hilbert-finite-control");
  context.add_finite_dimensional("finite-control");
  context.add_equality({product(Term::adjoint(a), a), Term::identity(h, "C"),
                        "isometry-A"});

  expect_property(PropertyKind::Unitary, a, context,
                  "finite-dimensional-endomorphism-isometry-is-unitary");
  expect_property(PropertyKind::Surjective, a, context,
                  "unitary-implies-surjective");
  const auto invertible = property_rules::find(PropertyKind::Invertible, a, context);
  require(invertible.has_value(), "finite-dimensional isometry did not imply invertibility");
  require(invertible->derivation_rule == "unitary-implies-invertible",
          "unexpected finite invertibility rule");
  require(property_rules::replay(*invertible, context),
          "finite-dimensional invertibility replay failed");
  const auto goal = prove_goal(Goal::invertible_goal(a, "finite-invertible"), context);
  require(goal.proved(), "finite-dimensional invertibility goal was not proved");
  require(replay(goal.certificate, context), "finite-dimensional goal replay failed");
}

void test_coisometry_supplies_surjectivity_but_not_injectivity_without_finiteness() {
  const auto h = Type::space("H-A8-coisometric");
  const auto k = Type::space("K-A8-coisometric");
  const auto op = Type::operator_type(h, k, "C");
  const auto a = Term::symbol("A-A8-coisometric", op);
  ProofContext context;
  context.add_hilbert_space("Hilbert-coisometric-control");
  context.add_equality({product(a, Term::adjoint(a)), Term::identity(k, "C"),
                        "coisometry-A"});

  expect_property(PropertyKind::Surjective, a, context, "coisometry-A");
  require(!property_rules::find(PropertyKind::Injective, a, context).has_value(),
          "coisometry was marked injective without sufficient premises");
  require(!property_rules::find(PropertyKind::Invertible, a, context).has_value(),
          "coisometry was marked invertible without sufficient premises");
}

void test_explicit_unitary_and_invertible_judgments_are_replayable() {
  const auto h = Type::space("H-A8-explicit-unitary");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A8-explicit-unitary", op);
  ProofContext context;
  const auto unitary = PropertyJudgment::premise(
      PropertyKind::Unitary, a, PropertyStatus::Affirmed, "premise:unitary");
  require(context.add_property(unitary), "unitary premise was rejected");
  expect_property(PropertyKind::Unitary, a, context, "premise:unitary");
  expect_property(PropertyKind::Injective, a, context, "unitary-implies-injective");
  expect_property(PropertyKind::Surjective, a, context, "unitary-implies-surjective");
  expect_property(PropertyKind::Invertible, a, context, "unitary-implies-invertible");

  const auto invertible = property_rules::find(PropertyKind::Invertible, a, context);
  require(invertible.has_value(), "explicit unitary did not imply invertibility");
  auto tampered = *invertible;
  tampered.derivation_rule = "tampered-invertibility";
  require(!property_rules::replay(tampered, context), "tampered judgment was replayed");
}

}  // namespace

int main() {
  test_isometry_implies_injectivity_but_not_surjectivity_without_finiteness();
  test_finite_endomorphism_closure_is_explicitly_finite();
  test_coisometry_supplies_surjectivity_but_not_injectivity_without_finiteness();
  test_explicit_unitary_and_invertible_judgments_are_replayable();
}
