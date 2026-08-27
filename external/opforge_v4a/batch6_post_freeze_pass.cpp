#include "opforge/v4a/model.hpp"
#include "opforge/v4a/verification.hpp"

#include <initializer_list>
#include <iostream>
#include <map>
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

TermPtr polynomial(const TermPtr& value, const Type& space) {
  const auto field = std::string("Q");
  const auto identity = Term::identity(space, field);
  return Term::add(
      Term::add(power(value, space, 6, field),
                Term::scale(Term::scalar("-2", field), power(value, space, 4, field))),
      Term::add(Term::scale(Term::scalar("7", field), power(value, space, 2, field)),
                Term::scale(Term::scalar("-1", field), identity)));
}

struct Challenge {
  std::string id;
  std::vector<Equality> premises;
  Equality target;
  std::vector<Fact> facts;
  std::map<std::string, std::size_t> dimensions;
  model::ModelSearchPolicy policy;
  std::size_t max_models{10000};
  bool model_route{false};
  bool hilbert_space{false};
};

Challenge pf01() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  return {"PF01",
          {{product({a, b}), product({b, a}), "AB-commutes"},
           {product({a, c}), product({c, a}), "AC-commutes"},
           {product({a, d}), product({d, a}), "AD-commutes"}},
          {product({a, Term::add(Term::add(b, c), d)}),
           product({Term::add(Term::add(b, c), d), a}), "target"},
          {}, {}, {}, 10000, false, false};
}

Challenge pf02() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  const auto sum = Term::add(Term::add(b, c), d);
  return {"PF02",
          {{product({a, b}), product({b, a}), "AB-commutes"},
           {product({a, c}), product({c, a}), "AC-commutes"},
           {product({a, d}), product({d, a}), "AD-commutes"}},
          {product({a, Term::inverse(sum)}), product({Term::inverse(sum), a}), "target"},
          {Fact::invertible_fact(sum, "BCD-invertible")}, {}, {}, 10000, false, false};
}

Challenge pf03() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto s = Term::symbol("S", op);
  const auto r = Term::symbol("R", op);
  const auto si = Term::inverse(s);
  const auto ri = Term::inverse(r);
  return {"PF03",
          {{b, product({s, a, si}), "B-similarity"},
           {c, product({r, b, ri}), "C-similarity"},
           {polynomial(a, h), Term::zero(op), "A-polynomial"}},
          {polynomial(c, h), Term::zero(op), "target"},
          {Fact::invertible_fact(s, "S-invertible"), Fact::invertible_fact(r, "R-invertible")},
          {}, {}, 10000, false, false};
}

Challenge pf04() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto s = Term::symbol("S", op);
  return {"PF04", {},
          {Term::adjoint(Term::inverse(s)), Term::inverse(Term::adjoint(s)), "target"},
          {Fact::invertible_fact(s, "S-invertible")}, {}, {}, 10000, false, false};
}

Challenge pf05() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"PF05", {{product({a, b}), product({b, a}), "AB-commutes"}},
          {product({a, Term::inverse(b)}), product({Term::inverse(b), a}), "target"},
          {Fact::invertible_fact(b, "B-invertible")}, {}, {}, 10000, false, false};
}

Challenge pf06() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto n = Term::symbol("N", op);
  return {"PF06", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "N-normal"},
                   {power(n, h, 2), n, "N-idempotent"}},
          {Term::adjoint(n), n, "target"}, {}, {}, {}, 10000, false, true};
}

Challenge pf07() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto value = product({a, b, c});
  return {"PF07",
          {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
           {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
           {product({Term::adjoint(c), c}), product({c, Term::adjoint(c)}), "C-normal"},
           {product({a, b}), product({b, a}), "AB-commutes"},
           {product({a, c}), product({c, a}), "AC-commutes"},
           {product({b, c}), product({c, b}), "BC-commutes"}},
          {product({Term::adjoint(value), value}), product({value, Term::adjoint(value)}),
           "target"},
          {}, {}, {}, 10000, false, true};
}

Challenge pf08() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto n = Term::symbol("N", op);
  return {"PF08", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "N-normal"},
                   {power(n, h, 18), Term::zero(op), "N18-zero"}},
          {power(n, h, 6), Term::zero(op), "target"}, {}, {}, {}, 10000, false, true};
}

