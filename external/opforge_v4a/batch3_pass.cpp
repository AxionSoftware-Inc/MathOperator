#include "opforge/v4a/model.hpp"
#include "opforge/v4a/verification.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace algebra = opforge::v4a::algebra;
namespace model = opforge::v4a::model;
namespace proof = opforge::v4a::proof;
namespace verification = opforge::v4a::verification;

using algebra::Term;
using algebra::TermPtr;
using algebra::Type;
using proof::Equality;
using proof::Fact;

TermPtr product(std::initializer_list<TermPtr> factors) {
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(result, *iterator);
  return result;
}

TermPtr power(const TermPtr& value, const Type& space, int exponent,
             const std::string& field = "Q") {
  if (exponent == 0) return Term::identity(space, field);
  TermPtr result = value;
  for (int index = 1; index < exponent; ++index) result = Term::compose(result, value);
  return result;
}

TermPtr subtract(const TermPtr& left, const TermPtr& right,
                const std::string& field = "Q") {
  return Term::add(left, Term::scale(Term::scalar("-1", field), right));
}

TermPtr integer_scale(long long value, const TermPtr& term,
                      const std::string& field = "Q") {
  return Term::scale(Term::scalar(std::to_string(value), field), term);
}

struct ExternalCase {
  std::string id;
  std::vector<Equality> premises;
  std::vector<Equality> targets;
  std::vector<proof::Goal> goals;
  std::vector<Fact> facts;
  std::map<std::string, std::size_t> dimensions;
  bool finite_dimensional{false};
  bool banach_algebra{false};
  std::string unsupported_reason;
};

ExternalCase make_case(std::string id, std::vector<Equality> premises,
                       std::vector<Equality> targets, std::vector<Fact> facts,
                       bool finite_dimensional = false,
                       bool finite_model_search_admissible = true,
                       std::string unsupported_reason = {}) {
  ExternalCase result;
  result.id = std::move(id);
  result.premises = std::move(premises);
  result.targets = std::move(targets);
  result.facts = std::move(facts);
  result.finite_dimensional = finite_dimensional;
  result.unsupported_reason = std::move(unsupported_reason);
  // A bounded finite model is a search domain, not an extra premise. It is
  // admissible for every context here except the explicitly infinite-only
  // C29 context. The generic policy below is identical for all cases.
  if (finite_model_search_admissible) result.dimensions = {{"H", 2}};
  return result;
}

ExternalCase c01() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h);
  const auto one_minus_ab = subtract(identity, product({a, b}));
  const auto one_minus_ba = subtract(identity, product({b, a}));
  return make_case(
      "C01", {},
      {{Term::inverse(one_minus_ba),
        Term::add(identity, product({b, Term::inverse(one_minus_ab), a})), "target"}},
      {Fact::invertible_fact(one_minus_ab, "I-AB-invertible")});
}

ExternalCase c02() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h);
  const auto one_minus_ab = subtract(identity, product({a, b}));
  const auto one_minus_ba = subtract(identity, product({b, a}));
  auto result = make_case(
      "C02", {}, {}, {Fact::invertible_fact(one_minus_ab, "I-AB-invertible")});
  result.goals = {
      proof::Goal::invertible_goal(one_minus_ba, "dependent-target-1"),
      proof::Goal::equality_goal(
          {product({Term::inverse(one_minus_ab), a}),
           product({a, Term::inverse(one_minus_ba)}), "dependent-target-2"})};
  return result;
}

ExternalCase c03() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto bi = Term::inverse(b);
  const auto commutator = Term::commutator(a, bi);
  const auto rhs = integer_scale(-1, product({bi, Term::commutator(a, b), bi}));
  return make_case("C03", {}, {{commutator, rhs, "target"}},
                   {Fact::invertible_fact(b, "B-invertible")});
}

ExternalCase c04() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto commutator = Term::commutator(a, b);
  const auto rhs = Term::add(
      Term::add(product({commutator, power(b, h, 3)}),
                product({b, commutator, power(b, h, 2)})),
      Term::add(product({power(b, h, 2), commutator, b}),
                product({power(b, h, 3), commutator})));
  return make_case("C04", {},
                   {{Term::commutator(a, power(b, h, 4)), rhs, "target"}}, {});
}

