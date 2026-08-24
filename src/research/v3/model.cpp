#include "opforge/research/v3/conjecture.hpp"
#include "opforge/research/v3/feedback.hpp"
#include "opforge/research/v3/failure.hpp"
#include "opforge/research/v3/problem.hpp"
#include "opforge/research/v3/strategy.hpp"
#include "opforge/research/v3/trace.hpp"

#include <algorithm>
#include <cctype>
#include <initializer_list>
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
std::string canonical_values(std::string tag, const std::vector<T>& values, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  return list(std::move(tag), std::move(result), sort_values);
}

std::string optional_judgment(const std::optional<semantic::Judgment>& judgment) {
  return judgment ? judgment->canonical() : "none";
}

bool contains_evaluator_token(const std::string& value) {
  std::string lowered;
  lowered.reserve(value.size());
  for (const auto character : value) {
    lowered.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
  }
  for (const auto* token : {"gold", "scorer", "expected", "benchmark", "case_id", "case-id"}) {
    if (lowered.find(token) != std::string::npos) return true;
  }
  return false;
}

}  // namespace

std::string ResourceBudget::canonical() const {
  return list("resource_budget", {std::to_string(max_transitions), std::to_string(max_generated_states),
                                  std::to_string(max_active_goals), std::to_string(max_proof_obligations),
                                  std::to_string(max_verification_requests), std::to_string(max_strategy_attempts),
                                  std::to_string(max_structural_budget), std::to_string(max_verification_budget),
                                  std::to_string(max_runtime_ms)}, false);
}

std::string ResourceUsage::canonical() const {
  return list("resource_usage", {std::to_string(transitions), std::to_string(generated_states),
                                 std::to_string(active_goals), std::to_string(proof_obligations),
                                 std::to_string(verification_requests), std::to_string(strategy_attempts),
                                 std::to_string(consumed_structural_budget),
                                 std::to_string(consumed_verification_budget), std::to_string(runtime_ms)}, false);
}

std::string ResearchMetadata::canonical() const {
  return list("metadata", {problem_id, provenance, theory_version,
                            canonical_values("constructors", allowed_constructor_families,
                                              [](const auto& value) { return value; }),
                            canonical_values("bounds", bounds, [](const auto& value) { return value; }),
                            resources.canonical()}, false);
}

const char* to_string(ResearchQuestionKind value) {
  switch (value) {
    case ResearchQuestionKind::TargetJudgment: return "target_judgment";
    case ResearchQuestionKind::Existence: return "existence";
    case ResearchQuestionKind::Equivalence: return "equivalence";
    case ResearchQuestionKind::Implication: return "implication";
    case ResearchQuestionKind::Construction: return "construction";
    case ResearchQuestionKind::Obstruction: return "obstruction";
    case ResearchQuestionKind::Classification: return "classification";
    case ResearchQuestionKind::OpenEnded: return "open_ended";
  }
  return "unknown";
}

const char* to_string(ResearchTermination value) {
  switch (value) {
    case ResearchTermination::Active: return "active";
    case ResearchTermination::Proved: return "proved";
    case ResearchTermination::Falsified: return "falsified";
    case ResearchTermination::SearchExhaustedRelative: return "search_exhausted_relative";
    case ResearchTermination::ResourceBudgetEnded: return "resource_budget_ended";
    case ResearchTermination::UnsupportedLanguage: return "unsupported_language";
    case ResearchTermination::UnresolvedOpen: return "unresolved_open";
    case ResearchTermination::InvalidProblem: return "invalid_problem";
  }
  return "unknown";
}

const char* to_string(FailureReason value) {
  switch (value) {
    case FailureReason::TypeMismatch: return "type_mismatch";
    case FailureReason::MissingPremise: return "missing_premise";
    case FailureReason::UnsupportedLanguage: return "unsupported_language";
    case FailureReason::UnsupportedConstructor: return "unsupported_constructor";
    case FailureReason::Contradiction: return "contradiction";
    case FailureReason::SearchSpaceExhaustedRelative: return "search_space_exhausted_relative";
    case FailureReason::ResourceBudgetEnded: return "resource_budget_ended";
    case FailureReason::ProofObligationUnsupported: return "proof_obligation_unsupported";
    case FailureReason::FormalProofRejected: return "formal_proof_rejected";
    case FailureReason::CounterexampleFound: return "counterexample_found";
    case FailureReason::NoProgress: return "no_progress";
    case FailureReason::DuplicateState: return "duplicate_state";
    case FailureReason::InvalidStrategyPrecondition: return "invalid_strategy_precondition";
  }
  return "unknown";
}

