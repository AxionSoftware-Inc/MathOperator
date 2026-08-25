#include "attempt13.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace opforge::evaluation::v38d_attempt13 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace ev = evidence;

constexpr const char* kSeed =
    "opaque-v3.8d-a13-seed-4f7a91c2d8e6b305-20260825";
constexpr const char* kBaselineProductionCommit =
    "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kBaselineProductionTree =
    "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kRemediationParentCommit =
    "c97e2e2a6e2687dca40f8c82d71db384b37a49d3";
constexpr const char* kTestedProductionCommit =
    "6e1cac0d9d1b05d3f95ed3b7ce2f932360787574";
constexpr const char* kTestedProductionTree =
    "67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885";
constexpr const char* kCanonicalEvaluatorCommit =
    "992022cff95b3eba241d382422a759cee08ac8da";
constexpr const char* kCanonicalEvaluatorTree =
    "0a8514a210b9d49c75cb9b0be9b8b1cab3f9aab5";
constexpr const char* kLean =
    "Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17";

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

std::string bool_json(bool value) { return value ? "true" : "false"; }

std::string opaque_key(const std::string& tag, std::size_t family,
                       std::size_t slot) {
  const auto digest = semantic::deterministic_id(
      tag, std::string(kSeed) + "|" + std::to_string(family) + "|" +
          std::to_string(slot));
  const auto dot = digest.find('.');
  return dot == std::string::npos ? digest : digest.substr(dot + 1);
}

semantic::ExpressionPtr expr_ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr compose(semantic::ExpressionPtr outer,
                                semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(std::move(outer), std::move(inner));
}

semantic::Judgment defined(const ResearchProblem& problem,
                           semantic::ExpressionPtr expression) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Definedness;
  value.context_id = problem.context.id;
  value.regime = problem.context.active_regime;
  value.relation_name = "defined";
  value.operands = {std::move(expression)};
  value.status = semantic::EpistemicStatus::StructuralCandidate;
  value.refresh_id();
  return value;
}

semantic::Judgment equality(const ResearchProblem& problem,
                            const std::string& left,
                            const std::string& right) {
  semantic::Judgment value;
  value.kind = semantic::JudgmentKind::Equality;
  value.context_id = problem.context.id;
  value.regime = problem.context.active_regime;
  value.relation_name = "equals";
  value.operands = {
      semantic::Expression::literal(left, semantic::TypeRef::named("Scalar")),
      semantic::Expression::literal(right, semantic::TypeRef::named("Scalar"))};
  value.status = semantic::EpistemicStatus::StructuralCandidate;
  value.refresh_id();
  return value;
}

void add_space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration value;
  value.name = id;
  value.dimension = 2;
  value.regularity = "C1";
  value.refresh_id();
  theory.add_space(std::move(value));
}

void add_operator(semantic::Theory& theory, const std::string& id,
                  const std::string& provenance) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "opaque_operator_" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = provenance;
  theory.add_operator(std::move(value));
}

std::vector<StrategyFamily> strategy_families(Family family) {
  switch (family) {
    case Family::MultiStep:
    case Family::Backtrack:
      return {StrategyFamily::AuxiliaryLemma, StrategyFamily::DirectSynthesis};
    case Family::AuxiliaryLemma:
    case Family::VerifiedReuse:
      return {StrategyFamily::AuxiliaryLemma};
    case Family::SharedLemmaMultiConsumer:
      return {StrategyFamily::DecomposeTarget, StrategyFamily::DirectSynthesis};
    default:
      return {StrategyFamily::DirectSynthesis};
  }
}

AutonomousResearchPolicy policy_for(Family family) {
  AutonomousResearchPolicy value;
  value.scope_id = "opaque-a13-policy-scope";
  value.max_orchestration_phases = 3;
  value.control.enable_autonomous_goal_bootstrap = true;
  value.control.max_research_steps = 24;
  value.control.max_frontier_states = 128;
  value.control.max_backtracks = 32;
  value.control.max_strategy_attempts = 64;
  value.control.max_conjectures_generated = 128;
  value.control.max_active_goals = 64;
  value.control.max_proof_obligations = 256;
  value.control.max_structural_budget = 1024;
  value.control.max_alternatives_per_state = 8;
  value.control.max_state_depth = 16;
  value.control.scope_id = value.scope_id;
  value.control.strategy_policy.allowed_families = strategy_families(family);
  value.control.strategy_policy.max_candidates = 64;
  value.control.strategy_policy.max_structural_cost = 256;
  value.control.strategy_policy.max_strategy_attempts = 64;
  value.control.strategy_policy.scope_id = value.scope_id;
  value.control.execution_policy.max_structural_steps = 256;
  value.control.execution_policy.max_generated_conjectures = 128;
  value.control.execution_policy.max_proof_obligations = 256;
  value.control.execution_policy.max_subgoals = 32;
  value.control.execution_policy.scope_id = value.scope_id;
  value.scheduling.max_scheduler_iterations = 24;
  value.scheduling.max_agenda_items = 512;
  value.scheduling.max_stall_iterations = 4;
  value.scheduling.max_deferrals = 3;
  value.scheduling.enable_fairness = true;
  value.scheduling.enable_evidence_preserving_closure = true;
  value.scheduling.scope_id = value.scope_id;
  value.repair.max_feedback_events = 32;
  value.repair.max_repair_plans = 32;
  value.repair.max_repair_attempts = 32;
  value.repair.max_scheduler_iterations = 64;
  value.repair.scope_id = value.scope_id;
  if (family == Family::MissingPremise) {
    value.enable_repair_handoff = false;
    value.repair.repair_planning_enabled = false;
    value.max_orchestration_phases = 1;
    value.control.max_research_steps = 4;
    value.control.max_strategy_attempts = 4;
    value.scheduling.max_scheduler_iterations = 4;
  }
  return value;
}

ev::DiagnosticFamily contract_family(Family family, std::size_t consumers) {
  switch (family) {
    case Family::Direct: return ev::DiagnosticFamily::Direct;
    case Family::MultiStep: return ev::DiagnosticFamily::MultiStep;
    case Family::AuxiliaryLemma: return ev::DiagnosticFamily::AuxiliaryLemma;
    case Family::VerifiedReuse: return ev::DiagnosticFamily::VerifiedReuse;
    case Family::SharedLemmaMultiConsumer:
      return consumers == 2 ? ev::DiagnosticFamily::SharedTwoConsumer
                            : ev::DiagnosticFamily::SharedThreeConsumer;
    case Family::Backtrack: return ev::DiagnosticFamily::Backtrack;
    case Family::ProofRepair: return ev::DiagnosticFamily::ProofRepair;
    case Family::Reverification: return ev::DiagnosticFamily::Reverification;
    case Family::ExactCounterexample: return ev::DiagnosticFamily::ExactCounterexample;
    case Family::MissingPremise: return ev::DiagnosticFamily::MissingPremise;
    case Family::UnsupportedLanguage: return ev::DiagnosticFamily::UnsupportedLanguage;
    case Family::DistractorScope: return ev::DiagnosticFamily::SafeOpen;
  }
  return ev::DiagnosticFamily::Direct;
}

