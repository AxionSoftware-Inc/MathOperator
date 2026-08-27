#include "opforge/v4a/proof.hpp"
#include "opforge/v4a/property_rules.hpp"
#include "opforge/v4a/scalar.hpp"

#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace opforge::v4a::proof {
namespace {

using algebra::Term;
using algebra::TermKind;
using algebra::TermPtr;
using algebra::Type;
using normalization::NormalizationResult;
using normalization::NormalizationTheory;

using Word = std::vector<std::string>;

struct WordLess {
  bool operator()(const Word& left, const Word& right) const { return left < right; }
};

struct Polynomial {
  std::map<Word, scalar::Polynomial, WordLess> terms;
  std::map<std::string, TermPtr> atoms;
};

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
               scalar::Rational sign = scalar::Rational(1)) {
  Polynomial result = left;
  merge_atoms(result, right);
  for (const auto& [word, coefficient] : right.terms)
    add_coefficient(result, word, scalar::scale(coefficient, sign));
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

Polynomial scale_polynomial(const Polynomial& value,
                            const scalar::Polynomial& coefficient) {
  Polynomial result;
  result.atoms = value.atoms;
  for (const auto& [word, value_coefficient] : value.terms)
    add_coefficient(result, word,
                    scalar::multiply(coefficient, value_coefficient));
  return result;
}

Polynomial scale_polynomial(const Polynomial& value, scalar::Rational coefficient) {
  return scale_polynomial(value, scalar::scale(scalar::one(), coefficient));
}

Polynomial parse_polynomial(const TermPtr& term) {
  if (!term) return {};
  switch (term->kind()) {
    case TermKind::Zero:
      return {};
    case TermKind::Identity: {
      Polynomial result;
      result.terms[{}] = scalar::one();
      return result;
    }
    case TermKind::Symbol:
    case TermKind::ScalarLiteral: {
      Polynomial result;
      const auto key = term->canonical();
      result.atoms.emplace(key, term);
      result.terms[Word{key}] = scalar::one();
      return result;
    }
    case TermKind::Addition:
      if (term->operands().size() == 2)
        return add(parse_polynomial(term->operands()[0]), parse_polynomial(term->operands()[1]));
      return {};
    case TermKind::ScalarMultiplication:
      if (term->operands().size() == 2) {
        const auto coefficient = scalar::from_term(term->operands()[0]);
        if (coefficient.valid) {
          return scale_polynomial(parse_polynomial(term->operands()[1]),
                                  coefficient.polynomial);
        }
      }
      return {};
    case TermKind::Composition:
      if (term->operands().size() == 2)
        return multiply(parse_polynomial(term->operands()[0]), parse_polynomial(term->operands()[1]));
      return {};
    case TermKind::Adjoint:
    case TermKind::InverseCandidate:
    case TermKind::Commutator: {
      Polynomial result;
      const auto key = term->canonical();
      result.atoms.emplace(key, term);
      result.terms[Word{key}] = scalar::one();
      return result;
    }
    case TermKind::Restriction: {
      Polynomial result;
      const auto key = term->canonical();
      result.atoms.emplace(key, term);
      result.terms[Word{key}] = scalar::one();
      return result;
    }
  }
  return {};
}

std::string polynomial_canonical(const Polynomial& polynomial) {
  std::string result;
  for (const auto& [word, coefficient] : polynomial.terms) {
    result += scalar::canonical(coefficient) + "*";
    for (const auto& atom : word) result += std::to_string(atom.size()) + ":" + atom + ".";
    result += ";";
  }
  return result;
}

Polynomial polynomial_from_term(const TermPtr& term, const NormalizationTheory& theory,
                                Type& type, std::string& reason) {
  const NormalizationResult normalized = normalization::normalize(term, theory);
  if (!normalized.valid() || !normalized.term) {
    reason = normalized.reason;
    return {};
  }
  type = normalized.type;
  return parse_polynomial(normalized.term);
}

struct RewriteRule {
  Word lhs;
  Polynomial rhs;
  std::string label;
};

bool contains(const Word& word, const Word& pattern, std::size_t offset) {
  if (pattern.empty() || offset + pattern.size() > word.size()) return false;
  return std::equal(pattern.begin(), pattern.end(), word.begin() + static_cast<std::ptrdiff_t>(offset));
}

Polynomial monomial(const Word& word, const scalar::Polynomial& coefficient,
                    const Polynomial& atoms) {
  Polynomial result;
  result.atoms = atoms.atoms;
  if (!coefficient.empty()) result.terms[word] = coefficient;
  return result;
}

std::vector<RewriteRule> rules_for(const Equality& equality, const NormalizationTheory& theory) {
  std::string reason;
  Type left_type = Type::unknown();
  Type right_type = Type::unknown();
  const auto left = polynomial_from_term(equality.left, theory, left_type, reason);
  reason.clear();
  const auto right = polynomial_from_term(equality.right, theory, right_type, reason);
  if (left.terms.empty() && right.terms.empty()) return {};
  const auto relation = add(left, right, scalar::Rational(-1));
  if (left.terms.size() == 1 && right.terms.size() == 1) {
    const auto left_term = left.terms.begin();
    const auto right_term = right.terms.begin();
    if (left_term->second == scalar::one() && right_term->second == scalar::one() &&
        !left_term->first.empty()) {
      if (left_term->first.size() == 1 && right_term->first.size() == 1) {
        return {{left_term->first, right, equality.label.empty() ? "oriented-substitution" : equality.label}};
      }
      if (left_term->first.size() == right_term->first.size() && !right_term->first.empty()) {
        // Equal-length monomial equalities are commutation-style facts. Orient
        // them to the deterministic lexical representative to avoid rewrite
        // cycles while still accepting either premise orientation.
        if (right_term->first < left_term->first)
          return {{left_term->first, right, equality.label.empty() ? "canonical-commutation" : equality.label}};
        return {{right_term->first, left, equality.label.empty() ? "canonical-commutation" : equality.label}};
      }
      std::vector<RewriteRule> oriented{
          {left_term->first, right, equality.label.empty() ? "oriented-substitution" : equality.label}};
      return oriented;
    }
  }
  // Prefer an explicitly isolated atom as the substitution subject. Without
  // this rule, a relation such as Q = I - P can be oriented as P = Q - I
  // merely because the polynomial map is lexicographically ordered. That is
  // algebraically related, but it destroys premise-directed closure.
  if (left.terms.size() == 1 && right.terms.size() != 1) {
    const auto left_term = left.terms.begin();
    if (left_term->second == scalar::one() && left_term->first.size() == 1)
      return {{left_term->first, right,
               equality.label.empty() ? "oriented-substitution" : equality.label}};
  }
  if (right.terms.size() == 1 && left.terms.size() != 1) {
    const auto right_term = right.terms.begin();
    if (right_term->second == scalar::one() && right_term->first.size() == 1)
      return {{right_term->first, left,
               equality.label.empty() ? "oriented-substitution" : equality.label}};
  }
  std::size_t maximum_word_size = 0;
  for (const auto& [word, coefficient] : relation.terms) {
    if (coefficient == scalar::one() ||
        coefficient == scalar::scale(scalar::one(), scalar::Rational(-1)))
      maximum_word_size = std::max(maximum_word_size, word.size());
  }
  std::vector<RewriteRule> rules;
  bool selected = false;
  for (const auto& [word, coefficient] : relation.terms) {
    if (word.empty() || word.size() != maximum_word_size ||
        (coefficient != scalar::one() &&
         coefficient != scalar::scale(scalar::one(), scalar::Rational(-1))) || selected)
      continue;
    Polynomial rest = relation;
    rest.terms.erase(word);
    const auto sign = coefficient == scalar::one() ? scalar::Rational(-1)
                                                   : scalar::Rational(1);
    // The selected relation coefficient is always ±1. Rebuild the remaining
    // relation with the opposite sign without assuming integer coefficients.
    rest = scale_polynomial(rest, sign);
    rules.push_back({word, rest, equality.label.empty() ? "premise-equality" : equality.label});
    selected = true;
  }
  return rules;
}

std::vector<Polynomial> rewrite_once(const Polynomial& source, const RewriteRule& rule) {
  std::vector<Polynomial> results;
  for (const auto& [word, coefficient] : source.terms) {
    if (word.size() < rule.lhs.size()) continue;
    for (std::size_t offset = 0; offset + rule.lhs.size() <= word.size(); ++offset) {
      if (!contains(word, rule.lhs, offset)) continue;
      Word prefix(word.begin(), word.begin() + static_cast<std::ptrdiff_t>(offset));
      Word suffix(word.begin() + static_cast<std::ptrdiff_t>(offset + rule.lhs.size()), word.end());
      Polynomial replacement = multiply(monomial(prefix, coefficient, source), rule.rhs);
      replacement = multiply(replacement, monomial(suffix, scalar::one(), source));
      Polynomial result = source;
      add_coefficient(result, word,
                      scalar::scale(coefficient, scalar::Rational(-1)));
      result = add(result, replacement);
      results.push_back(std::move(result));
    }
  }
  return results;
}

std::set<std::string> closure(const Polynomial& source, const std::vector<RewriteRule>& rules) {
  std::set<std::string> visited;
  std::deque<Polynomial> pending;
  pending.push_back(source);
  visited.insert(polynomial_canonical(source));
  constexpr std::size_t kMaximumStates = 4096;
  while (!pending.empty() && visited.size() < kMaximumStates) {
    Polynomial current = std::move(pending.front());
    pending.pop_front();
    for (const auto& rule : rules) {
      for (auto next : rewrite_once(current, rule)) {
        const auto key = polynomial_canonical(next);
        if (visited.insert(key).second) pending.push_back(std::move(next));
        if (visited.size() >= kMaximumStates) break;
      }
      if (visited.size() >= kMaximumStates) break;
    }
  }
  return visited;
}

bool same_type(const TermPtr& left, const TermPtr& right) {
  const auto left_type = algebra::infer_type(left);
  const auto right_type = algebra::infer_type(right);
  return left_type.status == algebra::TypeStatus::Valid &&
         right_type.status == algebra::TypeStatus::Valid && left_type.type == right_type.type;
}

struct TermRewriteRule {
  TermPtr from;
  TermPtr to;
  std::string label;
};

std::vector<TermRewriteRule> term_rewrite_rules(const std::vector<Fact>& facts) {
  std::vector<TermRewriteRule> rules;
  for (const auto& fact : facts) {
    if (fact.kind != FactKind::Equality || !fact.equality.left || !fact.equality.right ||
        fact.equality.left->canonical() == fact.equality.right->canonical() ||
        !same_type(fact.equality.left, fact.equality.right))
      continue;
    rules.push_back({fact.equality.left, fact.equality.right, fact.equality.label});
  }
  return rules;
}

std::set<std::string> term_congruence_closure(
    const TermPtr& source, const std::vector<TermRewriteRule>& rules) {
  std::set<std::string> visited;
  std::deque<TermPtr> pending;
  if (!source) return visited;
  pending.push_back(source);
  visited.insert(source->canonical());
  constexpr std::size_t kMaximumTermStates = 1024;
  while (!pending.empty() && visited.size() < kMaximumTermStates) {
    const auto current = pending.front();
    pending.pop_front();
    for (const auto& rule : rules) {
      const auto replacement = substitute(current, rule.from, rule.to);
      if (!replacement.changed() || !replacement.result) continue;
      if (visited.insert(replacement.result->canonical()).second)
        pending.push_back(replacement.result);
      if (visited.size() >= kMaximumTermStates) break;
    }
  }
  return visited;
}

bool term_congruence_matches(const Equality& target, const std::vector<Fact>& facts) {
  const auto rules = term_rewrite_rules(facts);
  const auto left_closure = term_congruence_closure(target.left, rules);
  const auto right_closure = term_congruence_closure(target.right, rules);
  for (const auto& value : left_closure)
    if (right_closure.count(value) != 0) return true;
  return false;
}

bool is_invertible(const TermPtr& term, const std::set<std::string>& known) {
  if (!term) return false;
  if (term->kind() == TermKind::Identity) return true;
  if (known.count(term->canonical()) != 0) return true;
  if (term->kind() == TermKind::Composition && term->operands().size() == 2)
    return is_invertible(term->operands()[0], known) && is_invertible(term->operands()[1], known);
  if (term->kind() == TermKind::InverseCandidate && term->operands().size() == 1)
    return is_invertible(term->operands()[0], known);
  return false;
}

bool composition_parts(const TermPtr& term, TermPtr& outer, TermPtr& inner) {
  if (!term || term->kind() != TermKind::Composition || term->operands().size() != 2)
    return false;
  outer = term->operands()[0];
  inner = term->operands()[1];
  return outer && inner;
}

bool identity_space(const TermPtr& term, Type& space) {
  if (!term || term->kind() != TermKind::Identity) return false;
  const auto type = algebra::infer_type(term);
  if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
      type.type.domain() != type.type.codomain())
    return false;
  space = type.type.domain();
  return true;
}

