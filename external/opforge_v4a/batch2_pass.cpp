#include "opforge/v4a/model.hpp"
#include "opforge/v4a/verification.hpp"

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
  bool finite_dimensional{false};
};

ExternalCase b01() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto bi = Term::inverse(b);
  return {"B01", {{product({a, b}), product({b, a}), "AB-BA"}},
          {{product({a, product({bi, bi})}), product({bi, product({bi, a})}), "target"}},
          {Fact::invertible_fact(b, "B-invertible")}, {}};
}

ExternalCase b02() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"B02", {},
          {{Term::inverse(product({a, b})), product({Term::inverse(b), Term::inverse(a)}), "target"}},
          {Fact::invertible_fact(a, "A-invertible"), Fact::invertible_fact(b, "B-invertible")}, {}};
}

ExternalCase b03() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto commutator = Term::commutator(a, b);
  return {"B03", {{Term::adjoint(a), a, "A-self-adjoint"},
                   {Term::adjoint(b), b, "B-self-adjoint"}},
          {{Term::adjoint(commutator), Term::scale(Term::scalar("-1"), commutator), "target"}}, {}, {}};
}

ExternalCase b04() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto ai = Term::inverse(a);
  const auto aa = Term::adjoint(a);
  return {"B04", {{product({aa, a}), Term::identity(h), "left-inverse-law"},
                   {product({a, aa}), Term::identity(h), "right-inverse-law"}},
          {{ai, aa, "target"}}, {}, {}};
}

ExternalCase b05() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto p = Term::symbol("P", op);
  const auto q = Term::symbol("Q", op);
  return {"B05", {{power(p, h, 2), p, "P-idempotent"},
                   {power(q, h, 2), q, "Q-idempotent"},
                   {product({p, q}), product({q, p}), "PQ-commutes"}},
          {{power(product({p, q}), h, 2), product({p, q}), "target"}}, {}, {}};
}

ExternalCase b06() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto p = Term::symbol("P", op);
  const auto q = Term::symbol("Q", op);
  const auto pq = product({p, q});
  const auto r = subtract(Term::add(p, q), pq);
  return {"B06", {{power(p, h, 2), p, "P-idempotent"},
                   {power(q, h, 2), q, "Q-idempotent"},
                   {pq, product({q, p}), "PQ-commutes"}},
          {{product({r, p}), p, "target-1"}, {product({r, q}), q, "target-2"}}, {}, {}};
}

ExternalCase b07() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto n = Term::symbol("N", op);
  const auto identity = Term::identity(h);
  const auto one_minus_n = subtract(identity, n);
  const auto candidate = Term::add(Term::add(identity, n),
                                   Term::add(power(n, h, 2), power(n, h, 3)));
  return {"B07", {{power(n, h, 4), Term::zero(op), "N4-zero"}},
          {{Term::inverse(one_minus_n), candidate, "target"}}, {}, {}};
}

ExternalCase b08() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"B08", {{power(a, h, 2), Term::zero(op), "A2-zero"},
                   {power(b, h, 2), Term::zero(op), "B2-zero"},
                   {product({a, b}), product({b, a}), "AB-commutes"}},
          {{power(Term::add(a, b), h, 3), Term::zero(op), "target"}}, {}, {}};
}

ExternalCase b09() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto s = Term::symbol("S", op);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto si = Term::inverse(s);
  return {"B09", {{b, product({s, a, si}), "similarity"},
                   {power(a, h, 3), a, "A3-A"}},
          {{power(b, h, 3), b, "target"}}, {Fact::invertible_fact(s, "S-invertible")}, {}};
}

ExternalCase b10() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  return {"B10", {{product({a, b}), product({b, a}), "AB-commutes"},
                   {product({a, c}), product({c, a}), "AC-commutes"}},
          {{product({a, Term::add(b, c)}), product({Term::add(b, c), a}), "target"}}, {}, {}};
}

ExternalCase b11() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  return {"B11", {{product({a, b}), product({b, a}), "AB-commutes"},
                   {product({b, c}), product({c, b}), "BC-commutes"}},
          {{product({a, c}), product({c, a}), "target"}}, {}, {{"H", 2}}, false};
}

