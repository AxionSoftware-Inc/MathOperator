#include "opforge/v4a/model.hpp"
#include "opforge/v4a/property_rules.hpp"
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

TermPtr product(std::initializer_list<TermPtr> factors) {
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(result, *iterator);
  return result;
}

TermPtr sum(std::initializer_list<TermPtr> terms) {
  auto iterator = terms.begin();
  TermPtr result = *iterator++;
  for (; iterator != terms.end(); ++iterator) result = Term::add(result, *iterator);
  return result;
}

TermPtr power(const TermPtr& value, const Type& space, int exponent,
             const std::string& field = "Q") {
  if (exponent == 0) return Term::identity(space, field);
  TermPtr result = value;
  for (int index = 1; index < exponent; ++index) result = Term::compose(result, value);
  return result;
}

struct Challenge {
  std::string id;
  std::vector<Equality> premises;
  Equality target;
  std::vector<proof::Fact> facts;
  std::vector<proof::SideCondition> side_conditions;
  bool model_route{false};
  std::map<std::string, std::size_t> dimensions;
  model::ModelSearchPolicy policy;
  std::size_t max_models{10000};
};

Challenge k01() {
  const auto h = Type::space("H");
  const auto scalar = Type::scalar("Q");
  const auto op = Type::operator_type(h, h, "Q");
  const auto lambda = Term::symbol("lambda", scalar);
  const auto mu = Term::symbol("mu", scalar);
  const auto a = Term::symbol("A", op);
  return {"K01", {}, {Term::scale(Term::add(lambda, mu), a),
                         Term::add(Term::scale(lambda, a), Term::scale(mu, a)), "target"}};
}

Challenge k02() {
  const auto h = Type::space("H");
  const auto scalar = Type::scalar("Q");
  const auto op = Type::operator_type(h, h, "Q");
  const auto lambda = Term::symbol("lambda", scalar);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K02", {}, {Term::scale(lambda, Term::add(a, b)),
                         Term::add(Term::scale(lambda, a), Term::scale(lambda, b)), "target"}};
}

Challenge k03() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K03", {}, {Term::adjoint(product({a, b})),
                         product({Term::adjoint(b), Term::adjoint(a)}), "target"}};
}

Challenge k04() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  return {"K04", {}, {Term::commutator(a, Term::add(b, c)),
                         Term::add(Term::commutator(a, b), Term::commutator(a, c)), "target"}};
}

Challenge k05() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  return {"K05", {}, {Term::adjoint(Term::adjoint(a)), a, "target"}};
}

Challenge k06() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K06", {{a, b, "A-equals-B"}}, {Term::adjoint(a), Term::adjoint(b), "target"}};
}

Challenge k07() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K07", {{a, b, "A-equals-B"}}, {Term::inverse(a), Term::inverse(b), "target"}};
}

Challenge k08() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K08", {{a, b, "A-equals-B"}},
          {Term::adjoint(Term::inverse(a)), Term::adjoint(Term::inverse(b)), "target"}};
}

Challenge k09() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  return {"K09", {{a, Term::add(b, c), "A-equals-B-plus-C"}},
          {product({a, d}), Term::add(product({b, d}), product({c, d})), "target"}};
}

Challenge k10() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K10", {}, {Term::inverse(product({a, b})),
                         product({Term::inverse(b), Term::inverse(a)}), "target"},
          {proof::Fact::invertible_fact(a, "A-invertible"),
           proof::Fact::invertible_fact(b, "B-invertible")}};
}

Challenge k11() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"K11", {{product({a, b}), Term::identity(h), "AB-identity"}},
          {product({b, a}), Term::identity(h), "target"}, {},
          {proof::SideCondition::finite_dimensional(proof::SideConditionState::Satisfied,
                                                     "finite-endomorphism")}};
}

Challenge k12() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  return {"K12", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "normal"},
                   {product({a, a}), a, "idempotent"}},
          {Term::adjoint(a), a, "target"}, {},
          {proof::SideCondition::hilbert_space(proof::SideConditionState::Satisfied,
                                                "Hilbert-space")}};
}

Challenge k13() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto value = Term::add(a, b);
  return {"K13", {{product({Term::adjoint(a), a}), product({a, Term::adjoint(a)}), "A-normal"},
                   {product({Term::adjoint(b), b}), product({b, Term::adjoint(b)}), "B-normal"},
                   {product({a, b}), product({b, a}), "AB-commutes"}},
          {product({Term::adjoint(value), value}), product({value, Term::adjoint(value)}),
           "target"}, {},
          {proof::SideCondition::hilbert_space(proof::SideConditionState::Satisfied,
                                                "Hilbert-space")}};
}

Challenge k14() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto d = Term::symbol("D", op);
  const auto e = Term::symbol("E", op);
  const auto f = Term::symbol("F", op);
  const auto total = sum({b, c, d, e, f});
  Challenge result{"K14", {}, {product({a, Term::inverse(total)}),
                                product({Term::inverse(total), a}), "target"},
                  {proof::Fact::invertible_fact(total, "sum-invertible")}};
  for (const auto& value : {b, c, d, e, f})
    result.premises.push_back({product({a, value}), product({value, a}), "component-commutes"});
  return result;
}

Challenge k15() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  return {"K15", {}, {Term::adjoint(a), a, "target"}};
}

Challenge k16() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto n = Term::symbol("N", op);
  return {"K16", {{product({Term::adjoint(n), n}), product({n, Term::adjoint(n)}), "normal"},
                   {product({n, n}), Term::zero(op), "nilpotent"}},
          {n, Term::zero(op), "target"}, {},
          {proof::SideCondition::hilbert_space(proof::SideConditionState::Incompatible,
                                                "incompatible-regime")}};
}

Challenge k17() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto p = Term::symbol("P", op);
  Challenge result{"K17", {}, {power(p, h, 2), Term::zero(op), "target"}, {}, {}, true,
                  {{"H", 2}}, {}, 100};
  result.policy.family = model::MatrixFamily::Projection;
  return result;
}

Challenge k18() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  Challenge result{"K18", {{product({a, b}), Term::zero(op), "AB-zero"}},
                  {product({b, a}), Term::zero(op), "target"}, {}, {}, true,
                  {{"H", 3}}, {}, 10000};
  result.policy.family = model::MatrixFamily::SparseBoundedEntries;
  result.policy.max_nonzero_entries = 1;
  result.policy.max_candidates_per_symbol = 64;
  return result;
}

std::vector<Challenge> suite() {
  return {k01(), k02(), k03(), k04(), k05(), k06(), k07(), k08(), k09(),
          k10(), k11(), k12(), k13(), k14(), k15(), k16(), k17(), k18()};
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
  context.regime_id = "external-v4a-hardening";
  for (const auto& condition : challenge.side_conditions) context.add_side_condition(condition);
  for (const auto& premise : challenge.premises) context.add_equality(premise);
  for (const auto& fact : challenge.facts) {
    if (fact.kind == proof::FactKind::Equality) context.add_equality(fact.equality);
    else context.add_invertible(fact.term, fact.label);
  }
  if (context.id.empty()) context.refresh_id();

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
