#include "opforge/research/v3/verification_repair_episode.hpp"

#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/validation.hpp"
#include "opforge/research/v3/verification_dispatch.hpp"
#include "opforge/research/v3/verification_repair_handoff.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string values(std::string tag, const std::vector<T>& input, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(input.size());
  for (const auto& item : input) result.push_back(function(item));
  return list(std::move(tag), std::move(result), sort_values);
}

const VerificationFeedback* next_feedback(const VerificationRepairInput& input,
                                           const std::vector<StableId>& consumed,
                                           const StableId& obligation_id) {
  for (const auto& feedback : input.feedback_events) {
    if (std::find(consumed.begin(), consumed.end(), feedback.stable_id) != consumed.end()) continue;
    if (feedback.obligation_id == obligation_id || feedback.affected_identity == obligation_id) return &feedback;
  }
  return nullptr;
}

const ProofRepairAction* find_pending_action(const ResearchState& state, const StableId& id) {
  const auto found = std::find_if(state.pending_repairs.begin(), state.pending_repairs.end(),
                                  [&](const auto& action) { return action.stable_id == id; });
  return found == state.pending_repairs.end() ? nullptr : &*found;
}

TransitionResult apply_feedback_with_evidence_plan(const ResearchState& state, const StableId& target_id,
                                                   const VerificationFeedback& feedback) {
  ResearchState current = state;
  if (feedback.kind == VerificationFeedbackKind::ObligationDischarged) {
    if (!feedback.verification_request || !feedback.verification_certificate ||
        feedback.verification_certificate->validity != verification::CertificateValidity::Valid ||
        feedback.verification_certificate->result != verification::VerificationResultKind::VerifiedAtDeclaredLevel) {
      TransitionResult rejected;
      rejected.status = TransitionStatus::EpistemicViolation;
      rejected.reason = "positive repair closure requires a replay-valid Layer-19 certificate";
      rejected.state = state;
      return rejected;
    }
    const auto replay = verification::VerificationOrchestrator{}.replay_certificate(
        *feedback.verification_certificate, *feedback.verification_request, state.problem.theory);
    if (!replay.valid) {
      TransitionResult rejected;
      rejected.status = TransitionStatus::EpistemicViolation;
      rejected.reason = "positive repair closure certificate replay failed";
      rejected.state = state;
      return rejected;
    }
    const auto has_plan = std::any_of(current.proof_plans.begin(), current.proof_plans.end(), [&](const auto& plan) {
      return !plan.invalidated && std::find(plan.obligation_ids.begin(), plan.obligation_ids.end(),
                                             feedback.obligation_id) != plan.obligation_ids.end();
    });
    if (!has_plan) {
      ProofPlanRecord plan;
      plan.obligation_ids = {feedback.obligation_id};
      plan.refresh_id();
      const auto planned = ResearchLifecycle::attach_proof_plan(current, target_id, plan);
      if (!planned.applied()) return planned;
      current = planned.state;
    }
  }
  return ResearchLifecycle::record_verification_feedback(current, target_id, feedback);
}

bool terminal_target(const ResearchState& state, VerificationRepairTermination* termination) {
  if (state.termination == ResearchTermination::Proved) {
    if (termination) *termination = VerificationRepairTermination::TargetProved;
    return true;
  }
  if (state.termination == ResearchTermination::Falsified) {
    if (termination) *termination = VerificationRepairTermination::TargetFalsified;
    return true;
  }
  return false;
}

void refresh_action_status(ResearchState& state, const ProofRepairAction& source,
                           ProofRepairReadiness status) {
  auto action = source;
  action.readiness = status;
  const auto updated = ResearchLifecycle::record_repair_action(state, std::move(action));
  if (updated.applied()) state = updated.state;
}

}  // namespace

