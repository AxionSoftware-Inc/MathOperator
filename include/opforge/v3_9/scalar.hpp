#pragma once

#include "opforge/v3_9/algebra.hpp"

#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <numeric>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace opforge::v3_9::scalar {

class Rational {
 public:
  Rational(std::int64_t numerator = 0, std::int64_t denominator = 1) {
    if (denominator == 0) {
      numerator_ = 0;
      denominator_ = 0;
      return;
    }
    if (denominator < 0) {
      numerator = -numerator;
      denominator = -denominator;
    }
    const auto divisor = std::gcd(std::llabs(numerator), denominator);
    numerator_ = numerator / divisor;
    denominator_ = denominator / divisor;
  }

  std::int64_t numerator() const { return numerator_; }
  std::int64_t denominator() const { return denominator_; }
  bool is_zero() const { return numerator_ == 0; }
  bool is_one() const { return numerator_ == 1 && denominator_ == 1; }
  std::string canonical() const {
    return denominator_ == 1 ? std::to_string(numerator_)
                             : std::to_string(numerator_) + "/" + std::to_string(denominator_);
  }

  Rational operator+(const Rational& other) const {
    return {numerator_ * other.denominator_ + other.numerator_ * denominator_,
            denominator_ * other.denominator_};
  }
  Rational operator-(const Rational& other) const { return *this + (-other); }
  Rational operator*(const Rational& other) const {
    return {numerator_ * other.numerator_, denominator_ * other.denominator_};
  }
  Rational operator-() const { return {-numerator_, denominator_}; }
  bool operator==(const Rational& other) const {
    return numerator_ == other.numerator_ && denominator_ == other.denominator_;
  }
  bool operator!=(const Rational& other) const { return !(*this == other); }

 private:
  std::int64_t numerator_{0};
  std::int64_t denominator_{1};
};

using Monomial = std::vector<std::string>;

struct MonomialLess {
  bool operator()(const Monomial& left, const Monomial& right) const { return left < right; }
};

struct Polynomial {
  std::map<Monomial, Rational, MonomialLess> terms;
  std::map<std::string, algebra::TermPtr> atoms;

  bool empty() const { return terms.empty(); }
  bool operator==(const Polynomial& other) const { return terms == other.terms; }
  bool operator!=(const Polynomial& other) const { return !(*this == other); }
};

inline std::string canonical(const Polynomial& polynomial) {
  std::string result;
  for (const auto& [monomial, coefficient] : polynomial.terms) {
    result += coefficient.canonical() + "*";
    for (const auto& atom : monomial)
      result += std::to_string(atom.size()) + ":" + atom + ".";
    result += ";";
  }
  return result;
}

inline Polynomial one() {
  Polynomial result;
  result.terms[{}] = Rational(1);
  return result;
}

inline void add_coefficient(Polynomial& polynomial, Monomial monomial,
                            Rational coefficient) {
  if (coefficient.is_zero()) return;
  auto iterator = polynomial.terms.find(monomial);
  if (iterator == polynomial.terms.end()) {
    polynomial.terms.emplace(std::move(monomial), coefficient);
    return;
  }
  iterator->second = iterator->second + coefficient;
  if (iterator->second.is_zero()) polynomial.terms.erase(iterator);
}

inline void merge_atoms(Polynomial& target, const Polynomial& source) {
  target.atoms.insert(source.atoms.begin(), source.atoms.end());
}

inline Polynomial add(const Polynomial& left, const Polynomial& right,
                      Rational right_sign = Rational(1)) {
  Polynomial result = left;
  merge_atoms(result, right);
  for (const auto& [monomial, coefficient] : right.terms)
    add_coefficient(result, monomial, coefficient * right_sign);
  return result;
}

inline Polynomial multiply(const Polynomial& left, const Polynomial& right) {
  Polynomial result;
  merge_atoms(result, left);
  merge_atoms(result, right);
  for (const auto& [left_monomial, left_coefficient] : left.terms) {
    for (const auto& [right_monomial, right_coefficient] : right.terms) {
      Monomial monomial = left_monomial;
      monomial.insert(monomial.end(), right_monomial.begin(), right_monomial.end());
      add_coefficient(result, std::move(monomial), left_coefficient * right_coefficient);
    }
  }
  return result;
}

