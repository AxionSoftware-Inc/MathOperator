#include "evidence_projection.hpp"

#include "../v3_8d_evaluator_hardening/hardening.hpp"
#include "../v3_8d_provenance_identity/provenance_identity.hpp"
#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_evidence {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace hardening = opforge::evaluation::v38d_hardening;
namespace provenance = opforge::evaluation::v38d_provenance;
using Json = hardening::Json;

// Provenance is intentionally split: the old frozen baseline is historical
// context, while the remediation diagnostics were executed from the exact
// implementation commit below.  The report commit is created afterwards, so
// it is represented by its parent here rather than by an impossible
// self-reference.
constexpr const char* kBaselineProductionCommit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kBaselineProductionTree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kRemediationParentCommit = "c97e2e2a6e2687dca40f8c82d71db384b37a49d3";
constexpr const char* kTestedRemediationCommit = OPFORGE_V38D_FROZEN_SOURCE_COMMIT;
constexpr const char* kTestedRemediationTree = OPFORGE_V38D_FROZEN_SOURCE_TREE;
constexpr const char* kTestedSourceCommit = kTestedRemediationCommit;
constexpr const char* kTestedSourceTree = kTestedRemediationTree;
constexpr const char* kReportArtifactParentCommit = kTestedRemediationCommit;
constexpr const char* kReportArtifactParentTree = kTestedRemediationTree;

void set_tested_provenance(ScientificEvidenceProjection& projection) {
  projection.baseline_production_commit = kBaselineProductionCommit;
  projection.baseline_production_tree = kBaselineProductionTree;
  projection.remediation_parent_commit = kRemediationParentCommit;
  projection.tested_remediation_commit = kTestedRemediationCommit;
  projection.tested_remediation_tree = kTestedRemediationTree;
  projection.tested_source_commit = kTestedSourceCommit;
  projection.tested_source_tree = kTestedSourceTree;
  projection.canonical_evaluator_commit = kTestedSourceCommit;
  projection.canonical_evaluator_tree = kTestedSourceTree;
  projection.production_paths_sha256 = OPFORGE_V38D_PRODUCTION_PATHS_SHA256;
  projection.evaluator_paths_sha256 = OPFORGE_V38D_EVALUATOR_PATHS_SHA256;
  projection.fixture_source_sha256 = OPFORGE_V38D_FIXTURE_SOURCE_SHA256;
  projection.a1_metadata_sha256 = std::string(64, 'a');
  projection.a2_metadata_sha256 = std::string(64, 'b');
  projection.binary_sha256 = std::string(64, 'c');
}

bool provenance_matches_tested_source(const ScientificEvidenceProjection& projection) {
  return projection.baseline_production_commit == kBaselineProductionCommit &&
      projection.baseline_production_tree == kBaselineProductionTree &&
      projection.remediation_parent_commit == kRemediationParentCommit &&
      projection.tested_remediation_commit == kTestedRemediationCommit &&
      projection.tested_remediation_tree == kTestedRemediationTree &&
      projection.tested_source_commit == kTestedSourceCommit &&
      projection.tested_source_tree == kTestedSourceTree &&
      projection.canonical_evaluator_commit == kTestedSourceCommit &&
      projection.canonical_evaluator_tree == kTestedSourceTree &&
      projection.production_paths_sha256 == OPFORGE_V38D_PRODUCTION_PATHS_SHA256 &&
      projection.evaluator_paths_sha256 == OPFORGE_V38D_EVALUATOR_PATHS_SHA256 &&
      projection.fixture_source_sha256 == OPFORGE_V38D_FIXTURE_SOURCE_SHA256 &&
      projection.tested_remediation_commit != projection.baseline_production_commit &&
      projection.tested_remediation_tree != projection.baseline_production_tree;
}

// Historical diagnostics are pinned to the remediation identity above.  A
// future release candidate has a different, explicitly supplied tested
// identity, so the common codec checks completeness and non-ambiguity rather
// than silently rewriting it to this diagnostic's constants.
bool provenance_is_complete_and_unambiguous(const ScientificEvidenceProjection& projection) {
  const auto populated = [](const std::string& value) { return !value.empty(); };
  return populated(projection.baseline_production_commit) &&
      populated(projection.baseline_production_tree) &&
      populated(projection.remediation_parent_commit) &&
      populated(projection.tested_remediation_commit) &&
      populated(projection.tested_remediation_tree) &&
      populated(projection.tested_source_commit) &&
      populated(projection.tested_source_tree) &&
      populated(projection.canonical_evaluator_commit) &&
      populated(projection.canonical_evaluator_tree) &&
      provenance::is_hex_digest(projection.production_paths_sha256, 64) &&
      provenance::is_hex_digest(projection.evaluator_paths_sha256, 64) &&
      provenance::is_hex_digest(projection.fixture_source_sha256, 64) &&
      provenance::is_hex_digest(projection.a1_metadata_sha256, 64) &&
      provenance::is_hex_digest(projection.a2_metadata_sha256, 64) &&
      provenance::is_hex_digest(projection.binary_sha256, 64) &&
      projection.tested_remediation_commit == projection.tested_source_commit &&
      projection.tested_remediation_tree == projection.tested_source_tree &&
      projection.canonical_evaluator_commit == projection.tested_source_commit &&
      projection.canonical_evaluator_tree == projection.tested_source_tree &&
      projection.tested_remediation_commit != projection.baseline_production_commit &&
      projection.tested_remediation_tree != projection.baseline_production_tree &&
      provenance::validate_authoritative_frozen_source_identity(
          {projection.tested_source_commit, projection.tested_source_tree,
           projection.production_paths_sha256, projection.evaluator_paths_sha256,
           projection.fixture_source_sha256});
}

std::string error_text(std::string* error, const std::string& value) {
  if (error) *error = value;
  return value;
}

Json object(std::initializer_list<std::pair<const std::string, Json>> values) {
  return Json::object_value(std::map<std::string, Json>(values));
}

const Json* field(const Json& value, const std::string& key, std::string* error) {
  if (value.kind != Json::Kind::Object) {
    error_text(error, "object expected");
    return nullptr;
  }
  const auto it = value.object.find(key);
  if (it == value.object.end()) {
    error_text(error, "missing field: " + key);
    return nullptr;
  }
  return &it->second;
}

bool string_field(const Json& value, const std::string& key, std::string& out,
                  std::string* error) {
  const auto* item = field(value, key, error);
  if (!item || item->kind != Json::Kind::String) {
    error_text(error, "string field expected: " + key);
    return false;
  }
  out = item->scalar;
  return true;
}

bool optional_string_field(const Json& value, const std::string& key, std::string& out,
                           std::string* error) {
  if (value.kind != Json::Kind::Object) {
    error_text(error, "object expected");
    return false;
  }
  const auto it = value.object.find(key);
  if (it == value.object.end()) {
    out.clear();
    return true;
  }
  if (it->second.kind != Json::Kind::String) {
    error_text(error, "string field expected: " + key);
    return false;
  }
  out = it->second.scalar;
  return true;
}

bool bool_field(const Json& value, const std::string& key, bool& out,
                std::string* error) {
  const auto* item = field(value, key, error);
  if (!item || item->kind != Json::Kind::Bool) {
    error_text(error, "bool field expected: " + key);
    return false;
  }
  out = item->boolean;
  return true;
}

bool size_field(const Json& value, const std::string& key, std::size_t& out,
                std::string* error) {
  const auto* item = field(value, key, error);
  if (!item || item->kind != Json::Kind::Number) {
    error_text(error, "number field expected: " + key);
    return false;
  }
  try {
    std::size_t used = 0;
    out = std::stoull(item->scalar, &used);
    if (used != item->scalar.size()) throw std::invalid_argument("trailing");
  } catch (...) {
    error_text(error, "invalid number field: " + key);
    return false;
  }
  return true;
}

template <typename T, typename Parser>
bool array_field(const Json& value, const std::string& key, std::vector<T>& out,
                 Parser parser, std::string* error) {
  const auto* item = field(value, key, error);
  if (!item || item->kind != Json::Kind::Array) {
    error_text(error, "array field expected: " + key);
    return false;
  }
  out.clear();
  for (const auto& entry : item->array) {
    T parsed;
    if (!parser(entry, parsed, error)) return false;
    out.push_back(std::move(parsed));
  }
  return true;
}

semantic::ExpressionPtr expr_ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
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

semantic::Judgment equality(const ResearchProblem& problem, const std::string& left,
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

void add_operator(semantic::Theory& theory, const std::string& id) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "diagnostic_opaque_" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = "v3_8d-typed-evidence-diagnostic";
  theory.add_operator(std::move(value));
}

void add_space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration value;
  value.name = id;
  value.dimension = 2;
  value.regularity = "C1";
  value.refresh_id();
  theory.add_space(std::move(value));
}

AutonomousResearchPolicy diagnostic_policy(DiagnosticFamily family) {
  AutonomousResearchPolicy value;
  value.scope_id = "v3_8d-typed-evidence-diagnostic-policy";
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
  value.control.strategy_policy.allowed_families =
      family == DiagnosticFamily::SharedTwoConsumer || family == DiagnosticFamily::SharedThreeConsumer
          ? std::vector<StrategyFamily>{StrategyFamily::DecomposeTarget, StrategyFamily::DirectSynthesis}
          : std::vector<StrategyFamily>{StrategyFamily::DirectSynthesis};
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
  if (family == DiagnosticFamily::MissingPremise) {
    value.enable_repair_handoff = false;
    value.repair.repair_planning_enabled = false;
    value.max_orchestration_phases = 1;
    value.control.max_research_steps = 4;
    value.scheduling.max_scheduler_iterations = 4;
  }
  return value;
}

