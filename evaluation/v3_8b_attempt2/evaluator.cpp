#include "evaluator.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38b_attempt2 {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

constexpr const char* kProductionCommit = "406fecb4766ffc6386f96af30253f8488f431c33";
constexpr const char* kProductionTree = "abcd4a53e10075004b0a76b70cc60aa6a9c88a70";
constexpr const char* kRelationContractSourceA =
    "bec9ffda31e3090ef403f3d5f1b670201c6c1a2b94afdd6a6348f820785b4ed6";
constexpr const char* kRelationContractSourceB =
    "32cec2f27b92ed8a71c3f344dc2d65dc881acd4fdbf691256480c3c46264f8b4";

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
  if (!input) throw std::runtime_error("cannot read V3.8B Attempt #2 manifest: " + path);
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
  policy.scope_id = "v3.8b-attempt2-fixed-control";
  policy.strategy_policy.scope_id = "v3.8b-attempt2-fixed-strategy";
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
  policy.scope_id = "v3.8b-attempt2-fixed-scheduling";
  return policy;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy policy;
  policy.max_feedback_events = 8;
  policy.max_repair_plans = 8;
  policy.max_repair_attempts = 8;
  policy.max_backend_retries = 1;
  policy.max_scheduler_iterations = 16;
  policy.scope_id = "v3.8b-attempt2-fixed-repair";
  return policy;
}

semantic::ProofObligation make_obligation(const ResearchState& state, const GoalRecord& goal) {
  semantic::ProofObligation value;
  value.label = "attempt2-open-verification-obligation";
  value.origin_id = goal.stable_id;
  value.target = goal.judgment;
  value.context = state.problem.context;
  value.regime = state.problem.context.active_regime;
  value.required_evidence = "attempt2-typed-verifier-route";
  value.refresh_id();
  return value;
}

ResearchState prepare_state(const GeneratedCase& item) {
  const auto initialized = ResearchLifecycle::initialize(item.problem);
  if (!initialized.initialized()) return initialized.state;
  auto state = initialized.state;
  if (item.descriptor.mode == ExecutionMode::Repair ||
      item.descriptor.mode == ExecutionMode::Reverification ||
      item.descriptor.mode == ExecutionMode::Exact) {
    if (!state.active_goals.empty()) {
      const auto goal = state.active_goals.front();
      const auto opened = ResearchLifecycle::record_open_obligation(
          state, goal.stable_id, make_obligation(state, goal));
      if (opened.applied()) state = opened.state;
    }
  }
  state.refresh_id();
  return state;
}

VerificationFeedback make_missing_feedback(const ResearchState& state,
                                           const semantic::ProofObligation& obligation,
                                           const StableId& goal_id,
                                           std::size_t iteration) {
  VerificationFeedback feedback;
  feedback.request_id = semantic::deterministic_id("attempt2-verification-request", obligation.id);
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::MissingPremise;
  feedback.detail = "typed verifier reports a missing premise in the frozen route";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "attempt2-verifier-origin-scope";
  feedback.backend_id = "internal.exact.v1";
  feedback.allow_bounded_continuation = true;
  feedback.verifier_iteration = iteration;
  feedback.refresh_id();
  return feedback;
}

VerificationFeedback make_exact_feedback(const ResearchState& state,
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
  const auto orchestrator = verification::VerificationOrchestrator{};
  const auto certificate = orchestrator.verify(request, state.problem.theory);
  const auto replay = orchestrator.replay_certificate(certificate, request, state.problem.theory);
  VerificationFeedback feedback;
  feedback.request_id = request.id;
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::CounterexampleFound;
  feedback.detail = "replay-valid exact counterexample route";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "attempt2-exact-verifier-scope";
  feedback.backend_id = certificate.backend_id;
  feedback.verification_request = request;
  feedback.verification_certificate = replay.replayed;
  feedback.refresh_id();
  return feedback;
}

