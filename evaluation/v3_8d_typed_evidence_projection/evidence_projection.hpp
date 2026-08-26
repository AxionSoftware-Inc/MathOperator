#pragma once

#include "opforge/research/v3/research_controller.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_evidence {

enum class DiagnosticFamily {
  Direct,
  MultiStep,
  AuxiliaryLemma,
  VerifiedReuse,
  Backtrack,
  ProofRepair,
  Reverification,
  ExactCounterexample,
  MissingPremise,
  UnsupportedLanguage,
  SafeOpen,
  SharedTwoConsumer,
  SharedThreeConsumer
};

enum class EvidenceKind {
  ProblemInitialized,
  GoalClassified,
  AgendaCreated,
  AgendaSelected,
  LemmaCandidateCreated,
  LemmaVerificationRequested,
  LemmaVerified,
  LemmaPromoted,
  LemmaReuseSelected,
  ConsumerUnblocked,
  ConsumerVerification,
  ConsumerClosed,
  RouteASelected,
  RouteAFailed,
  BacktrackTriggered,
  AlternateRouteSelected,
  VerificationEpisodeStarted,
  VerificationFeedbackEmitted,
  RepairEligibilityProjected,
  RepairPlanned,
  RepairExecuted,
  ParentReadinessTransition,
  ParentReenqueued,
  RootObligationCreated,
  RootVerificationRequested,
  RootDischarged,
  ExactCounterexampleFound,
  ExactCounterexampleAccepted,
  MissingPremiseIdentified,
  UnsupportedLanguageClassified,
  ScopeCompatibilityEstablished,
  ForbiddenScopeTransfer,
  RequiredMechanismContradicted,
  MetricObserved,
  TargetProved,
  TargetFalsified,
  Open,
  ResourceBudgetEnded
};

struct FamilyEvaluationContract {
  DiagnosticFamily family{DiagnosticFamily::Direct};
  bool requires_causal_proof{false};
  bool requires_ordered_evidence{false};
  bool requires_shared_closure{false};
  bool requires_reverification{false};
  bool requires_exact_falsification{false};
  bool requires_missing_premise{false};
  bool requires_unsupported_classification{false};
  bool forbids_scope_transfer{false};
  std::vector<EvidenceKind> activation_events;
  std::vector<EvidenceKind> ordered_events;
  bool operator==(const FamilyEvaluationContract&) const = default;
};

struct EvidenceEvent {
  std::size_t sequence{0};
  EvidenceKind kind{EvidenceKind::ProblemInitialized};
  std::string event_id;
  std::string source_id;
  std::string source_kind;
  std::string request_id;
  std::string verification_episode_id;
  std::string repair_lineage_id;
  // BACKTRACK lifecycle events are correlated by this immutable production
  // step-derived identity. It is deliberately separate from repair lineage.
  std::string backtrack_lineage_id;
  std::string detail;
  bool operator==(const EvidenceEvent&) const = default;
};

struct EvidenceClassification {
  bool exact_match{false};
  // Family-contract success is intentionally separate from exact terminal
  // matching.  In particular, honest OPEN/UNSUPPORTED controls can satisfy
  // their family contracts without ever producing TARGET_PROVED.
  bool contract_success{false};
  bool mechanism_activation{false};
  bool ordering_valid{false};
  bool causal_valid{false};
  bool causal_root_target_proved{false};
  bool bypass_detected{false};
  bool scientific_failure{false};
  bool infrastructure_valid{true};
  std::vector<std::string> errors;
  bool operator==(const EvidenceClassification&) const = default;
};

struct ScientificEvidenceProjection {
  std::string schema{"opforge.v3.8d.scientific-evidence-projection.v3"};
  std::string case_id;
  std::string family;
  std::string expected;
  std::string observed;
  std::string baseline_production_commit;
  std::string baseline_production_tree;
  std::string remediation_parent_commit;
  std::string tested_remediation_commit;
  std::string tested_remediation_tree;
  std::string tested_source_commit;
  std::string tested_source_tree;
  std::string canonical_evaluator_commit;
  std::string canonical_evaluator_tree;
  std::string production_paths_sha256;
  std::string evaluator_paths_sha256;
  std::string fixture_source_sha256;
  std::string a1_metadata_sha256;
  std::string a2_metadata_sha256;
  std::string binary_sha256;
  std::string problem_digest;
  std::size_t required_consumers_total{0};
  std::size_t required_consumers_closed{0};
  bool source_complete{true};
  std::vector<EvidenceEvent> events;
  EvidenceClassification classification;
  bool operator==(const ScientificEvidenceProjection&) const = default;
};

struct DiagnosticFixture {
  std::string case_id;
  DiagnosticFamily family{DiagnosticFamily::Direct};
  std::string expected;
  opforge::research::v3::ResearchProblem problem;
  opforge::research::v3::AutonomousResearchPolicy policy;
};

struct DiagnosticCaseResult {
  DiagnosticFixture fixture;
  ScientificEvidenceProjection projection;
  ScientificEvidenceProjection reconstructed;
  bool round_trip_equal{false};
  bool reclassified_equal{false};
};

struct DiagnosticSuiteResult {
  std::size_t assertions{0};
  std::size_t failures{0};
  std::size_t failure_injections{0};
  std::vector<DiagnosticCaseResult> cases;
  std::vector<std::string> remediation_controls;
  std::vector<std::string> notes;
  std::string verdict;
};

const char* family_name(DiagnosticFamily family);
const char* evidence_name(EvidenceKind kind);
const char* evidence_source_name(EvidenceKind kind);
FamilyEvaluationContract contract_for(DiagnosticFamily family);

std::vector<DiagnosticFixture> build_excluded_fixtures();
struct SharedFixtureContractValidation {
  bool valid{false};
  std::string reason;
};
SharedFixtureContractValidation validate_shared_fixture(
    const opforge::research::v3::ResearchProblem& problem,
    std::size_t intended_consumers);
ScientificEvidenceProjection project_production(
    const DiagnosticFixture& fixture,
    const opforge::research::v3::AutonomousResearchResult& result);
EvidenceClassification classify(const ScientificEvidenceProjection& projection);

std::string serialize(const ScientificEvidenceProjection& projection);
std::optional<ScientificEvidenceProjection> parse(
    const std::string& text, std::string* error = nullptr);
bool validate(const ScientificEvidenceProjection& projection,
              std::string* error = nullptr);
bool round_trip_reclassifies(const ScientificEvidenceProjection& projection,
                             std::string* error = nullptr);

DiagnosticSuiteResult run_diagnostic_suite();
std::string report_json(const DiagnosticSuiteResult& result);
std::string ledger_json(const DiagnosticSuiteResult& result);
std::string report_markdown(const DiagnosticSuiteResult& result);
bool validate_report_consistency(const DiagnosticSuiteResult& result,
                                 const std::string& terminal_verdict,
                                 const std::string& json,
                                 const std::string& markdown,
                                 std::string* error = nullptr);

}  // namespace opforge::evaluation::v38d_evidence