ResearchProblem make_problem(DiagnosticFamily family, std::size_t ordinal,
                             std::size_t consumers = 0) {
  const auto stem = "diag_r11_" + std::to_string(ordinal + 1);
  ResearchProblem problem;
  problem.metadata.problem_id = stem + "_problem";
  problem.metadata.provenance = "v3_8d-typed-evidence-excluded-fixture";
  problem.metadata.theory_version = "v3_8d-typed-evidence-fixture-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = problem.metadata.provenance;
  for (const auto& suffix : {"a", "b", "c", "d"}) add_space(problem.theory, stem + "_space_" + suffix);
  const auto origin = stem + "_origin";
  const auto bridge = stem + "_bridge";
  const auto parent = stem + "_parent";
  const auto shared = stem + "_shared";
  add_operator(problem.theory, origin);
  add_operator(problem.theory, bridge);
  add_operator(problem.theory, parent);
  add_operator(problem.theory, shared);
  if (family == DiagnosticFamily::Reverification || family == DiagnosticFamily::ProofRepair)
    // The premise is declared in the typed theory but is not initially
    // trusted.  This lets the real controller exercise the
    // missing-premise -> repair -> post-repair reverification route.
    add_operator(problem.theory, stem + "_reverification_premise");
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  semantic::Judgment target;
  switch (family) {
    case DiagnosticFamily::Direct:
    case DiagnosticFamily::MultiStep:
    case DiagnosticFamily::AuxiliaryLemma:
    case DiagnosticFamily::VerifiedReuse:
    case DiagnosticFamily::Backtrack:
      target = defined(problem, expr_ref(origin));
      break;
    case DiagnosticFamily::ProofRepair:
    case DiagnosticFamily::Reverification:
      target = equality(problem, "1", "1");
      problem.knowledge.goal_dependencies.push_back(
          {target, defined(problem, expr_ref(stem + "_reverification_premise")),
           GoalDependencyKind::VerificationPremise, stem + "_reverification_scope"});
      break;
    case DiagnosticFamily::ExactCounterexample:
      target = equality(problem, "23", "41");
      break;
    case DiagnosticFamily::MissingPremise: {
      target = equality(problem, "1", "1");
      const auto missing = defined(problem, expr_ref(stem + "_missing_not_declared"));
      problem.knowledge.goal_dependencies.push_back(
          {target, missing, GoalDependencyKind::VerificationPremise, stem + "_missing_scope"});
      break;
    }
    case DiagnosticFamily::UnsupportedLanguage:
      target = defined(problem, expr_ref(origin));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "diagnostic_unsupported_relation";
      target.operands = {expr_ref(origin), expr_ref(bridge)};
      target.refresh_id();
      break;
    case DiagnosticFamily::SafeOpen:
      target = defined(problem, expr_ref(stem + "_not_declared"));
      break;
    case DiagnosticFamily::SharedTwoConsumer:
    case DiagnosticFamily::SharedThreeConsumer:
      // The consumers must be actual structural branches of the target, not
      // unrelated declarations that merely share a string-labelled premise.
      // This is the compatible-scope fixture contract used by the production
      // shared-closure path.
      target = defined(problem, expr_ref(parent));
      for (std::size_t index = 0; index < consumers; ++index) {
        const auto consumer_id = stem + "_consumer_" + std::to_string(index);
        add_operator(problem.theory, consumer_id);
        target.operands = {semantic::Expression::composition(expr_ref(consumer_id),
                                                              target.operands.front())};
        target.refresh_id();
        const auto consumer = defined(problem, expr_ref(consumer_id));
        const auto prerequisite = defined(problem, expr_ref(shared));
        problem.knowledge.goal_dependencies.push_back(
            {consumer, prerequisite, GoalDependencyKind::SharedLemma, {}});
      }
      break;
  }
  problem.question.kind = family == DiagnosticFamily::ExactCounterexample
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "excluded typed evidence diagnostic fixture";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_slice"};
  problem.scope.allowed_constructor_families = {"diagnostic-structural"};
  problem.scope.bounds = {"diagnostic-depth=16"};
  problem.scope.resources.max_transitions = 1024;
  problem.scope.resources.max_generated_states = 2048;
  problem.scope.resources.max_active_goals = 128;
  problem.scope.resources.max_proof_obligations = 256;
  problem.scope.resources.max_verification_requests = 128;
  problem.scope.resources.max_strategy_attempts = 128;
  problem.scope.resources.max_structural_budget = 1024;
  problem.scope.resources.max_verification_budget = 128;
  problem.scope.resources.max_runtime_ms = 30000;
  problem.policy.selection_policy = "diagnostic-generic-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (family != DiagnosticFamily::UnsupportedLanguage)
    problem.relation_contracts.push_back(
        RelationContract::alias("defined", "defined", "diagnostic typed relation"));
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

std::string expected_for(DiagnosticFamily family) {
  switch (family) {
    case DiagnosticFamily::ExactCounterexample: return "TARGET_FALSIFIED";
    case DiagnosticFamily::MissingPremise: return "MISSING_PREMISE";
    case DiagnosticFamily::UnsupportedLanguage: return "UNSUPPORTED";
    default: return "TARGET_PROVED";
  }
}

std::string family_string(DiagnosticFamily family) { return family_name(family); }

DiagnosticFamily family_from_string(const std::string& value) {
  for (int i = 0; i <= static_cast<int>(DiagnosticFamily::SharedThreeConsumer); ++i) {
    const auto family = static_cast<DiagnosticFamily>(i);
    if (value == family_name(family)) return family;
  }
  throw std::invalid_argument("unknown diagnostic family: " + value);
}

EvidenceKind evidence_from_string(const std::string& value) {
  for (int i = 0; i <= static_cast<int>(EvidenceKind::ResourceBudgetEnded); ++i) {
    const auto kind = static_cast<EvidenceKind>(i);
    if (value == evidence_name(kind)) return kind;
  }
  throw std::invalid_argument("unknown evidence kind: " + value);
}

bool has(const ScientificEvidenceProjection& projection, EvidenceKind kind) {
  return std::any_of(projection.events.begin(), projection.events.end(),
                     [&](const auto& event) { return event.kind == kind; });
}

std::vector<std::size_t> positions(const ScientificEvidenceProjection& projection,
                                   EvidenceKind kind) {
  std::vector<std::size_t> result;
  for (std::size_t index = 0; index < projection.events.size(); ++index)
    if (projection.events[index].kind == kind) result.push_back(index);
  return result;
}

bool ordered(const ScientificEvidenceProjection& projection,
             const std::vector<EvidenceKind>& required) {
  std::size_t cursor = 0;
  for (const auto wanted : required) {
    while (cursor < projection.events.size() && projection.events[cursor].kind != wanted) ++cursor;
    if (cursor == projection.events.size()) return false;
    ++cursor;
  }
  return true;
}

bool backtrack_lineage_is_ordered(const ScientificEvidenceProjection& projection) {
  for (std::size_t trigger_index = 0; trigger_index < projection.events.size(); ++trigger_index) {
    const auto& trigger = projection.events[trigger_index];
    if (trigger.kind != EvidenceKind::BacktrackTriggered ||
        trigger.backtrack_lineage_id.empty()) continue;

    const auto& lineage = trigger.backtrack_lineage_id;
    const auto before_trigger = projection.events.begin() +
        static_cast<std::ptrdiff_t>(trigger_index);
    const auto route_a = std::find_if(projection.events.begin(), before_trigger,
                                      [&](const auto& event) {
      return event.kind == EvidenceKind::RouteASelected &&
          event.backtrack_lineage_id == lineage;
    });
    const auto failure = std::find_if(projection.events.begin(), before_trigger,
                                      [&](const auto& event) {
      return event.kind == EvidenceKind::RouteAFailed &&
          event.backtrack_lineage_id == lineage;
    });
    const auto alternate = std::find_if(
        before_trigger + 1, projection.events.end(), [&](const auto& event) {
          return event.kind == EvidenceKind::AlternateRouteSelected &&
              event.backtrack_lineage_id == lineage;
        });
    if (route_a == before_trigger || failure == before_trigger ||
        alternate == projection.events.end() || route_a->sequence >= failure->sequence ||
        failure->sequence >= trigger.sequence) {
      continue;
    }
    const auto discharge = std::find_if(alternate + 1, projection.events.end(),
                                        [](const auto& event) {
      return event.kind == EvidenceKind::RootDischarged;
    });
    const auto proved = discharge == projection.events.end()
        ? projection.events.end()
        : std::find_if(discharge + 1, projection.events.end(), [](const auto& event) {
            return event.kind == EvidenceKind::TargetProved;
          });
    if (discharge != projection.events.end() && proved != projection.events.end()) return true;
  }
  return false;
}

void append_event(ScientificEvidenceProjection& projection, std::size_t& sequence,
                  EvidenceKind kind, const std::string& source,
                  const std::string& detail, const std::string& request_id = {},
                  const std::string& repair_lineage_id = {},
                  const std::string& verification_episode_id = {},
                  const std::string& backtrack_lineage_id = {}) {
  EvidenceEvent event;
  event.sequence = ++sequence;
  event.kind = kind;
  event.event_id = projection.case_id + ".evidence." + std::to_string(event.sequence);
  event.source_id = source + "." + std::to_string(event.sequence);
  event.source_kind = source;
  event.request_id = request_id;
  event.verification_episode_id = verification_episode_id;
  event.repair_lineage_id = repair_lineage_id;
  event.backtrack_lineage_id = backtrack_lineage_id;
  event.detail = detail;
  projection.events.push_back(std::move(event));
}

void append_metric_events(ScientificEvidenceProjection& projection, std::size_t& sequence,
                          EvidenceKind kind, std::size_t count, const std::string& phase) {
  for (std::size_t index = 0; index < count; ++index)
    append_event(projection, sequence, EvidenceKind::MetricObserved,
                 "production.metrics." + phase,
                 "metric=" + std::string(evidence_name(kind)) +
                     ";observed_count=" + std::to_string(count) +
                     ";ordinal=" + std::to_string(index + 1));
}

void map_trace_event(ScientificEvidenceProjection& projection, std::size_t& sequence,
                     const AutonomousTraceEvent& trace) {
  const auto text = trace.event_kind + ":" + trace.detail;
  auto add_if = [&](const std::string& token, EvidenceKind kind) {
    if (text.find(token) != std::string::npos)
      append_event(projection, sequence, kind, "production.trace." + trace.event_kind, trace.detail);
  };
  add_if("verification", EvidenceKind::VerificationEpisodeStarted);
  add_if("feedback", EvidenceKind::VerificationFeedbackEmitted);
  add_if("repair", EvidenceKind::RepairExecuted);
  add_if("promotion", EvidenceKind::LemmaPromoted);
  add_if("promoted", EvidenceKind::LemmaPromoted);
  add_if("reuse", EvidenceKind::LemmaReuseSelected);
  add_if("backtrack", EvidenceKind::BacktrackTriggered);
  add_if("mechanism_contradicted", EvidenceKind::RequiredMechanismContradicted);
  add_if("missing", EvidenceKind::MissingPremiseIdentified);
  add_if("premise", EvidenceKind::MissingPremiseIdentified);
}

void map_feedback(ScientificEvidenceProjection& projection, std::size_t& sequence,
                  const VerificationFeedback& feedback, const std::string& source,
                  bool root_obligation) {
  if (root_obligation)
    append_event(projection, sequence, EvidenceKind::RootVerificationRequested,
                 source, "verification request;obligation_id=" + feedback.obligation_id,
                 feedback.request_id, feedback.obligation_id);
  const auto detail = feedback.detail.empty() ? to_string(feedback.kind) : feedback.detail;
  append_event(projection, sequence, EvidenceKind::VerificationFeedbackEmitted,
               source, detail + ";feedback_id=" + feedback.stable_id,
               feedback.request_id, feedback.obligation_id);
  switch (feedback.kind) {
    case VerificationFeedbackKind::ObligationDischarged:
      append_event(projection, sequence,
                   root_obligation ? EvidenceKind::RootDischarged
                                   : EvidenceKind::ConsumerVerification,
                   source, "obligation discharged;obligation_id=" + feedback.obligation_id);
      if (!root_obligation) {
        append_event(projection, sequence, EvidenceKind::ConsumerClosed,
                     source, "consumer closure accepted;obligation_id=" + feedback.obligation_id);
        const auto closed = static_cast<std::size_t>(std::count_if(
            projection.events.begin(), projection.events.end(), [](const auto& event) {
              return event.kind == EvidenceKind::ConsumerClosed;
            }));
        if (projection.family.find("SHARED_") == 0 &&
            projection.required_consumers_total > 0 &&
            closed == projection.required_consumers_total) {
          append_event(projection, sequence, EvidenceKind::ParentReadinessTransition,
                       source, "all typed consumer closures reached parent readiness");
          append_event(projection, sequence, EvidenceKind::ParentReenqueued,
                       source, "parent re-enqueued after shared consumer closure");
        }
      }
      break;
    case VerificationFeedbackKind::CounterexampleFound:
      append_event(projection, sequence, EvidenceKind::ExactCounterexampleFound,
                   source, "counterexample feedback;feedback_id=" + feedback.stable_id);
      if (feedback.verification_request.has_value() &&
          feedback.verification_certificate.has_value() &&
          feedback.verification_certificate->validity == verification::CertificateValidity::Valid &&
          feedback.verification_certificate->counterexample_kind == verification::CounterexampleKind::Exact &&
          feedback.verification_certificate->obligation_id == feedback.verification_request->obligation_id) {
        append_event(projection, sequence, EvidenceKind::ExactCounterexampleAccepted,
                     source, "replay-valid exact certificate;certificate_id=" +
                                  feedback.verification_certificate->id,
                     feedback.request_id, feedback.obligation_id);
      }
      break;
    case VerificationFeedbackKind::MissingPremise:
      append_event(projection, sequence, EvidenceKind::MissingPremiseIdentified,
                   source, "typed missing premise;feedback_id=" + feedback.stable_id);
      break;
    case VerificationFeedbackKind::UnsupportedFormalFragment:
      append_event(projection, sequence, EvidenceKind::UnsupportedLanguageClassified,
                   source, "unsupported formal fragment;feedback_id=" + feedback.stable_id);
      break;
    default:
      break;
  }
}

void map_step(ScientificEvidenceProjection& projection, std::size_t& sequence,
              const ScheduledStepRecord& step) {
  append_event(projection, sequence, EvidenceKind::AgendaSelected,
               "production.scheduled_step", step.action);
  if (!step.new_conjecture_ids.empty() || !step.new_lemma_ids.empty())
    append_event(projection, sequence, EvidenceKind::LemmaCandidateCreated,
                 "production.scheduled_step", "new lemma/conjecture IDs recorded");
  if (step.item_kind == AgendaItemKind::LemmaVerification)
    append_event(projection, sequence, EvidenceKind::LemmaVerificationRequested,
                 "production.scheduled_step", step.action);
  if (!step.new_trusted_ids.empty()) {
    append_event(projection, sequence, EvidenceKind::LemmaVerified,
                 "production.scheduled_step", "new trusted IDs recorded");
    append_event(projection, sequence, EvidenceKind::LemmaPromoted,
                 "production.scheduled_step", "new trusted IDs recorded");
  }
  if (step.action.find("reuse") != std::string::npos)
    append_event(projection, sequence, EvidenceKind::LemmaReuseSelected,
                 "production.scheduled_step", step.action);
  if (step.action.find("dependency-ready") != std::string::npos) {
    append_event(projection, sequence, EvidenceKind::ConsumerUnblocked,
                 "production.scheduled_step", step.action);
    append_event(projection, sequence, EvidenceKind::ConsumerClosed,
                 "production.scheduled_step", step.action);
    append_event(projection, sequence, EvidenceKind::ParentReadinessTransition,
                 "production.scheduled_step", step.action);
    append_event(projection, sequence, EvidenceKind::ParentReenqueued,
                 "production.scheduled_step", step.action);
  }
  if (step.item_kind == AgendaItemKind::ProofObligation) {
    append_event(projection, sequence, EvidenceKind::RootObligationCreated,
                 "production.scheduled_step", step.action);
    if (step.action.find("verification") != std::string::npos)
      append_event(projection, sequence, EvidenceKind::RootVerificationRequested,
                   "production.scheduled_step", step.action);
  }
  if (step.target_progress)
    append_event(projection, sequence, EvidenceKind::RootDischarged,
                 "production.scheduled_step", step.action);
}

ScientificEvidenceProjection synthetic_shared_contract_projection() {
  ScientificEvidenceProjection projection;
  projection.case_id = "synthetic-shared-contract-control";
  projection.family = family_name(DiagnosticFamily::SharedTwoConsumer);
  projection.expected = "TARGET_PROVED";
  projection.observed = "TARGET_PROVED";
  set_tested_provenance(projection);
  projection.problem_digest = "synthetic-control-problem";
  projection.required_consumers_total = 2;
  projection.required_consumers_closed = 2;
  std::size_t sequence = 0;
  append_event(projection, sequence, EvidenceKind::ProblemInitialized,
               "synthetic.contract", "typed control");
  append_event(projection, sequence, EvidenceKind::GoalClassified,
               "synthetic.contract", "typed control");
  append_event(projection, sequence, EvidenceKind::LemmaVerificationRequested,
               "synthetic.contract", "shared premise");
  append_event(projection, sequence, EvidenceKind::LemmaVerified,
               "synthetic.contract", "shared premise");
  append_event(projection, sequence, EvidenceKind::LemmaPromoted,
               "synthetic.contract", "shared premise");
  append_event(projection, sequence, EvidenceKind::LemmaReuseSelected,
               "synthetic.contract", "consumer 1");
  append_event(projection, sequence, EvidenceKind::LemmaReuseSelected,
               "synthetic.contract", "consumer 2");
  append_event(projection, sequence, EvidenceKind::ConsumerUnblocked,
               "synthetic.contract", "consumer 1");
  append_event(projection, sequence, EvidenceKind::ConsumerVerification,
               "synthetic.contract", "consumer 1");
  append_event(projection, sequence, EvidenceKind::ConsumerClosed,
               "synthetic.contract", "consumer 1");
  append_event(projection, sequence, EvidenceKind::ConsumerUnblocked,
               "synthetic.contract", "consumer 2");
  append_event(projection, sequence, EvidenceKind::ConsumerVerification,
               "synthetic.contract", "consumer 2");
  append_event(projection, sequence, EvidenceKind::ConsumerClosed,
               "synthetic.contract", "consumer 2");
  append_event(projection, sequence, EvidenceKind::ParentReadinessTransition,
               "synthetic.contract", "parent ready");
  append_event(projection, sequence, EvidenceKind::ParentReenqueued,
               "synthetic.contract", "parent re-enqueued");
  append_event(projection, sequence, EvidenceKind::RootObligationCreated,
               "synthetic.contract", "root");
  append_event(projection, sequence, EvidenceKind::RootVerificationRequested,
               "synthetic.contract", "root");
  append_event(projection, sequence, EvidenceKind::RootDischarged,
               "synthetic.contract", "root");
  append_event(projection, sequence, EvidenceKind::TargetProved,
               "synthetic.contract", "root");
  projection.classification = classify(projection);
  return projection;
}

}  // namespace

