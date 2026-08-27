#include "opforge/v4a/proof.hpp"

#include <cassert>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;

namespace {

TermPtr product(std::initializer_list<TermPtr> factors) {
  assert(factors.size() > 0);
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(result, *iterator);
  return result;
}

void add_commutation(ProofContext& context, const TermPtr& left, const TermPtr& right,
                     const std::string& label) {
  context.add_equality({product({left, right}), product({right, left}), label});
}

void expect_proved(const Equality& target, const ProofContext& context) {
  const auto result = prove(target, context);
  assert(result.proved());
  assert(replay(result.certificate, context));
}

void test_recursive_commutation_through_four_factor_sum_inverse() {
  const auto h = Type::space("H-A7-commutation");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A-A7-commutation", op);
  const auto b = Term::symbol("B-A7-commutation", op);
  const auto c = Term::symbol("C-A7-commutation", op);
  const auto d = Term::symbol("D-A7-commutation", op);
  const auto sum = Term::add(Term::add(b, c), d);
  const auto inverse_sum = Term::inverse(sum);

  ProofContext context;
  add_commutation(context, a, b, "A-B");
  add_commutation(context, a, c, "A-C");
  add_commutation(context, a, d, "A-D");
  context.add_invertible(sum, "sum-invertible");

  expect_proved({Term::compose(a, inverse_sum), Term::compose(inverse_sum, a),
                 "four-factor-sum-inverse-commutation"},
                context);
}

void test_recursive_normality_for_four_factor_product() {
  const auto h = Type::space("H-A7-normality");
  const auto op = Type::operator_type(h, h, "C");
  const auto a = Term::symbol("A-A7-normality", op);
  const auto b = Term::symbol("B-A7-normality", op);
  const auto c = Term::symbol("C-A7-normality", op);
  const auto d = Term::symbol("D-A7-normality", op);
  const auto value = product({a, b, c, d});

  ProofContext context;
  context.hilbert_space = true;
  for (const auto& term : {a, b, c, d})
    add_commutation(context, Term::adjoint(term), term, "normal");
  for (const auto& pair : {std::pair<TermPtr, TermPtr>{a, b},
                           {a, c}, {a, d}, {b, c}, {b, d}, {c, d}})
    add_commutation(context, pair.first, pair.second, "pairwise-commutation");

  expect_proved({Term::compose(Term::adjoint(value), value),
                 Term::compose(value, Term::adjoint(value)),
                 "four-factor-normal-product"},
                context);
}

}  // namespace

int main() {
  test_recursive_commutation_through_four_factor_sum_inverse();
  test_recursive_normality_for_four_factor_product();
}