bool idempotent_relation(const Equality& equality, TermPtr& value) {
  TermPtr left_outer;
  TermPtr left_inner;
  if (composition_parts(equality.left, left_outer, left_inner) &&
      left_outer->canonical() == left_inner->canonical() && equality.right &&
      equality.right->canonical() == left_outer->canonical()) {
    value = left_outer;
    return true;
  }
  TermPtr right_outer;
  TermPtr right_inner;
  if (composition_parts(equality.right, right_outer, right_inner) &&
      right_outer->canonical() == right_inner->canonical() && equality.left &&
      equality.left->canonical() == right_outer->canonical()) {
    value = right_outer;
    return true;
  }
  return false;
}

bool one_sided_inverse_relation(const Equality& equality, TermPtr& left,
                                TermPtr& right, Type& space) {
  auto inspect = [&](const TermPtr& product, const TermPtr& identity) {
    if (!composition_parts(product, left, right) || !identity_space(identity, space)) return false;
    const auto left_type = algebra::infer_type(left);
    const auto right_type = algebra::infer_type(right);
    if (left_type.status != algebra::TypeStatus::Valid ||
        right_type.status != algebra::TypeStatus::Valid ||
        !left_type.type.is_operator() || !right_type.type.is_operator() ||
        left_type.type != right_type.type || left_type.type.domain() != space ||
        left_type.type.codomain() != space)
      return false;
    return true;
  };
  if (inspect(equality.left, equality.right)) return true;
  if (inspect(equality.right, equality.left)) return true;
  return false;
}

bool commutation_relation(const Equality& equality, TermPtr& left, TermPtr& right) {
  TermPtr left_outer;
  TermPtr left_inner;
  TermPtr right_outer;
  TermPtr right_inner;
  if (!composition_parts(equality.left, left_outer, left_inner) ||
      !composition_parts(equality.right, right_outer, right_inner))
    return false;
  if (left_outer->canonical() == right_inner->canonical() &&
      left_inner->canonical() == right_outer->canonical()) {
    left = left_outer;
    right = left_inner;
    return true;
  }
  return false;
}

bool scalar_identity_multiple(const TermPtr& term, TermPtr& coefficient,
                              Type& space, std::string& field) {
  if (!term) return false;
  if (term->kind() == TermKind::Identity) {
    const auto type = algebra::infer_type(term);
    if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
        type.type.domain() != type.type.codomain())
      return false;
    space = type.type.domain();
    field = type.type.scalar_field();
    coefficient = Term::scalar("1", field);
    return true;
  }
  if (term->kind() != TermKind::ScalarMultiplication || term->operands().size() != 2)
    return false;
  const auto scalar_type = algebra::infer_type(term->operands()[0]);
  if (scalar_type.status != algebra::TypeStatus::Valid || !scalar_type.type.is_scalar())
    return false;
  TermPtr inner_coefficient;
  if (!scalar_identity_multiple(term->operands()[1], inner_coefficient, space, field))
    return false;
  coefficient = Term::scale(term->operands()[0], inner_coefficient);
  return true;
}

bool affine_resolvent(const TermPtr& term, TermPtr& base, TermPtr& parameter,
                      Type& space, std::string& field) {
  if (!term || term->kind() != TermKind::Addition || term->operands().size() != 2)
    return false;
  for (std::size_t index = 0; index < 2; ++index) {
    const auto& possible_base = term->operands()[index];
    const auto& possible_shift = term->operands()[1 - index];
    const auto base_type = algebra::infer_type(possible_base);
    if (base_type.status != algebra::TypeStatus::Valid || !base_type.type.is_operator() ||
        base_type.type.domain() != base_type.type.codomain())
      continue;
    TermPtr coefficient;
    Type identity_space_type = Type::unknown();
    std::string identity_field;
    if (!scalar_identity_multiple(possible_shift, coefficient, identity_space_type,
                                  identity_field) ||
        identity_space_type != base_type.type.domain() ||
        identity_field != base_type.type.scalar_field())
      continue;
    base = possible_base;
    space = identity_space_type;
    field = identity_field;
    parameter = Term::scale(Term::scalar("-1", field), coefficient);
    return algebra::infer_type(parameter).status == algebra::TypeStatus::Valid;
  }
  return false;
}