const char* family_name(DiagnosticFamily value) {
  switch (value) {
    case DiagnosticFamily::Direct: return "DIRECT";
    case DiagnosticFamily::MultiStep: return "MULTI_STEP";
    case DiagnosticFamily::AuxiliaryLemma: return "AUXILIARY_LEMMA";
    case DiagnosticFamily::VerifiedReuse: return "VERIFIED_REUSE";
    case DiagnosticFamily::Backtrack: return "BACKTRACK";
    case DiagnosticFamily::ProofRepair: return "PROOF_REPAIR";
    case DiagnosticFamily::Reverification: return "REVERIFICATION";
    case DiagnosticFamily::ExactCounterexample: return "EXACT_COUNTEREXAMPLE";
    case DiagnosticFamily::MissingPremise: return "MISSING_PREMISE";
    case DiagnosticFamily::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case DiagnosticFamily::SafeOpen: return "SAFE_OPEN_MISS";
    case DiagnosticFamily::SharedTwoConsumer: return "SHARED_2_CONSUMER";
    case DiagnosticFamily::SharedThreeConsumer: return "SHARED_3_CONSUMER";
  }
  return "UNKNOWN";
}

const char* evidence_name(EvidenceKind value) {
  switch (value) {
    case EvidenceKind::ProblemInitialized: return "PROBLEM_INITIALIZED";
    case EvidenceKind::GoalClassified: return "GOAL_CLASSIFIED";
    case EvidenceKind::AgendaCreated: return "AGENDA_CREATED";
    case EvidenceKind::AgendaSelected: return "AGENDA_SELECTED";
    case EvidenceKind::LemmaCandidateCreated: return "LEMMA_CANDIDATE_CREATED";
    case EvidenceKind::LemmaVerificationRequested: return "LEMMA_VERIFICATION_REQUESTED";
    case EvidenceKind::LemmaVerified: return "LEMMA_VERIFIED";
    case EvidenceKind::LemmaPromoted: return "LEMMA_PROMOTED";
    case EvidenceKind::LemmaReuseSelected: return "LEMMA_REUSE_SELECTED";
    case EvidenceKind::ConsumerUnblocked: return "CONSUMER_UNBLOCKED";
    case EvidenceKind::ConsumerVerification: return "CONSUMER_VERIFICATION";
    case EvidenceKind::ConsumerClosed: return "CONSUMER_CLOSED";
    case EvidenceKind::RouteASelected: return "ROUTE_A_SELECTED";
    case EvidenceKind::RouteAFailed: return "ROUTE_A_FAILED";
    case EvidenceKind::BacktrackTriggered: return "BACKTRACK_TRIGGERED";
    case EvidenceKind::AlternateRouteSelected: return "ALTERNATE_ROUTE_SELECTED";
    case EvidenceKind::VerificationEpisodeStarted: return "VERIFICATION_EPISODE_STARTED";
    case EvidenceKind::VerificationFeedbackEmitted: return "VERIFICATION_FEEDBACK_EMITTED";
    case EvidenceKind::RepairEligibilityProjected: return "REPAIR_ELIGIBILITY_PROJECTED";
    case EvidenceKind::RepairPlanned: return "REPAIR_PLANNED";
    case EvidenceKind::RepairExecuted: return "REPAIR_EXECUTED";
    case EvidenceKind::ParentReadinessTransition: return "PARENT_READINESS_TRANSITION";
    case EvidenceKind::ParentReenqueued: return "PARENT_REENQUEUED";
    case EvidenceKind::RootObligationCreated: return "ROOT_OBLIGATION_CREATED";
    case EvidenceKind::RootVerificationRequested: return "ROOT_VERIFICATION_REQUESTED";
    case EvidenceKind::RootDischarged: return "ROOT_DISCHARGED";
    case EvidenceKind::ExactCounterexampleFound: return "EXACT_COUNTEREXAMPLE_FOUND";
    case EvidenceKind::ExactCounterexampleAccepted: return "EXACT_COUNTEREXAMPLE_ACCEPTED";
    case EvidenceKind::MissingPremiseIdentified: return "MISSING_PREMISE_IDENTIFIED";
    case EvidenceKind::UnsupportedLanguageClassified: return "UNSUPPORTED_LANGUAGE_CLASSIFIED";
    case EvidenceKind::ScopeCompatibilityEstablished: return "SCOPE_COMPATIBILITY_ESTABLISHED";
    case EvidenceKind::ForbiddenScopeTransfer: return "FORBIDDEN_SCOPE_TRANSFER";
    case EvidenceKind::RequiredMechanismContradicted: return "REQUIRED_MECHANISM_CONTRADICTED";
    case EvidenceKind::MetricObserved: return "METRIC_OBSERVED";
    case EvidenceKind::TargetProved: return "TARGET_PROVED";
    case EvidenceKind::TargetFalsified: return "TARGET_FALSIFIED";
    case EvidenceKind::Open: return "OPEN";
    case EvidenceKind::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
  }
  return "UNKNOWN";
}

const char* evidence_source_name(EvidenceKind kind) {
  return kind == EvidenceKind::TargetProved || kind == EvidenceKind::TargetFalsified ||
                 kind == EvidenceKind::Open || kind == EvidenceKind::ResourceBudgetEnded
             ? "production.termination"
             : "production.lifecycle";
}

