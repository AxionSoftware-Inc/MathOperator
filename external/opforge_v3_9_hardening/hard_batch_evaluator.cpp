#include "opforge/v3_9/model.hpp"
#include "opforge/v3_9/verification.hpp"
#include "evaluator_support.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace algebra = opforge::v3_9::algebra;
namespace model = opforge::v3_9::model;
namespace proof = opforge::v3_9::proof;
namespace verification = opforge::v3_9::verification;

using algebra::Term;
using algebra::TermPtr;
using algebra::Type;
using proof::Equality;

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

TermPtr subtract(const TermPtr& left, const TermPtr& right, const std::string& field) {
  return Term::add(left, Term::scale(Term::scalar("-1", field), right));
}

TermPtr integer_scale(long long value, const TermPtr& term, const std::string& field) {
  return Term::scale(Term::scalar(std::to_string(value), field), term);
}

struct Challenge {
  std::string id;
  std::vector<Equality> premises;
  Equality target;
  std::vector<proof::Fact> facts;
  bool finite{false};
  bool hilbert{false};
  bool banach{false};
  std::map<std::string, std::size_t> dimensions;
};

Challenge h01() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"H01", {{product({a, b}), Term::identity(h), "AB-identity"}},
          {product({b, a}), Term::identity(h), "target"}, {}, false, false, false, {}};
}

Challenge h02() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  return {"H02", {}, {Term::inverse(product({a, b, c})),
                         product({Term::inverse(c), Term::inverse(b), Term::inverse(a)}),
                         "target"},
          {proof::Fact::invertible_fact(a, "A-invertible"),
           proof::Fact::invertible_fact(b, "B-invertible"),
           proof::Fact::invertible_fact(c, "C-invertible")}, false, false, false, {}};
}

Challenge h03() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto s = Term::symbol("S", op);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h);
  const auto polynomial = [&](const TermPtr& value) {
    return Term::add(
        Term::add(subtract(power(value, h, 6), integer_scale(3, power(value, h, 4), "Q"), "Q"),
                  integer_scale(2, power(value, h, 2), "Q")),
        Term::scale(Term::scalar("-1"), identity));
  };
  return {"H03", {{b, product({s, a, Term::inverse(s)}), "similarity"},
                   {polynomial(a), Term::zero(op), "polynomial"}},
          {polynomial(b), Term::zero(op), "target"},
          {proof::Fact::invertible_fact(s, "S-invertible")}, false, false, false, {}};
}

Challenge h04() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"H04", {{product({a, b}), product({b, a}), "commutation"}},
          {product({Term::inverse(a), b}), product({b, Term::inverse(a)}), "target"},
          {proof::Fact::invertible_fact(a, "A-invertible")}, false, false, false, {}};
}

Challenge h05() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto sum = Term::add(Term::add(a, b), c);
  return {"H05", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
                   {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
                   {product({Term::adjoint(c), c}), product({c, Term::adjoint(c)}), "C-normal"},
                   {product({a, b}), product({b, a}), "AB-commutes"},
                   {product({a, c}), product({c, a}), "AC-commutes"},
                   {product({b, c}), product({c, b}), "BC-commutes"}},
          {product({Term::adjoint(sum), sum}), product({sum, Term::adjoint(sum)}), "target"},
          {}, false, true, false, {}};
}

Challenge h06() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto n = Term::symbol("N", op);
  return {"H06", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "normal"},
                   {product({n, n}), Term::zero(op), "square-zero"}},
          {n, Term::zero(op), "target"}, {}, false, true, false, {}};
}

Challenge h07() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto scalar = Type::scalar(field);
  const auto lambda = Term::symbol("lambda", scalar);
  const auto mu = Term::symbol("mu", scalar);
  const auto a = Term::symbol("A", op);
  return {"H07", {},
          {Term::scale(Term::add(lambda, mu), a),
           Term::add(Term::scale(lambda, a), Term::scale(mu, a)), "target"},
          {}, false, false, false, {}};
}

Challenge h08() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"H08", {{power(a, h, 2), Term::zero(op), "A-square-zero"},
                   {power(b, h, 2), Term::zero(op), "B-square-zero"}},
          {power(product({a, b}), h, 3), Term::zero(op), "target"}, {}, true, false, false,
          {{"H", 2}}};
}

Challenge h09() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"H09", {{power(a, h, 2), Term::zero(op), "A-square-zero"},
                   {power(b, h, 2), Term::zero(op), "B-square-zero"}},
          {power(Term::add(a, b), h, 4), Term::zero(op), "target"}, {}, true, false, false,
          {{"H", 2}}};
}

Challenge h10() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"H10", {{product({a, b}), Term::identity(h), "AB-identity"}},
          {power(product({b, a}), h, 3), Term::identity(h), "target"}, {}, true, false, false,
          {{"H", 2}}};
}

Challenge h11() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto sum = Term::add(a, b);
  return {"H11", {{product({a, b}), product({b, a}), "commutation"}},
          {Term::inverse(sum), Term::add(Term::inverse(a), Term::inverse(b)), "target"},
          {proof::Fact::invertible_fact(a, "A-invertible"),
           proof::Fact::invertible_fact(b, "B-invertible"),
           proof::Fact::invertible_fact(sum, "sum-invertible")},
          true, false, false, {{"H", 2}}};
}

