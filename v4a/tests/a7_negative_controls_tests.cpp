#include "opforge/v4a/proof.hpp"

#include <cassert>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;

namespace {

TermPtr product(const TermPtr& left, const TermPtr& right) {
  return Term::compose(left, right);
}

void test_missing_finite_dimension_does_not_reverse_one_sided_inverse() {
  const auto h = Type::space("H-A7-missing-finite");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-missing-finite", op);
  const auto b = Term::symbol("B-A7-missing-finite", op);
  const auto identity = Term::identity(h);
  ProofContext context;
  context.add_equality({product(a, b), identity, "AB-identity"});
  const auto result = prove({product(b, a), identity, "BA-identity"}, context);
  assert(result.status == ProofStatus::Unresolved);
  assert(check_side_condition(context, SideCondition::finite_dimensional()).state ==
         SideConditionState::Missing);
}

void test_incompatible_regime_overrides_legacy_flag() {
  const auto h = Type::space("H-A7-incompatible-regime");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-incompatible-regime", op);
  const auto b = Term::symbol("B-A7-incompatible-regime", op);
  const auto identity = Term::identity(h);

  ProofContext finite;
  finite.finite_dimensional = true;
  finite.add_side_condition(SideCondition::finite_dimensional(
      SideConditionState::Incompatible, "infinite-dimensional-control"));
  assert(check_side_condition(finite, SideCondition::finite_dimensional()).state ==
         SideConditionState::Incompatible);
  finite.add_equality({product(a, b), identity, "AB-identity"});
  assert(!prove({product(b, a), identity, "BA-must-remain-open"}, finite).proved());
}

void test_wrong_hilbert_regime_does_not_promote_normality() {
  const auto h = Type::space("H-A7-wrong-hilbert");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A7-wrong-hilbert", op);
  const auto b = Term::symbol("B-A7-wrong-hilbert", op);
  const auto ab = product(a, b);

  ProofContext context;
  context.hilbert_space = true;
  context.add_side_condition(SideCondition::hilbert_space(
      SideConditionState::Incompatible, "non-Hilbert-control"));
  context.add_equality({product(Term::adjoint(a), a), product(a, Term::adjoint(a)),
                        "A-normal"});
  context.add_equality({product(Term::adjoint(b), b), product(b, Term::adjoint(b)),
                        "B-normal"});
  context.add_equality({product(a, b), product(b, a), "AB-commutes"});
  assert(check_side_condition(context, SideCondition::hilbert_space()).state ==
         SideConditionState::Incompatible);
  assert(!prove({Term::adjoint(ab), ab, "normal-product-wrong-regime"}, context).proved());
}

void test_wrong_banach_regime_does_not_turn_commutator_into_contradiction() {
  const auto h = Type::space("H-A7-wrong-banach");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A7-wrong-banach", op);
  const auto b = Term::symbol("B-A7-wrong-banach", op);
  const auto identity = Term::identity(h, "C");
  const auto commutator = Term::add(product(a, b),
                                    Term::scale(Term::scalar("-1", "C"), product(b, a)));

  ProofContext context;
  context.banach_algebra = true;
  context.add_side_condition(SideCondition::banach_algebra(
      SideConditionState::Incompatible, "non-Banach-control"));
  context.add_equality({commutator, identity, "commutator-is-identity"});
  assert(check_side_condition(context, SideCondition::banach_algebra()).state ==
         SideConditionState::Incompatible);
  assert(!prove({Term::zero(op), identity, "contradiction-wrong-regime"}, context).proved());
}

}  // namespace

int main() {
  test_missing_finite_dimension_does_not_reverse_one_sided_inverse();
  test_incompatible_regime_overrides_legacy_flag();
  test_wrong_hilbert_regime_does_not_promote_normality();
  test_wrong_banach_regime_does_not_turn_commutator_into_contradiction();
}