Challenge pf09() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto p = Term::symbol("P", op);
  Challenge result{"PF09", {}, {p, Term::zero(op), "target"}, {}, {{"H", 3}}, {}, 100,
                   true, false};
  result.policy.family = model::MatrixFamily::Projection;
  return result;
}

Challenge pf10() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto n = Term::symbol("N", op);
  Challenge result{"PF10", {{power(n, h, 3), Term::zero(op), "N3-zero"}},
                   {power(n, h, 2), Term::zero(op), "target"}, {}, {{"H", 3}}, {}, 100,
                   true, false};
  result.policy.family = model::MatrixFamily::Nilpotent;
  result.policy.max_nonzero_entries = 2;
  return result;
}

Challenge pf11() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  Challenge result{"PF11", {{product({a, b}), Term::zero(op), "AB-zero"}},
                   {product({b, a}), Term::zero(op), "target"}, {}, {{"H", 2}}, {}, 10000,
                   true, false};
  result.policy.family = model::MatrixFamily::Dense;
  return result;
}

Challenge pf12() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"PF12", {{product({a, b}), product({b, a}), "AB-commutes"}},
          {product({a, Term::inverse(b)}), product({Term::inverse(b), a}), "target"},
          {}, {}, {}, 10000, false, false};
}

std::vector<Challenge> suite() {
  return {pf01(), pf02(), pf03(), pf04(), pf05(), pf06(),
          pf07(), pf08(), pf09(), pf10(), pf11(), pf12()};
}

void print_result(const Challenge& challenge, const std::string& result,
                  bool replay_valid, const std::string& detail,
                  const std::string& coverage = "not-run", std::size_t models_checked = 0) {
  std::cout << "CASE_ID: " << challenge.id << "\n"
            << "ENGINE_RESULT: " << result << "\n"
            << "EVIDENCE_REPLAY_VALID: " << (replay_valid ? "true" : "false") << "\n"
            << "SEARCH_COVERAGE: " << coverage << "\n"
            << "MODELS_CHECKED: " << models_checked << "\n"
            << "DETAIL: " << detail << "\n\n";
}

void run(const Challenge& challenge) {
  proof::ProofContext context;
  context.regime_id = "external-post-freeze-unseen";
  context.hilbert_space = challenge.hilbert_space;
  for (const auto& premise : challenge.premises) context.add_equality(premise);
  for (const auto& fact : challenge.facts) context.add_invertible(fact.term, fact.label);
  context.refresh_id();

  const auto proof_result = proof::prove(challenge.target, context);
  if (proof_result.proved()) {
    verification::VerificationRequest request{challenge.target, context, context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.proof_certificate = proof_result.certificate;
    const auto verified = verification::verify(request, evidence);
    print_result(challenge, verified.accepted() ? "PROVED" : "OPEN_UNKNOWN",
                 verified.accepted(), verified.accepted() ? proof_result.reason : verified.reason);
    return;
  }

  if (!challenge.model_route) {
    print_result(challenge, "OPEN_UNKNOWN", false, proof_result.reason);
    return;
  }

  model::ModelSearchRequest request;
  request.target = challenge.target;
  request.premises = challenge.premises;
  request.facts = challenge.facts;
  request.dimensions = challenge.dimensions;
  request.policy = challenge.policy;
  request.max_models = challenge.max_models;
  request.context_id = context.id;
  request.regime_id = context.regime_id;
  const auto searched = model::find_counterexample(request);
  if (!searched.found()) {
    print_result(challenge, "OPEN_UNKNOWN", false, searched.reason,
                 model::to_string(searched.coverage), searched.models_checked);
    return;
  }

  verification::VerificationRequest verification_request{challenge.target, context,
                                                          context.regime_id};
  verification::EvidenceBundle evidence;
  evidence.counterexample_certificate = searched.certificate;
  const auto verified = verification::verify(verification_request, evidence);
  print_result(challenge, verified.accepted() ? "FALSIFIED" : "OPEN_UNKNOWN",
               verified.accepted(), verified.accepted() ? searched.reason : verified.reason,
               model::to_string(searched.coverage), searched.models_checked);
}

}  // namespace

int main() {
  for (const auto& challenge : suite()) run(challenge);
}