const char* to_string(VerificationRepairTermination value) {
  switch (value) {
    case VerificationRepairTermination::TargetProved: return "TARGET_PROVED";
    case VerificationRepairTermination::TargetFalsified: return "TARGET_FALSIFIED";
    case VerificationRepairTermination::RelativeExhaustedOpen: return "RELATIVE_EXHAUSTED_OPEN";
    case VerificationRepairTermination::RepairBudgetEnded: return "REPAIR_BUDGET_ENDED";
    case VerificationRepairTermination::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case VerificationRepairTermination::Unsupported: return "UNSUPPORTED_OPEN";
    case VerificationRepairTermination::InvalidProblem: return "INVALID_PROBLEM";
  }
  return "UNKNOWN";
}

std::string VerificationRepairInput::canonical() const {
  return list("verification_repair_input", {
      values("feedback", feedback_events, [](const auto& value) { return value.canonical(); }, false),
      repair_scope_projection}, false);
}

std::string VerificationRepairStepRecord::canonical() const {
  return list("verification_repair_step", {std::to_string(sequence), selected_agenda_item_id,
                                            to_string(item_kind), feedback_id, repair_action_id,
                                            before_state_id, after_state_id,
                                            feedback_applied_after_decision ? "feedback_after_decision" : "no_feedback",
                                            strategy_rewritten_same_step ? "rewritten" : "not_rewritten",
                                            action, causal_change}, false);
}

std::string VerificationRepairLineage::canonical() const {
  return list("verification_repair_lineage", {initial_verification_request_id, feedback_id,
                                                target_obligation_id,
                                                repair_plan_id, repair_action_id,
                                                premise_obligation_id, premise_evidence_id,
                                                reverification_request_id, final_discharge_id}, false);
}

std::string VerificationRepairEpisodeResult::canonical() const {
  std::vector<std::string> fields = {
      initial_state_id, final_state_id, final_state.canonical(), final_agenda.canonical(),
      to_string(termination), termination_reason, scheduling_policy.canonical(), repair_policy.canonical(),
      resources.canonical(), values("feedback", feedback_events, [](const auto& value) { return value.canonical(); }, false),
      values("repairs", repair_actions, [](const auto& value) { return value.canonical(); }, false),
      values("decisions", decisions, [](const auto& value) { return value.canonical(); }, false),
      values("transitions", readiness_transitions, [](const auto& value) { return value.canonical(); }, false),
      values("steps", steps, [](const auto& value) { return value.canonical(); }, false)};
  if (lineage.has_value()) fields.push_back(lineage->canonical());
  if (!causal_trace.empty()) fields.push_back(values("causal_trace", causal_trace,
                                                      [](const auto& value) { return value; }, false));
  if (premises_established != 0 || reverification_requests != 0 ||
      obligations_discharged_after_repair != 0 || targets_proved_after_repair != 0) {
    fields.push_back(list("repair_closure_metrics", {std::to_string(premises_established),
                                                       std::to_string(reverification_requests),
                                                       std::to_string(obligations_discharged_after_repair),
                                                       std::to_string(targets_proved_after_repair)}, false));
  }
  return list("verification_repair_episode", std::move(fields), false);
}

void VerificationRepairEpisodeResult::refresh_digest() {
  episode_digest = semantic::deterministic_id("v3.7-verification-repair-episode", canonical());
}

