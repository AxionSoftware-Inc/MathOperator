#include "opforge/research/v3/research_controller.hpp"

#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/verification_repair_handoff.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values,
                 bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string values(std::string tag, const std::vector<T>& input, F function,
                   bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(input.size());
  for (const auto& value : input) result.push_back(function(value));
  return list(std::move(tag), std::move(result), sort_values);
}

bool terminal(const ResearchState& state) {
  return state.termination == ResearchTermination::Proved ||
         state.termination == ResearchTermination::Falsified ||
         state.termination == ResearchTermination::InvalidProblem ||
         state.termination == ResearchTermination::UnsupportedLanguage ||
         state.termination == ResearchTermination::ResourceBudgetEnded;
}

enum class PreservedTypedReason {
  None,
  MissingPremise,
  UnsupportedLanguage
};

PreservedTypedReason strongest_unresolved_typed_reason(const ResearchState& state) {
  // A typed verifier cause is evidence about why the target remains open.  It
  // is not an axiom and it must never override an already reached proof or
  // falsification.  Unsupported feedback is only terminal when the verifier
  // did not explicitly permit bounded continuation.
  const bool unsupported = std::any_of(
      state.evidence.begin(), state.evidence.end(), [](const auto& feedback) {
        return feedback.kind == VerificationFeedbackKind::UnsupportedFormalFragment &&
               !feedback.allow_bounded_continuation;
      });
  if (unsupported) return PreservedTypedReason::UnsupportedLanguage;

  const bool missing_premise = std::any_of(
      state.evidence.begin(), state.evidence.end(), [](const auto& feedback) {
        return feedback.kind == VerificationFeedbackKind::MissingPremise;
      });
  if (missing_premise) return PreservedTypedReason::MissingPremise;
  return PreservedTypedReason::None;
}

const char* preserved_reason_text(PreservedTypedReason reason) {
  switch (reason) {
    case PreservedTypedReason::MissingPremise: return "typed unresolved missing premise";
    case PreservedTypedReason::UnsupportedLanguage: return "typed unsupported language";
    case PreservedTypedReason::None: break;
  }
  return "no stronger typed unresolved reason";
}

AutonomousResearchTermination map_termination(const ResearchState& state) {
  switch (state.termination) {
    case ResearchTermination::Proved: return AutonomousResearchTermination::TargetProved;
    case ResearchTermination::Falsified: return AutonomousResearchTermination::TargetFalsified;
    case ResearchTermination::ResourceBudgetEnded:
      return AutonomousResearchTermination::ResourceBudgetEnded;
    case ResearchTermination::UnsupportedLanguage:
      return AutonomousResearchTermination::UnsupportedLanguage;
    case ResearchTermination::InvalidProblem:
      return AutonomousResearchTermination::InvalidProblem;
    case ResearchTermination::Active:
    case ResearchTermination::SearchExhaustedRelative:
    case ResearchTermination::UnresolvedOpen:
      return AutonomousResearchTermination::Open;
  }
  return AutonomousResearchTermination::Open;
}

AutonomousStallReason classify_stall(const AutonomousResearchResult& result) {
  if (result.termination == AutonomousResearchTermination::UnsupportedLanguage)
    return AutonomousStallReason::UnsupportedLanguage;
  if (result.termination == AutonomousResearchTermination::ResourceBudgetEnded)
    return AutonomousStallReason::ResourceLimit;
  if (result.termination != AutonomousResearchTermination::Open)
    return AutonomousStallReason::None;
  if (std::any_of(result.final_agenda.items().begin(), result.final_agenda.items().end(),
                  [](const auto& item) {
                    return item.readiness == AgendaReadiness::BlockedDependency ||
                           item.readiness == AgendaReadiness::BlockedAssumption;
                  })) return AutonomousStallReason::BlockedDependency;
  if (!result.final_state.pending_repairs.empty())
    return AutonomousStallReason::WaitingForRepair;
  if (std::any_of(result.final_agenda.items().begin(), result.final_agenda.items().end(),
                  [](const auto& item) {
                    return (item.item_kind == AgendaItemKind::ProofObligation ||
                            item.item_kind == AgendaItemKind::LemmaVerification) &&
                           (item.readiness == AgendaReadiness::Suspended ||
                            item.readiness == AgendaReadiness::OpenUnknown ||
                            item.readiness == AgendaReadiness::BlockedVerification);
                  })) return AutonomousStallReason::WaitingForVerification;
  if (!result.bootstrap.decisions.empty() &&
      std::all_of(result.bootstrap.decisions.begin(), result.bootstrap.decisions.end(),
                  [](const auto& decision) {
                    return decision.classification == GoalBootstrapClass::Unsupported;
                  })) return AutonomousStallReason::NoSupportedStrategy;
  return AutonomousStallReason::NoNewCanonicalWork;
}

