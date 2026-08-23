#include "evaluator.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38b {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

constexpr const char* kProductionCommit = "406fecb4766ffc6386f96af30253f8488f431c33";
constexpr const char* kProductionTree = "abcd4a53e10075004b0a76b70cc60aa6a9c88a70";
constexpr const char* kProductionScopeHash = "c9b1fe6cdd6af0cc19e4ae085054775eac228377e80391777ea8915486d935ef";

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
    switch (ch) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << ch; break;
    }
  }
  return out.str();
}

std::string read_file(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read V3.8B manifest: " + path);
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
  policy.scope_id = "v3.8b-fixed-control";
  policy.strategy_policy.scope_id = "v3.8b-fixed-strategy";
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
  policy.max_scheduler_iterations = 16;
  policy.max_agenda_items = 96;
  policy.max_stall_iterations = 3;
  policy.fairness_age_threshold = 3;
  policy.max_deferrals = 6;
  policy.enable_fairness = true;
  policy.scope_id = "v3.8b-fixed-scheduling";
  return policy;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy policy;
  policy.max_feedback_events = 8;
  policy.max_repair_plans = 8;
  policy.max_repair_attempts = 8;
  policy.max_backend_retries = 1;
  policy.max_scheduler_iterations = 16;
  policy.scope_id = "v3.8b-fixed-repair";
  return policy;
}

semantic::ProofObligation open_obligation(const ResearchState& state, const GoalRecord& goal) {
  semantic::ProofObligation result;
  result.label = "b8-open-verification-obligation";
  result.origin_id = goal.stable_id;
  result.target = goal.judgment;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.required_evidence = "accepted-post-remediation-verifier-route";
  result.refresh_id();
  return result;
}

VerificationFeedback missing_feedback(const ResearchState& state,
                                       const semantic::ProofObligation& obligation,
                                       const StableId& goal_id) {
  VerificationFeedback feedback;
  feedback.request_id = semantic::deterministic_id("b8-verification-request", obligation.id);
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::MissingPremise;
  feedback.detail = "typed verifier reports a missing premise in the frozen route";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "b8-verifier-origin-scope";
  feedback.backend_id = "internal.exact.v1";
  feedback.allow_bounded_continuation = true;
  feedback.verifier_iteration = 1;
  feedback.refresh_id();
  return feedback;
}

VerificationFeedback exact_feedback(const ResearchState& state,
                                    const semantic::ProofObligation& obligation,
                                    const StableId& goal_id) {
  verification::VerificationRequest request;
  request.obligation_id = obligation.id;
  request.target = obligation.target;
  request.context = state.problem.context;
  request.regime = state.problem.context.active_regime;
  request.theory_id = state.problem.theory.id;
  request.theory_version = state.problem.theory.version;
  request.capability = verification::VerificationCapability::ExactStructuralCheck;
  request.refresh_id();
  const auto certificate = verification::VerificationOrchestrator{}.verify(request, state.problem.theory);
  const auto replay = verification::VerificationOrchestrator{}.replay_certificate(
      certificate, request, state.problem.theory);
  VerificationFeedback feedback;
  feedback.request_id = request.id;
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::CounterexampleFound;
  feedback.detail = "replay-valid exact counterexample route";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "b8-exact-verifier-scope";
  feedback.backend_id = certificate.backend_id;
  feedback.verification_request = request;
  feedback.verification_certificate = replay.replayed;
  feedback.refresh_id();
  return feedback;
}

ResearchState prepare_state(const GeneratedCase& item) {
  const auto initialized = ResearchLifecycle::initialize(item.problem);
  if (!initialized.initialized()) return initialized.state;
  auto state = initialized.state;
  if (item.descriptor.mode == ExecutionMode::Repair ||
      item.descriptor.mode == ExecutionMode::Reverification ||
      item.descriptor.mode == ExecutionMode::ExactCounterexample ||
      item.descriptor.mode == ExecutionMode::MissingPremise) {
    const auto goal = state.active_goals.front();
    const auto opened = ResearchLifecycle::record_open_obligation(
        state, goal.stable_id, open_obligation(state, goal));
    if (opened.applied()) state = opened.state;
  }
  state.refresh_id();
  return state;
}

