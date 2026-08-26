#include "opforge/v4a/algebra.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using opforge::v4a::algebra::Term;
using opforge::v4a::algebra::TermPtr;
using opforge::v4a::algebra::Type;
using opforge::v4a::algebra::TypeCheckResult;
using opforge::v4a::algebra::TypeStatus;

struct EqualityInput {
  TermPtr left;
  TermPtr right;
};

struct CaseInput {
  std::string id;
  std::vector<TermPtr> terms;
  std::vector<EqualityInput> equalities;
};

TermPtr product(std::initializer_list<TermPtr> factors) {
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(*iterator, result);
  return result;
}

TermPtr power(const TermPtr& value, const Type& space, int exponent) {
  if (exponent == 0) return Term::identity(space);
  TermPtr result = value;
  for (int index = 1; index < exponent; ++index) result = Term::compose(value, result);
  return result;
}

TermPtr subtract(const TermPtr& left, const TermPtr& right) {
  return Term::add(left, Term::scale(Term::scalar("-1"), right));
}

void add_equality(CaseInput& input, TermPtr left, TermPtr right) {
  input.equalities.push_back({std::move(left), std::move(right)});
}

CaseInput x01() {
  const auto h = Type::space("H");
  const auto a = Term::symbol("A", Type::operator_type(h, h));
  const auto b = Term::symbol("B", Type::operator_type(h, h));
  const auto c = Term::symbol("C", Type::operator_type(h, h));
  CaseInput input{"X01"};
  add_equality(input, product({a, b}), product({b, a}));
  add_equality(input, product({a, c}), product({c, a}));
  add_equality(input, product({a, product({b, c})}), product({product({b, c}), a}));
  return input;
}

CaseInput x02() {
  const auto h = Type::space("H");
  const auto a = Term::symbol("A", Type::operator_type(h, h));
  const auto b = Term::symbol("B", Type::operator_type(h, h));
  const auto b_inverse = Term::inverse(b);
  CaseInput input{"X02", {b_inverse}};
  add_equality(input, product({a, b}), product({b, a}));
  add_equality(input, product({a, b_inverse}), product({b_inverse, a}));
  return input;
}

CaseInput x03() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  CaseInput input{"X03"};
  add_equality(input, Term::adjoint(a), a);
  add_equality(input, Term::adjoint(b), b);
  add_equality(input, product({a, b}), product({b, a}));
  add_equality(input, Term::adjoint(product({a, b})), product({a, b}));
  return input;
}

CaseInput x04() {
  const auto h = Type::space("H");
  const auto a = Term::symbol("A", Type::operator_type(h, h));
  CaseInput input{"X04", {Term::inverse(a)}};
  add_equality(input, Term::adjoint(Term::inverse(a)), Term::inverse(Term::adjoint(a)));
  return input;
}

CaseInput x05() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto p = Term::symbol("P", operator_type);
  const auto q = Term::symbol("Q", operator_type);
  const auto pq = product({p, q});
  const auto r = subtract(Term::add(p, q), pq);
  CaseInput input{"X05"};
  add_equality(input, power(p, h, 2), p);
  add_equality(input, power(q, h, 2), q);
  add_equality(input, pq, product({q, p}));
  add_equality(input, power(r, h, 2), r);
  return input;
}

CaseInput x06() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  const auto c = Term::symbol("C", operator_type);
  const auto b_squared = power(b, h, 2);
  CaseInput input{"X06"};
  add_equality(input, subtract(product({a, b}), product({b, a})), c);
  add_equality(input, product({a, c}), product({c, a}));
  add_equality(input, subtract(product({a, b_squared}), product({b_squared, a})),
               Term::add(product({c, b}), product({b, c})));
  return input;
}

CaseInput x07() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto n = Term::symbol("N", operator_type);
  const auto identity = Term::identity(h);
  const auto one_minus_n = subtract(identity, n);
  CaseInput input{"X07"};
  add_equality(input, power(n, h, 3), Term::zero(operator_type));
  add_equality(input, Term::inverse(one_minus_n),
               Term::add(Term::add(identity, n), power(n, h, 2)));
  return input;
}