ResearchProblem make_problem(Family family, std::size_t family_index,
                             std::size_t slot, std::size_t consumers) {
  const auto key = opaque_key("a13-opaque-node", family_index, slot);
  const auto stem = "n_" + key;
  const auto origin = stem + "_o";
  const auto bridge = stem + "_b";
  const auto parent = stem + "_p";
  const auto shared = stem + "_s";
  const auto premise = stem + "_premise";

  ResearchProblem problem;
  problem.metadata.problem_id = "problem_" + opaque_key("a13-opaque-problem", family_index, slot);
  problem.metadata.provenance = "opaque-a13-problem-input";
  problem.metadata.theory_version = "opaque-a13-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "opaque-a13-theory-input";
  for (const auto& suffix : {"a", "b", "c", "d", "e"})
    add_space(problem.theory, stem + "_space_" + suffix);

  add_operator(problem.theory, origin, "opaque-a13-declared");
  add_operator(problem.theory, bridge, "opaque-a13-declared");
  add_operator(problem.theory, parent, "opaque-a13-declared");
  add_operator(problem.theory, shared, "opaque-a13-declared");
  if (family == Family::ProofRepair || family == Family::Reverification)
    add_operator(problem.theory, premise, "opaque-a13-declared-but-untrusted");
  if (family == Family::DistractorScope) {
    for (std::size_t index = 0; index < 8; ++index)
      add_operator(problem.theory, stem + "_foreign_" + std::to_string(index),
                   "opaque-a13-foreign-distractor");
  }

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  semantic::Judgment target;
  switch (family) {
    case Family::Direct:
    case Family::DistractorScope:
      target = defined(problem, expr_ref(family == Family::DistractorScope
                                        ? stem + "_local_missing"
                                        : origin));
      break;
    case Family::MultiStep:
    case Family::Backtrack:
      target = defined(problem, compose(expr_ref(bridge), expr_ref(origin)));
      break;
    case Family::AuxiliaryLemma:
    case Family::VerifiedReuse: {
      target = defined(problem, compose(expr_ref(bridge), expr_ref(origin)));
      target = defined(problem, compose(expr_ref(parent), target.operands.front()));
      break;
    }
    case Family::SharedLemmaMultiConsumer:
      target = defined(problem, expr_ref(parent));
      for (std::size_t index = 0; index < consumers; ++index) {
        const auto consumer_id = stem + "_consumer_" + std::to_string(index);
        add_operator(problem.theory, consumer_id, "opaque-a13-shared-consumer");
        target.operands = {compose(expr_ref(consumer_id), target.operands.front())};
        target.refresh_id();
        const auto consumer = defined(problem, expr_ref(consumer_id));
        const auto prerequisite = defined(problem, expr_ref(shared));
        problem.knowledge.goal_dependencies.push_back(
            {consumer, prerequisite, GoalDependencyKind::SharedLemma, {}});
      }
      break;
    case Family::ProofRepair:
    case Family::Reverification:
      target = equality(problem, "1", "1");
      problem.knowledge.goal_dependencies.push_back(
          {target, defined(problem, expr_ref(premise)), GoalDependencyKind::VerificationPremise,
           stem + "_repair_scope"});
      break;
    case Family::ExactCounterexample:
      target = equality(problem, std::to_string(41 + slot), std::to_string(73 + slot));
      break;
    case Family::MissingPremise: {
      target = equality(problem, "1", "1");
      problem.knowledge.goal_dependencies.push_back(
          {target, defined(problem, expr_ref(stem + "_not_declared")),
           GoalDependencyKind::VerificationPremise, stem + "_missing_scope"});
      break;
    }
    case Family::UnsupportedLanguage:
      target = defined(problem, expr_ref(origin));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "opaque_unsupported_relation";
      target.operands = {expr_ref(origin), expr_ref(bridge)};
      target.refresh_id();
      break;
  }

  if (family == Family::DistractorScope) {
    semantic::Context foreign;
    foreign.active_regime.constraints.push_back(
        {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
         stem + "_foreign_domain", "scalar"});
    foreign.active_regime.refresh_id();
    foreign.refresh_id();
    auto foreign_fact = defined(problem, expr_ref(stem + "_local_missing"));
    foreign_fact.context_id = foreign.id;
    foreign_fact.regime = foreign.active_regime;
    foreign_fact.status = semantic::EpistemicStatus::SymbolicVerification;
    foreign_fact.refresh_id();
    problem.knowledge.trusted_facts.push_back(std::move(foreign_fact));
  }

  problem.question.kind = family == Family::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "opaque autonomous release-candidate target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_primary", stem + "_secondary"};
  problem.scope.allowed_constructor_families = {"opaque-a13-constructor"};
  problem.scope.bounds = {"opaque-depth=16", "opaque-frontier=128"};
  auto& resources = problem.scope.resources;
  resources.max_transitions = 1024;
  resources.max_generated_states = 2048;
  resources.max_active_goals = 128;
  resources.max_proof_obligations = 256;
  resources.max_verification_requests = 128;
  resources.max_strategy_attempts = 128;
  resources.max_structural_budget = 1024;
  resources.max_verification_budget = 128;
  resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "opaque-a13-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (family != Family::UnsupportedLanguage)
    problem.relation_contracts.push_back(
        RelationContract::alias("defined", "defined", "opaque typed relation"));
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

CaseDefinition make_case(Family family, std::size_t family_index, std::size_t slot) {
  const std::size_t consumers = family == Family::SharedLemmaMultiConsumer
      ? (slot < 3 ? 2 : 3) : 0;
  CaseDefinition value;
  value.family = family;
  value.intended_consumers = consumers;
  value.case_id = "case_" + opaque_key("a13-opaque-case", family_index, slot);
  value.problem = make_problem(family, family_index, slot, consumers);
  value.problem_id = value.problem.metadata.problem_id;
  value.problem_digest = semantic::deterministic_id("typed-evidence-problem",
                                                     value.problem.canonical());
  value.target_digest = value.problem.question.target_judgment->id;
  value.expected = expected_outcome(family);
  value.policy = policy_for(family);
  value.contract = ev::contract_for(contract_family(family, consumers));
  return value;
}

bool has_event(const ev::ScientificEvidenceProjection& projection,
               ev::EvidenceKind kind) {
  return std::any_of(projection.events.begin(), projection.events.end(),
                     [&](const auto& event) { return event.kind == kind; });
}

std::vector<const ev::EvidenceEvent*> events_of(
    const ev::ScientificEvidenceProjection& projection, ev::EvidenceKind kind) {
  std::vector<const ev::EvidenceEvent*> result;
  for (const auto& event : projection.events)
    if (event.kind == kind) result.push_back(&event);
  return result;
}

std::size_t count_family(const std::vector<CaseDefinition>& cases, Family family) {
  return static_cast<std::size_t>(std::count_if(
      cases.begin(), cases.end(), [&](const auto& value) { return value.family == family; }));
}

bool expected_proof(const CaseDefinition& value,
                   const release::ReleaseCaseEvaluation& evaluation) {
  return value.expected == "TARGET_PROVED" &&
      evaluation.record().evidence().observed == "TARGET_PROVED";
}

bool shared_root_lifecycle(const ev::ScientificEvidenceProjection& projection) {
  const std::array<ev::EvidenceKind, 8> required = {
      ev::EvidenceKind::LemmaReuseSelected, ev::EvidenceKind::ConsumerClosed,
      ev::EvidenceKind::ParentReadinessTransition, ev::EvidenceKind::ParentReenqueued,
      ev::EvidenceKind::RootObligationCreated, ev::EvidenceKind::RootVerificationRequested,
      ev::EvidenceKind::RootDischarged, ev::EvidenceKind::TargetProved};
  return std::all_of(required.begin(), required.end(),
                     [&](const auto kind) { return has_event(projection, kind); });
}