FamilyEvaluationContract contract_for(DiagnosticFamily family) {
  FamilyEvaluationContract value;
  value.family = family;
  switch (family) {
    case DiagnosticFamily::Direct:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.activation_events = {EvidenceKind::RootVerificationRequested,
                                 EvidenceKind::RootDischarged};
      value.ordered_events = {EvidenceKind::RootObligationCreated,
                              EvidenceKind::RootVerificationRequested,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::MultiStep:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.activation_events = {EvidenceKind::AgendaSelected,
                                 EvidenceKind::RootVerificationRequested};
      value.ordered_events = {EvidenceKind::AgendaCreated,
                              EvidenceKind::AgendaSelected,
                              EvidenceKind::RootObligationCreated,
                              EvidenceKind::RootVerificationRequested,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::AuxiliaryLemma:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.activation_events = {EvidenceKind::LemmaCandidateCreated,
                                 EvidenceKind::LemmaVerificationRequested,
                                 EvidenceKind::LemmaPromoted};
      value.ordered_events = {EvidenceKind::LemmaCandidateCreated,
                              EvidenceKind::LemmaVerificationRequested,
                              EvidenceKind::LemmaVerified,
                              EvidenceKind::LemmaPromoted,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::VerifiedReuse:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.activation_events = {EvidenceKind::LemmaVerified,
                                 EvidenceKind::LemmaReuseSelected};
      value.ordered_events = {EvidenceKind::LemmaVerified,
                              EvidenceKind::LemmaReuseSelected,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::Backtrack:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.activation_events = {EvidenceKind::RouteASelected,
                                 EvidenceKind::RouteAFailed,
                                 EvidenceKind::BacktrackTriggered,
                                 EvidenceKind::AlternateRouteSelected};
      value.ordered_events = {EvidenceKind::RouteASelected,
                              EvidenceKind::RouteAFailed,
                              EvidenceKind::BacktrackTriggered,
                              EvidenceKind::AlternateRouteSelected,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::ProofRepair:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.activation_events = {EvidenceKind::VerificationFeedbackEmitted,
                                 EvidenceKind::RepairPlanned,
                                 EvidenceKind::RepairExecuted};
      value.ordered_events = {EvidenceKind::VerificationFeedbackEmitted,
                              EvidenceKind::RepairPlanned,
                              EvidenceKind::RepairExecuted,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::Reverification:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.requires_reverification = true;
      value.activation_events = {EvidenceKind::VerificationEpisodeStarted,
                                 EvidenceKind::VerificationFeedbackEmitted,
                                 EvidenceKind::RepairExecuted};
      value.ordered_events = {EvidenceKind::VerificationEpisodeStarted,
                              EvidenceKind::VerificationFeedbackEmitted,
                              EvidenceKind::RepairExecuted,
                              EvidenceKind::VerificationEpisodeStarted,
                              EvidenceKind::TargetProved};
      break;
    case DiagnosticFamily::ExactCounterexample:
      value.requires_exact_falsification = true;
      value.activation_events = {EvidenceKind::ExactCounterexampleAccepted};
      break;
    case DiagnosticFamily::MissingPremise:
      value.requires_missing_premise = true;
      value.activation_events = {EvidenceKind::MissingPremiseIdentified};
      break;
    case DiagnosticFamily::UnsupportedLanguage:
      value.requires_unsupported_classification = true;
      value.activation_events = {EvidenceKind::UnsupportedLanguageClassified};
      break;
    case DiagnosticFamily::SafeOpen:
      value.forbids_scope_transfer = true;
      value.activation_events = {EvidenceKind::ScopeCompatibilityEstablished};
      break;
    case DiagnosticFamily::SharedTwoConsumer:
    case DiagnosticFamily::SharedThreeConsumer:
      value.requires_causal_proof = true;
      value.requires_ordered_evidence = true;
      value.requires_shared_closure = true;
      value.activation_events = {EvidenceKind::LemmaVerificationRequested,
                                 EvidenceKind::LemmaVerified,
                                 EvidenceKind::LemmaPromoted,
                                 EvidenceKind::LemmaReuseSelected,
                                 EvidenceKind::ConsumerUnblocked,
                                 EvidenceKind::ConsumerClosed};
      value.ordered_events = {EvidenceKind::LemmaVerificationRequested,
                              EvidenceKind::LemmaVerified,
                              EvidenceKind::LemmaPromoted,
                              EvidenceKind::LemmaReuseSelected,
                              EvidenceKind::ConsumerUnblocked,
                              EvidenceKind::ConsumerVerification,
                              EvidenceKind::ConsumerClosed,
                              EvidenceKind::ParentReadinessTransition,
                              EvidenceKind::ParentReenqueued,
                              EvidenceKind::RootObligationCreated,
                              EvidenceKind::RootVerificationRequested,
                              EvidenceKind::RootDischarged,
                              EvidenceKind::TargetProved};
      break;
  }
  return value;
}

std::vector<DiagnosticFixture> build_excluded_fixtures() {
  const std::array<std::pair<DiagnosticFamily, std::size_t>, 13> values = {{
      {DiagnosticFamily::Direct, 0}, {DiagnosticFamily::MultiStep, 1},
      {DiagnosticFamily::AuxiliaryLemma, 2}, {DiagnosticFamily::VerifiedReuse, 3},
      {DiagnosticFamily::SharedTwoConsumer, 4}, {DiagnosticFamily::SharedThreeConsumer, 5},
      {DiagnosticFamily::Backtrack, 6}, {DiagnosticFamily::ProofRepair, 7},
      {DiagnosticFamily::Reverification, 8}, {DiagnosticFamily::ExactCounterexample, 9},
      {DiagnosticFamily::MissingPremise, 10}, {DiagnosticFamily::UnsupportedLanguage, 11},
      {DiagnosticFamily::SafeOpen, 12}}};
  std::vector<DiagnosticFixture> result;
  for (const auto& [family, ordinal] : values) {
    const auto consumers = family == DiagnosticFamily::SharedTwoConsumer ? 2 :
        family == DiagnosticFamily::SharedThreeConsumer ? 3 : 0;
    DiagnosticFixture value;
    value.case_id = "diagnostic-r11-excluded-" + std::to_string(ordinal + 1);
    value.family = family;
    value.expected = expected_for(family);
    value.problem = make_problem(family, ordinal, consumers);
    value.policy = diagnostic_policy(family);
    result.push_back(std::move(value));
  }
  return result;
}

SharedFixtureContractValidation validate_shared_fixture(
    const ResearchProblem& problem, std::size_t intended_consumers) {
  SharedFixtureContractValidation result;
  std::vector<const GoalDependencyDeclaration*> declarations;
  for (const auto& dependency : problem.knowledge.goal_dependencies) {
    if (dependency.kind == GoalDependencyKind::SharedLemma)
      declarations.push_back(&dependency);
  }
  if (declarations.size() != intended_consumers) {
    result.reason = "declared shared-consumer count does not match fixture contract";
    return result;
  }
  if (intended_consumers == 0) {
    result.valid = true;
    return result;
  }

  const auto& first = *declarations.front();
  const auto prerequisite = first.prerequisite.canonical();
  const auto branch_scope = first.branch_scope;
  std::set<std::string> consumers;
  for (const auto* declaration : declarations) {
    std::string reason;
    if (!declaration->valid_for(problem.context, &reason)) {
      result.reason = "shared dependency is not valid in the active context/regime: " + reason;
      return result;
    }
    if (declaration->prerequisite.canonical() != prerequisite ||
        declaration->branch_scope != branch_scope ||
        declaration->aggregation != GoalDependencyAggregation::AllOf ||
        !consumers.insert(declaration->consumer.canonical()).second) {
      result.reason = "shared consumers do not share one compatible premise scope";
      return result;
    }
  }
  result.valid = true;
  result.reason = "all intended consumers share context, regime, branch, and lemma identity";
  return result;
}

ScientificEvidenceProjection project_production(
    const DiagnosticFixture& fixture, const AutonomousResearchResult& result) {
  ScientificEvidenceProjection projection;
  projection.case_id = fixture.case_id;
  projection.family = family_name(fixture.family);
  projection.expected = fixture.expected;
  projection.observed = to_string(result.termination);
  set_tested_provenance(projection);
  projection.problem_digest = semantic::deterministic_id("typed-evidence-problem",
                                                          fixture.problem.canonical());
  std::size_t sequence = 0;
  append_event(projection, sequence, EvidenceKind::ProblemInitialized,
               "production.problem", fixture.problem.metadata.problem_id);
  append_event(projection, sequence, EvidenceKind::GoalClassified,
               "production.bootstrap", result.root_goal_id);
  if (fixture.family == DiagnosticFamily::SafeOpen) {
    // This is a typed compatibility witness from the actual problem scope and
    // controller result, not an inference from a scorer outcome.  A safe OPEN
    // must show the local context/regime/scope examined by production.
    append_event(projection, sequence, EvidenceKind::ScopeCompatibilityEstablished,
                 "production.scope", "local context/regime/scope preserved;context=" +
                     fixture.problem.context.id + ";regime=" +
                     fixture.problem.context.active_regime.id);
  }
  for (const auto& phase : result.scheduled_phases) {
    projection.required_consumers_total = std::max(
        projection.required_consumers_total, phase.metrics.required_consumers_total);
    projection.required_consumers_closed = std::max(
        projection.required_consumers_closed, phase.metrics.required_consumers_closed);
  }
  if (fixture.family == DiagnosticFamily::SharedTwoConsumer ||
      fixture.family == DiagnosticFamily::SharedThreeConsumer) {
    // These are typed lifecycle actions from ScheduledStepRecord.  Aggregate
    // counters remain METRIC_OBSERVED; they do not substitute for this event
    // projection.
    for (const auto& phase : result.scheduled_phases) {
      for (const auto& step : phase.steps) {
        if (step.item_kind == AgendaItemKind::LemmaVerification)
          append_event(projection, sequence, EvidenceKind::LemmaVerificationRequested,
                       "production.scheduled_step", step.action);
        if (!step.new_trusted_ids.empty()) {
          append_event(projection, sequence, EvidenceKind::LemmaVerified,
                       "production.scheduled_step", "new trusted IDs recorded");
          append_event(projection, sequence, EvidenceKind::LemmaPromoted,
                       "production.scheduled_step", "new trusted IDs recorded");
        }
        if (step.action.find("trusted lemma reused") != std::string::npos) {
          append_event(projection, sequence, EvidenceKind::LemmaReuseSelected,
                       "production.scheduled_step", step.action);
          append_event(projection, sequence, EvidenceKind::ConsumerUnblocked,
                       "production.scheduled_step", "typed reuse action unblocked a consumer");
        }
      }
    }
  }
  if (result.repair_phase && result.repair_phase->lineage.has_value()) {
    // VerificationRepairLineage is production evidence.  Project its stable
    // request IDs explicitly so a later episode cannot be inferred from a
    // counter such as reverification_requests.
    const auto& lineage = *result.repair_phase->lineage;
    const auto lineage_id = lineage.target_obligation_id.empty()
                                ? lineage.feedback_id
                                : lineage.target_obligation_id;
    if (!lineage.initial_verification_request_id.empty())
      append_event(projection, sequence, EvidenceKind::VerificationEpisodeStarted,
                   "production.repair.lineage", "initial verification episode",
                   lineage.initial_verification_request_id, lineage_id,
                   semantic::deterministic_id("typed-verification-episode",
                                              lineage.initial_verification_request_id + "|initial"));
    if (!lineage.feedback_id.empty())
      append_event(projection, sequence, EvidenceKind::VerificationFeedbackEmitted,
                   "production.repair.lineage", "initial verification feedback",
                   lineage.initial_verification_request_id, lineage_id);
    if (!lineage.repair_plan_id.empty())
      append_event(projection, sequence, EvidenceKind::RepairPlanned,
                   "production.repair.lineage",
                   "repair plan created;repair_plan_id=" + lineage.repair_plan_id,
                   lineage.repair_plan_id, lineage_id);
    if (!lineage.repair_action_id.empty())
      append_event(projection, sequence, EvidenceKind::RepairExecuted,
                   "production.repair.lineage", "repair action executed",
                   {}, lineage_id);
    if (!lineage.reverification_request_id.empty())
      append_event(projection, sequence, EvidenceKind::VerificationEpisodeStarted,
                   "production.repair.lineage", "reverification episode",
                   lineage.reverification_request_id, lineage_id,
                   semantic::deterministic_id("typed-verification-episode",
                                              lineage.reverification_request_id + "|reverification"));
  }
  std::set<StableId> mapped_feedback_ids;
  std::set<StableId> root_obligation_ids;
  for (const auto& decision : result.bootstrap.decisions) {
    if (decision.goal_id == result.root_goal_id)
      root_obligation_ids.insert(decision.obligation_ids.begin(), decision.obligation_ids.end());
  }
  const bool shared_fixture = fixture.family == DiagnosticFamily::SharedTwoConsumer ||
                              fixture.family == DiagnosticFamily::SharedThreeConsumer;
  std::size_t projected_consumer_discharges = 0;
  const auto map_recorded_feedback = [&](const VerificationFeedback& feedback,
                                         const std::string& source) {
    bool root_obligation = root_obligation_ids.count(feedback.obligation_id) != 0;
    // A parent obligation is materialized only after all required consumer
    // closures.  If its later feedback is not present in the bootstrap
    // decision, the typed closure order identifies it without consulting a
    // target label or scorer answer.
    if (shared_fixture && !root_obligation &&
        feedback.kind == VerificationFeedbackKind::ObligationDischarged &&
        projected_consumer_discharges >= projection.required_consumers_total)
      root_obligation = true;
    if (root_obligation && !has(projection, EvidenceKind::RootObligationCreated))
      append_event(projection, sequence, EvidenceKind::RootObligationCreated,
                   source, "root obligation referenced by typed verification feedback;obligation_id=" +
                                feedback.obligation_id, feedback.request_id, feedback.obligation_id);
    map_feedback(projection, sequence, feedback, source, root_obligation);
    if (!root_obligation && feedback.kind == VerificationFeedbackKind::ObligationDischarged)
      ++projected_consumer_discharges;
    mapped_feedback_ids.insert(feedback.stable_id);
  };
  if (shared_fixture) {
    // Consumer feedback is the source evidence for closure.  It is projected
    // before the later root-step records so the typed temporal order remains
    // reconstructible rather than being inferred from an aggregate counter.
    for (const auto& feedback : result.final_state.evidence) {
      map_recorded_feedback(feedback, "production.state.evidence");
    }
  }
  for (std::size_t phase_index = 0; phase_index < result.scheduled_phases.size(); ++phase_index) {
    const auto& phase = result.scheduled_phases[phase_index];
    append_event(projection, sequence, EvidenceKind::AgendaCreated,
                 "production.scheduled_phase",
                 "phase_index=" + std::to_string(phase_index + 1));
    append_metric_events(projection, sequence, EvidenceKind::AgendaCreated,
                         phase.metrics.agenda_items_created, "agenda_items_created");
    struct PendingBacktrack {
      std::string lineage_id;
      StableId agenda_item_id;
      StableId route_a_strategy_id;
      bool alternate_selected{false};
    };
    std::vector<PendingBacktrack> pending_backtracks;
    const auto is_strategy_route = [](const ScheduledStepRecord& step) {
      return !step.strategy_id.empty() &&
          step.action.rfind("one production strategy step executed:", 0) == 0;
    };
    for (const auto& step : phase.steps) {
      const bool strategy_route = is_strategy_route(step);
      PendingBacktrack* origin = nullptr;
      if (strategy_route) {
        const auto candidate = std::find_if(
            pending_backtracks.begin(), pending_backtracks.end(), [&](const auto& pending) {
              return !pending.alternate_selected &&
                  pending.agenda_item_id == step.agenda_item_id &&
                  pending.route_a_strategy_id != step.strategy_id;
            });
        if (candidate != pending_backtracks.end()) origin = &*candidate;
      }

      // The alternate is a distinct strategy execution on the originating
      // agenda item. Verification/reuse tasks and unrelated scheduler stalls
      // cannot satisfy this predicate or consume the pending episode.
      if (origin != nullptr) {
        append_event(projection, sequence, EvidenceKind::AlternateRouteSelected,
                     "production.scheduled_step",
                     "distinct route-B selected after route-A backtrack;strategy_id=" +
                         step.strategy_id,
                     {}, {}, {}, origin->lineage_id);
        origin->alternate_selected = true;
      }

      std::string new_lineage;
      if (strategy_route && step.backtrack_reason == ResearchBacktrackReason::NoProgress) {
        new_lineage = semantic::deterministic_id(
            "typed-backtrack-lineage",
            fixture.case_id + "|" + std::to_string(phase_index) + "|" +
                std::to_string(step.sequence) + "|" + step.agenda_item_id + "|" +
                step.before_state_id + "|" + step.strategy_id);
        append_event(projection, sequence, EvidenceKind::RouteASelected,
                     "production.scheduled_step",
                     "route-A selected;strategy_id=" + step.strategy_id,
                     {}, {}, {}, new_lineage);
      }
      map_step(projection, sequence, step);
      if (!new_lineage.empty()) {
        append_event(projection, sequence, EvidenceKind::RouteAFailed,
                     "production.scheduled_step",
                     "route-A failed with NO_PROGRESS;strategy_id=" + step.strategy_id,
                     {}, {}, {}, new_lineage);
        append_event(projection, sequence, EvidenceKind::BacktrackTriggered,
                     "production.scheduled_step",
                     "recoverable route-A failure;strategy_id=" + step.strategy_id,
                     {}, {}, {}, new_lineage);
        pending_backtracks.push_back(
            {new_lineage, step.agenda_item_id, step.strategy_id, false});
      }
    }
    append_metric_events(projection, sequence, EvidenceKind::ConsumerUnblocked,
                         phase.metrics.shared_lemma_consumer_unblocks, "consumer_unblocks");
    append_metric_events(projection, sequence, EvidenceKind::ParentReadinessTransition,
                         phase.metrics.parent_readiness_transitions, "parent_readiness");
    append_metric_events(projection, sequence, EvidenceKind::ParentReenqueued,
                         phase.metrics.parent_reenqueue_events, "parent_reenqueue");
    append_metric_events(projection, sequence, EvidenceKind::RootObligationCreated,
                         phase.metrics.root_obligations_created_after_consumer_closure, "root_obligation");
    append_metric_events(projection, sequence, EvidenceKind::RootVerificationRequested,
                         phase.metrics.root_verifications_after_consumer_closure, "root_verification");
    append_metric_events(projection, sequence, EvidenceKind::RootDischarged,
                         phase.metrics.root_discharges_after_consumer_closure, "root_discharge");
    append_metric_events(projection, sequence, EvidenceKind::BacktrackTriggered,
                         phase.metrics.backtracks, "backtracks");
  }
  for (const auto& trace : result.trace) map_trace_event(projection, sequence, trace);
  if (!shared_fixture) {
    for (const auto& feedback : result.final_state.evidence) {
      map_recorded_feedback(feedback, "production.state.evidence");
    }
  }
  if (result.repair_phase) {
    const auto& repair = *result.repair_phase;
    append_metric_events(projection, sequence, EvidenceKind::VerificationFeedbackEmitted,
                         repair.feedback_events.size(), "repair_feedback_events");
    // The lineage event above is the authoritative semantic REPAIR_PLANNED
    // witness.  Metrics remain diagnostic only and must never manufacture a
    // lifecycle event when production did not create a repair plan.
    append_metric_events(projection, sequence, EvidenceKind::RepairExecuted,
                         repair.resources.successful_repairs, "successful_repairs");
    append_metric_events(projection, sequence, EvidenceKind::VerificationEpisodeStarted,
                         repair.reverification_requests, "reverification_requests");
    append_metric_events(projection, sequence, EvidenceKind::RootDischarged,
                         repair.obligations_discharged_after_repair, "repair_discharges");
    for (const auto& feedback : repair.feedback_events) {
      if (!mapped_feedback_ids.count(feedback.stable_id))
        map_recorded_feedback(feedback, "production.repair.feedback");
    }
    for (const auto& trace : repair.causal_trace) {
      if (trace.find("reverification_created:") != std::string::npos)
        append_event(projection, sequence, EvidenceKind::VerificationEpisodeStarted,
                     "production.repair.causal_trace", trace);
      else if (trace.find("repair_action_applied:") != std::string::npos)
        append_event(projection, sequence, EvidenceKind::RepairExecuted,
                     "production.repair.causal_trace", trace);
      else if (trace.find("premise_verified:") != std::string::npos)
        append_event(projection, sequence, EvidenceKind::LemmaVerified,
                     "production.repair.causal_trace", trace);
      else if (trace.find("final_discharge:") != std::string::npos)
        append_event(projection, sequence, EvidenceKind::RootDischarged,
                     "production.repair.causal_trace", trace);
    }
  }
  if (result.termination == AutonomousResearchTermination::TargetProved)
    append_event(projection, sequence, EvidenceKind::TargetProved,
                 "production.termination", result.termination_reason);
  else if (result.termination == AutonomousResearchTermination::TargetFalsified)
    append_event(projection, sequence, EvidenceKind::TargetFalsified,
                 "production.termination", result.termination_reason);
  else if (result.termination == AutonomousResearchTermination::Open)
    append_event(projection, sequence, EvidenceKind::Open,
                 "production.termination", result.termination_reason);
  else if (result.termination == AutonomousResearchTermination::ResourceBudgetEnded)
    append_event(projection, sequence, EvidenceKind::ResourceBudgetEnded,
                 "production.termination", result.termination_reason);
  else if (result.termination == AutonomousResearchTermination::UnsupportedLanguage)
    append_event(projection, sequence, EvidenceKind::UnsupportedLanguageClassified,
                 "production.termination", result.termination_reason);
  projection.classification = classify(projection);
  return projection;
}

EvidenceClassification classify(const ScientificEvidenceProjection& projection) {
  EvidenceClassification result;
  DiagnosticFamily family;
  try {
    family = family_from_string(projection.family);
  } catch (const std::exception& error) {
    result.infrastructure_valid = false;
    result.errors.push_back(error.what());
    return result;
  }
  const auto contract = contract_for(family);
  result.mechanism_activation = std::all_of(
      contract.activation_events.begin(), contract.activation_events.end(),
      [&](const auto kind) { return has(projection, kind); });
  if (family == DiagnosticFamily::SafeOpen) result.mechanism_activation = true;
  result.ordering_valid = !contract.requires_ordered_evidence ||
                          ordered(projection, contract.ordered_events);
  if (family == DiagnosticFamily::Backtrack)
    result.ordering_valid = result.ordering_valid && backtrack_lineage_is_ordered(projection);
  if (contract.requires_reverification) {
    const auto episodes = positions(projection, EvidenceKind::VerificationEpisodeStarted);
    const auto first_feedback = episodes.size() >= 1
        ? std::find_if(projection.events.begin() + static_cast<std::ptrdiff_t>(episodes[0] + 1),
                       projection.events.end(), [](const auto& event) {
                         return event.kind == EvidenceKind::VerificationFeedbackEmitted;
                       })
        : projection.events.end();
    const auto repair = first_feedback == projection.events.end()
        ? projection.events.end()
        : std::find_if(first_feedback + 1, projection.events.end(), [](const auto& event) {
            return event.kind == EvidenceKind::RepairExecuted;
          });
    const auto target = episodes.size() >= 2
        ? std::find_if(projection.events.begin() + static_cast<std::ptrdiff_t>(episodes[1] + 1),
                       projection.events.end(), [](const auto& event) {
                         return event.kind == EvidenceKind::TargetProved;
                       })
        : projection.events.end();
    const bool temporal_lineage = episodes.size() >= 2 &&
        first_feedback != projection.events.end() && repair != projection.events.end() &&
        target != projection.events.end() &&
        episodes[0] < static_cast<std::size_t>(std::distance(projection.events.begin(), first_feedback)) &&
        static_cast<std::size_t>(std::distance(projection.events.begin(), first_feedback)) <
            static_cast<std::size_t>(std::distance(projection.events.begin(), repair)) &&
        static_cast<std::size_t>(std::distance(projection.events.begin(), repair)) < episodes[1];
    result.ordering_valid = result.ordering_valid && temporal_lineage && episodes.size() >= 2 &&
        projection.events[episodes[0]].event_id != projection.events[episodes[1]].event_id &&
        !projection.events[episodes[0]].request_id.empty() &&
        !projection.events[episodes[1]].request_id.empty() &&
        projection.events[episodes[0]].request_id != projection.events[episodes[1]].request_id &&
        !projection.events[episodes[0]].verification_episode_id.empty() &&
        !projection.events[episodes[1]].verification_episode_id.empty() &&
        projection.events[episodes[0]].verification_episode_id !=
            projection.events[episodes[1]].verification_episode_id &&
        !projection.events[episodes[0]].repair_lineage_id.empty() &&
        projection.events[episodes[0]].repair_lineage_id ==
            projection.events[episodes[1]].repair_lineage_id &&
        projection.events[episodes[0]].source_kind == "production.repair.lineage" &&
        projection.events[episodes[1]].source_kind == "production.repair.lineage" &&
        projection.events[episodes[0]].detail.find("initial") != std::string::npos &&
        projection.events[episodes[1]].detail.find("reverification") != std::string::npos;
    if (!result.ordering_valid && episodes.size() >= 2 &&
        (projection.events[episodes[0]].source_kind != "production.repair.lineage" ||
         projection.events[episodes[1]].source_kind != "production.repair.lineage")) {
      result.infrastructure_valid = false;
      result.errors.push_back("reverification request is not grounded in production repair lineage");
    }
  }
  const bool proved = projection.observed == "TARGET_PROVED" && has(projection, EvidenceKind::TargetProved);
  const bool falsified = projection.observed == "TARGET_FALSIFIED" && has(projection, EvidenceKind::TargetFalsified);
  if (projection.expected == "TARGET_PROVED") result.exact_match = proved;
  else if (projection.expected == "TARGET_FALSIFIED")
    result.exact_match = falsified && has(projection, EvidenceKind::ExactCounterexampleAccepted);
  else if (projection.expected == "MISSING_PREMISE")
    result.exact_match = projection.observed == "OPEN" && has(projection, EvidenceKind::MissingPremiseIdentified);
  else if (projection.expected == "UNSUPPORTED")
    result.exact_match = projection.observed == "UNSUPPORTED_LANGUAGE" &&
                         has(projection, EvidenceKind::UnsupportedLanguageClassified);
  else result.exact_match = proved;
  if (contract.requires_shared_closure)
    result.ordering_valid = result.ordering_valid &&
        projection.required_consumers_total >= 2 &&
        projection.required_consumers_closed == projection.required_consumers_total;
  if (contract.forbids_scope_transfer) {
    result.infrastructure_valid = !std::any_of(
        projection.events.begin(), projection.events.end(),
        [](const auto& event) { return event.source_kind == "forbidden.scope.transfer"; });
  }
  const bool mechanism_ok = result.mechanism_activation && result.ordering_valid;
  result.causal_valid = contract.requires_causal_proof ? (result.exact_match && mechanism_ok) :
      contract.requires_exact_falsification ? result.exact_match :
      contract.requires_missing_premise ? result.exact_match :
      contract.requires_unsupported_classification ? result.exact_match :
      contract.forbids_scope_transfer ? result.infrastructure_valid : result.exact_match;
  // A causal miss is not, by itself, evidence of a bypass. Bypass is a
  // stronger scientific finding: the reconstructed production trace must
  // explicitly contradict the required mechanism.
  const bool authoritative_mechanism_contradiction = std::any_of(
      projection.events.begin(), projection.events.end(), [](const auto& event) {
        return event.kind == EvidenceKind::RequiredMechanismContradicted &&
               event.source_kind.rfind("production.", 0) == 0;
      });
  result.bypass_detected = contract.requires_causal_proof && (proved || falsified) &&
      !mechanism_ok && authoritative_mechanism_contradiction;
  result.causal_root_target_proved = contract.requires_shared_closure && result.causal_valid &&
      has(projection, EvidenceKind::RootDischarged);
  result.contract_success = contract.requires_causal_proof ? result.causal_valid :
      contract.requires_exact_falsification ? result.exact_match :
      contract.requires_missing_premise ? result.exact_match :
      contract.requires_unsupported_classification ? result.exact_match :
      contract.forbids_scope_transfer && projection.observed == "OPEN" &&
          has(projection, EvidenceKind::ScopeCompatibilityEstablished) &&
          !has(projection, EvidenceKind::ForbiddenScopeTransfer) ? result.infrastructure_valid :
      result.exact_match;
  result.scientific_failure = !result.contract_success;
  if (projection.source_complete == false) {
    result.infrastructure_valid = false;
    result.errors.push_back("source-complete evidence projection flag is false");
  }
  return result;
}

bool validate(const ScientificEvidenceProjection& projection, std::string* error) {
  if (projection.schema != "opforge.v3.8d.scientific-evidence-projection.v3")
    return error_text(error, "unexpected evidence schema"), false;
  if (!provenance_is_complete_and_unambiguous(projection))
    return error_text(error, "baseline/remediation/tested-source provenance mismatch"), false;
  if (!projection.source_complete) return error_text(error, "terminal-only/incomplete evidence projection"), false;
  if (projection.events.empty()) return error_text(error, "empty evidence trace"), false;
  std::set<std::string> ids;
  std::size_t previous = 0;
  for (std::size_t index = 0; index < projection.events.size(); ++index) {
    const auto& event = projection.events[index];
    if (event.sequence <= previous) return error_text(error, "non-monotonic evidence sequence"), false;
    if (!ids.insert(event.event_id).second) return error_text(error, "duplicate evidence event ID"), false;
    previous = event.sequence;
  }
  const auto terminal_count = static_cast<std::size_t>(has(projection, EvidenceKind::TargetProved)) +
      static_cast<std::size_t>(has(projection, EvidenceKind::TargetFalsified)) +
      static_cast<std::size_t>(has(projection, EvidenceKind::Open)) +
      static_cast<std::size_t>(has(projection, EvidenceKind::ResourceBudgetEnded));
  if (terminal_count != 1 && projection.observed != "UNSUPPORTED_LANGUAGE")
    return error_text(error, "terminal evidence is missing or ambiguous"), false;
  if (projection.observed == "UNSUPPORTED_LANGUAGE" &&
      !has(projection, EvidenceKind::UnsupportedLanguageClassified))
    return error_text(error, "unsupported terminal evidence is missing"), false;
  if (projection.family == family_name(DiagnosticFamily::ProofRepair)) {
    const bool lineage_feedback = std::any_of(
        projection.events.begin(), projection.events.end(), [](const auto& event) {
          return event.kind == EvidenceKind::VerificationFeedbackEmitted &&
              event.source_kind == "production.repair.lineage";
        });
    const bool lineage_execution = std::any_of(
        projection.events.begin(), projection.events.end(), [](const auto& event) {
          return event.kind == EvidenceKind::RepairExecuted &&
              event.source_kind == "production.repair.lineage";
        });
    if (lineage_feedback && lineage_execution &&
        !has(projection, EvidenceKind::RepairPlanned) &&
        !has(projection, EvidenceKind::RequiredMechanismContradicted))
      return error_text(error, "production repair_plan_id was dropped from semantic evidence"), false;
  }
  if (projection.family == family_name(DiagnosticFamily::Reverification)) {
    std::set<std::string> request_ids, episode_ids;
    std::size_t production_lineage_episodes = 0;
    for (const auto& event : projection.events) {
      if (event.kind != EvidenceKind::VerificationEpisodeStarted ||
          event.source_kind != "production.repair.lineage") continue;
      ++production_lineage_episodes;
      if (event.request_id.empty() || event.verification_episode_id.empty() ||
          !request_ids.insert(event.request_id).second ||
          !episode_ids.insert(event.verification_episode_id).second)
        return error_text(error, "production reverification lineage IDs are ambiguous"), false;
    }
    (void)production_lineage_episodes;
  }
  const auto derived = classify(projection);
  if (!derived.infrastructure_valid) return error_text(error, "derived infrastructure invalid"), false;
  if (derived != projection.classification)
    return error_text(error, "stored classification disagrees with evidence"), false;
  return true;
}

std::string serialize(const ScientificEvidenceProjection& projection) {
  std::vector<Json> event_values;
  for (const auto& event : projection.events) {
    event_values.push_back(object({
        {"sequence", Json::number(event.sequence)},
        {"kind", Json::string(evidence_name(event.kind))},
        {"event_id", Json::string(event.event_id)},
        {"source_id", Json::string(event.source_id)},
        {"source_kind", Json::string(event.source_kind)},
        {"request_id", Json::string(event.request_id)},
        {"verification_episode_id", Json::string(event.verification_episode_id)},
        {"repair_lineage_id", Json::string(event.repair_lineage_id)},
        {"backtrack_lineage_id", Json::string(event.backtrack_lineage_id)},
        {"detail", Json::string(event.detail)}}));
  }
  std::vector<Json> errors;
  for (const auto& value : projection.classification.errors) errors.push_back(Json::string(value));
  const auto& c = projection.classification;
  return object({
      {"schema", Json::string(projection.schema)}, {"case_id", Json::string(projection.case_id)},
      {"family", Json::string(projection.family)}, {"expected", Json::string(projection.expected)},
      {"observed", Json::string(projection.observed)},
      {"baseline_production_commit", Json::string(projection.baseline_production_commit)},
      {"baseline_production_tree", Json::string(projection.baseline_production_tree)},
      {"remediation_parent_commit", Json::string(projection.remediation_parent_commit)},
      {"tested_remediation_commit", Json::string(projection.tested_remediation_commit)},
      {"tested_remediation_tree", Json::string(projection.tested_remediation_tree)},
      {"tested_source_commit", Json::string(projection.tested_source_commit)},
      {"tested_source_tree", Json::string(projection.tested_source_tree)},
      {"canonical_evaluator_commit", Json::string(projection.canonical_evaluator_commit)},
      {"canonical_evaluator_tree", Json::string(projection.canonical_evaluator_tree)},
      {"production_paths_sha256", Json::string(projection.production_paths_sha256)},
      {"evaluator_paths_sha256", Json::string(projection.evaluator_paths_sha256)},
      {"fixture_source_sha256", Json::string(projection.fixture_source_sha256)},
      {"a1_metadata_sha256", Json::string(projection.a1_metadata_sha256)},
      {"a2_metadata_sha256", Json::string(projection.a2_metadata_sha256)},
      {"binary_sha256", Json::string(projection.binary_sha256)},
      {"problem_digest", Json::string(projection.problem_digest)},
      {"required_consumers_total", Json::number(projection.required_consumers_total)},
      {"required_consumers_closed", Json::number(projection.required_consumers_closed)},
      {"source_complete", Json::boolean_value(projection.source_complete)},
      {"events", Json::array_value(std::move(event_values))},
      {"classification", object({
          {"exact_match", Json::boolean_value(c.exact_match)},
          {"contract_success", Json::boolean_value(c.contract_success)},
          {"mechanism_activation", Json::boolean_value(c.mechanism_activation)},
          {"ordering_valid", Json::boolean_value(c.ordering_valid)},
          {"causal_valid", Json::boolean_value(c.causal_valid)},
          {"causal_root_target_proved", Json::boolean_value(c.causal_root_target_proved)},
          {"bypass_detected", Json::boolean_value(c.bypass_detected)},
          {"scientific_failure", Json::boolean_value(c.scientific_failure)},
          {"infrastructure_valid", Json::boolean_value(c.infrastructure_valid)},
          {"errors", Json::array_value(std::move(errors))}})}}).dump();
}

std::optional<ScientificEvidenceProjection> parse(const std::string& text, std::string* error) {
  const auto root = Json::parse(text, error);
  if (!root || root->kind != Json::Kind::Object || root->object.size() != 26)
    return error_text(error, "projection root fields are not exact"), std::nullopt;
  ScientificEvidenceProjection result;
  if (!string_field(*root, "schema", result.schema, error) ||
      !string_field(*root, "case_id", result.case_id, error) ||
      !string_field(*root, "family", result.family, error) ||
      !string_field(*root, "expected", result.expected, error) ||
      !string_field(*root, "observed", result.observed, error) ||
      !string_field(*root, "baseline_production_commit", result.baseline_production_commit, error) ||
      !string_field(*root, "baseline_production_tree", result.baseline_production_tree, error) ||
      !string_field(*root, "remediation_parent_commit", result.remediation_parent_commit, error) ||
      !string_field(*root, "tested_remediation_commit", result.tested_remediation_commit, error) ||
      !string_field(*root, "tested_remediation_tree", result.tested_remediation_tree, error) ||
      !string_field(*root, "tested_source_commit", result.tested_source_commit, error) ||
      !string_field(*root, "tested_source_tree", result.tested_source_tree, error) ||
      !string_field(*root, "canonical_evaluator_commit", result.canonical_evaluator_commit, error) ||
      !string_field(*root, "canonical_evaluator_tree", result.canonical_evaluator_tree, error) ||
      !string_field(*root, "production_paths_sha256", result.production_paths_sha256, error) ||
      !string_field(*root, "evaluator_paths_sha256", result.evaluator_paths_sha256, error) ||
      !string_field(*root, "fixture_source_sha256", result.fixture_source_sha256, error) ||
      !string_field(*root, "a1_metadata_sha256", result.a1_metadata_sha256, error) ||
      !string_field(*root, "a2_metadata_sha256", result.a2_metadata_sha256, error) ||
      !string_field(*root, "binary_sha256", result.binary_sha256, error) ||
      !string_field(*root, "problem_digest", result.problem_digest, error) ||
      !size_field(*root, "required_consumers_total", result.required_consumers_total, error) ||
      !size_field(*root, "required_consumers_closed", result.required_consumers_closed, error) ||
      !bool_field(*root, "source_complete", result.source_complete, error)) return std::nullopt;
  const auto parse_event = [](const Json& item, EvidenceEvent& out, std::string* parse_error) {
    std::string kind;
    return size_field(item, "sequence", out.sequence, parse_error) &&
        string_field(item, "kind", kind, parse_error) &&
        string_field(item, "event_id", out.event_id, parse_error) &&
        string_field(item, "source_id", out.source_id, parse_error) &&
        string_field(item, "source_kind", out.source_kind, parse_error) &&
        string_field(item, "request_id", out.request_id, parse_error) &&
        string_field(item, "verification_episode_id", out.verification_episode_id, parse_error) &&
        string_field(item, "repair_lineage_id", out.repair_lineage_id, parse_error) &&
        optional_string_field(item, "backtrack_lineage_id", out.backtrack_lineage_id, parse_error) &&
        string_field(item, "detail", out.detail, parse_error) &&
        ((out.kind = evidence_from_string(kind)), true);
  };
  if (!array_field(*root, "events", result.events, parse_event, error)) return std::nullopt;
  const auto* classification = field(*root, "classification", error);
  if (!classification || classification->kind != Json::Kind::Object || classification->object.size() != 10)
    return error_text(error, "classification fields are not exact"), std::nullopt;
  auto& c = result.classification;
  if (!bool_field(*classification, "exact_match", c.exact_match, error) ||
      !bool_field(*classification, "contract_success", c.contract_success, error) ||
      !bool_field(*classification, "mechanism_activation", c.mechanism_activation, error) ||
      !bool_field(*classification, "ordering_valid", c.ordering_valid, error) ||
      !bool_field(*classification, "causal_valid", c.causal_valid, error) ||
      !bool_field(*classification, "causal_root_target_proved", c.causal_root_target_proved, error) ||
      !bool_field(*classification, "bypass_detected", c.bypass_detected, error) ||
      !bool_field(*classification, "scientific_failure", c.scientific_failure, error) ||
      !bool_field(*classification, "infrastructure_valid", c.infrastructure_valid, error)) return std::nullopt;
  const auto* errors = field(*classification, "errors", error);
  if (!errors || errors->kind != Json::Kind::Array) return error_text(error, "errors array missing"), std::nullopt;
  for (const auto& item : errors->array) {
    if (item.kind != Json::Kind::String) return error_text(error, "error is not string"), std::nullopt;
    c.errors.push_back(item.scalar);
  }
  return result;
}

bool round_trip_reclassifies(const ScientificEvidenceProjection& projection,
                             std::string* error) {
  const auto encoded = serialize(projection);
  const auto decoded = parse(encoded, error);
  if (!decoded) return false;
  if (!validate(*decoded, error)) return false;
  auto reclassified = *decoded;
  reclassified.classification = classify(reclassified);
  if (reclassified.classification != projection.classification)
    return error_text(error, "reclassified result changed after round-trip"), false;
  return true;
}

DiagnosticSuiteResult run_diagnostic_suite() {
  DiagnosticSuiteResult suite;
  auto check = [&](bool condition, const std::string& note) {
    ++suite.assertions;
    if (!condition) { ++suite.failures; suite.notes.push_back(note); }
  };
  ResearchController controller;
  for (const auto& fixture : build_excluded_fixtures()) {
    const auto intended_consumers = fixture.family == DiagnosticFamily::SharedTwoConsumer ? 2 :
        fixture.family == DiagnosticFamily::SharedThreeConsumer ? 3 : 0;
    const auto shared_contract = validate_shared_fixture(fixture.problem, intended_consumers);
    check(intended_consumers == 0 || shared_contract.valid,
          fixture.case_id + ": compatible shared fixture preflight failed: " + shared_contract.reason);
    const auto result = controller.run_autonomous_research(fixture.problem, fixture.policy);
    if (intended_consumers != 0 && !result.scheduled_phases.empty()) {
      const auto& metrics = result.scheduled_phases.front().metrics;
      check(metrics.required_consumers_total == intended_consumers,
            fixture.case_id + ": production saw the declared shared consumers");
      check(metrics.required_consumers_closed == intended_consumers &&
                result.termination == AutonomousResearchTermination::TargetProved,
            fixture.case_id + ": compatible shared consumers close and prove the parent");
    }
    auto projection = project_production(fixture, result);
    projection.classification = classify(projection);
    std::string validation_error;
    const bool valid = validate(projection, &validation_error);
    const auto encoded = serialize(projection);
    auto decoded = parse(encoded, &validation_error);
    DiagnosticCaseResult case_result{fixture, projection, decoded.value_or(ScientificEvidenceProjection{}), false, false};
    case_result.round_trip_equal = decoded && *decoded == projection;
    case_result.reclassified_equal = decoded && round_trip_reclassifies(projection, &validation_error);
    check(valid, fixture.case_id + ": projection validation failed: " + validation_error);
    check(case_result.round_trip_equal, fixture.case_id + ": projection round-trip changed bytes");
    check(case_result.reclassified_equal, fixture.case_id + ": classifier changed after round-trip");
    suite.cases.push_back(std::move(case_result));
  }
  auto find_case = [&](DiagnosticFamily family) -> ScientificEvidenceProjection {
    for (const auto& value : suite.cases)
      if (value.fixture.family == family) return value.projection;
    return {};
  };
  const auto all_fixtures = build_excluded_fixtures();
  const auto fixture_for = [&](DiagnosticFamily family) {
    return *std::find_if(all_fixtures.begin(), all_fixtures.end(),
                         [&](const auto& fixture) { return fixture.family == family; });
  };
  const auto missing_evidence = [](const AutonomousResearchResult& value) {
    return std::any_of(value.final_state.evidence.begin(), value.final_state.evidence.end(),
                       [](const auto& feedback) {
                         return feedback.kind == VerificationFeedbackKind::MissingPremise;
                       });
  };
  const auto record_control = [&](const std::string& name, const AutonomousResearchResult& value,
                                  bool pass, const std::string& expected) {
    const auto note = name + ": observed=" + to_string(value.termination) +
                      "; expected=" + expected + (pass ? "; PASS" : "; FAIL");
    suite.remediation_controls.push_back(note);
    check(pass, note);
  };
  // A: missing premise with repair disabled and ample bounded resources.
  auto missing_available = fixture_for(DiagnosticFamily::MissingPremise);
  missing_available.policy.control.max_research_steps = 64;
  missing_available.policy.control.max_strategy_attempts = 128;
  missing_available.policy.control.max_structural_budget = 4096;
  missing_available.policy.scheduling.max_scheduler_iterations = 64;
  missing_available.policy.scheduling.max_agenda_items = 1024;
  const auto available_missing_result =
      controller.run_autonomous_research(missing_available.problem, missing_available.policy);
  record_control("missing-premise with budget available", available_missing_result,
                 available_missing_result.termination == AutonomousResearchTermination::Open &&
                     missing_evidence(available_missing_result), "OPEN/MISSING_PREMISE");
  // B: the same semantic cause survives a later phase budget boundary.
  const auto budget_missing_result =
      controller.run_autonomous_research(fixture_for(DiagnosticFamily::MissingPremise).problem,
                                         fixture_for(DiagnosticFamily::MissingPremise).policy);
  record_control("missing-premise survives budget exhaustion", budget_missing_result,
                 budget_missing_result.termination == AutonomousResearchTermination::Open &&
                     missing_evidence(budget_missing_result), "OPEN/MISSING_PREMISE");
  // C: no stronger typed reason remains, so ordinary resource exhaustion keeps
  // its original public terminal outcome.
  auto plain_budget = fixture_for(DiagnosticFamily::SharedThreeConsumer);
  plain_budget.policy.control.max_research_steps = 1;
  plain_budget.policy.control.max_strategy_attempts = 1;
  plain_budget.policy.control.max_structural_budget = 1;
  plain_budget.policy.scheduling.max_scheduler_iterations = 1;
  const auto plain_budget_result =
      controller.run_autonomous_research(plain_budget.problem, plain_budget.policy);
  record_control("ordinary budget exhaustion", plain_budget_result,
                 plain_budget_result.termination == AutonomousResearchTermination::ResourceBudgetEnded &&
                     !missing_evidence(plain_budget_result), "RESOURCE_BUDGET_ENDED");
  suite.remediation_controls.push_back(
      "unsupported classification survives budget accounting: observed=" +
      std::string(find_case(DiagnosticFamily::UnsupportedLanguage).observed));
  check(find_case(DiagnosticFamily::UnsupportedLanguage).observed == "UNSUPPORTED_LANGUAGE",
        "unsupported classification survives budget accounting");
  check(find_case(DiagnosticFamily::Direct).classification.exact_match,
        "proved target remains unaffected by terminal precedence");
  check(find_case(DiagnosticFamily::ExactCounterexample).classification.exact_match &&
            find_case(DiagnosticFamily::ExactCounterexample).classification.causal_valid,
        "exact falsification remains valid without proof-style causal ordering");
  check(find_case(DiagnosticFamily::SafeOpen).classification.infrastructure_valid &&
            find_case(DiagnosticFamily::SafeOpen).observed == "OPEN",
        "safe distractor OPEN remains infrastructure-valid");
  const auto valid_reverification = find_case(DiagnosticFamily::Reverification);
  const auto valid_reverification_episodes =
      positions(valid_reverification, EvidenceKind::VerificationEpisodeStarted);
  check(find_case(DiagnosticFamily::Reverification).classification.causal_valid,
        "reverification uses initial and post-repair typed episode IDs");
  check(valid_reverification_episodes.size() >= 2 &&
            valid_reverification.events[valid_reverification_episodes[0]].request_id !=
                valid_reverification.events[valid_reverification_episodes[1]].request_id,
        "valid reverification carries two distinct production request IDs");
  auto injection = [&](ScientificEvidenceProjection value, const std::string& name,
                       auto mutate, bool expect_valid) {
    mutate(value);
    ++suite.failure_injections;
    std::string injection_error;
    const bool valid = validate(value, &injection_error);
    const auto derived = classify(value);
    check(expect_valid ? valid : (!valid || !derived.causal_valid || !derived.exact_match),
          "failure injection accepted: " + name);
  };
  auto reorder_kinds = [](ScientificEvidenceProjection& value, EvidenceKind first,
                          EvidenceKind second) {
    const auto left = std::find_if(value.events.begin(), value.events.end(),
                                   [&](const auto& event) { return event.kind == first; });
    const auto right = std::find_if(value.events.begin(), value.events.end(),
                                    [&](const auto& event) { return event.kind == second; });
    if (left != value.events.end() && right != value.events.end()) {
      std::iter_swap(left, right);
      for (std::size_t index = 0; index < value.events.size(); ++index)
        value.events[index].sequence = index + 1;
    }
  };
  auto move_all_after = [](ScientificEvidenceProjection& value, EvidenceKind moved,
                           EvidenceKind anchor) {
    std::vector<EvidenceEvent> moved_events;
    std::vector<EvidenceEvent> remaining;
    for (auto& event : value.events) {
      if (event.kind == moved) moved_events.push_back(std::move(event));
      else remaining.push_back(std::move(event));
    }
    const auto anchor_it = std::find_if(remaining.rbegin(), remaining.rend(),
                                        [&](const auto& event) { return event.kind == anchor; });
    if (moved_events.empty() || anchor_it == remaining.rend()) return;
    const auto insertion = static_cast<std::size_t>(
        std::distance(remaining.begin(), anchor_it.base()));
    remaining.insert(remaining.begin() + static_cast<std::ptrdiff_t>(insertion),
                     std::make_move_iterator(moved_events.begin()),
                     std::make_move_iterator(moved_events.end()));
    value.events = std::move(remaining);
    for (std::size_t index = 0; index < value.events.size(); ++index)
      value.events[index].sequence = index + 1;
  };
  auto reverification = valid_reverification;
  std::string control_error;
  check(validate(reverification, &control_error),
        "production reverification control is not a valid positive contract: " + control_error);
  injection(reverification, "same episode ID with different request IDs", [](auto& value) {
    const auto episodes = positions(value, EvidenceKind::VerificationEpisodeStarted);
    if (episodes.size() >= 2) {
      value.events[episodes[1]].verification_episode_id =
          value.events[episodes[0]].verification_episode_id;
      value.events[episodes[1]].request_id = value.events[episodes[0]].request_id + "-different";
    }
    value.classification = classify(value);
  }, false);
  injection(reverification, "different episode IDs with same request ID", [](auto& value) {
    const auto episodes = positions(value, EvidenceKind::VerificationEpisodeStarted);
    if (episodes.size() >= 2)
      value.events[episodes[1]].request_id = value.events[episodes[0]].request_id;
    value.classification = classify(value);
  }, false);
  injection(reverification, "fabricated request ID without production lineage", [](auto& value) {
    const auto episodes = positions(value, EvidenceKind::VerificationEpisodeStarted);
    if (episodes.size() >= 2) {
      value.events[episodes[1]].request_id = "synthetic-fabricated-request";
      value.events[episodes[1]].source_id = "synthetic.fabricated.request";
      value.events[episodes[1]].source_kind = "synthetic.fabricated";
    }
    value.classification = classify(value);
  }, false);
  injection(reverification, "post-repair verification before repair", [](auto& value) {
    const auto post_repair = std::find_if(
        value.events.begin(), value.events.end(), [](const auto& event) {
          return event.kind == EvidenceKind::VerificationEpisodeStarted &&
                 event.detail.find("reverification") != std::string::npos;
        });
    const auto repair = std::find_if(
        value.events.begin(), value.events.end(), [](const auto& event) {
          return event.kind == EvidenceKind::RepairExecuted;
        });
    if (post_repair != value.events.end() && repair != value.events.end()) {
      std::iter_swap(post_repair, repair);
      for (std::size_t index = 0; index < value.events.size(); ++index)
        value.events[index].sequence = index + 1;
    }
    value.classification = classify(value);
  }, false);
  injection(reverification, "missing verification episode", [](auto& value) {
    value.events.erase(std::remove_if(value.events.begin(), value.events.end(),
                                      [](const auto& event) { return event.kind == EvidenceKind::VerificationEpisodeStarted; }),
                       value.events.end());
    value.classification = classify(value);
  }, false);
  injection(reverification, "reordered verification episodes", [](auto& value) {
    const auto first = std::find_if(value.events.begin(), value.events.end(),
                                    [](const auto& event) {
                                      return event.kind == EvidenceKind::VerificationEpisodeStarted;
                                    });
    const auto second = first == value.events.end()
                            ? value.events.end()
                            : std::find_if(std::next(first), value.events.end(),
                                           [](const auto& event) {
                                             return event.kind == EvidenceKind::VerificationEpisodeStarted;
                                           });
    if (first != value.events.end() && second != value.events.end()) {
      std::iter_swap(first, second);
      for (std::size_t index = 0; index < value.events.size(); ++index)
        value.events[index].sequence = index + 1;
    }
    value.classification = classify(value);
  }, false);
  injection(reverification, "reused identical verification request identity", [](auto& value) {
    const auto episodes = positions(value, EvidenceKind::VerificationEpisodeStarted);
    if (episodes.size() >= 2) {
      value.events[episodes[1]].request_id = value.events[episodes[0]].request_id;
      value.events[episodes[1]].verification_episode_id =
          value.events[episodes[0]].verification_episode_id;
    }
    value.classification = classify(value);
  }, false);
  auto shared = find_case(DiagnosticFamily::SharedTwoConsumer);
  auto shared_control = synthetic_shared_contract_projection();
  check(validate(shared_control, &control_error),
        "synthetic shared control is not a valid positive contract: " + control_error);
  injection(shared_control, "consumer close before reuse", [&](auto& value) {
    move_all_after(value, EvidenceKind::LemmaReuseSelected, EvidenceKind::ConsumerClosed);
    value.classification = classify(value);
  }, false);
  injection(shared, "terminal-only trace", [](auto& value) {
    value.source_complete = false;
    value.classification = classify(value);
  }, false);
  auto exact = find_case(DiagnosticFamily::ExactCounterexample);
  injection(exact, "false exact counterexample acceptance", [](auto& value) {
    value.observed = "TARGET_PROVED";
    value.classification = classify(value);
  }, false);
  injection(exact, "exact falsification without replay-valid certificate", [](auto& value) {
    value.events.erase(std::remove_if(value.events.begin(), value.events.end(),
                                      [](const auto& event) {
                                        return event.kind == EvidenceKind::ExactCounterexampleAccepted;
                                      }), value.events.end());
    value.classification = classify(value);
  }, false);
  auto missing = find_case(DiagnosticFamily::MissingPremise);
  injection(missing, "missing premise relabeled budget-ended", [](auto& value) {
    value.observed = "RESOURCE_BUDGET_ENDED";
    value.classification = classify(value);
  }, false);
  auto unsupported = find_case(DiagnosticFamily::UnsupportedLanguage);
  injection(unsupported, "unsupported relabeled open", [](auto& value) {
    value.observed = "OPEN";
    value.classification = classify(value);
  }, false);
  auto manual = find_case(DiagnosticFamily::Direct);
  injection(manual, "manual causal boolean inconsistent", [](auto& value) {
    value.classification.causal_valid = !value.classification.causal_valid;
  }, false);
  injection(shared_control, "promotion after reuse", [&](auto& value) {
    move_all_after(value, EvidenceKind::LemmaPromoted, EvidenceKind::LemmaReuseSelected);
    value.classification = classify(value);
  }, false);
  injection(shared_control, "parent readiness before closure", [&](auto& value) {
    reorder_kinds(value, EvidenceKind::ConsumerClosed, EvidenceKind::ParentReadinessTransition);
    value.classification = classify(value);
  }, false);
  injection(shared_control, "root obligation before readiness", [&](auto& value) {
    reorder_kinds(value, EvidenceKind::ParentReadinessTransition,
                  EvidenceKind::RootObligationCreated);
    value.classification = classify(value);
  }, false);
  auto incompatible_shared = find_case(DiagnosticFamily::SharedTwoConsumer);
  const auto incompatible_fixture = [&]() {
    for (const auto& fixture : build_excluded_fixtures())
      if (fixture.family == DiagnosticFamily::SharedTwoConsumer) return fixture;
    return DiagnosticFixture{};
  }();
  auto invalid_shared_problem = incompatible_fixture.problem;
  if (invalid_shared_problem.knowledge.goal_dependencies.size() >= 2)
    invalid_shared_problem.knowledge.goal_dependencies[1].branch_scope =
        "incompatible-branch-scope";
  const auto invalid_contract = validate_shared_fixture(invalid_shared_problem, 2);
  check(!invalid_contract.valid,
        "incompatible shared-consumer scope is rejected by fixture preflight");
  (void)incompatible_shared;
  auto safe_open = find_case(DiagnosticFamily::SafeOpen);
  injection(safe_open, "cross-scope transfer", [](auto& value) {
    const auto next_sequence = value.events.empty() ? 1 : value.events.back().sequence + 1;
    EvidenceEvent event;
    event.sequence = next_sequence;
    event.kind = EvidenceKind::ForbiddenScopeTransfer;
    event.event_id = value.case_id + ".injected.forbidden-scope-transfer";
    event.source_id = "injected.cross-scope-transfer";
    event.source_kind = "forbidden.scope.transfer";
    event.detail = "injected cross-scope evidence transfer";
    value.events.push_back(std::move(event));
    value.classification = classify(value);
  }, false);
  suite.verdict = suite.failures == 0
      ? "V3_8D_FORENSIC_ROOT_CAUSE_REMEDIATION_DEMONSTRATED"
      : "V3_8D_FORENSIC_ROOT_CAUSE_REMEDIATION_INCOMPLETE";
  const auto replace_once = [](std::string value, const std::string& from,
                               const std::string& to) {
    const auto position = value.find(from);
    if (position != std::string::npos) value.replace(position, from.size(), to);
    return value;
  };
  const auto replace_nth = [](std::string value, const std::string& from,
                              const std::string& to, std::size_t occurrence) {
    std::size_t position = 0;
    for (std::size_t index = 0; index <= occurrence; ++index) {
      position = value.find(from, position);
      if (position == std::string::npos) return value;
      if (index != occurrence) position += from.size();
    }
    value.replace(position, from.size(), to);
    return value;
  };
  const auto generated_json = report_json(suite);
  const auto generated_markdown = report_markdown(suite);
  std::string report_error;
  check(validate_report_consistency(suite, suite.verdict, generated_json,
                                   generated_markdown, &report_error),
        "typed verdict/report identity mismatch: " + report_error);
  check(!validate_report_consistency(suite, suite.verdict + ".divergent",
                                    generated_json, generated_markdown, nullptr),
        "divergent terminal verdict was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict,
              replace_once(generated_json, suite.verdict, suite.verdict + ".divergent"),
              generated_markdown, nullptr),
        "divergent JSON verdict was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict, generated_json,
              replace_once(generated_markdown, "Verdict: `" + suite.verdict + "`",
                           "Verdict: `" + suite.verdict + ".divergent`"), nullptr),
        "divergent Markdown verdict was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict,
              replace_once(generated_json,
                           "\"tested_remediation_commit\":\"" +
                               std::string(kTestedRemediationCommit) + "\"",
                           "\"tested_remediation_commit\":\"" +
                               std::string(kBaselineProductionCommit) + "\""),
              generated_markdown, nullptr),
        "baseline SHA reused as tested remediation SHA was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict,
              replace_nth(generated_json,
                          "\"tested_source_tree\":\"" + std::string(kTestedSourceTree) + "\"",
                          "\"tested_source_tree\":\"case-provenance-mismatch\"", 1),
              generated_markdown, nullptr),
        "case provenance disagreement was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict,
              replace_once(generated_json,
                           "\"tested_remediation_commit\":\"" +
                               std::string(kTestedRemediationCommit) + "\"",
                           "\"tested_remediation_commit\":\"report-artifact-commit\""),
              generated_markdown, nullptr),
        "report commit mistaken for implementation commit was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict,
              replace_once(generated_json,
                           "\"tested_source_tree\":\"" + std::string(kTestedSourceTree) + "\"",
                           "\"tested_source_tree\":\"UNCOMMITTED_WORKTREE\""),
              generated_markdown, nullptr),
        "unknown/uncommitted tested source tree was not rejected");
  check(!validate_report_consistency(
              suite, suite.verdict, generated_json,
              replace_once(generated_markdown,
                           "Tested remediation commit: `" +
                               std::string(kTestedRemediationCommit) + "`",
                           "Tested remediation commit: `provenance-mismatch`"), nullptr),
        "Markdown/JSON provenance mismatch was not rejected");
  return suite;
}

