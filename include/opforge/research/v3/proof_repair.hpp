#pragma once

#include "opforge/research/v3/feedback.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

struct ResearchState;

enum class ProofRepairActionKind {
  OpenMissingPremise,
  ReplanRejectedProof,
  StructuralTypeRepair,
  IsolateUnsupportedObligation,
  SuspendBackendVerification,
  ValidateExactCounterexample,
  RouteDischargedObligation
};

enum class ProofRepairReadiness {
  Planned,
  Ready,
  Blocked,
  Suspended,
  Completed,
  Suppressed,
  Invalidated
};

const char* to_string(ProofRepairActionKind value);
const char* to_string(ProofRepairReadiness value);

struct RepairResourceUsage {
  std::size_t verification_feedback_events{0};
  std::size_t repair_plans_created{0};
  std::size_t repair_attempts{0};
  std::size_t successful_repairs{0};
  std::size_t repair_noops{0};
  std::size_t repair_repeat_suppressions{0};
  std::size_t repair_cycle_suppressions{0};
  std::size_t repair_suspensions{0};
  std::size_t backend_retry_events{0};
  std::size_t exact_counterexample_events{0};
  std::size_t repair_budget_exhausted{0};

  std::string canonical() const;
  bool empty() const;
};

struct ProofRepairPolicy {
  std::size_t max_feedback_events{32};
  std::size_t max_repair_plans{32};
  std::size_t max_repair_attempts{32};
  std::size_t max_backend_retries{1};
  std::size_t max_scheduler_iterations{24};
  bool feedback_projection_enabled{true};
  bool repair_planning_enabled{true};
  bool allow_type_repairs{true};
  bool allow_unsupported_isolation{true};
  bool allow_backend_suspend{true};
  std::string scope_id{"v3.7-safe-verification-feedback"};

  bool valid(std::string* reason = nullptr) const;
  std::string canonical() const;
};

struct ProofRepairAction {
  StableId stable_id;
  StableId feedback_id;
  StableId goal_id;
  StableId obligation_id;
  ProofRepairActionKind kind{ProofRepairActionKind::ReplanRejectedProof};
  ProofRepairReadiness readiness{ProofRepairReadiness::Planned};
  semantic::Context context;
  semantic::ValidityRegime regime;
  std::string scope_id;
  std::string feedback_scope_id;
  std::vector<StableId> assumption_scope;
  std::vector<StableId> dependency_ids;
  std::optional<semantic::ProofObligation> generated_obligation;
  std::string rationale;
  std::size_t attempt{0};
  std::size_t scheduler_iteration{0};

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

struct RepairPlanResult {
  bool planned{false};
  bool suppressed{false};
  enum class SuppressionKind { None, Repeat, Cycle } suppression_kind{SuppressionKind::None};
  std::string reason;
  ProofRepairAction action;
};

class ProofRepairPlanner {
public:
  RepairPlanResult plan(const ResearchState& state,
                        const VerificationFeedback& feedback,
                        const ProofRepairPolicy& policy,
                        std::size_t scheduler_iteration = 0) const;

  static bool is_repeat(const ResearchState& state, const ProofRepairAction& action);
  static bool is_cycle(const ResearchState& state, const ProofRepairAction& action);
};

}  // namespace opforge::research::v3