std::string ResearchQuestion::canonical() const {
  return list("question", {to_string(kind), optional_judgment(target_judgment), subject, relation,
                            canonical_values("requested", requested_objects,
                                              [](const auto& value) { return value; }, false)}, false);
}

std::string ResearchScope::canonical() const {
  return list("scope", {canonical_values("theory_slices", theory_slices, [](const auto& value) { return value; }),
                         canonical_values("constructors", allowed_constructor_families,
                                           [](const auto& value) { return value; }),
                         canonical_values("bounds", bounds, [](const auto& value) { return value; }),
                         resources.canonical()}, false);
}

std::string ResearchPolicy::canonical() const {
  std::vector<std::string> fields = {deterministic ? "deterministic" : "non_deterministic",
                                     allow_numeric_guidance ? "numeric_guidance" : "no_numeric_guidance",
                                     allow_runtime_llm ? "runtime_llm" : "no_runtime_llm",
                                     allow_automatic_trust_promotion ? "auto_trust" : "no_auto_trust",
                                     allow_unrestricted_linear_combinations ? "unrestricted_linear" : "bounded_linear",
                                     selection_policy};
  // Omit the opt-in marker when disabled so legacy problem identities remain
  // byte-for-byte stable.  An enabled closure pipeline is intentionally part
  // of the declared problem policy and therefore receives a distinct ID.
  if (enable_evidence_preserving_closure) fields.push_back("evidence_preserving_closure_v1");
  return list("policy", std::move(fields), false);
}

std::string ResearchKnowledge::canonical() const {
  std::vector<std::string> fields = {canonical_values("axioms", axioms, [](const auto& value) { return value.canonical(); }),
                             canonical_values("trusted", trusted_facts, [](const auto& value) { return value.canonical(); }),
                             canonical_values("derived_trusted", derived_trusted_facts,
                                               [](const auto& value) { return value.canonical(); }),
                             canonical_values("open_obligations", open_obligations,
                                               [](const auto& value) { return value.canonical(); }),
                             canonical_values("unresolved", unresolved_propositions,
                                               [](const auto& value) { return value.canonical(); }),
                             canonical_values("forbidden", forbidden_assumptions,
                                               [](const auto& value) { return value.canonical(); })};
  // Preserve all historical problem identities when no V3.8C-S declaration
  // is present.
  if (!goal_dependencies.empty()) {
    fields.push_back(canonical_values("goal_dependencies", goal_dependencies,
                                      [](const auto& value) { return value.canonical(); }));
  }
  return list("knowledge", std::move(fields), false);
}

void ResearchProblem::refresh_id() { stable_id = semantic::deterministic_id("research-problem", canonical()); }

std::string ResearchProblem::canonical() const {
  std::vector<std::string> fields = {theory.canonical(), context.canonical(), question.canonical(), scope.canonical(),
                                     policy.canonical(), knowledge.canonical(), metadata.canonical()};
  // Empty contracts preserve the V3.1-V3.7 semantic identity. Once a
  // contract is supplied it becomes part of the problem identity.
  if (!relation_contracts.empty()) {
    fields.insert(fields.begin() + 5,
                  canonical_values("relation_contracts", relation_contracts,
                                   [](const auto& value) { return value.canonical(); }));
  }
  return list("research_problem", std::move(fields), false);
}

bool ResearchProblem::valid(std::string* reason) const {
  if (metadata.problem_id.empty()) {
    if (reason) *reason = "human-facing problem identifier is required";
    return false;
  }
  if (!policy.deterministic) {
    if (reason) *reason = "V3.0 requires deterministic policy";
    return false;
  }
  if (policy.allow_runtime_llm) {
    if (reason) *reason = "runtime LLM is forbidden in mathematical discovery";
    return false;
  }
  if (policy.allow_numeric_guidance) {
    if (reason) *reason = "numeric evidence may not guide structural discovery";
    return false;
  }
  if (policy.allow_automatic_trust_promotion) {
    if (reason) *reason = "proposed artifacts require explicit versioned acceptance";
    return false;
  }
  if (!relation_contracts_valid(*this, reason)) return false;
  for (const auto& dependency : knowledge.goal_dependencies) {
    if (!dependency.valid_for(context, reason)) return false;
  }
  if (reason) reason->clear();
  return true;
}