std::vector<Fact> expanded_facts(const ProofContext& context,
                                 const NormalizationTheory& theory) {
  (void)theory;
  const auto base_facts = context.facts;
  std::vector<Fact> facts = base_facts;
  std::set<std::string> invertible;
  for (const auto& fact : base_facts)
    if (fact.kind == FactKind::Invertible && fact.term) invertible.insert(fact.term->canonical());
  for (const auto& fact : base_facts) {
    if (fact.kind != FactKind::Invertible || !fact.term) continue;
    const auto type = algebra::infer_type(fact.term);
    if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator()) continue;
    const auto inverse = Term::inverse(fact.term);
    facts.push_back(Fact::equality_fact({Term::compose(fact.term, inverse),
                                         Term::identity(type.type.codomain(), type.type.scalar_field()),
                                         "inverse-right-law"}));
    facts.push_back(Fact::equality_fact({Term::compose(inverse, fact.term),
                                         Term::identity(type.type.domain(), type.type.scalar_field()),
                                         "inverse-left-law"}));
    facts.push_back(Fact::equality_fact({Term::adjoint(inverse),
                                         Term::inverse(Term::adjoint(fact.term)),
                                         "adjoint-inverse-law"}));
  }
  // Close the commutation facts under distributivity over an explicitly
  // represented sum. This is a general congruence step: if T commutes with
  // B and with C, it commutes with B+C. It is materialized as an equality
  // premise so the ordinary typed rewrite kernel can replay it.
  std::vector<std::pair<TermPtr, TermPtr>> commutations;
  std::vector<Fact> commutation_facts;
  for (const auto& fact : base_facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr left;
    TermPtr right;
    if (commutation_relation(fact.equality, left, right)) {
      commutations.emplace_back(left, right);
      commutation_facts.push_back(fact);
    }
  }
  for (const auto& [outer, first] : commutations) {
    for (const auto& [other_outer, second] : commutations) {
      if (outer->canonical() != other_outer->canonical() ||
          first->canonical() == second->canonical())
        continue;
      const auto derived = Fact::equality_fact({
          Term::compose(outer, Term::add(first, second)),
          Term::compose(Term::add(first, second), outer),
          "commute-with-sum"});
      facts.push_back(derived);
      commutation_facts.push_back(derived);
    }
  }
  for (const auto& fact : commutation_facts) {
    if (fact.kind != FactKind::Equality) continue;
    const auto left = fact.equality.left;
    const auto right = fact.equality.right;
    if (!left || !right || left->kind() != TermKind::Composition ||
        right->kind() != TermKind::Composition || left->operands().size() != 2 ||
        right->operands().size() != 2)
      continue;
    const auto& left_outer = left->operands()[0];
    const auto& left_inner = left->operands()[1];
    const auto& right_outer = right->operands()[0];
    const auto& right_inner = right->operands()[1];
    if (left_outer->canonical() != right_inner->canonical() ||
        left_inner->canonical() != right_outer->canonical())
      continue;
    if (is_invertible(left_inner, invertible)) {
      facts.push_back(Fact::equality_fact({
          Term::compose(left_outer, Term::inverse(left_inner)),
          Term::compose(Term::inverse(left_inner), left_outer),
          "commute-with-inverse"}));
    }
    if (is_invertible(left_outer, invertible)) {
      facts.push_back(Fact::equality_fact({
          Term::compose(Term::inverse(left_outer), left_inner),
          Term::compose(left_inner, Term::inverse(left_outer)),
          "inverse-commutes-with-right"}));
    }
    if (is_invertible(left_outer, invertible) && is_invertible(left_inner, invertible)) {
      facts.push_back(Fact::equality_fact({
          Term::compose(Term::inverse(left_outer), Term::inverse(left_inner)),
          Term::compose(Term::inverse(left_inner), Term::inverse(left_outer)),
          "inverse-inverse-commutation"}));
    }
  }
  for (const auto& fact : base_facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr idempotent;
    if (idempotent_relation(fact.equality, idempotent) &&
        is_invertible(idempotent, invertible)) {
      const auto type = algebra::infer_type(idempotent);
      if (type.status == algebra::TypeStatus::Valid && type.type.is_operator() &&
          type.type.domain() == type.type.codomain()) {
        facts.push_back(Fact::equality_fact({
            idempotent, Term::identity(type.type.domain(), type.type.scalar_field()),
            "invertible-idempotent-law"}));
      }
    }
    if (check_side_condition(context, SideCondition::finite_dimensional()).satisfied()) {
      TermPtr left;
      TermPtr right;
      Type space = Type::unknown();
      if (one_sided_inverse_relation(fact.equality, left, right, space)) {
        facts.push_back(Fact::equality_fact({
            Term::compose(right, left),
            Term::identity(space, algebra::infer_type(left).type.scalar_field()),
            "finite-dimensional-one-sided-inverse-law"}));
      }
    }
  }
  // Product inverse is a generic law, but only when both operands are known
  // invertible. It is intentionally generated from facts, never from a case ID.
  std::vector<TermPtr> known_terms;
  for (const auto& fact : base_facts)
    if (fact.kind == FactKind::Invertible && fact.term) known_terms.push_back(fact.term);
  for (const auto& left : known_terms) {
    for (const auto& right : known_terms) {
      facts.push_back(Fact::equality_fact({
          Term::inverse(Term::compose(left, right)),
          Term::compose(Term::inverse(right), Term::inverse(left)),
          "inverse-composition-law"}));
    }
  }
  return facts;
}

ProofResult prove_internal(const Equality& target, const ProofContext& context,
                           const NormalizationTheory& theory, bool allow_inverse_witness);

bool inverse_witness(const Equality& target, const ProofContext& context,
                     const NormalizationTheory& theory) {
  TermPtr inverse_term;
  TermPtr candidate;
  if (target.left && target.left->kind() == TermKind::InverseCandidate &&
      target.left->operands().size() == 1) {
    inverse_term = target.left;
    candidate = target.right;
  } else if (target.right && target.right->kind() == TermKind::InverseCandidate &&
             target.right->operands().size() == 1) {
    inverse_term = target.right;
    candidate = target.left;
  } else {
    return false;
  }
  const auto value = inverse_term->operands()[0];
  const auto value_type = algebra::infer_type(value);
  const auto candidate_type = algebra::infer_type(candidate);
  if (value_type.status != algebra::TypeStatus::Valid ||
      candidate_type.status != algebra::TypeStatus::Valid ||
      !value_type.type.is_operator() || !candidate_type.type.is_operator() ||
      candidate_type.type != Type::operator_type(value_type.type.codomain(),
                                                 value_type.type.domain(),
                                                 value_type.type.scalar_field()))
    return false;
  const Equality right_witness{Term::compose(value, candidate),
                               Term::identity(value_type.type.codomain()),
                               "inverse-witness-right"};
  const Equality left_witness{Term::compose(candidate, value),
                              Term::identity(value_type.type.domain()),
                              "inverse-witness-left"};
  return prove_internal(right_witness, context, theory, false).proved() &&
         prove_internal(left_witness, context, theory, false).proved();
}

bool identity_term(const TermPtr& term, Type& space) {
  if (!term || term->kind() != TermKind::Identity) return false;
  const auto type = algebra::infer_type(term);
  if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
      type.type.domain() != type.type.codomain())
    return false;
  space = type.type.domain();
  return true;
}

bool negative_composition(const TermPtr& term, TermPtr& left, TermPtr& right) {
  if (!term || term->kind() != TermKind::ScalarMultiplication ||
      term->operands().size() != 2)
    return false;
  const auto& scalar = term->operands()[0];
  if (!scalar || scalar->kind() != TermKind::ScalarLiteral || scalar->name() != "-1")
    return false;
  return composition_parts(term->operands()[1], left, right);
}

bool one_minus_product(const TermPtr& term, TermPtr& left, TermPtr& right,
                       Type& space) {
  if (!term || term->kind() != TermKind::Addition || term->operands().size() != 2)
    return false;
  TermPtr product_left;
  TermPtr product_right;
  if (identity_term(term->operands()[0], space) &&
      negative_composition(term->operands()[1], product_left, product_right)) {
    left = product_left;
    right = product_right;
  } else if (identity_term(term->operands()[1], space) &&
             negative_composition(term->operands()[0], product_left, product_right)) {
    left = product_left;
    right = product_right;
  } else {
    return false;
  }
  const auto left_type = algebra::infer_type(left);
  const auto right_type = algebra::infer_type(right);
  return left_type.status == algebra::TypeStatus::Valid &&
         right_type.status == algebra::TypeStatus::Valid && left_type.type.is_operator() &&
         right_type.type.is_operator() && left_type.type == right_type.type &&
         left_type.type.domain() == space && left_type.type.codomain() == space;
}

bool context_knows_invertible(const TermPtr& term, const ProofContext& context) {
  if (!term) return false;
  if (property_rules::find(property::PropertyKind::Invertible, term, context).has_value())
    return true;
  return check_side_condition(context, SideCondition::invertible(term)).satisfied();
}

struct ResolventDescriptor {
  TermPtr resolvent;
  TermPtr base;
  TermPtr parameter;
  Type space{Type::unknown()};
  std::string field;
};

std::optional<std::string> normalized_canonical(const TermPtr& term,
                                                const NormalizationTheory& theory) {
  const auto normalized = normalization::normalize(term, theory);
  if (!normalized.valid() || !normalized.term) return std::nullopt;
  return normalized.term->canonical();
}

bool resolvent_identity_matches(const Equality& target, const ProofContext& context,
                                const NormalizationTheory& theory) {
  std::vector<ResolventDescriptor> resolvents;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Invertible || !fact.term) continue;
    ResolventDescriptor descriptor;
    if (affine_resolvent(fact.term, descriptor.base, descriptor.parameter,
                         descriptor.space, descriptor.field)) {
      descriptor.resolvent = Term::inverse(fact.term);
      resolvents.push_back(std::move(descriptor));
    }
  }
  const auto target_left = normalized_canonical(target.left, theory);
  const auto target_right = normalized_canonical(target.right, theory);
  if (!target_left || !target_right) return false;
  for (const auto& lambda : resolvents) {
    for (const auto& mu : resolvents) {
      if (lambda.base->canonical() != mu.base->canonical() ||
          lambda.resolvent->canonical() == mu.resolvent->canonical())
        continue;
      const auto coefficient = Term::add(
          lambda.parameter,
          Term::scale(Term::scalar("-1", lambda.field), mu.parameter));
      const auto expected_left = Term::add(
          lambda.resolvent,
          Term::scale(Term::scalar("-1", lambda.field), mu.resolvent));
      const auto expected_right = Term::scale(
          coefficient, Term::compose(lambda.resolvent, mu.resolvent));
      const auto left = normalized_canonical(expected_left, theory);
      const auto right = normalized_canonical(expected_right, theory);
      if (!left || !right) continue;
      if ((*target_left == *left && *target_right == *right) ||
          (*target_left == *right && *target_right == *left))
        return true;
    }
  }
  return false;
}

bool inverse_intertwining_matches(const Equality& target, const ProofContext& context,
                                  const NormalizationTheory& theory) {
  struct ComplementProduct {
    TermPtr term;
    TermPtr left;
    TermPtr right;
    Type space{Type::unknown()};
  };
  std::vector<ComplementProduct> products;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Invertible || !fact.term) continue;
    ComplementProduct product;
    if (one_minus_product(fact.term, product.left, product.right, product.space)) {
      product.term = fact.term;
      products.push_back(std::move(product));
    }
  }
  const auto target_left = normalized_canonical(target.left, theory);
  const auto target_right = normalized_canonical(target.right, theory);
  if (!target_left || !target_right) return false;
  for (const auto& first : products) {
    for (const auto& second : products) {
      if (first.left->canonical() != second.right->canonical() ||
          first.right->canonical() != second.left->canonical())
        continue;
      const auto expected_left = Term::compose(Term::inverse(first.term), first.left);
      const auto expected_right = Term::compose(first.left, Term::inverse(second.term));
      const auto left = normalized_canonical(expected_left, theory);
      const auto right = normalized_canonical(expected_right, theory);
      if (!left || !right) continue;
      if ((*target_left == *left && *target_right == *right) ||
          (*target_left == *right && *target_right == *left))
        return true;
    }
  }
  return false;
}

