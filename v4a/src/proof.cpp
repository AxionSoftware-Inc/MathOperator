#include "opforge/v4a/proof.hpp"

#include <algorithm>
#include <charconv>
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
  std::map<Word, long long, WordLess> terms;
  std::map<std::string, TermPtr> atoms;
};

void add_coefficient(Polynomial& polynomial, Word word, long long coefficient) {
  if (coefficient == 0) return;
  auto iterator = polynomial.terms.find(word);
  if (iterator == polynomial.terms.end()) {
    polynomial.terms.emplace(std::move(word), coefficient);
    return;
  }
  iterator->second += coefficient;
  if (iterator->second == 0) polynomial.terms.erase(iterator);
}

void merge_atoms(Polynomial& target, const Polynomial& source) {
  target.atoms.insert(source.atoms.begin(), source.atoms.end());
}

Polynomial add(const Polynomial& left, const Polynomial& right, long long sign = 1) {
  Polynomial result = left;
  merge_atoms(result, right);
  for (const auto& [word, coefficient] : right.terms)
    add_coefficient(result, word, sign * coefficient);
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
      add_coefficient(result, std::move(word), left_coefficient * right_coefficient);
    }
  }
  return result;
}

Polynomial scale(const Polynomial& value, long long coefficient) {
  Polynomial result;
  result.atoms = value.atoms;
  for (const auto& [word, value_coefficient] : value.terms)
    add_coefficient(result, word, coefficient * value_coefficient);
  return result;
}

std::optional<long long> integer_literal(const TermPtr& term) {
  if (!term || term->kind() != TermKind::ScalarLiteral) return std::nullopt;
  long long value = 0;
  const auto literal = term->name();
  const auto parsed = std::from_chars(literal.data(), literal.data() + literal.size(), value);
  if (parsed.ec != std::errc{} || parsed.ptr != literal.data() + literal.size()) return std::nullopt;
  return value;
}

Polynomial parse_polynomial(const TermPtr& term) {
  if (!term) return {};
  switch (term->kind()) {
    case TermKind::Zero:
      return {};
    case TermKind::Identity: {
      Polynomial result;
      result.terms[{}] = 1;
      return result;
    }
    case TermKind::Symbol:
    case TermKind::ScalarLiteral: {
      Polynomial result;
      const auto key = term->canonical();
      result.atoms.emplace(key, term);
      result.terms[Word{key}] = 1;
      return result;
    }
    case TermKind::Addition:
      if (term->operands().size() == 2)
        return add(parse_polynomial(term->operands()[0]), parse_polynomial(term->operands()[1]));
      return {};
    case TermKind::ScalarMultiplication:
      if (term->operands().size() == 2) {
        const auto coefficient = integer_literal(term->operands()[0]);
        if (coefficient) return scale(parse_polynomial(term->operands()[1]), *coefficient);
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
      result.terms[Word{key}] = 1;
      return result;
    }
  }
  return {};
}

std::string polynomial_canonical(const Polynomial& polynomial) {
  std::string result;
  for (const auto& [word, coefficient] : polynomial.terms) {
    result += std::to_string(coefficient) + "*";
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

Polynomial monomial(const Word& word, long long coefficient,
                    const Polynomial& atoms) {
  Polynomial result;
  result.atoms = atoms.atoms;
  if (coefficient != 0) result.terms[word] = coefficient;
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
  const auto relation = add(left, right, -1);
  if (left.terms.size() == 1 && right.terms.size() == 1) {
    const auto left_term = left.terms.begin();
    const auto right_term = right.terms.begin();
    if (left_term->second == 1 && right_term->second == 1 && !left_term->first.empty()) {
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
  std::size_t maximum_word_size = 0;
  for (const auto& [word, coefficient] : relation.terms) {
    if (coefficient == 1 || coefficient == -1) maximum_word_size = std::max(maximum_word_size, word.size());
  }
  std::vector<RewriteRule> rules;
  bool selected = false;
  for (const auto& [word, coefficient] : relation.terms) {
    if (word.empty() || word.size() != maximum_word_size ||
        (coefficient != 1 && coefficient != -1) || selected)
      continue;
    Polynomial rest = relation;
    rest.terms.erase(word);
    rest = scale(rest, -coefficient);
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
      replacement = multiply(replacement, monomial(suffix, 1, source));
      Polynomial result = source;
      add_coefficient(result, word, -coefficient);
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
                                         Term::identity(type.type.codomain()),
                                         "inverse-right-law"}));
    facts.push_back(Fact::equality_fact({Term::compose(inverse, fact.term),
                                         Term::identity(type.type.domain()),
                                         "inverse-left-law"}));
    facts.push_back(Fact::equality_fact({Term::adjoint(inverse),
                                         Term::inverse(Term::adjoint(fact.term)),
                                         "adjoint-inverse-law"}));
  }
  for (const auto& fact : base_facts) {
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
            idempotent, Term::identity(type.type.domain()), "invertible-idempotent-law"}));
      }
    }
    if (context.finite_dimensional) {
      TermPtr left;
      TermPtr right;
      Type space = Type::unknown();
      if (one_sided_inverse_relation(fact.equality, left, right, space)) {
        facts.push_back(Fact::equality_fact({
            Term::compose(right, left), Term::identity(space),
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
  if (allow_inverse_witness && inverse_witness(target, context, theory)) {
    result.status = ProofStatus::Proved;
    result.reason = "both exact inverse witness equations replay successfully";
    result.certificate.steps.push_back({"inverse-witness", target, {}});
    return result;
  }

  const auto facts = expanded_facts(context, theory);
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

std::string Equality::canonical() const {
  return (left ? left->canonical() : "null") + "=" + (right ? right->canonical() : "null");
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

void ProofContext::refresh_id() {
  id = canonical();
}

std::string ProofContext::canonical() const {
  std::vector<std::string> values;
  values.reserve(facts.size());
  for (const auto& fact : facts) values.push_back(fact.canonical());
  std::sort(values.begin(), values.end());
  std::string result = "context(regime=" + regime_id + ";finite=" +
                       (finite_dimensional ? "true" : "false") + ";";
  for (const auto& value : values) result += value + ";";
  return result + ")";
}

void ProofContext::add_equality(Equality equality) {
  facts.push_back(Fact::equality_fact(std::move(equality)));
  refresh_id();
}

void ProofContext::add_invertible(TermPtr term, std::string label) {
  facts.push_back(Fact::invertible_fact(std::move(term), std::move(label)));
  refresh_id();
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

const char* to_string(FactKind kind) {
  switch (kind) {
    case FactKind::Equality: return "equality";
    case FactKind::Invertible: return "invertible";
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

}  // namespace opforge::v4a::proof
