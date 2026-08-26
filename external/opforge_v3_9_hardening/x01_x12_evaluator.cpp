#include "opforge/v3_9/model.hpp"
#include "opforge/v3_9/verification.hpp"
#include "evaluator_support.hpp"

#include <iostream>
#include <map>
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
using model::ModelSearchRequest;
using proof::Equality;
using proof::Fact;

TermPtr product(std::initializer_list<TermPtr> factors) {
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(result, *iterator);
  return result;
}

TermPtr power(const TermPtr& value, const Type& space, int exponent) {
  if (exponent == 0) return Term::identity(space);
  TermPtr result = value;
  for (int index = 1; index < exponent; ++index) result = Term::compose(result, value);
  return result;
}

TermPtr subtract(const TermPtr& left, const TermPtr& right) {
  return Term::add(left, Term::scale(Term::scalar("-1"), right));
}

struct ExternalCase {
  std::string id;
  std::vector<Equality> premises;
  std::vector<Equality> targets;
  std::vector<Fact> facts;
  std::map<std::string, std::size_t> dimensions;
  bool model_route{false};
};

ExternalCase x01() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto c = Term::symbol("C", type);
  return {"X01",
          {{product({a, b}), product({b, a}), "AB-BA"},
           {product({a, c}), product({c, a}), "AC-CA"}},
          {{product({a, product({b, c})}), product({product({b, c}), a}), "target"}},
          {}, {}, false};
}

ExternalCase x02() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto b_inverse = Term::inverse(b);
  return {"X02", {{product({a, b}), product({b, a}), "AB-BA"}},
          {{product({a, b_inverse}), product({b_inverse, a}), "target"}},
          {Fact::invertible_fact(b, "B-invertible")}, {}, false};
}

ExternalCase x03() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto ab = product({a, b});
  return {"X03", {{Term::adjoint(a), a, "A-self-adjoint"},
                   {Term::adjoint(b), b, "B-self-adjoint"},
                   {product({a, b}), product({b, a}), "AB-BA"}},
          {{Term::adjoint(ab), ab, "target"}}, {}, {}, false};
}

ExternalCase x04() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  return {"X04", {},
          {{Term::adjoint(Term::inverse(a)), Term::inverse(Term::adjoint(a)), "target"}},
          {Fact::invertible_fact(a, "A-invertible")}, {}, false};
}

ExternalCase x05() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto p = Term::symbol("P", type);
  const auto q = Term::symbol("Q", type);
  const auto pq = product({p, q});
  const auto r = subtract(Term::add(p, q), pq);
  return {"X05", {{power(p, h, 2), p, "P2-P"},
                   {power(q, h, 2), q, "Q2-Q"},
                   {pq, product({q, p}), "PQ-QP"}},
          {{power(r, h, 2), r, "target"}}, {}, {}, false};
}

ExternalCase x06() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto c = Term::symbol("C", type);
  const auto b_squared = power(b, h, 2);
  return {"X06", {{subtract(product({a, b}), product({b, a})), c, "AB-BA-C"},
                   {product({a, c}), product({c, a}), "AC-CA"}},
          {{subtract(product({a, b_squared}), product({b_squared, a})),
            Term::add(product({c, b}), product({b, c})), "target"}},
          {}, {}, false};
}

ExternalCase x07() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto n = Term::symbol("N", type);
  const auto identity = Term::identity(h);
  const auto one_minus_n = subtract(identity, n);
  const auto candidate = Term::add(Term::add(identity, n), power(n, h, 2));
  return {"X07", {{power(n, h, 3), Term::zero(type), "N3-zero"}},
          {{Term::inverse(one_minus_n), candidate, "target"}}, {}, {}, false};
}

ExternalCase x08() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto s = Term::symbol("S", type);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto s_inverse = Term::inverse(s);
  return {"X08", {{b, product({s, a, s_inverse}), "similarity"},
                   {power(a, h, 2), Term::zero(type), "A2-zero"}},
          {{power(b, h, 2), Term::zero(type), "target"}},
          {Fact::invertible_fact(s, "S-invertible")}, {}, false};
}

