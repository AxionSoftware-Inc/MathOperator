#pragma once

#include "../v3_8d_typed_evidence_projection/evidence_projection.hpp"
#include "../v3_8d_provenance_identity/provenance_identity.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_release {

namespace evidence = v38d_evidence;
namespace provenance = v38d_provenance;

class ReleaseCaseEvaluation;

// This identity deliberately keeps historical baseline, tested production,
// tested source, harness, and manifest separate.  A release candidate cannot
// substitute a baseline identity for the source it actually evaluated.
struct EvaluationProvenance {
  std::string baseline_production_commit;
  std::string baseline_production_tree;
  std::string remediation_parent_commit;
  std::string tested_production_commit;
  std::string tested_production_tree;
  std::string tested_source_commit;
  std::string tested_source_tree;
  std::string evaluation_harness_commit;
  std::string evaluation_harness_tree;
  std::string manifest_digest;
  provenance::FrozenSourceIdentity frozen_source;
  std::string a1_metadata_sha256;
  std::string a2_metadata_sha256;
  std::string binary_sha256;
  bool operator==(const EvaluationProvenance&) const = default;
};

// Creates release provenance whose implementation/evaluator identities are
// mechanically copied from the source identity configured into this binary.
// A1/A2 and binary hashes are supplied only after their respective frozen
// artifacts have been verified.
EvaluationProvenance source_bound_provenance(
    std::string baseline_production_commit, std::string baseline_production_tree,
    std::string remediation_parent_commit, std::string manifest_digest,
    std::string a1_metadata_sha256, std::string a2_metadata_sha256,
    std::string binary_sha256);

// A release-grade record has no public constructor and has no setters for
// causal or scientific fields.  It is created only after strict decoding of
// the serialized evidence envelope in evaluate_release_case().
class ReleaseScientificCaseRecord {
 public:
  const evidence::ScientificEvidenceProjection& evidence() const;
  const evidence::EvidenceClassification& classification() const;
  const EvaluationProvenance& provenance() const;
  const std::string& serialized_ledger() const;
  bool valid() const;
  const std::string& validation_error() const;

 private:
  ReleaseScientificCaseRecord(EvaluationProvenance provenance,
                              evidence::ScientificEvidenceProjection reconstructed,
                              std::string serialized_ledger, bool valid,
                              std::string validation_error);

  EvaluationProvenance provenance_;
  evidence::ScientificEvidenceProjection reconstructed_;
  std::string serialized_ledger_;
  bool valid_{false};
  std::string validation_error_;

  friend class ReleaseCaseEvaluation;
  friend class ReleaseScorer;
  friend ReleaseCaseEvaluation evaluate_release_case(
      const opforge::research::v3::ResearchProblem&,
      const opforge::research::v3::AutonomousResearchPolicy&,
      const evidence::FamilyEvaluationContract&, const EvaluationProvenance&);
};

class ReleaseCaseEvaluation {
 public:
  const evidence::ScientificEvidenceProjection& original_projection() const;
  const ReleaseScientificCaseRecord& record() const;
  bool round_trip_equal() const;
  bool reclassified_equal() const;
  bool replay_match() const;
  std::size_t normalized_replay_matches() const;
  std::size_t normalized_replay_total() const;
  bool checkpoint_round_trip() const;
  bool checkpoint_tamper_rejected() const;

 private:
  ReleaseCaseEvaluation(evidence::ScientificEvidenceProjection original,
                        ReleaseScientificCaseRecord record,
                        bool round_trip_equal, bool reclassified_equal,
                        bool replay_match, bool checkpoint_round_trip,
                        bool checkpoint_tamper_rejected,
                        std::size_t normalized_replay_matches,
                        std::size_t normalized_replay_total);

  evidence::ScientificEvidenceProjection original_;
  ReleaseScientificCaseRecord record_;
  bool round_trip_equal_{false};
  bool reclassified_equal_{false};
  bool replay_match_{false};
  std::size_t normalized_replay_matches_{0};
  std::size_t normalized_replay_total_{0};
  bool checkpoint_round_trip_{false};
  bool checkpoint_tamper_rejected_{false};

  friend ReleaseCaseEvaluation evaluate_release_case(
      const opforge::research::v3::ResearchProblem&,
      const opforge::research::v3::AutonomousResearchPolicy&,
      const evidence::FamilyEvaluationContract&, const EvaluationProvenance&);
};

struct ReleaseAggregate {
  EvaluationProvenance provenance;
  std::size_t total_cases{0};
  std::size_t reconstructed_cases{0};
  std::size_t valid_cases{0};
  std::size_t exact_cases{0};
  std::size_t scientific_contract_success{0};
  std::size_t causal_cases{0};
  std::size_t scientific_misses{0};
  std::size_t infrastructure_failures{0};
  bool provenance_valid{false};
  bool infrastructure_valid{false};
  std::string release_decision;
};

// DevelopmentCaseRecord is intentionally unrelated to
// ReleaseScientificCaseRecord.  It models a legacy/dev observation and
// cannot be supplied to ReleaseScorer.
struct DevelopmentCaseRecord {
  std::string diagnostic;
};

class ReleaseScorer {
 public:
  static ReleaseAggregate score(const std::vector<ReleaseScientificCaseRecord>& records);
};

// The only public scientific release entrypoint.  It owns production
// execution, projection, envelope serialization, strict decoding, evidence
// reclassification, and construction of the release-only record.
ReleaseCaseEvaluation evaluate_release_case(
    const opforge::research::v3::ResearchProblem& problem,
    const opforge::research::v3::AutonomousResearchPolicy& policy,
    const evidence::FamilyEvaluationContract& contract,
    const EvaluationProvenance& provenance);

// Exposed for audit and adversarial tests only; it returns a verdict, never a
// constructible release record.  Scoring still accepts only release records.
bool validate_release_projection(const evidence::ScientificEvidenceProjection& projection,
                                 const evidence::FamilyEvaluationContract& contract,
                                 const EvaluationProvenance& provenance,
                                 std::string* error = nullptr);
bool validate_provenance(const EvaluationProvenance& provenance,
                         std::string* error = nullptr);

}  // namespace opforge::evaluation::v38d_release