bool normal_relation(const Equality& equality, TermPtr& value) {
  auto inspect = [&](const TermPtr& left, const TermPtr& right) {
    TermPtr left_outer;
    TermPtr left_inner;
    TermPtr right_outer;
    TermPtr right_inner;
    if (!composition_parts(left, left_outer, left_inner) ||
        !composition_parts(right, right_outer, right_inner) ||
        left_outer->kind() != TermKind::Adjoint ||
        right_inner->kind() != TermKind::Adjoint ||
        left_outer->operands().size() != 1 || right_inner->operands().size() != 1)
      return false;
    if (left_outer->operands()[0]->canonical() != right_outer->canonical() ||
        left_inner->canonical() != right_inner->operands()[0]->canonical())
      return false;
    value = left_inner;
    return value && value->canonical() == right_outer->canonical();
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool intertwining_relation(const Equality& equality, TermPtr& left, TermPtr& middle,
                           TermPtr& right) {
  auto inspect = [&](const TermPtr& lhs, const TermPtr& rhs) {
    TermPtr lhs_left;
    TermPtr lhs_middle;
    TermPtr rhs_middle;
    TermPtr rhs_right;
    if (!composition_parts(lhs, lhs_left, lhs_middle) ||
        !composition_parts(rhs, rhs_middle, rhs_right))
      return false;
    if (lhs_middle->canonical() != rhs_middle->canonical()) return false;
    left = lhs_left;
    middle = lhs_middle;
    right = rhs_right;
    return true;
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool same_term(const TermPtr& left, const TermPtr& right) {
  return left && right && left->canonical() == right->canonical();
}

bool context_has_normal(const TermPtr& value, const ProofContext& context) {
  if (property_rules::find(property::PropertyKind::Normal, value, context).has_value())
    return true;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr candidate;
    if (normal_relation(fact.equality, candidate) && same_term(candidate, value)) return true;
  }
  return false;
}

bool context_has_commutation(const TermPtr& left, const TermPtr& right,
                             const ProofContext& context);

bool commutes_under_context(const TermPtr& left, const TermPtr& right,
                            const ProofContext& context) {
  if (!left || !right) return false;
  if (same_term(left, right)) return true;
  if (context_has_commutation(left, right, context)) return true;

  // If a value is a sum or product, it commutes with another value when each
  // of its components does. This is the reusable closure behind pairwise
  // commutation of finite sums/products; it does not assume commutativity
  // merely from the outer syntax.
  if ((left->kind() == TermKind::Addition || left->kind() == TermKind::Composition) &&
      left->operands().size() == 2) {
    return commutes_under_context(left->operands()[0], right, context) &&
           commutes_under_context(left->operands()[1], right, context);
  }
  if ((right->kind() == TermKind::Addition || right->kind() == TermKind::Composition) &&
      right->operands().size() == 2) {
    return commutes_under_context(left, right->operands()[0], context) &&
           commutes_under_context(left, right->operands()[1], context);
  }
  return false;
}

bool normal_under_context(const TermPtr& value, const ProofContext& context) {
  if (!value) return false;
  if (context_has_normal(value, context)) return true;
  if ((value->kind() == TermKind::Addition || value->kind() == TermKind::Composition) &&
      value->operands().size() == 2) {
    const auto& left = value->operands()[0];
    const auto& right = value->operands()[1];
    return normal_under_context(left, context) && normal_under_context(right, context) &&
           commutes_under_context(left, right, context);
  }
  return false;
}

bool inverse_commutation_matches(const Equality& target, const ProofContext& context) {
  TermPtr left;
  TermPtr right;
  if (!commutation_relation(target, left, right)) return false;

  const auto commutes_with_inverse = [&](const TermPtr& commuting,
                                         const TermPtr& inverse_term) {
    if (!inverse_term || inverse_term->kind() != TermKind::InverseCandidate ||
        inverse_term->operands().size() != 1)
      return false;
    const auto base = inverse_term->operands()[0];
    return context_knows_invertible(base, context) &&
           commutes_under_context(commuting, base, context);
  };
  return commutes_with_inverse(left, right) || commutes_with_inverse(right, left);
}

bool context_has_commutation(const TermPtr& left, const TermPtr& right,
                             const ProofContext& context) {
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr candidate_left;
    TermPtr candidate_right;
    if (!commutation_relation(fact.equality, candidate_left, candidate_right)) continue;
    if ((same_term(candidate_left, left) && same_term(candidate_right, right)) ||
        (same_term(candidate_left, right) && same_term(candidate_right, left)))
      return true;
  }
  return false;
}

bool context_has_idempotence(const TermPtr& value, const ProofContext& context) {
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr candidate;
    if (idempotent_relation(fact.equality, candidate) && same_term(candidate, value)) return true;
  }
  return false;
}

bool power_of(const TermPtr& term, const TermPtr& base, std::size_t& exponent) {
  if (!term || !base) return false;
  if (same_term(term, base)) {
    exponent = 1;
    return true;
  }
  TermPtr outer;
  TermPtr inner;
  if (!composition_parts(term, outer, inner) || !same_term(inner, base)) return false;
  std::size_t prefix_exponent = 0;
  if (!power_of(outer, base, prefix_exponent)) return false;
  exponent = prefix_exponent + 1;
  return true;
}

std::optional<PowerZeroDerivation> find_power_zero_derivation(
    const TermPtr& value, const ProofContext& context) {
  if (!value) return std::nullopt;

  // Direct nilpotence: value^n = 0 for n > 1.
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    const auto inspect = [&](const TermPtr& power_term, const TermPtr& zero) {
      if (!zero || zero->kind() != TermKind::Zero) return false;
      std::size_t exponent = 0;
      if (!power_of(power_term, value, exponent) || exponent <= 1) return false;
      return true;
    };
    if (inspect(fact.equality.left, fact.equality.right)) {
      std::size_t exponent = 0;
      power_of(fact.equality.left, value, exponent);
      return PowerZeroDerivation{value, value, 1, exponent, fact.equality};
    }
    if (inspect(fact.equality.right, fact.equality.left)) {
      std::size_t exponent = 0;
      power_of(fact.equality.right, value, exponent);
      return PowerZeroDerivation{value, value, 1, exponent, fact.equality};
    }
  }

  // Derived nilpotence: if value = base^k and base^n = 0 with k | n, then
  // value^(n/k) = base^n = 0. The divisibility check is purely structural and
  // therefore works for arbitrary powers without a target-specific rule.
  TermPtr outer;
  TermPtr base;
  std::size_t value_exponent = 0;
  if (!composition_parts(value, outer, base) ||
      !power_of(value, base, value_exponent) || value_exponent <= 1)
    return std::nullopt;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    const auto inspect = [&](const TermPtr& power_term, const TermPtr& zero) {
      if (!zero || zero->kind() != TermKind::Zero) return false;
      std::size_t base_exponent = 0;
      return power_of(power_term, base, base_exponent) && base_exponent > 1 &&
             base_exponent % value_exponent == 0;
    };
    if (inspect(fact.equality.left, fact.equality.right)) {
      std::size_t base_exponent = 0;
      power_of(fact.equality.left, base, base_exponent);
      return PowerZeroDerivation{value, base, value_exponent, base_exponent,
                                 fact.equality};
    }
    if (inspect(fact.equality.right, fact.equality.left)) {
      std::size_t base_exponent = 0;
      power_of(fact.equality.right, base, base_exponent);
      return PowerZeroDerivation{value, base, value_exponent, base_exponent,
                                 fact.equality};
    }
  }
  return std::nullopt;
}

bool matches_equality(const Equality& target, const TermPtr& expected_left,
                     const TermPtr& expected_right, const NormalizationTheory& theory) {
  const auto target_left = normalized_canonical(target.left, theory);
  const auto target_right = normalized_canonical(target.right, theory);
  const auto left = normalized_canonical(expected_left, theory);
  const auto right = normalized_canonical(expected_right, theory);
  if (!target_left || !target_right || !left || !right) return false;
  return (*target_left == *left && *target_right == *right) ||
         (*target_left == *right && *target_right == *left);
}

bool structural_replace(const TermPtr& source, const TermPtr& from,
                        const TermPtr& to, TermPtr& result) {
  if (!source || !from || !to) return false;
  if (same_term(source, from)) {
    result = to;
    return true;
  }
  switch (source->kind()) {
    case TermKind::Symbol:
    case TermKind::ScalarLiteral:
    case TermKind::Zero:
    case TermKind::Identity:
      result = source;
      return true;
    case TermKind::Addition:
    case TermKind::ScalarMultiplication:
    case TermKind::Composition:
    case TermKind::Commutator: {
      if (source->operands().size() != 2) return false;
      TermPtr left;
      TermPtr right;
      if (!structural_replace(source->operands()[0], from, to, left) ||
          !structural_replace(source->operands()[1], from, to, right))
        return false;
      if (source->kind() == TermKind::Addition) result = Term::add(left, right);
      else if (source->kind() == TermKind::ScalarMultiplication) result = Term::scale(left, right);
      else if (source->kind() == TermKind::Composition) result = Term::compose(left, right);
      else result = Term::commutator(left, right);
      return true;
    }
    case TermKind::Adjoint:
    case TermKind::InverseCandidate: {
      if (source->operands().size() != 1) return false;
      TermPtr operand;
      if (!structural_replace(source->operands()[0], from, to, operand)) return false;
      result = source->kind() == TermKind::Adjoint ? Term::adjoint(operand)
                                                   : Term::inverse(operand);
      return true;
    }
    case TermKind::Restriction: {
      if (source->operands().size() != 2) return false;
      TermPtr value;
      if (!structural_replace(source->operands()[0], from, to, value)) return false;
      const auto subspace = algebra::infer_type(source->operands()[1]);
      if (subspace.status != algebra::TypeStatus::Valid || !subspace.type.is_space())
        return false;
      result = Term::restriction(value, subspace.type);
      return true;
    }
  }
  return false;
}

