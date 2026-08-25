#pragma once

#include "../v3_8d_evaluator_hardening/hardening.hpp"
#include "../v3_8d_runner_integration/runner_integration.hpp"
#include "opforge/research/v3/research_controller.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt12 {

enum class Family {
  Direct,
  MultiStep,
  AuxiliaryLemma,
  LemmaReuse,
  SharedLemma,
  Backtracking,
  Repair,
  Reverification,
  ExactCounterexample,
  MissingPremise,
  UnsupportedLanguage,
  DistractorScope
};

struct CaseDefinition {
  std::string case_id;
  std::string problem_id;
  Family family{Family::Direct};
  std::string expected;
  opforge::research::v3::ResearchProblem problem;
  opforge::research::v3::AutonomousResearchPolicy policy;
  std::string hidden_target_witness;
};

struct ProductionObservation {
  std::string case_id;
  std::string family;
  std::string expected;
  std::string problem_digest;
  std::string observed;
  std::string result_digest;
  bool open_missing_premise{false};
  bool mechanism_activation{false};
  bool ordering_valid{false};
  bool ablation_necessary{false};
  bool causal_valid{false};
  bool root_target_proved{false};
  bool causal_root_target_proved{false};
  std::size_t required_consumers_total{0};
  std::size_t required_consumers_closed{0};
  bool checkpoint_round_trip{false};
  bool checkpoint_semantic_equal{false};
  bool checkpoint_tamper_rejected{false};
  bool replay_match{false};
  bool representative_member{false};
  bool representative_match{false};
  bool forbidden_scope_transfer{false};
  std::string baseline_production_commit;
  std::string baseline_production_tree;
  std::string tested_production_commit;
  std::string tested_production_tree;
  std::string tested_source_commit;
  std::string tested_source_tree;
  std::string harness_commit;
  std::string harness_tree;
  std::string manifest_digest;
  opforge::research::v3::AutonomousResearchResult production_result;
  v38d_hardening::CaseRecord typed_record;
};

struct FamilyResult {
  std::string family;
  std::size_t total{0};
  std::size_t raw_solved{0};
  std::size_t causal_valid{0};
  std::size_t exact{0};
  std::size_t threshold{0};
  bool pass{false};
};

struct Summary {
  std::string branch;
  std::string baseline_production_commit;
  std::string baseline_production_tree;
  std::string remediation_parent_commit;
  std::string tested_production_commit;
  std::string tested_production_tree;
  std::string tested_source_commit;
  std::string tested_source_tree;
  std::string harness_commit;
  std::string harness_tree;
  std::string production_hash;
  std::string runner_commit;
  std::string runner_tree;
  std::string seed;
  std::string manifest_digest;
  std::string manifest_commit;
  std::string manifest_tree;
  std::string a1_commit;
  std::string a1_tree;
  std::string a2_commit;
  std::string a2_tree;
  std::string binary_sha256;
  std::string lean;
  std::vector<ProductionObservation> observations;
  std::vector<v38d_hardening::CaseRecord> records;
  v38d_hardening::Aggregate aggregate;
  std::vector<FamilyResult> families;
  std::size_t raw_solved{0};
  std::size_t raw_proved{0};
  std::size_t raw_falsified{0};
  std::size_t causal_proved{0};
  std::size_t causal_falsified{0};
  std::size_t exact_matches{0};
  std::size_t missing_total{0};
  std::size_t missing_honest{0};
  std::size_t unsupported_total{0};
  std::size_t unsupported_honest{0};
  std::size_t full_replay_matches{0};
  std::size_t full_replay_total{0};
  std::size_t representative_replay_matches{0};
  std::size_t representative_replay_total{0};
  std::size_t checkpoint_round_trips{0};
  std::size_t checkpoint_tamper_rejections{0};
  std::size_t shared_semantic_checkpoint{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::size_t leakage_violations{0};
  std::size_t freshness_overlap_violations{0};
  std::size_t mechanism_bypass{0};
  std::size_t forbidden_scope_transfer{0};
  bool runner_self_test{false};
  bool evaluator_self_test{false};
  bool structural_preflight{false};
  bool family_smoke{false};
  bool shared_smoke{false};
  bool freshness_audit{false};
  bool checkpoint_gate{false};
  bool report_round_trip{false};
  std::string scientific_verdict;
  std::string release_decision;
};

const char* family_name(Family family);
const char* expected_outcome(Family family);
std::vector<CaseDefinition> build_cases();
bool structural_preflight(const std::vector<CaseDefinition>& cases,
                          std::string* reason = nullptr);
bool freshness_audit(const std::vector<CaseDefinition>& cases,
                     std::string* reason = nullptr);
bool run_family_smoke(std::string* detail = nullptr);
bool run_shared_smoke(std::string* detail = nullptr);
std::string manifest_json(const std::vector<CaseDefinition>& cases);
std::string manifest_digest(const std::vector<CaseDefinition>& cases);
std::string a1_freeze_json(const std::vector<CaseDefinition>& cases);
std::string a2_freeze_json(const std::vector<CaseDefinition>& cases,
                           const std::string& a1_commit,
                           const std::string& a1_tree,
                           const std::string& binary_sha256);
Summary run_scientific_evaluation(const std::vector<CaseDefinition>& cases);
void write_ledger(const Summary& summary, const std::string& path);
void write_report_json(const Summary& summary, const std::string& path);
void write_report_markdown(const Summary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38d_attempt12