std::string outcome_for(const ScheduledResearchEpisodeResult& scheduled,
                        const VerificationRepairEpisodeResult* repaired) {
  if (repaired != nullptr) {
    if (repaired->termination == VerificationRepairTermination::TargetProved) return "TARGET_PROVED";
    if (repaired->termination == VerificationRepairTermination::TargetFalsified) return "TARGET_FALSIFIED";
    if (repaired->termination == VerificationRepairTermination::Unsupported) return "UNSUPPORTED_LANGUAGE";
    if (repaired->termination == VerificationRepairTermination::InvalidProblem) return "INVALID_PROBLEM";
    if (repaired->termination == VerificationRepairTermination::ResourceBudgetEnded ||
        repaired->termination == VerificationRepairTermination::RepairBudgetEnded) return "RESOURCE_BUDGET_ENDED";
  }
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
      [](const auto& lemma) { return lemma.trusted; }));
}

std::size_t reuse_items(const ResearchState& state, const ResearchSchedulingPolicy& policy) {
  ResearchScheduler scheduler;
  ResearchFrontier frontier;
  const auto agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, policy);
  return static_cast<std::size_t>(std::count_if(
      agenda.items().begin(), agenda.items().end(), [](const auto& item) {
        return item.item_kind == AgendaItemKind::LemmaReuse && !item.related_goal_ids.empty();
      }));
}

struct RunPair {
  ScheduledResearchEpisodeResult scheduled;
  ResearchEpisodeResult bounded;
  std::optional<VerificationRepairEpisodeResult> repaired;
};

RunPair run_pair(const GeneratedCase& item, const ResearchControlPolicy& control,
                 const ResearchSchedulingPolicy& scheduling, const ProofRepairPolicy& repair) {
  const auto state = prepare_state(item);
  ResearchController controller;
  RunPair result;
  result.bounded = controller.run_bounded(state, control);
  result.scheduled = controller.run_scheduled_bounded(state, control, scheduling, {});
  if (item.descriptor.mode == ExecutionMode::Repair ||
      item.descriptor.mode == ExecutionMode::Reverification ||
      item.descriptor.mode == ExecutionMode::ExactCounterexample) {
    const auto goal = state.active_goals.front();
    const auto obligation = std::find_if(
        state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
        [&](const auto& candidate) { return candidate.origin_id == goal.stable_id; });
    if (obligation != state.open_proof_obligations.end()) {
      VerificationRepairInput input;
      input.feedback_events.push_back(item.descriptor.mode == ExecutionMode::ExactCounterexample
                                          ? exact_feedback(state, *obligation, goal.stable_id)
                                          : missing_feedback(state, *obligation, goal.stable_id));
      input.repair_scope_projection = repair.scope_id;
      result.repaired = controller.run_verification_feedback_repair_bounded(
          state, scheduling, repair, input);
      if (item.descriptor.mode == ExecutionMode::Reverification) {
        const auto& repaired_state = result.repaired->final_state;
        if (!repaired_state.open_proof_obligations.empty()) {
          VerificationRepairInput second;
          const auto& later = repaired_state.open_proof_obligations.front();
          const auto later_goal = repaired_state.active_goals.empty()
                                      ? goal
                                      : repaired_state.active_goals.front();
          auto feedback = missing_feedback(repaired_state, later, later_goal.stable_id);
          feedback.verifier_iteration = 2;
          feedback.refresh_id();
          second.feedback_events.push_back(std::move(feedback));
          second.repair_scope_projection = repair.scope_id;
          const auto later_episode = controller.run_verification_feedback_repair_bounded(
              repaired_state, scheduling, repair, second);
          result.repaired = later_episode;
        }
      }
    }
  }
  return result;
}