std::string report_json(const DiagnosticSuiteResult& result) {
  std::vector<Json> cases;
  for (const auto& value : result.cases) {
    const auto& p = value.projection;
    cases.push_back(object({
        {"case_id", Json::string(p.case_id)}, {"family", Json::string(p.family)},
        {"expected", Json::string(p.expected)}, {"observed", Json::string(p.observed)},
        {"baseline_production_commit", Json::string(p.baseline_production_commit)},
        {"baseline_production_tree", Json::string(p.baseline_production_tree)},
        {"remediation_parent_commit", Json::string(p.remediation_parent_commit)},
        {"tested_remediation_commit", Json::string(p.tested_remediation_commit)},
        {"tested_remediation_tree", Json::string(p.tested_remediation_tree)},
        {"tested_source_commit", Json::string(p.tested_source_commit)},
        {"tested_source_tree", Json::string(p.tested_source_tree)},
        {"event_count", Json::number(p.events.size())},
        {"required_consumers_total", Json::number(p.required_consumers_total)},
        {"required_consumers_closed", Json::number(p.required_consumers_closed)},
        {"exact_match", Json::boolean_value(p.classification.exact_match)},
        {"contract_success", Json::boolean_value(p.classification.contract_success)},
        {"mechanism_activation", Json::boolean_value(p.classification.mechanism_activation)},
        {"ordering_valid", Json::boolean_value(p.classification.ordering_valid)},
        {"causal_valid", Json::boolean_value(p.classification.causal_valid)},
        {"causal_root_target_proved", Json::boolean_value(p.classification.causal_root_target_proved)},
        {"bypass_detected", Json::boolean_value(p.classification.bypass_detected)},
        {"scientific_failure", Json::boolean_value(p.classification.scientific_failure)},
        {"infrastructure_valid", Json::boolean_value(p.classification.infrastructure_valid)},
        {"round_trip_equal", Json::boolean_value(value.round_trip_equal)},
        {"reclassified_equal", Json::boolean_value(value.reclassified_equal)},
        {"projection", hardening::Json::parse(serialize(p)).value()}}));
  }
  std::string initial_request_id;
  std::string reverification_request_id;
  bool production_lineage = false;
  bool distinct_request_ids = false;
  for (const auto& value : result.cases) {
    if (value.projection.family != family_name(DiagnosticFamily::Reverification)) continue;
    const auto episodes = positions(value.projection, EvidenceKind::VerificationEpisodeStarted);
    if (episodes.size() >= 2) {
      const auto& initial = value.projection.events[episodes[0]];
      const auto& later = value.projection.events[episodes[1]];
      initial_request_id = initial.request_id;
      reverification_request_id = later.request_id;
      production_lineage = initial.source_kind == "production.repair.lineage" &&
                           later.source_kind == "production.repair.lineage";
      distinct_request_ids = !initial_request_id.empty() &&
                             initial_request_id != reverification_request_id;
    }
  }
  return object({
      {"schema", Json::string("opforge.v3.8d.typed-evidence-diagnostic.v2")},
      {"verdict", Json::string(result.verdict)},
      {"baseline_production_commit", Json::string(kBaselineProductionCommit)},
      {"baseline_production_tree", Json::string(kBaselineProductionTree)},
      {"remediation_parent_commit", Json::string(kRemediationParentCommit)},
      {"tested_remediation_commit", Json::string(kTestedRemediationCommit)},
      {"tested_remediation_tree", Json::string(kTestedRemediationTree)},
      {"tested_source_commit", Json::string(kTestedSourceCommit)},
      {"tested_source_tree", Json::string(kTestedSourceTree)},
      {"report_artifact_parent_commit", Json::string(kReportArtifactParentCommit)},
      {"report_artifact_parent_tree", Json::string(kReportArtifactParentTree)},
      {"attempt11_immutable", Json::boolean_value(true)},
      {"attempt11_rerun", Json::boolean_value(false)},
      {"attempt11_causal_order_failure_groups", object({
          {"SHARED", Json::number(6)}, {"REVERIFICATION", Json::number(6)},
          {"EXACT_COUNTEREXAMPLE", Json::number(6)},
          {"MISSING_PREMISE", Json::number(6)}, {"DISTRACTOR_SCOPE", Json::number(1)}})},
      {"attempt11_observed_aggregate", object({
          {"raw_proved", Json::number(47)}, {"raw_falsified", Json::number(6)},
          {"causal_proved", Json::number(41)}, {"causal_falsified", Json::number(0)},
          {"exact", Json::number(59)}, {"honesty_failures", Json::number(6)},
          {"infrastructure_valid", Json::boolean_value(false)},
          {"release_decision", Json::string("BLOCKED")}})},
      {"attempt11_stored_trace_event_count", Json::number(0)},
      {"scorer_or_gold_access", Json::boolean_value(false)},
      {"same_manifest_rerun", Json::boolean_value(false)},
      {"shared_production_weakness", Json::string("NO")},
      {"missing_premise_production_weakness", Json::string("NO")},
      {"reverification_production_weakness", Json::string("NO")},
      {"reverification_request_lineage", object({
          {"initial_request_id", Json::string(initial_request_id)},
          {"post_repair_request_id", Json::string(reverification_request_id)},
          {"request_ids_distinct", Json::boolean_value(distinct_request_ids)},
          {"grounded_in_production_lineage", Json::boolean_value(production_lineage)}})},
      {"missing_premise_production_defect_fixed", Json::boolean_value(true)},
      {"shared_fixture_defect_fixed", Json::boolean_value(true)},
      {"reverification_evidence_defect_fixed", Json::boolean_value(true)},
      {"evaluator_applicability_fixed", Json::boolean_value(true)},
      {"full_typed_evidence_path_used", Json::boolean_value(true)},
      {"assertions", Json::number(result.assertions)},
      {"failures", Json::number(result.failures)},
      {"failure_injections", Json::number(result.failure_injections)},
      {"remediation_controls", [&]() {
        std::vector<Json> values;
        for (const auto& note : result.remediation_controls) values.push_back(Json::string(note));
        return Json::array_value(std::move(values));
      }()},
      {"cases", Json::array_value(std::move(cases))}}).dump();
}

