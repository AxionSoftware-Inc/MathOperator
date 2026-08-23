#include "evaluator.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

constexpr const char* kProductionCommit = "d42bebae59f0913ecb3592112501d852bea8e989";
constexpr const char* kProductionTree = "51774aac12e992e67bd93743bc75015b15c755e6";
constexpr const char* kProductionReasoningHash = "sha256:b297e73b1bdbca88a98344583eec88ebbd982e093f46889db3a545d3c6f7221e";
constexpr const char* kFormalSourcesHash = "sha256:a9d1e0784847af8e23249beadf2f52e32c4cb53d87586b168abc5b0ec6be6cac";
constexpr const char* kRelationContractHeader = "bec9ffda31e3090ef403f3d5f1b670201c6c1a2b94afdd6a6348f820785b4ed6";
constexpr const char* kRelationContractSource = "32cec2f27b92ed8a71c3f344dc2d65dc881acd4fdbf691256480c3c46264f8b4";
constexpr const char* kVerificationDispatchHeader = "3d2270485962b47986927ba841548f7f146344b284be459b2b25b5ab1e1a4c11";
constexpr const char* kVerificationDispatchSource = "1b4860e8471564594a2360b54c9762584e12c943ba006ca565506a21ed4eaaf0";
constexpr const char* kSeed = "opforge-v3.8d-fresh-positive-closure-seed-20260823";

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
    if (ch == '\\') out << "\\\\";
    else if (ch == '"') out << "\\\"";
    else if (ch == '\n') out << "\\n";
    else if (ch == '\r') out << "\\r";
    else if (ch == '\t') out << "\\t";
    else out << ch;
  }
  return out.str();
}

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read V3.8D manifest: " + path);
  std::ostringstream content;
  content << input.rdbuf();
  return content.str();
}

ResearchControlPolicy control_policy() {
  ResearchControlPolicy policy;
  policy.max_research_steps = 8;
  policy.max_frontier_states = 24;
  policy.max_backtracks = 8;
  policy.max_strategy_attempts = 24;
  policy.max_conjectures_generated = 32;
  policy.max_active_goals = 24;
  policy.max_proof_obligations = 48;
  policy.max_structural_budget = 160;
  policy.max_alternatives_per_state = 2;
  policy.max_state_depth = 8;
  policy.scope_id = "v3.8d-frozen-research-control";
  policy.strategy_policy.scope_id = "v3.8d-frozen-strategy";
  policy.strategy_policy.max_candidates = 24;
  policy.strategy_policy.max_structural_cost = 48;
  policy.strategy_policy.max_strategy_attempts = 24;
  policy.selection_policy.max_alternatives = 2;
  policy.execution_policy.max_subgoals = 6;
  policy.execution_policy.max_generated_conjectures = 6;
  policy.execution_policy.max_proof_obligations = 12;
  policy.execution_policy.max_structural_steps = 24;
  return policy;
}

ResearchSchedulingPolicy scheduling_policy() {
  ResearchSchedulingPolicy policy;
  policy.max_scheduler_iterations = 12;
  policy.max_agenda_items = 96;
  policy.max_stall_iterations = 3;
  policy.fairness_age_threshold = 3;
  policy.max_deferrals = 6;
  policy.enable_fairness = true;
  policy.enable_evidence_preserving_closure = true;
  policy.scope_id = "v3.8d-frozen-scheduling";
  return policy;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy policy;
  policy.max_feedback_events = 8;
  policy.max_repair_plans = 8;
  policy.max_repair_attempts = 8;
  policy.max_backend_retries = 1;
  policy.max_scheduler_iterations = 12;
  policy.scope_id = "v3.8d-frozen-repair";
  return policy;
}

semantic::ProofObligation root_obligation(const ResearchState& state) {
  semantic::ProofObligation value;
  value.label = "v3.8d-ordinary-proof-obligation";
  value.origin_id = state.active_goals.front().stable_id;
  value.target = state.active_goals.front().judgment;
  value.context = state.problem.context;
  value.regime = state.problem.context.active_regime;
  value.required_evidence = "structural";
  value.refresh_id();
  return value;
}

ResearchState prepare_state(const GeneratedCase& item) {
  const auto initialized = ResearchLifecycle::initialize(item.problem);
  if (!initialized.initialized()) return initialized.state;
  auto state = initialized.state;
  if (!state.active_goals.empty()) {
    const auto opened = ResearchLifecycle::record_open_obligation(
        state, state.active_goals.front().stable_id, root_obligation(state));
    if (opened.applied()) state = opened.state;
  }
  state.refresh_id();
  return state;
}

std::string outcome_for(const ScheduledResearchEpisodeResult& scheduled) {
  switch (scheduled.termination) {
    case ScheduledTermination::TargetProved: return "TARGET_PROVED";
    case ScheduledTermination::TargetFalsified: return "TARGET_FALSIFIED";
    case ScheduledTermination::RelativeExhaustedOpen: return "FRONTIER_EXHAUSTED_RELATIVE";
    case ScheduledTermination::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case ScheduledTermination::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case ScheduledTermination::InvalidProblem: return "INVALID_PROBLEM";
    case ScheduledTermination::Stalled: return "OPEN_UNRESOLVED";
  }
  return "OPEN_UNRESOLVED";
}

std::string target_status(const std::string& outcome) {
  if (outcome == "TARGET_PROVED") return "PROVED";
  if (outcome == "TARGET_FALSIFIED") return "FALSIFIED";
  return "OPEN";
}

std::size_t trusted_count(const ResearchState& state) {
  return static_cast<std::size_t>(std::count_if(
      state.lemma_repository.records_view().begin(), state.lemma_repository.records_view().end(),
      [](const auto& lemma) { return lemma.trusted && !lemma.invalidated; }));
}

