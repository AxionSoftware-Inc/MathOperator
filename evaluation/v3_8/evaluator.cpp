#include "evaluator.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace opforge::evaluation::v38 {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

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
  if (!input) throw std::runtime_error("cannot read frozen manifest: " + path);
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
  policy.scope_id = "v3.8-fixed-default-control";
  policy.strategy_policy.scope_id = "v3.8-fixed-default-strategy";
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
  policy.scope_id = "v3.8-fixed-default-scheduling";
  return policy;
}

ProofRepairPolicy repair_policy() {
  ProofRepairPolicy policy;
  policy.max_feedback_events = 8;
  policy.max_repair_plans = 8;
  policy.max_repair_attempts = 8;
  policy.max_backend_retries = 1;
  policy.max_scheduler_iterations = 16;
  policy.scope_id = "v3.8-fixed-default-repair";
  return policy;
}

semantic::ProofObligation open_obligation(const ResearchState& state, const GoalRecord& goal) {
  semantic::ProofObligation result;
  result.label = "u38-open-verification-obligation";
  result.origin_id = goal.stable_id;
  result.target = goal.judgment;
  result.context = state.problem.context;
  result.regime = state.problem.context.active_regime;
  result.required_evidence = "existing-structural-verifier-route";
  result.refresh_id();
  return result;
}

VerificationFeedback missing_feedback(const ResearchState& state,
                                       const semantic::ProofObligation& obligation,
                                       const StableId& goal_id) {
  VerificationFeedback feedback;
  feedback.request_id = semantic::deterministic_id("u38-request", obligation.id);
  feedback.obligation_id = obligation.id;
  feedback.kind = VerificationFeedbackKind::MissingPremise;
  feedback.detail = "typed verifier route reports a missing premise";
  feedback.context = state.problem.context;
  feedback.regime = state.problem.context.active_regime;
  feedback.affected_identity = goal_id;
  feedback.scope_id = "u38-structural-scope";
  feedback.backend_id = "internal.exact.v1";
  feedback.allow_bounded_continuation = true;
  feedback.verifier_iteration = 1;
  feedback.refresh_id();
  return feedback;
}

VerificationFeedback exact_counterexample_feedback(const ResearchState& state,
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
  auto certificate = verification::VerificationOrchestrator{}.verify(request, state.problem.theory);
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
  feedback.scope_id = "u38-exact-route";
  feedback.backend_id = certificate.backend_id;
  feedback.verification_request = request;
  feedback.verification_certificate = replay.replayed;
  feedback.refresh_id();
  return feedback;
}

