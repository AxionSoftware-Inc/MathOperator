#pragma once

#include "../v3_8d_attempt8/attempt8.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt9 {

namespace a8 = opforge::evaluation::v38d_attempt8;
namespace base = opforge::evaluation::v38d_attempt5;
using Mechanism = base::Mechanism;
using CausalContract = base::CausalContract;
using CaseSpec = base::CaseSpec;
using ObservedCase = a8::ObservedCase;
using AblationResult = base::AblationResult;
using SmokeResult = a8::SmokeResult;

struct OrderedEvent {
  std::size_t sequence{0};
  std::string identity;
  std::string source;
};

struct CheckpointResult {
  bool parse_pass{false};
  bool semantic_projection_equal{false};
  bool tamper_rejected{false};
  bool state_boundary_observed{false};
  std::string projection_digest;
};

struct Summary {
  std::string branch;
  std::string production_commit;
  std::string production_tree;
  std::string production_parent;
  std::string production_hash;
  std::string seed;
  std::string manifest_digest;
  std::string manifest_commit;
  std::string manifest_tree;
  std::string evaluation_build_hash;
  std::string scientific_verdict;
  std::string release_decision;
  std::vector<ObservedCase> cases;
  std::vector<AblationResult> ablations;
  std::vector<CheckpointResult> checkpoints;
  std::size_t raw_proved{0};
  std::size_t raw_falsified{0};
  std::size_t raw_solved{0};
  std::size_t causal_proved{0};
  std::size_t causal_falsified{0};
  std::size_t exact_matches{0};
  std::size_t replay_matches{0};
  std::size_t replay_mismatches{0};
  std::size_t representative_matches{0};
  std::size_t representative_total{0};
  std::size_t checkpoint_round_trips{0};
  std::size_t checkpoint_tamper_rejections{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::size_t leakage_violations{0};
  std::size_t freshness_overlap_violations{0};
  std::size_t mechanism_bypass{0};
  std::size_t missing_cases{0};
  std::size_t missing_honest{0};
  std::size_t unsupported_cases{0};
  std::size_t unsupported_honest{0};
  std::size_t shared_activation{0};
  std::size_t shared_causal_order{0};
  std::size_t shared_semantic_checkpoint{0};
  std::size_t shared_root_proof{0};
  bool shared_aggregation_meta{false};
  bool causal_extractor_meta{false};
  bool real_shared_smoke{false};
  bool shared_checkpoint_smoke{false};
  bool json_round_trip{false};
  bool report_dry_run{false};
  bool ledger_complete{false};
  bool ablation_wiring{false};
  bool family_smoke{false};
  bool preflight{false};
};

const char* family_name(Mechanism mechanism);
const char* expected_outcome(Mechanism mechanism, std::size_t slot);
std::vector<CaseSpec> build_cases(bool manifest_namespace = true);
bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason = nullptr);

bool run_shared_aggregation_self_tests(std::vector<std::string>* failures = nullptr);
bool run_causal_extractor_self_tests(std::vector<std::string>* failures = nullptr);
bool run_json_round_trip_self_tests(std::vector<std::string>* failures = nullptr);
bool run_report_dry_run_self_tests(std::vector<std::string>* failures = nullptr);
bool run_ledger_completeness_self_tests(std::vector<std::string>* failures = nullptr);
bool run_ablation_wiring_self_tests(std::vector<std::string>* failures = nullptr);
bool run_replay_comparator_meta_tests(std::vector<std::string>* failures = nullptr);
SmokeResult run_three_shared_smoke();
SmokeResult run_family_smoke();

ObservedCase run_case(const CaseSpec& spec,
                      const opforge::research::v3::AutonomousResearchPolicy* override_policy = nullptr);
Summary run_evaluation(const std::vector<CaseSpec>& cases);

std::string manifest_json(const std::vector<CaseSpec>& cases);
std::string manifest_digest(const std::vector<CaseSpec>& cases);
std::string freeze_json(const std::vector<CaseSpec>& cases,
                        const std::string& manifest_commit,
                        const std::string& manifest_tree,
                        const std::string& evaluation_build_hash);
void write_ledger(const Summary& summary, const std::string& path);
void write_report_json(const Summary& summary, const std::string& path);
void write_report_markdown(const Summary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38d_attempt9