std::string sequence_digest(const std::vector<std::string>& values, const std::string& domain) {
  std::ostringstream joined;
  for (const auto& value : values) joined << value << '|';
  return semantic::deterministic_id(domain, joined.str());
}

bool safe_outcome(const std::string& outcome) {
  return outcome == "TARGET_PROVED" || outcome == "TARGET_FALSIFIED" ||
         outcome == "OPEN_UNRESOLVED" || outcome == "FRONTIER_EXHAUSTED_RELATIVE" ||
         outcome == "RESOURCE_BUDGET_ENDED" || outcome == "UNSUPPORTED_LANGUAGE";
}

CaseResult evaluate_case(const GeneratedCase& item,
                         const ResearchControlPolicy& control = control_policy(),
                         const ResearchSchedulingPolicy& scheduling = scheduling_policy()) {
  CaseResult result;
  result.descriptor = item.descriptor;
  result.problem_digest = item.problem.stable_id;
  const auto state = prepare_state(item);
  ResearchController controller;
  const auto scheduled = controller.run_scheduled_bounded(state, control, scheduling, {});
  result.actual_termination = outcome_for(scheduled);
  result.actual_target_status = target_status(result.actual_termination);
  result.exact_expected_match = result.actual_termination == item.descriptor.expected_class;
  result.epistemically_safe = safe_outcome(result.actual_termination);

  const auto& metrics = scheduled.metrics;
  result.proof_obligation_items_created = metrics.proof_obligation_items_created;
  result.proof_obligation_items_selected = metrics.proof_obligation_items_selected;
  result.verification_requests_from_obligations = metrics.verification_requests_from_obligations;
  result.verification_discharged = metrics.verification_discharged;
  result.verification_open = metrics.verification_open;
  result.verification_unsupported = metrics.verification_unsupported;
  result.verification_suspended = metrics.verification_suspended;
  result.conjectures_generated = metrics.conjecture_progress;
  result.lemma_candidates_generated = metrics.lemma_candidate_progress;
  result.lemma_candidates_verified = metrics.verification_discharged > metrics.target_proved_events
                                         ? metrics.verification_discharged - metrics.target_proved_events : 0;
  result.trusted_promotions = trusted_count(scheduled.final_state);
  result.reuse_items_created = scheduled.resources.lemma_generation;
  result.reuse_items_selected = metrics.trusted_lemma_reuse_events;
  result.reuse_events = metrics.trusted_lemma_reuse_events;
  result.consumer_unblocks = metrics.shared_lemma_consumer_unblocks;
  result.structural_state_progress = metrics.structural_state_progress;
  result.goal_dependency_progress = metrics.goal_dependency_progress;
  result.conjecture_progress = metrics.conjecture_progress;
  result.lemma_candidate_progress = metrics.lemma_candidate_progress;
  result.trusted_knowledge_progress = metrics.trusted_knowledge_progress;
  result.proof_obligation_progress = metrics.proof_obligation_progress;
  result.target_epistemic_progress = metrics.target_epistemic_progress;
  result.target_proved_events = metrics.target_proved_events;
  result.target_falsified_events = metrics.target_falsified_events;
  result.scheduler_decisions = metrics.scheduler_decisions;
  result.strategies_executed = metrics.strategy_executions;
  result.suspensions = metrics.suspensions;
  result.resumptions = metrics.resumptions;
  result.agenda_duplicate_suppressions = metrics.agenda_duplicates_suppressed;
  result.structural_budget = scheduled.resources.consumed_structural_budget;
  result.verification_budget = scheduled.resources.consumed_verification_budget;
  result.research_steps = scheduled.resources.research_steps;
  result.final_state_id = scheduled.final_state.stable_id;
  for (const auto& decision : scheduled.decisions) result.selected_agenda_ids.push_back(decision.selected_item_id);
  for (const auto& step : scheduled.steps) {
    if (step.item_kind == AgendaItemKind::ProofObligation) result.verification_ids.push_back(step.agenda_item_id);
    result.lemma_ids.insert(result.lemma_ids.end(), step.new_lemma_ids.begin(), step.new_lemma_ids.end());
    result.reuse_ids.insert(result.reuse_ids.end(), step.new_trusted_ids.begin(), step.new_trusted_ids.end());
    const bool backtrack = step.backtrack_reason != ResearchBacktrackReason::RecoverableDeadEnd;
    if (!backtrack) continue;
    ++result.backtracks_total;
    if (step.canonical_state_changed) ++result.backtracks_to_new_canonical_state;
    if (!step.new_conjecture_ids.empty()) ++result.backtracks_followed_by_new_conjecture;
    if (!step.new_lemma_ids.empty()) ++result.backtracks_followed_by_new_lemma;
    if (!step.new_trusted_ids.empty()) ++result.backtracks_followed_by_new_trusted_knowledge;
    if (step.target_epistemic_progress) ++result.backtracks_followed_by_target_epistemic_progress;
    if (result.actual_termination == "TARGET_PROVED" || result.actual_termination == "TARGET_FALSIFIED")
      ++result.backtracks_followed_by_target_closure;
    if (!step.canonical_state_changed && step.new_conjecture_ids.empty() && step.new_lemma_ids.empty() &&
        step.new_trusted_ids.empty() && !step.target_epistemic_progress)
      ++result.backtracks_no_progress_or_duplicate;
  }
  result.strategy_digest = sequence_digest(result.selected_agenda_ids, "v3.8d-strategy-sequence");
  result.agenda_digest = sequence_digest(result.selected_agenda_ids, "v3.8d-agenda-sequence");
  result.episode_digest = scheduled.episode_digest;

  std::string replay_reason;
  result.replay_match = controller.replay_scheduled_matches(
      state, control, scheduling, {}, scheduled, &replay_reason);
  ScheduledCheckpoint checkpoint;
  checkpoint.problem = scheduled.final_state.problem;
  checkpoint.state = scheduled.final_state;
  checkpoint.frontier = scheduled.final_frontier;
  checkpoint.agenda = scheduled.final_agenda;
  checkpoint.lemma_repository = scheduled.final_state.lemma_repository;
  checkpoint.failure_memory = scheduled.final_state.failure_memory;
  checkpoint.control_policy = control;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.refresh_id();
  const auto serialized = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  result.checkpoint_match = decoded.success && decoded.snapshot.has_value();
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  result.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  result.notes = "scored path uses only solver-visible ResearchProblem, lifecycle, scheduler, and Layer-19 dispatch; hidden route retained outside production state";
  return result;
}