bool similarity_relation(const Equality& equality, TermPtr& source, TermPtr& image,
                         TermPtr& similarity) {
  const auto flatten = [&](const auto& self, const TermPtr& term,
                           std::vector<TermPtr>& factors) -> void {
    if (term && term->kind() == TermKind::Composition && term->operands().size() == 2) {
      self(self, term->operands()[0], factors);
      self(self, term->operands()[1], factors);
    } else if (term) {
      factors.push_back(term);
    }
  };

  const auto product = [](const std::vector<TermPtr>& factors, std::size_t first,
                          std::size_t last) -> TermPtr {
    if (first >= last || last > factors.size()) return nullptr;
    TermPtr result = factors[first];
    for (std::size_t index = first + 1; index < last; ++index)
      result = Term::compose(result, factors[index]);
    return result;
  };

  const auto is_identity = [](const TermPtr& term) {
    return term && term->kind() == TermKind::Identity;
  };

  const auto inspect = [&](const TermPtr& simple, const TermPtr& conjugate) {
    if (!simple || !conjugate) return false;
    if (!same_type(simple, conjugate)) return false;
    std::vector<TermPtr> factors;
    flatten(flatten, conjugate, factors);
    factors.erase(std::remove_if(factors.begin(), factors.end(), is_identity), factors.end());
    if (factors.size() < 3 || factors.back()->kind() != TermKind::InverseCandidate ||
        factors.back()->operands().size() != 1 ||
        !same_term(factors.back()->operands()[0], factors.front()))
      return false;
    source = product(factors, 1, factors.size() - 1);
    image = simple;
    similarity = factors[0];
    const auto similarity_type = algebra::infer_type(similarity);
    return source && image && similarity && same_type(source, image) &&
           similarity_type.status == algebra::TypeStatus::Valid &&
           similarity_type.type.is_operator() &&
           similarity_type.type.domain() == similarity_type.type.codomain();
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool similarity_polynomial_transport_matches(const Equality& target,
                                              const ProofContext& context,
                                              const NormalizationTheory& theory) {
  struct SimilarityMap {
    TermPtr source;
    TermPtr image;
    TermPtr similarity;
  };
  std::vector<SimilarityMap> maps;
  for (const auto& similarity_fact : context.facts) {
    if (similarity_fact.kind != FactKind::Equality) continue;
    TermPtr source;
    TermPtr image;
    TermPtr similarity;
    if (!similarity_relation(similarity_fact.equality, source, image, similarity) ||
        !context_knows_invertible(similarity, context))
      continue;
    maps.push_back({source, image, similarity});
  }

  // A similarity fact is a directed, premise-backed rewrite. Closing these
  // maps transitively lets a polynomial identity travel through a chain of
  // independently proved conjugations, without naming a target expression.
  constexpr std::size_t kMaximumTransportStates = 512;
  for (const auto& polynomial_fact : context.facts) {
    if (polynomial_fact.kind != FactKind::Equality) continue;
    const auto inspect = [&](const TermPtr& expression, const TermPtr& zero) {
      if (!expression || !zero || zero->kind() != TermKind::Zero) return false;
      std::deque<TermPtr> pending;
      std::set<std::string> visited;
      pending.push_back(expression);
      visited.insert(expression->canonical());
      while (!pending.empty() && visited.size() <= kMaximumTransportStates) {
        const auto current = pending.front();
        pending.pop_front();
        if (matches_equality(target, current, zero, theory)) return true;
        for (const auto& map : maps) {
          const auto replacement = substitute(current, map.source, map.image);
          if (!replacement.changed() || !replacement.result) continue;
          if (visited.insert(replacement.result->canonical()).second)
            pending.push_back(replacement.result);
        }
      }
      return false;
    };
    if (inspect(polynomial_fact.equality.left, polynomial_fact.equality.right) ||
        inspect(polynomial_fact.equality.right, polynomial_fact.equality.left))
      return true;
  }
  return false;
}

bool negative_product(const TermPtr& term, TermPtr& left, TermPtr& right) {
  if (!term || term->kind() != TermKind::ScalarMultiplication ||
      term->operands().size() != 2)
    return false;
  const auto scalar = term->operands()[0];
  if (!scalar || scalar->kind() != TermKind::ScalarLiteral || scalar->name() != "-1")
    return false;
  return composition_parts(term->operands()[1], left, right);
}

bool commutator_identity_relation(const Equality& equality, TermPtr& left,
                                  TermPtr& right, const NormalizationTheory& theory) {
  TermPtr identity;
  TermPtr expression;
  if (equality.left && equality.left->kind() == TermKind::Identity) {
    identity = equality.left;
    expression = equality.right;
  } else if (equality.right && equality.right->kind() == TermKind::Identity) {
    identity = equality.right;
    expression = equality.left;
  } else {
    return false;
  }
  if (!expression) return false;
  if (expression->kind() == TermKind::Commutator && expression->operands().size() == 2) {
    left = expression->operands()[0];
    right = expression->operands()[1];
    return true;
  }
  if (expression->kind() != TermKind::Addition || expression->operands().size() != 2)
    return false;
  TermPtr first_left;
  TermPtr first_right;
  TermPtr second_left;
  TermPtr second_right;
  if (composition_parts(expression->operands()[0], first_left, first_right) &&
      negative_product(expression->operands()[1], second_left, second_right)) {
    left = first_left;
    right = first_right;
  } else if (negative_product(expression->operands()[0], first_left, first_right) &&
             composition_parts(expression->operands()[1], second_left, second_right)) {
    left = second_left;
    right = second_right;
  } else {
    return false;
  }
  return matches_equality({expression, identity, {}}, Term::commutator(left, right), identity,
                          theory);
}

bool banach_commutator_contradiction(const Equality& target,
                                     const ProofContext& context,
                                     const NormalizationTheory& theory) {
  if (!check_side_condition(context, SideCondition::banach_algebra()).satisfied() ||
      !target.left || !target.right)
    return false;
  const auto is_zero_identity =
      (target.left->kind() == TermKind::Zero && target.right->kind() == TermKind::Identity) ||
      (target.right->kind() == TermKind::Zero && target.left->kind() == TermKind::Identity);
  if (!is_zero_identity) return false;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr left;
    TermPtr right;
    if (commutator_identity_relation(fact.equality, left, right, theory)) return true;
  }
  return false;
}

std::optional<std::string> hilbert_property_match(const Equality& target,
                                                   const ProofContext& context,
                                                   const NormalizationTheory& theory) {
  (void)theory;
  if (!check_side_condition(context, SideCondition::hilbert_space()).satisfied())
    return std::nullopt;

  // Fuglede-style commutation closure: a bounded operator commuting with a
  // normal operator also commutes with its adjoint.
  TermPtr commuting_left;
  TermPtr commuting_right;
  if (commutation_relation(target, commuting_left, commuting_right) &&
      commuting_right->kind() == TermKind::Adjoint &&
      commuting_right->operands().size() == 1) {
    const auto normal_value = commuting_right->operands()[0];
    if (context_has_normal(normal_value, context) &&
        context_has_commutation(commuting_left, normal_value, context))
      return "normal-adjoint-commutation";
  }

  // Intertwining closure for two normal operators.
  TermPtr left_operator;
  TermPtr intertwiner;
  TermPtr right_operator;
  if (intertwining_relation(target, left_operator, intertwiner, right_operator) &&
      left_operator->kind() == TermKind::Adjoint &&
      right_operator->kind() == TermKind::Adjoint &&
      left_operator->operands().size() == 1 && right_operator->operands().size() == 1) {
    const auto original_left = left_operator->operands()[0];
    const auto original_right = right_operator->operands()[0];
    for (const auto& fact : context.facts) {
      if (fact.kind != FactKind::Equality) continue;
      TermPtr fact_left;
      TermPtr fact_middle;
      TermPtr fact_right;
      if (intertwining_relation(fact.equality, fact_left, fact_middle, fact_right) &&
          same_term(fact_left, original_left) && same_term(fact_middle, intertwiner) &&
          same_term(fact_right, original_right) &&
          context_has_normal(original_left, context) &&
          context_has_normal(original_right, context))
        return "normal-intertwining-adjoint";
    }
  }

  // Products and sums of commuting normal operators remain normal.
  TermPtr normal_value;
  if (normal_relation(target, normal_value) && normal_value &&
      (normal_value->kind() == TermKind::Composition ||
       normal_value->kind() == TermKind::Addition) &&
      normal_value->operands().size() == 2) {
    if (normal_under_context(normal_value, context))
      return normal_value->kind() == TermKind::Composition
                 ? "commuting-normal-product"
                 : "commuting-normal-sum";
  }

  // A normal nilpotent operator is zero. The nilpotent premise is accepted
  // at any positive power greater than one and is never synthesized from the
  // target itself.
  if ((target.left && target.left->kind() == TermKind::Zero) ||
      (target.right && target.right->kind() == TermKind::Zero)) {
    const auto value = target.left->kind() == TermKind::Zero ? target.right : target.left;
    if (normal_under_context(value, context) && find_power_zero_derivation(value, context))
      return "normal-nilpotent-zero";
    if (value && value->kind() == TermKind::Symbol) {
      for (const auto& fact : context.facts) {
        if (fact.kind != FactKind::Equality) continue;
        TermPtr product_left;
        TermPtr product_right;
        TermPtr zero;
        const auto inspect = [&](const TermPtr& product, const TermPtr& other) {
          if (!composition_parts(product, product_left, product_right) ||
              product_left->kind() != TermKind::Adjoint ||
              product_left->operands().size() != 1 ||
              !same_term(product_left->operands()[0], value) ||
              !same_term(product_right, value) || !other ||
              other->kind() != TermKind::Zero)
            return false;
          return true;
        };
        if (inspect(fact.equality.left, fact.equality.right) ||
            inspect(fact.equality.right, fact.equality.left))
          return "positive-zero";
      }
    }
  }

  // A normal idempotent is self-adjoint.
  TermPtr self_adjoint_value;
  if (target.left && target.left->kind() == TermKind::Adjoint &&
      target.left->operands().size() == 1 && same_term(target.right, target.left->operands()[0]))
    self_adjoint_value = target.right;
  else if (target.right && target.right->kind() == TermKind::Adjoint &&
           target.right->operands().size() == 1 && same_term(target.left, target.right->operands()[0]))
    self_adjoint_value = target.left;
  if (self_adjoint_value && normal_under_context(self_adjoint_value, context) &&
      context_has_idempotence(self_adjoint_value, context))
    return "normal-idempotent-self-adjoint";

  return std::nullopt;
}

std::optional<std::string> property_judgment_match(const Equality& target,
                                                    const ProofContext& context) {
  // These matches are regime-independent when the corresponding property
  // judgment is already authoritative. Semantic closure that needs a Hilbert
  // assumption remains in hilbert_property_match below.
  TermPtr value;
  if (normal_relation(target, value)) {
    if (const auto judgment =
            property_rules::find(property::PropertyKind::Normal, value, context))
      return judgment->derivation_rule.empty() ? "property-judgment-normal"
                                               : judgment->derivation_rule;
  }
  if (target.left && target.left->kind() == TermKind::Adjoint &&
      target.left->operands().size() == 1 && same_term(target.right, target.left->operands()[0]))
    value = target.right;
  else if (target.right && target.right->kind() == TermKind::Adjoint &&
           target.right->operands().size() == 1 && same_term(target.left, target.right->operands()[0]))
    value = target.left;
  else
    value.reset();
  if (value) {
    if (const auto judgment =
            property_rules::find(property::PropertyKind::SelfAdjoint, value, context))
      return judgment->derivation_rule.empty() ? "property-judgment-self-adjoint"
                                               : judgment->derivation_rule;
  }
  return std::nullopt;
}

ProofResult prove_internal(const Equality& target, const ProofContext& context,
                           const NormalizationTheory& theory, bool allow_inverse_witness) {
  ProofResult result;
  result.certificate.target = target;
  result.certificate.context_id = context.id;
  result.certificate.regime_id = context.regime_id;
  result.certificate.theory_id = "operator-algebra-v1";
  if (!target.left || !target.right) {
    result.status = ProofStatus::Rejected;
    result.reason = "equality has a null operand";
    return result;
  }
  if (!same_type(target.left, target.right)) {
    result.status = ProofStatus::Rejected;
    result.reason = "equality operands are ill-typed or have different types";
    return result;
  }
  if (banach_commutator_contradiction(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "bounded-operator commutator contradiction derived in a unital Banach algebra";
    result.certificate.steps.push_back({"bounded-commutator-contradiction", target, {}});
    return result;
  }
  std::string left_reason;
  std::string right_reason;
  Type left_type = Type::unknown();
  Type right_type = Type::unknown();
  const auto left = polynomial_from_term(target.left, theory, left_type, left_reason);
  const auto right = polynomial_from_term(target.right, theory, right_type, right_reason);
  if (left_type != right_type) {
    result.status = ProofStatus::Rejected;
    result.reason = "normalization changed equality operand types";
    return result;
  }
  if (polynomial_canonical(left) == polynomial_canonical(right)) {
    result.status = ProofStatus::Proved;
    result.reason = "typed normalization made both sides identical";
    result.certificate.steps.push_back({"typed-normalization", target, {}});
    return result;
  }
  if (inverse_commutation_matches(target, context)) {
    result.status = ProofStatus::Proved;
    result.reason = "recursive commutation closure transported through an invertible inverse";
    result.certificate.steps.push_back({"recursive-commutation-inverse-congruence", target, {}});
    return result;
  }
  if (similarity_polynomial_transport_matches(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "polynomial equality transported through a proved similarity relation";
    result.certificate.steps.push_back({"similarity-polynomial-transport", target, {}});
    return result;
  }
  if (const auto property_rule = property_judgment_match(target, context)) {
    result.status = ProofStatus::Proved;
    result.reason = "typed property judgment applied: " + *property_rule;
    result.certificate.steps.push_back({*property_rule, target, {}});
    return result;
  }
  if (const auto semantic_rule = hilbert_property_match(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "typed Hilbert-space property rule applied: " + *semantic_rule;
    result.certificate.steps.push_back({*semantic_rule, target, {}});
    return result;
  }
  if (resolvent_identity_matches(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "generic resolvent identity verified from two affine inverse facts";
    result.certificate.steps.push_back({"resolvent-identity", target, {}});
    return result;
  }
  if (inverse_intertwining_matches(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "generic inverse-intertwining identity verified from complementary inverse facts";
    result.certificate.steps.push_back({"inverse-intertwining-law", target, {}});
    return result;
  }
  if (allow_inverse_witness && inverse_witness(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "both exact inverse witness equations replay successfully";
    result.certificate.steps.push_back({"inverse-witness", target, {}});
    return result;
  }

  const auto facts = expanded_facts(context, theory);
  if (term_congruence_matches(target, facts)) {
    result.status = ProofStatus::Proved;
    result.reason = "premise-directed typed term congruence closures intersect";
    result.certificate.steps.push_back({"premise-directed-term-congruence", target, {}});
    return result;
  }
  std::vector<RewriteRule> rules;
  std::vector<std::string> labels;
  for (const auto& fact : facts) {
    if (fact.kind != FactKind::Equality) continue;
    auto fact_rules = rules_for(fact.equality, theory);
    rules.insert(rules.end(), fact_rules.begin(), fact_rules.end());
    labels.push_back(fact.equality.label);
  }
  const auto left_closure = closure(left, rules);
  const auto right_closure = closure(right, rules);
  for (const auto& value : left_closure) {
    if (right_closure.count(value) == 0) continue;
    result.status = ProofStatus::Proved;
    result.reason = "premise-directed typed rewrite closures intersect";
    result.certificate.steps.push_back({"premise-directed-rewrite-closure", target, labels});
    return result;
  }
  result.status = ProofStatus::Unresolved;
  result.reason = "no replayable typed derivation was found within the rewrite bound";
  return result;
}

}  // namespace

SubstitutionResult substitute(const algebra::TermPtr& source,
                              const algebra::TermPtr& from,
                              const algebra::TermPtr& to) {
  SubstitutionResult result;
  result.source = source;
  result.from = from;
  result.to = to;

  const auto source_type = algebra::infer_type(source);
  const auto from_type = algebra::infer_type(from);
  const auto to_type = algebra::infer_type(to);
  if (source_type.status != algebra::TypeStatus::Valid ||
      from_type.status != algebra::TypeStatus::Valid ||
      to_type.status != algebra::TypeStatus::Valid) {
    result.reason = "substitution requires three well-typed terms";
    return result;
  }
  if (from_type.type != to_type.type) {
    result.reason = "substitution replacement changes the term type";
    return result;
  }

  if (!structural_replace(source, from, to, result.result) || !result.result) {
    result.reason = "substitution could not traverse the term grammar";
    result.result.reset();
    return result;
  }
  const auto result_type = algebra::infer_type(result.result);
  if (result_type.status != algebra::TypeStatus::Valid ||
      result_type.type != source_type.type) {
    result.reason = "substitution produced an invalid or differently typed term";
    result.result.reset();
    return result;
  }
  result.status = result.result->canonical() == source->canonical()
                      ? SubstitutionStatus::Unchanged
                      : SubstitutionStatus::Applied;
  result.reason = result.status == SubstitutionStatus::Applied
                      ? "typed recursive substitution applied"
                      : "typed recursive substitution found no canonical change";
  return result;
}

bool replay(const SubstitutionResult& result) {
  if (!result.accepted() || !result.source || !result.from || !result.to || !result.result)
    return false;
  const auto replayed = substitute(result.source, result.from, result.to);
  if (!replayed.accepted() || !replayed.result ||
      replayed.result->canonical() != result.result->canonical() ||
      replayed.status != result.status)
    return false;
  return true;
}

std::optional<PowerZeroDerivation> derive_power_zero(const algebra::TermPtr& value,
                                                     const ProofContext& context) {
  const auto derivation = find_power_zero_derivation(value, context);
  if (!derivation || !derivation->valid()) return std::nullopt;
  return derivation;
}

bool replay(const PowerZeroDerivation& derivation, const ProofContext& context) {
  if (!derivation.valid()) return false;
  const auto replayed = derive_power_zero(derivation.value, context);
  if (!replayed || !replayed->valid() ||
      replayed->base->canonical() != derivation.base->canonical() ||
      replayed->value_exponent != derivation.value_exponent ||
      replayed->premise_exponent != derivation.premise_exponent ||
      replayed->premise.canonical() != derivation.premise.canonical())
    return false;
  return true;
}

std::string Equality::canonical() const {
  return (left ? left->canonical() : "null") + "=" + (right ? right->canonical() : "null");
}

Goal Goal::equality_goal(Equality equality) {
  auto label = equality.label;
  return {GoalKind::Equality, std::move(equality), nullptr, std::move(label)};
}

Goal Goal::invertible_goal(TermPtr term, std::string label) {
  return {GoalKind::Invertible, {}, std::move(term), std::move(label)};
}

Goal Goal::contradiction_goal(Equality equality) {
  return {GoalKind::Contradiction, std::move(equality), nullptr, {}};
}

std::string Goal::canonical() const {
  switch (kind) {
    case GoalKind::Equality:
      return "goal(equality(" + equality.canonical() + "))";
    case GoalKind::Invertible:
      return "goal(invertible(" + (term ? term->canonical() : "null") + "))";
    case GoalKind::Contradiction:
      return "goal(contradiction(" + equality.canonical() + "))";
  }
  return "goal(unknown)";
}

Fact Fact::equality_fact(Equality equality) {
  return {FactKind::Equality, std::move(equality), nullptr, {}};
}

Fact Fact::invertible_fact(TermPtr term, std::string label) {
  return {FactKind::Invertible, {}, std::move(term), std::move(label)};
}

std::string Fact::canonical() const {
  if (kind == FactKind::Equality) return "equality(" + equality.canonical() + ")";
  return "invertible(" + (term ? term->canonical() : "null") + ")";
}

SideCondition SideCondition::finite_dimensional(SideConditionState state,
                                                std::string evidence) {
  return {SideConditionKind::FiniteDimensional, state, nullptr, std::move(evidence)};
}

SideCondition SideCondition::hilbert_space(SideConditionState state,
                                            std::string evidence) {
  return {SideConditionKind::HilbertSpace, state, nullptr, std::move(evidence)};
}

SideCondition SideCondition::banach_algebra(SideConditionState state,
                                             std::string evidence) {
  return {SideConditionKind::BanachAlgebra, state, nullptr, std::move(evidence)};
}

SideCondition SideCondition::invertible(algebra::TermPtr term,
                                         SideConditionState state,
                                         std::string evidence) {
  return {SideConditionKind::Invertible, state, std::move(term), std::move(evidence)};
}

std::string SideCondition::canonical() const {
  return "side(" + std::string(to_string(kind)) + ";state=" + to_string(state) +
         ";subject=" + (subject ? subject->canonical() : "none") +
         ";evidence=" + evidence + ")";
}

SpaceRelation SpaceRelation::inclusion(algebra::Type subspace,
                                       algebra::Type ambient,
                                       SideConditionState state,
                                       std::string evidence) {
  return {SpaceRelationKind::Inclusion, std::move(subspace), std::move(ambient),
          nullptr, state, std::move(evidence)};
}

SpaceRelation SpaceRelation::invariant_subspace(algebra::TermPtr operator_term,
                                                algebra::Type subspace,
                                                SideConditionState state,
                                                std::string evidence) {
  return {SpaceRelationKind::InvariantSubspace, std::move(subspace),
          algebra::Type::unknown(), std::move(operator_term), state,
          std::move(evidence)};
}

SpaceRelation SpaceRelation::range_contained_in(algebra::TermPtr operator_term,
                                                algebra::Type ambient,
                                                SideConditionState state,
                                                std::string evidence) {
  return {SpaceRelationKind::RangeContainedIn, algebra::Type::unknown(),
          std::move(ambient), std::move(operator_term), state,
          std::move(evidence)};
}

SpaceRelation SpaceRelation::kernel_equal(algebra::TermPtr operator_term,
                                          algebra::Type subspace,
                                          SideConditionState state,
                                          std::string evidence) {
  return {SpaceRelationKind::KernelEqual, std::move(subspace),
          algebra::Type::unknown(), std::move(operator_term), state,
          std::move(evidence)};
}

std::string SpaceRelation::canonical() const {
  return "space-relation(" + std::string(to_string(kind)) +
         ";subspace=" + subspace.canonical() + ";ambient=" + ambient.canonical() +
         ";operator=" + (operator_term ? operator_term->canonical() : "none") +
         ";state=" + to_string(state) + ";evidence=" + evidence + ")";
}

SideConditionCheck check_side_condition(const ProofContext& context,
                                        const SideCondition& requested) {
  if (requested.kind == SideConditionKind::Invertible && !requested.subject) {
    return {SideConditionState::Incompatible,
            "invertibility condition requires a subject term"};
  }
  if (requested.state != SideConditionState::Satisfied) {
    return {SideConditionState::Incompatible,
            "a requested side condition must ask for the satisfied state"};
  }

  bool explicit_match = false;
  bool explicit_satisfied = false;
  bool explicit_incompatible = false;
  for (const auto& condition : context.side_conditions) {
    if (condition.kind != requested.kind) continue;
    if (condition.kind == SideConditionKind::Invertible &&
        (!condition.subject ||
         condition.subject->canonical() != requested.subject->canonical()))
      continue;
    explicit_match = true;
    explicit_satisfied = explicit_satisfied ||
                         condition.state == SideConditionState::Satisfied;
    explicit_incompatible = explicit_incompatible ||
                            condition.state == SideConditionState::Incompatible;
  }
  if (explicit_match) {
    if (explicit_incompatible)
      return {SideConditionState::Incompatible,
              "an explicit incompatible side condition is present"};
    if (explicit_satisfied)
      return {SideConditionState::Satisfied,
              "an explicit side condition is satisfied"};
    return {SideConditionState::Missing,
            "an explicit side condition records that the premise is missing"};
  }

  switch (requested.kind) {
    case SideConditionKind::FiniteDimensional:
      return context.finite_dimensional
                 ? SideConditionCheck{SideConditionState::Satisfied,
                                      "legacy finite-dimensional context input"}
                 : SideConditionCheck{SideConditionState::Missing,
                                      "finite-dimensional premise is missing"};
    case SideConditionKind::HilbertSpace:
      return context.hilbert_space
                 ? SideConditionCheck{SideConditionState::Satisfied,
                                      "legacy Hilbert-space context input"}
                 : SideConditionCheck{SideConditionState::Missing,
                                      "Hilbert-space premise is missing"};
    case SideConditionKind::BanachAlgebra:
      return context.banach_algebra
                 ? SideConditionCheck{SideConditionState::Satisfied,
                                      "legacy Banach-algebra context input"}
                 : SideConditionCheck{SideConditionState::Missing,
                                      "Banach-algebra premise is missing"};
    case SideConditionKind::Invertible:
      for (const auto& fact : context.facts) {
        if (fact.kind == FactKind::Invertible && fact.term &&
            fact.term->canonical() == requested.subject->canonical())
          return {SideConditionState::Satisfied,
                  "invertibility is supplied by an explicit fact"};
      }
      return {SideConditionState::Missing, "invertibility premise is missing"};
  }
  return {SideConditionState::Missing, "side condition is unavailable"};
}

SpaceRelationCheck check_space_relation(const ProofContext& context,
                                        const SpaceRelation& requested) {
  const auto operator_valid = [&]() {
    const auto result = algebra::infer_type(requested.operator_term);
    return result.status == algebra::TypeStatus::Valid && result.type.is_operator();
  };
  const auto subspace_valid = requested.subspace.is_space();
  const auto ambient_valid = requested.ambient.is_space();

  if (requested.state != SideConditionState::Satisfied)
    return {SideConditionState::Incompatible,
            "a requested space relation must ask for the satisfied state"};
  switch (requested.kind) {
    case SpaceRelationKind::Inclusion:
      if (!subspace_valid || !ambient_valid)
        return {SideConditionState::Incompatible,
                "space inclusion requires two known spaces"};
      break;
    case SpaceRelationKind::InvariantSubspace:
      if (!operator_valid() || !subspace_valid)
        return {SideConditionState::Incompatible,
                "space relation requires a typed operator and known subspace"};
      if (algebra::infer_type(requested.operator_term).type.domain() !=
          algebra::infer_type(requested.operator_term).type.codomain())
        return {SideConditionState::Incompatible,
                "invariant-subspace relation requires an endomorphism"};
      break;
    case SpaceRelationKind::KernelEqual:
      if (!operator_valid() || !subspace_valid)
        return {SideConditionState::Incompatible,
                "space relation requires a typed operator and known subspace"};
      break;
    case SpaceRelationKind::RangeContainedIn:
      if (!operator_valid() || !ambient_valid)
        return {SideConditionState::Incompatible,
                "range relation requires a typed operator and known ambient space"};
      break;
  }

  bool explicit_match = false;
  bool explicit_satisfied = false;
  bool explicit_incompatible = false;
  for (const auto& relation : context.space_relations) {
    if (relation.kind != requested.kind || relation.subspace != requested.subspace ||
        relation.ambient != requested.ambient)
      continue;
    if ((relation.operator_term ? relation.operator_term->canonical() : "none") !=
        (requested.operator_term ? requested.operator_term->canonical() : "none"))
      continue;
    explicit_match = true;
    explicit_satisfied = explicit_satisfied ||
                         relation.state == SideConditionState::Satisfied;
    explicit_incompatible = explicit_incompatible ||
                            relation.state == SideConditionState::Incompatible;
  }
  if (!explicit_match)
    return {SideConditionState::Missing, "space relation premise is missing"};
  if (explicit_incompatible)
    return {SideConditionState::Incompatible,
            "an explicit incompatible space relation is present"};
  if (explicit_satisfied)
    return {SideConditionState::Satisfied, "an explicit space relation is satisfied"};
  return {SideConditionState::Missing,
          "an explicit space relation records that the premise is missing"};
}

void ProofContext::refresh_id() {
  id = canonical();
}

std::string ProofContext::canonical() const {
  std::vector<std::string> values;
  values.reserve(facts.size() + side_conditions.size() + space_relations.size() +
                 property_judgments.size());
  for (const auto& fact : facts) values.push_back(fact.canonical());
  for (const auto& condition : side_conditions) values.push_back(condition.canonical());
  for (const auto& relation : space_relations) values.push_back(relation.canonical());
  for (const auto& judgment : property_judgments)
    values.push_back(judgment.canonical());
  std::sort(values.begin(), values.end());
  std::string result = "context(regime=" + regime_id + ";finite=" +
                       (finite_dimensional ? "true" : "false") + ";hilbert=" +
                       (hilbert_space ? "true" : "false") + ";banach=" +
                       (banach_algebra ? "true" : "false") + ";";
  for (const auto& value : values) result += value + ";";
  return result + ")";
}

void ProofContext::add_equality(Equality equality) {
  facts.push_back(Fact::equality_fact(std::move(equality)));
  refresh_id();
}

void ProofContext::add_invertible(TermPtr term, std::string label) {
  auto condition = SideCondition::invertible(term, SideConditionState::Satisfied, label);
  facts.push_back(Fact::invertible_fact(std::move(term), std::move(label)));
  side_conditions.push_back(std::move(condition));
  refresh_id();
}

void ProofContext::add_side_condition(SideCondition condition) {
  side_conditions.push_back(std::move(condition));
  refresh_id();
}

void ProofContext::add_space_relation(SpaceRelation relation) {
  space_relations.push_back(std::move(relation));
  refresh_id();
}

void ProofContext::add_subspace_inclusion(algebra::Type subspace,
                                          algebra::Type ambient,
                                          std::string evidence) {
  add_space_relation(SpaceRelation::inclusion(
      std::move(subspace), std::move(ambient), SideConditionState::Satisfied,
      std::move(evidence)));
}

void ProofContext::add_invariant_subspace(algebra::TermPtr operator_term,
                                          algebra::Type subspace,
                                          std::string evidence) {
  add_space_relation(SpaceRelation::invariant_subspace(
      std::move(operator_term), std::move(subspace), SideConditionState::Satisfied,
      std::move(evidence)));
}

void ProofContext::add_range_containment(algebra::TermPtr operator_term,
                                         algebra::Type ambient,
                                         std::string evidence) {
  add_space_relation(SpaceRelation::range_contained_in(
      std::move(operator_term), std::move(ambient), SideConditionState::Satisfied,
      std::move(evidence)));
}

void ProofContext::add_kernel_equality(algebra::TermPtr operator_term,
                                       algebra::Type subspace,
                                       std::string evidence) {
  add_space_relation(SpaceRelation::kernel_equal(
      std::move(operator_term), std::move(subspace), SideConditionState::Satisfied,
      std::move(evidence)));
}

bool ProofContext::add_property(property::PropertyJudgment judgment) {
  if (!judgment.valid()) return false;
  property_judgments.push_back(std::move(judgment));
  refresh_id();
  return true;
}

void ProofContext::add_finite_dimensional(std::string evidence) {
  add_side_condition(SideCondition::finite_dimensional(
      SideConditionState::Satisfied, std::move(evidence)));
}

void ProofContext::add_hilbert_space(std::string evidence) {
  add_side_condition(
      SideCondition::hilbert_space(SideConditionState::Satisfied, std::move(evidence)));
}

void ProofContext::add_banach_algebra(std::string evidence) {
  add_side_condition(
      SideCondition::banach_algebra(SideConditionState::Satisfied, std::move(evidence)));
}

ProofResult prove(const Equality& target, const ProofContext& context,
                  const NormalizationTheory& theory) {
  ProofContext stable = context;
  if (stable.id.empty()) stable.refresh_id();
  return prove_internal(target, stable, theory, true);
}

bool replay(const ProofCertificate& certificate, const ProofContext& context,
            const NormalizationTheory& theory) {
  ProofContext stable = context;
  if (stable.id.empty()) stable.refresh_id();
  if (certificate.context_id != stable.id || certificate.regime_id != stable.regime_id ||
      certificate.theory_id != "operator-algebra-v1") return false;
  const auto result = prove(certificate.target, stable, theory);
  if (!result.proved()) return false;
  if (result.certificate.steps.size() != certificate.steps.size()) return false;
  for (std::size_t index = 0; index < certificate.steps.size(); ++index) {
    if (certificate.steps[index].rule != result.certificate.steps[index].rule ||
        certificate.steps[index].conclusion.canonical() != result.certificate.steps[index].conclusion.canonical())
      return false;
  }
  return true;
}

GoalResult prove_goal(const Goal& goal, const ProofContext& context,
                      const NormalizationTheory& theory) {
  ProofContext stable = context;
  if (stable.id.empty()) stable.refresh_id();
  GoalResult result;
  result.certificate.target = goal;
  result.certificate.context_id = stable.id;
  result.certificate.regime_id = stable.regime_id;
  result.certificate.theory_id = "operator-algebra-v1";

  if (goal.kind == GoalKind::Equality) {
    const auto equality = prove(goal.equality, stable, theory);
    result.status = equality.status;
    result.reason = equality.reason;
    if (equality.proved()) result.certificate.equality_certificate = equality.certificate;
    return result;
  }
  if (goal.kind == GoalKind::Contradiction) {
    const auto contradiction = prove(goal.equality, stable, theory);
    result.status = contradiction.status;
    result.reason = contradiction.reason;
    if (contradiction.proved()) result.certificate.equality_certificate = contradiction.certificate;
    return result;
  }
  if (!goal.term) {
    result.status = ProofStatus::Rejected;
    result.reason = "invertibility goal has a null term";
    return result;
  }
  if (context_knows_invertible(goal.term, stable)) {
    result.status = ProofStatus::Proved;
    result.reason = "invertibility is an explicit context fact";
    return result;
  }

  // Generic resolvent-style witness synthesis: if I-AB is known invertible,
  // then I-BA has the witness I + B(I-AB)^(-1)A. The target is matched by
  // structure, never by a challenge identifier or expected answer.
  for (const auto& fact : stable.facts) {
    if (fact.kind != FactKind::Invertible || !fact.term) continue;
    TermPtr left;
    TermPtr right;
    Type space = Type::unknown();
    if (!one_minus_product(fact.term, left, right, space)) continue;
    const auto fact_type = algebra::infer_type(fact.term);
    if (fact_type.status != algebra::TypeStatus::Valid || !fact_type.type.is_operator()) continue;
    const auto field = fact_type.type.scalar_field();
    const auto swapped = Term::add(
        Term::identity(space, field),
        Term::scale(Term::scalar("-1", field),
                    Term::compose(right, left)));
    if (swapped->canonical() != goal.term->canonical()) continue;
    const auto inverse_candidate = Term::add(
        Term::identity(space, field),
        Term::compose(Term::compose(right, Term::inverse(fact.term)), left));
    const Equality right_witness{Term::compose(goal.term, inverse_candidate),
                                 Term::identity(space, field),
                                 "invertibility-witness-right"};
    const Equality left_witness{Term::compose(inverse_candidate, goal.term),
                                Term::identity(space, field),
                                "invertibility-witness-left"};
    const auto right_result = prove_internal(right_witness, stable, theory, false);
    const auto left_result = prove_internal(left_witness, stable, theory, false);
    if (!right_result.proved() || !left_result.proved()) continue;
    result.status = ProofStatus::Proved;
    result.reason = "generic inverse witness synthesized and both sides replayed";
    result.certificate.inverse_witness = inverse_candidate;
    result.certificate.right_witness_certificate = right_result.certificate;
    result.certificate.left_witness_certificate = left_result.certificate;
    return result;
  }
  result.status = ProofStatus::Unresolved;
  result.reason = "no generic invertibility witness was found";
  return result;
}

bool replay(const GoalProofCertificate& certificate, const ProofContext& context,
            const NormalizationTheory& theory) {
  ProofContext stable = context;
  if (stable.id.empty()) stable.refresh_id();
  if (certificate.context_id != stable.id || certificate.regime_id != stable.regime_id ||
      certificate.theory_id != "operator-algebra-v1")
    return false;
  if (certificate.target.kind == GoalKind::Equality) {
    return certificate.equality_certificate.has_value() &&
           certificate.equality_certificate->target.canonical() ==
               certificate.target.equality.canonical() &&
           replay(*certificate.equality_certificate, stable, theory);
  }
  if (certificate.target.kind == GoalKind::Contradiction) {
    return certificate.equality_certificate.has_value() &&
           certificate.equality_certificate->target.canonical() ==
               certificate.target.equality.canonical() &&
           replay(*certificate.equality_certificate, stable, theory);
  }
  if (!certificate.target.term) return false;
  if (context_knows_invertible(certificate.target.term, stable)) return true;
  if (!certificate.inverse_witness || !certificate.right_witness_certificate ||
      !certificate.left_witness_certificate)
    return false;
  const auto type = algebra::infer_type(certificate.target.term);
  if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
      type.type.domain() != type.type.codomain())
    return false;
  const auto right_witness = Equality{
      Term::compose(certificate.target.term, certificate.inverse_witness),
      Term::identity(type.type.domain(), type.type.scalar_field()),
      "invertibility-witness-right"};
  const auto left_witness = Equality{
      Term::compose(certificate.inverse_witness, certificate.target.term),
      Term::identity(type.type.domain(), type.type.scalar_field()),
      "invertibility-witness-left"};
  if (certificate.right_witness_certificate->target.canonical() != right_witness.canonical() ||
      certificate.left_witness_certificate->target.canonical() != left_witness.canonical())
    return false;
  return replay(*certificate.right_witness_certificate, stable, theory) &&
         replay(*certificate.left_witness_certificate, stable, theory);
}

const char* to_string(FactKind kind) {
  switch (kind) {
    case FactKind::Equality: return "equality";
    case FactKind::Invertible: return "invertible";
  }
  return "unknown";
}

const char* to_string(GoalKind kind) {
  switch (kind) {
    case GoalKind::Equality: return "equality";
    case GoalKind::Invertible: return "invertible";
    case GoalKind::Contradiction: return "contradiction";
  }
  return "unknown";
}

const char* to_string(ProofStatus status) {
  switch (status) {
    case ProofStatus::Proved: return "proved";
    case ProofStatus::Unresolved: return "unresolved";
    case ProofStatus::Rejected: return "rejected";
  }
  return "unknown";
}

const char* to_string(SubstitutionStatus status) {
  switch (status) {
    case SubstitutionStatus::Applied: return "applied";
    case SubstitutionStatus::Unchanged: return "unchanged";
    case SubstitutionStatus::Rejected: return "rejected";
  }
  return "unknown";
}

const char* to_string(SideConditionKind kind) {
  switch (kind) {
    case SideConditionKind::FiniteDimensional: return "finite_dimensional";
    case SideConditionKind::HilbertSpace: return "hilbert_space";
    case SideConditionKind::BanachAlgebra: return "banach_algebra";
    case SideConditionKind::Invertible: return "invertible";
  }
  return "unknown";
}

const char* to_string(SideConditionState state) {
  switch (state) {
    case SideConditionState::Satisfied: return "satisfied";
    case SideConditionState::Missing: return "missing";
    case SideConditionState::Incompatible: return "incompatible";
  }
  return "unknown";
}

const char* to_string(SpaceRelationKind kind) {
  switch (kind) {
    case SpaceRelationKind::Inclusion: return "inclusion";
    case SpaceRelationKind::InvariantSubspace: return "invariant_subspace";
    case SpaceRelationKind::RangeContainedIn: return "range_contained_in";
    case SpaceRelationKind::KernelEqual: return "kernel_equal";
  }
  return "unknown";
}

}  // namespace opforge::v4a::proof
