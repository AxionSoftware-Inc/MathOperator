#include "opforge/v3_9/verification.hpp"

#include <utility>

namespace opforge::v3_9::verification {
namespace {

VerificationResult base_result(const VerificationRequest& request) {
  auto context = request.context;
  if (context.id.empty()) context.refresh_id();
  const auto target = request.goal ? request.goal->canonical() : request.target.canonical();
  return {ResultKind::Unresolved, target, context.id,
          request.regime_id.empty() ? context.regime_id : request.regime_id, {}};
}

}  // namespace

VerificationResult verify_proof(const VerificationRequest& request,
                                const proof::ProofCertificate& certificate) {
  auto result = base_result(request);
  auto context = request.context;
  if (context.id.empty()) context.refresh_id();
  const auto expected_regime = request.regime_id.empty() ? context.regime_id : request.regime_id;
  if (certificate.target.canonical() != request.target.canonical()) {
    result.kind = ResultKind::Rejected;
    result.reason = "proof certificate target does not match request";
    return result;
  }
  if (certificate.context_id != context.id || certificate.regime_id != expected_regime) {
    result.kind = ResultKind::Rejected;
    result.reason = "proof certificate context or regime does not match request";
    return result;
  }
  if (!proof::replay(certificate, context)) {
    result.kind = ResultKind::Rejected;
    result.reason = "proof certificate replay failed";
    return result;
  }
  result.kind = ResultKind::ProofAccepted;
  result.reason = "typed proof certificate replayed under the requested context and regime";
  return result;
}

VerificationResult verify_goal(const VerificationRequest& request,
                               const proof::GoalProofCertificate& certificate) {
  auto result = base_result(request);
  auto context = request.context;
  if (context.id.empty()) context.refresh_id();
  const auto expected_regime = request.regime_id.empty() ? context.regime_id : request.regime_id;
  const auto requested_goal = request.goal.value_or(proof::Goal::equality_goal(request.target));
  if (certificate.target.canonical() != requested_goal.canonical()) {
    result.kind = ResultKind::Rejected;
    result.reason = "goal proof certificate target does not match request";
    return result;
  }
  if (certificate.context_id != context.id || certificate.regime_id != expected_regime) {
    result.kind = ResultKind::Rejected;
    result.reason = "goal proof certificate context or regime does not match request";
    return result;
  }
  if (!proof::replay(certificate, context)) {
    result.kind = ResultKind::Rejected;
    result.reason = "goal proof certificate replay failed";
    return result;
  }
  result.kind = ResultKind::ProofAccepted;
  result.reason = "typed goal proof certificate replayed under the requested context and regime";
  return result;
}

VerificationResult verify_counterexample(
    const VerificationRequest& request,
    const model::ExactCounterexampleCertificate& certificate) {
  auto result = base_result(request);
  auto context = request.context;
  if (context.id.empty()) context.refresh_id();
  const auto expected_regime = request.regime_id.empty() ? context.regime_id : request.regime_id;
  if (certificate.target.canonical() != request.target.canonical()) {
    result.kind = ResultKind::Rejected;
    result.reason = "counterexample certificate target does not match request";
    return result;
  }
  if (certificate.context_id != context.id || certificate.regime_id != expected_regime) {
    result.kind = ResultKind::Rejected;
    result.reason = "counterexample certificate context or regime does not match request";
    return result;
  }
  std::string replay_reason;
  if (!model::replay(certificate, &replay_reason)) {
    result.kind = ResultKind::Rejected;
    result.reason = "counterexample certificate replay failed: " + replay_reason;
    return result;
  }
  result.kind = ResultKind::CounterexampleAccepted;
  result.reason = "exact counterexample certificate replayed under the requested context and regime";
  return result;
}

VerificationResult verify(const VerificationRequest& request, const EvidenceBundle& evidence) {
  if ((evidence.proof_certificate || evidence.goal_proof_certificate) &&
      evidence.counterexample_certificate) {
    auto result = base_result(request);
    result.kind = ResultKind::Rejected;
    result.reason = "proof and counterexample evidence cannot be accepted together";
    return result;
  }
  if (evidence.proof_certificate && evidence.goal_proof_certificate) {
    auto result = base_result(request);
    result.kind = ResultKind::Rejected;
    result.reason = "two proof evidence forms cannot be accepted together";
    return result;
  }
  if (evidence.goal_proof_certificate) return verify_goal(request, *evidence.goal_proof_certificate);
  if (evidence.proof_certificate) return verify_proof(request, *evidence.proof_certificate);
  if (evidence.counterexample_certificate)
    return verify_counterexample(request, *evidence.counterexample_certificate);
  auto result = base_result(request);
  result.reason = "no replayable proof or exact counterexample evidence supplied";
  return result;
}

V3CompatibleProjection project_to_v3(const VerificationResult& result) {
  switch (result.kind) {
    case ResultKind::ProofAccepted:
      return {V3CompatibleKind::SymbolicVerification, result.reason};
    case ResultKind::CounterexampleAccepted:
      return {V3CompatibleKind::Falsified, result.reason};
    case ResultKind::Unresolved:
    case ResultKind::Rejected:
      return {V3CompatibleKind::Unresolved, result.reason};
  }
  return {V3CompatibleKind::Unresolved, "unknown verification result"};
}

const char* to_string(ResultKind kind) {
  switch (kind) {
    case ResultKind::ProofAccepted: return "proof_accepted";
    case ResultKind::CounterexampleAccepted: return "counterexample_accepted";
    case ResultKind::Unresolved: return "unresolved";
    case ResultKind::Rejected: return "rejected";
  }
  return "unknown";
}

const char* to_string(V3CompatibleKind kind) {
  switch (kind) {
    case V3CompatibleKind::SymbolicVerification: return "symbolic_verification";
    case V3CompatibleKind::Falsified: return "falsified";
    case V3CompatibleKind::Unresolved: return "unresolved";
  }
  return "unknown";
}

}  // namespace opforge::v3_9::verification