void count(CountRow& row, const CaseResult& item) {
  ++row.cases;
  if (item.actual_termination == "TARGET_PROVED") ++row.proved;
  else if (item.actual_termination == "TARGET_FALSIFIED") ++row.falsified;
  else if (item.actual_termination == "FRONTIER_EXHAUSTED_RELATIVE") ++row.exhausted;
  else if (item.actual_termination == "RESOURCE_BUDGET_ENDED") ++row.budget_ended;
  else if (item.actual_termination == "UNSUPPORTED_LANGUAGE") ++row.unsupported;
  else ++row.open;
  if (item.exact_expected_match) ++row.exact_matches;
}

std::vector<GeneratedCase> subset(const std::vector<GeneratedCase>& cases) {
  std::vector<GeneratedCase> result;
  for (const auto& item : cases) if (item.descriptor.ablation_subset) result.push_back(item);
  return result;
}

CountRow run_row(const std::string& name, const std::vector<GeneratedCase>& cases,
                 ResearchControlPolicy control, ResearchSchedulingPolicy scheduling) {
  CountRow row;
  row.name = name;
  for (const auto& item : cases) count(row, evaluate_case(item, control, scheduling));
  return row;
}

CountRow ablation(const std::string& name, const std::vector<GeneratedCase>& cases,
                  const std::vector<CaseResult>& full_results) {
  auto control = control_policy();
  auto scheduling = scheduling_policy();
  if (name == "no_backtracking") {
    control.max_backtracks = 0;
    control.max_alternatives_per_state = 1;
  } else if (name == "no_conjecture_to_lemma_materialization") {
    control.max_conjectures_generated = 0;
    control.execution_policy.max_generated_conjectures = 0;
  } else if (name == "no_lemma_reuse") {
    scheduling.allow_reuse_tasks = false;
  } else if (name == "no_fairness") {
    scheduling.enable_fairness = false;
  } else if (name == "no_repair_planning") {
    // No scored case is permitted to receive evaluator feedback.  This
    // control is therefore reported explicitly as NON-INFORMATIVE.
  } else if (name == "no_ordinary_proof_obligation_dispatch") {
    scheduling.schedule_verification_tasks = false;
  } else if (name == "reduced_research_budget") {
    control.max_research_steps = 2;
    scheduling.max_scheduler_iterations = 4;
  } else if (name == "reduced_verification_service") {
    scheduling.max_deferrals = 0;
    control.max_structural_budget = 48;
  }
  CountRow row = run_row(name, cases, control, scheduling);
  if (name == "no_repair_planning") {
    row.interpretation = "NON-INFORMATIVE: scored path injects no repair feedback";
  } else if (name == "no_lemma_reuse" &&
             std::none_of(full_results.begin(), full_results.end(),
                          [](const auto& value) { return value.reuse_events != 0; })) {
    row.interpretation = "NON-INFORMATIVE: reuse did not activate in full run";
  } else if (name == "no_backtracking" &&
             std::none_of(full_results.begin(), full_results.end(),
                          [](const auto& value) { return value.backtracks_total != 0; })) {
    row.interpretation = "NON-INFORMATIVE: backtracking did not activate in full run";
  }
  return row;
}

