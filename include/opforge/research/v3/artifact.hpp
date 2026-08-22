#pragma once

#include "opforge/research/v3/model.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class TrustRoute {
  ExactVerificationCertificate,
  FormalVerificationCertificate,
  TrustedStructuralDerivation
};

const char* to_string(TrustRoute value);

struct DerivedLemma {
  StableId stable_id;
  semantic::Judgment statement;
  std::vector<StableId> dependencies;
  std::vector<StableId> evidence_refs;
  TrustRoute route{TrustRoute::ExactVerificationCertificate};
  bool invalidated{false};

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

struct ProofPlanRecord {
  StableId stable_id;
  std::vector<StableId> dependencies;
  std::vector<StableId> obligation_ids;
  bool invalidated{false};
  std::string status{"open"};

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