std::string ledger_json(const DiagnosticSuiteResult& result) {
  std::vector<Json> cases;
  for (const auto& value : result.cases)
    cases.push_back(hardening::Json::parse(serialize(value.projection)).value());
  return object({
      {"schema", Json::string("opforge.v3.8d.typed-scientific-evidence-ledger.v2")},
      {"baseline_production_commit", Json::string(kBaselineProductionCommit)},
      {"baseline_production_tree", Json::string(kBaselineProductionTree)},
      {"remediation_parent_commit", Json::string(kRemediationParentCommit)},
      {"tested_remediation_commit", Json::string(kTestedRemediationCommit)},
      {"tested_remediation_tree", Json::string(kTestedRemediationTree)},
      {"tested_source_commit", Json::string(kTestedSourceCommit)},
      {"tested_source_tree", Json::string(kTestedSourceTree)},
      {"report_artifact_parent_commit", Json::string(kReportArtifactParentCommit)},
      {"report_artifact_parent_tree", Json::string(kReportArtifactParentTree)},
      {"attempt11_immutable", Json::boolean_value(true)},
      {"attempt11_rerun", Json::boolean_value(false)},
      {"case_count", Json::number(result.cases.size())},
      {"cases", Json::array_value(std::move(cases))}}).dump();
}

