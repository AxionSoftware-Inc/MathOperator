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

TermPtr power(const TermPtr& value, const Type& space, int exponent) {
  if (exponent == 0) return Term::identity(space, "Q");
  TermPtr result = value;
  for (int index = 1; index < exponent; ++index) result = Term::compose(result, value);
  return result;
}

struct Challenge {
  std::string id;
  std::vector<Equality> premises;
  Equality target;
  std::vector<proof::Fact> facts;
  std::map<std::string, std::size_t> dimensions;
  model::ModelSearchPolicy policy;
  std::size_t max_models{10000};
};

Challenge make_projection_case(std::string id, const Equality& target) {
  Challenge result{std::move(id), {}, target, {}, {{"H", 2}}, {}, 100};
  result.policy.family = model::MatrixFamily::Projection;
  return result;
}

Challenge make_nilpotent_case(std::string id, const Equality& target) {
  Challenge result{std::move(id), {}, target, {}, {{"H", 3}}, {}, 100};
  result.policy.family = model::MatrixFamily::Nilpotent;
  result.policy.max_nonzero_entries = 2;
  return result;
}

Challenge make_weighted_shift_case(std::string id, const Equality& target) {
  Challenge result{std::move(id), {}, target, {}, {{"H", 3}}, {}, 100};
  result.policy.family = model::MatrixFamily::WeightedShift;
  result.policy.max_nonzero_entries = 2;
  return result;
}

std::vector<Challenge> suite() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto p = Term::symbol("P", op);
  const auto n = Term::symbol("N", op);
  const auto w = Term::symbol("W", op);
  const auto identity = Term::identity(h, "Q");

  auto projection_zero = make_projection_case(
      "B5-01", {power(p, h, 2), Term::zero(op), "target"});
  auto projection_idempotent = make_projection_case(
      "B5-02", {power(p, h, 2), p, "target"});
  auto nilpotent_square = make_nilpotent_case(
      "B5-03", {power(n, h, 2), Term::zero(op), "target"});
  auto nilpotent_cube = make_nilpotent_case(
      "B5-04", {power(n, h, 3), Term::zero(op), "target"});
  auto weighted_square = make_weighted_shift_case(
      "B5-05", {power(w, h, 2), Term::zero(op), "target"});

  Challenge sparse_one_sided{"B5-06",
                             {{product({a, b}), Term::zero(op), "premise"}},
                             {product({b, a}), Term::zero(op), "target"}, {},
                             {{"H", 3}}, {}, 10000};
  sparse_one_sided.policy.family = model::MatrixFamily::SparseBoundedEntries;
  sparse_one_sided.policy.max_nonzero_entries = 1;
  sparse_one_sided.policy.max_candidates_per_symbol = 64;

  Challenge dense_idempotence{"B5-07", {},
                              {power(a, h, 2), a, "target"}, {}, {{"H", 2}}, {}, 10000};

  Challenge bound_limited{"B5-08", {},
                          {product({a, b}), product({b, a}), "target"}, {},
                          {{"H", 2}}, {}, 1};

  Challenge inverse_law{"B5-09", {},
                        {product({Term::inverse(a), a}), identity, "target"},
                        {proof::Fact::invertible_fact(a, "A-invertible")},
                        {{"H", 2}}, {}, 10000};

  auto square_zero_nonzero = make_nilpotent_case(
      "B5-10", {n, Term::zero(op), "target"});
  square_zero_nonzero.premises = {{power(n, h, 2), Term::zero(op), "premise"}};

  auto projection_identity = make_projection_case(
      "B5-11", {p, identity, "target"});
  auto weighted_cube = make_weighted_shift_case(
      "B5-12", {power(w, h, 3), Term::zero(op), "target"});
  return {std::move(projection_zero), std::move(projection_idempotent),
          std::move(nilpotent_square), std::move(nilpotent_cube),
          std::move(weighted_square), std::move(sparse_one_sided),
          std::move(dense_idempotence), std::move(bound_limited),
          std::move(inverse_law), std::move(square_zero_nonzero),
          std::move(projection_identity), std::move(weighted_cube)};
}

void run(const Challenge& challenge) {
  proof::ProofContext context;
  context.regime_id = "external-batch5-fresh";
  for (const auto& premise : challenge.premises) context.add_equality(premise);
  for (const auto& fact : challenge.facts) context.add_invertible(fact.term, fact.label);
  if (context.id.empty()) context.refresh_id();

  const auto proof_result = proof::prove(challenge.target, context);
  if (proof_result.proved()) {
    verification::VerificationRequest request{challenge.target, context, context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.proof_certificate = proof_result.certificate;
    const auto verified = verification::verify(request, evidence);
    std::cout << "CASE_ID: " << challenge.id << "\n"
              << "ENGINE_RESULT: " << (verified.accepted() ? "PROVED" : "OPEN_UNKNOWN") << "\n"
              << "EVIDENCE_REPLAY_VALID: " << (verified.accepted() ? "true" : "false") << "\n"
              << "SEARCH_COVERAGE: not-run\n"
              << "DETAIL: " << (verified.accepted() ? proof_result.reason : verified.reason) << "\n\n";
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
  if (searched.found()) {
    verification::VerificationRequest verification_request{challenge.target, context,
                                                            context.regime_id};
    verification::EvidenceBundle evidence;
    evidence.counterexample_certificate = searched.certificate;
    const auto verified = verification::verify(verification_request, evidence);
    std::cout << "CASE_ID: " << challenge.id << "\n"
              << "ENGINE_RESULT: " << (verified.accepted() ? "FALSIFIED" : "OPEN_UNKNOWN") << "\n"
              << "EVIDENCE_REPLAY_VALID: " << (verified.accepted() ? "true" : "false") << "\n"
              << "SEARCH_COVERAGE: " << model::to_string(searched.coverage) << "\n"
              << "MODELS_CHECKED: " << searched.models_checked << "\n"
              << "DETAIL: " << (verified.accepted() ? searched.reason : verified.reason) << "\n\n";
    return;
  }
  std::cout << "CASE_ID: " << challenge.id << "\n"
            << "ENGINE_RESULT: OPEN_UNKNOWN\n"
            << "EVIDENCE_REPLAY_VALID: false\n"
            << "SEARCH_COVERAGE: " << model::to_string(searched.coverage) << "\n"
            << "MODELS_CHECKED: " << searched.models_checked << "\n"
            << "DETAIL: " << searched.reason << "\n\n";
}

}  // namespace

int main() {
  for (const auto& challenge : suite()) run(challenge);
}
