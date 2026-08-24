#pragma once

#include "../v3_8d_attempt6/attempt6.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt7 {

namespace a6 = opforge::evaluation::v38d_attempt6;
namespace base = opforge::evaluation::v38d_attempt5;
using Mechanism = base::Mechanism;
using CaseSpec = base::CaseSpec;
using ObservedCase = base::ObservedCase;
using AblationResult = base::AblationResult;
using AutonomousResearchPolicy = opforge::research::v3::AutonomousResearchPolicy;

struct Summary {
  std::string branch;
  std::string production_commit;
  std::string production_tree;
  std::string seed;
  std::string manifest_digest;
  std::string manifest_commit;
  std::string manifest_tree;
  std::string evaluation_build_hash;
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
  std::string scientific_verdict;
  std::string release_decision;
};

const char* family_name(Mechanism mechanism);
const char* expected_outcome(Mechanism mechanism, std::size_t slot);

std::vector<CaseSpec> build_cases(bool manifest_namespace = true);
bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason = nullptr);
bool run_validator_negative_self_tests(std::vector<std::string>* failures = nullptr);
bool run_replay_comparator_meta_tests(std::vector<std::string>* failures = nullptr);
bool run_real_replay_smoke(std::vector<std::string>* failures = nullptr);
bool run_json_round_trip_self_tests(std::vector<std::string>* failures = nullptr);
bool run_ablation_wiring_self_tests(std::vector<std::string>* failures = nullptr);
bool freeze_self_test(const std::string& freeze_path, std::vector<std::string>* failures = nullptr);

std::string manifest_json(const std::vector<CaseSpec>& cases);
std::string manifest_digest(const std::vector<CaseSpec>& cases);
std::string freeze_json(const std::vector<CaseSpec>& cases,
                        const std::string& manifest_commit,
                        const std::string& manifest_tree,
                        const std::string& evaluation_build_hash);
Summary run_evaluation(const std::vector<CaseSpec>& cases);
void write_ledger(const Summary& summary, const std::string& path);
void write_report_json(const Summary& summary, const std::string& path);
void write_report_markdown(const Summary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38d_attempt7
