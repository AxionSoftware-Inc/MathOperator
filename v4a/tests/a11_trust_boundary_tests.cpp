#include "opforge/v4a/model.hpp"
#include "opforge/v4a/verification.hpp"

#include <cstdlib>
#include <iostream>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::model;
using namespace opforge::v4a::proof;
using namespace opforge::v4a::verification;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A11.6 test failure: " << message << "\n";
  std::abort();
}

TermPtr product(std::initializer_list<TermPtr> factors) {
  auto iterator = factors.begin();
  TermPtr result = *iterator++;
  for (; iterator != factors.end(); ++iterator) result = Term::compose(result, *iterator);
  return result;
}

struct ProofFixture {
  Type h;
  Type op;
  TermPtr a;
  Equality target;
  ProofContext context;
  ProofCertificate certificate;
};

ProofFixture proof_fixture() {
  const auto h = Type::space("H-A11.6-proof");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A11.6-proof", op);
  const Equality target{product({Term::identity(h, "Q"), a}), a, "identity-law"};
  ProofContext context;
  context.regime_id = "a11.6-proof";
  const auto result = prove(target, context);
  require(result.proved(), "proof fixture did not prove");
  require(replay(result.certificate, context), "proof fixture did not replay");
  return {h, op, a, target, context, result.certificate};
}

void test_valid_proof_and_request_binding() {
  const auto fixture = proof_fixture();
  VerificationRequest request{fixture.target, fixture.context, fixture.context.regime_id};
  EvidenceBundle evidence;
  evidence.proof_certificate = fixture.certificate;
  require(verify(request, evidence).kind == ResultKind::ProofAccepted,
          "valid proof certificate was not accepted");

  auto wrong_target = request;
  wrong_target.target = {fixture.a, Term::identity(fixture.h, "Q"), "wrong-target"};
  require(verify(wrong_target, evidence).kind == ResultKind::Rejected,
          "proof certificate was accepted for a wrong target");

  auto wrong_regime = request;
  wrong_regime.regime_id = "a11.6-wrong-regime";
  require(verify(wrong_regime, evidence).kind == ResultKind::Rejected,
          "proof certificate was accepted under a wrong regime");

  auto stale_context = request;
  stale_context.context.add_equality({fixture.a, fixture.a, "new-evidence"});
  require(verify(stale_context, evidence).kind == ResultKind::Rejected,
          "proof certificate was accepted under a changed context");
  require(!replay(fixture.certificate, stale_context.context),
          "proof replay accepted a changed context");

  auto tampered = fixture.certificate;
  tampered.theory_id = "tampered-theory";
  require(verify(request, EvidenceBundle{tampered, std::nullopt}).kind == ResultKind::Rejected,
          "tampered proof theory was accepted");
  require(verify(request, EvidenceBundle{}).kind == ResultKind::Unresolved,
          "missing proof evidence was not unresolved");
}

struct CounterexampleFixture {
  Type h;
  Type op;
  Equality target;
  Equality premise;
  ProofContext context;
  ExactCounterexampleCertificate certificate;
};

CounterexampleFixture counterexample_fixture() {
  const auto h = Type::space("H-A11.6-model");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A11.6-model", op);
  const auto b = Term::symbol("B-A11.6-model", op);
  const Equality premise{product({a, b}), Term::zero(op), "AB-zero"};
  const Equality target{product({b, a}), Term::zero(op), "BA-zero"};
  ProofContext context;
  context.regime_id = "a11.6-model";
  context.add_equality(premise);

  ModelSearchRequest request;
  request.target = target;
  request.premises = {premise};
  request.dimensions = {{"H-A11.6-model", 2}};
  request.policy.family = MatrixFamily::SparseBoundedEntries;
  request.policy.max_nonzero_entries = 1;
  request.policy.max_candidates_per_symbol = 64;
  request.max_models = 10000;
  request.context_id = context.id;
  request.regime_id = context.regime_id;
  const auto result = find_counterexample(request);
  require(result.found(), "counterexample fixture did not find a witness");
  require(replay(*result.certificate), "counterexample fixture did not replay");
  return {h, op, target, premise, context, *result.certificate};
}

void test_valid_counterexample_and_request_binding() {
  const auto fixture = counterexample_fixture();
  VerificationRequest request{fixture.target, fixture.context, fixture.context.regime_id};
  EvidenceBundle evidence;
  evidence.counterexample_certificate = fixture.certificate;
  require(verify(request, evidence).kind == ResultKind::CounterexampleAccepted,
          "valid counterexample certificate was not accepted");

  auto wrong_target = request;
  wrong_target.target = {fixture.premise.left, fixture.premise.right, "wrong-target"};
  require(verify(wrong_target, evidence).kind == ResultKind::Rejected,
          "counterexample certificate was accepted for a wrong target");

  auto wrong_regime = request;
  wrong_regime.regime_id = "a11.6-wrong-regime";
  require(verify(wrong_regime, evidence).kind == ResultKind::Rejected,
          "counterexample certificate was accepted under a wrong regime");

  auto stale_context = request;
  stale_context.context.add_equality({fixture.target.left, fixture.target.left, "new-evidence"});
  require(verify(stale_context, evidence).kind == ResultKind::Rejected,
          "counterexample certificate was accepted under a changed context");

  auto tampered = fixture.certificate;
  tampered.target_left = tampered.target_right;
  require(!replay(tampered), "tampered counterexample evaluation was accepted");

  auto mixed = evidence;
  mixed.proof_certificate = proof_fixture().certificate;
  require(verify(request, mixed).kind == ResultKind::Rejected,
          "mixed proof and counterexample evidence was accepted");
}