void append_scheduled_trace(AutonomousResearchResult& result,
                            const ScheduledResearchEpisodeResult& phase,
                            std::size_t& iteration) {
  for (const auto& step : phase.steps) {
    AutonomousTraceEvent event;
    event.iteration = iteration++;
    event.event_kind = "scheduled_production_step";
    event.problem_id = result.problem_id;
    event.state_id = step.after_state_id;
    event.agenda_item_id = step.agenda_item_id;
    event.strategy_id = step.strategy_id;
    event.intermediate_ids = step.new_conjecture_ids;
    event.lemma_ids = step.new_lemma_ids;
    event.detail = step.action;
    result.trace.push_back(std::move(event));
  }
}

void append_repair_trace(AutonomousResearchResult& result,
                         const VerificationRepairEpisodeResult& phase,
                         std::size_t& iteration) {
  for (const auto& step : phase.steps) {
    AutonomousTraceEvent event;
    event.iteration = iteration++;
    event.event_kind = "autonomous_verification_repair_step";
    event.problem_id = result.problem_id;
    event.state_id = step.after_state_id;
    event.agenda_item_id = step.selected_agenda_item_id;
    event.repair_ids = step.repair_action_id.empty()
                           ? std::vector<StableId>{}
                           : std::vector<StableId>{step.repair_action_id};
    event.detail = step.action;
    result.trace.push_back(std::move(event));
  }
}

void accumulate_integrity_metrics(AutonomousResearchResult& result,
                                  const ScheduledEpisodeMetrics& metrics) {
  result.false_trusted_promotions += metrics.false_trusted_promotions;
  result.false_falsifications += metrics.false_falsifications;
  result.negative_control_violations += metrics.negative_control_violations;
}

}  // namespace

const char* to_string(AutonomousResearchTermination value) {
  switch (value) {
    case AutonomousResearchTermination::TargetProved: return "TARGET_PROVED";
    case AutonomousResearchTermination::TargetFalsified: return "TARGET_FALSIFIED";
    case AutonomousResearchTermination::Open: return "OPEN";
    case AutonomousResearchTermination::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case AutonomousResearchTermination::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case AutonomousResearchTermination::InvalidProblem: return "INVALID_PROBLEM";
  }
  return "OPEN";
}

const char* to_string(AutonomousStallReason value) {
  switch (value) {
    case AutonomousStallReason::None: return "NONE";
    case AutonomousStallReason::NoSupportedStrategy: return "NO_SUPPORTED_STRATEGY";
    case AutonomousStallReason::BlockedDependency: return "BLOCKED_DEPENDENCY";
    case AutonomousStallReason::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case AutonomousStallReason::ResourceLimit: return "RESOURCE_LIMIT";
    case AutonomousStallReason::NoNewCanonicalWork: return "NO_NEW_CANONICAL_WORK";
    case AutonomousStallReason::WaitingForVerification: return "WAITING_FOR_VERIFICATION";
    case AutonomousStallReason::WaitingForRepair: return "WAITING_FOR_REPAIR";
  }
  return "NONE";
}

bool AutonomousResearchPolicy::valid(std::string* reason) const {
  if (max_orchestration_phases == 0) {
    if (reason) *reason = "max_orchestration_phases must be positive";
    return false;
  }
  if (scope_id.empty()) {
    if (reason) *reason = "autonomous scope_id must be declared";
    return false;
  }
  if (!control.valid(reason) || !scheduling.valid(reason) || !repair.valid(reason))
    return false;
  if (reason) reason->clear();
  return true;
}

std::string AutonomousResearchPolicy::canonical() const {
  return list("autonomous_research_policy",
              {control.canonical(), scheduling.canonical(), repair.canonical(),
               enable_repair_handoff ? "repair_handoff" : "no_repair_handoff",
               std::to_string(max_orchestration_phases), scope_id}, false);
}

std::string AutonomousTraceEvent::canonical() const {
  return list("autonomous_trace_event",
              {std::to_string(iteration), event_kind, problem_id, state_id, goal_id,
               agenda_item_id, strategy_id,
               values("intermediates", intermediate_ids,
                      [](const auto& value) { return value; }),
               values("obligations", obligation_ids,
                      [](const auto& value) { return value; }),
               values("lemmas", lemma_ids,
                      [](const auto& value) { return value; }),
               values("repairs", repair_ids,
                      [](const auto& value) { return value; }), detail}, false);
}

void AutonomousResearchResult::refresh_digest() {
  result_digest = semantic::deterministic_id("v3.8c-s-autonomous-research", canonical());
}