CaseInput x08() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto s = Term::symbol("S", operator_type);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  const auto s_inverse = Term::inverse(s);
  CaseInput input{"X08", {s_inverse}};
  add_equality(input, b, product({s, a, s_inverse}));
  add_equality(input, power(a, h, 2), Term::zero(operator_type));
  add_equality(input, power(b, h, 2), Term::zero(operator_type));
  return input;
}

CaseInput x09() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  CaseInput input{"X09"};
  add_equality(input, power(a, h, 2), Term::identity(h));
  add_equality(input, a, Term::identity(h));
  return input;
}

CaseInput x10() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  CaseInput input{"X10"};
  add_equality(input, product({a, b}), Term::zero(operator_type));
  add_equality(input, product({b, a}), Term::zero(operator_type));
  return input;
}

CaseInput x11() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  CaseInput input{"X11"};
  add_equality(input, Term::adjoint(a), a);
  add_equality(input, Term::adjoint(b), b);
  add_equality(input, Term::adjoint(product({a, b})), product({a, b}));
  return input;
}

CaseInput x12() {
  const auto h = Type::space("H");
  const auto operator_type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", operator_type);
  const auto b = Term::symbol("B", operator_type);
  const auto a_inverse = Term::inverse(a);
  const auto b_inverse = Term::inverse(b);
  CaseInput input{"X12", {a_inverse, b_inverse}};
  add_equality(input, product({a, b}), product({b, a}));
  add_equality(input, product({a_inverse, b_inverse}), product({b_inverse, a_inverse}));
  add_equality(input, Term::inverse(product({a, b})), product({a_inverse, b_inverse}));
  return input;
}

std::vector<CaseInput> suite() {
  return {x01(), x02(), x03(), x04(), x05(), x06(),
          x07(), x08(), x09(), x10(), x11(), x12()};
}

bool valid_type(const TermPtr& term, std::string& reason) {
  const TypeCheckResult result = opforge::v4a::algebra::infer_type(term);
  if (result.status == TypeStatus::Valid) return true;
  reason = result.reason;
  return false;
}

bool type_only_encodable(const CaseInput& input, std::string& reason,
                        std::size_t& checked) {
  for (const auto& term : input.terms) {
    ++checked;
    if (!valid_type(term, reason)) return false;
  }
  for (const auto& equality : input.equalities) {
    ++checked;
    TypeCheckResult left = opforge::v4a::algebra::infer_type(equality.left);
    TypeCheckResult right = opforge::v4a::algebra::infer_type(equality.right);
    if (left.status != TypeStatus::Valid || right.status != TypeStatus::Valid) {
      reason = left.status != TypeStatus::Valid ? left.reason : right.reason;
      return false;
    }
    if (left.type != right.type) {
      reason = "equality operands have different types";
      return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  std::size_t encoded = 0;
  std::size_t unsupported = 0;
  for (const auto& input : suite()) {
    std::string reason;
    std::size_t checked = 0;
    const bool accepted = type_only_encodable(input, reason, checked);
    std::cout << "CASE_ID: " << input.id << "\n"
              << "ENCODING_STATUS: " << (accepted ? "ENCODED" : "TYPE_UNSUPPORTED") << "\n"
              << "TYPE_TERMS_CHECKED: " << checked << "\n";
    if (!accepted) std::cout << "TYPE_REASON: " << reason << "\n";
    std::cout << "THEOREM_PROVING: NOT_ATTEMPTED\n\n";
    if (accepted) {
      ++encoded;
    } else {
      ++unsupported;
    }
  }
  std::cout << "ENCODED_COUNT: " << encoded << "\n"
            << "TYPE_UNSUPPORTED_COUNT: " << unsupported << "\n"
            << "THEOREM_PROVING: NOT_ATTEMPTED\n";
  return unsupported == 0 ? 0 : 1;
}