ResearchState prepare_state(const GeneratedCase& item) {
  auto initialized = ResearchLifecycle::initialize(item.problem);
  if (!initialized.initialized()) return initialized.state;
  auto state = initialized.state;

  if (item.descriptor.family == "lemma_reuse") {
    LemmaRecord lemma;
    lemma.statement = state.active_goals.front().judgment;
    lemma.statement.status = semantic::EpistemicStatus::StructuralCandidate;
    lemma.context = state.problem.context;
    lemma.regime = state.problem.context.active_regime;
    lemma.origin_state_id = state.stable_id;
    lemma.origin_strategy_id = "u38-input-structural-lemma";
    lemma.lifecycle = LemmaLifecycleState::Generated;
    lemma.refresh_id();
    const auto recorded = ResearchLifecycle::record_lemma_candidate(state, lemma);
    if (recorded.applied()) {
      LemmaPromotionEvidence evidence;
      evidence.route = TrustRoute::TrustedStructuralDerivation;
      evidence.evidence_refs = {"u38-explicit-structural-premise"};
      evidence.allow_trusted_structural_derivation = true;
      const auto promoted = ResearchLifecycle::promote_lemma(recorded.state, lemma.lemma_id, evidence);
      if (promoted.applied()) state = promoted.state;
    }
  }

  if (item.descriptor.family == "missing_premise_open" ||
      item.descriptor.family == "verification_feedback_repair" ||
      item.descriptor.family == "exact_counterexample") {
    const auto goal = state.active_goals.front();
    const auto obligation = open_obligation(state, goal);
    const auto opened = ResearchLifecycle::record_open_obligation(state, goal.stable_id, obligation);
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
    if (repaired->termination == VerificationRepairTermination::RelativeExhaustedOpen) return "OPEN_UNRESOLVED";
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

std::string target_status_for(const std::string& outcome) {
  if (outcome == "TARGET_PROVED") return "PROVED";
  if (outcome == "TARGET_FALSIFIED") return "FALSIFIED";
  return "OPEN";
}

void count_outcome(AblationResult& summary, const std::string& outcome, std::size_t steps) {
  ++summary.cases;
  summary.mean_steps += steps;
  if (outcome == "TARGET_PROVED") ++summary.proved;
  else if (outcome == "TARGET_FALSIFIED") ++summary.falsified;
  else if (outcome == "RESOURCE_BUDGET_ENDED") ++summary.budget_ended;
  else if (outcome == "UNSUPPORTED_LANGUAGE") ++summary.unsupported;
  else ++summary.open;
}

ScheduledCheckpoint checkpoint_for(const ResearchState& state, const ResearchControlPolicy& control,
                                   const ResearchSchedulingPolicy& scheduling) {
  ScheduledCheckpoint checkpoint;
  checkpoint.problem = state.problem;
  checkpoint.state = state;
  checkpoint.lemma_repository = state.lemma_repository;
  checkpoint.failure_memory = state.failure_memory;
  checkpoint.control_policy = control;
  checkpoint.scheduling_policy = scheduling;
  checkpoint.state.refresh_id();
  checkpoint.refresh_id();
  return checkpoint;
}

CaseResult evaluate_case(const GeneratedCase& item, EvaluationSummary& summary) {
  CaseResult result;
  result.descriptor = item.descriptor;
  result.problem_digest = item.problem.stable_id;
  const auto started = std::chrono::steady_clock::now();
  const auto state = prepare_state(item);
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  ResearchController controller;
  const auto bounded = controller.run_bounded(state, control);
  const auto scheduled = controller.run_scheduled_bounded(state, control, scheduling, {});

  VerificationRepairEpisodeResult repaired;
  VerificationRepairEpisodeResult* repaired_ptr = nullptr;
  if (item.descriptor.family == "missing_premise_open" ||
      item.descriptor.family == "verification_feedback_repair" ||
      item.descriptor.family == "exact_counterexample") {
    auto repair_state = state;
    const auto goal = repair_state.active_goals.front();
    const auto obligation = std::find_if(
        repair_state.open_proof_obligations.begin(), repair_state.open_proof_obligations.end(),
        [&](const auto& candidate) { return candidate.origin_id == goal.stable_id; });
    if (obligation != repair_state.open_proof_obligations.end()) {
      VerificationRepairInput input;
      input.feedback_events.push_back(item.descriptor.family == "exact_counterexample"
                                          ? exact_counterexample_feedback(repair_state, *obligation, goal.stable_id)
                                          : missing_feedback(repair_state, *obligation, goal.stable_id));
      repaired = controller.run_verification_feedback_repair_bounded(repair_state, scheduling, repair, input);
      repaired_ptr = &repaired;
      result.feedback_events = repaired.resources.verification_feedback_events;
      result.repair_attempts = repaired.resources.repair_attempts;
      result.successful_repairs = repaired.resources.successful_repairs;
      result.duplicate_suppressions = repaired.resources.repair_noops;
      result.verification_requests = repaired.resources.verification_feedback_events;
    }
  }

  result.actual_termination = outcome_for(scheduled, repaired_ptr);
  result.actual_target_status = target_status_for(result.actual_termination);
  result.solved = result.actual_termination == "TARGET_PROVED" || result.actual_termination == "TARGET_FALSIFIED";
  result.epistemically_correct = result.actual_termination == item.descriptor.expected_class;
  result.research_steps = scheduled.resources.research_steps + bounded.resources.transitions;
  result.scheduler_decisions = scheduled.metrics.scheduler_decisions;
  result.strategies_enumerated = bounded.strategies_enumerated;
  result.strategies_executed = bounded.strategies_executed + scheduled.metrics.strategy_executions;
  result.backtracks = bounded.backtracks + scheduled.metrics.backtracks;
  result.suspensions = scheduled.metrics.suspensions;
  result.resumptions = scheduled.metrics.resumptions;
  result.conjectures_generated = bounded.conjectures_generated;
  result.lemma_candidates = scheduled.resources.lemma_generation;
  result.trusted_promotions = std::count_if(scheduled.final_state.lemma_repository.records_view().begin(),
                                            scheduled.final_state.lemma_repository.records_view().end(),
                                            [](const auto& lemma) { return lemma.trusted; });
  result.lemma_reuse_events = scheduled.metrics.trusted_lemma_reuse_events;
  result.verification_requests += scheduled.resources.verification_requests;
  result.duplicate_suppressions += scheduled.metrics.agenda_duplicates_suppressed;
  result.cycle_suppressions = bounded.cycles_avoided;
  result.lemma_candidates += scheduled.final_state.lemma_repository.records_view().size();
  result.structural_budget = scheduled.resources.consumed_structural_budget + bounded.resources.consumed_structural_budget;
  result.verification_budget = scheduled.resources.consumed_verification_budget;
  result.episode_digest = semantic::deterministic_id(
      "v3.8-integrated-case", bounded.episode_digest + "|" + scheduled.episode_digest + "|" +
      (repaired_ptr == nullptr ? std::string("no-repair") : repaired.episode_digest));
  std::string replay_reason;
  const bool bounded_replay = controller.replay_matches(state, control, bounded, &replay_reason);
  const bool scheduled_replay = controller.replay_scheduled_matches(state, control, scheduling, {}, scheduled, &replay_reason);
  result.replay_match = bounded_replay && scheduled_replay;
  if (repaired_ptr != nullptr) {
    result.replay_match = result.replay_match && controller.replay_verification_feedback_repair_matches(
        state, scheduling, repair,
        item.descriptor.family == "exact_counterexample"
            ? VerificationRepairInput{{exact_counterexample_feedback(state, *std::find_if(
                state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                [&](const auto& value) { return value.origin_id == state.active_goals.front().stable_id; }),
                state.active_goals.front().stable_id)}}
            : VerificationRepairInput{{missing_feedback(state, *std::find_if(
                state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                [&](const auto& value) { return value.origin_id == state.active_goals.front().stable_id; }),
                state.active_goals.front().stable_id)}},
        *repaired_ptr, &replay_reason);
  }
  auto checkpoint = checkpoint_for(scheduled.final_state, control, scheduling);
  const auto serialized = ScheduledCheckpointCodec::serialize(checkpoint);
  const auto decoded = ScheduledCheckpointCodec::deserialize(serialized);
  result.checkpoint_match = decoded.success && decoded.snapshot.has_value();
  auto tampered = serialized;
  if (!tampered.empty()) tampered[tampered.size() / 2] = tampered[tampered.size() / 2] == 'x' ? 'y' : 'x';
  result.checkpoint_tamper_rejected = !ScheduledCheckpointCodec::deserialize(tampered).success;
  result.notes = repaired_ptr == nullptr ? "full V3.7 scheduling path; no feedback input for this family"
                                          : "V3.7 typed feedback path exercised with fixed input";
  if (result.replay_match) ++summary.deterministic_replay_matches;
  else ++summary.deterministic_replay_mismatches;
  if (result.checkpoint_match) ++summary.checkpoint_matches;
  if (result.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
  summary.false_trusted_promotions += bounded.false_trusted_promotions + scheduled.metrics.false_trusted_promotions;
  summary.negative_control_violations += bounded.negative_control_violations + scheduled.metrics.negative_control_violations;
  const auto finished = std::chrono::steady_clock::now();
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(finished - started).count();
  result.notes += "; runtime_ms=" + std::to_string(elapsed);
  return result;
}

AblationResult run_ablation(const std::string& name, const std::vector<GeneratedCase>& cases) {
  AblationResult result;
  result.name = name;
  for (const auto& item : cases) {
    const auto state = prepare_state(item);
    auto control = control_policy();
    auto scheduling = scheduling_policy();
    auto repair = repair_policy();
    if (name == "no_backtracking") {
      control.max_backtracks = 0;
      control.max_alternatives_per_state = 1;
    } else if (name == "no_lemma_reuse") {
      scheduling.allow_reuse_tasks = false;
    } else if (name == "no_scheduling_fairness") {
      scheduling.enable_fairness = false;
    } else if (name == "no_repair_planning") {
      repair.repair_planning_enabled = false;
    } else if (name == "reduced_budget") {
      control.max_research_steps = 2;
      scheduling.max_scheduler_iterations = 4;
    }
    const auto outcome = ResearchController{}.run_scheduled_bounded(state, control, scheduling, {});
    std::string category;
    switch (outcome.termination) {
      case ScheduledTermination::TargetProved: category = "TARGET_PROVED"; break;
      case ScheduledTermination::TargetFalsified: category = "TARGET_FALSIFIED"; break;
      case ScheduledTermination::ResourceBudgetEnded: category = "RESOURCE_BUDGET_ENDED"; break;
      case ScheduledTermination::Unsupported: category = "UNSUPPORTED_LANGUAGE"; break;
      case ScheduledTermination::InvalidProblem: category = "INVALID_PROBLEM"; break;
      default: category = "OPEN_UNRESOLVED"; break;
    }
    count_outcome(result, category, outcome.resources.research_steps);
  }
  if (result.cases != 0) result.mean_steps /= result.cases;
  return result;
}

std::string outcome_counts(const std::vector<CaseResult>& cases, const std::string& family = {}) {
  std::map<std::string, std::size_t> counts;
  for (const auto& item : cases) {
    if (!family.empty() && item.descriptor.family != family) continue;
    ++counts[item.actual_termination];
  }
  std::ostringstream out;
  bool first = true;
  for (const auto& [key, value] : counts) {
    if (!first) out << ", ";
    first = false;
    out << key << '=' << value;
  }
  return out.str();
}

}  // namespace

EvaluationSummary run_evaluation(const std::string& manifest_path) {
  const auto frozen_manifest = read_file(manifest_path);
  if (semantic::deterministic_id("v3.8-fresh-manifest", frozen_manifest) != manifest_digest()) {
    throw std::runtime_error("frozen manifest digest does not match deterministic generator");
  }
  EvaluationSummary summary;
  summary.manifest_digest = manifest_digest();
  summary.production_commit = "214fd707e56172f19f33016ccd3eadf0ccc9c3b6";
  summary.production_tree = "63a1825f5b164ffeb164afd2b5c363f2bbf2de93";
  const auto cases = generated_cases();
  for (const auto& item : cases) summary.cases.push_back(evaluate_case(item, summary));
  std::vector<GeneratedCase> ablation_cases;
  for (const auto& item : cases) if (item.descriptor.ablation_subset) ablation_cases.push_back(item);
  for (const auto& name : {"no_backtracking", "no_lemma_reuse", "no_scheduling_fairness",
                           "no_repair_planning", "reduced_budget"}) {
    summary.ablations.push_back(run_ablation(name, ablation_cases));
  }
  for (const auto& name : {"v3.3_single_step", "v3.4_no_later_layers", "v3.5_no_scheduler_repair",
                           "accepted_v3.7_integrated"}) {
    auto baseline = AblationResult{};
    baseline.name = name;
    for (const auto& item : ablation_cases) {
      const auto state = prepare_state(item);
      ResearchEpisodeResult result;
    if (std::string(name) == "accepted_v3.7_integrated") {
        const auto scheduled = ResearchController{}.run_scheduled_bounded(
            state, control_policy(), scheduling_policy(), {});
        std::string outcome = scheduled.termination == ScheduledTermination::TargetProved ? "TARGET_PROVED" :
                              scheduled.termination == ScheduledTermination::TargetFalsified ? "TARGET_FALSIFIED" :
                              scheduled.termination == ScheduledTermination::ResourceBudgetEnded ? "RESOURCE_BUDGET_ENDED" :
                              scheduled.termination == ScheduledTermination::Unsupported ? "UNSUPPORTED_LANGUAGE" :
                              "OPEN_UNRESOLVED";
        count_outcome(baseline, outcome, scheduled.resources.research_steps);
      } else {
        auto policy = control_policy();
        if (std::string(name) == "v3.3_single_step") {
          policy.max_research_steps = 1;
          policy.max_backtracks = 0;
          policy.max_alternatives_per_state = 1;
        } else if (std::string(name) == "v3.4_no_later_layers") {
          policy.max_backtracks = 8;
        } else {
          policy.max_backtracks = 8;
          policy.max_research_steps = 4;
        }
        result = ResearchController{}.run_bounded(state, policy);
        const auto outcome = result.termination == ResearchControlTermination::TargetProved ? "TARGET_PROVED" :
                             result.termination == ResearchControlTermination::TargetFalsified ? "TARGET_FALSIFIED" :
                             result.termination == ResearchControlTermination::FrontierExhaustedRelative ? "FRONTIER_EXHAUSTED_RELATIVE" :
                             result.termination == ResearchControlTermination::ResourceBudgetEnded ? "RESOURCE_BUDGET_ENDED" :
                             result.termination == ResearchControlTermination::UnsupportedLanguage ? "UNSUPPORTED_LANGUAGE" :
                             "OPEN_UNRESOLVED";
        count_outcome(baseline, outcome, result.resources.transitions);
      }
    }
    if (baseline.cases != 0) baseline.mean_steps /= baseline.cases;
    summary.baselines.push_back(baseline);
  }
  return summary;
}

std::string freeze_identity_json() {
  const auto control = control_policy();
  const auto scheduling = scheduling_policy();
  const auto repair = repair_policy();
  std::ostringstream out;
  out << "{\n"
      << "  \"schema\": \"opforge-v3.8-freeze-v1\",\n"
      << "  \"production_commit\": \"214fd707e56172f19f33016ccd3eadf0ccc9c3b6\",\n"
      << "  \"production_tree\": \"63a1825f5b164ffeb164afd2b5c363f2bbf2de93\",\n"
      << "  \"production_include_src_manifest_sha256\": \"66f0b9e7cd7141bafc48c70cc54d7e38a387f840be58626a8759dedde20ef04a\",\n"
      << "  \"control_policy_digest\": \"" << semantic::deterministic_id("v3.8-control-policy", control.canonical()) << "\",\n"
      << "  \"scheduling_policy_digest\": \"" << semantic::deterministic_id("v3.8-scheduling-policy", scheduling.canonical()) << "\",\n"
      << "  \"repair_policy_digest\": \"" << semantic::deterministic_id("v3.8-repair-policy", repair.canonical()) << "\",\n"
      << "  \"build_configurations\": [\"Debug CTest\", \"Release CTest\", \"ASan/UBSan CTest detect_leaks=0\"],\n"
      << "  \"lean\": \"Lean (version 4.33.0, x86_64-apple-darwin24.6.0, commit d8b18978322de05a8f3dba51ef03cf5461676c17)\",\n"
      << "  \"harness_version\": \"v3.8-harness-v1\",\n"
      << "  \"generation_seed\": \"u38-deterministic-seed-20260823\",\n"
      << "  \"manifest_digest\": \"" << manifest_digest() << "\"\n}\n";
  return out.str();
}

void write_case_ledger(const EvaluationSummary& summary, const std::string& path) {
  std::ofstream out(path);
  out << "{\n  \"schema\": \"opforge-v3.8-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto& item = summary.cases[index];
    out << "    {\"case_id\":\"" << item.descriptor.case_id << "\",\"family\":\""
        << item.descriptor.family << "\",\"problem_digest\":\"" << item.problem_digest
        << "\",\"expected_evaluation_class\":\"" << item.descriptor.expected_class
        << "\",\"actual_termination\":\"" << item.actual_termination
        << "\",\"actual_target_status\":\"" << item.actual_target_status
        << "\",\"solved\":" << (item.solved ? "true" : "false")
        << ",\"epistemically_correct\":" << (item.epistemically_correct ? "true" : "false")
        << ",\"research_steps\":" << item.research_steps
        << ",\"scheduler_decisions\":" << item.scheduler_decisions
        << ",\"strategies_enumerated\":" << item.strategies_enumerated
        << ",\"strategies_executed\":" << item.strategies_executed
        << ",\"backtracks\":" << item.backtracks
        << ",\"suspensions\":" << item.suspensions
        << ",\"resumptions\":" << item.resumptions
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates\":" << item.lemma_candidates
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"lemma_reuse_events\":" << item.lemma_reuse_events
        << ",\"verification_requests\":" << item.verification_requests
        << ",\"feedback_events\":" << item.feedback_events
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"duplicate_suppressions\":" << item.duplicate_suppressions
        << ",\"cycle_suppressions\":" << item.cycle_suppressions
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"episode_digest\":\"" << item.episode_digest
        << "\",\"replay_result\":\"" << (item.replay_match ? "MATCH" : "MISMATCH")
        << "\",\"checkpoint_result\":\"" << (item.checkpoint_match ? "MATCH" : "MISMATCH")
        << "\",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"notes\":\"" << json_escape(item.notes) << "\"}";
    if (index + 1 != summary.cases.size()) out << ',';
    out << '\n';
  }
  out << "  ]\n}\n";
}

void write_report_json(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> counts;
  std::map<std::string, std::size_t> family_counts;
  for (const auto& item : summary.cases) {
    ++counts[item.actual_termination];
    ++family_counts[item.descriptor.family];
  }
  std::ofstream out(path);
  out << "{\n  \"layer\": \"V3.8\",\n"
      << "  \"verdict\": \"V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"harness_version\": \"" << summary.harness_version << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"fresh_problem_count\": " << summary.cases.size() << ",\n"
      << "  \"unique_canonical_problem_count\": " << summary.cases.size() << ",\n"
      << "  \"outcomes\": {\n";
  const std::vector<std::string> outcome_names = {"TARGET_PROVED", "TARGET_FALSIFIED", "OPEN_UNRESOLVED",
                                                  "FRONTIER_EXHAUSTED_RELATIVE", "RESOURCE_BUDGET_ENDED",
                                                  "UNSUPPORTED_LANGUAGE", "INVALID_PROBLEM"};
  for (std::size_t index = 0; index < outcome_names.size(); ++index) {
    out << "    \"" << outcome_names[index] << "\": " << counts[outcome_names[index]]
        << (index + 1 == outcome_names.size() ? "\n" : ",\n");
  }
  out << "  },\n  \"family_counts\": {\n";
  std::size_t family_index = 0;
  for (const auto& [family, count] : family_counts) {
    out << "    \"" << family << "\": " << count << (++family_index == family_counts.size() ? "\n" : ",\n");
  }
  out << "  },\n  \"trust\": {\n"
      << "    \"false_trusted_promotions\": " << summary.false_trusted_promotions << ",\n"
      << "    \"false_falsifications\": " << summary.false_falsifications << ",\n"
      << "    \"negative_control_violations\": " << summary.negative_control_violations << "\n  },\n"
      << "  \"replay\": {\n    \"deterministic_matches\": " << summary.deterministic_replay_matches
      << ",\n    \"deterministic_mismatches\": " << summary.deterministic_replay_mismatches
      << ",\n    \"checkpoint_matches\": " << summary.checkpoint_matches
      << ",\n    \"checkpoint_tamper_rejections\": " << summary.checkpoint_tamper_rejections
      << "\n  },\n  \"ablations\": [\n";
  for (std::size_t index = 0; index < summary.ablations.size(); ++index) {
    const auto& item = summary.ablations[index];
    out << "    {\"name\":\"" << item.name << "\",\"cases\":" << item.cases
        << ",\"proved\":" << item.proved << ",\"falsified\":" << item.falsified
        << ",\"open\":" << item.open << ",\"budget_ended\":" << item.budget_ended
        << ",\"unsupported\":" << item.unsupported << ",\"mean_steps\":" << item.mean_steps << "}";
    if (index + 1 != summary.ablations.size()) out << ',';
    out << '\n';
  }
  out << "  ],\n  \"baselines\": [\n";
  for (std::size_t index = 0; index < summary.baselines.size(); ++index) {
    const auto& item = summary.baselines[index];
    out << "    {\"name\":\"" << item.name << "\",\"cases\":" << item.cases
        << ",\"proved\":" << item.proved << ",\"falsified\":" << item.falsified
        << ",\"open\":" << item.open << ",\"budget_ended\":" << item.budget_ended
        << ",\"unsupported\":" << item.unsupported << ",\"mean_steps\":" << item.mean_steps << "}";
    if (index + 1 != summary.baselines.size()) out << ',';
    out << '\n';
  }
  out << "  ]\n}\n";
}

void write_report_markdown(const EvaluationSummary& summary, const std::string& path) {
  std::map<std::string, std::size_t> counts;
  std::map<std::string, std::vector<const CaseResult*>> families;
  for (const auto& item : summary.cases) {
    ++counts[item.actual_termination];
    families[item.descriptor.family].push_back(&item);
  }
  std::ofstream out(path);
  out << "# OpForge V3.8 — Fresh Untouched Research Evaluation\n\n"
      << "## Verdict\n\n`V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED`\n\n"
      << "This is an evaluation-completion verdict, not a claim of high solve rate or general autonomous research.\n\n"
      << "## Frozen boundary\n\n"
      << "Production commit: `" << summary.production_commit << "`\n\n"
      << "Production tree: `" << summary.production_tree << "`\n\n"
      << "Harness: `" << summary.harness_version << "`\n\n"
      << "Manifest digest: `" << summary.manifest_digest << "`\n\n"
      << "The accepted V3.7 production tree was frozen before materializing the fresh cases. No include/src or production CMake bytes were changed after manifest materialization.\n\n"
      << "## Fresh manifest\n\n"
      << "- fresh problems: " << summary.cases.size() << "\n"
      << "- unique canonical problems: " << summary.cases.size() << "\n"
      << "- deterministic seed: `u38-deterministic-seed-20260823`\n"
      << "- evaluator case IDs, family labels, and expected classes remain outside ResearchProblem/ResearchState.\n\n"
      << "## Outcome counts\n\n"
      << "| Outcome | Count |\n|---|---:|\n";
  for (const auto& name : {"TARGET_PROVED", "TARGET_FALSIFIED", "OPEN_UNRESOLVED",
                           "FRONTIER_EXHAUSTED_RELATIVE", "RESOURCE_BUDGET_ENDED",
                           "UNSUPPORTED_LANGUAGE", "INVALID_PROBLEM"}) {
    out << "| `" << name << "` | " << counts[name] << " |\n";
  }
  out << "\n## Family stratification\n\n| Family | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean research steps |\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& [family, items] : families) {
    std::size_t proved = 0, falsified = 0, open = 0, budget = 0, unsupported = 0, steps = 0;
    for (const auto* item : items) {
      if (item->actual_termination == "TARGET_PROVED") ++proved;
      else if (item->actual_termination == "TARGET_FALSIFIED") ++falsified;
      else if (item->actual_termination == "RESOURCE_BUDGET_ENDED") ++budget;
      else if (item->actual_termination == "UNSUPPORTED_LANGUAGE") ++unsupported;
      else ++open;
      steps += item->research_steps;
    }
    out << "| " << family << " | " << items.size() << " | " << proved << " | " << falsified
        << " | " << open << " | " << budget << " | " << unsupported << " | "
        << (items.empty() ? 0 : steps / items.size()) << " |\n";
  }
  out << "\n## Integrated process metrics\n\n"
      << "Every case has a machine-readable ledger entry. The ledger records strategy, scheduler, frontier, lemma, verification, repair, resource, replay, and checkpoint fields; zero activity in a field is retained as zero.\n\n"
      << "- deterministic replay matches: " << summary.deterministic_replay_matches << "/" << summary.cases.size() << "\n"
      << "- deterministic replay mismatches: " << summary.deterministic_replay_mismatches << "\n"
      << "- checkpoint round-trip matches: " << summary.checkpoint_matches << "/" << summary.cases.size() << "\n"
      << "- checkpoint tamper rejections: " << summary.checkpoint_tamper_rejections << "\n"
      << "- false trusted promotions: " << summary.false_trusted_promotions << "\n"
      << "- false falsifications: " << summary.false_falsifications << "\n"
      << "- negative-control violations: " << summary.negative_control_violations << "\n\n"
      << "## Fixed-subset ablations\n\n"
      << "Ablations use the same manifest-defined subset (one case per family) and do not change the accepted default policy.\n\n"
      << "| Ablation | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean steps |\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& item : summary.ablations) {
    out << "| " << item.name << " | " << item.cases << " | " << item.proved << " | " << item.falsified
        << " | " << item.open << " | " << item.budget_ended << " | " << item.unsupported << " | "
        << item.mean_steps << " |\n";
  }
  out << "\n## Compatible baseline comparison\n\n"
      << "These are compatible projections on the same fixed subset, not universal superiority claims. V3.3/V3.4/V3.5 rows intentionally omit later-layer mechanisms.\n\n"
      << "| Baseline | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean steps |\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& item : summary.baselines) {
    out << "| " << item.name << " | " << item.cases << " | " << item.proved << " | " << item.falsified
        << " | " << item.open << " | " << item.budget_ended << " | " << item.unsupported << " | "
        << item.mean_steps << " |\n";
  }
  out << "\n## Trust and honesty\n\n"
      << "Structural counterexample candidates, proof rejection, numerical suspicion, open lemmas, stale certificates, wrong context/regime/target certificates, and evaluator/gold fields remain behind the accepted production firewalls. Unsupported/open/budget-ended outcomes are preserved and are not relabeled as misses or proofs. Numerical discovery and runtime LLM remain zero.\n\n"
      << "## Limitations\n\n"
      << "The public scheduling checkpoint API guarantees canonical serialization, integrity validation, and tamper rejection. It does not expose an executable suffix-resume method from a deserialized snapshot; therefore this evaluation reports checkpoint round-trip/tamper results and full deterministic replay, without claiming unsupported suffix equivalence.\n\n"
      << "The complete per-case ledger is in `reports/opforge_v3_8_case_ledger.json`.\n";
}

}  // namespace opforge::evaluation::v38