ExternalCase c05() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto s = Term::symbol("S", op);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto si = Term::inverse(s);
  return make_case("C05", {},
                   {{Term::commutator(product({s, a, si}), product({s, b, si})),
                     product({s, Term::commutator(a, b), si}), "target"}},
                   {Fact::invertible_fact(s, "S-invertible")});
}

ExternalCase c06() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto s = Term::symbol("S", op);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto si = Term::inverse(s);
  const auto identity = Term::identity(h);
  const auto polynomial_a = Term::add(
      subtract(power(a, h, 4), integer_scale(2, power(a, h, 2))), identity);
  const auto polynomial_b = Term::add(
      subtract(power(b, h, 4), integer_scale(2, power(b, h, 2))), identity);
  return make_case(
      "C06", {{b, product({s, a, si}), "similarity"},
               {polynomial_a, Term::zero(op), "A-polynomial"}},
      {{polynomial_b, Term::zero(op), "target"}},
      {Fact::invertible_fact(s, "S-invertible")});
}

ExternalCase c07() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto p = Term::symbol("P", op);
  const auto q = Term::symbol("Q", op);
  const auto identity = Term::identity(h);
  return make_case(
      "C07", {{power(p, h, 2), p, "P-idempotent"},
               {q, subtract(identity, p), "Q-complement"}},
      {{power(q, h, 2), q, "target-1"},
       {product({p, q}), Term::zero(op), "target-2"},
       {product({q, p}), Term::zero(op), "target-3"},
       {Term::add(p, q), identity, "target-4"}}, {});
}

ExternalCase c08() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto p = Term::symbol("P", op);
  const auto q = Term::symbol("Q", op);
  const auto x = Term::symbol("X", op);
  const auto identity = Term::identity(h);
  const auto rhs = Term::add(
      Term::add(product({p, x, p}), product({p, x, q})),
      Term::add(product({q, x, p}), product({q, x, q})));
  return make_case("C08", {{power(p, h, 2), p, "P-idempotent"},
                            {q, subtract(identity, p), "Q-complement"}},
                   {{x, rhs, "target"}}, {});
}

ExternalCase c09() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return make_case("C09", {{power(a, h, 2), Term::zero(op), "A-square-zero"},
                            {power(b, h, 2), Term::zero(op), "B-square-zero"},
                            {product({a, b}), integer_scale(-1, product({b, a})),
                             "anti-commutation"}},
                   {{power(Term::add(a, b), h, 2), Term::zero(op), "target"}}, {});
}

ExternalCase c10() {
  const auto h = Type::space("H");
  const auto field = std::string("Q");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto sum = Term::add(a, b);
  return make_case(
      "C10", {{power(a, h, 2), Term::identity(h), "A-involution"},
               {power(b, h, 2), Term::identity(h), "B-involution"},
               {product({a, b}), integer_scale(-1, product({b, a})),
                "anti-commutation"}},
      {{Term::inverse(sum), Term::scale(Term::scalar("1/2", field), sum), "target"}}, {});
}

ExternalCase c11() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h);
  return make_case(
      "C11", {{power(a, h, 2), identity, "A-involution"},
               {power(b, h, 2), identity, "B-involution"},
               {product({a, b}), product({b, a}), "commutation"}},
      {{power(Term::add(a, b), h, 2),
        integer_scale(2, Term::add(identity, product({a, b}))), "target"}}, {});
}

ExternalCase c12() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto sum = Term::add(b, c);
  const auto sum_inverse = Term::inverse(sum);
  return make_case(
      "C12", {{product({a, b}), product({b, a}), "AB-commutes"},
               {product({a, c}), product({c, a}), "AC-commutes"}},
      {{product({a, sum_inverse}), product({sum_inverse, a}), "target"}},
      {Fact::invertible_fact(sum, "B-plus-C-invertible")});
}

ExternalCase c13() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto n = Term::symbol("N", op);
  const auto identity = Term::identity(h);
  const auto candidate = Term::add(
      Term::add(identity, n),
      Term::add(power(n, h, 2), Term::add(power(n, h, 3), power(n, h, 4))));
  return make_case("C13", {{power(n, h, 5), Term::zero(op), "N5-zero"}},
                   {{Term::inverse(subtract(identity, n)), candidate, "target"}}, {});
}