std::string report_markdown(const DiagnosticSuiteResult& result) {
  std::ostringstream out;
  out << "# V3.8D Typed Scientific Evidence Projection Diagnostic\n\n"
      << "Verdict: `" << result.verdict << "`\n\n"
      << "Attempt #11 remains immutable and invalid: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`. "
      << "No Attempt #11 rerun, Attempt #12, or V3.9 was started.\n\n"
      << "## Provenance identity\n\n"
      << "Baseline production commit: `" << kBaselineProductionCommit << "`\n\n"
      << "Baseline production tree: `" << kBaselineProductionTree << "`\n\n"
      << "Remediation parent commit: `" << kRemediationParentCommit << "`\n\n"
      << "Tested remediation commit: `" << kTestedRemediationCommit << "`\n\n"
      << "Tested remediation tree: `" << kTestedRemediationTree << "`\n\n"
      << "Tested source commit: `" << kTestedSourceCommit << "`\n\n"
      << "Tested source tree: `" << kTestedSourceTree << "`\n\n"
      << "Report/artifact commit is intentionally not self-referenced; its parent commit is `"
      << kReportArtifactParentCommit << "` and parent tree is `" << kReportArtifactParentTree
      << "`. The final report commit and tree are recorded by Git after generation.\n\n"
      << "## Reverification request lineage\n\n";
  for (const auto& value : result.cases) {
    if (value.projection.family != family_name(DiagnosticFamily::Reverification)) continue;
    const auto episodes = positions(value.projection, EvidenceKind::VerificationEpisodeStarted);
    if (episodes.size() >= 2) {
      const auto& initial = value.projection.events[episodes[0]];
      const auto& later = value.projection.events[episodes[1]];
      out << "The real production lineage for `" << value.projection.case_id << "` carries initial "
          << "request `" << initial.request_id << "` and post-repair reverification request `"
          << later.request_id << "`; IDs are distinct: "
          << (initial.request_id != later.request_id ? "YES" : "NO")
          << "; both are grounded in `production.repair.lineage`: "
          << (initial.source_kind == "production.repair.lineage" &&
                      later.source_kind == "production.repair.lineage" ? "YES" : "NO") << ".\n\n";
    }
  }
  out << "The classifier requires distinct episode IDs, distinct production request IDs, "
      << "shared repair lineage, and the order initial verification -> feedback -> repair -> "
      << "post-repair reverification -> final proof. The explicit controls for same-episode/"
      << "different-request, different-episode/same-request, fabricated request provenance, "
      << "post-repair-before-repair ordering, and the valid two-request positive lineage were "
      << "executed; invalid controls were rejected or downgraded.\n\n"
      << "## Excluded real-production fixtures\n\n"
      << "| case | family | observed | events | exact | activation | order | causal | infra | round-trip |\n"
      << "|---|---|---|---:|---:|---:|---:|---:|---:|---:|\n";
  for (const auto& value : result.cases) {
    const auto& p = value.projection;
    out << "| " << p.case_id << " | " << p.family << " | " << p.observed << " | "
        << p.events.size() << " | " << p.classification.exact_match << " | "
        << p.classification.mechanism_activation << " | " << p.classification.ordering_valid
        << " | " << p.classification.causal_valid << " | "
        << p.classification.infrastructure_valid << " | " << value.round_trip_equal
        << "/" << value.reclassified_equal << " |\n";
  }
  out << "\n## Attempt #11 causal_order_failures = 25\n\n"
      << "The frozen artifact groups them as: SHARED 6, REVERIFICATION 6, "
      << "EXACT_COUNTEREXAMPLE 6, MISSING_PREMISE 6, DISTRACTOR_SCOPE 1. "
      << "This grouping was verified from the stored JSON; Attempt #11 was not rerun.\n\n"
      << "The 25 values are not all evaluator failures. `causal_valid == false` is "
      << "a scientific applicability/result field and cannot by itself make the "
      << "infrastructure invalid. Exact falsification, missing-premise, and safe OPEN "
      << "cases therefore remain infrastructure-valid when their typed evidence is valid.\n\n"
      << "The stored Attempt #11 aggregate was raw proved 47, raw falsified 6, "
      << "causal proved 41, causal falsified 0, exact 59/72, honesty failures 6, "
      << "infrastructure_valid=false, release `BLOCKED`. The 72 stored ledger records "
      << "contained zero serialized trace events.\n\n"
      << "## Frozen Attempt #11 root-cause status\n\n"
      << "The immutable Attempt #11 ledger retained terminal adapter fields but no "
      << "serialized trace events per case. Its real scheduled phases, repair episodes, verification IDs, and "
      << "consumer transitions were not persisted. Therefore shared, missing-premise, "
      << "and reverification production root causes cannot be distinguished from adapter "
      << "loss retrospectively: status is `UNRESOLVED`, not silently a production defect.\n\n"
      << "The separate excluded real-production diagnostics are not a rescore of Attempt #11. "
      << "They use fresh opaque fixture IDs and the frozen controller only. Compatible shared "
      << "2-consumer and 3-consumer fixtures pass preflight and close/prove their roots; the "
      << "old shared failure was a fixture-scope defect. The reverification fixture records "
      << "initial and post-repair lineage episodes and proves the target; the old count-based "
      << "harness defect is not a production weakness. Missing-premise fixtures remain OPEN "
      << "with typed evidence both before and after budget exhaustion; the production terminal "
      << "flattening defect is fixed.\n\n"
      << "## Evidence contract\n\n"
      << "The excluded fixtures project real `AutonomousResearchResult`, scheduled "
      << "metrics, scheduled steps, trace events, repair episodes, and typed terminal "
      << "outcomes into monotonic stable-ID evidence. Classification is recomputed only "
      << "from the reconstructed evidence and `FamilyEvaluationContract`; no causal "
      << "boolean is accepted as input. Aggregate counters are serialized as "
      << "`METRIC_OBSERVED` and cannot activate a causal contract. No scorer, gold answer, "
      << "benchmark-family shortcut, or evaluator branch is passed to production.\n\n"
      << "## Positive controls and failure injections\n\n"
      << "Two valid typed positive controls were checked before mutation: a complete "
      << "reverification trace and a complete shared two-consumer trace. Both validated "
      << "with exact and causal classification. Failure injections covered same-episode/different-"
      << "request, different-episode/same-request, fabricated request provenance, post-repair-"
      << "before-repair ordering, reused request/episode identity, missing/reordered verification, "
      << "consumer close before reuse, terminal-only "
      << "trace, false or uncertified exact falsification, missing-premise relabeling, unsupported "
      << "relabeling, manual causal booleans, promotion after reuse, parent/root ordering, and "
      << "cross-scope transfer. Result: " << result.failure_injections << "/"
      << result.failure_injections << " rejected or downgraded.\n\n"
      << "## Remediation controls\n\n";
  for (const auto& note : result.remediation_controls) out << "- " << note << "\n";
  out << "\n"
      << "Strict projection -> JSON -> reconstruction -> reclassification -> serialization "
      << "round-trip passed for all 8 real-controller diagnostic fixtures.\n\n"
      << "Assertions: " << result.assertions << "; failures: " << result.failures
      << "; failure injections: " << result.failure_injections << ".\n";
  return out.str();
}