ExternalCase x09() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  return {"X09", {{power(a, h, 2), Term::identity(h), "A2-I"}},
          {{a, Term::identity(h), "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase x10() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  return {"X10", {{product({a, b}), Term::zero(type), "AB-zero"}},
          {{product({b, a}), Term::zero(type), "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase x11() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto ab = product({a, b});
  return {"X11", {{Term::adjoint(a), a, "A-self-adjoint"},
                   {Term::adjoint(b), b, "B-self-adjoint"}},
          {{Term::adjoint(ab), ab, "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase x12() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto a_inverse = Term::inverse(a);
  const auto b_inverse = Term::inverse(b);
  return {"X12", {{product({a, b}), product({b, a}), "AB-BA"}},
          {{product({a_inverse, b_inverse}), product({b_inverse, a_inverse}), "target-1"},
           {Term::inverse(product({a, b})), product({a_inverse, b_inverse}), "target-2"}},
          {Fact::invertible_fact(a, "A-invertible"), Fact::invertible_fact(b, "B-invertible")},
          {}, false};
}

std::vector<ExternalCase> suite() {
  return {x01(), x02(), x03(), x04(), x05(), x06(),
          x07(), x08(), x09(), x10(), x11(), x12()};
}

bool run_proof_case(const ExternalCase& input, const std::map<std::string, std::string>& expected) {
  proof::ProofContext context;
  context.regime_id = "external-exact";
  for (const auto& premise : input.premises) context.add_equality(premise);
  for (const auto& fact : input.facts) {
    if (fact.kind == proof::FactKind::Invertible) context.add_invertible(fact.term, fact.label);
  }
  bool all_proved = true;
  bool all_replayed = true;
  for (const auto& target : input.targets) {
    const auto result = proof::prove(target, context);
    if (!result.proved()) {
      all_proved = false;
      std::cout << "CASE_ID: " << input.id << "\nENGINE_RESULT: OPEN\nREASON: "
                << result.reason << "\nEVIDENCE_REPLAY_VALID: false\n\n";
      break;
    }
    verification::VerificationRequest request{target, context, context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.proof_certificate = result.certificate;
    const auto verified = verification::verify(request, evidence);
    if (verified.kind != verification::ResultKind::ProofAccepted) {
      all_proved = false;
      all_replayed = false;
      std::cout << "CASE_ID: " << input.id << "\nENGINE_RESULT: REJECTED\nREASON: "
                << verified.reason << "\nEVIDENCE_REPLAY_VALID: false\n\n";
      break;
    }
    all_replayed = all_replayed && verified.accepted();
    context.add_equality(target);
  }
  const auto observed = all_proved && all_replayed ? "PROVED" : "OPEN_UNKNOWN";
  const auto replay_valid = all_proved && all_replayed;
  std::cout << "CASE_ID: " << input.id << "\nENGINE_RESULT: " << observed
            << "\nEVIDENCE_REPLAY_VALID: " << (replay_valid ? "true" : "false") << "\n\n";
  return opforge_v3_9_external::matches(expected, input.id, observed, replay_valid);
}

bool run_model_case(const ExternalCase& input, const std::map<std::string, std::string>& expected) {
  proof::ProofContext context;
  context.regime_id = "external-finite-2d";
  context.refresh_id();
  ModelSearchRequest request;
  request.target = input.targets.front();
  request.premises = input.premises;
  request.facts = input.facts;
  request.dimensions = input.dimensions;
  request.context_id = context.id;
  request.regime_id = context.regime_id;
  const auto found = model::find_counterexample(request);
  if (!found.found()) {
    std::cout << "CASE_ID: " << input.id << "\nENGINE_RESULT: OPEN_UNKNOWN\nREASON: "
              << found.reason << "\nEVIDENCE_REPLAY_VALID: false\n\n";
    return opforge_v3_9_external::matches(expected, input.id, "OPEN_UNKNOWN", false);
  }
  verification::VerificationRequest verification_request{input.targets.front(), context, context.regime_id};
  verification::EvidenceBundle evidence;
  evidence.counterexample_certificate = found.certificate;
  const auto verified = verification::verify(verification_request, evidence);
  const auto observed = verified.kind == verification::ResultKind::CounterexampleAccepted ? "FALSIFIED" : "OPEN_UNKNOWN";
  const auto replay_valid = verified.accepted();
  std::cout << "CASE_ID: " << input.id << "\nENGINE_RESULT: " << observed
            << "\nEVIDENCE_REPLAY_VALID: " << (replay_valid ? "true" : "false") << "\n\n";
  return opforge_v3_9_external::matches(expected, input.id, observed, replay_valid);
}

}  // namespace

int main() {
  const auto expected = opforge_v3_9_external::load_expected();
  bool passed = !expected.empty();
  for (const auto& input : suite()) {
    if (input.model_route)
      passed = run_model_case(input, expected) && passed;
    else
      passed = run_proof_case(input, expected) && passed;
  }
  return passed ? 0 : 1;
}
