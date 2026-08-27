#include "opforge/v4a/normalization.hpp"
#include "opforge/v4a/scalar.hpp"

#include <algorithm>
#include <map>
#include <utility>

namespace opforge::v4a::normalization {
namespace {

using algebra::Term;
using algebra::TermPtr;
using algebra::Type;

using Word = std::vector<std::string>;

struct WordLess {
  bool operator()(const Word& left, const Word& right) const { return left < right; }
};

struct Polynomial {
  std::map<Word, scalar::Polynomial, WordLess> terms;
  std::map<std::string, TermPtr> atoms;
};

void register_atom(Polynomial& polynomial, const TermPtr& atom) {
  if (atom) polynomial.atoms.emplace(atom->canonical(), atom);
}

void add_coefficient(Polynomial& polynomial, Word word,
                     const scalar::Polynomial& coefficient) {
  if (coefficient.empty()) return;
  auto iterator = polynomial.terms.find(word);
  if (iterator == polynomial.terms.end()) {
    polynomial.terms.emplace(std::move(word), coefficient);
    return;
  }
  iterator->second = scalar::add(iterator->second, coefficient);
  if (iterator->second.empty()) polynomial.terms.erase(iterator);
}

void merge_atoms(Polynomial& target, const Polynomial& source) {
  target.atoms.insert(source.atoms.begin(), source.atoms.end());
}

Polynomial add(const Polynomial& left, const Polynomial& right,
               scalar::Rational right_sign = scalar::Rational(1)) {
  Polynomial result = left;
  merge_atoms(result, right);
  for (const auto& [word, coefficient] : right.terms)
    add_coefficient(result, word, scalar::scale(coefficient, right_sign));
  return result;
}

Polynomial multiply(const Polynomial& left, const Polynomial& right) {
  Polynomial result;
  merge_atoms(result, left);
  merge_atoms(result, right);
  for (const auto& [left_word, left_coefficient] : left.terms) {
    for (const auto& [right_word, right_coefficient] : right.terms) {
      Word word = left_word;
      word.insert(word.end(), right_word.begin(), right_word.end());
      add_coefficient(result, std::move(word),
                      scalar::multiply(left_coefficient, right_coefficient));
    }
  }
  return result;
}

Polynomial scale_polynomial(const Polynomial& value, const scalar::Polynomial& coefficient) {
  Polynomial result;
  result.atoms = value.atoms;
  for (const auto& [word, value_coefficient] : value.terms)
    add_coefficient(result, word, scalar::multiply(coefficient, value_coefficient));
  return result;
}

TermPtr adjoint_atom(const TermPtr& atom) {
  if (!atom) return nullptr;
  if (atom->kind() == algebra::TermKind::Identity) return atom;
  if (atom->kind() == algebra::TermKind::Adjoint && atom->operands().size() == 1)
    return atom->operands()[0];
  return Term::adjoint(atom);
}

Polynomial adjoint(const Polynomial& value) {
  Polynomial result;
  for (const auto& [word, coefficient] : value.terms) {
    Word reversed;
    reversed.reserve(word.size());
    for (auto iterator = word.rbegin(); iterator != word.rend(); ++iterator) {
      const auto atom = value.atoms.find(*iterator);
      if (atom == value.atoms.end()) return {};
      const auto transformed = adjoint_atom(atom->second);
      register_atom(result, transformed);
      reversed.push_back(transformed->canonical());
    }
    add_coefficient(result, std::move(reversed), coefficient);
  }
  return result;
}

Polynomial atom_polynomial(const TermPtr& term) {
  Polynomial result;
  register_atom(result, term);
  if (term) result.terms[Word{term->canonical()}] = scalar::one();
  return result;
}

Polynomial from_term(const TermPtr& term, const NormalizationTheory& theory) {
  if (!term) return {};
  switch (term->kind()) {
    case algebra::TermKind::Zero:
      return {};
    case algebra::TermKind::Identity: {
      Polynomial result;
      result.terms[{}] = scalar::one();
      return result;
    }
    case algebra::TermKind::Symbol:
    case algebra::TermKind::ScalarLiteral:
      return atom_polynomial(term);
    case algebra::TermKind::Addition: {
      if (term->operands().size() != 2) return atom_polynomial(term);
      return add(from_term(term->operands()[0], theory),
                 from_term(term->operands()[1], theory));
    }
    case algebra::TermKind::ScalarMultiplication: {
      if (term->operands().size() != 2) return atom_polynomial(term);
      const auto coefficient = scalar::from_term(term->operands()[0]);
      if (!coefficient.valid) return atom_polynomial(term);
      return scale_polynomial(from_term(term->operands()[1], theory), coefficient.polynomial);
    }
    case algebra::TermKind::Composition: {
      if (term->operands().size() != 2 || !theory.composition_distributive)
        return atom_polynomial(term);
      return multiply(from_term(term->operands()[0], theory),
                      from_term(term->operands()[1], theory));
    }
    case algebra::TermKind::Adjoint: {
      if (term->operands().size() != 1 || !theory.adjoint_additivity ||
          !theory.adjoint_composition_reversal)
        return atom_polynomial(term);
      return adjoint(from_term(term->operands()[0], theory));
    }
    case algebra::TermKind::InverseCandidate: {
      if (term->operands().size() == 1 &&
          term->operands()[0]->kind() == algebra::TermKind::Identity)
        return from_term(term->operands()[0], theory);
      return atom_polynomial(term);
    }
    case algebra::TermKind::Commutator: {
      if (term->operands().size() != 2 || !theory.commutator_definition)
        return atom_polynomial(term);
      const auto left = from_term(term->operands()[0], theory);
      const auto right = from_term(term->operands()[1], theory);
      return add(multiply(left, right), multiply(right, left), scalar::Rational(-1));
    }
    case algebra::TermKind::Restriction:
      // Restriction carries a context-dependent inclusion obligation. Keep
      // it atomic during algebraic normalization until that obligation is
      // discharged by the semantic property layer.
      return atom_polynomial(term);
  }
  return atom_polynomial(term);
}

TermPtr word_term(const Word& word, const Polynomial& polynomial, const Type& type) {
  if (word.empty()) return Term::identity(type.domain(), type.scalar_field());
  TermPtr result;
  for (const auto& atom_key : word) {
    const auto atom = polynomial.atoms.find(atom_key);
    if (atom == polynomial.atoms.end()) return nullptr;
    result = result ? Term::compose(result, atom->second) : atom->second;
  }
  return result;
}

TermPtr rebuild(const Polynomial& polynomial, const Type& type) {
  if (polynomial.terms.empty()) return Term::zero(type);
  std::vector<TermPtr> terms;
  for (const auto& [word, coefficient] : polynomial.terms) {
    auto term = word_term(word, polynomial, type);
    if (!term) return nullptr;
    if (coefficient == scalar::one()) {
      terms.push_back(term);
    } else {
      const auto coefficient_term = scalar::to_term(coefficient, type.scalar_field());
      if (!coefficient_term) return nullptr;
      terms.push_back(Term::scale(coefficient_term, term));
    }
  }
  TermPtr result = terms.front();
  for (std::size_t index = 1; index < terms.size(); ++index)
    result = Term::add(result, terms[index]);
  return result;
}

}  // namespace

NormalizationTheory NormalizationTheory::operator_algebra() { return {}; }

NormalizationResult normalize(const TermPtr& term, const NormalizationTheory& theory) {
  const auto type = algebra::infer_type(term);
  if (type.status != algebra::TypeStatus::Valid)
    return {type.status, nullptr, Type::unknown(), {}, type.reason};
  if (!type.type.is_operator()) return {type.status, term, type.type, {}, {}};

  // A disabled law is a hard safety boundary for this first normalizer. The
  // proof layer can later select a more expressive theory, but it must never
  // silently use a law that the caller disabled.
  if (!theory.addition_associative || !theory.addition_commutative ||
      !theory.composition_associative || !theory.composition_distributive ||
      !theory.eliminate_identity || !theory.eliminate_zero)
    return {type.status, term, type.type, {}, {}};

  const auto polynomial = from_term(term, theory);
  const auto normalized = rebuild(polynomial, type.type);
  if (!normalized)
    return {algebra::TypeStatus::Unknown, nullptr, Type::unknown(), {},
            "normalization could not rebuild a typed polynomial"};
  const auto normalized_type = algebra::infer_type(normalized);
  if (normalized_type.status != algebra::TypeStatus::Valid || normalized_type.type != type.type)
    return {algebra::TypeStatus::Invalid, nullptr, Type::unknown(), {},
            "normalization changed the term type"};
  std::vector<NormalizationStep> steps;
  if (term->canonical() != normalized->canonical())
    steps.push_back({"typed-polynomial-normalization", term->canonical(), normalized->canonical()});
  return {algebra::TypeStatus::Valid, normalized, normalized_type.type, std::move(steps), {}};
}

bool replay(const TermPtr& source, const NormalizationResult& result,
            const NormalizationTheory& theory) {
  if (!result.valid() || !result.term) return false;
  const auto replayed = normalize(source, theory);
  if (!replayed.valid() || !replayed.term) return false;
  if (replayed.term->canonical() != result.term->canonical()) return false;
  if (replayed.steps.size() != result.steps.size()) return false;
  for (std::size_t index = 0; index < result.steps.size(); ++index) {
    if (replayed.steps[index].rule != result.steps[index].rule ||
        replayed.steps[index].before != result.steps[index].before ||
        replayed.steps[index].after != result.steps[index].after)
      return false;
  }
  return true;
}

}  // namespace opforge::v4a::normalization