VerificationRepairEpisodeResult run_verification_feedback_repair_bounded(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy,
    const VerificationRepairInput& input) {
  VerificationRepairEpisodeResult result;
  result.scheduling_policy = scheduling_policy;
  result.repair_policy = repair_policy;
  ResearchState state = initial_state;
  state.refresh_id();
  VerificationRepairInput projected_input = input;
  if (!projected_input.repair_scope_projection.empty()) {
    if (projected_input.repair_scope_projection != repair_policy.scope_id) {
      result.termination = VerificationRepairTermination::InvalidProblem;
      result.termination_reason = "explicit feedback projection scope does not match repair policy";
      result.refresh_digest();
      return result;
    }
    for (auto& feedback : projected_input.feedback_events) {
      feedback = VerificationFeedbackProjector::project_to_repair_scope(
          feedback, projected_input.repair_scope_projection);
    }
  }
  result.initial_state_id = state.stable_id;
  result.final_state = state;
  result.final_state_id = state.stable_id;

  std::string reason;
  if (!scheduling_policy.valid(&reason) || !repair_policy.valid(&reason)) {
    result.termination = VerificationRepairTermination::InvalidProblem;
    result.termination_reason = reason;
    result.refresh_digest();
    return result;
  }
  const auto validation = ResearchProblemValidator{}.validate(state.problem);
  if (validation.status == ValidationStatus::Invalid) {
    result.termination = VerificationRepairTermination::InvalidProblem;
    result.termination_reason = "ResearchProblem validation is INVALID";
    result.refresh_digest();
    return result;
  }

  ResearchScheduler scheduler;
  ResearchFrontier frontier;
  ResearchAgenda previous_agenda;
  std::vector<StableId> consumed_feedback;

  for (std::size_t iteration = 0; iteration < repair_policy.max_scheduler_iterations; ++iteration) {
    VerificationRepairTermination terminal;
    if (terminal_target(state, &terminal)) {
      result.termination = terminal;
      result.termination_reason = "existing lifecycle target status reached";
      break;
    }
    if (result.resources.verification_feedback_events >= repair_policy.max_feedback_events ||
        result.resources.repair_plans_created >= repair_policy.max_repair_plans ||
        result.resources.repair_attempts >= repair_policy.max_repair_attempts) {
      result.resources.repair_budget_exhausted++;
      result.termination = VerificationRepairTermination::RepairBudgetEnded;
      result.termination_reason = "V3.7 feedback or repair budget ended";
      break;
    }

    // Feedback is planned only at the beginning of a later loop. This makes
    // the temporal no-same-step-rewrite rule explicit in the trace. In the
    // autonomous path, the handoff first projects eligible feedback that the
    // production verifier recorded in state.evidence into a fresh typed
    // VerificationRepairInput.
    const auto automatic_input = VerificationRepairHandoff::input_from_recorded_feedback(
        state, repair_policy);
    std::vector<VerificationFeedback> planning_feedback = projected_input.feedback_events;
    planning_feedback.insert(planning_feedback.end(), automatic_input.feedback_events.begin(),
                             automatic_input.feedback_events.end());
    for (std::size_t feedback_index = 0; feedback_index < planning_feedback.size(); ++feedback_index) {
      const auto& feedback = planning_feedback[feedback_index];
      // Positive evidence is consumed by the ordinary ProofObligation route
      // after that obligation is selected.  Planning a repair action for an
      // already discharged result would let bookkeeping starve the proof
      // agenda and would blur proof with repair.
      if (feedback.kind == VerificationFeedbackKind::ObligationDischarged) continue;
      const auto already_planned = std::any_of(state.repair_history.begin(), state.repair_history.end(),
                                               [&](const auto& action) { return action.feedback_id == feedback.stable_id; });
      if (already_planned || !repair_policy.repair_planning_enabled) continue;
      // Explicit legacy input remains source-compatible. State-owned
      // autonomous feedback must pass the strict typed eligibility contract.
      if (feedback_index >= projected_input.feedback_events.size()) {
        const auto eligibility = VerificationRepairHandoff::evaluate(state, feedback, repair_policy);
        if (!eligibility.repairable) continue;
      }
      const auto planned = ProofRepairPlanner{}.plan(state, feedback, repair_policy, iteration);
      if (planned.suppressed) {
        if (planned.suppression_kind == RepairPlanResult::SuppressionKind::Repeat) {
          ++result.resources.repair_repeat_suppressions;
        } else if (planned.suppression_kind == RepairPlanResult::SuppressionKind::Cycle) {
          ++result.resources.repair_cycle_suppressions;
        }
        continue;
      }
      if (!planned.planned) {
        ++result.resources.repair_noops;
        continue;
      }
      const auto recorded = ResearchLifecycle::record_repair_action(state, planned.action);
      if (!recorded.applied()) {
        ++result.resources.repair_noops;
        continue;
      }
      state = recorded.state;
      result.repair_actions.push_back(planned.action);
      ++result.resources.repair_plans_created;
      result.causal_trace.push_back("repair_item_created:" + planned.action.stable_id);
      if (feedback.kind == VerificationFeedbackKind::MissingPremise) {
        if (!result.lineage.has_value()) {
          VerificationRepairLineage lineage;
          lineage.initial_verification_request_id = feedback.request_id;
          lineage.feedback_id = feedback.stable_id;
          lineage.target_obligation_id = feedback.obligation_id;
          result.lineage = std::move(lineage);
        }
        if (result.lineage->repair_plan_id.empty() &&
            result.lineage->target_obligation_id == feedback.obligation_id) {
          result.lineage->repair_plan_id = semantic::deterministic_id(
              "v3.8c-r-repair-plan", planned.action.identity_canonical());
          result.lineage->repair_action_id = planned.action.stable_id;
        }
      }
    }

    auto agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, scheduling_policy);
    if (!previous_agenda.items().empty()) {
      agenda = scheduler.update_agenda(previous_agenda, state, frontier, state.lemma_repository, scheduling_policy);
      const auto transitions = scheduler.readiness_transitions(previous_agenda, agenda);
      result.readiness_transitions.insert(result.readiness_transitions.end(), transitions.begin(), transitions.end());
    }
    const auto selection = scheduler.select_next(agenda, scheduling_policy);
    if (!selection.selected) {
      result.termination = VerificationRepairTermination::RelativeExhaustedOpen;
      result.termination_reason = selection.reason;
      result.final_agenda = agenda;
      break;
    }
    auto decision = selection.decision;
    decision.sequence = result.decisions.size();
    result.decisions.push_back(decision);
    const auto* item = agenda.find(decision.selected_item_id);
    if (!item) {
      result.termination = VerificationRepairTermination::InvalidProblem;
      result.termination_reason = "selected repair agenda item disappeared";
      break;
    }

    VerificationRepairStepRecord step;
    step.sequence = result.steps.size();
    step.selected_agenda_item_id = item->agenda_item_id;
    step.item_kind = item->item_kind;
    step.before_state_id = state.stable_id;
    step.causal_change = item->causal_trigger;

    if (item->item_kind == AgendaItemKind::ProofObligation) {
      const auto* feedback = next_feedback(projected_input, consumed_feedback,
                                           item->related_state_ids.empty() ? StableId{} :
                                                                               item->related_state_ids.front());
      if (!item->related_obligation_ids.empty()) {
        feedback = next_feedback(projected_input, consumed_feedback,
                                 item->related_obligation_ids.front());
      }
      if (!feedback) {
        const auto obligation = std::find_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                                              [&](const auto& value) {
                                                if (!item->related_obligation_ids.empty())
                                                  return value.id == item->related_obligation_ids.front();
                                                return value.origin_id ==
                                                       (item->related_goal_ids.empty() ? StableId{} :
                                                        item->related_goal_ids.front());
                                              });
        if (obligation != state.open_proof_obligations.end()) {
          feedback = next_feedback(projected_input, consumed_feedback, obligation->id);
        }
      }
      std::optional<VerificationFeedback> generated_feedback;
      if (!feedback && state.problem.policy.enable_evidence_preserving_closure &&
          !item->related_obligation_ids.empty()) {
        const auto obligation = std::find_if(state.open_proof_obligations.begin(), state.open_proof_obligations.end(),
                                              [&](const auto& value) {
                                                return value.id == item->related_obligation_ids.front();
                                              });
        if (obligation != state.open_proof_obligations.end()) {
          const auto dispatched = dispatch_proof_obligation(state, *obligation);
          if (dispatched.request_created) {
            generated_feedback = dispatched.feedback;
            feedback = &*generated_feedback;
          }
        }
      }
      if (feedback && repair_policy.feedback_projection_enabled) {
        const auto target_id = item->related_goal_ids.empty() ? StableId{} : item->related_goal_ids.front();
        const auto applied = apply_feedback_with_evidence_plan(state, target_id, *feedback);
        if (!generated_feedback) consumed_feedback.push_back(feedback->stable_id);
        result.feedback_events.push_back(*feedback);
        ++result.resources.verification_feedback_events;
        if (feedback->kind == VerificationFeedbackKind::CounterexampleFound) ++result.resources.exact_counterexample_events;
        step.feedback_id = feedback->stable_id;
        step.feedback_applied_after_decision = true;
        result.causal_trace.push_back("verification_feedback_recorded:" + feedback->stable_id);
        if (generated_feedback.has_value() &&
            feedback->kind == VerificationFeedbackKind::MissingPremise && !result.lineage.has_value()) {
          VerificationRepairLineage lineage;
          lineage.initial_verification_request_id = feedback->request_id;
          lineage.feedback_id = feedback->stable_id;
          lineage.target_obligation_id = feedback->obligation_id;
          result.lineage = std::move(lineage);
        }
        step.action = applied.applied() ? "verifier feedback recorded after prior scheduling decision"
                                        : "verifier feedback rejected by existing trust/certificate firewall";
        if (applied.applied()) {
          state = applied.state;
          if (feedback->kind == VerificationFeedbackKind::ObligationDischarged &&
              result.lineage.has_value()) {
            if (!result.lineage->premise_obligation_id.empty() &&
                feedback->obligation_id == result.lineage->premise_obligation_id) {
              ++result.premises_established;
              result.lineage->premise_evidence_id = feedback->stable_id;
              result.causal_trace.push_back("premise_verified:" + feedback->stable_id);
            } else if (feedback->obligation_id == result.lineage->target_obligation_id) {
              ++result.reverification_requests;
              ++result.obligations_discharged_after_repair;
              result.lineage->reverification_request_id = feedback->request_id;
              result.lineage->final_discharge_id = feedback->stable_id;
              result.causal_trace.push_back("reverification_created:" + feedback->request_id);
              result.causal_trace.push_back("final_discharge:" + feedback->stable_id);
            }
          }
        }
      } else {
        step.action = repair_policy.feedback_projection_enabled ? "verification obligation remains open" :
                                                                    "feedback projection disabled; obligation remains open";
      }
    } else if (item->item_kind == AgendaItemKind::SuspendedTask) {
      const auto* action_handle = item->related_state_ids.size() > 1
                                      ? find_pending_action(state, item->related_state_ids[1])
                                      : nullptr;
      const auto* action = action_handle;
      if (action && (action->readiness == ProofRepairReadiness::Ready || action->readiness == ProofRepairReadiness::Planned)) {
        // Copy before any lifecycle call replaces the state and invalidates
        // pointers into pending_repairs.
        const auto action_copy = *action;
        const auto action_id = action_copy.stable_id;
        ++result.resources.repair_attempts;
        if (action_copy.generated_obligation.has_value()) {
          auto generated = *action_copy.generated_obligation;
          StableId obligation_goal_id = action_copy.goal_id;
          const auto parent_matches = [&](const auto& goals) {
            return std::any_of(goals.begin(), goals.end(), [&](const auto& goal) {
              return goal.stable_id == action_copy.goal_id &&
                     goal.judgment.canonical() != generated.target.canonical();
            });
          };
          if (parent_matches(state.active_goals) || parent_matches(state.solved_goals) ||
              parent_matches(state.unresolved_goals)) {
            // A typed missing premise is a real subgoal, not a relabelled
            // parent target.  It gets its own lifecycle identity so its
            // certificate can be checked against the correct context/target.
            GoalRecord premise_goal;
            premise_goal.judgment = generated.target;
            premise_goal.status = GoalStatus::Active;
            premise_goal.reason = "repair opened typed missing premise";
            premise_goal.refresh_id();
            const auto added = ResearchLifecycle::add_subgoal(state, premise_goal);
            if (!added.applied()) {
              ++result.resources.repair_noops;
              continue;
            }
            state = added.state;
            obligation_goal_id = premise_goal.stable_id;
            generated.origin_id = obligation_goal_id;
            generated.refresh_id();
          }
          const auto generated_obligation_id = generated.id;
          const auto opened = ResearchLifecycle::record_open_obligation(state, obligation_goal_id,
                                                                         std::move(generated));
          if (opened.applied()) {
            state = opened.state;
            ++result.resources.successful_repairs;
            result.causal_trace.push_back("repair_action_applied:" + action_id);
            result.causal_trace.push_back("premise_goal_created:" + obligation_goal_id);
            if (result.lineage.has_value()) {
              result.lineage->premise_obligation_id = generated_obligation_id;
            }
          } else {
            ++result.resources.repair_noops;
          }
        } else if (action_copy.kind == ProofRepairActionKind::SuspendBackendVerification ||
                   action_copy.kind == ProofRepairActionKind::IsolateUnsupportedObligation) {
          ++result.resources.repair_suspensions;
        }
        auto completed = action_copy;
        completed.readiness = action_copy.generated_obligation.has_value()
                                  ? ProofRepairReadiness::Completed
                                  : action_copy.readiness;
        refresh_action_status(state, completed, completed.readiness);
        step.repair_action_id = action_id;
        result.causal_trace.push_back("repair_item_selected:" + item->agenda_item_id);
        step.action = "bounded repair action executed after feedback in a later scheduler decision";
      } else {
        step.action = "repair task remains suspended or blocked; unrelated READY work is not reinterpreted";
      }
    } else {
      step.action = "unrelated READY research work continues while repair state is preserved";
    }

    state.refresh_id();
    step.after_state_id = state.stable_id;
    result.steps.push_back(std::move(step));
    previous_agenda = agenda;
    VerificationRepairTermination reached;
    if (terminal_target(state, &reached)) {
      if (reached == VerificationRepairTermination::TargetProved && result.lineage.has_value() &&
          !result.lineage->final_discharge_id.empty()) {
        ++result.targets_proved_after_repair;
        result.causal_trace.push_back("target_transition:TARGET_PROVED");
      }
      result.termination = reached;
      result.termination_reason = "accepted evidence reached a terminal lifecycle target after the scheduled step";
      break;
    }
    if (result.resources.verification_feedback_events >= repair_policy.max_feedback_events ||
        result.resources.repair_attempts >= repair_policy.max_repair_attempts) {
      result.resources.repair_budget_exhausted++;
      result.termination = VerificationRepairTermination::RepairBudgetEnded;
      result.termination_reason = "V3.7 repair bound reached after a complete scheduled step";
      break;
    }
  }

  if (result.termination == VerificationRepairTermination::RelativeExhaustedOpen &&
      result.steps.size() >= repair_policy.max_scheduler_iterations) {
    result.termination = VerificationRepairTermination::ResourceBudgetEnded;
    result.termination_reason = "scheduler iteration bound ended";
  }
  result.final_state = state;
  result.final_state.refresh_id();
  result.final_state_id = result.final_state.stable_id;
  if (result.final_agenda.items().empty()) {
    result.final_agenda = scheduler.build_agenda(state, frontier, state.lemma_repository, scheduling_policy);
  }
  result.refresh_digest();
  return result;
}

bool replay_verification_feedback_repair_matches(
    const ResearchState& initial_state,
    const ResearchSchedulingPolicy& scheduling_policy,
    const ProofRepairPolicy& repair_policy,
    const VerificationRepairInput& input,
    const VerificationRepairEpisodeResult& expected,
    std::string* reason) {
  const auto replayed = run_verification_feedback_repair_bounded(initial_state, scheduling_policy, repair_policy, input);
  if (replayed.episode_digest != expected.episode_digest || replayed.canonical() != expected.canonical()) {
    if (reason) *reason = "V3.7 decisions, feedback timing, repairs, state, or digest differs";
    return false;
  }
  return true;
}

}  // namespace opforge::research::v3
