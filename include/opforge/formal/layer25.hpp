#pragma once

#include "opforge/atlas/model.hpp"
#include "opforge/semantic/core.hpp"
#include "opforge/verification/layer19.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::formal25 {

enum class FormalProofStatus {
  FormallyVerifiedNoExtraAxioms,
  FormallyVerifiedFromDeclaredTheoryPremises,
  FormallyVerifiedFromContextAssumptions,
  FormallyVerifiedWithUnresolvedTrustedAxioms,
  FormallyRefuted,
  FormalTranslationUnsupported,
  FormalBackendUnavailable,
  FormalCheckFailed,
  FormalCounterexampleNotEstablished,
  FormalCheckTimeout,
  FormalCheckResourceFailure,
  FormalTranslationError,
  FormalTypecheckError,
  FormalProofRejected,
  FormalRequiresMissingPremise,
  FormalTargetAxiomRejected,
  Open
};

enum class FormalFragment {
  CompositionDefinedness,
  CompositionAssociativity,
  IdentityComposition,
  CommutationConsequence,
  TwoSidedInverse,
  FalseStatement,
  Refutation,
  UnsupportedTensorProperty,
  RelationAsEquality
};

enum class FormalPremiseKind {
  Foundational,
  TheoryTrustedFact,
  ContextAssumption,
  FormallyVerifiedLemma,
  PartialSemanticFact,
  NumericalEvidence,
  AnalogyRelation,
  ApproximationRelation,
  CorrespondenceRelation,
  ReverseTypeOnly
};

const char* to_string(FormalProofStatus);
const char* to_string(FormalFragment);
const char* to_string(FormalPremiseKind);

struct FormalBackendOptions {
  std::string lean_executable;
  std::string formal_project_root;
  std::size_t max_allocations{0};
  std::size_t timeout_ms{0};

  std::string canonical() const;
};

struct FormalBackendDescriptor {
  std::string backend_id{"lean4.kernel.v1"};
  std::string version;
  std::string toolchain;
  std::string executable_path;
  std::string executable_digest;
  std::vector<std::string> capabilities;
  bool available{false};
  std::string availability_reason;

  std::string canonical() const;
};

struct FormalPremise {
  semantic::SemanticId id;
  FormalPremiseKind kind{FormalPremiseKind::Foundational};
  std::string semantic_equivalent_key;
  std::string originating_fact_id;
  std::string theory_digest;
  std::string evidence_level;
  semantic::SemanticId context_digest;
  semantic::SemanticId regime_digest;
  std::string provenance;

  std::string canonical() const;
};

struct FormalRequest {
  semantic::SemanticId obligation_id;
  semantic::Judgment target;
  semantic::Context context;
  semantic::ValidityRegime regime;
  std::string theory_id;
  std::string theory_version;
  std::string theory_digest;
  std::string structural_candidate_id;
  std::string required_evidence{"FORMAL"};
  FormalFragment fragment{FormalFragment::CompositionDefinedness};
  std::vector<FormalPremise> premises;
  std::vector<semantic::SemanticId> trusted_rule_ids;
  bool request_refutation{false};

  std::string canonical() const;
};

struct FormalCertificate {
  semantic::SemanticId id;
  std::string backend_id;
  std::string backend_version;
  std::string backend_toolchain;
  std::string executable_path;
  std::string executable_digest;
  std::string source_theory_digest;
  semantic::SemanticId context_digest;
  semantic::SemanticId regime_digest;
  semantic::SemanticId target_digest;
  semantic::SemanticId obligation_id;
  std::string theorem_name;
  std::string formal_source_digest;
  std::string source_generated_file_digest;
  std::vector<semantic::SemanticId> premise_ids;
  std::vector<semantic::SemanticId> trusted_rule_ids;
  std::vector<std::string> dependency_closure;
  std::vector<std::string> axiom_audit;
  std::string backend_command_identity;
  std::string backend_exit_classification;
  std::string checker_stdout_digest;
  std::string checker_stderr_digest;
  std::string semantic_input_digest;
  FormalProofStatus status{FormalProofStatus::Open};
  std::string replay_status{"NOT_REPLAYED"};
  std::string provenance;
  std::string unsupported_reason;
  std::string timestamp_metadata;
  double translation_ms{0.0};
  double backend_ms{0.0};
  double assembly_ms{0.0};

  void refresh_id();
  std::string canonical() const;
};

struct FormalReplayResult {
  bool valid{false};
  bool requires_replay{false};
  std::string reason;
  FormalCertificate replayed;
};