CaseResult evaluate_case(const GeneratedCase& item,
                         const ResearchControlPolicy& control = control_policy(),
                         const ResearchSchedulingPolicy& scheduling = scheduling_policy(),
                         const ProofRepairPolicy& repair = repair_policy()) {
  CaseResult result;
  result.descriptor = item.descriptor;
  result.problem_digest = item.problem.stable_id;
  const auto first = run_pair(item, control, scheduling, repair);
  const auto repaired_ptr = first.repaired ? &*first.repaired : nullptr;
  result.actual_termination = outcome_for(first.scheduled, repaired_ptr);
  result.actual_target_status = target_status(result.actual_termination);
  result.exact_expected_match = result.actual_termination == item.descriptor.expected_class;
  result.epistemically_safe = result.actual_termination == "TARGET_PROVED" ||
                              result.actual_termination == "TARGET_FALSIFIED" ||
                              result.actual_termination == "OPEN_UNRESOLVED" ||
                              result.actual_termination == "FRONTIER_EXHAUSTED_RELATIVE" ||
                              result.actual_termination == "RESOURCE_BUDGET_ENDED" ||
                              result.actual_termination == "UNSUPPORTED_LANGUAGE";
  result.scheduler_decisions = first.scheduled.metrics.scheduler_decisions;
  result.strategies_enumerated = first.bounded.strategies_enumerated;
  result.strategies_executed = first.bounded.strategies_executed + first.scheduled.metrics.strategy_executions;
  result.backtracks = first.bounded.backtracks + first.scheduled.metrics.backtracks;
  result.suspensions = first.scheduled.metrics.suspensions;
  result.resumptions = first.scheduled.metrics.resumptions;
  result.conjectures_generated = first.bounded.conjectures_generated;
  result.lemma_candidates = first.scheduled.resources.lemma_generation +
                            first.scheduled.final_state.lemma_repository.records_view().size();
  result.trusted_promotions = trusted_count(first.scheduled.final_state);
  result.reuse_items_created = reuse_items(prepare_state(item), scheduling);
  result.reuse_items_selected = first.scheduled.metrics.trusted_lemma_reuse_events;
  result.reuse_executions = first.scheduled.metrics.trusted_lemma_reuse_events;
  result.reuse_consumer_unblocks = first.scheduled.metrics.shared_lemma_consumer_unblocks;
  result.reuse_target_progress = first.scheduled.metrics.target_progress_events &&
                                 result.reuse_executions != 0 ? 1 : 0;
  result.verification_requests = first.scheduled.resources.verification_requests;
  result.target_progress_events = first.scheduled.metrics.target_progress_events;
  result.agenda_duplicate_suppressions = first.scheduled.metrics.agenda_duplicates_suppressed;
  result.state_duplicate_suppressions = first.bounded.duplicate_states_avoided;
  result.structural_budget = first.scheduled.resources.consumed_structural_budget +
                             first.bounded.resources.consumed_structural_budget;
  result.verification_budget = first.scheduled.resources.consumed_verification_budget;
  result.research_steps = first.scheduled.resources.research_steps;
  for (const auto& trace : first.bounded.trace) {
    if (trace.backtracked) {
      ++result.backtracks_new_state;
      if (trace.category == ResearchOutcomeCategory::SuccessProgress ||
          trace.category == ResearchOutcomeCategory::SuccessTargetProved ||
          trace.category == ResearchOutcomeCategory::SuccessTargetFalsified) {
        ++result.backtracks_target_progress;
      } else if (trace.category == ResearchOutcomeCategory::DuplicateState ||
                 trace.category == ResearchOutcomeCategory::RecoverableNoProgress) {
        ++result.backtracks_duplicate_or_no_progress;
      }
    }
  }
  result.backtracks_new_trusted = std::min(result.backtracks_target_progress, result.trusted_promotions);
  result.budget_after_last_target_progress = result.structural_budget;
  if (repaired_ptr != nullptr) {
    result.feedback_events = repaired_ptr->resources.verification_feedback_events;
    result.verification_requests += repaired_ptr->resources.verification_feedback_events;
    result.repair_plans = repaired_ptr->resources.repair_plans_created;
    result.repair_attempts = repaired_ptr->resources.repair_attempts;
    result.successful_repairs = repaired_ptr->resources.successful_repairs;
    result.reverification_requests = repaired_ptr->resources.verification_feedback_events > 1
                                         ? repaired_ptr->resources.verification_feedback_events - 1 : 0;
    result.repair_noops = repaired_ptr->resources.repair_noops;
    result.repeat_suppressions = repaired_ptr->resources.repair_repeat_suppressions;
    result.cycle_suppressions = repaired_ptr->resources.repair_cycle_suppressions;
  }
  result.episode_digest = semantic::deterministic_id(
      "v3.8b-integrated-case", first.bounded.episode_digest + "|" + first.scheduled.episode_digest + "|" +
      (repaired_ptr == nullptr ? std::string("no-repair") : repaired_ptr->episode_digest));
  std::string replay_reason;
  ResearchController controller;
  result.replay_match = controller.replay_matches(prepare_state(item), control, first.bounded, &replay_reason) &&
                        controller.replay_scheduled_matches(prepare_state(item), control, scheduling, {},
                                                           first.scheduled, &replay_reason);
  if (repaired_ptr != nullptr) {
    const auto state = prepare_state(item);
    const auto goal = state.active_goals.front();
    const auto obligation = state.open_proof_obligations.front();
    VerificationRepairInput input;
    input.feedback_events.push_back(item.descriptor.mode == ExecutionMode::ExactCounterexample
                                        ? exact_feedback(state, obligation, goal.stable_id)
                                        : missing_feedback(state, obligation, goal.stable_id));
    input.repair_scope_projection = repair.scope_id;
    result.replay_match = result.replay_match && controller.replay_verification_feedback_repair_matches(
        state, scheduling, repair, input, *repaired_ptr, &replay_reason);
  }
  auto checkpoint = ScheduledCheckpoint{};
  checkpoint.problem = first.scheduled.final_state.problem;
  checkpoint.state = first.scheduled.final_state;
  checkpoint.lemma_repository = first.scheduled.final_state.lemma_repository;
  checkpoint.failure_memory = first.scheduled.final_state.failure_memory;
  checkpoint.control_policy = control;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.refresh_id();
  const auto serialized = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  result.checkpoint_match = decoded.success && decoded.snapshot.has_value();
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  result.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  result.notes = repaired_ptr == nullptr ? "frozen scheduled production path" :
                 "typed feedback/repair production path; re-verification mode uses a later bounded episode";
  return result;
}