Challenge h12() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto scalar = Type::scalar(field);
  const auto a = Term::symbol("A", op);
  const auto lambda = Term::symbol("lambda", scalar);
  const auto mu = Term::symbol("mu", scalar);
  const auto nu = Term::symbol("nu", scalar);
  const auto identity = Term::identity(h, field);
  const auto affine = [&](const TermPtr& value) {
    return Term::add(a, Term::scale(value, Term::scale(Term::scalar("-1", field), identity)));
  };
  const auto lambda_inverse = Term::inverse(affine(lambda));
  const auto nu_inverse = Term::inverse(affine(nu));
  return {"H12", {},
          {Term::add(lambda_inverse,
                    Term::scale(Term::scalar("-1", field), nu_inverse)),
           Term::scale(Term::add(lambda, Term::scale(Term::scalar("-1", field), nu)),
                       product({lambda_inverse, nu_inverse})),
           "target"},
          {proof::Fact::invertible_fact(affine(lambda), "lambda-resolvent"),
           proof::Fact::invertible_fact(affine(mu), "mu-resolvent"),
           proof::Fact::invertible_fact(affine(nu), "nu-resolvent")},
          false, false, false, {}};
}

Challenge h13() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto n = Term::symbol("N", op);
  return {"H13", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "normal"},
                   {power(n, h, 4), Term::zero(op), "nilpotent"}},
          {product({n, n}), Term::zero(op), "target"}, {}, false, true, false, {}};
}

Challenge h14() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto value = product({a, b, c});
  return {"H14", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
                   {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
                   {product({Term::adjoint(c), c}), product({c, Term::adjoint(c)}), "C-normal"},
                   {product({a, b}), product({b, a}), "AB-commutes"},
                   {product({a, c}), product({c, a}), "AC-commutes"},
                   {product({b, c}), product({c, b}), "BC-commutes"}},
          {product({Term::adjoint(value), value}), product({value, Term::adjoint(value)}), "target"},
          {}, false, true, false, {}};
}

Challenge h15() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto identity = Term::identity(h, field);
  return {"H15", {{subtract(product({a, b}), product({b, a}), field), identity,
                    "commutator-is-identity"}},
          {identity, Term::zero(op), "target"}, {}, false, false, true, {}};
}

std::vector<Challenge> suite() {
  return {h01(), h02(), h03(), h04(), h05(), h06(), h07(), h08(),
          h09(), h10(), h11(), h12(), h13(), h14(), h15()};
}

bool run(const Challenge& challenge, const std::map<std::string, std::string>& expected) {
  proof::ProofContext context;
  context.regime_id = "external-batch4-hard";
  context.finite_dimensional = challenge.finite;
  context.hilbert_space = challenge.hilbert;
  context.banach_algebra = challenge.banach;
  for (const auto& premise : challenge.premises) context.add_equality(premise);
  for (const auto& fact : challenge.facts) context.add_invertible(fact.term, fact.label);

  const auto proof_result = proof::prove(challenge.target, context);
  if (proof_result.proved()) {
    verification::VerificationRequest request{challenge.target, context, context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.proof_certificate = proof_result.certificate;
    const auto verified = verification::verify(request, evidence);
    const auto observed = verified.accepted() ? "PROVED" : "OPEN_UNKNOWN";
    const auto replay_valid = verified.accepted();
    std::cout << "CASE_ID: " << challenge.id << "\n"
              << "ENGINE_RESULT: " << observed << "\n"
              << "EVIDENCE_REPLAY_VALID: " << (replay_valid ? "true" : "false") << "\n"
              << "DETAIL: " << (replay_valid ? proof_result.reason : verified.reason) << "\n\n";
    return opforge_v3_9_external::matches(expected, challenge.id, observed, replay_valid);
  }

  if (challenge.finite) {
    model::ModelSearchRequest request;
    request.target = challenge.target;
    request.premises = challenge.premises;
    request.facts = challenge.facts;
    request.dimensions = challenge.dimensions;
    request.context_id = context.id;
    request.regime_id = context.regime_id;
    const auto found = model::find_counterexample(request);
    if (found.found()) {
      verification::VerificationRequest verification_request{challenge.target, context,
                                                              context.regime_id};
      verification::EvidenceBundle evidence;
      evidence.counterexample_certificate = found.certificate;
      const auto verified = verification::verify(verification_request, evidence);
      const auto observed = verified.accepted() ? "FALSIFIED" : "OPEN_UNKNOWN";
      const auto replay_valid = verified.accepted();
      std::cout << "CASE_ID: " << challenge.id << "\n"
                << "ENGINE_RESULT: " << observed << "\n"
                << "EVIDENCE_REPLAY_VALID: " << (replay_valid ? "true" : "false") << "\n"
                << "DETAIL: " << (replay_valid ? found.reason : verified.reason) << "\n\n";
      return opforge_v3_9_external::matches(expected, challenge.id, observed, replay_valid);
    }
  }
  std::cout << "CASE_ID: " << challenge.id << "\n"
            << "ENGINE_RESULT: OPEN_UNKNOWN\n"
            << "EVIDENCE_REPLAY_VALID: false\n"
            << "DETAIL: " << proof_result.reason << "\n\n";
  return opforge_v3_9_external::matches(expected, challenge.id, "OPEN_UNKNOWN", false);
}

}  // namespace

int main() {
  const auto expected = opforge_v3_9_external::load_expected();
  bool passed = !expected.empty();
  for (const auto& challenge : suite()) passed = run(challenge, expected) && passed;
  return passed ? 0 : 1;
}
