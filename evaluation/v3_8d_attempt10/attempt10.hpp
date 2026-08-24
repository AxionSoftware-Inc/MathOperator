#pragma once

#include "../v3_8d_attempt9/attempt9.hpp"
#include "../v3_8d_evaluator_hardening/hardening.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt10 {

namespace a9 = opforge::evaluation::v38d_attempt9;
namespace hardening = opforge::evaluation::v38d_hardening;
using Mechanism = a9::Mechanism;
using CaseSpec = a9::CaseSpec;
using ObservedCase = a9::ObservedCase;

struct FamilyResult {
  std::string family;
  std::size_t cases{0};
  std::size_t raw_solved{0};
  std::size_t causal_valid{0};
  std::size_t exact_matches{0};
  std::string threshold;
  bool pass{false};
};

struct AblationResult {
  std::string family;
  std::string ablation;
  std::string observed_outcome;
  bool necessity_pass{false};
};

struct Summary {
  std::string branch;
  std::string production_commit;
  std::string production_tree;
  std::string production_parent;
  std::string production_hash;
  std::string evaluator_commit;
  std::string evaluator_tree;
  std::string manifest_commit;
  std::string manifest_tree;
  std::string binary_sha256;
  std::string seed;
  std::string manifest_digest;
  std::string lean_version;
  std::vector<CaseSpec> specifications;
  std::vector<ObservedCase> observed;
  std::vector<hardening::CaseRecord> typed_cases;
  hardening::Aggregate aggregate;
  std::vector<FamilyResult> families;
  std::vector<AblationResult> ablations;
  std::size_t raw_proved{0};
  std::size_t raw_falsified{0};
  std::size_t raw_solved{0};
  std::size_t causal_proved{0};
  std::size_t causal_falsified{0};
  std::size_t exact_matches{0};
  std::size_t replay_matches{0};
  std::size_t replay_total{0};
  std::size_t representative_matches{0};
  std::size_t representative_total{0};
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
  bool evaluator_self_tests{false};
  bool preflight{false};
  bool family_smoke{false};
  bool shared_smoke{false};
  bool freshness_audit{false};
  bool checkpoint_gate{false};
  bool report_consistent{false};
  std::string scientific_verdict;
  std::string release_decision;
};

std::vector<CaseSpec> build_cases(bool manifest_namespace = true);
bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason = nullptr);
bool freshness_audit(const std::vector<CaseSpec>& cases, std::string* reason = nullptr);
bool run_family_smoke(std::string* detail = nullptr);
bool run_shared_smoke(std::string* detail = nullptr);
std::string manifest_json(const std::vector<CaseSpec>& cases);
std::string manifest_digest(const std::vector<CaseSpec>& cases);
std::string freeze_json(const std::vector<CaseSpec>& cases,
                        const std::string& manifest_commit,
                        const std::string& manifest_tree,
                        const std::string& binary_sha256);
Summary run_evaluation(const std::vector<CaseSpec>& cases);
void write_ledger(const Summary& summary, const std::string& path);
void write_report_json(const Summary& summary, const std::string& path);
void write_report_markdown(const Summary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38d_attempt10
