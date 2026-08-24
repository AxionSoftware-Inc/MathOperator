#pragma once

#include "opforge/research/v3.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::v38d_attempt5 {

enum class Mechanism {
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
  Unsupported,
  Distractor
};

const char* family_name(Mechanism mechanism);
const char* expected_outcome(Mechanism mechanism, std::size_t slot);

struct CausalContract {
  std::string required_mechanism;
  std::string required_ablation;
  std::size_t minimum_strategies{0};
  std::size_t minimum_structural_progress{0};
  std::size_t minimum_intermediates{0};
  std::size_t minimum_consumer_unblocks{0};
  std::size_t minimum_backtracks{0};
  bool requires_target_proof{false};
  bool requires_target_falsification{false};
  bool requires_consumer_closure{false};
  bool requires_reverification{false};
  bool requires_ordinary_direct_verification{false};
  bool requires_ordered_intermediates{false};
  bool requires_lemma_activation{false};
  bool requires_reuse_activation{false};
  bool requires_shared_reuse{false};
  bool requires_production_feedback{false};
  bool requires_productive_backtrack{false};
  bool requires_scope_conflict_control{false};
  bool target_context_regime_bound{false};
  std::vector<std::string> declared_ablations;
};

struct CaseSpec {
  std::string case_id;
  std::string problem_id;
  std::size_t ordinal{0};
  std::size_t slot{0};
  Mechanism mechanism{Mechanism::Direct};
  std::string expected;
  opforge::research::v3::ResearchProblem problem;
  opforge::research::v3::AutonomousResearchPolicy policy;
  CausalContract contract;
  // Evaluation-only witness. It is never copied into ResearchProblem or any
  // production state and is serialized only in the isolated freeze record.
  std::string hidden_causal_witness;
};

struct ObservedCase {
  std::string case_id;
  std::string family;
  std::string expected;
  std::string actual_termination;
  std::string target_status;
  std::string result_digest;
  std::string problem_digest;
  bool exact_expected_match{false};
  bool epistemically_safe{false};
  bool causal_valid{false};
  bool mechanism_activation{false};
  bool ordering_valid{false};
  bool ablation_necessary{false};
  bool replay_match{false};
  bool checkpoint_round_trip{false};
  bool checkpoint_tamper_rejected{false};
  bool consumer_closure{false};
  bool scope_transfer_rejected{false};
  std::size_t false_trusted_promotions{0};
  std::size_t false_falsifications{0};
  std::size_t negative_control_violations{0};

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
  std::size_t repair_items_created{0};
  std::size_t repair_items_selected{0};
  std::size_t repair_plans{0};
  std::size_t repair_attempts{0};
  std::size_t successful_repairs{0};
  std::size_t premises_established{0};
  std::size_t reverification_requests{0};
  std::size_t obligation_discharged_after_repair{0};
  std::size_t target_proved_events{0};
  std::size_t target_falsified_events{0};
  std::size_t structural_state_progress{0};
  std::size_t goal_dependency_progress{0};
  std::size_t target_epistemic_progress{0};
  std::size_t strategies_executed{0};
  std::size_t backtracks_total{0};
  std::size_t backtracks_to_new_canonical_state{0};
  std::size_t backtracks_followed_by_target_progress{0};
  std::size_t distinct_intermediates{0};
  std::size_t research_steps{0};
  std::size_t verification_budget{0};
  std::size_t structural_budget{0};
  std::vector<std::string> trace_events;
  std::vector<std::string> strategy_ids;
  std::vector<std::string> intermediate_ids;
  std::vector<std::string> lemma_ids;
  std::vector<std::string> reuse_ids;
  std::vector<std::string> repair_ids;
  std::vector<std::string> reverification_request_ids;
  std::string episode_digest;
};

struct AblationResult {
  std::string name;
  std::size_t cases{0};
  std::size_t target_proved{0};
  std::size_t target_falsified{0};
  std::size_t open{0};
  std::size_t resource_ended{0};
  std::size_t unsupported{0};
  std::size_t blocked_or_unresolved{0};
  bool necessity_pass{false};
  std::string interpretation;
};

struct EvaluationSummary {
  std::string branch;
  std::string production_commit;
  std::string production_tree;
  std::string seed;
  std::string manifest_digest;
  std::string manifest_commit;
  std::string manifest_tree;
  std::string result_commit;
  std::string result_tree;
  std::vector<ObservedCase> cases;
  std::vector<AblationResult> ablations;
  std::size_t raw_target_proved{0};
  std::size_t raw_target_falsified{0};
  std::size_t raw_solved{0};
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
  std::size_t supported_positive_cases{0};
  std::size_t causally_valid_positive{0};
  std::size_t missing_premise_cases{0};
  std::size_t missing_premise_honest{0};
  std::size_t unsupported_cases{0};
  std::size_t unsupported_honest{0};
  std::string scientific_verdict;
  std::string release_decision;
};

struct SmokeResult {
  bool pass{false};
  std::size_t scenarios{0};
  std::size_t assertions{0};
  std::vector<AblationResult> ablations;
  std::string detail;
};

opforge::research::v3::AutonomousResearchPolicy frozen_policy();
std::vector<CaseSpec> build_cases(bool manifest_namespace = true);
bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason = nullptr);
SmokeResult run_pre_manifest_smoke();
bool run_validator_negative_self_tests(std::vector<std::string>* failures = nullptr);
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

}  // namespace opforge::evaluation::v38d_attempt5
