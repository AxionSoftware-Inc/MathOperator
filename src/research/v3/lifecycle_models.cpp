#include "opforge/research/v3/artifact.hpp"
#include "opforge/research/v3/goal.hpp"
#include "opforge/research/v3/transition.hpp"

#include <algorithm>
#include <sstream>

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
std::string canonical_values(std::string tag, const std::vector<T>& values, F function,
                             bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  return list(std::move(tag), std::move(result), sort_values);
}

template <typename T>
std::string optional_canonical(const std::optional<T>& value) {
  return value ? value->canonical() : "none";
}

}  // namespace

const char* to_string(GoalStatus value) {
  switch (value) {
    case GoalStatus::Active: return "active";
    case GoalStatus::SolvedStructurally: return "solved_structurally";
    case GoalStatus::ProofPending: return "proof_pending";
    case GoalStatus::Proved: return "proved";
    case GoalStatus::Falsified: return "falsified";
    case GoalStatus::Unsupported: return "unsupported";
    case GoalStatus::Unresolved: return "unresolved";
    case GoalStatus::Invalidated: return "invalidated";
  }
  return "unknown";
}

std::string GoalRecord::identity_canonical() const {
  std::vector<std::string> fields = {
      judgment.canonical(), canonical_values("dependencies", dependencies,
                                             [](const auto& value) { return value; })};
  if (!parent_goal_id.empty()) {
    fields.push_back(parent_goal_id);
    fields.push_back(to_string(parent_dependency_kind));
    fields.push_back(to_string(parent_aggregation));
  }
  return list("goal_identity", std::move(fields), false);
}

void GoalRecord::refresh_id() { stable_id = semantic::deterministic_id("research-goal", identity_canonical()); }

std::string GoalRecord::canonical() const {
  return list("goal", {identity_canonical(), to_string(status),
                        canonical_values("evidence", evidence_refs, [](const auto& value) { return value; }), reason},
              false);
}

const char* to_string(TrustRoute value) {
  switch (value) {
    case TrustRoute::ExactVerificationCertificate: return "exact_verification_certificate";
    case TrustRoute::FormalVerificationCertificate: return "formal_verification_certificate";
    case TrustRoute::TrustedStructuralDerivation: return "trusted_structural_derivation";
  }
  return "unknown";
}

std::string DerivedLemma::identity_canonical() const {
  return list("lemma_identity", {statement.canonical(), canonical_values("dependencies", dependencies,
                                                                         [](const auto& value) { return value; }),
                                  canonical_values("evidence", evidence_refs,
                                                   [](const auto& value) { return value; }),
                                  to_string(route)}, false);
}

void DerivedLemma::refresh_id() { stable_id = semantic::deterministic_id("derived-lemma", identity_canonical()); }

std::string DerivedLemma::canonical() const {
  return list("derived_lemma", {identity_canonical(), invalidated ? "invalidated" : "trusted"}, false);
}

std::string ProofPlanRecord::identity_canonical() const {
  return list("proof_plan_identity", {canonical_values("dependencies", dependencies,
                                                         [](const auto& value) { return value; }),
                                       canonical_values("obligations", obligation_ids,
                                                         [](const auto& value) { return value; })}, false);
}

void ProofPlanRecord::refresh_id() { stable_id = semantic::deterministic_id("research-proof-plan", identity_canonical()); }

std::string ProofPlanRecord::canonical() const {
  return list("proof_plan", {identity_canonical(), invalidated ? "invalidated" : "valid", status}, false);
}

const char* to_string(TransitionKind value) {
  switch (value) {
    case TransitionKind::AddSubgoal: return "add_subgoal";
    case TransitionKind::RecordGoalDependency: return "record_goal_dependency";
    case TransitionKind::RecordStructuralSolution: return "record_structural_solution";
    case TransitionKind::RecordOpenObligation: return "record_open_obligation";
    case TransitionKind::AttachProofPlan: return "attach_proof_plan";
    case TransitionKind::RecordVerificationFeedback: return "record_verification_feedback";
    case TransitionKind::RecordFailure: return "record_failure";
    case TransitionKind::RecordStrategyAttempt: return "record_strategy_attempt";
    case TransitionKind::AcceptVerifiedLemma: return "accept_verified_lemma";
    case TransitionKind::InvalidateDependency: return "invalidate_dependency";
    case TransitionKind::RecordLemmaCandidate: return "record_lemma_candidate";
    case TransitionKind::PromoteLemma: return "promote_lemma";
    case TransitionKind::RecordLemmaReuse: return "record_lemma_reuse";
    case TransitionKind::RecordRepairAction: return "record_repair_action";
    case TransitionKind::ConsumeResources: return "consume_resources";
  }
  return "unknown";
}

const char* to_string(TransitionStatus value) {
  switch (value) {
    case TransitionStatus::Applied: return "applied";
    case TransitionStatus::InvalidPrerequisite: return "invalid_prerequisite";
    case TransitionStatus::EpistemicViolation: return "epistemic_violation";
    case TransitionStatus::ResourceBudgetEnded: return "resource_budget_ended";
    case TransitionStatus::ReplayIntegrityFailure: return "replay_integrity_failure";
  }
  return "unknown";
}

std::string TransitionCommand::canonical() const {
  std::vector<std::string> fields = {to_string(kind), target_id, optional_canonical(goal),
                                     optional_canonical(obligation), optional_canonical(proof_plan),
                                     optional_canonical(feedback), optional_canonical(failure),
                                     optional_canonical(strategy_attempt),
                                     optional_canonical(lemma),
                                     optional_canonical(lemma_record),
                                     optional_canonical(promotion_evidence),
                                     optional_canonical(lemma_consumer)};
  // Keep the V3.1-V3.6 identity stable when no V3.7 repair command is
  // present. Repair commands explicitly opt into the extended projection.
  if (repair_action.has_value()) fields.push_back(optional_canonical(repair_action));
  fields.push_back(canonical_values("dependencies", dependencies,
                                    [](const auto& value) { return value; }));
  fields.push_back(resources.canonical());
  return list("transition_command", std::move(fields), false);
}

std::string TransitionRecord::canonical() const {
  return list("transition", {std::to_string(sequence), command.canonical()}, false);
}

std::string TransitionRecord::audit_canonical() const {
  return list("transition_audit", {std::to_string(sequence), before_state_id, after_state_id,
                                    command.canonical()}, false);
}

}  // namespace opforge::research::v3