struct FormalEvidenceSummary {
  std::string required_level;
  std::string achieved_level;
  std::string backend_id;
  std::string certificate_id;
  std::string formal_status;
  std::vector<std::string> premise_ids;
  std::string unsupported_reason;

  std::string canonical() const;
};

struct FormalVerificationResult {
  FormalRequest request;
  FormalBackendDescriptor backend;
  FormalCertificate certificate;
  FormalEvidenceSummary evidence;
  std::string generated_source;
  std::string checker_stdout;
  std::string checker_stderr;
  int exit_code{-1};

  std::string canonical() const;
};

struct LeanSourceCheckResult {
  FormalBackendDescriptor backend;
  bool launched{false};
  int exit_code{-1};
  std::string source_digest;
  std::string generated_file_digest;
  std::string checker_stdout;
  std::string checker_stderr;
  std::string backend_exit_classification;
  std::vector<std::string> axiom_audit;

  std::string canonical() const;
};

class FormalBackend {
public:
  virtual ~FormalBackend() = default;
  virtual FormalBackendDescriptor discover(FormalBackendOptions options = {}) const = 0;
  virtual FormalVerificationResult verify(const FormalRequest&, FormalBackendOptions options = {}) const = 0;
  virtual FormalReplayResult replay(const FormalCertificate&, const FormalRequest&, FormalBackendOptions options = {}) const = 0;
};

class LeanFormalBackend final : public FormalBackend {
public:
  FormalBackendDescriptor discover(FormalBackendOptions options = {}) const override;
  FormalVerificationResult verify(const FormalRequest&, FormalBackendOptions options = {}) const override;
  FormalReplayResult replay(const FormalCertificate&, const FormalRequest&, FormalBackendOptions options = {}) const override;
  LeanSourceCheckResult check_source(const std::string& source, const std::string& theorem_name,
                                     FormalBackendOptions options = {}) const;
};

struct FormalCaseResult {
  std::string id;
  std::string category;
  FormalVerificationResult result;
  std::string expected_external_outcome;
  bool passed{false};

  std::string canonical() const;
};

struct FormalCoverageMetrics {
  std::size_t total_obligations{0};
  std::size_t translatable{0};
  std::size_t formally_verified{0};
  std::size_t formally_refuted{0};
  std::size_t backend_rejected{0};
  std::size_t unsupported_translation{0};
  std::size_t missing_premise{0};
  std::size_t backend_unavailable{0};
  std::size_t theory_relative{0};
  std::size_t foundation_level{0};
  std::size_t context_relative{0};
  std::size_t open{0};

  std::string canonical() const;
};

struct FormalPipelineReport {
  bool layer24_candidate_found{false};
  std::string candidate_id;
  std::string candidate_expression;
  std::size_t proof_plan_obligations{0};
  std::size_t translatable_obligations{0};
  std::size_t formally_discharged{0};
  std::size_t exact_structural_discharged{0};
  std::size_t unsupported_open{0};
  std::string final_evidence_status;
  verification::ResultBundle result_bundle;

  std::string canonical() const;
};

struct FormalAtlasProbeReport {
  std::string source_label;
  std::size_t atlas_operators{0};
  std::size_t atlas_spaces{0};
  std::size_t eligible_trusted_facts{0};
  std::size_t translated_premises{0};
  std::string candidate_id;
  std::string candidate_expression;
  std::string obligation;
  FormalProofStatus status{FormalProofStatus::Open};
  std::string certificate_id;
  std::string reason;

  std::string canonical() const;
};

struct FormalBenchmarkReport {
  FormalBackendDescriptor backend;
  std::vector<FormalCaseResult> cases;
  FormalPipelineReport pipeline;
  FormalAtlasProbeReport atlas_probe;
  FormalCoverageMetrics coverage;
  bool sorry_firewall_passed{false};
  bool target_axiom_firewall_passed{false};
  bool partial_fact_firewall_passed{false};
  bool relation_firewall_passed{false};
  bool numerics_firewall_passed{true};
  bool runtime_llm_zero{true};
  bool open_discovery_unchanged{true};
  bool deterministic_replay_passed{false};
  bool tamper_replay_passed{false};
  bool context_invalidation_passed{false};
  bool regime_invalidation_passed{false};
  bool theory_invalidation_passed{false};
  bool backend_version_replay_passed{false};
  std::string verdict;
  std::string deterministic_digest;

  std::string canonical() const;
};

FormalBenchmarkReport run_layer25_benchmarks(const atlas::Atlas&, const std::string& source_label = "caller-supplied Atlas");
std::string export_text(const FormalBenchmarkReport&);
std::string export_json(const FormalBenchmarkReport&);

}  // namespace opforge::formal25