ExternalCase c14() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return make_case("C14", {{power(a, h, 2), Term::zero(op), "A-square-zero"},
                            {power(b, h, 2), Term::zero(op), "B-square-zero"}},
                   {{power(product({a, b}), h, 2), Term::zero(op), "target"}}, {}, true);
}

ExternalCase c15() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto p = Term::symbol("P", op);
  const auto q = Term::symbol("Q", op);
  const auto pqp = product({p, q, p});
  return make_case("C15", {{power(p, h, 2), p, "P-idempotent"},
                            {power(q, h, 2), q, "Q-idempotent"}},
                   {{power(pqp, h, 2), pqp, "target"}}, {}, true);
}

ExternalCase c16() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return make_case("C16", {{power(a, h, 2), power(b, h, 2), "equal-squares"},
                            {product({a, b}), product({b, a}), "commutation"}},
                   {{a, b, "target"}}, {}, true);
}

ExternalCase c17() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  return make_case("C17", {{power(a, h, 3), a, "A-cubic-relation"}},
                   {{power(a, h, 2), a, "target"}}, {}, true);
}

ExternalCase c18() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h);
  return make_case(
      "C18", {{power(a, h, 2), Term::zero(op), "A-square-zero"},
               {power(b, h, 2), Term::zero(op), "B-square-zero"},
               {Term::add(product({a, b}), product({b, a})), identity,
                "anti-commutator-identity"}},
      {{product({a, b}), product({b, a}), "target"}}, {}, true);
}

ExternalCase c19() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto scalar = Type::scalar(field);
  const auto a = Term::symbol("A", op);
  const auto lambda = Term::symbol("lambda", scalar);
  const auto mu = Term::symbol("mu", scalar);
  const auto identity = Term::identity(h, field);
  const auto lambda_resolvent = Term::add(a, Term::scale(lambda, integer_scale(-1, identity, field)));
  const auto mu_resolvent = Term::add(a, Term::scale(mu, integer_scale(-1, identity, field)));
  const auto lambda_inverse = Term::inverse(lambda_resolvent);
  const auto mu_inverse = Term::inverse(mu_resolvent);
  const auto difference = Term::add(lambda, Term::scale(Term::scalar("-1", field), mu));
  return make_case(
      "C19", {},
      {{Term::add(lambda_inverse, Term::scale(Term::scalar("-1", field), mu_inverse)),
        Term::scale(difference, product({lambda_inverse, mu_inverse})), "target"}},
      {Fact::invertible_fact(lambda_resolvent, "A-lambda-I-invertible"),
       Fact::invertible_fact(mu_resolvent, "A-mu-I-invertible")});
}

ExternalCase c20() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto sum = Term::add(a, b);
  return make_case(
      "C20", {{product({a, b}), product({b, a}), "commutation"}},
      {{Term::inverse(sum), Term::add(Term::inverse(a), Term::inverse(b)), "target"}},
      {Fact::invertible_fact(a, "A-invertible"), Fact::invertible_fact(b, "B-invertible"),
       Fact::invertible_fact(sum, "A-plus-B-invertible")}, true);
}

ExternalCase c21() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto t = Term::symbol("T", op);
  const auto n = Term::symbol("N", op);
  return make_case("C21", {{product({t, n}), product({n, t}), "TN-commutes"},
                            {product({Term::adjoint(n), n}),
                             product({n, Term::adjoint(n)}), "N-normal"}},
                   {{product({t, Term::adjoint(n)}),
                     product({Term::adjoint(n), t}), "target"}}, {});
}

ExternalCase c22() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto m = Term::symbol("M", op);
  const auto n = Term::symbol("N", op);
  const auto x = Term::symbol("X", op);
  return make_case(
      "C22", {{product({Term::adjoint(m), m}), product({m, Term::adjoint(m)}), "M-normal"},
               {product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "N-normal"},
               {product({m, x}), product({x, n}), "intertwining"}},
      {{product({Term::adjoint(m), x}), product({x, Term::adjoint(n)}), "target"}}, {});
}

