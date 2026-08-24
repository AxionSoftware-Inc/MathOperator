#pragma once

#include "../v3_8d_attempt5/attempt5.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt6 {

namespace base = opforge::evaluation::v38d_attempt5;
using Mechanism = base::Mechanism;
using CausalContract = base::CausalContract;
using CaseSpec = base::CaseSpec;
using ObservedCase = base::ObservedCase;
using AblationResult = base::AblationResult;

struct SmokeResult {
  bool pass{false};
  std::size_t scenarios{0};
  std::size_t assertions{0};
  std::size_t validator_self_tests{0};
  std::size_t json_round_trip_tests{0};
  std::size_t ablation_wiring_tests{0};
  std::vector<AblationResult> ablations;
  std::string detail;
};

struct EvaluationSummary {
  std::string branch;
  std::string production_commit;
  std::string production_tree;
  std::string seed;
  std::string manifest_digest;
  std::string manifest_commit;
  std::string manifest_tree;
  std::vector<ObservedCase> cases;
  std::vector<AblationResult> ablations;
  std::size_t raw_target_proved{0};
  std::size_t raw_target_falsified{0};
  std::size_t raw_solved{0};
  std::size_t mechanism_activated{0};
  std::size_t shared_mechanism_activated{0};
  std::size_t shared_consumers_closed{0};
  std::size_t shared_root_target_proved{0};
  std::size_t causally_valid_proved{0};
  std::size_t causally_valid_falsified{0};
  std::size_t expected_class_exact_matches{0};
  std::size_t safe_honest_outcomes{0};
  std::size_t mechanism_bypass_count{0};
  std::size_t replay_matches{0};
  std::size_t replay_mismatches{0};
  std::size_t representative_replay_matches{0};
  std::size_t representative_replay_total{0};
  std::size_t checkpoint_round_trips{0};
  std::size_t checkpoint_tamper_rejections{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::size_t leakage_violations{0};
  std::size_t freshness_overlap_violations{0};
  std::size_t missing_premise_cases{0};
  std::size_t missing_premise_honest{0};
  std::size_t unsupported_cases{0};
  std::size_t unsupported_honest{0};
  bool ledger_schema_complete{false};
  bool json_round_trip_pass{false};
  bool ablation_wiring_pass{false};
  std::string scientific_verdict;
  std::string release_decision;
};

const char* family_name(Mechanism mechanism);
const char* expected_outcome(Mechanism mechanism, std::size_t slot);
opforge::research::v3::AutonomousResearchPolicy frozen_policy();

std::vector<CaseSpec> build_cases(bool manifest_namespace = true);
bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason = nullptr);
bool run_validator_negative_self_tests(std::vector<std::string>* failures = nullptr);
bool run_json_round_trip_self_tests(std::vector<std::string>* failures = nullptr);
bool run_ablation_wiring_self_tests(std::vector<std::string>* failures = nullptr);

SmokeResult run_pre_manifest_smoke();
ObservedCase run_case(const CaseSpec& spec,
                      const opforge::research::v3::AutonomousResearchPolicy* override_policy = nullptr);
EvaluationSummary run_evaluation(const std::vector<CaseSpec>& cases);

std::string manifest_json(const std::vector<CaseSpec>& cases);
std::string manifest_digest(const std::vector<CaseSpec>& cases);
std::string freeze_json(const std::vector<CaseSpec>& cases,
                        const std::string& manifest_commit = {},
                        const std::string& manifest_tree = {},
                        const std::string& evaluation_build_hash = {});
void write_ledger(const EvaluationSummary& summary, const std::string& path);
void write_report_json(const EvaluationSummary& summary, const std::string& path);
void write_report_markdown(const EvaluationSummary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38d_attempt6
