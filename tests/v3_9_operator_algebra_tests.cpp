#include "opforge/v3_9/algebra.hpp"

#include <cassert>
#include <string>

using namespace opforge::v3_9::algebra;

namespace {

void expect_valid(const TypeCheckResult& result, const Type& expected) {
  assert(result.status == TypeStatus::Valid);
  assert(result.type == expected);
}

void expect_status(const TypeCheckResult& result, TypeStatus expected) {
  assert(result.status == expected);
  assert(!result.reason.empty());
}

void test_operator_valued_closure() {
  const auto h = Type::space("H");
  const auto a_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", a_type);
  const auto b = Term::symbol("B", a_type);

  expect_valid(infer_type(Term::add(a, b)), a_type);
  expect_valid(infer_type(Term::scale(Term::scalar("2"), a)), a_type);
  expect_valid(infer_type(Term::zero(a_type)), a_type);
  expect_valid(infer_type(Term::identity(h)), a_type);
}

void test_composition_and_unary_flow() {
  const auto h = Type::space("H");
  const auto k = Type::space("K");
  const auto l = Type::space("L");
  const auto a = Term::symbol("A", Type::operator_type(h, k));
  const auto b = Term::symbol("B", Type::operator_type(k, l));
  const auto composed_type = Type::operator_type(h, l);

  const auto composed = Term::compose(b, a);
  expect_valid(infer_type(composed), composed_type);
  expect_valid(infer_type(Term::adjoint(composed)), Type::operator_type(l, h));
  expect_valid(infer_type(Term::inverse(composed)), Type::operator_type(l, h));
}

void test_operator_valued_subexpressions_flow_through_composition_and_inverse() {
  const auto h = Type::space("H");
  const auto k = Type::space("K");
  const auto l = Type::space("L");
  const auto a_type = Type::operator_type(h, k);
  const auto outer_type = Type::operator_type(k, l);
  const auto a = Term::symbol("A", a_type);
  const auto b = Term::symbol("B", a_type);
  const auto sum = Term::add(a, b);
  const auto outer = Term::symbol("T", outer_type);

  expect_valid(infer_type(Term::compose(outer, sum)), Type::operator_type(h, l));
  expect_valid(infer_type(Term::inverse(sum)), Type::operator_type(k, h));

  const auto scaled = Term::scale(Term::scalar("3"), a);
  expect_valid(infer_type(Term::compose(outer, scaled)), Type::operator_type(h, l));
  expect_valid(infer_type(Term::inverse(scaled)), Type::operator_type(k, h));

  const auto wrong_domain_outer = Term::symbol("U", Type::operator_type(h, l));
  expect_status(infer_type(Term::compose(wrong_domain_outer, sum)), TypeStatus::Invalid);

  const auto wrong_field = Term::scale(Term::scalar("3", "C"), a);
  expect_status(infer_type(Term::compose(outer, wrong_field)), TypeStatus::Invalid);
  expect_status(infer_type(Term::inverse(wrong_field)), TypeStatus::Invalid);
}

void test_commutator_restrictions() {
  const auto h = Type::space("H");
  const auto k = Type::space("K");
  const auto p = Term::symbol("P", Type::operator_type(h, h));
  const auto q = Term::symbol("Q", Type::operator_type(h, h));
  const auto cross_space = Term::symbol("R", Type::operator_type(h, k));

  expect_valid(infer_type(Term::commutator(p, q)), Type::operator_type(h, h));
  expect_status(infer_type(Term::commutator(p, cross_space)), TypeStatus::Invalid);
}

void test_rejects_unsafe_combinations() {
  const auto h = Type::space("H");
  const auto k = Type::space("K");
  const auto a = Term::symbol("A", Type::operator_type(h, h));
  const auto b = Term::symbol("B", Type::operator_type(k, k));
  const auto h_to_k = Term::symbol("C", Type::operator_type(h, k));

  expect_status(infer_type(Term::add(a, b)), TypeStatus::Invalid);
  expect_status(infer_type(Term::add(Term::symbol("H1", h), Term::symbol("H2", h))),
                TypeStatus::Invalid);
  expect_status(infer_type(Term::zero(h)), TypeStatus::Invalid);
  expect_status(infer_type(Term::compose(a, h_to_k)), TypeStatus::Invalid);
  expect_status(infer_type(Term::scale(Term::scalar("2", "C"), a)), TypeStatus::Invalid);
  expect_status(infer_type(Term::scale(a, a)), TypeStatus::Invalid);
}

void test_unknown_and_malformed_terms_stay_unresolved_or_invalid() {
  const auto h = Type::space("H");
  const auto unknown_operator = Term::symbol("U", Type::unknown());
  expect_status(infer_type(unknown_operator), TypeStatus::Unknown);
  expect_status(infer_type(Term::compose(unknown_operator,
                                         Term::identity(h))), TypeStatus::Unknown);
  expect_status(infer_type(Term::add(nullptr, Term::identity(h))), TypeStatus::Invalid);
}

void test_canonical_identity_is_deterministic_without_normalization() {
  const auto h = Type::space("H");
  const auto a_type = Type::operator_type(h, h);
  const auto first = Term::add(Term::symbol("A", a_type), Term::symbol("B", a_type));
  const auto second = Term::add(Term::symbol("A", a_type), Term::symbol("B", a_type));
  const auto reversed = Term::add(Term::symbol("B", a_type), Term::symbol("A", a_type));

  assert(first->canonical() == second->canonical());
  assert(first->canonical() != reversed->canonical());
  assert(infer_type(first).type.canonical() == a_type.canonical());
  assert(std::string(to_string(TermKind::Composition)) == "composition");
}

}  // namespace

int main() {
  test_operator_valued_closure();
  test_composition_and_unary_flow();
  test_operator_valued_subexpressions_flow_through_composition_and_inverse();
  test_commutator_restrictions();
  test_rejects_unsafe_combinations();
  test_unknown_and_malformed_terms_stay_unresolved_or_invalid();
  test_canonical_identity_is_deterministic_without_normalization();
}