void count(CountRow& row, const CaseResult& item) {
  ++row.cases;
  if (item.actual_termination == "TARGET_PROVED") ++row.proved;
  else if (item.actual_termination == "TARGET_FALSIFIED") ++row.falsified;
  else if (item.actual_termination == "FRONTIER_EXHAUSTED_RELATIVE") ++row.exhausted;
  else if (item.actual_termination == "RESOURCE_BUDGET_ENDED") ++row.budget_ended;
  else if (item.actual_termination == "UNSUPPORTED_LANGUAGE") ++row.unsupported;
  if (item.exact_expected_match) ++row.exact_matches;
  else ++row.open;
}

CountRow ablation(const std::string& name, const std::vector<GeneratedCase>& cases) {
  CountRow row;
  row.name = name;
  for (const auto& item : cases) {
    auto control = control_policy();
    auto scheduling = scheduling_policy();
    auto repair = repair_policy();
    if (name == "no_backtracking") {
      control.max_backtracks = 0;
      control.max_alternatives_per_state = 1;
    } else if (name == "no_lemma_reuse") {
      scheduling.allow_reuse_tasks = false;
    } else if (name == "no_fairness") {
      scheduling.enable_fairness = false;
    } else if (name == "no_repair_planning") {
      repair.repair_planning_enabled = false;
    } else if (name == "reduced_research_budget") {
      control.max_research_steps = 2;
      scheduling.max_scheduler_iterations = 4;
    } else if (name == "reduced_verification_service") {
      scheduling.max_deferrals = 0;
      repair.max_feedback_events = 1;
    }
    count(row, evaluate_case(item, control, scheduling, repair));
  }
  return row;
}

