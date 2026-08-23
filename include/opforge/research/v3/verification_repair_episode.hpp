#pragma once

#include "opforge/research/v3/proof_repair.hpp"
#include "opforge/research/v3/scheduler.hpp"
#include "opforge/research/v3/verification_feedback.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class VerificationRepairTermination {
  TargetProved,
  TargetFalsified,
  RelativeExhaustedOpen,
  RepairBudgetEnded,
  ResourceBudgetEnded,
  Unsupported,
  InvalidProblem
};

const char* to_string(VerificationRepairTermination value);

struct VerificationRepairInput {
  std::vector<VerificationFeedback> feedback_events;
  // Optional explicit controller projection. If set, it must equal the
  // active ProofRepairPolicy scope; no scope compatibility is guessed.
  std::string repair_scope_projection;

  std::string canonical() const;
};

struct VerificationRepairStepRecord {
  std::size_t sequence{0};
  StableId selected_agenda_item_id;
  AgendaItemKind item_kind{AgendaItemKind::ProofObligation};
  StableId feedback_id;
  StableId repair_action_id;
  StableId before_state_id;
  StableId after_state_id;
  bool feedback_applied_after_decision{false};
  bool strategy_rewritten_same_step{false};
  std::string action;
  std::string causal_change;

  std::string canonical() const;
};

struct VerificationRepairLineage {
  StableId initial_verification_request_id;
  StableId feedback_id;
  StableId target_obligation_id;
  StableId repair_plan_id;
  StableId repair_action_id;
  StableId premise_obligation_id;
  StableId premise_evidence_id;
  StableId reverification_request_id;
  StableId final_discharge_id;

  std::string canonical() const;
};

struct VerificationRepairEpisodeResult {
  StableId initial_state_id;
  StableId final_state_id;
  ResearchState final_state;
  ResearchAgenda final_agenda;
  VerificationRepairTermination termination{VerificationRepairTermination::RelativeExhaustedOpen};
  std::string termination_reason;
  ResearchSchedulingPolicy scheduling_policy;
  ProofRepairPolicy repair_policy;
  RepairResourceUsage resources;
  std::vector<VerificationFeedback> feedback_events;
  std::vector<ProofRepairAction> repair_actions;
  std::vector<ScheduleDecision> decisions;
  std::vector<AgendaReadinessTransition> readiness_transitions;
  std::vector<VerificationRepairStepRecord> steps;
  std::optional<VerificationRepairLineage> lineage;
  std::vector<std::string> causal_trace;
  std::size_t premises_established{0};
  std::size_t reverification_requests{0};
  std::size_t obligations_discharged_after_repair{0};
  std::size_t targets_proved_after_repair{0};
  std::string episode_digest;

  void refresh_digest();
  std::string canonical() const;
};

}  // namespace opforge::research::v3