inline Polynomial scale(const Polynomial& value, const Rational& coefficient) {
  Polynomial result;
  result.atoms = value.atoms;
  for (const auto& [monomial, value_coefficient] : value.terms)
    add_coefficient(result, monomial, coefficient * value_coefficient);
  return result;
}

inline std::optional<Rational> parse_rational(const std::string& text) {
  const auto slash = text.find('/');
  auto parse_integer = [](const std::string& value) -> std::optional<std::int64_t> {
    std::int64_t result = 0;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) return std::nullopt;
    return result;
  };
  if (slash == std::string::npos) {
    const auto integer = parse_integer(text);
    return integer ? std::optional<Rational>(Rational(*integer)) : std::nullopt;
  }
  const auto numerator = parse_integer(text.substr(0, slash));
  const auto denominator = parse_integer(text.substr(slash + 1));
  if (!numerator || !denominator || *denominator == 0) return std::nullopt;
  return Rational(*numerator, *denominator);
}

struct ParseResult {
  bool valid{false};
  Polynomial polynomial;
  std::string reason;
};

inline ParseResult from_term(const algebra::TermPtr& term) {
  if (!term) return {false, {}, "null scalar term"};
  const auto type = algebra::infer_type(term);
  if (type.status != algebra::TypeStatus::Valid || !type.type.is_scalar())
    return {false, {}, "term is not a valid scalar expression"};
  switch (term->kind()) {
    case algebra::TermKind::ScalarLiteral: {
      const auto value = parse_rational(term->name());
      if (!value) return {false, {}, "scalar literal is not an exact rational"};
      Polynomial result;
      add_coefficient(result, {}, *value);
      return {true, std::move(result), {}};
    }
    case algebra::TermKind::Symbol: {
      Polynomial result;
      result.atoms.emplace(term->canonical(), term);
      result.terms[{term->canonical()}] = Rational(1);
      return {true, std::move(result), {}};
    }
    case algebra::TermKind::Zero:
      return {true, {}, {}};
    case algebra::TermKind::Addition: {
      if (term->operands().size() != 2) return {false, {}, "scalar addition arity is invalid"};
      const auto left = from_term(term->operands()[0]);
      const auto right = from_term(term->operands()[1]);
      if (!left.valid) return left;
      if (!right.valid) return right;
      return {true, add(left.polynomial, right.polynomial), {}};
    }
    case algebra::TermKind::ScalarMultiplication: {
      if (term->operands().size() != 2)
        return {false, {}, "scalar multiplication arity is invalid"};
      const auto left = from_term(term->operands()[0]);
      const auto right = from_term(term->operands()[1]);
      if (!left.valid) return left;
      if (!right.valid) return right;
      return {true, multiply(left.polynomial, right.polynomial), {}};
    }
    default:
      return {false, {}, "term kind is not a scalar expression"};
  }
}

inline algebra::TermPtr to_term(const Polynomial& polynomial, const std::string& field) {
  if (polynomial.terms.empty()) return algebra::Term::scalar("0", field);
  algebra::TermPtr result;
  for (const auto& [monomial, coefficient] : polynomial.terms) {
    algebra::TermPtr monomial_term;
    for (const auto& atom_key : monomial) {
      const auto atom = polynomial.atoms.find(atom_key);
      if (atom == polynomial.atoms.end()) return nullptr;
      if (!monomial_term) monomial_term = atom->second;
      else monomial_term = algebra::Term::scale(monomial_term, atom->second);
    }
    const auto coefficient_term = algebra::Term::scalar(coefficient.canonical(), field);
    algebra::TermPtr term = monomial_term
                                ? algebra::Term::scale(coefficient_term, monomial_term)
                                : coefficient_term;
    if (!result) result = term;
    else result = algebra::Term::add(result, term);
  }
  return result;
}

}  // namespace opforge::v3_9::scalar