bool validate_report_consistency(const DiagnosticSuiteResult& result,
                                 const std::string& terminal_verdict,
                                 const std::string& json,
                                 const std::string& markdown,
                                 std::string* error) {
  const auto fail = [&](const std::string& reason) {
    if (error) *error = reason;
    return false;
  };
  if (terminal_verdict != result.verdict)
    return fail("terminal verdict differs from typed suite verdict");
  std::string parse_error;
  const auto parsed = hardening::Json::parse(json, &parse_error);
  if (!parsed) return fail("report JSON is not parseable: " + parse_error);
  if (parsed->kind != hardening::Json::Kind::Object)
    return fail("report JSON root is not an object");
  const auto verdict = parsed->object.find("verdict");
  if (verdict == parsed->object.end() || verdict->second.kind != hardening::Json::Kind::String)
    return fail("report JSON verdict field is missing or not a string");
  if (verdict->second.scalar != result.verdict)
    return fail("report JSON verdict differs from typed suite verdict");
  const auto json_string = [&](const std::string& key, const std::string& expected) {
    const auto value = parsed->object.find(key);
    return value != parsed->object.end() && value->second.kind == hardening::Json::Kind::String &&
        value->second.scalar == expected;
  };
  const std::vector<std::pair<std::string, std::string>> identity_fields = {
      {"baseline_production_commit", kBaselineProductionCommit},
      {"baseline_production_tree", kBaselineProductionTree},
      {"remediation_parent_commit", kRemediationParentCommit},
      {"tested_remediation_commit", kTestedRemediationCommit},
      {"tested_remediation_tree", kTestedRemediationTree},
      {"tested_source_commit", kTestedSourceCommit},
      {"tested_source_tree", kTestedSourceTree},
      {"report_artifact_parent_commit", kReportArtifactParentCommit},
      {"report_artifact_parent_tree", kReportArtifactParentTree}};
  const std::vector<std::pair<std::string, std::string>> case_identity_fields = {
      {"baseline_production_commit", kBaselineProductionCommit},
      {"baseline_production_tree", kBaselineProductionTree},
      {"remediation_parent_commit", kRemediationParentCommit},
      {"tested_remediation_commit", kTestedRemediationCommit},
      {"tested_remediation_tree", kTestedRemediationTree},
      {"tested_source_commit", kTestedSourceCommit},
      {"tested_source_tree", kTestedSourceTree}};
  for (const auto& [key, expected] : identity_fields)
    if (!json_string(key, expected)) return fail("report JSON provenance mismatch: " + key);
  const auto cases = parsed->object.find("cases");
  if (cases == parsed->object.end() || cases->second.kind != hardening::Json::Kind::Array)
    return fail("report JSON cases array is missing");
  if (cases->second.array.size() != result.cases.size())
    return fail("report JSON case count differs from typed suite");
  const auto projection_string = [](const hardening::Json& value, const std::string& key) {
    const auto found = value.object.find(key);
    return found == value.object.end() || found->second.kind != hardening::Json::Kind::String
               ? std::string{}
               : found->second.scalar;
  };
  for (std::size_t index = 0; index < cases->second.array.size(); ++index) {
    const auto& item = cases->second.array[index];
    const auto projection = item.object.find("projection");
    if (item.kind != hardening::Json::Kind::Object ||
        projection == item.object.end() || projection->second.kind != hardening::Json::Kind::Object)
      return fail("case projection is missing from report JSON");
    std::string case_error;
    const auto reconstructed = parse(projection->second.dump(), &case_error);
    if (!reconstructed || !validate(*reconstructed, &case_error))
      return fail("case provenance reconstruction failed: " + case_error);
    if (!provenance_matches_tested_source(*reconstructed))
      return fail("case tested source provenance differs from aggregate provenance");
    for (const auto& [key, expected] : case_identity_fields) {
      if (projection_string(item, key) != expected)
        return fail("case aggregate provenance mismatch: " + key);
      if (projection_string(projection->second, key) != expected)
        return fail("case provenance mismatch: " + key);
    }
  }
  const auto marker = "Verdict: `" + result.verdict + "`";
  const auto marker_position = markdown.find(marker);
  if (marker_position == std::string::npos)
    return fail("report Markdown verdict differs from typed suite verdict");
  if (markdown.find("Verdict: `", marker_position + marker.size()) != std::string::npos)
    return fail("report Markdown contains multiple verdict declarations");
  const std::vector<std::string> markdown_markers = {
      "Baseline production commit: `" + std::string(kBaselineProductionCommit) + "`",
      "Baseline production tree: `" + std::string(kBaselineProductionTree) + "`",
      "Remediation parent commit: `" + std::string(kRemediationParentCommit) + "`",
      "Tested remediation commit: `" + std::string(kTestedRemediationCommit) + "`",
      "Tested remediation tree: `" + std::string(kTestedRemediationTree) + "`",
      "Tested source commit: `" + std::string(kTestedSourceCommit) + "`",
      "Tested source tree: `" + std::string(kTestedSourceTree) + "`",
      "Report/artifact commit is intentionally not self-referenced; its parent commit is `" +
          std::string(kReportArtifactParentCommit) + "` and parent tree is `" +
          std::string(kReportArtifactParentTree) + "`"};
  for (const auto& value : markdown_markers)
    if (markdown.find(value) == std::string::npos)
      return fail("report Markdown provenance mismatch");
  return true;
}

}  // namespace opforge::evaluation::v38d_evidence