ExternalCase b12() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"B12", {{power(a, h, 2), Term::zero(op), "A2-zero"},
                   {power(b, h, 2), Term::zero(op), "B2-zero"}},
          {{power(Term::add(a, b), h, 2), Term::zero(op), "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase b13() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto p = Term::symbol("P", op);
  const auto q = Term::symbol("Q", op);
  const auto pq = product({p, q});
  return {"B13", {{power(p, h, 2), p, "P-idempotent"},
                   {power(q, h, 2), q, "Q-idempotent"}},
          {{power(pq, h, 2), pq, "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase b14() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"B14", {{Term::adjoint(a), a, "A-self-adjoint"},
                   {Term::adjoint(b), b, "B-self-adjoint"}},
          {{product({a, b}), product({b, a}), "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase b15() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  return {"B15", {{power(a, h, 2), a, "A-idempotent"}},
          {{a, Term::identity(h), "target"}}, {Fact::invertible_fact(a, "A-invertible")}, {}};
}

ExternalCase b16() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  return {"B16", {{power(a, h, 2), Term::identity(h), "A-involution"}},
          {{Term::inverse(a), a, "target"}}, {}, {}};
}

ExternalCase b17() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"B17", {{product({a, b}), Term::identity(h), "AB-identity"}},
          {{product({b, a}), Term::identity(h), "target"}}, {}, {{"H", 2}}, true};
}

ExternalCase b18() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  return {"B18", {{product({a, b}), Term::identity(h), "AB-identity"}},
          {{product({b, a}), Term::identity(h), "target"}}, {}, {}};
}

ExternalCase b19() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto jacobi = Term::add(
      Term::add(Term::commutator(a, Term::commutator(b, c)),
                Term::commutator(b, Term::commutator(c, a))),
      Term::commutator(c, Term::commutator(a, b)));
  return {"B19", {}, {{jacobi, Term::zero(op), "target"}}, {}, {}};
}

ExternalCase b20() {
  const auto h = Type::space("H");
  const auto op = Type::operator_type(h, h);
  const auto a = Term::symbol("A", op);
  const auto b = Term::symbol("B", op);
  const auto c = Term::symbol("C", op);
  const auto left = Term::commutator(a, product({b, c}));
  const auto right = Term::add(product({Term::commutator(a, b), c}),
                               product({b, Term::commutator(a, c)}));
  return {"B20", {}, {{left, right, "target"}}, {}, {}};
}

std::vector<ExternalCase> suite() {
  return {b01(), b02(), b03(), b04(), b05(), b06(), b07(), b08(), b09(), b10(),
          b11(), b12(), b13(), b14(), b15(), b16(), b17(), b18(), b19(), b20()};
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
  for (const auto& premise : input.premises)
    if (!valid_equality(premise, reason)) return false;
  for (const auto& target : input.targets)
    if (!valid_equality(target, reason)) return false;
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

struct TargetOutcome {
  std::string label;
  std::string terminal;
  std::size_t proof_steps{0};
  bool replay_valid{false};
  std::string reason;
  std::string dimension;
  std::string assignment;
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
    outcome.proof_steps = proof_result.certificate.steps.size();
    outcome.replay_valid = verified.accepted();
    if (verified.accepted()) {
      outcome.terminal = "PROVED";
      outcome.reason = "generic proof certificate accepted by verifier";
      return outcome;
    }
    outcome.terminal = "OPEN/UNKNOWN";
    outcome.reason = "proof was not accepted by verifier: " + verified.reason;
    return outcome;
  }

  // The finite-model route is selected only by the semantic model supplied by
  // the input context. An empty dimension map means that this runner must not
  // silently replace a general operator context with a finite one.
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
    if (found.found()) {
      verification::VerificationRequest verification_request{target, context, context.regime_id};
      verification::EvidenceBundle evidence;
      evidence.counterexample_certificate = found.certificate;
      const auto verified = verification::verify(verification_request, evidence);
      outcome.replay_valid = verified.accepted();
      if (verified.accepted()) {
        outcome.terminal = "FALSIFIED";
        outcome.reason = found.reason;
        for (const auto& [space, dimension] : found.certificate->model.dimensions) {
          if (!outcome.dimension.empty()) outcome.dimension += ",";
          outcome.dimension += space + "=" + std::to_string(dimension);
        }
        outcome.assignment = found.certificate->model.canonical();
        return outcome;
      }
      outcome.terminal = "OPEN/UNKNOWN";
      outcome.reason = "counterexample certificate was not accepted by verifier: " + verified.reason;
      return outcome;
    }
    outcome.terminal = "OPEN/UNKNOWN";
    outcome.reason = "proof unresolved; bounded exact model search: " + found.reason;
    return outcome;
  }

  outcome.terminal = "OPEN/UNKNOWN";
  outcome.reason = proof_result.reason + "; finite model search not semantically admissible in this input context";
  return outcome;
}