const char* to_string(ConjectureStatus value) {
  switch (value) {
    case ConjectureStatus::Generated: return "generated";
    case ConjectureStatus::StructurallySupported: return "structurally_supported";
    case ConjectureStatus::Open: return "open";
    case ConjectureStatus::ProofPlanGenerated: return "proof_plan_generated";
    case ConjectureStatus::FormallyVerified: return "formally_verified";
    case ConjectureStatus::ExactlyVerified: return "exactly_verified";
    case ConjectureStatus::Falsified: return "falsified";
    case ConjectureStatus::Rejected: return "rejected";
    case ConjectureStatus::Unsupported: return "unsupported";
    case ConjectureStatus::InvalidatedByDependency: return "invalidated_by_dependency";
  }
  return "unknown";
}

const char* to_string(NoveltyStatus value) {
  switch (value) {
    case NoveltyStatus::DuplicateKnownTheorem: return "duplicate_known_theorem";
    case NoveltyStatus::EquivalentKnownTheorem: return "equivalent_known_theorem";
    case NoveltyStatus::SyntacticVariant: return "syntactic_variant";
    case NoveltyStatus::GenuineStructuralCandidate: return "genuine_structural_candidate";
    case NoveltyStatus::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(EvidenceStatus value) {
  switch (value) {
    case EvidenceStatus::None: return "none";
    case EvidenceStatus::Structural: return "structural";
    case EvidenceStatus::Exact: return "exact";
    case EvidenceStatus::Formal: return "formal";
    case EvidenceStatus::Counterexample: return "counterexample";
    case EvidenceStatus::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(UtilityStatus value) {
  switch (value) {
    case UtilityStatus::DirectlyAdvancesTarget: return "directly_advances_target";
    case UtilityStatus::ReducesProofObligations: return "reduces_proof_obligations";
    case UtilityStatus::BridgesSubproblems: return "bridges_subproblems";
    case UtilityStatus::SimplifiesStructure: return "simplifies_structure";
    case UtilityStatus::PotentiallyRelevant: return "potentially_relevant";
    case UtilityStatus::Irrelevant: return "irrelevant";
    case UtilityStatus::Unknown: return "unknown";
  }
  return "unknown";
}

std::string Conjecture::identity_canonical() const {
  // Identity is mathematical content plus required context/regime only.
  // Generation order, labels, provenance, and dependency presentation are
  // intentionally excluded so equivalent production runs share the ID.
  return list("conjecture_identity", {statement.canonical(), required_context.canonical(), regime.canonical()}, false);
}

void Conjecture::refresh_id() { stable_id = semantic::deterministic_id("conjecture", identity_canonical()); }

std::string Conjecture::canonical() const {
  return list("conjecture", {identity_canonical(), generation_reason, generation_schema,
                              canonical_values("visible_facts", visible_fact_ids,
                                               [](const auto& value) { return value; }),
                              canonical_values("constructed", constructed_expressions,
                                               [](const auto& value) { return value; }, false),
                              target_restatement ? "target_restatement" : "not_target_restatement",
                              intermediate_claim ? "intermediate_claim" : "not_intermediate_claim",
                              canonical_values("dependencies", dependencies,
                                               [](const auto& value) { return value; }),
                              to_string(novelty), to_string(status), to_string(evidence), to_string(utility)}, false);
}

const char* to_string(StrategyFamily value) {
  switch (value) {
    case StrategyFamily::DirectSynthesis: return "direct_synthesis";
    case StrategyFamily::DecomposeTarget: return "decompose_target";
    case StrategyFamily::BackwardReduction: return "backward_reduction";
    case StrategyFamily::AuxiliaryLemma: return "auxiliary_lemma";
    case StrategyFamily::ContradictionAttempt: return "contradiction_attempt";
    case StrategyFamily::Specialization: return "specialization";
    case StrategyFamily::Generalization: return "generalization";
    case StrategyFamily::InvariantSearch: return "invariant_search";
    case StrategyFamily::EquivalentReformulation: return "equivalent_reformulation";
    case StrategyFamily::ConstructCounterexample: return "construct_counterexample";
    case StrategyFamily::IntroduceIntermediateObject: return "introduce_intermediate_object";
  }
  return "unknown";
}

const char* to_string(StrategyTermination value) {
  switch (value) {
    case StrategyTermination::NotTerminated: return "not_terminated";
    case StrategyTermination::Completed: return "completed";
    case StrategyTermination::Failed: return "failed";
    case StrategyTermination::Abandoned: return "abandoned";
    case StrategyTermination::BudgetEnded: return "budget_ended";
    case StrategyTermination::SearchExhaustedRelative: return "search_exhausted_relative";
  }
  return "unknown";
}

std::string Strategy::identity_canonical() const {
  return list("strategy_identity", {to_string(family), intended_effect,
                                     canonical_values("prerequisites", prerequisites,
                                                       [](const auto& value) { return value; }),
                                     canonical_values("subgoals", generated_subgoal_kinds,
                                                       [](const auto& value) { return value; }, false),
                                     resource_budget.canonical()}, false);
}

void Strategy::refresh_id() { stable_id = semantic::deterministic_id("strategy", identity_canonical()); }

std::string Strategy::canonical() const { return identity_canonical(); }

std::string StrategyAttempt::identity_canonical() const {
  return list("strategy_attempt_identity", {strategy_id, state_id,
                                             canonical_values("consumed", consumed_facts,
                                                               [](const auto& value) { return value; }),
                                             canonical_values("subgoals", generated_subgoals,
                                                               [](const auto& value) { return value; }),
                                             canonical_values("artifacts", output_artifacts,
                                                               [](const auto& value) { return value; }),
                                             replay_information}, false);
}

void StrategyAttempt::refresh_id() { stable_id = semantic::deterministic_id("strategy-attempt", identity_canonical()); }

std::string StrategyAttempt::canonical() const {
  return list("strategy_attempt", {identity_canonical(), to_string(termination),
                                   failure_reason ? to_string(*failure_reason) : "none", resources.canonical()}, false);
}

std::string FailureRecord::identity_canonical() const {
  return list("failure_identity", {state_id, strategy_id,
                                    canonical_values("assumptions", assumptions,
                                                      [](const auto& value) { return value; }),
                                    scope_id}, false);
}

void FailureRecord::refresh_id() {
  stable_id = semantic::deterministic_id("failure", canonical());
}

std::string FailureRecord::canonical() const {
  return list("failure", {identity_canonical(), to_string(reason), detail, replay_key, provenance.canonical()}, false);
}

bool FailureRecord::matches_exact_attempt(const StableId& candidate_state_id,
                                          const StableId& candidate_strategy_id,
                                          const std::vector<StableId>& candidate_assumptions,
                                          const std::string& candidate_scope_id) const {
  auto left = assumptions;
  auto right = candidate_assumptions;
  std::sort(left.begin(), left.end());
  std::sort(right.begin(), right.end());
  return state_id == candidate_state_id && strategy_id == candidate_strategy_id && scope_id == candidate_scope_id &&
         left == right;
}

bool FailureMemory::blocks_exact_repeat(const StableId& state_id, const StableId& strategy_id,
                                        const std::vector<StableId>& assumptions,
                                        const std::string& scope_id) const {
  return std::any_of(records.begin(), records.end(), [&](const auto& record) {
    return record.matches_exact_attempt(state_id, strategy_id, assumptions, scope_id);
  });
}

void FailureMemory::remember(FailureRecord record) {
  if (record.stable_id.empty()) record.refresh_id();
  const auto duplicate = std::find_if(records.begin(), records.end(), [&](const auto& existing) {
    return existing.stable_id == record.stable_id;
  });
  if (duplicate == records.end()) records.push_back(std::move(record));
}

std::string FailureMemory::canonical() const {
  return canonical_values("failure_memory", records, [](const auto& value) { return value.canonical(); });
}

const char* to_string(VerificationFeedbackKind value) {
  switch (value) {
    case VerificationFeedbackKind::ObligationDischarged: return "obligation_discharged";
    case VerificationFeedbackKind::CounterexampleFound: return "counterexample_found";
    case VerificationFeedbackKind::MissingPremise: return "missing_premise";
    case VerificationFeedbackKind::UnsupportedFormalFragment: return "unsupported_formal_fragment";
    case VerificationFeedbackKind::TypeMismatch: return "type_mismatch";
    case VerificationFeedbackKind::BackendTimeout: return "backend_timeout";
    case VerificationFeedbackKind::BackendUnavailable: return "backend_unavailable";
    case VerificationFeedbackKind::TimeoutOrBackendUnavailable: return "timeout_or_backend_unavailable";
    case VerificationFeedbackKind::ProofRejected: return "proof_rejected";
  }
  return "unknown";
}

void VerificationFeedback::refresh_id() {
  stable_id = semantic::deterministic_id("verification-feedback", canonical());
}

bool VerificationFeedback::safe_for_discovery() const {
  if (contains_evaluator_token(detail)) return false;
  return std::none_of(safe_diagnostics.begin(), safe_diagnostics.end(),
                      [](const auto& value) { return contains_evaluator_token(value); });
}

std::string VerificationFeedback::canonical() const {
  std::vector<std::string> fields = {
      request_id, obligation_id, to_string(kind), detail,
      canonical_values("diagnostics", safe_diagnostics, [](const auto& value) { return value; }),
      provenance.canonical(),
      verification_request.has_value() ? verification_request->canonical() : "",
      verification_certificate.has_value() ? verification_certificate->canonical() : ""};
  // Keep the V3.1-V3.6 canonical projection stable for legacy feedback while
  // making the V3.7 verifier scope explicit whenever it is supplied.
  if (!context.id.empty() || !regime.id.empty() || !assumption_scope.empty() ||
      missing_premise.has_value() || !goal_id.empty() || !affected_identity.empty() || !scope_id.empty() || !repair_scope_id.empty() || !backend_id.empty() || verifier_iteration != 0 ||
      allow_bounded_continuation) {
    fields.push_back(context.canonical());
    fields.push_back(regime.canonical());
    fields.push_back(canonical_values("assumptions", assumption_scope,
                                      [](const auto& value) { return value; }));
    fields.push_back(missing_premise ? missing_premise->canonical() : "");
    fields.push_back(goal_id);
    fields.push_back(affected_identity);
    fields.push_back(scope_id);
    fields.push_back(repair_scope_id);
    fields.push_back(backend_id);
    fields.push_back(std::to_string(verifier_iteration));
    fields.push_back(allow_bounded_continuation ? "bounded_continuation" : "terminal_unsupported_default");
  }
  return list("verification_feedback", std::move(fields), false);
}

const char* to_string(TraceNodeKind value) {
  switch (value) {
    case TraceNodeKind::Problem: return "problem";
    case TraceNodeKind::Goal: return "goal";
    case TraceNodeKind::Conjecture: return "conjecture";
    case TraceNodeKind::Lemma: return "lemma";
    case TraceNodeKind::StrategyAttempt: return "strategy_attempt";
    case TraceNodeKind::Construction: return "construction";
    case TraceNodeKind::ProofPlan: return "proof_plan";
    case TraceNodeKind::VerificationRequest: return "verification_request";
    case TraceNodeKind::VerificationCertificate: return "verification_certificate";
    case TraceNodeKind::FailureRecord: return "failure_record";
  }
  return "unknown";
}

const char* to_string(TraceEdgeKind value) {
  switch (value) {
    case TraceEdgeKind::GeneratedFrom: return "generated_from";
    case TraceEdgeKind::DependsOn: return "depends_on";
    case TraceEdgeKind::AttemptedBy: return "attempted_by";
    case TraceEdgeKind::ReducesTo: return "reduces_to";
    case TraceEdgeKind::ProvedBy: return "proved_by";
    case TraceEdgeKind::RefutedBy: return "refuted_by";
    case TraceEdgeKind::InvalidatedBy: return "invalidated_by";
    case TraceEdgeKind::Reuses: return "reuses";
    case TraceEdgeKind::AlternativeTo: return "alternative_to";
  }
  return "unknown";
}

std::string TraceNode::canonical() const {
  return list("trace_node", {to_string(kind), artifact_id}, false);
}

std::string TraceEdge::canonical() const {
  return list("trace_edge", {source_id, target_id, to_string(kind)}, false);
}

void ResearchTrace::add_node(TraceNode node) {
  if (node.stable_id.empty()) node.stable_id = semantic::deterministic_id("trace-node", node.canonical());
  const auto duplicate = std::find_if(nodes.begin(), nodes.end(), [&](const auto& existing) {
    return existing.stable_id == node.stable_id;
  });
  if (duplicate == nodes.end()) nodes.push_back(std::move(node));
}

void ResearchTrace::add_edge(TraceEdge edge) {
  if (edge.stable_id.empty()) edge.stable_id = semantic::deterministic_id("trace-edge", edge.canonical());
  const auto duplicate = std::find_if(edges.begin(), edges.end(), [&](const auto& existing) {
    return existing.stable_id == edge.stable_id;
  });
  if (duplicate == edges.end()) edges.push_back(std::move(edge));
}

std::string ResearchTrace::canonical() const {
  return list("trace", {canonical_values("nodes", nodes, [](const auto& value) { return value.canonical(); }),
                         canonical_values("edges", edges, [](const auto& value) { return value.canonical(); })}, false);
}

StableId ResearchTrace::replay_identity() const {
  return semantic::deterministic_id("research-trace", canonical());
}

}  // namespace opforge::research::v3
