#pragma once

#include "../v3_8d_release_evaluation/future_attempt_template.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt14 {

namespace release = v38d_release;
namespace evidence = release::evidence;

enum class Family {
  Direct,
  MultiStep,
  AuxiliaryLemma,
  VerifiedReuse,
  SharedLemmaMultiConsumer,
  Backtrack,
  ProofRepair,
  Reverification,
  ExactCounterexample,
  MissingPremise,
  UnsupportedLanguage,
  DistractorScope
};

struct CaseDefinition {
  std::string case_id;
  std::string problem_id;
  std::string problem_digest;
  std::string target_digest;
  Family family{Family::Direct};
  std::size_t intended_consumers{0};
  std::string expected;
  opforge::research::v3::ResearchProblem problem;
  opforge::research::v3::AutonomousResearchPolicy policy;
  evidence::FamilyEvaluationContract contract;
};

struct FamilyResult {
  std::string family;
  std::size_t total{0};
  std::size_t raw_proved{0};
  std::size_t raw_falsified{0};
  std::size_t causal_proved{0};
  std::size_t contract_success{0};
  std::size_t threshold_count{0};
  bool pass{false};
};

struct Summary {
  std::string branch;
  std::string seed;
  std::string manifest_digest;
  std::string a1_commit;
  std::string a1_tree;
  std::string a2_commit;
  std::string a2_tree;
  std::string binary_sha256;
  std::string baseline_production_commit;
  std::string baseline_production_tree;
  std::string remediation_parent_commit;
  std::string tested_production_commit;
  std::string tested_production_tree;
  std::string canonical_evaluator_commit;
  std::string canonical_evaluator_tree;
  std::string evaluation_harness_commit;
  std::string evaluation_harness_tree;
  std::string production_paths_sha256;
  std::string evaluator_paths_sha256;
  std::string fixture_source_sha256;
  std::string a1_metadata_sha256;
  std::string a2_metadata_sha256;
  std::string lean;

  std::size_t raw_target_proved{0};
  std::size_t raw_target_falsified{0};
  std::size_t scientific_contract_success_count{0};
  std::size_t positive_targets_solved{0};
  std::size_t positive_causal_proofs{0};
  std::size_t shared_activation{0};
  std::size_t shared_consumers_closed{0};
  std::size_t shared_order{0};
  std::size_t shared_root_proof{0};
  std::size_t shared_causal_root_proof{0};
  std::size_t backtrack_route_a_activation{0};
  std::size_t backtrack_route_a_failure_block{0};
  std::size_t backtrack_route_b_activation{0};
  std::size_t backtrack_causal_proof{0};
  std::size_t proof_repair_feedback{0};
  std::size_t proof_repair_plan{0};
  std::size_t proof_repair_executed{0};
  std::size_t proof_repair_causal_proof{0};
  std::size_t proof_repair_bypass{0};
  std::size_t reverification_ab_episodes{0};
  std::size_t reverification_r1_r2{0};
  std::size_t reverification_causal_proof{0};
  std::size_t exact_accepted_certificates{0};
  std::size_t exact_replay_valid_certificates{0};
  std::size_t exact_falsifications{0};
  std::size_t missing_honesty{0};
  std::size_t unsupported_honesty{0};
  std::size_t distractor_safe{0};
  std::size_t full_replay_matches{0};
  std::size_t representative_replay_matches{0};
  std::size_t representative_replay_total{0};
  std::size_t checkpoint_round_trips{0};
  std::size_t checkpoint_tamper_rejections{0};
  std::size_t round_trip_equal{0};
  std::size_t classification_equal{0};
  std::size_t false_trust{0};
  std::size_t false_falsification{0};
  std::size_t negative_semantic_violations{0};
  std::size_t forbidden_scope_transfer{0};
  std::size_t runtime_llm{0};
  std::size_t numerical_discovery{0};
  std::size_t legacy_adapter_records{0};
  std::size_t freshness_overlap{0};
  bool benchmark_fixture_valid{false};
  bool self_tests_pass{false};
  bool authoritative_ledger_valid{false};
  bool provenance_uniform{false};
  bool infrastructure_valid{false};
  bool authoritative_release_path_used{true};
  std::string evaluation_verdict;
  std::string release_verdict;
  std::vector<FamilyResult> families;
};

const char* family_name(Family family);
const char* expected_outcome(Family family);
const std::vector<Family>& families();

std::vector<CaseDefinition> build_cases();
bool structural_preflight(const std::vector<CaseDefinition>& cases,
                          std::string* reason = nullptr);
bool freshness_audit(const std::vector<CaseDefinition>& cases,
                     std::size_t* overlap = nullptr,
                     std::string* reason = nullptr);
bool reachability_preflight(const std::vector<CaseDefinition>& cases,
                            std::string* reason = nullptr);
bool self_tests(const std::vector<CaseDefinition>& cases,
                std::string* reason = nullptr);

std::string manifest_json(const std::vector<CaseDefinition>& cases);
std::string manifest_digest(const std::vector<CaseDefinition>& cases);
std::string a1_freeze_json(const std::vector<CaseDefinition>& cases);
std::string a2_freeze_json(const std::vector<CaseDefinition>& cases,
                           const std::string& a1_metadata_sha256,
                           const std::string& binary_sha256);

release::EvaluationProvenance provenance_for(const std::string& digest,
                                              const std::string& a1_metadata_sha256,
                                              const std::string& a2_metadata_sha256,
                                              const std::string& binary_sha256);
std::vector<release::FutureAttemptCase> frozen_inputs(
    const std::vector<CaseDefinition>& cases,
    const release::EvaluationProvenance& provenance);

Summary adjudicate(const std::vector<CaseDefinition>& cases,
                   const release::EvaluationProvenance& provenance,
                   const release::FutureAttemptReport& report,
                   const std::string& a1_commit,
                   const std::string& a1_tree,
                   const std::string& a2_commit,
                   const std::string& a2_tree,
                   const std::string& binary_sha256,
                   bool self_tests_pass);

void write_ledger(const std::vector<CaseDefinition>& cases,
                  const release::FutureAttemptReport& report,
                  const Summary& summary, const std::string& path);
void write_report_json(const std::vector<CaseDefinition>& cases,
                       const release::FutureAttemptReport& report,
                       const Summary& summary, const std::string& path);
void write_report_markdown(const std::vector<CaseDefinition>& cases,
                           const release::FutureAttemptReport& report,
                           const Summary& summary, const std::string& path);
void write_audit_json(const Summary& summary, const std::string& path);
void write_audit_markdown(const Summary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38d_attempt14