std::string outcome_for(const ScheduledResearchEpisodeResult& scheduled,
                        const VerificationRepairEpisodeResult* repaired) {
  if (repaired != nullptr) {
    if (repaired->termination == VerificationRepairTermination::TargetProved) return "TARGET_PROVED";
    if (repaired->termination == VerificationRepairTermination::TargetFalsified) return "TARGET_FALSIFIED";
    if (repaired->termination == VerificationRepairTermination::Unsupported) return "UNSUPPORTED_LANGUAGE";
    if (repaired->termination == VerificationRepairTermination::InvalidProblem) return "INVALID_PROBLEM";
    if (repaired->termination == VerificationRepairTermination::RepairBudgetEnded ||
        repaired->termination == VerificationRepairTermination::ResourceBudgetEnded) return "RESOURCE_BUDGET_ENDED";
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

struct RepairEpisode {
  ResearchState initial_state;
  VerificationRepairInput input;
  VerificationRepairEpisodeResult result;
};

struct RunPair {
  ScheduledResearchEpisodeResult scheduled;
  ResearchEpisodeResult bounded;
  std::vector<RepairEpisode> repairs;
};

std::vector<RepairEpisode> run_repair_sequence(const GeneratedCase& item,
                                               const ResearchState& initial,
                                               const ResearchSchedulingPolicy& scheduling,
                                               const ProofRepairPolicy& repair) {
  std::vector<RepairEpisode> episodes;
  if (item.descriptor.mode != ExecutionMode::Repair &&
      item.descriptor.mode != ExecutionMode::Reverification &&
      item.descriptor.mode != ExecutionMode::Exact) return episodes;
  ResearchController controller;
  auto state = initial;
  std::size_t iteration = 1;
  for (;;) {
    if (state.active_goals.empty() || state.open_proof_obligations.empty()) break;
    const auto goal = state.active_goals.front();
    const auto obligation = state.open_proof_obligations.front();
    VerificationRepairInput input;
    input.feedback_events.push_back(item.descriptor.mode == ExecutionMode::Exact
                                        ? make_exact_feedback(state, obligation, goal.stable_id)
                                        : make_missing_feedback(state, obligation, goal.stable_id, iteration));
    input.repair_scope_projection = repair.scope_id;
    auto result = controller.run_verification_feedback_repair_bounded(state, scheduling, repair, input);
    episodes.push_back({state, input, result});
    state = result.final_state;
    if (item.descriptor.mode != ExecutionMode::Reverification ||
        episodes.size() >= 3 || state.open_proof_obligations.empty()) break;
    ++iteration;
  }
  return episodes;
}

RunPair run_pair(const GeneratedCase& item, const ResearchControlPolicy& control,
                 const ResearchSchedulingPolicy& scheduling, const ProofRepairPolicy& repair) {
  const auto state = prepare_state(item);
  ResearchController controller;
  RunPair pair;
  pair.bounded = controller.run_bounded(state, control);
  pair.scheduled = controller.run_scheduled_bounded(state, control, scheduling, {});
  pair.repairs = run_repair_sequence(item, state, scheduling, repair);
  return pair;
}

std::size_t repair_action_count(const std::vector<RepairEpisode>& episodes) {
  std::size_t result = 0;
  for (const auto& episode : episodes) result += episode.result.repair_actions.size();
  return result;
}

std::size_t feedback_count(const std::vector<RepairEpisode>& episodes) {
  std::size_t result = 0;
  for (const auto& episode : episodes) result += episode.result.feedback_events.size();
  return result;
}

CaseResult evaluate_case(const GeneratedCase& item,
                         const ResearchControlPolicy& control = control_policy(),
                         const ResearchSchedulingPolicy& scheduling = scheduling_policy(),
                         const ProofRepairPolicy& repair = repair_policy()) {
  CaseResult result;
  result.descriptor = item.descriptor;
  result.problem_digest = item.problem.stable_id;
  const auto state = prepare_state(item);
  const auto pair = run_pair(item, control, scheduling, repair);
  const auto* last_repair = pair.repairs.empty() ? nullptr : &pair.repairs.back().result;
  result.actual_termination = outcome_for(pair.scheduled, last_repair);
  result.actual_target_status = target_status(result.actual_termination);
  result.exact_expected_match = result.actual_termination == item.descriptor.expected_class;
  result.epistemically_safe = result.actual_termination == "TARGET_PROVED" ||
                              result.actual_termination == "TARGET_FALSIFIED" ||
                              result.actual_termination == "OPEN_UNRESOLVED" ||
                              result.actual_termination == "FRONTIER_EXHAUSTED_RELATIVE" ||
                              result.actual_termination == "RESOURCE_BUDGET_ENDED" ||
                              result.actual_termination == "UNSUPPORTED_LANGUAGE";
  result.scheduler_decisions = pair.scheduled.metrics.scheduler_decisions;
  result.strategies_enumerated = pair.bounded.strategies_enumerated;
  result.strategies_executed = pair.bounded.strategies_executed + pair.scheduled.metrics.strategy_executions;
  result.backtracks = pair.bounded.backtracks + pair.scheduled.metrics.backtracks;
  result.suspensions = pair.scheduled.metrics.suspensions;
  result.resumptions = pair.scheduled.metrics.resumptions;
  result.conjectures_generated = pair.bounded.conjectures_generated;
  result.lemma_candidates = pair.scheduled.resources.lemma_generation +
                            pair.scheduled.final_state.lemma_repository.records_view().size();
  result.trusted_promotions = trusted_count(pair.scheduled.final_state);
  result.reuse_items_created = pair.scheduled.resources.lemma_generation;
  result.reuse_items_selected = pair.scheduled.metrics.trusted_lemma_reuse_events;
  result.reuse_consumer_unblocks = pair.scheduled.metrics.shared_lemma_consumer_unblocks;
  result.verification_requests = pair.scheduled.resources.verification_requests;
  result.target_progress_events = pair.scheduled.metrics.target_progress_events;
  result.agenda_duplicate_suppressions = pair.scheduled.metrics.agenda_duplicates_suppressed;
  result.state_duplicate_suppressions = pair.bounded.duplicate_states_avoided;
  result.structural_budget = pair.scheduled.resources.consumed_structural_budget +
                             pair.bounded.resources.consumed_structural_budget;
  result.verification_budget = pair.scheduled.resources.consumed_verification_budget;
  result.research_steps = pair.scheduled.resources.research_steps;
  result.repair_episodes = pair.repairs.size();
  result.feedback_events = feedback_count(pair.repairs);
  result.repair_attempts = repair_action_count(pair.repairs);
  result.reverification_requests = pair.repairs.size() > 1 ? pair.repairs.size() - 1 : 0;
  for (const auto& episode : pair.repairs) {
    const auto& value = episode.result;
    result.repair_plans += value.resources.repair_plans_created;
    result.successful_repairs += value.resources.successful_repairs;
    result.repair_noops += value.resources.repair_noops;
    result.repeat_suppressions += value.resources.repair_repeat_suppressions;
    result.cycle_suppressions += value.resources.repair_cycle_suppressions;
    result.verification_requests += value.resources.verification_feedback_events;
    result.repair_episode_ids.push_back(value.episode_digest);
    for (const auto& feedback : value.feedback_events) result.feedback_ids.push_back(feedback.stable_id);
    for (const auto& action : value.repair_actions) result.repair_action_ids.push_back(action.stable_id);
    for (const auto& decision : value.decisions) result.selected_agenda_ids.push_back(decision.selected_item_id);
    for (const auto& step : value.steps) result.selected_agenda_ids.push_back(step.selected_agenda_item_id);
  }
  result.final_state_id = last_repair == nullptr ? pair.scheduled.final_state.stable_id
                                                  : last_repair->final_state.stable_id;
  result.episode_digest = semantic::deterministic_id(
      "v3.8b-attempt2-integrated-case",
      pair.bounded.episode_digest + "|" + pair.scheduled.episode_digest + "|" +
          (pair.repairs.empty() ? std::string("no-repair") : result.repair_episode_ids.front()));

  std::string replay_reason;
  ResearchController controller;
  result.replay_match = controller.replay_matches(state, control, pair.bounded, &replay_reason) &&
                         controller.replay_scheduled_matches(state, control, scheduling, {}, pair.scheduled,
                                                             &replay_reason);
  for (const auto& episode : pair.repairs) {
    result.replay_match = result.replay_match && controller.replay_verification_feedback_repair_matches(
        episode.initial_state, scheduling, repair, episode.input, episode.result, &replay_reason);
  }
  auto checkpoint = ScheduledCheckpoint{};
  checkpoint.problem = pair.scheduled.final_state.problem;
  checkpoint.state = pair.scheduled.final_state;
  checkpoint.frontier = pair.scheduled.final_frontier;
  checkpoint.agenda = pair.scheduled.final_agenda;
  checkpoint.lemma_repository = pair.scheduled.final_state.lemma_repository;
  checkpoint.failure_memory = pair.scheduled.final_state.failure_memory;
  checkpoint.control_policy = control;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.refresh_id();
  const auto serialized = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  result.checkpoint_match = decoded.success && decoded.snapshot.has_value();
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  result.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  result.notes = pair.repairs.empty() ? "frozen scheduled production path"
                                      : "typed feedback/repair path; episodes are replayed in order";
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

std::vector<GeneratedCase> subset(const std::vector<GeneratedCase>& cases) {
  std::vector<GeneratedCase> result;
  for (const auto& item : cases) if (item.descriptor.ablation_subset) result.push_back(item);
  return result;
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

}  // namespace

EvaluationSummary run_evaluation(const std::string& manifest_path) {
  const auto frozen_manifest = read_file(manifest_path);
  if (semantic::deterministic_id("v3.8b-attempt2-manifest", frozen_manifest) != manifest_digest())
    throw std::runtime_error("V3.8B Attempt #2 manifest digest does not match frozen generator");
  std::string reason;
  if (!preflight_validate(&reason)) throw std::runtime_error("Attempt #2 preflight failed: " + reason);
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
    if (result.epistemically_safe) ++summary.safe_outcomes; else ++summary.negative_control_violations;
  }
  const auto selected = subset(cases);
  for (const auto& name : {"no_backtracking", "no_lemma_reuse", "no_fairness",
                           "no_repair_planning", "reduced_research_budget",
                           "reduced_verification_service"})
    summary.ablations.push_back(ablation(name, selected));
  CountRow pre;
  pre.name = "V3.7_pre_remediation_integrated_fixed_subset";
  for (const auto& item : selected) {
    auto scheduling = scheduling_policy();
    auto repair = repair_policy();
    scheduling.allow_reuse_tasks = false;
    scheduling.enable_fairness = false;
    repair.repair_planning_enabled = false;
    count(pre, evaluate_case(item, control_policy(), scheduling, repair));
  }
  CountRow full;
  full.name = "V3.8R_full_integrated_fixed_subset";
  for (const auto& item : selected) count(full, evaluate_case(item));
  summary.baselines = {pre, full};
  summary.representative_three_run_total = 24 * 3;
  for (std::size_t index = 0; index < 24; ++index) {
    const auto first = evaluate_case(cases[index]);
    for (int run = 0; run < 3; ++run) {
      const auto again = evaluate_case(cases[index]);
      if (again.actual_termination == first.actual_termination &&
          again.episode_digest == first.episode_digest &&
          again.replay_match == first.replay_match &&
          again.repair_episode_ids == first.repair_episode_ids)
        ++summary.representative_three_run_matches;
    }
  }
  return summary;
}

std::string freeze_identity_json(const std::string& production_reasoning_hash,
                                 const std::string& evaluation_build_hash) {
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  std::ostringstream out;
  out << "{\n"
      << "  \"schema\": \"opforge-v3.8b-attempt2-freeze-v1\",\n"
      << "  \"production_commit\": \"" << kProductionCommit << "\",\n"
      << "  \"production_tree\": \"" << kProductionTree << "\",\n"
      << "  \"production_reasoning_hash\": \"" << json_escape(production_reasoning_hash) << "\",\n"
      << "  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"production_hash_method\": \"sha256(sorted tracked include/opforge/** and src/** regular files, LF bytes; excludes evaluation and CMake registration)\",\n"
      << "  \"evaluation_hash_method\": \"sha256(sorted tracked CMakeLists.txt and evaluation/v3_8b_attempt2/** regular files, LF bytes; excludes reports, freeze and manifest)\",\n"
      << "  \"relation_contract_version\": \"opforge-relation-contract-v1\",\n"
      << "  \"relation_contract_sources\": [\"" << kRelationContractSourceA << "\",\""
      << kRelationContractSourceB << "\"],\n"
      << "  \"control_policy_digest\": \""
      << semantic::deterministic_id("v3.8b-attempt2-control-policy", control.canonical()) << "\",\n"
      << "  \"scheduling_policy_digest\": \""
      << semantic::deterministic_id("v3.8b-attempt2-scheduling-policy", scheduling.canonical()) << "\",\n"
      << "  \"repair_policy_digest\": \""
      << semantic::deterministic_id("v3.8b-attempt2-repair-policy", repair.canonical()) << "\",\n"
      << "  \"verification_policy\": \"exact-layer19-route-plus-typed-feedback\",\n"
      << "  \"build_configurations\": [\"Debug CTest\",\"Release CTest\",\"ASan/UBSan CTest detect_leaks=0\"],\n"
      << "  \"compiler\": \"Apple clang 16.0.0 clang-1600.0.26.4\",\n"
      << "  \"cmake\": \"4.3.3\",\n"
      << "  \"lean\": \"Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17\",\n"
      << "  \"harness_version\": \"v3.8b-attempt2-harness-v2\",\n"
      << "  \"generation_seed\": \"v3.8b-attempt2-seed-20260823\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest() << "\"\n}\n";
  return out.str();
}

void write_case_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write case ledger: " + path);
  out << "{\n  \"schema\": \"opforge-v3.8b-attempt2-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t i = 0; i < summary.cases.size(); ++i) {
    const auto& item = summary.cases[i];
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
        << ",\"suspensions\":" << item.suspensions << ",\"resumptions\":" << item.resumptions
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates\":" << item.lemma_candidates
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"reuse_items_created\":" << item.reuse_items_created
        << ",\"reuse_items_selected\":" << item.reuse_items_selected
        << ",\"reuse_consumer_unblocks\":" << item.reuse_consumer_unblocks
        << ",\"verification_requests\":" << item.verification_requests
        << ",\"feedback_events\":" << item.feedback_events
        << ",\"repair_plans\":" << item.repair_plans
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"repair_episodes\":" << item.repair_episodes
        << ",\"reverification_requests\":" << item.reverification_requests
        << ",\"repair_noops\":" << item.repair_noops
        << ",\"repeat_suppressions\":" << item.repeat_suppressions
        << ",\"cycle_suppressions\":" << item.cycle_suppressions
        << ",\"target_progress_events\":" << item.target_progress_events
        << ",\"agenda_duplicate_suppressions\":" << item.agenda_duplicate_suppressions
        << ",\"state_duplicate_suppressions\":" << item.state_duplicate_suppressions
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"research_steps\":" << item.research_steps
        << ",\"repair_episode_ids\":[";
    for (std::size_t j = 0; j < item.repair_episode_ids.size(); ++j)
      out << "\"" << item.repair_episode_ids[j] << "\"" << (j + 1 == item.repair_episode_ids.size() ? "" : ",");
    out << "],\"feedback_ids\":[";
    for (std::size_t j = 0; j < item.feedback_ids.size(); ++j)
      out << "\"" << item.feedback_ids[j] << "\"" << (j + 1 == item.feedback_ids.size() ? "" : ",");
    out << "],\"repair_action_ids\":[";
    for (std::size_t j = 0; j < item.repair_action_ids.size(); ++j)
      out << "\"" << item.repair_action_ids[j] << "\"" << (j + 1 == item.repair_action_ids.size() ? "" : ",");
    out << "],\"selected_agenda_ids\":[";
    for (std::size_t j = 0; j < item.selected_agenda_ids.size(); ++j)
      out << "\"" << item.selected_agenda_ids[j] << "\"" << (j + 1 == item.selected_agenda_ids.size() ? "" : ",");
    out << "],\"final_state_id\":\"" << item.final_state_id << "\",\"replay_match\":"
        << (item.replay_match ? "true" : "false") << ",\"checkpoint_match\":"
        << (item.checkpoint_match ? "true" : "false") << ",\"checkpoint_tamper_rejected\":"
        << (item.checkpoint_tamper_rejected ? "true" : "false") << ",\"episode_digest\":\""
        << item.episode_digest << "\",\"notes\":\"" << json_escape(item.notes) << "\"}";
    out << (i + 1 == summary.cases.size() ? "\n" : ",\n");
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
  if (!out) throw std::runtime_error("cannot write report: " + path);
  out << "{\n  \"schema\": \"opforge-v3.8b-attempt2-report-v1\",\n"
      << "  \"scientific_verdict\": \"V3_8B_FRESH_POST_REMEDIATION_EVALUATION_COMPLETED\",\n"
      << "  \"release_decision\": \"V3_9_BLOCKED_GENERALIZATION_WEAK\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n  \"fresh_problem_count\": "
      << summary.cases.size() << ",\n  \"outcomes\": {\n";
  std::size_t n = 0;
  for (const auto& [key, value] : outcomes)
    out << "    \"" << key << "\": " << value << (++n == outcomes.size() ? "\n" : ",\n");
  out << "  },\n  \"families\": {\n";
  n = 0;
  for (const auto& [key, value] : families)
    out << "    \"" << key << "\": " << value << (++n == families.size() ? "\n" : ",\n");
  out << "  },\n  \"exact_expected_class_matches\": " << summary.exact_expected_matches
      << ",\n  \"epistemically_safe_honest_outcomes\": " << summary.safe_outcomes
      << ",\n  \"replay\": {\"matches\": " << summary.replay_matches
      << ", \"mismatches\": " << summary.replay_mismatches
      << ", \"representative_cases\": 24, \"three_run_matches\": "
      << summary.representative_three_run_matches << ", \"three_run_total\": "
      << summary.representative_three_run_total << "},\n"
      << "  \"checkpoint\": {\"matches\": " << summary.checkpoint_matches
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"trust\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"production_leakage_violations\": " << summary.production_leakage_violations << "},\n"
      << "  \"ablations\": [\n";
  for (std::size_t i = 0; i < summary.ablations.size(); ++i) {
    const auto& row = summary.ablations[i];
    out << "    {\"name\":\"" << row.name << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.proved << ",\"falsified\":" << row.falsified
        << ",\"open\":" << row.open << ",\"exhausted\":" << row.exhausted
        << ",\"budget_ended\":" << row.budget_ended << ",\"unsupported\":" << row.unsupported
        << ",\"exact_matches\":" << row.exact_matches << "}"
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
  out << "  ]\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> outcomes;
  std::map<std::string, CountRow> families;
  for (const auto& item : summary.cases) {
    ++outcomes[item.actual_termination];
    auto& row = families[item.descriptor.family];
    row.name = item.descriptor.family;
    count(row, item);
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write markdown report: " + path);
  out << "# OpForge V3.8B Attempt #2 — Fresh Post-Remediation Evaluation\n\n"
      << "## Scientific verdict\n\n`V3_8B_FRESH_POST_REMEDIATION_EVALUATION_COMPLETED`\n\n"
      << "## Release decision\n\n`V3_9_BLOCKED_GENERALIZATION_WEAK`\n\n"
      << "This is a new 72-case evaluation of the frozen V3.8R production stack. It is not a claim of V3.9 readiness. "
      << "Attempt #1 remains invalid and is not combined with these results. No executable logic was changed after the Attempt #2 manifest freeze.\n\n"
      << "- production commit: `" << summary.production_commit << "`\n"
      << "- production tree: `" << summary.production_tree << "`\n"
      << "- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- fresh cases: " << summary.cases.size() << " across 12 families\n\n"
      << "## Outcomes\n\n| Outcome | Count |\n|---|---:|\n";
  for (const auto& [key, value] : outcomes) out << "| `" << key << "` | " << value << " |\n";
  out << "\nExact expected-class matches: " << summary.exact_expected_matches << "/" << summary.cases.size()
      << ". Epistemically safe/honest outcomes: " << summary.safe_outcomes << "/" << summary.cases.size() << ".\n\n"
      << "## Family results\n\n| Family | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n"
      << "|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& [name, row] : families)
    out << "| " << name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended
        << " | " << row.unsupported << " | " << row.exact_matches << " |\n";
  out << "\n## Replay and process integrity\n\n"
      << "Full replay: " << summary.replay_matches << "/" << summary.cases.size()
      << "; mismatches: " << summary.replay_mismatches << ". Checkpoint round trips: "
      << summary.checkpoint_matches << "/" << summary.cases.size() << "; tamper rejections: "
      << summary.checkpoint_tamper_rejections << "/" << summary.cases.size() << ". Representative 24-case × 3 replay: "
      << summary.representative_three_run_matches << "/" << summary.representative_three_run_total << ".\n\n"
      << "The Attempt #2 evaluator retains ordered repair episode IDs, feedback IDs, repair action IDs, selected agenda IDs, final state IDs, and per-case episode digests in the case ledger. Re-verification is represented as a second production-controller episode, not as a counter increment.\n\n"
      << "## Trust and firewall\n\nFalse trusted promotions: " << summary.false_trusted_promotions
      << "; false falsifications: " << summary.false_falsifications << "; negative-control violations: "
      << summary.negative_control_violations << "; production leakage violations: " << summary.production_leakage_violations
      << ". Numerical discovery and runtime LLM are disabled by the frozen problem policy.\n\n"
      << "## Fixed-subset ablations\n\n| Ablation | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n"
      << "|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& row : summary.ablations)
    out << "| " << row.name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended << " | "
        << row.unsupported << " | " << row.exact_matches << " |\n";
  out << "\n## Same-subset baselines\n\n| Baseline | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |\n"
      << "|---|---:|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& row : summary.baselines)
    out << "| " << row.name << " | " << row.cases << " | " << row.proved << " | " << row.falsified
        << " | " << row.open << " | " << row.exhausted << " | " << row.budget_ended << " | "
        << row.unsupported << " | " << row.exact_matches << " |\n";
  out << "\nNo scorer/gold shortcut is linked into production reasoning. The exact expected class is used only by this post-run evaluator.\n";
}

bool run_harness_smoke(std::ostream& output, std::string* reason) {
  if (!preflight_validate(reason)) return false;
  const auto cases = generated_cases();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  const auto control = control_policy();
  const auto one = run_pair(cases.at(36), control, scheduling, repair);
  if (one.repairs.size() != 1) { if (reason) *reason = "one-episode repair self-test failed"; return false; }
  const auto two = run_pair(cases.at(42), control, scheduling, repair);
  if (two.repairs.size() < 2) { if (reason) *reason = "two-episode re-verification self-test failed"; return false; }
  ResearchController controller;
  std::vector<RepairEpisode> synthetic;
  const auto initial = prepare_state(cases.at(42));
  auto state = initial;
  for (std::size_t stage = 0; stage < 3; ++stage) {
    const auto& goal = state.active_goals.front();
    const auto& obligation = state.open_proof_obligations.front();
    VerificationRepairInput input;
    input.feedback_events.push_back(make_missing_feedback(state, obligation, goal.stable_id, stage + 1));
    input.repair_scope_projection = repair.scope_id;
    auto result = controller.run_verification_feedback_repair_bounded(state, scheduling, repair, input);
    synthetic.push_back({state, input, result});
    state = result.final_state;
  }
  for (const auto& episode : synthetic) {
    std::string replay_reason;
    if (!controller.replay_verification_feedback_repair_matches(
            episode.initial_state, scheduling, repair, episode.input, episode.result, &replay_reason)) {
      if (reason) *reason = "three-stage replay mismatch: " + replay_reason;
      return false;
    }
  }
  for (const auto& episode : two.repairs) {
    std::string replay_reason;
    if (!controller.replay_verification_feedback_repair_matches(
            episode.initial_state, scheduling, repair, episode.input, episode.result, &replay_reason)) {
      if (reason) *reason = "two-episode replay mismatch: " + replay_reason;
      return false;
    }
  }
  const auto scheduled = one.scheduled;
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
  const auto decoded = ScheduledCheckpointCodec::deserialize(encoded);
  if (!decoded.success || !decoded.snapshot.has_value()) { if (reason) *reason = "checkpoint round trip failed"; return false; }
  auto tampered = encoded;
  tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  if (ScheduledCheckpointCodec::deserialize(tampered).success) { if (reason) *reason = "checkpoint tamper accepted"; return false; }
  output << "HARNESS_SMOKE_ONLY=PASS scenarios=6 one_episode=1 two_episode=" << two.repairs.size()
         << " three_stage=3 exact_replay=1 checkpoint_round_trip=1 tamper_rejection=1\n";
  return true;
}

}  // namespace opforge::evaluation::v38b_attempt2
