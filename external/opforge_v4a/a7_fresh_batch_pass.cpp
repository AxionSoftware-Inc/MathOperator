#include "opforge/v4a/model.hpp"
#include "opforge/v4a/verification.hpp"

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

TermPtr subtract(const TermPtr& left, const TermPtr& right, const std::string& field = "Q") {
  return Term::add(left, Term::scale(Term::scalar("-1", field), right));
}

TermPtr scale(long long value, const TermPtr& term, const std::string& field = "Q") {
  return Term::scale(Term::scalar(std::to_string(value), field), term);
}

void commute(proof::ProofContext& context, const TermPtr& left, const TermPtr& right,
             const std::string& label) {
  context.add_equality({product({left, right}), product({right, left}), label});
}

struct Challenge {
  std::string id;
  std::vector<Equality> premises;
  Equality target;
  std::vector<std::pair<TermPtr, std::string>> invertible;
  std::vector<proof::SideCondition> side_conditions;
  bool search_finite_model{false};
  std::map<std::string, std::size_t> dimensions;
};

TermPtr degree_ten_polynomial(const TermPtr& value, const Type& h) {
  const auto identity = Term::identity(h);
  return Term::add(
      Term::add(power(value, h, 10), scale(-5, power(value, h, 8))),
      Term::add(scale(3, power(value, h, 6)),
                Term::add(scale(-2, power(value, h, 4)),
                          Term::add(power(value, h, 2), scale(-1, identity)))));
}

TermPtr degree_four_polynomial(const TermPtr& value, const Type& h) {
  return Term::add(Term::add(power(value, h, 4), scale(-2, power(value, h, 2))),
                   Term::identity(h));
}

Challenge f01() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  const auto e = Term::symbol("E", op);
  Challenge result{"F01", {}, {}, {}, {proof::SideCondition::hilbert_space(
                                             proof::SideConditionState::Satisfied,
                                             "fresh-hilbert")}, false, {}};
  const std::vector<TermPtr> values{a, b, c, d, e};
  for (const auto& value : values)
    result.premises.push_back({product({Term::adjoint(value), value}),
                               product({value, Term::adjoint(value)}), "normal"});
  for (std::size_t left = 0; left < values.size(); ++left)
    for (std::size_t right = left + 1; right < values.size(); ++right)
      result.premises.push_back({product({values[left], values[right]}),
                                 product({values[right], values[left]}), "pairwise-commutation"});
  const auto value = product({a, b, c, d, e});
  result.target = {product({Term::adjoint(value), value}),
                   product({value, Term::adjoint(value)}), "target"};
  return result;
}

Challenge f02() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto s = Term::symbol("S", op);
  const auto r = Term::symbol("R", op);
  const auto p_a = degree_ten_polynomial(a, h);
  const auto p_c = degree_ten_polynomial(c, h);
  return {"F02", {{b, product({s, a, Term::inverse(s)}), "first-similarity"},
                   {c, product({r, b, Term::inverse(r)}), "second-similarity"},
                   {p_a, Term::zero(op), "degree-ten-premise"}},
          {p_c, Term::zero(op), "target"}, {{s, "S-invertible"}, {r, "R-invertible"}}, {}, false, {}};
}

Challenge f03() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  const auto e = Term::symbol("E", op);
  const auto sum = Term::add(Term::add(Term::add(b, c), d), e);
  Challenge result{"F03", {},
                   {product({a, Term::inverse(sum)}), product({Term::inverse(sum), a}), "target"},
                   {{sum, "sum-invertible"}}, {}, false, {}};
  for (const auto& value : {b, c, d, e})
    result.premises.push_back({product({a, value}), product({value, a}), "component-commutation"});
  return result;
}

Challenge f04() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto n = Term::symbol("N", op);
  return {"F04", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "normal"},
                   {power(n, h, 15), Term::zero(op), "N15-zero"}},
          {power(n, h, 3), Term::zero(op), "target"}, {},
          {proof::SideCondition::hilbert_space(proof::SideConditionState::Satisfied,
                                                "fresh-Hilbert")}, false, {}};
}