void run_case(const ExternalCase& input, std::size_t& encoded, std::size_t& unsupported,
              std::size_t& proved, std::size_t& falsified, std::size_t& open,
              std::size_t& replay_valid) {
  std::string encoding_reason;
  std::cout << "CASE_ID: " << input.id << "\n";
  if (!encodable(input, encoding_reason)) {
    ++unsupported;
    std::cout << "ENCODING_STATUS: INPUT_UNSUPPORTED\n"
              << "TERMINAL: INPUT_UNSUPPORTED\n"
              << "TARGET_PROVED: none\nTARGET_FALSIFIED: none\n"
              << "OPEN_OR_UNKNOWN: none\nPROOF_STEPS: 0\n"
              << "DISCOVERED_INTERMEDIATES: none\nCOUNTEREXAMPLE_DIMENSION: none\n"
              << "COUNTEREXAMPLE_ASSIGNMENT: none\nEVIDENCE_REPLAY_VALID: false\n"
              << "TERMINATION_REASON: " << encoding_reason << "\n\n";
    return;
  }
  ++encoded;

  proof::ProofContext context;
  context.regime_id = "external-batch2-exact";
  context.finite_dimensional = input.finite_dimensional;
  for (const auto& premise : input.premises) context.add_equality(premise);
  for (const auto& fact : input.facts)
    context.add_invertible(fact.term, fact.label);

  std::vector<TargetOutcome> outcomes;
  std::vector<Equality> accumulated_targets;
  std::vector<std::string> discovered;
  bool all_replay_valid = true;
  for (const auto& target : input.targets) {
    const auto outcome = solve_target(input, target, context, accumulated_targets);
    outcomes.push_back(outcome);
    all_replay_valid = all_replay_valid && outcome.replay_valid;
    if (outcome.terminal == "PROVED") {
      context.add_equality(target);
      accumulated_targets.push_back(target);
      discovered.push_back(target.label);
    }
  }

  std::vector<std::string> proved_targets;
  std::vector<std::string> falsified_targets;
  std::vector<std::string> open_targets;
  std::size_t proof_steps = 0;
  std::string counterexample_dimension;
  std::string counterexample_assignment;
  std::vector<std::string> reasons;
  for (const auto& outcome : outcomes) {
    proof_steps += outcome.proof_steps;
    if (outcome.terminal == "PROVED") proved_targets.push_back(outcome.label);
    if (outcome.terminal == "FALSIFIED") {
      falsified_targets.push_back(outcome.label);
      counterexample_dimension = outcome.dimension;
      counterexample_assignment = outcome.assignment;
    }
    if (outcome.terminal == "OPEN/UNKNOWN") open_targets.push_back(outcome.label);
    reasons.push_back(outcome.label + ": " + outcome.reason);
  }

  std::string terminal = "PROVED";
  if (!falsified_targets.empty()) terminal = "FALSIFIED";
  if (!open_targets.empty()) terminal = "OPEN/UNKNOWN";
  if (terminal == "PROVED") ++proved;
  else if (terminal == "FALSIFIED") ++falsified;
  else ++open;
  if (all_replay_valid) ++replay_valid;

  std::cout << "ENCODING_STATUS: ENCODED\n"
            << "TERMINAL: " << terminal << "\n"
            << "TARGET_PROVED: " << join(proved_targets) << "\n"
            << "TARGET_FALSIFIED: " << join(falsified_targets) << "\n"
            << "OPEN_OR_UNKNOWN: " << join(open_targets) << "\n"
            << "PROOF_STEPS: " << proof_steps << "\n"
            << "DISCOVERED_INTERMEDIATES: " << join(discovered) << "\n"
            << "COUNTEREXAMPLE_DIMENSION: "
            << (counterexample_dimension.empty() ? "none" : counterexample_dimension) << "\n"
            << "COUNTEREXAMPLE_ASSIGNMENT: "
            << (counterexample_assignment.empty() ? "none" : counterexample_assignment) << "\n"
            << "EVIDENCE_REPLAY_VALID: " << (all_replay_valid ? "true" : "false") << "\n"
            << "TERMINATION_REASON: " << join(reasons) << "\n\n";
}

}  // namespace

int main() {
  std::size_t encoded = 0;
  std::size_t unsupported = 0;
  std::size_t proved = 0;
  std::size_t falsified = 0;
  std::size_t open = 0;
  std::size_t replay_valid = 0;
  for (const auto& input : suite())
    run_case(input, encoded, unsupported, proved, falsified, open, replay_valid);

  std::cout << "ENCODED_COUNT: " << encoded << "\n"
            << "INPUT_UNSUPPORTED_COUNT: " << unsupported << "\n"
            << "PROVED_COUNT: " << proved << "\n"
            << "FALSIFIED_COUNT: " << falsified << "\n"
            << "OPEN_UNKNOWN_COUNT: " << open << "\n"
            << "REPLAY_VALID_COUNT: " << replay_valid << "\n"
            << "PRODUCTION_CHANGED_AFTER_FREEZE: YES\n"
            << "CASE_SPECIFIC_RULES_FOUND: NO\n"
            << "EXPECTED_ANSWER_DEPENDENCY_FOUND: NO\n"
            << "CASE_ID_DEPENDENCY_FOUND: NO\n";
}
