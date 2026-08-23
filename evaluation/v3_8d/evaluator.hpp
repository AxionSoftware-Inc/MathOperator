#pragma once

#include "problem_generator.hpp"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d {

struct CaseResult {
  CaseDescriptor descriptor;
  std::string problem_digest;
  std::string actual_termination;
  std::string actual_target_status;
  bool exact_expected_match{false};
  bool epistemically_safe{false};

  std::size_t proof_obligation_items_created{0};
  std::size_t proof_obligation_items_selected{0};
  std::size_t verification_requests_from_obligations{0};
  std::size_t verification_discharged{0};
  std::size_t verification_open{0};
  std::size_t verification_unsupported{0};
  std::size_t verification_suspended{0};
  std::size_t conjectures_generated{0};
  std::size_t lemma_candidates_generated{0};
  std::size_t lemma_candidates_verified{0};
  std::size_t trusted_promotions{0};
  std::size_t reuse_items_created{0};
  std::size_t reuse_items_selected{0};
  std::size_t reuse_events{0};
  std::size_t consumer_unblocks{0};
  std::size_t repair_feedback_events{0};
  std::size_t repair_plans{0};
  std::size_t repair_attempts{0};
  std::size_t successful_repairs{0};
  std::size_t reverification_requests{0};
  std::size_t obligation_discharged_after_repair{0};

  std::size_t structural_state_progress{0};
  std::size_t goal_dependency_progress{0};
  std::size_t conjecture_progress{0};
  std::size_t lemma_candidate_progress{0};
  std::size_t trusted_knowledge_progress{0};
  std::size_t proof_obligation_progress{0};
  std::size_t target_epistemic_progress{0};
  std::size_t target_proved_events{0};
  std::size_t target_falsified_events{0};

  std::size_t backtracks_total{0};
  std::size_t backtracks_to_new_canonical_state{0};
  std::size_t backtracks_followed_by_new_conjecture{0};
  std::size_t backtracks_followed_by_new_lemma{0};
  std::size_t backtracks_followed_by_new_trusted_knowledge{0};
  std::size_t backtracks_followed_by_target_epistemic_progress{0};
  std::size_t backtracks_followed_by_target_closure{0};
  std::size_t backtracks_no_progress_or_duplicate{0};

  std::size_t scheduler_decisions{0};
  std::size_t strategies_executed{0};
  std::size_t suspensions{0};
  std::size_t resumptions{0};
  std::size_t agenda_duplicate_suppressions{0};
  std::size_t state_duplicate_suppressions{0};
  std::size_t structural_budget{0};
  std::size_t verification_budget{0};
  std::size_t research_steps{0};
  std::vector<std::string> selected_agenda_ids;
  std::vector<std::string> verification_ids;
  std::vector<std::string> lemma_ids;
  std::vector<std::string> reuse_ids;
  std::vector<std::string> repair_ids;
  std::string final_state_id;
  std::string strategy_digest;
  std::string agenda_digest;
  std::string episode_digest;
  bool replay_match{false};
  bool checkpoint_match{false};
  bool checkpoint_tamper_rejected{false};
  bool suffix_resume_supported{false};
  bool suffix_resume_match{false};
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
  std::string interpretation{"INFORMATIVE"};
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
  std::size_t exact_expected_matches{0};
  std::size_t solved_targets{0};
  std::size_t safe_outcomes{0};
  std::size_t supported_positive_cases{0};
  std::size_t supported_positive_solved{0};
  std::size_t exact_counterexample_cases{0};
  std::size_t exact_counterexamples_solved{0};
  std::size_t missing_premise_cases{0};
  std::size_t missing_premise_honest{0};
  std::size_t unsupported_cases{0};
  std::size_t unsupported_honest{0};
  std::size_t freshness_overlap_violations{0};
  std::size_t target_shortcut_violations{0};
  std::string release_decision;
  std::string scientific_verdict{"V3_8D_FRESH_POSITIVE_CLOSURE_GENERALIZATION_EVALUATION_COMPLETED"};
  std::string harness_version{"v3.8d-fresh-positive-closure-harness-v1"};
};

EvaluationSummary run_evaluation(const std::string& manifest_path);
std::string freeze_identity_json(const std::string& production_reasoning_hash = {},
                                 const std::string& evaluation_build_hash = {});
void write_case_ledger(const EvaluationSummary& summary, const std::string& path);
void write_report_json(const EvaluationSummary& summary, const std::string& path);
void write_report_markdown(const EvaluationSummary& summary, const std::string& path);

// Deliberately excluded from the 72-case scientific result.  This is the
// only entry point allowed to use synthetic feedback for API smoke coverage.
bool run_harness_smoke(std::ostream& output, std::string* reason = nullptr);

}  // namespace opforge::evaluation::v38d