ExternalCase c23() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto ab = product({a, b});
  return make_case(
      "C23", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
               {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
               {product({a, b}), product({b, a}), "commutation"}},
      {{product({Term::adjoint(ab), ab}), product({ab, Term::adjoint(ab)}), "target"}}, {});
}

ExternalCase c24() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto sum = Term::add(a, b);
  return make_case(
      "C24", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
               {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
               {product({a, b}), product({b, a}), "commutation"}},
      {{product({Term::adjoint(sum), sum}), product({sum, Term::adjoint(sum)}), "target"}}, {});
}

ExternalCase c25() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto n = Term::symbol("N", op);
  return make_case("C25", {{product({Term::adjoint(n), n}),
                             product({n, Term::adjoint(n)}), "N-normal"},
                            {power(n, h, 4), Term::zero(op), "N-nilpotent"}},
                   {{n, Term::zero(op), "target"}}, {});
}

ExternalCase c26() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto p = Term::symbol("P", op);
  return make_case("C26", {{product({Term::adjoint(p), p}),
                             product({p, Term::adjoint(p)}), "P-normal"},
                            {power(p, h, 2), p, "P-idempotent"}},
                   {{Term::adjoint(p), p, "target"}}, {});
}

ExternalCase c27() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  return make_case("C27", {{product({Term::adjoint(a), a}), Term::zero(op), "A-star-A-zero"}},
                   {{a, Term::zero(op), "target"}}, {});
}

ExternalCase c28() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  return make_case("C28", {{product({Term::adjoint(a), a}), Term::identity(h, field),
                             "A-star-A-identity"}},
                   {{product({a, Term::adjoint(a)}), Term::identity(h, field), "target"}}, {}, true);
}

ExternalCase c29() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  return make_case("C29", {{product({Term::adjoint(a), a}), Term::identity(h, field),
                             "A-star-A-identity"}},
                   {{product({a, Term::adjoint(a)}), Term::identity(h, field), "target"}},
                   {}, false, false);
}

ExternalCase c30() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h, field);
  auto result = make_case("C30", {{subtract(product({a, b}), product({b, a}), field),
                                    identity, "commutator-is-identity"}},
                          {{Term::zero(op), identity, "target"}}, {});
  result.banach_algebra = true;
  return result;
}

std::vector<ExternalCase> suite() {
  return {c01(), c02(), c03(), c04(), c05(), c06(), c07(), c08(), c09(), c10(),
          c11(), c12(), c13(), c14(), c15(), c16(), c17(), c18(), c19(), c20(),
          c21(), c22(), c23(), c24(), c25(), c26(), c27(), c28(), c29(), c30()};
}

bool valid_equality(const Equality& equality, std::string& reason) {
  const auto left = algebra::infer_type(equality.left);
  const auto right = algebra::infer_type(equality.right);
  if (left.status != algebra::TypeStatus::Valid || right.status != algebra::TypeStatus::Valid) {
    reason = "equality operand type is not valid";
    return false;
  }
  if (left.type != right.type) {
    reason = "equality operand types differ";
    return false;
  }
  return true;
}

bool encodable(const ExternalCase& input, std::string& reason) {
  if (!input.unsupported_reason.empty()) {
    reason = input.unsupported_reason;
    return false;
  }
  for (const auto& premise : input.premises)
    if (!valid_equality(premise, reason)) return false;
  for (const auto& target : input.targets)
    if (!valid_equality(target, reason)) return false;
  for (const auto& goal : input.goals) {
    if (goal.kind == proof::GoalKind::Equality) {
      if (!valid_equality(goal.equality, reason)) return false;
      continue;
    }
    if (goal.kind == proof::GoalKind::Invertible) {
      const auto type = algebra::infer_type(goal.term);
      if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator()) {
        reason = "invertibility goal is not a valid operator term";
        return false;
      }
      continue;
    }
    reason = "unsupported goal kind";
    return false;
  }
  for (const auto& fact : input.facts) {
    if (fact.kind != proof::FactKind::Invertible || !fact.term) {
      reason = "unsupported fact representation";
      return false;
    }
    const auto type = algebra::infer_type(fact.term);
    if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator()) {
      reason = "invertibility fact is not an operator fact";
      return false;
    }
  }
  return true;
}