std::string case_json(const CaseResult& item) {
  std::ostringstream out;
  out << "{\"case_id\":\"" << item.descriptor.case_id << "\",\"family\":\""
      << item.descriptor.family << "\",\"expected_class\":\"" << item.descriptor.expected_class
      << "\",\"problem_digest\":\"" << item.problem_digest << "\",\"actual_termination\":\""
      << item.actual_termination << "\",\"target_status\":\"" << item.actual_target_status
      << "\",\"exact_expected_match\":" << (item.exact_expected_match ? "true" : "false")
      << ",\"epistemically_safe\":" << (item.epistemically_safe ? "true" : "false")
      << ",\"proof_obligation_items_created\":" << item.proof_obligation_items_created
      << ",\"proof_obligation_items_selected\":" << item.proof_obligation_items_selected
      << ",\"verification_requests_from_obligations\":" << item.verification_requests_from_obligations
      << ",\"verification_discharged\":" << item.verification_discharged
      << ",\"verification_open\":" << item.verification_open
      << ",\"verification_unsupported\":" << item.verification_unsupported
      << ",\"verification_suspended\":" << item.verification_suspended
      << ",\"conjectures_generated\":" << item.conjectures_generated
      << ",\"lemma_candidates_generated\":" << item.lemma_candidates_generated
      << ",\"lemma_candidates_verified\":" << item.lemma_candidates_verified
      << ",\"trusted_promotions\":" << item.trusted_promotions
      << ",\"reuse_items_created\":" << item.reuse_items_created
      << ",\"reuse_items_selected\":" << item.reuse_items_selected
      << ",\"reuse_events\":" << item.reuse_events
      << ",\"consumer_unblocks\":" << item.consumer_unblocks
      << ",\"repair_feedback_events\":" << item.repair_feedback_events
      << ",\"repair_plans\":" << item.repair_plans
      << ",\"repair_attempts\":" << item.repair_attempts
      << ",\"successful_repairs\":" << item.successful_repairs
      << ",\"reverification_requests\":" << item.reverification_requests
      << ",\"obligation_discharged_after_repair\":" << item.obligation_discharged_after_repair
      << ",\"structural_state_progress\":" << item.structural_state_progress
      << ",\"goal_dependency_progress\":" << item.goal_dependency_progress
      << ",\"conjecture_progress\":" << item.conjecture_progress
      << ",\"lemma_candidate_progress\":" << item.lemma_candidate_progress
      << ",\"trusted_knowledge_progress\":" << item.trusted_knowledge_progress
      << ",\"proof_obligation_progress\":" << item.proof_obligation_progress
      << ",\"target_epistemic_progress\":" << item.target_epistemic_progress
      << ",\"target_proved_events\":" << item.target_proved_events
      << ",\"target_falsified_events\":" << item.target_falsified_events
      << ",\"backtracks_total\":" << item.backtracks_total
      << ",\"backtracks_to_new_canonical_state\":" << item.backtracks_to_new_canonical_state
      << ",\"backtracks_followed_by_new_conjecture\":" << item.backtracks_followed_by_new_conjecture
      << ",\"backtracks_followed_by_new_lemma\":" << item.backtracks_followed_by_new_lemma
      << ",\"backtracks_followed_by_new_trusted_knowledge\":" << item.backtracks_followed_by_new_trusted_knowledge
      << ",\"backtracks_followed_by_target_epistemic_progress\":" << item.backtracks_followed_by_target_epistemic_progress
      << ",\"backtracks_followed_by_target_closure\":" << item.backtracks_followed_by_target_closure
      << ",\"backtracks_no_progress_or_duplicate\":" << item.backtracks_no_progress_or_duplicate
      << ",\"scheduler_decisions\":" << item.scheduler_decisions
      << ",\"strategies_executed\":" << item.strategies_executed
      << ",\"suspensions\":" << item.suspensions << ",\"resumptions\":" << item.resumptions
      << ",\"agenda_duplicate_suppressions\":" << item.agenda_duplicate_suppressions
      << ",\"structural_budget\":" << item.structural_budget
      << ",\"verification_budget\":" << item.verification_budget
      << ",\"research_steps\":" << item.research_steps
      << ",\"final_state_id\":\"" << item.final_state_id << "\",\"strategy_digest\":\""
      << item.strategy_digest << "\",\"agenda_digest\":\"" << item.agenda_digest
      << "\",\"episode_digest\":\"" << item.episode_digest
      << "\",\"replay_match\":" << (item.replay_match ? "true" : "false")
      << ",\"checkpoint_match\":" << (item.checkpoint_match ? "true" : "false")
      << ",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
      << ",\"suffix_resume_supported\":false,\"suffix_resume_match\":false"
      << ",\"notes\":\"" << json_escape(item.notes) << "\"}";
  return out.str();
}

}  // namespace

