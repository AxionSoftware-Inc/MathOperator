#pragma once

#include "opforge/research/v3/model.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class ConjectureStatus {
  Generated,
  StructurallySupported,
  Open,
  ProofPlanGenerated,
  FormallyVerified,
  ExactlyVerified,
  Falsified,
  Rejected,
  Unsupported,
  InvalidatedByDependency
};

enum class NoveltyStatus {
  DuplicateKnownTheorem,
  EquivalentKnownTheorem,
  SyntacticVariant,
  GenuineStructuralCandidate,
  Unknown
};

enum class EvidenceStatus {
  None,
  Structural,
  Exact,
  Formal,
  Counterexample,
  Unknown
};

enum class UtilityStatus {
  DirectlyAdvancesTarget,
  ReducesProofObligations,
  BridgesSubproblems,
  SimplifiesStructure,
  PotentiallyRelevant,
  Irrelevant,
  Unknown
};

const char* to_string(ConjectureStatus value);
const char* to_string(NoveltyStatus value);
const char* to_string(EvidenceStatus value);
const char* to_string(UtilityStatus value);

struct Conjecture {
  StableId stable_id;
  semantic::Judgment statement;
  semantic::Context required_context;
  semantic::ValidityRegime regime;
  semantic::Provenance provenance;
  std::string generation_reason;
  // Generation provenance is descriptive metadata. It is deliberately absent
  // from identity_canonical(): scheduling, labels, and provenance must not
  // change a mathematical conjecture ID.
  std::string generation_schema;
  std::vector<StableId> visible_fact_ids;
  std::vector<std::string> constructed_expressions;
  bool target_restatement{false};
  bool intermediate_claim{false};
  std::vector<StableId> dependencies;
  NoveltyStatus novelty{NoveltyStatus::Unknown};
  ConjectureStatus status{ConjectureStatus::Generated};
  EvidenceStatus evidence{EvidenceStatus::None};
  UtilityStatus utility{UtilityStatus::Unknown};

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
