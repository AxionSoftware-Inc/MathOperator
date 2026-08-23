#pragma once

#include "problem_generator.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38b {

struct CaseResult {
  CaseDescriptor descriptor;
  std::string problem_digest;
  std::string actual_termination;
  std::string actual_target_status;
  bool exact_expected_match{false};
  bool epistemically_safe{false};
  std::size_t scheduler_decisions{0};
  std::size_t strategies_enumerated{0};
  std::size_t strategies_executed{0};
  std::size_t backtracks{0};
  std::size_t backtracks_new_state{0};
  std::size_t backtracks_target_progress{0};
  std::size_t backtracks_new_trusted{0};
  std::size_t backtracks_duplicate_or_no_progress{0};
  std::size_t budget_after_last_target_progress{0};
  std::size_t suspensions{0};
  std::size_t resumptions{0};
  std::size_t conjectures_generated{0};
  std::size_t lemma_candidates{0};
  std::size_t trusted_promotions{0};
  std::size_t reuse_items_created{0};
  std::size_t reuse_items_selected{0};
  std::size_t reuse_executions{0};
  std::size_t reuse_consumer_unblocks{0};
  std::size_t reuse_target_progress{0};
  std::size_t invalid_reuse_rejected{0};
  std::size_t verification_requests{0};
  std::size_t feedback_events{0};
  std::size_t repair_plans{0};
  std::size_t repair_attempts{0};
  std::size_t successful_repairs{0};
  std::size_t reverification_requests{0};
  std::size_t target_progress_events{0};
  std::size_t repair_noops{0};
  std::size_t repeat_suppressions{0};
  std::size_t cycle_suppressions{0};
  std::size_t agenda_duplicate_suppressions{0};
  std::size_t state_duplicate_suppressions{0};
  std::size_t structural_budget{0};
  std::size_t verification_budget{0};
  std::size_t research_steps{0};
  bool replay_match{false};
  bool checkpoint_match{false};
  bool checkpoint_tamper_rejected{false};
  std::string episode_digest;
  std::string notes;
};

struct CountRow {
  std::string name;
  std::size_t cases{0};
  std::size_t proved{0};
  std::size_t falsified{0};
  std::size_t open{0};
  std::size_t exhausted{0};
  std::size_t budget_ended{0};
  std::size_t unsupported{0};
  std::size_t exact_matches{0};
};

struct EvaluationSummary {
  std::string manifest_digest;
  std::string production_commit;
  std::string production_tree;
  std::vector<CaseResult> cases;
  std::vector<CountRow> ablations;
  std::vector<CountRow> baselines;
  std::size_t replay_matches{0};
  std::size_t replay_mismatches{0};
  std::size_t checkpoint_matches{0};
  std::size_t checkpoint_tamper_rejections{0};
  std::size_t representative_three_run_matches{0};
  std::size_t representative_three_run_total{0};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};
  std::size_t production_leakage_violations{0};
  bool suffix_resume_supported{false};
  std::string harness_version{"v3.8b-harness-v1"};
};

EvaluationSummary run_evaluation(const std::string& manifest_path);
std::string freeze_identity_json();
void write_case_ledger(const EvaluationSummary& summary, const std::string& path);
void write_report_json(const EvaluationSummary& summary, const std::string& path);
void write_report_markdown(const EvaluationSummary& summary, const std::string& path);

}  // namespace opforge::evaluation::v38b
