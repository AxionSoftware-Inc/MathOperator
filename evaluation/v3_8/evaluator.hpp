#pragma once

#include "problem_generator.hpp"

#include <string>
#include <vector>

namespace opforge::evaluation::v38 {

struct CaseResult {
  CaseDescriptor descriptor;
  std::string problem_digest;
  std::string actual_termination;
  std::string actual_target_status;
  bool solved{false};
  bool epistemically_correct{false};
  std::size_t research_steps{0};
  std::size_t scheduler_decisions{0};
  std::size_t strategies_enumerated{0};
  std::size_t strategies_executed{0};
  std::size_t backtracks{0};
  std::size_t suspensions{0};
  std::size_t resumptions{0};
  std::size_t conjectures_generated{0};
  std::size_t lemma_candidates{0};
  std::size_t trusted_promotions{0};
  std::size_t lemma_reuse_events{0};
  std::size_t verification_requests{0};
  std::size_t feedback_events{0};
  std::size_t repair_attempts{0};
  std::size_t successful_repairs{0};
  std::size_t repair_noops{0};
  std::size_t repair_repeat_suppressions{0};
  std::size_t repair_cycle_suppressions{0};
  std::size_t agenda_duplicate_suppressions{0};
  std::size_t state_duplicate_suppressions{0};
  // Legacy aggregate retained only as an explicitly named compatibility
  // projection: it excludes repair no-ops and counts only duplicate states
  // and agenda items.
  std::size_t duplicate_suppressions{0};
  std::size_t cycle_suppressions{0};
  std::size_t structural_budget{0};
  std::size_t verification_budget{0};
  std::string episode_digest;
  bool replay_match{false};
  bool checkpoint_match{false};
  bool checkpoint_tamper_rejected{false};
  std::string notes;
};

struct AblationResult {
  std::string name;
  std::size_t cases{0};
  std::size_t proved{0};
  std::size_t falsified{0};
  std::size_t open{0};
  std::size_t budget_ended{0};
  std::size_t unsupported{0};
  std::size_t mean_steps{0};
};

struct TrustControlSummary {
  std::size_t controls{0};
  std::size_t violations{0};
  bool structural_counterexample_nonfalsifying{false};
  bool proof_rejection_nonfalsifying{false};
  bool numerical_suspicion_nonfalsifying{false};
  bool open_lemma_untrusted{false};
  bool stale_certificate_rejected{false};
  bool wrong_context_rejected{false};
  bool wrong_regime_rejected{false};
  bool wrong_target_rejected{false};
  bool branch_local_knowledge_isolated{false};
};

struct EvaluationSummary {
  std::string manifest_digest;
  std::vector<CaseResult> cases;
  std::vector<AblationResult> ablations;
  std::vector<AblationResult> baselines;
  std::size_t deterministic_replay_matches{0};
  std::size_t deterministic_replay_mismatches{0};
  std::size_t checkpoint_matches{0};
  std::size_t checkpoint_tamper_rejections{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  TrustControlSummary trust_controls;
  std::string production_commit;
  std::string production_tree;
  std::string harness_version{"v3.8-harness-v1"};
};

EvaluationSummary run_evaluation(const std::string& manifest_path);
std::string freeze_identity_json();
void write_case_ledger(const EvaluationSummary& summary, const std::string& path);
void write_report_json(const EvaluationSummary& summary, const std::string& path);
void write_report_markdown(const EvaluationSummary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38