std::string AutonomousResearchResult::canonical() const {
  return list("autonomous_research_result",
              {problem_id, initial_state_id, root_goal_id, bootstrap.canonical(),
               values("scheduled_phases", scheduled_phases,
                      [](const auto& value) { return value.canonical(); }, false),
               repair_phase ? repair_phase->canonical() : "no_repair_phase",
               final_state.canonical(), final_frontier.canonical(), final_agenda.canonical(),
               to_string(termination), to_string(stall_reason), termination_reason,
               values("trace", trace,
                      [](const auto& value) { return value.canonical(); }, false),
               checkpoint.canonical(), std::to_string(orchestration_phases),
               std::to_string(strategy_executions),
               std::to_string(verification_requests), std::to_string(lemma_promotions),
               std::to_string(lemma_reuse_events), std::to_string(backtracks),
               std::to_string(repairs), std::to_string(false_trusted_promotions),
               std::to_string(false_falsifications),
               std::to_string(negative_control_violations)}, false);
}

AutonomousResearchResult ResearchController::run_autonomous_research(
    const ResearchProblem& problem,
    const AutonomousResearchPolicy& policy) const {
  AutonomousResearchResult result;
  AutonomousResearchPolicy effective_policy = policy;
  effective_policy.control.enable_autonomous_goal_bootstrap = true;
  ResearchProblem normalized = problem;
  if (normalized.stable_id.empty()) normalized.refresh_id();
  result.problem_id = normalized.stable_id;

  std::string policy_reason;
  if (!effective_policy.valid(&policy_reason)) {
    result.termination = AutonomousResearchTermination::InvalidProblem;
    result.termination_reason = policy_reason;
    result.refresh_digest();
    return result;
  }

  const auto initialized = ResearchLifecycle::initialize(normalized);
  result.initial_state_id = initialized.state.stable_id;
  if (!initialized.state.active_goals.empty())
    result.root_goal_id = initialized.state.active_goals.front().stable_id;

  std::size_t trace_iteration = 0;
  result.trace.push_back({trace_iteration++, "problem_initialized", result.problem_id,
                          result.initial_state_id, result.root_goal_id, {}, {}, {}, {}, {}, {},
                          "ResearchProblem initialized through ResearchLifecycle"});

  result.bootstrap = GoalAgendaBootstrapper{}.materialize(
      initialized.state, effective_policy.control, effective_policy.scheduling);
  for (const auto& decision : result.bootstrap.decisions) {
    AutonomousTraceEvent event;
    event.iteration = trace_iteration++;
    event.event_kind = "goal_bootstrap_decision";
    event.problem_id = result.problem_id;
    event.state_id = result.bootstrap.state.stable_id;
    event.goal_id = decision.goal_id;
    event.intermediate_ids = decision.candidate_ids;
    event.obligation_ids = decision.obligation_ids;
    event.detail = std::string(to_string(decision.classification)) + ": " + decision.reason;
    result.trace.push_back(std::move(event));
  }

  ResearchState state = result.bootstrap.state;
  ResearchFrontier frontier = result.bootstrap.frontier;
  ResearchAgenda agenda = result.bootstrap.agenda;

  if (!terminal(state) && initialized.validation.status == ValidationStatus::Valid) {
    auto phase = run_scheduled_bounded(state, effective_policy.control,
                                       effective_policy.scheduling, {});
    result.strategy_executions += phase.metrics.strategy_executions;
    result.verification_requests += phase.resources.verification_requests;
    result.lemma_promotions += phase.metrics.trusted_knowledge_progress;
    result.lemma_reuse_events += phase.metrics.trusted_lemma_reuse_events;
    result.backtracks += phase.metrics.backtracks;
    accumulate_integrity_metrics(result, phase.metrics);
    state = phase.final_state;
    frontier = phase.final_frontier;
    agenda = phase.final_agenda;
    append_scheduled_trace(result, phase, trace_iteration);
    result.scheduled_phases.push_back(std::move(phase));
    ++result.orchestration_phases;
  }

  if (!terminal(state) && effective_policy.enable_repair_handoff &&
      !VerificationRepairHandoff::input_from_recorded_feedback(state, effective_policy.repair)
           .feedback_events.empty()) {
    auto repair = run_autonomous_verification_feedback_repair_bounded(
        state, effective_policy.scheduling, effective_policy.repair);
    result.repairs += repair.resources.successful_repairs;
    result.verification_requests += repair.resources.verification_feedback_events;
    state = repair.final_state;
    agenda = repair.final_agenda;
    append_repair_trace(result, repair, trace_iteration);
    result.repair_phase = std::move(repair);
    ++result.orchestration_phases;
  }

  if (!terminal(state) && result.orchestration_phases < effective_policy.max_orchestration_phases &&
      result.repair_phase.has_value()) {
    auto phase = run_scheduled_bounded(state, effective_policy.control,
                                       effective_policy.scheduling, {});
    result.strategy_executions += phase.metrics.strategy_executions;
    result.verification_requests += phase.resources.verification_requests;
    result.lemma_promotions += phase.metrics.trusted_knowledge_progress;
    result.lemma_reuse_events += phase.metrics.trusted_lemma_reuse_events;
    result.backtracks += phase.metrics.backtracks;
    accumulate_integrity_metrics(result, phase.metrics);
    state = phase.final_state;
    frontier = phase.final_frontier;
    agenda = phase.final_agenda;
    append_scheduled_trace(result, phase, trace_iteration);
    result.scheduled_phases.push_back(std::move(phase));
    ++result.orchestration_phases;
  }

  result.final_state = state;
  result.final_state.refresh_id();
  result.final_frontier = frontier;
  result.final_agenda = agenda;
  result.termination = map_termination(result.final_state);
  const auto preserved_typed_reason = strongest_unresolved_typed_reason(result.final_state);
  if (initialized.validation.status == ValidationStatus::Invalid)
    result.termination = AutonomousResearchTermination::InvalidProblem;
  else if (initialized.validation.status == ValidationStatus::Unsupported)
    result.termination = AutonomousResearchTermination::UnsupportedLanguage;
  else if (result.termination != AutonomousResearchTermination::TargetProved &&
           result.termination != AutonomousResearchTermination::TargetFalsified &&
           preserved_typed_reason == PreservedTypedReason::UnsupportedLanguage)
    result.termination = AutonomousResearchTermination::UnsupportedLanguage;
  else if (result.termination != AutonomousResearchTermination::TargetProved &&
           result.termination != AutonomousResearchTermination::TargetFalsified &&
           preserved_typed_reason == PreservedTypedReason::MissingPremise)
    // Keep the public outcome OPEN while retaining the stronger typed reason
    // below.  Resource exhaustion is a termination cause, not a scientific
    // outcome, and must not erase a missing-premise finding.
    result.termination = AutonomousResearchTermination::Open;
  else if (result.termination == AutonomousResearchTermination::Open &&
           std::any_of(result.scheduled_phases.begin(), result.scheduled_phases.end(),
                       [](const auto& phase) {
                         return phase.termination == ScheduledTermination::ResourceBudgetEnded;
                       })) {
    result.termination = AutonomousResearchTermination::ResourceBudgetEnded;
  }
  result.stall_reason = classify_stall(result);
  if (preserved_typed_reason != PreservedTypedReason::None &&
      result.termination == AutonomousResearchTermination::Open) {
    result.termination_reason = std::string("bounded autonomous work preserved ") +
                                preserved_reason_text(preserved_typed_reason);
  } else {
    result.termination_reason = terminal(result.final_state)
                                    ? std::string("production lifecycle reached ") +
                                          to_string(result.final_state.termination)
                                    : std::string("bounded autonomous work ended with ") +
                                          to_string(result.stall_reason);
  }
  result.trace.push_back({trace_iteration++, "research_terminated", result.problem_id,
                          result.final_state.stable_id, result.root_goal_id, {}, {}, {}, {}, {}, {},
                          result.termination_reason});

  result.checkpoint.problem = result.final_state.problem;
  result.checkpoint.state = result.final_state;
  result.checkpoint.frontier = result.final_frontier;
  result.checkpoint.agenda = result.final_agenda;
  result.checkpoint.lemma_repository = result.final_state.lemma_repository;
  result.checkpoint.failure_memory = result.final_state.failure_memory;
  result.checkpoint.resources = result.scheduled_phases.empty()
                                    ? SchedulingResourceUsage{}
                                    : result.scheduled_phases.back().resources;
  result.checkpoint.scheduler_iteration = result.trace.size();
  result.checkpoint.control_policy = effective_policy.control;
  result.checkpoint.scheduling_policy = effective_policy.scheduling;
  result.checkpoint.refresh_id();
  result.refresh_digest();
  return result;
}

bool ResearchController::replay_autonomous_research_matches(
    const ResearchProblem& problem, const AutonomousResearchPolicy& policy,
    const AutonomousResearchResult& expected, std::string* reason) const {
  const auto replayed = run_autonomous_research(problem, policy);
  if (replayed.result_digest != expected.result_digest ||
      replayed.canonical() != expected.canonical()) {
    if (reason) *reason = "autonomous bootstrap, scheduling, repair, checkpoint, or trace differs";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

}  // namespace opforge::research::v3