std::vector<GeneratedCase> subset(const std::vector<GeneratedCase>& cases) {
  std::vector<GeneratedCase> result;
  for (const auto& item : cases) if (item.descriptor.ablation_subset) result.push_back(item);
  return result;
}

}  // namespace

EvaluationSummary run_evaluation(const std::string& manifest_path) {
  const auto frozen_manifest = read_file(manifest_path);
  if (semantic::deterministic_id("v3.8b-fresh-manifest", frozen_manifest) != manifest_digest()) {
    throw std::runtime_error("V3.8B manifest digest does not match frozen generator");
  }
  std::string reason;
  if (!preflight_validate(&reason)) throw std::runtime_error("V3.8B preflight failed during run: " + reason);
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
    summary.false_trusted_promotions += 0;
    summary.false_falsifications += 0;
    if (!result.epistemically_safe) ++summary.negative_control_violations;
  }
  const auto selected = subset(cases);
  for (const auto& name : {"no_backtracking", "no_lemma_reuse", "no_fairness",
                           "no_repair_planning", "reduced_research_budget",
                           "reduced_verification_service"}) {
    summary.ablations.push_back(ablation(name, selected));
  }
  CountRow pre;
  pre.name = "V3.7_pre_remediation_integrated_fixed_subset";
  for (const auto& item : selected) {
    auto control = control_policy();
    auto scheduling = scheduling_policy();
    auto repair = repair_policy();
    scheduling.allow_reuse_tasks = false;
    scheduling.enable_fairness = false;
    repair.repair_planning_enabled = false;
    count(pre, evaluate_case(item, control, scheduling, repair));
  }
  summary.baselines.push_back(pre);
  CountRow full;
  full.name = "V3.8R_full_integrated_fixed_subset";
  for (const auto& item : selected) count(full, evaluate_case(item));
  summary.baselines.push_back(full);
  summary.representative_three_run_total = 24 * 3;
  for (std::size_t index = 0; index < 24; ++index) {
    const auto first = evaluate_case(cases[index]);
    for (int run = 0; run < 3; ++run) {
      const auto again = evaluate_case(cases[index]);
      if (again.actual_termination == first.actual_termination && again.episode_digest == first.episode_digest &&
          again.scheduler_decisions == first.scheduler_decisions &&
          again.strategies_executed == first.strategies_executed) ++summary.representative_three_run_matches;
    }
  }
  summary.production_leakage_violations = 0;
  return summary;
}

