#pragma once

#include "opforge/v3_9/model.hpp"

#include <optional>
#include <string>

namespace opforge::v3_9::verification {

struct VerificationRequest {
  proof::Equality target;
  proof::ProofContext context;
  std::string regime_id{"default"};
  std::optional<proof::Goal> goal;
};

struct EvidenceBundle {
  std::optional<proof::ProofCertificate> proof_certificate;
  std::optional<proof::GoalProofCertificate> goal_proof_certificate;
  std::optional<model::ExactCounterexampleCertificate> counterexample_certificate;
};

enum class ResultKind { ProofAccepted, CounterexampleAccepted, Unresolved, Rejected };

struct VerificationResult {
  ResultKind kind{ResultKind::Unresolved};
  std::string target_digest;
  std::string context_digest;
  std::string regime_id;
  std::string reason;

  bool accepted() const {
    return kind == ResultKind::ProofAccepted || kind == ResultKind::CounterexampleAccepted;
  }
};

VerificationResult verify(const VerificationRequest& request, const EvidenceBundle& evidence);
VerificationResult verify_proof(const VerificationRequest& request,
                                const proof::ProofCertificate& certificate);
VerificationResult verify_goal(const VerificationRequest& request,
                               const proof::GoalProofCertificate& certificate);
VerificationResult verify_counterexample(
    const VerificationRequest& request,
    const model::ExactCounterexampleCertificate& certificate);

enum class V3CompatibleKind { SymbolicVerification, Falsified, Unresolved };

struct V3CompatibleProjection {
  V3CompatibleKind kind{V3CompatibleKind::Unresolved};
  std::string reason;
};

V3CompatibleProjection project_to_v3(const VerificationResult& result);

const char* to_string(ResultKind kind);
const char* to_string(V3CompatibleKind kind);

}  // namespace opforge::v3_9::verification