Challenge f05() {
  // This case intentionally differs from F04 only in the source exponent.
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "C");
  const auto n = Term::symbol("N", op);
  return {"F05", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "normal"},
                   {power(n, h, 10), Term::zero(op), "N10-zero"}},
          {power(n, h, 3), Term::zero(op), "target"}, {},
          {proof::SideCondition::hilbert_space(proof::SideConditionState::Satisfied,
                                                "fresh-Hilbert")}, false, {}};
}

Challenge f06() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  const auto e = Term::symbol("E", op);
  const auto sum = Term::add(Term::add(Term::add(b, c), d), e);
  Challenge result{"F06", {},
                   {product({a, Term::inverse(sum)}), product({Term::inverse(sum), a}), "target"},
                   {}, {}, false, {}};
  for (const auto& value : {b, c, d, e})
    result.premises.push_back({product({a, value}), product({value, a}), "component-commutation"});
  return result;
}

Challenge f07() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"F07", {{product({a, b}), Term::identity(h), "AB-identity"}},
          {product({b, a}), Term::identity(h), "target"}, {},
          {proof::SideCondition::finite_dimensional(proof::SideConditionState::Incompatible,
                                                     "infinite-control")}, false, {}};
}

Challenge f08() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto op = Type::operator_type(h, h, field);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"F08", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
                   {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
                   {product({a, b}), product({b, a}), "AB-commutes"}},
          {Term::adjoint(product({a, b})), product({a, b}), "target"}, {},
          {proof::SideCondition::hilbert_space(proof::SideConditionState::Incompatible,
                                                "non-Hilbert-control")}, false, {}};
}

Challenge f09() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto s = Term::symbol("S", op);
  const auto core = product({a, b});
  return {"F09", {{c, product({s, core, Term::inverse(s)}), "composite-similarity"},
                   {degree_four_polynomial(core, h), Term::zero(op), "composite-polynomial"}},
          {degree_four_polynomial(c, h), Term::zero(op), "target"}, {{s, "S-invertible"}}, {}, false, {}};
}

Challenge f10() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  return {"F10", {{power(a, h, 2), Term::zero(op), "A-square-zero"}},
          {a, Term::identity(h), "target"}, {}, {}, true, {{"H", 2}}};
}

std::vector<Challenge> suite() {
  return {f01(), f02(), f03(), f04(), f05(), f06(), f07(), f08(), f09(), f10()};
}

void run(const Challenge& challenge) {
  proof::ProofContext context;
  context.regime_id = "external-a7-fresh";
  for (const auto& condition : challenge.side_conditions) context.add_side_condition(condition);
  for (const auto& premise : challenge.premises) context.add_equality(premise);
  for (const auto& [term, label] : challenge.invertible) context.add_invertible(term, label);

  const auto proof_result = proof::prove(challenge.target, context);
  if (proof_result.proved()) {
    verification::VerificationRequest request{challenge.target, context, context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.proof_certificate = proof_result.certificate;
    const auto verified = verification::verify(request, evidence);
    std::cout << "CASE_ID: " << challenge.id << "\n"
              << "ENGINE_RESULT: " << (verified.accepted() ? "PROVED" : "OPEN_UNKNOWN") << "\n"
              << "EVIDENCE_REPLAY_VALID: " << (verified.accepted() ? "true" : "false") << "\n"
              << "DETAIL: " << (verified.accepted() ? proof_result.reason : verified.reason) << "\n\n";
    return;
  }

  if (challenge.search_finite_model) {
    model::ModelSearchRequest request;
    request.target = challenge.target;
    request.premises = challenge.premises;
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
      std::cout << "CASE_ID: " << challenge.id << "\n"
                << "ENGINE_RESULT: " << (verified.accepted() ? "FALSIFIED" : "OPEN_UNKNOWN") << "\n"
                << "EVIDENCE_REPLAY_VALID: " << (verified.accepted() ? "true" : "false") << "\n"
                << "DETAIL: " << (verified.accepted() ? found.reason : verified.reason) << "\n\n";
      return;
    }
  }
  std::cout << "CASE_ID: " << challenge.id << "\n"
            << "ENGINE_RESULT: OPEN_UNKNOWN\n"
            << "EVIDENCE_REPLAY_VALID: false\n"
            << "DETAIL: " << proof_result.reason << "\n\n";
}

}  // namespace

int main() {
  for (const auto& challenge : suite()) run(challenge);
}