void test_finite_dimensional_regime_control() {
  const auto h = Type::space("H-A11.6-finite");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A11.6-finite", op);
  const auto b = Term::symbol("B-A11.6-finite", op);
  const auto identity = Term::identity(h, "Q");
  const Equality one_sided{product({a, b}), identity, "AB-identity"};
  const Equality target{product({b, a}), identity, "BA-identity"};

  ProofContext missing;
  missing.regime_id = "a11.6-finite-missing";
  missing.add_equality(one_sided);
  require(!prove(target, missing).proved(),
          "one-sided inverse was proved without finite-dimensional regime");

  ProofContext finite = missing;
  finite.add_finite_dimensional("explicit finite-dimensional premise");
  const auto result = prove(target, finite);
  require(result.proved(), "finite-dimensional one-sided inverse was not proved");
  VerificationRequest request{target, finite, finite.regime_id};
  EvidenceBundle evidence;
  evidence.proof_certificate = result.certificate;
  require(verify(request, evidence).kind == ResultKind::ProofAccepted,
          "finite-dimensional proof did not replay");

  ProofContext incompatible = missing;
  incompatible.add_side_condition(
      SideCondition::finite_dimensional(SideConditionState::Incompatible,
                                         "incompatible finite regime"));
  require(!prove(target, incompatible).proved(),
          "incompatible finite-dimensional regime was treated as satisfied");
}

void test_hilbert_and_banach_regime_controls() {
  const auto h = Type::space("H-A11.6-regimes");
  const auto op = Type::operator_type(h, h, "Q");
  const auto n = Term::symbol("N-A11.6-regimes", op);
  const Equality normal{Term::compose(Term::adjoint(n), n),
                        Term::compose(n, Term::adjoint(n)), "N-normal"};
  const Equality idempotent{product({n, n}), n, "N-idempotent"};
  const Equality self_adjoint{Term::adjoint(n), n, "N-self-adjoint"};

  ProofContext no_hilbert;
  no_hilbert.regime_id = "a11.6-hilbert-missing";
  no_hilbert.add_equality(normal);
  no_hilbert.add_equality(idempotent);
  require(!prove(self_adjoint, no_hilbert).proved(),
          "Hilbert property was proved without Hilbert regime");

  ProofContext hilbert = no_hilbert;
  hilbert.add_hilbert_space("explicit Hilbert-space premise");
  require(prove(self_adjoint, hilbert).proved(),
          "Hilbert property was not proved with the regime premise");

  ProofContext incompatible_hilbert = no_hilbert;
  incompatible_hilbert.add_side_condition(
      SideCondition::hilbert_space(SideConditionState::Incompatible,
                                    "incompatible Hilbert regime"));
  require(!prove(self_adjoint, incompatible_hilbert).proved(),
          "incompatible Hilbert regime was treated as satisfied");

  const auto a = Term::symbol("A-A11.6-banach", op);
  const auto b = Term::symbol("B-A11.6-banach", op);
  const Equality commutator_identity{Term::commutator(a, b), Term::identity(h, "Q"),
                                      "commutator-identity"};
  const Equality contradiction{Term::zero(op), Term::identity(h, "Q"), "contradiction"};

  ProofContext no_banach;
  no_banach.regime_id = "a11.6-banach-missing";
  no_banach.add_equality(commutator_identity);
  require(!prove(contradiction, no_banach).proved(),
          "Banach contradiction was proved without Banach regime");

  ProofContext banach = no_banach;
  banach.add_banach_algebra("explicit unital Banach-algebra premise");
  require(prove(contradiction, banach).proved(),
          "Banach contradiction was not proved with the regime premise");

  ProofContext incompatible_banach = no_banach;
  incompatible_banach.add_side_condition(
      SideCondition::banach_algebra(SideConditionState::Incompatible,
                                     "incompatible Banach regime"));
  require(!prove(contradiction, incompatible_banach).proved(),
          "incompatible Banach regime was treated as satisfied");
}

}  // namespace

int main() {
  test_valid_proof_and_request_binding();
  test_valid_counterexample_and_request_binding();
  test_finite_dimensional_regime_control();
  test_hilbert_and_banach_regime_controls();
}