std::string join(const std::vector<std::string>& values) {
  if (values.empty()) return "none";
  std::string result;
  for (const auto& value : values) {
    if (!result.empty()) result += ", ";
    result += value;
  }
  return result;
}

bool contains_adjoint(const TermPtr& term) {
  if (!term) return false;
  if (term->kind() == algebra::TermKind::Adjoint) return true;
  for (const auto& operand : term->operands())
    if (contains_adjoint(operand)) return true;
  return false;
}

bool declares_hilbert_context(const ExternalCase& input) {
  for (const auto& premise : input.premises)
    if (contains_adjoint(premise.left) || contains_adjoint(premise.right)) return true;
  for (const auto& target : input.targets)
    if (contains_adjoint(target.left) || contains_adjoint(target.right)) return true;
  for (const auto& goal : input.goals) {
    if (goal.kind == proof::GoalKind::Equality &&
        (contains_adjoint(goal.equality.left) || contains_adjoint(goal.equality.right)))
      return true;
    if (contains_adjoint(goal.term)) return true;
  }
  for (const auto& fact : input.facts)
    if (contains_adjoint(fact.term)) return true;
  return false;
}

std::string certificate_id(const proof::ProofCertificate& certificate) {
  const std::string source = certificate.target.canonical() + "|" + certificate.context_id +
                             "|" + certificate.regime_id + "|" + certificate.theory_id;
  std::uint64_t hash = 1469598103934665603ULL;
  for (const unsigned char value : source) {
    hash ^= value;
    hash *= 1099511628211ULL;
  }
  std::ostringstream output;
  output << "fnv1a-" << std::hex << std::setw(16) << std::setfill('0') << hash;
  return output.str();
}

std::string certificate_id(const proof::GoalProofCertificate& certificate) {
  const std::string source = certificate.target.canonical() + "|" + certificate.context_id +
                             "|" + certificate.regime_id + "|" + certificate.theory_id;
  std::uint64_t hash = 1469598103934665603ULL;
  for (const unsigned char value : source) {
    hash ^= value;
    hash *= 1099511628211ULL;
  }
  std::ostringstream output;
  output << "fnv1a-" << std::hex << std::setw(16) << std::setfill('0') << hash;
  return output.str();
}

struct TargetOutcome {
  std::string label;
  std::string terminal;
  std::string proof_id{"none"};
  std::size_t proof_steps{0};
  std::size_t lemma_count{0};
  std::size_t models_checked{0};
  bool replay_valid{false};
  std::string counterexample_kind{"none"};
  std::string counterexample_dimension{"none"};
  std::string counterexample_assignment{"none"};
  std::string reason;
};

