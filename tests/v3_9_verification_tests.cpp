#include "opforge/v3_9/verification.hpp"

#include <cassert>

using namespace opforge::v3_9::algebra;
using namespace opforge::v3_9::proof;
using namespace opforge::v3_9::model;
using namespace opforge::v3_9::verification;

namespace {

TermPtr product(TermPtr left, TermPtr right) { return Term::compose(std::move(left), std::move(right)); }

void test_proof_evidence_is_bound_to_request() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  ProofContext context;
  context.regime_id = "exact-real";
  context.refresh_id();
  const Equality target{Term::compose(Term::identity(h), a), a, "identity"};
  const auto proof_result = prove(target, context);
  assert(proof_result.proved());

  VerificationRequest request{target, context, "exact-real"};
  EvidenceBundle evidence;
  evidence.proof_certificate = proof_result.certificate;
  const auto accepted = verify(request, evidence);
  assert(accepted.kind == ResultKind::ProofAccepted);
  assert(project_to_v3(accepted).kind == V3CompatibleKind::SymbolicVerification);

  auto tampered = *evidence.proof_certificate;
  tampered.target = {a, Term::identity(h), "tampered"};
  assert(verify(request, EvidenceBundle{tampered, std::nullopt}).kind == ResultKind::Rejected);
}

void test_exact_counterexample_evidence_and_context_firewall() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto zero = Term::zero(type);
  ProofContext context;
  context.regime_id = "finite-2d";
  context.refresh_id();
  const Equality target{product(b, a), zero, "target"};
  ModelSearchRequest search;
  search.target = target;
  search.premises = {{product(a, b), zero, "premise"}};
  search.dimensions = {{"H", 2}};
  search.context_id = context.id;
  search.regime_id = "finite-2d";
  const auto found = find_counterexample(search);
  assert(found.found());

  VerificationRequest request{target, context, "finite-2d"};
  EvidenceBundle evidence;
  evidence.counterexample_certificate = found.certificate;
  const auto accepted = verify(request, evidence);
  assert(accepted.kind == ResultKind::CounterexampleAccepted);
  assert(project_to_v3(accepted).kind == V3CompatibleKind::Falsified);

  auto wrong_context = request;
  wrong_context.regime_id = "different-regime";
  assert(verify(wrong_context, evidence).kind == ResultKind::Rejected);
  assert(verify(request, EvidenceBundle{}).kind == ResultKind::Unresolved);
}

void test_typed_invertibility_goal_and_witness_replay() {
  const auto h = Type::space("H");
  const auto type = Type::operator_type(h, h);
  const auto a = Term::symbol("A", type);
  const auto b = Term::symbol("B", type);
  const auto identity = Term::identity(h);
  const auto one_minus_ab = Term::add(identity, Term::scale(Term::scalar("-1"), product(a, b)));
  const auto one_minus_ba = Term::add(identity, Term::scale(Term::scalar("-1"), product(b, a)));

  ProofContext context;
  context.regime_id = "goal-test";
  context.add_invertible(one_minus_ab, "I-AB-invertible");
  const auto goal = Goal::invertible_goal(one_minus_ba, "I-BA-invertible");
  const auto result = prove_goal(goal, context);
  assert(result.proved());
  assert(replay(result.certificate, context));

  VerificationRequest request{Equality{}, context, "goal-test"};
  request.goal = goal;
  EvidenceBundle evidence;
  evidence.goal_proof_certificate = result.certificate;
  const auto verified = verify(request, evidence);
  assert(verified.kind == ResultKind::ProofAccepted);
}

void test_infinite_counterexample_evidence_replay() {
  const auto h = Type::space("H");
  const auto field = std::string("C");
  const auto type = Type::operator_type(h, h, field);
  const auto a = Term::symbol("S", type);
  const auto identity = Term::identity(h, field);
  ModelSearchRequest search;
  search.target = {product(a, Term::adjoint(a)), identity, "coisometry"};
  search.premises = {{product(Term::adjoint(a), a), identity, "isometry"}};
  search.context_id = "infinite-test";
  search.regime_id = "hilbert-infinite";
  const auto found = find_infinite_counterexample(search);
  assert(found.found());
  ProofContext context;
  context.id = "infinite-test";
  context.regime_id = "hilbert-infinite";
  VerificationRequest request{search.target, context, "hilbert-infinite"};
  EvidenceBundle evidence;
  evidence.counterexample_certificate = found.certificate;
  assert(verify(request, evidence).kind == ResultKind::CounterexampleAccepted);
}

}  // namespace

int main() {
  test_proof_evidence_is_bound_to_request();
  test_exact_counterexample_evidence_and_context_firewall();
  test_typed_invertibility_goal_and_witness_replay();
  test_infinite_counterexample_evidence_replay();
}