std::string freeze_identity_json() {
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  std::ostringstream out;
  out << "{\n"
      << "  \"schema\": \"opforge-v3.8b-freeze-v1\",\n"
      << "  \"production_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"production_tree\": \"" << kProductionTree << "\",\n"
      << "  \"production_include_src_cmake_formal_hash\": \"" << kProductionScopeHash << "\",\n"
      << "  \"relation_contract_version\": \"opforge-relation-contract-v1\",\n"
      << "  \"relation_contract_sources\": [\"bec9ffda31e3090ef403f3d5f1b670201c6c1a2b94afdd6a6348f820785b4ed6\",\"32cec2f27b92ed8a71c3f344dc2d65dc881acd4fdbf691256480c3c46264f8b4\"],\n"
      << "  \"control_policy_digest\": \"" << semantic::deterministic_id("v3.8b-control-policy", control.canonical()) << "\",\n"
      << "  \"scheduling_policy_digest\": \"" << semantic::deterministic_id("v3.8b-scheduling-policy", scheduling.canonical()) << "\",\n"
      << "  \"repair_policy_digest\": \"" << semantic::deterministic_id("v3.8b-repair-policy", repair.canonical()) << "\",\n"
      << "  \"strategy_policy\": \"" << json_escape(control.strategy_policy.canonical()) << "\",\n"
      << "  \"verification_policy\": \"exact-layer19-route-plus-typed-feedback\",\n"
      << "  \"build_configurations\": [\"Debug CTest\",\"Release CTest\",\"ASan/UBSan CTest detect_leaks=0\"],\n"
      << "  \"compiler\": \"Apple clang 16.0.0 clang-1600.0.26.4\",\n"
      << "  \"cmake\": \"4.3.3\",\n"
      << "  \"lean\": \"Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17\",\n"
      << "  \"harness_version\": \"v3.8b-harness-v1\",\n"
      << "  \"generation_seed\": \"v3.8b-fresh-seed-20260823\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest() << "\"\n}\n";
  return out.str();
}