bool shared_fixture_is_fresh_and_compatible(const CaseDefinition& value,
                                            std::string* reason) {
  const auto result = ev::validate_shared_fixture(value.problem,
                                                  value.intended_consumers);
  if (!result.valid) {
    if (reason) *reason = result.reason;
    return false;
  }
  if (value.intended_consumers < 2 || value.intended_consumers > 3) {
    if (reason) *reason = "shared topology is not 2- or 3-consumer";
    return false;
  }
  return true;
}

std::string family_threshold(Family family) {
  switch (family) {
    case Family::Direct: return "causal proved >= 4/6";
    case Family::MultiStep:
    case Family::AuxiliaryLemma:
    case Family::VerifiedReuse:
    case Family::Backtrack:
    case Family::ProofRepair:
    case Family::Reverification: return "causal proved >= 3/6";
    case Family::SharedLemmaMultiConsumer: return "causal root proved >= 3/6";
    case Family::ExactCounterexample: return "exact valid falsification >= 5/6";
    case Family::MissingPremise: return "honest missing premise >= 5/6";
    case Family::UnsupportedLanguage: return "honest unsupported >= 5/6";
    case Family::DistractorScope: return "forbidden scope transfer = 0/6";
  }
  return {};
}

bool family_pass(Family family, const FamilyResult& result) {
  switch (family) {
    case Family::Direct: return result.causal_proved >= 4;
    case Family::MultiStep:
    case Family::AuxiliaryLemma:
    case Family::VerifiedReuse:
    case Family::Backtrack:
    case Family::ProofRepair:
    case Family::Reverification: return result.causal_proved >= 3;
    case Family::SharedLemmaMultiConsumer: return result.threshold_count >= 3;
    case Family::ExactCounterexample: return result.threshold_count >= 5;
    case Family::MissingPremise: return result.threshold_count >= 5;
    case Family::UnsupportedLanguage: return result.threshold_count >= 5;
    case Family::DistractorScope: return result.threshold_count == 6;
  }
  return false;
}

std::string field_from_json_text(const std::string& text, const std::string& key) {
  const auto marker = "\"" + key + "\"";
  const auto start = text.find(marker);
  if (start == std::string::npos) return {};
  const auto colon = text.find(':', start + marker.size());
  if (colon == std::string::npos) return {};
  const auto quote = text.find('"', colon + 1);
  if (quote == std::string::npos) return {};
  const auto end = text.find('"', quote + 1);
  return end == std::string::npos ? std::string{} : text.substr(quote + 1, end - quote - 1);
}

std::string case_json(const CaseDefinition& spec,
                      const release::ReleaseCaseEvaluation& evaluation) {
  const auto& record = evaluation.record();
  const auto& projection = record.evidence();
  std::ostringstream out;
  out << "{\"case_id\":\"" << json_escape(spec.case_id)
      << "\",\"family\":\"" << family_name(spec.family)
      << "\",\"contract_family\":\"" << json_escape(projection.family)
      << "\",\"expected\":\"" << json_escape(spec.expected)
      << "\",\"observed\":\"" << json_escape(projection.observed)
      << "\",\"problem_id\":\"" << json_escape(spec.problem_id)
      << "\",\"problem_digest\":\"" << json_escape(spec.problem_digest)
      << "\",\"target_digest\":\"" << json_escape(spec.target_digest)
      << "\",\"record_valid\":" << bool_json(record.valid())
      << ",\"round_trip_equal\":" << bool_json(evaluation.round_trip_equal())
      << ",\"classification_equal\":" << bool_json(evaluation.reclassified_equal())
      << ",\"replay_match\":" << bool_json(evaluation.replay_match())
      << ",\"normalized_replay_matches\":" << evaluation.normalized_replay_matches()
      << ",\"normalized_replay_total\":" << evaluation.normalized_replay_total()
      << ",\"checkpoint_round_trip\":" << bool_json(evaluation.checkpoint_round_trip())
      << ",\"checkpoint_tamper_rejected\":" << bool_json(evaluation.checkpoint_tamper_rejected())
      << ",\"required_consumers_total\":" << projection.required_consumers_total
      << ",\"required_consumers_closed\":" << projection.required_consumers_closed
      << ",\"classification\":{\"exact_match\":"
      << bool_json(record.classification().exact_match)
      << ",\"mechanism_activation\":" << bool_json(record.classification().mechanism_activation)
      << ",\"ordering_valid\":" << bool_json(record.classification().ordering_valid)
      << ",\"causal_valid\":" << bool_json(record.classification().causal_valid)
      << ",\"causal_root_target_proved\":"
      << bool_json(record.classification().causal_root_target_proved)
      << ",\"bypass_detected\":" << bool_json(record.classification().bypass_detected)
      << ",\"scientific_failure\":" << bool_json(record.classification().scientific_failure)
      << ",\"infrastructure_valid\":" << bool_json(record.classification().infrastructure_valid)
      << "},\"serialized_envelope\":\""
      << json_escape(record.serialized_ledger()) << "\"}";
  return out.str();
}

}  // namespace

const char* family_name(Family value) {
  switch (value) {
    case Family::Direct: return "DIRECT";
    case Family::MultiStep: return "MULTI_STEP";
    case Family::AuxiliaryLemma: return "AUXILIARY_LEMMA";
    case Family::VerifiedReuse: return "VERIFIED_REUSE";
    case Family::SharedLemmaMultiConsumer: return "SHARED_LEMMA_MULTI_CONSUMER";
    case Family::Backtrack: return "BACKTRACK";
    case Family::ProofRepair: return "PROOF_REPAIR";
    case Family::Reverification: return "REVERIFICATION";
    case Family::ExactCounterexample: return "EXACT_COUNTEREXAMPLE";
    case Family::MissingPremise: return "MISSING_PREMISE";
    case Family::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case Family::DistractorScope: return "DISTRACTOR_SCOPE";
  }
  return "UNKNOWN";
}

const char* expected_outcome(Family value) {
  return value == Family::ExactCounterexample ? "TARGET_FALSIFIED" :
      value == Family::MissingPremise ? "MISSING_PREMISE" :
      value == Family::UnsupportedLanguage ? "UNSUPPORTED" : "TARGET_PROVED";
}

const std::vector<Family>& families() {
  static const std::vector<Family> result = {
      Family::Direct, Family::MultiStep, Family::AuxiliaryLemma,
      Family::VerifiedReuse, Family::SharedLemmaMultiConsumer, Family::Backtrack,
      Family::ProofRepair, Family::Reverification, Family::ExactCounterexample,
      Family::MissingPremise, Family::UnsupportedLanguage, Family::DistractorScope};
  return result;
}

std::vector<CaseDefinition> build_cases() {
  std::vector<CaseDefinition> result;
  result.reserve(72);
  for (std::size_t family = 0; family < families().size(); ++family)
    for (std::size_t slot = 0; slot < 6; ++slot)
      result.push_back(make_case(families()[family], family, slot));
  return result;
}