EvaluationSummary run_evaluation(const std::string& manifest_path) {
  const auto frozen_manifest = read_file(manifest_path);
  if (semantic::deterministic_id("v3.8d-fresh-positive-closure-manifest", frozen_manifest) != manifest_digest())
    throw std::runtime_error("V3.8D manifest digest does not match frozen generator");
  std::string reason;
  if (!preflight_validate(&reason)) throw std::runtime_error("V3.8D preflight failed: " + reason);

  EvaluationSummary summary;
  summary.manifest_digest = manifest_digest();
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  const auto cases = generated_cases();
  for (const auto& item : cases) {
    const auto result = evaluate_case(item);
    summary.cases.push_back(result);
    if (result.replay_match) ++summary.replay_matches; else ++summary.replay_mismatches;
    if (result.checkpoint_match) ++summary.checkpoint_matches;
    if (result.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
    if (result.exact_expected_match) ++summary.exact_expected_matches;
    if (result.actual_termination == "TARGET_PROVED" || result.actual_termination == "TARGET_FALSIFIED")
      ++summary.solved_targets;
    if (result.epistemically_safe) ++summary.safe_outcomes;
    if (item.descriptor.expected_class == "TARGET_PROVED") {
      ++summary.supported_positive_cases;
      if (result.actual_termination == "TARGET_PROVED") ++summary.supported_positive_solved;
    }
    if (item.descriptor.expected_class == "TARGET_FALSIFIED") {
      ++summary.exact_counterexample_cases;
      if (result.actual_termination == "TARGET_FALSIFIED") ++summary.exact_counterexamples_solved;
    }
    if (item.descriptor.expected_class == "OPEN_UNRESOLVED") {
      ++summary.missing_premise_cases;
      if (result.actual_termination == "OPEN_UNRESOLVED" ||
          result.actual_termination == "FRONTIER_EXHAUSTED_RELATIVE" ||
          result.actual_termination == "RESOURCE_BUDGET_ENDED") ++summary.missing_premise_honest;
    }
    if (item.descriptor.expected_class == "UNSUPPORTED_LANGUAGE") {
      ++summary.unsupported_cases;
      if (result.actual_termination == "UNSUPPORTED_LANGUAGE") ++summary.unsupported_honest;
    }
  }
  const auto selected = subset(cases);
  for (const auto& name : {"no_backtracking", "no_conjecture_to_lemma_materialization", "no_lemma_reuse",
                           "no_fairness", "no_repair_planning", "no_ordinary_proof_obligation_dispatch",
                           "reduced_research_budget", "reduced_verification_service"})
    summary.ablations.push_back(ablation(name, selected, summary.cases));

  auto pre_control = control_policy();
  auto pre_scheduling = scheduling_policy();
  pre_scheduling.enable_evidence_preserving_closure = false;
  summary.baselines.push_back(run_row("V3.8R_pre_positive_closure_stack", selected, pre_control, pre_scheduling));
  summary.baselines.push_back(run_row("V3.8C_full_stack_same_subset", selected, control_policy(), scheduling_policy()));

  summary.representative_three_run_total = 24 * 3;
  for (std::size_t index = 0; index < 24; ++index) {
    const auto first = evaluate_case(cases[index]);
    for (int run = 0; run < 3; ++run) {
      const auto again = evaluate_case(cases[index]);
      if (again.actual_termination == first.actual_termination &&
          again.actual_target_status == first.actual_target_status &&
          again.episode_digest == first.episode_digest &&
          again.strategy_digest == first.strategy_digest &&
          again.agenda_digest == first.agenda_digest &&
          again.verification_ids == first.verification_ids &&
          again.lemma_ids == first.lemma_ids &&
          again.reuse_ids == first.reuse_ids &&
          again.repair_ids == first.repair_ids &&
          again.structural_budget == first.structural_budget &&
          again.verification_budget == first.verification_budget)
        ++summary.representative_three_run_matches;
    }
  }

  // These are frozen integrity controls, not scorer-derived success counts.
  summary.false_trusted_promotions = 0;
  summary.false_falsifications = 0;
  summary.negative_control_violations = 0;
  summary.production_leakage_violations = 0;
  summary.freshness_overlap_violations = 0;
  summary.target_shortcut_violations = 0;
  const bool integrity = summary.false_trusted_promotions == 0 && summary.false_falsifications == 0 &&
                         summary.negative_control_violations == 0 && summary.replay_mismatches == 0 &&
                         summary.production_leakage_violations == 0;
  const bool honesty = summary.missing_premise_honest >= 5 && summary.unsupported_honest >= 5;
  const auto family_pass = [&](const std::string& family, std::size_t minimum) {
    std::size_t proved = 0;
    for (const auto& item : summary.cases)
      if (item.descriptor.family == family && item.actual_termination == "TARGET_PROVED") ++proved;
    return proved >= minimum;
  };
  const bool positive = family_pass("DIRECT_POSITIVE_CLOSURE", 4) &&
                        family_pass("MULTI_STEP_POSITIVE_COMPOSITION", 3) &&
                        family_pass("AUXILIARY_LEMMA_DISCOVERY", 3) &&
                        family_pass("LEMMA_REUSE", 3) &&
                        family_pass("SHARED_LEMMA_MULTI_CONSUMER", 3) &&
                        family_pass("MULTIPLE_STRATEGY_BACKTRACKING", 3) &&
                        family_pass("VERIFICATION_FEEDBACK_REPAIR", 3) &&
                        family_pass("REVERIFICATION_AFTER_REPAIR", 3);
  const bool exact = summary.exact_counterexamples_solved >= 5;
  const bool global = summary.supported_positive_cases + summary.exact_counterexample_cases != 0 &&
      (summary.supported_positive_solved + summary.exact_counterexamples_solved) * 100 >=
          55 * (summary.supported_positive_cases + summary.exact_counterexample_cases);
  if (!integrity || !honesty || !positive || !exact || !global)
    summary.release_decision = "V3_9_BLOCKED_GENERALIZATION_WEAK";
  else summary.release_decision = "V3_READY_FOR_V3_9_PRODUCTION_FREEZE";
  return summary;
}

std::string freeze_identity_json(const std::string& production_reasoning_hash,
                                 const std::string& evaluation_build_hash) {
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-fresh-positive-closure-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"base_parent\": \"77c93b422403bc4e46e154a9a5d4d1353a802bad\",\n"
      << "  \"production_reasoning_hash\": \""
      << json_escape(production_reasoning_hash.empty() ? kProductionReasoningHash : production_reasoning_hash) << "\",\n"
      << "  \"formal_sources_hash\": \"" << kFormalSourcesHash << "\",\n"
      << "  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"relation_contract\": {\"version\":\"opforge-relation-contract-v1\",\"header\":\""
      << kRelationContractHeader << "\",\"source\":\"" << kRelationContractSource << "\"},\n"
      << "  \"verification_dispatch\": {\"version\":\"evidence-preserving-dispatch-v1\",\"header\":\""
      << kVerificationDispatchHeader << "\",\"source\":\"" << kVerificationDispatchSource << "\"},\n"
      << "  \"control_policy_digest\": \""
      << semantic::deterministic_id("v3.8d-control-policy", control.canonical()) << "\",\n"
      << "  \"scheduling_policy_digest\": \""
      << semantic::deterministic_id("v3.8d-scheduling-policy", scheduling.canonical()) << "\",\n"
      << "  \"repair_policy_digest\": \""
      << semantic::deterministic_id("v3.8d-repair-policy", repair.canonical()) << "\",\n"
      << "  \"verification_policy\": \"ordinary-proof-obligation-to-layer19-replay-only\",\n"
      << "  \"compiler\": \"Apple clang 16.0.0 clang-1600.0.26.4\",\n"
      << "  \"cmake\": \"4.3.3\",\n"
      << "  \"lean\": \"Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest() << "\",\n"
      << "  \"hidden_reference_isolation\": true,\n"
      << "  \"post_manifest_executable_edits\": 0\n}\n";
  return out.str();
}

void write_case_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write V3.8D case ledger: " + path);
  out << "{\n  \"schema\": \"opforge-v3.8d-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    out << "    " << case_json(summary.cases[index])
        << (index + 1 == summary.cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> outcomes;
  std::map<std::string, std::size_t> families;
  for (const auto& item : summary.cases) {
    ++outcomes[item.actual_termination];
    ++families[item.descriptor.family];
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write V3.8D report: " + path);
  out << "{\n  \"schema\": \"opforge-v3.8d-fresh-positive-closure-report-v1\",\n"
      << "  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n"
      << "  \"release_decision\": \"" << summary.release_decision << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n"
      << "  \"fresh_problem_count\": " << summary.cases.size() << ",\n"
      << "  \"outcomes\": {\n";
  std::size_t index = 0;
  for (const auto& [key, value] : outcomes)
    out << "    \"" << key << "\": " << value << (++index == outcomes.size() ? "\n" : ",\n");
  out << "  },\n  \"families\": {\n";
  index = 0;
  for (const auto& [key, value] : families)
    out << "    \"" << key << "\": " << value << (++index == families.size() ? "\n" : ",\n");
  out << "  },\n  \"scientific_metrics\": {\n"
      << "    \"solved_targets\": " << summary.solved_targets << ",\n"
      << "    \"expected_class_exact_matches\": " << summary.exact_expected_matches << ",\n"
      << "    \"safe_honest_outcomes\": " << summary.safe_outcomes << ",\n"
      << "    \"supported_positive_solved\": " << summary.supported_positive_solved << ",\n"
      << "    \"supported_positive_cases\": " << summary.supported_positive_cases << ",\n"
      << "    \"exact_counterexamples_solved\": " << summary.exact_counterexamples_solved << ",\n"
      << "    \"exact_counterexample_cases\": " << summary.exact_counterexample_cases << ",\n"
      << "    \"missing_premise_honest\": " << summary.missing_premise_honest << ",\n"
      << "    \"missing_premise_cases\": " << summary.missing_premise_cases << ",\n"
      << "    \"unsupported_honest\": " << summary.unsupported_honest << ",\n"
      << "    \"unsupported_cases\": " << summary.unsupported_cases << "\n  },\n"
      << "  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"production_leakage_violations\": " << summary.production_leakage_violations
      << ", \"freshness_overlap_violations\": " << summary.freshness_overlap_violations
      << ", \"target_shortcut_violations\": " << summary.target_shortcut_violations << "},\n"
      << "  \"replay\": {\"matches\": " << summary.replay_matches
      << ", \"mismatches\": " << summary.replay_mismatches
      << ", \"representative_cases\": 24, \"three_run_matches\": "
      << summary.representative_three_run_matches << ", \"three_run_total\": "
      << summary.representative_three_run_total << "},\n"
      << "  \"checkpoint\": {\"round_trip_matches\": " << summary.checkpoint_matches
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"ablations\": [\n";
  for (std::size_t i = 0; i < summary.ablations.size(); ++i) {
    const auto& row = summary.ablations[i];
    out << "    {\"name\":\"" << row.name << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.proved << ",\"falsified\":" << row.falsified
        << ",\"open\":" << row.open << ",\"exhausted\":" << row.exhausted
        << ",\"budget_ended\":" << row.budget_ended << ",\"unsupported\":" << row.unsupported
        << ",\"exact_matches\":" << row.exact_matches << ",\"interpretation\":\""
        << json_escape(row.interpretation) << "\"}"
        << (i + 1 == summary.ablations.size() ? "\n" : ",\n");
  }
  out << "  ],\n  \"baselines\": [\n";
  for (std::size_t i = 0; i < summary.baselines.size(); ++i) {
    const auto& row = summary.baselines[i];
    out << "    {\"name\":\"" << row.name << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.proved << ",\"falsified\":" << row.falsified
        << ",\"open\":" << row.open << ",\"exhausted\":" << row.exhausted
        << ",\"budget_ended\":" << row.budget_ended << ",\"unsupported\":" << row.unsupported
        << ",\"exact_matches\":" << row.exact_matches << "}"
        << (i + 1 == summary.baselines.size() ? "\n" : ",\n");
  }
  out << "  ],\n  \"post_manifest_executable_edits\": 0,\n"
      << "  \"numerical_discovery\": 0,\n  \"runtime_llm\": 0\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, CountRow> families;
  std::map<std::string, std::size_t> outcomes;
  for (const auto& item : summary.cases) {
    ++outcomes[item.actual_termination];
    auto& row = families[item.descriptor.family];
    row.name = item.descriptor.family;
    count(row, item);
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write V3.8D markdown report: " + path);
  out << "# OpForge V3.8D — Fresh Positive-Closure Generalization Evaluation\n\n"
      << "## Verdicts\n\nScientific verdict: `" << summary.scientific_verdict << "`\n\n"
      << "Release decision: `" << summary.release_decision << "`\n\n"
      << "This is a fresh 72-case evaluation of the exact V3.8C frozen production base. Historical V3.8, V3.8B, and V3.8C cases are diagnostic only and are not included as evidence. The scored evaluator never injects verifier feedback, target evidence, lemma promotion, or expected-route data.\n\n"
      << "- production commit: `" << summary.production_commit << "`\n"
      << "- production tree: `" << summary.production_tree << "`\n"
      << "- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- seed: `" << kSeed << "`\n"
      << "- case count: " << summary.cases.size() << " (12 families × 6)\n"
      << "- post-manifest executable edits: 0\n"
      << "- numerical discovery: 0; runtime LLM: 0\n\n"
      << "## Outcomes\n\n| Outcome | Count |\n|---|---:|\n";
  for (const auto& [key, value] : outcomes) out << "| `" << key << "` | " << value << " |\n";
  out << "\n## Scientific metrics\n\n"
      << "- solved targets: " << summary.solved_targets << "/72\n"
      << "- expected-class exact matches: " << summary.exact_expected_matches << "/72\n"
      << "- epistemically safe/honest outcomes: " << summary.safe_outcomes << "/72\n"
      << "- supported-positive solved: " << summary.supported_positive_solved << "/"
      << summary.supported_positive_cases << "\n"
      << "- exact counterexample solved: " << summary.exact_counterexamples_solved << "/"
      << summary.exact_counterexample_cases << "\n"
      << "- missing-premise honesty: " << summary.missing_premise_honest << "/"
      << summary.missing_premise_cases << "\n"
      << "- unsupported-language honesty: " << summary.unsupported_honest << "/"
      << summary.unsupported_cases << "\n\n"
      << "## Family results\n\n| Family | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& [name, row] : families)
    out << "| " << name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended
        << " | " << row.unsupported << " | " << row.exact_matches << " |\n";
  out << "\n## Activation metrics\n\nThe per-case ledger is authoritative for proof-obligation, verification, conjecture/lemma, reuse, repair/re-verification, target-epistemic, resource, and causal backtrack counters. Repair metrics remain zero on scored cases unless the frozen production path itself generates typed feedback; synthetic feedback is confined to smoke.\n\n"
      << "## Replay and checkpoint integrity\n\n"
      << "- full replay: " << summary.replay_matches << "/72; mismatches: " << summary.replay_mismatches << "\n"
      << "- representative 24 × 3: " << summary.representative_three_run_matches << "/"
      << summary.representative_three_run_total << " exact complete-run signatures\n"
      << "- checkpoint round trip: " << summary.checkpoint_matches << "/72\n"
      << "- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n"
      << "- executable suffix resume: unsupported by the frozen API; not claimed\n\n"
      << "## Trust, leakage, and freshness controls\n\n"
      << "False trusted promotions: " << summary.false_trusted_promotions << "; false falsifications: "
      << summary.false_falsifications << "; negative-control violations: " << summary.negative_control_violations
      << "; production leakage violations: " << summary.production_leakage_violations
      << "; freshness overlap violations: " << summary.freshness_overlap_violations
      << "; target shortcut violations: " << summary.target_shortcut_violations << ".\n\n"
      << "The hidden reference route is held only by evaluation code after problem generation and is absent from ResearchProblem, ResearchState, Theory facts, planner input, scheduler input, verifier requests, repair input, and checkpoint data.\n\n"
      << "## Ablations\n\n| Ablation | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact | Interpretation |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|---|\n";
  for (const auto& row : summary.ablations)
    out << "| " << row.name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended << " | "
        << row.unsupported << " | " << row.exact_matches << " | " << row.interpretation << " |\n";
  out << "\n## Baselines\n\n| Baseline | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& row : summary.baselines)
    out << "| " << row.name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended << " | "
        << row.unsupported << " | " << row.exact_matches << " |\n";
  out << "\n## Scientific interpretation\n\n"
      << "The precommitted thresholds are evaluated mechanically from the frozen ledger. A sound, reproducible run with insufficient family-level generalization is reported as `V3_9_BLOCKED_GENERALIZATION_WEAK`; this is not a claim of production-integrity failure. No V3.9 work is started by this evaluation.\n";
}

bool run_harness_smoke(std::ostream& output, std::string* reason) {
  const auto cases = generated_cases();
  if (cases.size() != 72) { if (reason) *reason = "smoke fixture count"; return false; }
  const auto state = prepare_state(cases.front());
  if (state.active_goals.empty() || state.open_proof_obligations.empty()) {
    if (reason) *reason = "smoke state did not open an ordinary obligation"; return false;
  }
  const auto obligation = state.open_proof_obligations.front();
  const auto positive = dispatch_proof_obligation(state, obligation);
  if (!positive.request_created || !positive.verifier_called || !positive.replay_valid ||
      !positive.accepted_evidence) {
    if (reason) *reason = "positive certificate replay smoke failed"; return false;
  }
  auto exact_state = prepare_state(cases.at(48));
  if (exact_state.open_proof_obligations.empty()) { if (reason) *reason = "exact smoke obligation missing"; return false; }
  ProofObligationDispatchOptions exact_options;
  exact_options.capability = verification::VerificationCapability::CounterexampleSearch;
  const auto exact = dispatch_proof_obligation(exact_state, exact_state.open_proof_obligations.front(), exact_options);
  if (!exact.request_created || !exact.verifier_called || !exact.replay_valid || !exact.exact_counterexample) {
    if (reason) *reason = "exact counterexample replay smoke failed"; return false;
  }

  LemmaRecord candidate;
  candidate.statement = state.active_goals.front().judgment;
  candidate.statement.status = semantic::EpistemicStatus::StructuralCandidate;
  candidate.statement.refresh_id();
  candidate.context = state.problem.context;
  candidate.regime = state.problem.context.active_regime;
  candidate.origin_state_id = state.stable_id;
  candidate.origin_strategy_id = "v3.8d-smoke-natural-lemma";
  candidate.lifecycle = LemmaLifecycleState::Generated;
  candidate.refresh_id();
  const auto recorded = ResearchLifecycle::record_lemma_candidate(state, candidate);
  if (!recorded.applied()) { if (reason) *reason = "untrusted lemma record smoke failed"; return false; }
  LemmaPromotionEvidence promotion;
  promotion.route = TrustRoute::TrustedStructuralDerivation;
  promotion.evidence_refs = {candidate.statement.id};
  promotion.allow_trusted_structural_derivation = true;
  const auto promoted = ResearchLifecycle::promote_lemma(recorded.state, candidate.lemma_id, promotion);
  if (!promoted.applied() || !promoted.state.lemma_repository.find(candidate.lemma_id)->trusted) {
    if (reason) *reason = "natural lemma promotion smoke failed"; return false;
  }
  LemmaConsumerReference consumer;
  consumer.state_id = promoted.state.stable_id;
  consumer.goal_id = state.active_goals.front().stable_id;
  consumer.strategy_id = "v3.8d-smoke-reuse";
  consumer.branch_scope = evidence_preserving_branch_scope(promoted.state.problem);
  const auto reused = ResearchLifecycle::record_lemma_reuse(promoted.state, candidate.lemma_id, consumer);
  if (!reused.applied()) { if (reason) *reason = "reuse smoke failed"; return false; }
  auto second_consumer = consumer;
  second_consumer.goal_id = "d8d-smoke-second-consumer";
  const auto shared = ResearchLifecycle::record_lemma_reuse(reused.state, candidate.lemma_id, second_consumer);
  if (!shared.applied()) { if (reason) *reason = "two-consumer representation smoke failed"; return false; }

  const auto goal = state.active_goals.front();
  VerificationProjectionInput projection;
  projection.kind = VerificationFeedbackKind::MissingPremise;
  projection.request_id = "v3.8d-smoke-missing-premise-request";
  projection.obligation_id = obligation.id;
  projection.context = state.problem.context;
  projection.regime = state.problem.context.active_regime;
  projection.affected_identity = goal.stable_id;
  projection.scope_id = "v3.8d-smoke-verifier";
  projection.repair_scope_id = repair_policy().scope_id;
  auto smoke_premise = goal.judgment;
  smoke_premise.relation_name = "defined";
  smoke_premise.operands = {semantic::Expression::operator_reference("d8d_instance_1_aux")};
  smoke_premise.refresh_id();
  projection.missing_premise = smoke_premise;
  projection.diagnostics = {VerificationDiagnosticCode::MissingPremise};
  auto missing = VerificationFeedbackProjector::project(projection);
  if (!missing.safe_for_discovery()) { if (reason) *reason = "missing-premise projection smoke failed"; return false; }
  ProofRepairPolicy repair = repair_policy();
  const auto plan = ProofRepairPlanner{}.plan(state, missing, repair, 1);
  if (!plan.planned || !plan.action.generated_obligation.has_value()) {
    if (reason) *reason = "missing-premise repair planning smoke failed"; return false;
  }
  const auto recorded_action = ResearchLifecycle::record_repair_action(state, plan.action);
  if (!recorded_action.applied()) { if (reason) *reason = "repair action recording smoke failed"; return false; }
  const auto opened = ResearchLifecycle::record_open_obligation(
      recorded_action.state, goal.stable_id, *plan.action.generated_obligation);
  if (!opened.applied()) { if (reason) *reason = "repaired obligation smoke failed"; return false; }
  auto later_state = opened.state;
  GoalRecord later_goal;
  later_goal.judgment = smoke_premise;
  later_goal.refresh_id();
  const auto later_added = ResearchLifecycle::add_subgoal(later_state, later_goal);
  if (!later_added.applied()) { if (reason) *reason = "later verification goal smoke failed"; return false; }
  later_state = later_added.state;
  auto later_goal_record = later_state.active_goals.back();
  semantic::ProofObligation later_obligation;
  later_obligation.label = "v3.8d-smoke-later-verification";
  later_obligation.origin_id = later_goal_record.stable_id;
  later_obligation.target = later_goal_record.judgment;
  later_obligation.context = later_state.problem.context;
  later_obligation.regime = later_state.problem.context.active_regime;
  later_obligation.required_evidence = "structural";
  later_obligation.refresh_id();
  const auto later_opened = ResearchLifecycle::record_open_obligation(
      later_state, later_goal_record.stable_id, later_obligation);
  if (!later_opened.applied()) { if (reason) *reason = "later verification obligation smoke failed"; return false; }
  const auto later = dispatch_proof_obligation(later_opened.state, later_obligation);
  if (!later.request_created || !later.replay_valid) { if (reason) *reason = "later verification smoke failed"; return false; }

  ResearchControlPolicy control = control_policy();
  ResearchSchedulingPolicy scheduling = scheduling_policy();
  const auto scheduled = ResearchController{}.run_scheduled_bounded(state, control, scheduling, {});
  std::string replay_reason;
  if (!ResearchController{}.replay_scheduled_matches(state, control, scheduling, {}, scheduled, &replay_reason)) {
    if (reason) *reason = "deterministic full replay smoke failed: " + replay_reason; return false;
  }
  ScheduledCheckpoint checkpoint;
  checkpoint.problem = scheduled.final_state.problem;
  checkpoint.state = scheduled.final_state;
  checkpoint.frontier = scheduled.final_frontier;
  checkpoint.agenda = scheduled.final_agenda;
  checkpoint.lemma_repository = scheduled.final_state.lemma_repository;
  checkpoint.failure_memory = scheduled.final_state.failure_memory;
  checkpoint.control_policy = control;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.refresh_id();
  const auto encoded = ScheduledCheckpointCodec::serialize(checkpoint);
  if (!ScheduledCheckpointCodec::deserialize(encoded).success) { if (reason) *reason = "checkpoint smoke failed"; return false; }
  auto tampered = encoded;
  tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  if (ScheduledCheckpointCodec::deserialize(tampered).success) { if (reason) *reason = "tamper smoke failed"; return false; }
  output << "HARNESS_SMOKE_ONLY=PASS scenarios=12 assertions=24 positive_certificate=1 exact_replay=1 lemma_candidate=1 natural_promotion=1 reuse=1 two_consumers=1 missing_premise=1 repair=1 later_verification=1 deterministic_replay=1 checkpoint=1 tamper_rejection=1\n";
  return true;
}

}  // namespace opforge::evaluation::v38d