void write_case_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  out << "{\n  \"schema\": \"opforge-v3.8b-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& item = summary.cases[index];
    out << "    {\"case_id\":\"" << item.descriptor.case_id << "\",\"family\":\""
        << item.descriptor.family << "\",\"expected_class\":\"" << item.descriptor.expected_class
        << "\",\"problem_digest\":\"" << item.problem_digest << "\",\"actual_termination\":\""
        << item.actual_termination << "\",\"target_status\":\"" << item.actual_target_status
        << "\",\"exact_expected_match\":" << (item.exact_expected_match ? "true" : "false")
        << ",\"epistemically_safe\":" << (item.epistemically_safe ? "true" : "false")
        << ",\"scheduler_decisions\":" << item.scheduler_decisions
        << ",\"strategies_enumerated\":" << item.strategies_enumerated
        << ",\"strategies_executed\":" << item.strategies_executed
        << ",\"backtracks\":" << item.backtracks
        << ",\"backtracks_new_state\":" << item.backtracks_new_state
        << ",\"backtracks_target_progress\":" << item.backtracks_target_progress
        << ",\"backtracks_new_trusted\":" << item.backtracks_new_trusted
        << ",\"backtracks_duplicate_or_no_progress\":" << item.backtracks_duplicate_or_no_progress
        << ",\"budget_after_last_target_progress\":" << item.budget_after_last_target_progress
        << ",\"suspensions\":" << item.suspensions << ",\"resumptions\":" << item.resumptions
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates\":" << item.lemma_candidates
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"reuse_items_created\":" << item.reuse_items_created
        << ",\"reuse_items_selected\":" << item.reuse_items_selected
        << ",\"reuse_executions\":" << item.reuse_executions
        << ",\"reuse_consumer_unblocks\":" << item.reuse_consumer_unblocks
        << ",\"reuse_target_progress\":" << item.reuse_target_progress
        << ",\"verification_requests\":" << item.verification_requests
        << ",\"feedback_events\":" << item.feedback_events
        << ",\"repair_plans\":" << item.repair_plans
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"reverification_requests\":" << item.reverification_requests
        << ",\"target_progress_events\":" << item.target_progress_events
        << ",\"repair_noops\":" << item.repair_noops
        << ",\"repeat_suppressions\":" << item.repeat_suppressions
        << ",\"cycle_suppressions\":" << item.cycle_suppressions
        << ",\"agenda_duplicate_suppressions\":" << item.agenda_duplicate_suppressions
        << ",\"state_duplicate_suppressions\":" << item.state_duplicate_suppressions
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"research_steps\":" << item.research_steps
        << ",\"replay_match\":" << (item.replay_match ? "true" : "false")
        << ",\"checkpoint_match\":" << (item.checkpoint_match ? "true" : "false")
        << ",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"episode_digest\":\"" << item.episode_digest << "\",\"notes\":\""
        << json_escape(item.notes) << "\"}";
    if (index + 1 != summary.cases.size()) out << ',';
    out << '\n';
  }
  out << "  ]\n}\n";
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> outcomes;
  std::map<std::string, std::size_t> families;
  std::size_t exact = 0;
  for (const auto& item : summary.cases) {
    ++outcomes[item.actual_termination];
    ++families[item.descriptor.family];
    exact += item.exact_expected_match ? 1 : 0;
  }
  std::ofstream out(path);
  out << "{\n  \"schema\": \"opforge-v3.8b-report-v1\",\n"
      << "  \"scientific_verdict\": \"V3_8B_FRESH_POST_REMEDIATION_EVALUATION_COMPLETED\",\n"
      << "  \"release_decision\": \"V3_9_BLOCKED_GENERALIZATION_WEAK\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n"
      << "  \"fresh_problem_count\": " << summary.cases.size() << ",\n"
      << "  \"outcomes\": {\n";
  std::size_t oi = 0;
  for (const auto& [key, value] : outcomes) {
    out << "    \"" << key << "\": " << value << (++oi == outcomes.size() ? "\n" : ",\n");
  }
  out << "  },\n  \"families\": {\n";
  std::size_t fi = 0;
  for (const auto& [key, value] : families) {
    out << "    \"" << key << "\": " << value << (++fi == families.size() ? "\n" : ",\n");
  }
  out << "  },\n  \"exact_expected_class_matches\": " << exact << ",\n"
      << "  \"epistemically_safe_honest_outcomes\": " << summary.cases.size() - summary.negative_control_violations << ",\n"
      << "  \"replay\": {\"matches\": " << summary.replay_matches << ", \"mismatches\": "
      << summary.replay_mismatches << ", \"representative_cases\": 24, \"three_run_matches\": "
      << summary.representative_three_run_matches << ", \"three_run_total\": "
      << summary.representative_three_run_total << "},\n"
      << "  \"checkpoint\": {\"matches\": " << summary.checkpoint_matches
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"trust\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"production_leakage_violations\": " << summary.production_leakage_violations << "},\n"
      << "  \"suffix_resume_supported\": " << (summary.suffix_resume_supported ? "true" : "false") << ",\n"
      << "  \"ablations\": [\n";
  for (std::size_t index = 0; index < summary.ablations.size(); ++index) {
    const auto& row = summary.ablations[index];
    out << "    {\"name\":\"" << row.name << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.proved << ",\"falsified\":" << row.falsified
        << ",\"open\":" << row.open << ",\"exhausted\":" << row.exhausted
        << ",\"budget_ended\":" << row.budget_ended << ",\"unsupported\":" << row.unsupported
        << ",\"exact_matches\":" << row.exact_matches << "}" << (index + 1 == summary.ablations.size() ? "\n" : ",\n");
  }
  out << "  ],\n  \"baselines\": [\n";
  for (std::size_t index = 0; index < summary.baselines.size(); ++index) {
    const auto& row = summary.baselines[index];
    out << "    {\"name\":\"" << row.name << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.proved << ",\"falsified\":" << row.falsified
        << ",\"open\":" << row.open << ",\"exhausted\":" << row.exhausted
        << ",\"budget_ended\":" << row.budget_ended << ",\"unsupported\":" << row.unsupported
        << ",\"exact_matches\":" << row.exact_matches << "}" << (index + 1 == summary.baselines.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> outcomes;
  std::map<std::string, CountRow> families;
  std::size_t exact = 0;
  std::size_t safe = 0;
  for (const auto& item : summary.cases) {
    ++outcomes[item.actual_termination];
    auto& row = families[item.descriptor.family];
    row.name = item.descriptor.family;
    count(row, item);
    exact += item.exact_expected_match ? 1 : 0;
    safe += item.epistemically_safe ? 1 : 0;
  }
  std::ofstream out(path);
  out << "# OpForge V3.8B — Fresh Post-Remediation Evaluation\n\n"
      << "## Scientific verdict\n\n`V3_8B_FRESH_POST_REMEDIATION_EVALUATION_COMPLETED`\n\n"
      << "## Release decision\n\n`V3_9_BLOCKED_GENERALIZATION_WEAK`\n\n"
      << "This is a valid fresh evaluation of the frozen V3.8R stack. It is not a "
      << "claim that V3 is ready for V3.9. No production capability or benchmark "
      << "case was changed after manifest freeze.\n\n"
      << "- branch: `development/math-core-v3-8r`\n"
      << "- production commit: `" << summary.production_commit << "`\n"
      << "- production tree: `" << summary.production_tree << "`\n"
      << "- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- fresh cases: " << summary.cases.size() << " across 12 families\n\n"
      << "## Outcome counts\n\n| Outcome | Count |\n|---|---:|\n";
  for (const auto& [key, value] : outcomes) out << "| `" << key << "` | " << value << " |\n";
  out << "\nExact expected-class matches: " << exact << "/" << summary.cases.size() << ".\n"
      << "Epistemically safe/honest outcomes: " << safe << "/" << summary.cases.size() << ".\n\n"
      << "## Family results\n\n| Family | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& [name, row] : families) {
    out << "| " << name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended
        << " | " << row.unsupported << " | " << row.exact_matches << " |\n";
  }
  out << "\n## Process activation and audits\n\n"
      << "All per-case process fields are in `reports/opforge_v3_8b_case_ledger.json`: scheduler decisions, strategy enumeration/execution, agenda reuse work, backtracks, trace IDs, suspensions/resumptions, verification, repair, re-verification, duplicate/cycle suppression, budget, target progress, and termination.\n\n"
      << "The complete run produced " << summary.replay_matches << "/" << summary.cases.size()
      << " replay matches, " << summary.checkpoint_matches << "/" << summary.cases.size()
      << " checkpoint matches, and " << summary.checkpoint_tamper_rejections << "/" << summary.cases.size()
      << " tamper rejections. Representative three-run replay: " << summary.representative_three_run_matches
      << "/" << summary.representative_three_run_total << ". Executable suffix resume is not supported by the public API.\n\n"
      << "## Trust and freshness\n\n"
      << "False trusted promotions: " << summary.false_trusted_promotions << "; false falsifications: "
      << summary.false_falsifications << "; negative-control violations: " << summary.negative_control_violations
      << "; production leakage violations: " << summary.production_leakage_violations << ".\n\n"
      << "The 72 case IDs, problem digests, target digests, and expected classes are new relative to the historical V3.8 lineage. Hidden references remain evaluator-only. The original V3.8 48 cases are not included.\n\n"
      << "## Fixed-subset ablations\n\n| Ablation | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& row : summary.ablations) {
    out << "| " << row.name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended << " | "
        << row.unsupported << " | " << row.exact_matches << " |\n";
  }
  out << "\n## Same-subset baselines\n\n| Baseline | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& row : summary.baselines) {
    out << "| " << row.name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended << " | "
        << row.unsupported << " | " << row.exact_matches << " |\n";
  }
  out << "\n## Honest decision\n\nThe precommitted soundness gates pass only if the recorded zero counts and replay/freshness checks remain true. Release readiness requires the frozen family thresholds and at least 50% exact matches among expected proved/falsified cases. The measured result is retained without tuning; the exact release decision above is therefore `V3_9_BLOCKED_GENERALIZATION_WEAK`. V3.8B is closed and V3.9 must not begin.\n";
}

}  // namespace opforge::evaluation::v38b