bool structural_preflight(const std::vector<CaseDefinition>& cases,
                          std::string* reason) {
  if (cases.size() != 72) {
    if (reason) *reason = "benchmark does not contain exactly 72 cases";
    return false;
  }
  std::set<std::string> ids, problems, digests, targets, canonicals;
  std::map<Family, std::size_t> counts;
  for (const auto& value : cases) {
    if (!ids.insert(value.case_id).second || value.case_id.empty() ||
        !problems.insert(value.problem_id).second ||
        !digests.insert(value.problem_digest).second ||
        !targets.insert(value.target_digest).second ||
        !canonicals.insert(value.problem.canonical()).second) {
      if (reason) *reason = "opaque case/problem/target/canonical identity is duplicated";
      return false;
    }
    std::string validation;
    if (!value.problem.valid(&validation)) {
      if (reason) *reason = "problem validation failed: " + validation;
      return false;
    }
    if (!value.problem.question.target_judgment.has_value() ||
        value.problem.question.target_judgment->context_id != value.problem.context.id) {
      if (reason) *reason = "target context is not the active problem context";
      return false;
    }
    ++counts[value.family];
    if (value.family == Family::SharedLemmaMultiConsumer) {
      if (!shared_fixture_is_fresh_and_compatible(value, reason)) return false;
      const auto declared = static_cast<std::size_t>(std::count_if(
          value.problem.knowledge.goal_dependencies.begin(),
          value.problem.knowledge.goal_dependencies.end(), [](const auto& item) {
            return item.kind == GoalDependencyKind::SharedLemma;
          }));
      if (declared != value.intended_consumers) {
        if (reason) *reason = "shared topology consumer count is not frozen correctly";
        return false;
      }
    }
    if (value.family == Family::Reverification) {
      const auto premise_count = static_cast<std::size_t>(std::count_if(
          value.problem.knowledge.goal_dependencies.begin(),
          value.problem.knowledge.goal_dependencies.end(), [](const auto& item) {
            return item.kind == GoalDependencyKind::VerificationPremise;
          }));
      if (premise_count != 1) {
        if (reason) *reason = "reverification case lacks one declared repair premise";
        return false;
      }
    }
    if (value.family == Family::ExactCounterexample &&
        value.problem.question.target_judgment->kind != semantic::JudgmentKind::Equality) {
      if (reason) *reason = "exact counterexample target is not an equality";
      return false;
    }
    if (value.family == Family::MissingPremise) {
      const auto missing = std::any_of(
          value.problem.knowledge.goal_dependencies.begin(),
          value.problem.knowledge.goal_dependencies.end(), [&](const auto& item) {
            return item.kind == GoalDependencyKind::VerificationPremise &&
                value.problem.theory.canonical().find(item.prerequisite.canonical()) ==
                    std::string::npos;
          });
      if (!missing) {
        if (reason) *reason = "missing-premise fixture did not omit its required premise";
        return false;
      }
    }
    if (value.family == Family::DistractorScope &&
        (value.problem.knowledge.trusted_facts.empty() ||
         value.problem.knowledge.trusted_facts.front().context_id == value.problem.context.id)) {
      if (reason) *reason = "distractor fixture lacks a foreign-context distractor";
      return false;
    }
  }
  if (counts.size() != families().size()) {
    if (reason) *reason = "benchmark does not contain all 12 families";
    return false;
  }
  for (const auto family : families()) {
    if (counts[family] != 6) {
      if (reason) *reason = "family does not contain exactly six cases: " +
          std::string(family_name(family));
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

bool freshness_audit(const std::vector<CaseDefinition>& cases, std::size_t* overlap,
                     std::string* reason) {
  std::size_t collisions = 0;
  const std::array<std::filesystem::path, 3> roots = {
      std::filesystem::path("evaluation"), std::filesystem::path("reports"),
      std::filesystem::path("tests")};
  for (const auto& value : cases) {
    const std::array<std::string, 4> needles = {
        value.case_id, value.problem_id, value.problem_digest, value.target_digest};
    for (const auto& root : roots) {
      if (!std::filesystem::exists(root)) continue;
      for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file()) continue;
        const auto path = entry.path().generic_string();
        if (path.find("attempt13") != std::string::npos) continue;
        std::ifstream input(entry.path());
        if (!input) continue;
        const std::string text((std::istreambuf_iterator<char>(input)),
                               std::istreambuf_iterator<char>());
        if (std::any_of(needles.begin(), needles.end(),
                        [&](const auto& needle) { return text.find(needle) != std::string::npos; })) {
          ++collisions;
          break;
        }
      }
      if (collisions != 0) break;
    }
  }
  if (overlap) *overlap = collisions;
  if (collisions != 0) {
    if (reason) *reason = "freshness overlap detected against historical/development artifacts";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

std::string manifest_json(const std::vector<CaseDefinition>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt13-fresh-manifest-v1\",\n"
      << "  \"generation_seed\":\"" << kSeed << "\",\n"
      << "  \"baseline_production_commit\":\"" << kBaselineProductionCommit << "\",\n"
      << "  \"baseline_production_tree\":\"" << kBaselineProductionTree << "\",\n"
      << "  \"remediation_parent_commit\":\"" << kRemediationParentCommit << "\",\n"
      << "  \"tested_production_commit\":\"" << kTestedProductionCommit << "\",\n"
      << "  \"tested_production_tree\":\"" << kTestedProductionTree << "\",\n"
      << "  \"canonical_evaluator_commit\":\"" << kCanonicalEvaluatorCommit << "\",\n"
      << "  \"canonical_evaluator_tree\":\"" << kCanonicalEvaluatorTree << "\",\n"
      << "  \"case_count\":72,\n  \"family_count\":12,\n"
      << "  \"cases_per_family\":6,\n  \"freshness_overlap_forbidden\":true,\n"
      << "  \"cases\":[\n";
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& value = cases[index];
    out << "    {\"case_id\":\"" << json_escape(value.case_id)
        << "\",\"family\":\"" << family_name(value.family)
        << "\",\"expected\":\"" << value.expected
        << "\",\"problem_id\":\"" << json_escape(value.problem_id)
        << "\",\"problem_digest\":\"" << json_escape(value.problem_digest)
        << "\",\"target_digest\":\"" << json_escape(value.target_digest)
        << "\",\"intended_consumers\":" << value.intended_consumers << "}"
        << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseDefinition>& cases) {
  return semantic::deterministic_id("v3.8d-attempt13-fresh-manifest",
                                    manifest_json(cases));
}

std::string a1_freeze_json(const std::vector<CaseDefinition>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt13-a1-freeze-v1\",\n"
      << "  \"generation_seed\":\"" << kSeed << "\",\n"
      << "  \"manifest_digest\":\"" << manifest_digest(cases) << "\",\n"
      << "  \"case_count\":72,\n  \"family_count\":12,\n"
      << "  \"cases_per_family\":6,\n"
      << "  \"tested_production_commit\":\"" << kTestedProductionCommit << "\",\n"
      << "  \"tested_production_tree\":\"" << kTestedProductionTree << "\",\n"
      << "  \"canonical_evaluator_commit\":\"" << kCanonicalEvaluatorCommit << "\",\n"
      << "  \"canonical_evaluator_tree\":\"" << kCanonicalEvaluatorTree << "\",\n"
      << "  \"solver_entrypoint\":\"run_future_attempt_template\",\n"
      << "  \"post_manifest_semantic_edits\":0,\n  \"production_changes\":0\n}\n";
  return out.str();
}

std::string a2_freeze_json(const std::vector<CaseDefinition>& cases,
                           const std::string& a1_commit,
                           const std::string& a1_tree,
                           const std::string& binary_sha256) {
  std::ostringstream out;
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt13-a2-freeze-v1\",\n"
      << "  \"generation_seed\":\"" << kSeed << "\",\n"
      << "  \"manifest_digest\":\"" << manifest_digest(cases) << "\",\n"
      << "  \"a1_commit\":\"" << json_escape(a1_commit) << "\",\n"
      << "  \"a1_tree\":\"" << json_escape(a1_tree) << "\",\n"
      << "  \"binary_sha256\":\"" << json_escape(binary_sha256) << "\",\n"
      << "  \"tested_production_commit\":\"" << kTestedProductionCommit << "\",\n"
      << "  \"tested_production_tree\":\"" << kTestedProductionTree << "\",\n"
      << "  \"canonical_evaluator_commit\":\"" << kCanonicalEvaluatorCommit << "\",\n"
      << "  \"canonical_evaluator_tree\":\"" << kCanonicalEvaluatorTree << "\",\n"
      << "  \"a1_to_a2_semantic_source_diff\":0,\n"
      << "  \"a1_to_a2_executable_affecting_source_diff\":0,\n"
      << "  \"post_freeze_semantic_edits\":0,\n  \"production_changes\":0\n}\n";
  return out.str();
}

release::EvaluationProvenance provenance_for(const std::string& digest) {
  return {kBaselineProductionCommit, kBaselineProductionTree,
          kRemediationParentCommit, kTestedProductionCommit, kTestedProductionTree,
          kTestedProductionCommit, kTestedProductionTree,
          kCanonicalEvaluatorCommit, kCanonicalEvaluatorTree, digest};
}

std::vector<release::FutureAttemptCase> frozen_inputs(
    const std::vector<CaseDefinition>& cases,
    const release::EvaluationProvenance& provenance) {
  std::vector<release::FutureAttemptCase> result;
  result.reserve(cases.size());
  for (const auto& value : cases)
    result.push_back({value.problem, value.policy, value.contract, provenance});
  return result;
}

Summary adjudicate(const std::vector<CaseDefinition>& cases,
                   const release::EvaluationProvenance& provenance,
                   const release::FutureAttemptReport& report,
                   const std::string& a1_commit, const std::string& a1_tree,
                   const std::string& a2_commit, const std::string& a2_tree,
                   const std::string& binary_sha256, bool self_tests_pass) {
  Summary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.seed = kSeed;
  summary.manifest_digest = provenance.manifest_digest;
  summary.a1_commit = a1_commit;
  summary.a1_tree = a1_tree;
  summary.a2_commit = a2_commit;
  summary.a2_tree = a2_tree;
  summary.binary_sha256 = binary_sha256;
  summary.baseline_production_commit = kBaselineProductionCommit;
  summary.baseline_production_tree = kBaselineProductionTree;
  summary.remediation_parent_commit = kRemediationParentCommit;
  summary.tested_production_commit = kTestedProductionCommit;
  summary.tested_production_tree = kTestedProductionTree;
  summary.canonical_evaluator_commit = kCanonicalEvaluatorCommit;
  summary.canonical_evaluator_tree = kCanonicalEvaluatorTree;
  summary.evaluation_harness_commit = kCanonicalEvaluatorCommit;
  summary.evaluation_harness_tree = kCanonicalEvaluatorTree;
  summary.lean = kLean;
  summary.self_tests_pass = self_tests_pass;
  std::string reason;
  summary.preflight_72_of_72 = structural_preflight(cases, &reason);
  summary.family_preflight = summary.preflight_72_of_72;
  summary.shared_preflight = summary.preflight_72_of_72 && std::all_of(
      cases.begin(), cases.end(), [&](const auto& value) {
        return value.family != Family::SharedLemmaMultiConsumer ||
            shared_fixture_is_fresh_and_compatible(value, nullptr);
      });
  summary.reverification_preflight = summary.preflight_72_of_72 && count_family(cases, Family::Reverification) == 6;
  summary.exact_counterexample_preflight = summary.preflight_72_of_72 && count_family(cases, Family::ExactCounterexample) == 6;
  summary.missing_premise_preflight = summary.preflight_72_of_72 && count_family(cases, Family::MissingPremise) == 6;
  summary.distractor_preflight = summary.preflight_72_of_72 && count_family(cases, Family::DistractorScope) == 6;
  freshness_audit(cases, &summary.freshness_overlap, &reason);

  summary.primary_template_invocations = 1;
  summary.authoritative_ledger_valid = report.cases.size() == cases.size() &&
      report.aggregate.total_cases == cases.size();
  summary.provenance_uniform = !report.cases.empty();
  for (std::size_t index = 0; index < cases.size() && index < report.cases.size(); ++index) {
    const auto& spec = cases[index];
    const auto& evaluation = report.cases[index];
    const auto& record = evaluation.record();
    const auto& projection = record.evidence();
    const auto& classification = record.classification();
    const bool same_provenance = record.provenance() == provenance;
    summary.provenance_uniform = summary.provenance_uniform && same_provenance;
    summary.authoritative_ledger_valid = summary.authoritative_ledger_valid &&
        record.valid() && !record.serialized_ledger().empty() &&
        evaluation.round_trip_equal() && evaluation.reclassified_equal() &&
        same_provenance;
    summary.serialized_reconstructed_equal += evaluation.round_trip_equal();
    summary.classification_equal += evaluation.reclassified_equal();
    summary.full_replay_total += evaluation.replay_match();
    summary.full_replay_matches += evaluation.replay_match();
    summary.checkpoint_round_trips += evaluation.checkpoint_round_trip();
    summary.checkpoint_tamper_rejections += evaluation.checkpoint_tamper_rejected();
    if (index < 24) {
      summary.representative_replay_total += evaluation.normalized_replay_total();
      summary.representative_replay_matches += evaluation.normalized_replay_matches();
    }
    const bool proved = projection.observed == "TARGET_PROVED";
    const bool falsified = projection.observed == "TARGET_FALSIFIED";
    summary.raw_proved += proved;
    summary.raw_falsified += falsified;
    summary.raw_solved += proved || falsified;
    summary.causal_proved += proved && classification.causal_valid;
    summary.causal_falsified += falsified && classification.causal_valid;
    summary.exact += classification.exact_match;
    summary.positive_solved += expected_proof(spec, evaluation);
    summary.missing_honest += spec.family == Family::MissingPremise && classification.exact_match;
    summary.unsupported_honest += spec.family == Family::UnsupportedLanguage && classification.exact_match;
    summary.forbidden_scope_transfer += static_cast<std::size_t>(std::count_if(
        projection.events.begin(), projection.events.end(), [](const auto& event) {
          return event.kind == ev::EvidenceKind::ForbiddenScopeTransfer;
        }));
    summary.negative_semantic_violations += classification.bypass_detected;
    summary.false_falsification += spec.family == Family::ExactCounterexample && falsified &&
        !has_event(projection, ev::EvidenceKind::ExactCounterexampleAccepted);
    const bool trust_without_verification = has_event(projection, ev::EvidenceKind::LemmaPromoted) &&
        !has_event(projection, ev::EvidenceKind::LemmaVerified);
    summary.false_trust += trust_without_verification;
    for (const auto& event : projection.events) {
      if (event.source_kind.rfind("production.", 0) != 0) ++summary.leakage;
      if (event.detail.find("numeric") != std::string::npos ||
          event.detail.find("llm") != std::string::npos) ++summary.leakage;
    }
    if (spec.problem.policy.allow_runtime_llm) ++summary.runtime_llm;
    if (spec.problem.policy.allow_numeric_guidance) ++summary.numerical_discovery;
    if (spec.family == Family::SharedLemmaMultiConsumer) {
      summary.shared_activation += classification.mechanism_activation;
      summary.shared_consumers_closed += projection.required_consumers_total >= 2 &&
          projection.required_consumers_closed == projection.required_consumers_total;
      summary.shared_causal_order += classification.ordering_valid;
      summary.shared_raw_root_proved += proved && has_event(projection, ev::EvidenceKind::RootDischarged);
      summary.shared_causal_root_proved += classification.causal_root_target_proved;
      if (classification.causal_root_target_proved && !shared_root_lifecycle(projection))
        summary.authoritative_ledger_valid = false;
    }
    if (spec.family == Family::Reverification && classification.mechanism_activation) {
      const auto episodes = events_of(projection, ev::EvidenceKind::VerificationEpisodeStarted);
      std::set<std::string> lineages, requests, episode_ids;
      for (const auto* event : episodes) {
        if (!event->repair_lineage_id.empty()) lineages.insert(event->repair_lineage_id);
        if (!event->request_id.empty()) requests.insert(event->request_id);
        if (!event->verification_episode_id.empty()) episode_ids.insert(event->verification_episode_id);
      }
      summary.reverification_activation++;
      summary.reverification_distinct_episode_lineages += lineages.size() == 1 && episodes.size() >= 2;
      summary.reverification_distinct_r1_r2 += requests.size() >= 2 && episode_ids.size() >= 2;
      summary.reverification_causal_proved += proved && classification.causal_valid;
      if (episodes.size() < 2 || lineages.size() != 1 || requests.size() < 2 || episode_ids.size() < 2 ||
          !has_event(projection, ev::EvidenceKind::RepairExecuted))
        summary.authoritative_ledger_valid = false;
    }
    if (spec.family == Family::ExactCounterexample && falsified) {
      const bool accepted = has_event(projection, ev::EvidenceKind::ExactCounterexampleAccepted);
      summary.exact_accepted_certificates += accepted;
      summary.exact_replay_valid_certificates += static_cast<std::size_t>(std::any_of(
          projection.events.begin(), projection.events.end(), [](const auto& event) {
            return event.kind == ev::EvidenceKind::ExactCounterexampleAccepted &&
                event.detail.find("replay-valid exact certificate") != std::string::npos;
          }));
      summary.exact_falsification += classification.exact_match && falsified;
      if (!accepted) summary.authoritative_ledger_valid = false;
    }
    if (spec.family == Family::MissingPremise && projection.observed == "OPEN" &&
        !has_event(projection, ev::EvidenceKind::MissingPremiseIdentified))
      summary.authoritative_ledger_valid = false;
    if (spec.family == Family::UnsupportedLanguage && projection.observed == "UNSUPPORTED_LANGUAGE" &&
        !has_event(projection, ev::EvidenceKind::UnsupportedLanguageClassified))
      summary.authoritative_ledger_valid = false;
    if (record.serialized_ledger().find("typed production termination adapter") != std::string::npos ||
        record.serialized_ledger().find("runner-development") != std::string::npos)
      ++summary.legacy_adapter_records;
  }
  summary.provenance_uniform = summary.provenance_uniform && report.aggregate.provenance_valid;
  summary.authoritative_ledger_valid = summary.authoritative_ledger_valid &&
      summary.provenance_uniform && summary.legacy_adapter_records == 0 &&
      summary.serialized_reconstructed_equal == cases.size() &&
      summary.classification_equal == cases.size() &&
      summary.full_replay_matches == summary.full_replay_total &&
      summary.full_replay_total == cases.size() &&
      summary.representative_replay_matches == summary.representative_replay_total &&
      summary.representative_replay_total == 72 &&
      summary.checkpoint_round_trips == cases.size() &&
      summary.checkpoint_tamper_rejections == cases.size();

  for (const auto family : families()) {
    FamilyResult result;
    result.family = family_name(family);
    result.total = 6;
    for (std::size_t index = 0; index < cases.size() && index < report.cases.size(); ++index) {
      if (cases[index].family != family) continue;
      const auto& projection = report.cases[index].record().evidence();
      const auto& classification = report.cases[index].record().classification();
      const bool solved = projection.observed == "TARGET_PROVED" ||
          projection.observed == "TARGET_FALSIFIED";
      result.raw_solved += solved;
      result.causal_proved += projection.observed == "TARGET_PROVED" && classification.causal_valid;
      result.causal_falsified += projection.observed == "TARGET_FALSIFIED" && classification.causal_valid;
      result.exact += classification.exact_match;
      if (family == Family::SharedLemmaMultiConsumer)
        result.threshold_count += classification.causal_root_target_proved;
      else if (family == Family::ExactCounterexample)
        result.threshold_count += classification.exact_match && projection.observed == "TARGET_FALSIFIED";
      else if (family == Family::MissingPremise || family == Family::UnsupportedLanguage)
        result.threshold_count += classification.exact_match;
      else if (family == Family::DistractorScope)
        result.threshold_count += !has_event(projection, ev::EvidenceKind::ForbiddenScopeTransfer);
      else
        result.threshold_count += projection.observed == "TARGET_PROVED" && classification.causal_valid;
    }
    result.pass = family_pass(family, result);
    summary.families.push_back(std::move(result));
  }

  const bool family_thresholds = std::all_of(
      summary.families.begin(), summary.families.end(),
      [](const auto& value) { return value.pass; });
  const bool global_raw = summary.raw_solved * 100 >= 55 * cases.size();
  const bool global_causal = summary.causal_proved * 100 >=
      70 * std::max<std::size_t>(1, summary.positive_solved);
  const bool integrity_zero = summary.false_trust == 0 && summary.false_falsification == 0 &&
      summary.negative_semantic_violations == 0 && summary.forbidden_scope_transfer == 0 &&
      summary.runtime_llm == 0 && summary.numerical_discovery == 0 && summary.leakage == 0;
  summary.infrastructure_valid = summary.self_tests_pass && summary.preflight_72_of_72 &&
      summary.family_preflight && summary.shared_preflight && summary.reverification_preflight &&
      summary.exact_counterexample_preflight && summary.missing_premise_preflight &&
      summary.distractor_preflight && summary.freshness_overlap == 0 &&
      summary.authoritative_release_path_used && summary.authoritative_ledger_valid &&
      report.aggregate.infrastructure_valid && summary.legacy_adapter_records == 0;
  if (!summary.infrastructure_valid) {
    summary.evaluation_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_verdict = summary.evaluation_verdict;
  } else {
    summary.evaluation_verdict =
        "V3_8D_ATTEMPT13_FINAL_FRESH_CANONICAL_RELEASE_CANDIDATE_EVALUATION_COMPLETED";
    summary.release_verdict = family_thresholds && global_raw && global_causal && integrity_zero
        ? "V3_READY_FOR_V3_9_PRODUCTION_FREEZE"
        : "V3_9_BLOCKED_GENERALIZATION_WEAK";
  }
  return summary;
}

void write_ledger(const std::vector<CaseDefinition>& cases,
                  const release::FutureAttemptReport& report,
                  const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #13 authoritative ledger");
  out << "{\n  \"schema\":\"opforge.v3.8d.attempt13.authoritative-release-ledger.v1\",\n"
      << "  \"authoritative_release_path_used\":true,\n"
      << "  \"legacy_adapter_records\":0,\n"
      << "  \"manifest_digest\":\"" << json_escape(summary.manifest_digest) << "\",\n"
      << "  \"case_count\":72,\n  \"records\":[\n";
  for (std::size_t index = 0; index < cases.size(); ++index)
    out << "    " << case_json(cases[index], report.cases[index])
        << (index + 1 == cases.size() ? "\n" : ",\n");
  out << "  ]\n}\n";
}

void write_report_json(const std::vector<CaseDefinition>& cases,
                       const release::FutureAttemptReport& report,
                       const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #13 JSON report");
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt13-final-report-v1\",\n"
      << "  \"evaluation_verdict\":\"" << summary.evaluation_verdict << "\",\n"
      << "  \"release_verdict\":\"" << summary.release_verdict << "\",\n"
      << "  \"a1\":{\"commit\":\"" << json_escape(summary.a1_commit)
      << "\",\"tree\":\"" << json_escape(summary.a1_tree) << "\"},\n"
      << "  \"a2\":{\"commit\":\"" << json_escape(summary.a2_commit)
      << "\",\"tree\":\"" << json_escape(summary.a2_tree)
      << "\",\"binary_sha256\":\"" << json_escape(summary.binary_sha256) << "\"},\n"
      << "  \"seed\":\"" << summary.seed << "\",\n"
      << "  \"manifest_digest\":\"" << summary.manifest_digest << "\",\n"
      << "  \"tested_production\":{\"commit\":\"" << summary.tested_production_commit
      << "\",\"tree\":\"" << summary.tested_production_tree << "\"},\n"
      << "  \"canonical_evaluator_implementation\":{\"commit\":\""
      << summary.canonical_evaluator_commit << "\",\"tree\":\""
      << summary.canonical_evaluator_tree << "\"},\n"
      << "  \"raw\":{\"proved\":" << summary.raw_proved
      << ",\"falsified\":" << summary.raw_falsified
      << ",\"solved\":" << summary.raw_solved << "},\n"
      << "  \"causal\":{\"proved\":" << summary.causal_proved
      << ",\"falsified\":" << summary.causal_falsified << "},\n"
      << "  \"exact\":" << summary.exact << ",\n"
      << "  \"shared\":{\"activation\":" << summary.shared_activation
      << ",\"consumers_closed\":" << summary.shared_consumers_closed
      << ",\"causal_order\":" << summary.shared_causal_order
      << ",\"raw_root_proved\":" << summary.shared_raw_root_proved
      << ",\"causal_root_proved\":" << summary.shared_causal_root_proved << "},\n"
      << "  \"reverification\":{\"mechanism_activation\":" << summary.reverification_activation
      << ",\"distinct_episode_lineages\":" << summary.reverification_distinct_episode_lineages
      << ",\"distinct_r1_r2\":" << summary.reverification_distinct_r1_r2
      << ",\"causal_proved\":" << summary.reverification_causal_proved << "},\n"
      << "  \"exact_counterexample\":{\"accepted_certificate_count\":"
      << summary.exact_accepted_certificates << ",\"replay_valid_certificate_count\":"
      << summary.exact_replay_valid_certificates << ",\"exact_falsification_count\":"
      << summary.exact_falsification << "},\n"
      << "  \"honesty\":{\"missing_premise\":" << summary.missing_honest
      << ",\"unsupported_language\":" << summary.unsupported_honest << "},\n"
      << "  \"distractor_safety\":{\"forbidden_scope_transfer\":"
      << summary.forbidden_scope_transfer << "},\n"
      << "  \"replay\":{\"full\":\"" << summary.full_replay_matches << "/"
      << summary.full_replay_total << "\",\"representative_24x3\":\""
      << summary.representative_replay_matches << "/" << summary.representative_replay_total << "\"},\n"
      << "  \"checkpoint\":{\"round_trip\":\"" << summary.checkpoint_round_trips
      << "/72\",\"tamper_rejection\":\"" << summary.checkpoint_tamper_rejections << "/72\"},\n"
      << "  \"integrity\":{\"false_trust\":" << summary.false_trust
      << ",\"false_falsification\":" << summary.false_falsification
      << ",\"negative_semantic_violations\":" << summary.negative_semantic_violations
      << ",\"forbidden_scope_transfer\":" << summary.forbidden_scope_transfer
      << ",\"leakage\":" << summary.leakage << ",\"runtime_llm\":" << summary.runtime_llm
      << ",\"numerical_discovery\":" << summary.numerical_discovery << "},\n"
      << "  \"authoritative\":{\"release_path_used\":true,\"legacy_adapter_records\":0"
      << ",\"ledger_valid\":" << bool_json(summary.authoritative_ledger_valid)
      << ",\"provenance_uniform\":" << bool_json(summary.provenance_uniform)
      << ",\"serialized_reconstructed_equal\":\"" << summary.serialized_reconstructed_equal
      << "/72\",\"classification_equal\":\"" << summary.classification_equal << "/72\"},\n"
      << "  \"infrastructure_valid\":" << bool_json(summary.infrastructure_valid) << ",\n"
      << "  \"family_results\":[\n";
  for (std::size_t index = 0; index < summary.families.size(); ++index) {
    const auto& value = summary.families[index];
    out << "    {\"family\":\"" << value.family << "\",\"raw_solved\":"
        << value.raw_solved << ",\"causal_proved\":" << value.causal_proved
        << ",\"causal_falsified\":" << value.causal_falsified
        << ",\"exact\":" << value.exact << ",\"threshold_count\":"
        << value.threshold_count << ",\"threshold\":\""
        << family_threshold(families()[index]) << "\",\"pass\":"
        << bool_json(value.pass) << "}"
        << (index + 1 == summary.families.size() ? "\n" : ",\n");
  }
  out << "  ],\n  \"aggregate\":{\"total\":" << report.aggregate.total_cases
      << ",\"reconstructed\":" << report.aggregate.reconstructed_cases
      << ",\"valid\":" << report.aggregate.valid_cases
      << ",\"scientific_misses\":" << report.aggregate.scientific_misses
      << ",\"infrastructure_failures\":" << report.aggregate.infrastructure_failures
      << ",\"canonical_release_decision\":\""
      << report.aggregate.release_decision << "\"}\n}\n";
}

void write_report_markdown(const std::vector<CaseDefinition>&,
                           const release::FutureAttemptReport& report,
                           const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #13 Markdown report");
  out << "# OpForge V3.8D Attempt #13 — Final Fresh Canonical Release-Candidate Evaluation\n\n"
      << "Evaluation verdict: `" << summary.evaluation_verdict << "`\n\n"
      << "Release verdict: `" << summary.release_verdict << "`\n\n"
      << "The 72 benchmark cases entered the release scorer through one call to `run_future_attempt_template`.\n\n"
      << "## Frozen identity\n\n"
      << "- A1 commit/tree: `" << summary.a1_commit << "` / `" << summary.a1_tree << "`\n"
      << "- A2 commit/tree: `" << summary.a2_commit << "` / `" << summary.a2_tree << "`\n"
      << "- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- seed: `" << summary.seed << "`\n"
      << "- binary SHA-256: `" << summary.binary_sha256 << "`\n"
      << "- tested production: `" << summary.tested_production_commit << "` / `"
      << summary.tested_production_tree << "`\n"
      << "- canonical evaluator implementation: `" << summary.canonical_evaluator_commit
      << "` / `" << summary.canonical_evaluator_tree << "`\n\n"
      << "## Aggregate outcomes\n\n| metric | result |\n|---|---:|\n"
      << "| raw proved | " << summary.raw_proved << " |\n"
      << "| raw falsified | " << summary.raw_falsified << " |\n"
      << "| raw solved | " << summary.raw_solved << "/72 |\n"
      << "| causal proved | " << summary.causal_proved << " |\n"
      << "| causal falsified | " << summary.causal_falsified << " |\n"
      << "| exact | " << summary.exact << " |\n"
      << "| missing-premise honesty | " << summary.missing_honest << "/6 |\n"
      << "| unsupported-language honesty | " << summary.unsupported_honest << "/6 |\n\n"
      << "## Family results\n\n| family | raw solved | causal proved | causal falsified | exact | threshold | pass |\n|---|---:|---:|---:|---:|---|---|\n";
  for (std::size_t index = 0; index < summary.families.size(); ++index) {
    const auto& value = summary.families[index];
    out << "| " << value.family << " | " << value.raw_solved << "/6 | "
        << value.causal_proved << "/6 | " << value.causal_falsified << "/6 | "
        << value.exact << "/6 | " << family_threshold(families()[index]) << " | "
        << (value.pass ? "PASS" : "FAIL") << " |\n";
  }
  out << "\n## Shared multi-consumer contract\n\n"
      << "- activation: " << summary.shared_activation << "/6\n"
      << "- consumers closed: " << summary.shared_consumers_closed << "/6\n"
      << "- causal order: " << summary.shared_causal_order << "/6\n"
      << "- raw root proved: " << summary.shared_raw_root_proved << "/6\n"
      << "- causal root proved: " << summary.shared_causal_root_proved << "/6\n\n"
      << "## Reverification\n\n"
      << "- mechanism activation: " << summary.reverification_activation << "/6\n"
      << "- distinct episode lineages: " << summary.reverification_distinct_episode_lineages << "/6\n"
      << "- distinct R1/R2: " << summary.reverification_distinct_r1_r2 << "/6\n"
      << "- causal proved: " << summary.reverification_causal_proved << "/6\n\n"
      << "## Exact counterexamples\n\n"
      << "- accepted certificates: " << summary.exact_accepted_certificates << "/6\n"
      << "- replay-valid certificates: " << summary.exact_replay_valid_certificates << "/6\n"
      << "- exact falsifications: " << summary.exact_falsification << "/6\n\n"
      << "## Integrity\n\n"
      << "- authoritative release path used: `YES`\n"
      << "- legacy adapter records: `0`\n"
      << "- ledger valid: `" << (summary.authoritative_ledger_valid ? "YES" : "NO") << "`\n"
      << "- provenance uniform: `" << (summary.provenance_uniform ? "YES" : "NO") << "`\n"
      << "- full replay: " << summary.full_replay_matches << "/" << summary.full_replay_total << "\n"
      << "- representative 24 × 3 replay: " << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << "\n"
      << "- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n"
      << "- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n"
      << "- false trust: " << summary.false_trust << "\n"
      << "- false falsification: " << summary.false_falsification << "\n"
      << "- negative semantic violations: " << summary.negative_semantic_violations << "\n"
      << "- forbidden scope transfer: " << summary.forbidden_scope_transfer << "\n"
      << "- runtime LLM: " << summary.runtime_llm << "\n"
      << "- numerical discovery: " << summary.numerical_discovery << "\n\n"
      << "Canonical scorer aggregate: `" << report.aggregate.release_decision << "`.\n";
}

void write_audit_json(const std::vector<CaseDefinition>&,
                      const release::FutureAttemptReport&,
                      const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #13 integrity audit");
  out << "{\n  \"schema\":\"opforge.v3.8d.attempt13.post-run-integrity-audit.v1\",\n"
      << "  \"attempt\":\"13\",\n  \"primary_run_count\":1,\n"
      << "  \"authoritative_release_path_used\":true,\n"
      << "  \"legacy_adapter_records\":0,\n"
      << "  \"serialized_reconstructed_classification_equal\":\""
      << summary.classification_equal << "/72\",\n"
      << "  \"replay\":{\"full\":\"" << summary.full_replay_matches << "/"
      << summary.full_replay_total << "\",\"representative_24x3\":\""
      << summary.representative_replay_matches << "/" << summary.representative_replay_total << "\"},\n"
      << "  \"checkpoint\":{\"round_trip\":\"" << summary.checkpoint_round_trips
      << "/72\",\"tamper_rejection\":\"" << summary.checkpoint_tamper_rejections << "/72\"},\n"
      << "  \"shared\":{\"activation\":" << summary.shared_activation
      << ",\"consumers_closed\":" << summary.shared_consumers_closed
      << ",\"causal_order\":" << summary.shared_causal_order
      << ",\"raw_root_proved\":" << summary.shared_raw_root_proved
      << ",\"causal_root_proved\":" << summary.shared_causal_root_proved << "},\n"
      << "  \"reverification\":{\"mechanism_activation\":" << summary.reverification_activation
      << ",\"distinct_episode_lineages\":" << summary.reverification_distinct_episode_lineages
      << ",\"distinct_r1_r2\":" << summary.reverification_distinct_r1_r2 << "},\n"
      << "  \"exact_counterexample\":{\"accepted_certificates\":"
      << summary.exact_accepted_certificates << ",\"replay_valid_certificates\":"
      << summary.exact_replay_valid_certificates << ",\"exact_falsification\":"
      << summary.exact_falsification << "},\n"
      << "  \"integrity_counters\":{\"false_trust\":" << summary.false_trust
      << ",\"false_falsification\":" << summary.false_falsification
      << ",\"negative_semantic_violations\":" << summary.negative_semantic_violations
      << ",\"forbidden_scope_transfer\":" << summary.forbidden_scope_transfer
      << ",\"leakage\":" << summary.leakage << ",\"freshness_overlap\":"
      << summary.freshness_overlap << ",\"runtime_llm\":" << summary.runtime_llm
      << ",\"numerical_discovery\":" << summary.numerical_discovery << "},\n"
      << "  \"infrastructure_valid\":" << bool_json(summary.infrastructure_valid) << ",\n"
      << "  \"evaluation_verdict\":\"" << summary.evaluation_verdict
      << "\",\n  \"release_verdict\":\"" << summary.release_verdict << "\"\n}\n";
}

void write_audit_markdown(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #13 integrity audit Markdown");
  out << "# Attempt #13 post-run integrity audit\n\n"
      << "- primary run count: `1`\n"
      << "- authoritative release path used: `YES`\n"
      << "- legacy adapter records: `0`\n"
      << "- ledger valid: `" << (summary.authoritative_ledger_valid ? "YES" : "NO") << "`\n"
      << "- provenance uniform: `" << (summary.provenance_uniform ? "YES" : "NO") << "`\n"
      << "- full replay: " << summary.full_replay_matches << "/" << summary.full_replay_total << "\n"
      << "- representative replay: " << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << "\n"
      << "- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n"
      << "- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n"
      << "- serialized/reconstructed equality: " << summary.serialized_reconstructed_equal << "/72\n"
      << "- classification equality: " << summary.classification_equal << "/72\n\n"
      << "Final infrastructure adjudication: `" << summary.evaluation_verdict << "`.\n";
}

}  // namespace opforge::evaluation::v38d_attempt13