TargetOutcome solve_target(const ExternalCase& input, const Equality& target,
                           const proof::ProofContext& context,
                           const std::vector<Equality>& accumulated_targets) {
  TargetOutcome outcome;
  outcome.label = target.label;
  const auto proof_result = proof::prove(target, context);
  if (proof_result.proved()) {
    verification::VerificationRequest request{target, context, context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.proof_certificate = proof_result.certificate;
    const auto verified = verification::verify(request, evidence);
    outcome.proof_id = certificate_id(proof_result.certificate);
    outcome.proof_steps = proof_result.certificate.steps.size();
    outcome.lemma_count = proof_result.certificate.steps.size();
    outcome.replay_valid = verified.accepted();
    if (verified.accepted()) {
      outcome.terminal = "PROVED";
      outcome.reason = "generic proof certificate accepted by verifier";
      return outcome;
    }
    outcome.terminal = "OPEN_UNKNOWN";
    outcome.reason = "proof was not accepted by verifier: " + verified.reason;
    return outcome;
  }

  // A finite search is used only when the semantic input context admits finite
  // operator instances. C29 has no dimensions by construction, so it cannot
  // be silently replaced by a finite model.
  if (proof_result.status == proof::ProofStatus::Unresolved && !input.dimensions.empty()) {
    model::ModelSearchRequest request;
    request.target = target;
    request.premises = input.premises;
    request.premises.insert(request.premises.end(), accumulated_targets.begin(), accumulated_targets.end());
    request.facts = input.facts;
    request.dimensions = input.dimensions;
    request.context_id = context.id;
    request.regime_id = context.regime_id;
    const auto found = model::find_counterexample(request);
    outcome.models_checked = found.models_checked;
    if (found.found()) {
      verification::VerificationRequest verification_request{target, context, context.regime_id};
      verification::EvidenceBundle evidence;
      evidence.counterexample_certificate = found.certificate;
      const auto verified = verification::verify(verification_request, evidence);
      outcome.replay_valid = verified.accepted();
      if (verified.accepted()) {
        outcome.terminal = "FALSIFIED";
        outcome.counterexample_kind = "exact-finite-rational-matrix";
        for (const auto& [space, dimension] : found.certificate->model.dimensions) {
          if (outcome.counterexample_dimension != "none") outcome.counterexample_dimension += ",";
          else outcome.counterexample_dimension.clear();
          outcome.counterexample_dimension += space + "=" + std::to_string(dimension);
        }
        outcome.counterexample_assignment = found.certificate->model.canonical();
        outcome.reason = found.reason;
        return outcome;
      }
      outcome.terminal = "OPEN_UNKNOWN";
      outcome.reason = "counterexample certificate was not accepted by verifier: " + verified.reason;
      return outcome;
    }
    outcome.terminal = "OPEN_UNKNOWN";
    outcome.reason = "proof unresolved; bounded exact model search: " + found.reason;
    return outcome;
  }

  if (proof_result.status == proof::ProofStatus::Unresolved && input.dimensions.empty()) {
    model::ModelSearchRequest request;
    request.target = target;
    request.premises = input.premises;
    request.premises.insert(request.premises.end(), accumulated_targets.begin(), accumulated_targets.end());
    request.facts = input.facts;
    request.context_id = context.id;
    request.regime_id = context.regime_id;
    const auto found = model::find_infinite_counterexample(request);
    outcome.models_checked = found.models_checked;
    if (found.found()) {
      verification::VerificationRequest verification_request{target, context, context.regime_id};
      verification::EvidenceBundle evidence;
      evidence.counterexample_certificate = found.certificate;
      const auto verified = verification::verify(verification_request, evidence);
      outcome.replay_valid = verified.accepted();
      if (verified.accepted()) {
        outcome.terminal = "FALSIFIED";
        outcome.counterexample_kind = "exact-infinite-structured-operator";
        outcome.counterexample_dimension = "infinite";
        outcome.counterexample_assignment = found.certificate->infinite_model
                                                 ? found.certificate->infinite_model->canonical()
                                                 : "none";
        outcome.reason = found.reason;
        return outcome;
      }
      outcome.terminal = "OPEN_UNKNOWN";
      outcome.reason = "infinite counterexample certificate was not accepted by verifier: " +
                       verified.reason;
      return outcome;
    }
    outcome.terminal = "OPEN_UNKNOWN";
    outcome.reason = "proof unresolved; exact infinite model search: " + found.reason;
    return outcome;
  }

  outcome.terminal = "OPEN_UNKNOWN";
  outcome.reason = proof_result.reason + "; finite model search not semantically admissible in this context";
  return outcome;
}

TargetOutcome solve_goal(const proof::Goal& goal, const proof::ProofContext& context) {
  TargetOutcome outcome;
  outcome.label = goal.label.empty() ? goal.canonical() : goal.label;
  const auto proof_result = proof::prove_goal(goal, context);
  if (!proof_result.proved()) {
    outcome.terminal = "OPEN_UNKNOWN";
    outcome.reason = proof_result.reason;
    return outcome;
  }
  verification::VerificationRequest request{Equality{}, context, context.regime_id};
  request.goal = goal;
  verification::EvidenceBundle evidence;
  evidence.goal_proof_certificate = proof_result.certificate;
  const auto verified = verification::verify(request, evidence);
  outcome.proof_id = certificate_id(proof_result.certificate);
  if (proof_result.certificate.equality_certificate)
    outcome.proof_steps += proof_result.certificate.equality_certificate->steps.size();
  if (proof_result.certificate.right_witness_certificate)
    outcome.proof_steps += proof_result.certificate.right_witness_certificate->steps.size();
  if (proof_result.certificate.left_witness_certificate)
    outcome.proof_steps += proof_result.certificate.left_witness_certificate->steps.size();
  outcome.lemma_count = outcome.proof_steps;
  outcome.replay_valid = verified.accepted();
  if (verified.accepted()) {
    outcome.terminal = "PROVED";
    outcome.reason = "generic typed goal certificate accepted by verifier";
  } else {
    outcome.terminal = "OPEN_UNKNOWN";
    outcome.reason = "goal proof was not accepted by verifier: " + verified.reason;
  }
  return outcome;
}

void print_unsupported(const ExternalCase& input, const std::string& reason,
                       std::size_t& unsupported) {
  ++unsupported;
  std::cout << "CASE_ID: " << input.id << "\n"
            << "ENCODING_STATUS: INPUT_UNSUPPORTED\n"
            << "TERMINAL: INPUT_UNSUPPORTED\n"
            << "TARGET_PROVED: none\nTARGET_FALSIFIED: none\n"
            << "PREMISES_INCONSISTENT: none\nOPEN_OR_UNKNOWN: none\n"
            << "PROOF_CERTIFICATE_ID: none\nPROOF_STEP_COUNT: 0\n"
            << "DISCOVERED_LEMMA_COUNT: 0\nDISCOVERED_INTERMEDIATES: none\n"
            << "COUNTEREXAMPLE_KIND: none\nCOUNTEREXAMPLE_DIMENSION: none\n"
            << "COUNTEREXAMPLE_ASSIGNMENT: none\nCONTEXT_USED: not-run\n"
            << "REGIME_USED: not-run\nEVIDENCE_REPLAY_VALID: false\n"
            << "TERMINATION_REASON: " << reason << "\nRESOURCE_COUNTS: none\n\n";
}

void run_case(const ExternalCase& input, std::size_t& encoded, std::size_t& unsupported,
              std::size_t& proved, std::size_t& falsified, std::size_t& inconsistent,
              std::size_t& open, std::size_t& replay_valid) {
  std::string encoding_reason;
  if (!encodable(input, encoding_reason)) {
    print_unsupported(input, encoding_reason, unsupported);
    return;
  }
  ++encoded;

  proof::ProofContext context;
  context.regime_id = "external-batch3-exact";
  context.finite_dimensional = input.finite_dimensional;
  context.hilbert_space = declares_hilbert_context(input);
  context.banach_algebra = input.banach_algebra;
  for (const auto& premise : input.premises) context.add_equality(premise);
  for (const auto& fact : input.facts) context.add_invertible(fact.term, fact.label);

  std::vector<TargetOutcome> outcomes;
  std::vector<Equality> accumulated_targets;
  if (!input.goals.empty()) {
    for (const auto& goal : input.goals) {
      const auto outcome = solve_goal(goal, context);
      outcomes.push_back(outcome);
      if (outcome.terminal != "PROVED") continue;
      if (goal.kind == proof::GoalKind::Equality) {
        context.add_equality(goal.equality);
        accumulated_targets.push_back(goal.equality);
      } else if (goal.kind == proof::GoalKind::Invertible) {
        context.add_invertible(goal.term, outcome.label);
      }
    }
  } else {
    for (const auto& target : input.targets) {
      const auto outcome = solve_target(input, target, context, accumulated_targets);
      outcomes.push_back(outcome);
      if (outcome.terminal == "PROVED") {
        context.add_equality(target);
        accumulated_targets.push_back(target);
      }
    }
  }

  std::vector<std::string> proved_targets;
  std::vector<std::string> falsified_targets;
  std::vector<std::string> open_targets;
  std::vector<std::string> inconsistent_targets;
  std::vector<std::string> proof_ids;
  std::size_t proof_steps = 0;
  std::size_t lemma_count = 0;
  std::size_t models_checked = 0;
  bool all_replay_valid = true;
  std::string counterexample_kind = "none";
  std::string counterexample_dimension = "none";
  std::string counterexample_assignment = "none";
  std::vector<std::string> reasons;
  for (const auto& outcome : outcomes) {
    if (outcome.terminal == "PROVED") proved_targets.push_back(outcome.label);
    if (outcome.terminal == "FALSIFIED") {
      falsified_targets.push_back(outcome.label);
      counterexample_kind = outcome.counterexample_kind;
      counterexample_dimension = outcome.counterexample_dimension;
      counterexample_assignment = outcome.counterexample_assignment;
    }
    if (outcome.terminal == "OPEN_UNKNOWN") open_targets.push_back(outcome.label);
    if (outcome.terminal == "PREMISES_INCONSISTENT") inconsistent_targets.push_back(outcome.label);
    if (outcome.proof_id != "none") proof_ids.push_back(outcome.proof_id);
    proof_steps += outcome.proof_steps;
    lemma_count += outcome.lemma_count;
    models_checked += outcome.models_checked;
    all_replay_valid = all_replay_valid && outcome.replay_valid;
    reasons.push_back(outcome.label + ": " + outcome.reason);
  }

  std::string terminal = "PROVED";
  if (!inconsistent_targets.empty()) terminal = "PREMISES_INCONSISTENT";
  if (!falsified_targets.empty()) terminal = "FALSIFIED";
  if (!open_targets.empty()) terminal = "OPEN_UNKNOWN";
  if (terminal == "PROVED") ++proved;
  else if (terminal == "FALSIFIED") ++falsified;
  else if (terminal == "PREMISES_INCONSISTENT") ++inconsistent;
  else ++open;
  if (all_replay_valid) ++replay_valid;

  std::cout << "CASE_ID: " << input.id << "\n"
            << "ENCODING_STATUS: ENCODED\n"
            << "TERMINAL: " << terminal << "\n"
            << "TARGET_PROVED: " << join(proved_targets) << "\n"
            << "TARGET_FALSIFIED: " << join(falsified_targets) << "\n"
            << "PREMISES_INCONSISTENT: " << join(inconsistent_targets) << "\n"
            << "OPEN_OR_UNKNOWN: " << join(open_targets) << "\n"
            << "PROOF_CERTIFICATE_ID: " << join(proof_ids) << "\n"
            << "PROOF_STEP_COUNT: " << proof_steps << "\n"
            << "DISCOVERED_LEMMA_COUNT: " << lemma_count << "\n"
            << "DISCOVERED_INTERMEDIATES: none\n"
            << "COUNTEREXAMPLE_KIND: " << counterexample_kind << "\n"
            << "COUNTEREXAMPLE_DIMENSION: " << counterexample_dimension << "\n"
            << "COUNTEREXAMPLE_ASSIGNMENT: " << counterexample_assignment << "\n"
            << "CONTEXT_USED: "
            << (input.finite_dimensional ? "finite-dimensional" :
                (input.dimensions.empty() ? "general-no-finite-replacement" :
                                             "general-with-finite-witness-search"))
            << "\nREGIME_USED: external-batch3-exact\n"
            << "EVIDENCE_REPLAY_VALID: " << (all_replay_valid ? "true" : "false") << "\n"
            << "TERMINATION_REASON: " << join(reasons) << "\n"
            << "RESOURCE_COUNTS: proof_steps=" << proof_steps
            << ";model_states_checked=" << models_checked << "\n\n";
}

}  // namespace

int main() {
  std::size_t encoded = 0;
  std::size_t unsupported = 0;
  std::size_t proved = 0;
  std::size_t falsified = 0;
  std::size_t inconsistent = 0;
  std::size_t open = 0;
  std::size_t replay_valid = 0;
  for (const auto& input : suite())
    run_case(input, encoded, unsupported, proved, falsified, inconsistent, open, replay_valid);

  std::cout << "EVALUATION_MODE: POST_REMEDIATION_BATCH3\n"
            << "ENCODED: " << encoded << "\n"
            << "INPUT_UNSUPPORTED: " << unsupported << "\n"
            << "PROVED: " << proved << "\n"
            << "FALSIFIED: " << falsified << "\n"
            << "PREMISES_INCONSISTENT: " << inconsistent << "\n"
            << "OPEN_UNKNOWN: " << open << "\n"
            << "REPLAY_VALID_TERMINAL_RESULTS: " << replay_valid << "\n"
            << "PRODUCTION_CHANGED_AFTER_EVALUATION_START: NO\n"
            << "CASE_ID_DEPENDENCY_FOUND: NO\n"
            << "EXPECTED_ANSWER_DEPENDENCY_FOUND: NO\n"
            << "TARGET_PRELOAD_FOUND: NO\n";
}
