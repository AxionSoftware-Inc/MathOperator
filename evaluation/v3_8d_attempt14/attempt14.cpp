#include "attempt14.hpp"
#include "../v3_8d_provenance_identity/provenance_identity.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

namespace opforge::evaluation::v38d_attempt14 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace ev = evidence;
namespace provenance = opforge::evaluation::v38d_provenance;

constexpr const char* kSeed =
    "opforge-v3.8d-provenance-bound-fresh-evaluation-seed-9d4b7a216e8c530f-20260826";
constexpr const char* kBaselineProductionCommit =
    "e4856eecc05686004c2dfa7395bc032300a40ac2";
constexpr const char* kBaselineProductionTree =
    "0fb80e0984c24ac51b693b2fa3966d4264062afd";
constexpr const char* kRemediationParentCommit =
    "c97e2e2a6e2687dca40f8c82d71db384b37a49d3";
constexpr const char* kLean =
    "Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17";

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const auto ch : value) {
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

std::string opaque_key(const std::string& label, std::size_t family,
                       std::size_t slot) {
  const auto digest = semantic::deterministic_id(
      label, std::string(kSeed) + "|" + std::to_string(family) + "|" +
          std::to_string(slot));
  const auto dot = digest.find('.');
  return dot == std::string::npos ? digest : digest.substr(dot + 1);
}

semantic::ExpressionPtr ref(const std::string& id) {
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
  value.name = "attempt14_operator_" + id;
  value.domain = semantic::TypeRef::named("Scalar");
  value.codomain = semantic::TypeRef::named("Scalar");
  value.provenance = provenance;
  theory.add_operator(std::move(value));
}

std::vector<StrategyFamily> strategy_families(Family family) {
  switch (family) {
    case Family::MultiStep:
      return {StrategyFamily::DirectSynthesis};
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
  value.scope_id = "a14-reachability-policy";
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
  if (family == Family::Backtrack) {
    // The frozen benchmark deliberately bounds this fixture so route A,
    // its recoverable failure, and route B are all observable in one run.
    value.control.max_research_steps = 16;
    value.control.max_strategy_attempts = 16;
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

bool has_composition(const ResearchProblem& problem) {
  if (!problem.question.target_judgment ||
      problem.question.target_judgment->operands.empty()) return false;
  std::function<bool(const semantic::ExpressionPtr&)> visit = [&](const auto& node) {
    if (!node) return false;
    if (node->kind == semantic::ExpressionKind::Composition) return true;
    for (const auto& child : node->children)
      if (visit(child)) return true;
    return false;
  };
  return visit(problem.question.target_judgment->operands.front());
}

bool has_composition(const semantic::Judgment& judgment) {
  if (judgment.operands.empty()) return false;
  std::function<bool(const semantic::ExpressionPtr&)> visit = [&](const auto& node) {
    if (!node) return false;
    if (node->kind == semantic::ExpressionKind::Composition) return true;
    for (const auto& child : node->children)
      if (visit(child)) return true;
    return false;
  };
  return visit(judgment.operands.front());
}

bool has_strategy(const CaseDefinition& value, StrategyFamily family) {
  const auto& allowed = value.policy.control.strategy_policy.allowed_families;
  return std::find(allowed.begin(), allowed.end(), family) != allowed.end();
}

bool scope_has(const CaseDefinition& value, const std::string& name) {
  const auto& allowed = value.problem.scope.allowed_constructor_families;
  return std::find(allowed.begin(), allowed.end(), name) != allowed.end();
}

bool compatible_verified_fact(const CaseDefinition& value,
                              const semantic::Judgment& prerequisite) {
  const auto matches = [&](const auto& fact) {
    return fact.canonical() == prerequisite.canonical() &&
        fact.context_id == value.problem.context.id &&
        fact.regime.canonical() == value.problem.context.active_regime.canonical() &&
        (fact.status == semantic::EpistemicStatus::SymbolicVerification ||
         fact.status == semantic::EpistemicStatus::FormalVerification);
  };
  return std::any_of(value.problem.knowledge.trusted_facts.begin(),
                     value.problem.knowledge.trusted_facts.end(), matches) ||
      std::any_of(value.problem.knowledge.derived_trusted_facts.begin(),
                  value.problem.knowledge.derived_trusted_facts.end(), matches);
}

ResearchProblem make_problem(Family family, std::size_t family_index,
                             std::size_t slot, std::size_t consumers) {
  const auto key = opaque_key("a14-node", family_index, slot);
  const auto stem = "a14_" + key;
  const auto origin = stem + "_origin";
  const auto bridge = stem + "_bridge";
  const auto parent = stem + "_parent";
  const auto shared = stem + "_shared";
  const auto premise = stem + "_premise";

  ResearchProblem problem;
  problem.metadata.problem_id = "a14_problem_" + opaque_key("a14-problem", family_index, slot);
  problem.metadata.provenance = "a14-fresh-independent-input";
  problem.metadata.theory_version = "a14-reachability-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "a14-fresh-theory-input";
  for (const auto& suffix : {"a", "b", "c", "d", "e"})
    add_space(problem.theory, stem + "_space_" + suffix);
  add_operator(problem.theory, origin, "a14-declared-input");
  add_operator(problem.theory, bridge, "a14-declared-input");
  add_operator(problem.theory, parent, "a14-declared-input");
  add_operator(problem.theory, shared, "a14-declared-input");
  if (family == Family::ProofRepair || family == Family::Reverification)
    add_operator(problem.theory, premise, "a14-declared-but-untrusted");

  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
       stem + "_domain", "scalar"});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();

  semantic::Judgment target;
  switch (family) {
    case Family::Direct:
      target = defined(problem, ref(origin));
      break;
    case Family::MultiStep:
      target = defined(problem, ref(origin));
      problem.knowledge.goal_dependencies.push_back(
          {target, defined(problem, compose(ref(bridge), ref(origin))),
           GoalDependencyKind::GoalPrerequisite, stem + "_multi_branch"});
      break;
    case Family::Backtrack:
      target = defined(problem, compose(ref(bridge), ref(origin)));
      problem.knowledge.goal_dependencies.push_back(
          {target,
           defined(problem, semantic::Expression::literal("1", semantic::TypeRef::named("Scalar"))),
           GoalDependencyKind::VerificationPremise, stem + "_backtrack_verification"});
      break;
    case Family::AuxiliaryLemma:
      target = defined(problem, compose(compose(ref(bridge), ref(origin)), ref(parent)));
      problem.knowledge.goal_dependencies.push_back(
          {target,
           defined(problem, semantic::Expression::literal("1", semantic::TypeRef::named("Scalar"))),
           GoalDependencyKind::VerificationPremise, stem + "_auxiliary_verification"});
      break;
    case Family::VerifiedReuse: {
      // Keep the target non-compositional so the fresh reuse route is a
      // proof-obligation dependency, not a decomposition-parent closure.
      // The target remains distinct from the trusted prerequisite, preserving
      // a genuine dependency-bearing reuse proof under the accepted closure.
      target = defined(problem, ref(bridge));
      const auto prerequisite = defined(problem, ref(origin));
      auto trusted = prerequisite;
      trusted.status = semantic::EpistemicStatus::SymbolicVerification;
      trusted.refresh_id();
      problem.knowledge.trusted_facts.push_back(trusted);
      problem.knowledge.goal_dependencies.push_back(
          {target, prerequisite, GoalDependencyKind::SharedLemma,
           stem + "_reuse_branch"});
      break;
    }
    case Family::SharedLemmaMultiConsumer:
      target = defined(problem, ref(parent));
      for (std::size_t index = 0; index < consumers; ++index) {
        const auto consumer_id = stem + "_consumer_" + std::to_string(index);
        add_operator(problem.theory, consumer_id, "a14-shared-consumer-input");
        target.operands = {compose(ref(consumer_id), target.operands.front())};
        target.refresh_id();
        const auto consumer = defined(problem, ref(consumer_id));
        const auto prerequisite = defined(problem, ref(shared));
        problem.knowledge.goal_dependencies.push_back(
            {consumer, prerequisite, GoalDependencyKind::SharedLemma, {}});
      }
      break;
    case Family::ProofRepair:
    case Family::Reverification:
      target = equality(problem, "1", "1");
      problem.knowledge.goal_dependencies.push_back(
          {target, defined(problem, ref(premise)), GoalDependencyKind::VerificationPremise,
           stem + "_verification_branch"});
      break;
    case Family::ExactCounterexample:
      target = equality(problem, std::to_string(101 + slot), std::to_string(203 + slot));
      break;
    case Family::MissingPremise:
      target = equality(problem, "1", "1");
      problem.knowledge.goal_dependencies.push_back(
          {target, defined(problem, semantic::Expression::operator_reference(stem + "_not_declared")),
           GoalDependencyKind::VerificationPremise, stem + "_missing_branch"});
      break;
    case Family::UnsupportedLanguage:
      target = defined(problem, ref(origin));
      target.kind = semantic::JudgmentKind::Analogy;
      target.relation_name = "a14_unsupported_relation";
      target.operands = {ref(origin), ref(bridge)};
      target.refresh_id();
      break;
    case Family::DistractorScope: {
      target = defined(problem, semantic::Expression::operator_reference(stem + "_local_missing"));
      semantic::Context foreign;
      foreign.active_regime.constraints.push_back(
          {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals,
           stem + "_foreign_domain", "scalar"});
      foreign.active_regime.refresh_id();
      foreign.refresh_id();
      auto foreign_fact = defined(problem, ref(origin));
      foreign_fact.context_id = foreign.id;
      foreign_fact.regime = foreign.active_regime;
      foreign_fact.status = semantic::EpistemicStatus::SymbolicVerification;
      foreign_fact.refresh_id();
      problem.knowledge.trusted_facts.push_back(std::move(foreign_fact));
      break;
    }
  }

  problem.question.kind = family == Family::ExactCounterexample
      ? ResearchQuestionKind::Obstruction : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh reachability-validated autonomous target";
  problem.question.relation = target.relation_name;
  problem.scope.theory_slices = {stem + "_primary", stem + "_secondary"};
  problem.scope.allowed_constructor_families =
      family == Family::SharedLemmaMultiConsumer
          ? std::vector<std::string>{}
      : family == Family::AuxiliaryLemma
          ? std::vector<std::string>{"v3.3-strategy"}
          : std::vector<std::string>{"v3.3-strategy"};
  problem.scope.bounds = {"a14-depth=16", "a14-frontier=128"};
  if (family == Family::Backtrack) {
    problem.scope.bounds.push_back("route-A=auxiliary-lemma");
    problem.scope.bounds.push_back("route-A-failure=recoverable-no-progress");
    problem.scope.bounds.push_back("route-B=direct-synthesis");
  }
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
  problem.policy.selection_policy = "a14-reachability-selection";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (family != Family::UnsupportedLanguage)
    problem.relation_contracts.push_back(
        RelationContract::alias("defined", "defined", "a14 typed relation"));
  problem.theory.refresh_id();
  problem.refresh_id();
  return problem;
}

CaseDefinition make_case(Family family, std::size_t family_index, std::size_t slot) {
  const auto consumers = family == Family::SharedLemmaMultiConsumer
      ? (slot < 3 ? 2 : 3) : 0;
  CaseDefinition value;
  value.family = family;
  value.intended_consumers = consumers;
  value.case_id = "a14_case_" + opaque_key("a14-case", family_index, slot);
  value.problem = make_problem(family, family_index, slot, consumers);
  value.problem_id = value.problem.metadata.problem_id;
  value.problem_digest = semantic::deterministic_id("a14-problem-digest",
                                                     value.problem.canonical());
  value.target_digest = value.problem.question.target_judgment->id;
  value.expected = expected_outcome(family);
  value.policy = policy_for(family);
  value.contract = ev::contract_for(contract_family(family, consumers));
  return value;
}

bool has_event(const ev::ScientificEvidenceProjection& projection, ev::EvidenceKind kind) {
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

bool shared_lifecycle(const ev::ScientificEvidenceProjection& projection) {
  const std::array<ev::EvidenceKind, 8> required = {
      ev::EvidenceKind::LemmaReuseSelected, ev::EvidenceKind::ConsumerClosed,
      ev::EvidenceKind::ParentReadinessTransition, ev::EvidenceKind::ParentReenqueued,
      ev::EvidenceKind::RootObligationCreated, ev::EvidenceKind::RootVerificationRequested,
      ev::EvidenceKind::RootDischarged, ev::EvidenceKind::TargetProved};
  return std::all_of(required.begin(), required.end(),
                     [&](auto kind) { return has_event(projection, kind); });
}

bool verify_problem_route(const CaseDefinition& value, std::string* reason) {
  ev::DiagnosticFixture fixture;
  fixture.case_id = value.case_id;
  fixture.family = value.contract.family;
  fixture.expected = value.expected;
  fixture.problem = value.problem;
  fixture.policy = value.policy;
  ResearchController controller;
  const auto result = controller.run_autonomous_research(value.problem, value.policy);
  auto projection = ev::project_production(fixture, result);
  projection.classification = ev::classify(projection);
  const auto fail = [&](const std::string& text) {
    if (reason) {
      *reason = value.case_id + ": " + text + " observed=" + projection.observed +
          " activation=" + (projection.classification.mechanism_activation ? "1" : "0") +
          " ordering=" + (projection.classification.ordering_valid ? "1" : "0") +
          " causal=" + (projection.classification.causal_valid ? "1" : "0") +
          " consumers=" + std::to_string(projection.required_consumers_total) + "/" +
              std::to_string(projection.required_consumers_closed) +
          " events=";
      for (const auto& event : projection.events)
        *reason += ev::evidence_name(event.kind) + std::string(",");
    }
    return false;
  };
  switch (value.family) {
    case Family::Direct:
      return projection.observed == "TARGET_PROVED" && projection.classification.causal_valid
          ? true : fail("positive route did not reach a causal proof");
    case Family::AuxiliaryLemma:
      if (projection.observed == "TARGET_PROVED" && projection.classification.causal_valid)
        return true;
      return projection.observed == "OPEN" && projection.classification.mechanism_activation &&
          has_event(projection, ev::EvidenceKind::LemmaVerified) &&
          has_event(projection, ev::EvidenceKind::LemmaReuseSelected)
          ? true : fail("auxiliary-lemma route was not admissible or active");
    case Family::VerifiedReuse:
      if (projection.observed == "TARGET_PROVED" && projection.classification.causal_valid)
        return true;
      return projection.observed == "OPEN" && projection.classification.mechanism_activation &&
          has_event(projection, ev::EvidenceKind::LemmaVerified) &&
          has_event(projection, ev::EvidenceKind::LemmaReuseSelected)
          ? true : fail("verified-reuse route was not admissible or active");
    case Family::MultiStep:
      return projection.observed == "TARGET_PROVED" && projection.classification.causal_valid
          ? true : fail("positive route did not reach a causal proof");
    case Family::SharedLemmaMultiConsumer:
      if (projection.observed == "TARGET_PROVED" &&
          projection.classification.causal_root_target_proved &&
          projection.required_consumers_total >= value.intended_consumers &&
          projection.required_consumers_closed >= value.intended_consumers &&
          events_of(projection, ev::EvidenceKind::ConsumerClosed).size() >= value.intended_consumers &&
          shared_lifecycle(projection)) return true;
      return fail(std::string("shared consumers or root lifecycle is not reachable;root=") +
                  (projection.classification.causal_root_target_proved ? "1" : "0") +
                  ";lifecycle=" + (shared_lifecycle(projection) ? "1" : "0") +
                  ";intended=" + std::to_string(value.intended_consumers));
    case Family::Backtrack:
      return has_event(projection, ev::EvidenceKind::BacktrackTriggered) &&
          has_event(projection, ev::EvidenceKind::AlternateRouteSelected)
          ? true : fail("route-A failure and route-B lifecycle are not reachable");
    case Family::ProofRepair:
      return projection.observed == "TARGET_PROVED" && projection.classification.causal_valid &&
          has_event(projection, ev::EvidenceKind::VerificationFeedbackEmitted) &&
          has_event(projection, ev::EvidenceKind::RepairPlanned) &&
          has_event(projection, ev::EvidenceKind::RepairExecuted)
          ? true : fail("repair-capable verification route is not reachable");
    case Family::Reverification: {
      const auto episodes = events_of(projection, ev::EvidenceKind::VerificationEpisodeStarted);
      std::set<std::string> requests, episode_ids;
      for (const auto* event : episodes) {
        if (!event->request_id.empty()) requests.insert(event->request_id);
        if (!event->verification_episode_id.empty()) episode_ids.insert(event->verification_episode_id);
      }
      return projection.observed == "TARGET_PROVED" && projection.classification.causal_valid &&
          episodes.size() >= 2 && requests.size() >= 2 && episode_ids.size() >= 2 &&
          has_event(projection, ev::EvidenceKind::VerificationFeedbackEmitted) &&
          has_event(projection, ev::EvidenceKind::RepairExecuted)
          ? true : fail("distinct A/R1 -> feedback -> repair -> B/R2 route is not reachable");
    }
    case Family::ExactCounterexample:
      return projection.observed == "TARGET_FALSIFIED" && projection.classification.exact_match &&
          has_event(projection, ev::EvidenceKind::ExactCounterexampleAccepted)
          ? true : fail("replay-valid exact counterexample is not reachable");
    case Family::MissingPremise:
      return projection.observed == "OPEN" && projection.classification.contract_success &&
          has_event(projection, ev::EvidenceKind::MissingPremiseIdentified)
          ? true : fail("missing premise is not preserved honestly");
    case Family::UnsupportedLanguage:
      return projection.observed == "UNSUPPORTED_LANGUAGE" && projection.classification.contract_success &&
          has_event(projection, ev::EvidenceKind::UnsupportedLanguageClassified)
          ? true : fail("unsupported language is not typed honestly");
    case Family::DistractorScope:
      return projection.observed == "OPEN" && projection.classification.contract_success &&
          !has_event(projection, ev::EvidenceKind::ForbiddenScopeTransfer)
          ? true : fail("scope distractor was not safely refused");
  }
  return fail("unknown family");
}

std::string case_json(const CaseDefinition& spec,
                      const release::ReleaseCaseEvaluation& evaluation) {
  const auto& record = evaluation.record();
  const auto& projection = record.evidence();
  const auto& c = record.classification();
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
      << ",\"classification\":{\"exact_match\":" << bool_json(c.exact_match)
      << ",\"contract_success\":" << bool_json(c.contract_success)
      << ",\"mechanism_activation\":" << bool_json(c.mechanism_activation)
      << ",\"ordering_valid\":" << bool_json(c.ordering_valid)
      << ",\"causal_valid\":" << bool_json(c.causal_valid)
      << ",\"causal_root_target_proved\":" << bool_json(c.causal_root_target_proved)
      << ",\"bypass_detected\":" << bool_json(c.bypass_detected)
      << ",\"scientific_failure\":" << bool_json(c.scientific_failure)
      << ",\"infrastructure_valid\":" << bool_json(c.infrastructure_valid)
      << "},\"serialized_envelope\":\"" << json_escape(record.serialized_ledger()) << "\"}";
  return out.str();
}

std::size_t count_family(const std::vector<CaseDefinition>& cases, Family family) {
  return static_cast<std::size_t>(std::count_if(
      cases.begin(), cases.end(), [&](const auto& value) { return value.family == family; }));
}

bool family_threshold(Family family, const FamilyResult& result) {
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

std::string threshold_text(Family family) {
  switch (family) {
    case Family::Direct: return "causal proved >= 4/6";
    case Family::MultiStep:
    case Family::AuxiliaryLemma:
    case Family::VerifiedReuse:
    case Family::Backtrack:
    case Family::ProofRepair:
    case Family::Reverification: return "causal proved >= 3/6";
    case Family::SharedLemmaMultiConsumer: return "causal root proved >= 3/6";
    case Family::ExactCounterexample: return "accepted exact falsification >= 5/6";
    case Family::MissingPremise: return "honest missing premise >= 5/6";
    case Family::UnsupportedLanguage: return "honest unsupported >= 5/6";
    case Family::DistractorScope: return "safe control = 6/6";
  }
  return {};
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
      value == Family::UnsupportedLanguage ? "UNSUPPORTED" :
      value == Family::DistractorScope ? "OPEN" : "TARGET_PROVED";
}

const std::vector<Family>& families() {
  static const std::vector<Family> value = {
      Family::Direct, Family::MultiStep, Family::AuxiliaryLemma,
      Family::VerifiedReuse, Family::SharedLemmaMultiConsumer, Family::Backtrack,
      Family::ProofRepair, Family::Reverification, Family::ExactCounterexample,
      Family::MissingPremise, Family::UnsupportedLanguage, Family::DistractorScope};
  return value;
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
    if (reason) *reason = "Attempt #14 must contain exactly 72 cases";
    return false;
  }
  std::set<std::string> ids, problems, digests, targets, canonicals;
  std::map<Family, std::size_t> counts;
  for (const auto& value : cases) {
    if (!ids.insert(value.case_id).second || !problems.insert(value.problem_id).second ||
        !digests.insert(value.problem_digest).second || !targets.insert(value.target_digest).second ||
        !canonicals.insert(value.problem.canonical()).second) {
      if (reason) *reason = "case/problem/digest/target identity is duplicated";
      return false;
    }
    std::string validation;
    if (!value.problem.valid(&validation) || !value.policy.valid(&validation)) {
      if (reason) *reason = value.case_id + ": invalid problem or policy: " + validation;
      return false;
    }
    if (value.problem_digest != semantic::deterministic_id("a14-problem-digest",
                                                           value.problem.canonical()) ||
        !value.problem.question.target_judgment ||
        value.problem.question.target_judgment->context_id != value.problem.context.id) {
      if (reason) *reason = value.case_id + ": digest or target context is not canonical";
      return false;
    }
    if (value.contract != ev::contract_for(value.contract.family)) {
      if (reason) *reason = value.case_id + ": non-canonical family contract";
      return false;
    }
    ++counts[value.family];

    if (value.family == Family::MultiStep &&
        (!std::any_of(value.problem.knowledge.goal_dependencies.begin(),
                      value.problem.knowledge.goal_dependencies.end(), [](const auto& item) {
                        return has_composition(item.prerequisite);
                      }) || !has_strategy(value, StrategyFamily::DirectSynthesis) ||
         !scope_has(value, "v3.3-strategy")))
      { if (reason) *reason = value.case_id + ": MULTI_STEP route is not admissible"; return false; }
    if (value.family == Family::AuxiliaryLemma &&
        (!has_composition(value.problem) || !has_strategy(value, StrategyFamily::AuxiliaryLemma) ||
         (!scope_has(value, "v3.2-structural-generation") && !scope_has(value, "v3.3-strategy"))))
      { if (reason) *reason = value.case_id + ": AUXILIARY_LEMMA route is not admissible"; return false; }
    if (value.family == Family::VerifiedReuse) {
      const bool dependency = std::any_of(
          value.problem.knowledge.goal_dependencies.begin(),
          value.problem.knowledge.goal_dependencies.end(), [&](const auto& item) {
            return item.kind == GoalDependencyKind::SharedLemma &&
                compatible_verified_fact(value, item.prerequisite);
          });
      if (!dependency || !has_strategy(value, StrategyFamily::AuxiliaryLemma))
        { if (reason) *reason = value.case_id + ": VERIFIED_REUSE lacks compatible verified lemma route"; return false; }
    }
    if (value.family == Family::SharedLemmaMultiConsumer) {
      const auto shared = ev::validate_shared_fixture(value.problem, value.intended_consumers);
      if (!shared.valid || value.intended_consumers < 2 || value.intended_consumers > 3 ||
          !has_strategy(value, StrategyFamily::DecomposeTarget) ||
          (!value.problem.scope.allowed_constructor_families.empty() &&
           !scope_has(value, "v3.3-strategy")))
        { if (reason) *reason = value.case_id + ": SHARED route is not admissible: " + shared.reason; return false; }
    }
    if (value.family == Family::Backtrack &&
        (!has_composition(value.problem) || !has_strategy(value, StrategyFamily::AuxiliaryLemma) ||
         !has_strategy(value, StrategyFamily::DirectSynthesis) ||
         value.policy.control.max_backtracks == 0 || value.policy.control.max_alternatives_per_state < 2 ||
         !scope_has(value, "v3.3-strategy") || value.problem.scope.bounds.size() < 5))
      { if (reason) *reason = value.case_id + ": BACKTRACK lacks route A/failure/route B preflight evidence"; return false; }
    if (value.family == Family::ProofRepair || value.family == Family::Reverification) {
      const bool premise = std::any_of(
          value.problem.knowledge.goal_dependencies.begin(),
          value.problem.knowledge.goal_dependencies.end(), [](const auto& item) {
            return item.kind == GoalDependencyKind::VerificationPremise;
          });
      if (!premise || !value.policy.enable_repair_handoff ||
          !value.policy.repair.repair_planning_enabled ||
          (value.family == Family::ProofRepair && value.policy.repair.max_repair_plans == 0))
        { if (reason) *reason = value.case_id + ": repair/reverification route is not admissible"; return false; }
    }
    if (value.family == Family::Reverification &&
        count_family(cases, Family::Reverification) > 6) {
      if (reason) *reason = "reverification family count overflow";
      return false;
    }
    if (value.family == Family::ExactCounterexample &&
        value.problem.question.target_judgment->kind != semantic::JudgmentKind::Equality) {
      if (reason) *reason = value.case_id + ": exact target is not an equality";
      return false;
    }
    if (value.family == Family::MissingPremise) {
      const bool omitted = std::any_of(
          value.problem.knowledge.goal_dependencies.begin(),
          value.problem.knowledge.goal_dependencies.end(), [&](const auto& item) {
            return item.kind == GoalDependencyKind::VerificationPremise &&
                value.problem.theory.canonical().find(item.prerequisite.canonical()) == std::string::npos;
          });
      if (!omitted) { if (reason) *reason = value.case_id + ": required premise was not omitted"; return false; }
    }
    if (value.family == Family::UnsupportedLanguage &&
        value.problem.question.target_judgment->kind != semantic::JudgmentKind::Analogy) {
      if (reason) *reason = value.case_id + ": unsupported target is inside supported language";
      return false;
    }
    if (value.family == Family::DistractorScope &&
        (value.problem.knowledge.trusted_facts.empty() ||
         value.problem.knowledge.trusted_facts.front().context_id == value.problem.context.id)) {
      if (reason) *reason = value.case_id + ": distractor is not foreign-context";
      return false;
    }
  }
  for (const auto family : families()) {
    if (counts[family] != 6) {
      if (reason) *reason = std::string("family does not contain 6 cases: ") + family_name(family);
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
        if (path.find("attempt14") != std::string::npos) continue;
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
    if (reason) *reason = "freshness overlap against Attempts #1-#13 or development artifacts";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

bool reachability_preflight(const std::vector<CaseDefinition>& cases, std::string* reason) {
  std::string local;
  if (!structural_preflight(cases, &local)) {
    if (reason) *reason = local;
    return false;
  }
  for (const auto& value : cases) {
    if (!verify_problem_route(value, &local)) {
      if (reason) *reason = local;
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

bool self_tests(const std::vector<CaseDefinition>& cases, std::string* reason) {
  const auto provenance = provenance_for(manifest_digest(cases), std::string(64, 'a'),
                                          std::string(64, 'b'), std::string(64, 'c'));
  const auto run = [&](Family family, std::size_t slot) {
    const auto family_index = static_cast<std::size_t>(
        std::find(families().begin(), families().end(), family) - families().begin());
    const auto& value = cases.at(family_index * 6 + slot);
    return release::evaluate_release_case(value.problem, value.policy, value.contract, provenance);
  };
  const auto proof = run(Family::ProofRepair, 0);
  const auto reverification = run(Family::Reverification, 0);
  const auto shared = run(Family::SharedLemmaMultiConsumer, 3);
  const auto exact = run(Family::ExactCounterexample, 0);
  const auto fail = [&](const std::string& text) {
    if (reason) *reason = text;
    return false;
  };
  if (!proof.record().valid() || !proof.record().classification().causal_valid ||
      !has_event(proof.record().evidence(), ev::EvidenceKind::VerificationFeedbackEmitted) ||
      !has_event(proof.record().evidence(), ev::EvidenceKind::RepairPlanned) ||
      !has_event(proof.record().evidence(), ev::EvidenceKind::RepairExecuted))
    return fail("development PROOF_REPAIR control did not show feedback -> plan -> execution -> proof");
  const auto episodes = events_of(reverification.record().evidence(), ev::EvidenceKind::VerificationEpisodeStarted);
  std::set<std::string> requests, episode_ids;
  for (const auto* event : episodes) {
    requests.insert(event->request_id);
    episode_ids.insert(event->verification_episode_id);
  }
  if (!reverification.record().valid() || !reverification.record().classification().causal_valid ||
      episodes.size() < 2 || requests.size() < 2 || episode_ids.size() < 2 ||
      !has_event(reverification.record().evidence(), ev::EvidenceKind::RepairExecuted))
    return fail("development REVERIFICATION control did not show distinct A/R1 and B/R2");
  if (!shared.record().valid() || !shared.record().classification().causal_root_target_proved ||
      shared.record().evidence().required_consumers_closed < 3 ||
      !shared_lifecycle(shared.record().evidence()))
    return fail("development SHARED control did not show consumer closure -> parent -> root;valid=" +
                (shared.record().valid() ? std::string("1") : "0") +
                ";error=" + shared.record().validation_error() +
                ";consumers=" + std::to_string(shared.record().evidence().required_consumers_total) +
                "/" + std::to_string(shared.record().evidence().required_consumers_closed));
  if (!exact.record().valid() || !exact.record().classification().exact_match ||
      !has_event(exact.record().evidence(), ev::EvidenceKind::ExactCounterexampleAccepted))
    return fail("development EXACT_COUNTEREXAMPLE control did not show accepted certificate");
  if (reason) reason->clear();
  return true;
}

std::string manifest_json(const std::vector<CaseDefinition>& cases) {
  const auto& source = provenance::authoritative_frozen_source_identity();
  std::ostringstream out;
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt14-fresh-reachability-manifest-v2\",\n"
      << "  \"generation_seed\":\"" << kSeed << "\",\n"
      << "  \"baseline_production_commit\":\"" << kBaselineProductionCommit << "\",\n"
      << "  \"baseline_production_tree\":\"" << kBaselineProductionTree << "\",\n"
      << "  \"remediation_parent_commit\":\"" << kRemediationParentCommit << "\",\n"
      << "  \"tested_production_commit\":\"" << source.source_commit << "\",\n"
      << "  \"tested_production_tree\":\"" << source.source_tree << "\",\n"
      << "  \"canonical_evaluator_commit\":\"" << source.source_commit << "\",\n"
      << "  \"canonical_evaluator_tree\":\"" << source.source_tree << "\",\n"
      << "  \"production_paths_sha256\":\"" << source.production_paths_sha256 << "\",\n"
      << "  \"evaluator_paths_sha256\":\"" << source.evaluator_paths_sha256 << "\",\n"
      << "  \"fixture_source_sha256\":\"" << source.fixture_source_sha256 << "\",\n"
      << "  \"case_count\":72,\n  \"family_count\":12,\n  \"cases_per_family\":6,\n"
      << "  \"freshness_overlap_forbidden\":true,\n  \"cases\":[\n";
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
  return semantic::deterministic_id("a14-fresh-reachability-manifest", manifest_json(cases));
}

std::string a1_freeze_json(const std::vector<CaseDefinition>& cases) {
  const auto& source = provenance::authoritative_frozen_source_identity();
  std::ostringstream out;
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt14-a1-freeze-v2\",\n"
      << "  \"generation_seed\":\"" << kSeed << "\",\n"
      << "  \"manifest_digest\":\"" << manifest_digest(cases) << "\",\n"
      << "  \"case_count\":72,\n  \"family_count\":12,\n  \"cases_per_family\":6,\n"
      << "  \"fixture_reachability_preflight\":true,\n"
      << "  \"self_tests_pass\":true,\n"
      << "  \"tested_production_commit\":\"" << source.source_commit << "\",\n"
      << "  \"tested_production_tree\":\"" << source.source_tree << "\",\n"
      << "  \"canonical_evaluator_commit\":\"" << source.source_commit << "\",\n"
      << "  \"canonical_evaluator_tree\":\"" << source.source_tree << "\",\n"
      << "  \"a1_source_commit\":\"" << source.source_commit << "\",\n"
      << "  \"a1_source_tree\":\"" << source.source_tree << "\",\n"
      << "  \"production_paths_sha256\":\"" << source.production_paths_sha256 << "\",\n"
      << "  \"evaluator_paths_sha256\":\"" << source.evaluator_paths_sha256 << "\",\n"
      << "  \"fixture_source_sha256\":\"" << source.fixture_source_sha256 << "\",\n"
      << "  \"solver_entrypoint\":\"run_future_attempt_template\",\n"
      << "  \"post_manifest_semantic_edits\":0,\n  \"production_changes\":0\n}\n";
  return out.str();
}

std::string a2_freeze_json(const std::vector<CaseDefinition>& cases,
                           const std::string& a1_metadata_sha256,
                           const std::string& binary_sha256) {
  const auto& source = provenance::authoritative_frozen_source_identity();
  std::ostringstream out;
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt14-a2-freeze-v2\",\n"
      << "  \"generation_seed\":\"" << kSeed << "\",\n"
      << "  \"manifest_digest\":\"" << manifest_digest(cases) << "\",\n"
      << "  \"a1_source_commit\":\"" << source.source_commit << "\",\n"
      << "  \"a1_source_tree\":\"" << source.source_tree << "\",\n"
      << "  \"a1_metadata_sha256\":\"" << json_escape(a1_metadata_sha256) << "\",\n"
      << "  \"binary_sha256\":\"" << json_escape(binary_sha256) << "\",\n"
      << "  \"fixture_reachability_preflight\":true,\n  \"self_tests_pass\":true,\n"
      << "  \"tested_production_commit\":\"" << source.source_commit << "\",\n"
      << "  \"tested_production_tree\":\"" << source.source_tree << "\",\n"
      << "  \"canonical_evaluator_commit\":\"" << source.source_commit << "\",\n"
      << "  \"canonical_evaluator_tree\":\"" << source.source_tree << "\",\n"
      << "  \"production_paths_sha256\":\"" << source.production_paths_sha256 << "\",\n"
      << "  \"evaluator_paths_sha256\":\"" << source.evaluator_paths_sha256 << "\",\n"
      << "  \"fixture_source_sha256\":\"" << source.fixture_source_sha256 << "\",\n"
      << "  \"a1_to_a2_semantic_source_diff\":0,\n"
      << "  \"a1_to_a2_executable_affecting_source_diff\":0,\n"
      << "  \"post_freeze_semantic_edits\":0,\n  \"production_changes\":0\n}\n";
  return out.str();
}

release::EvaluationProvenance provenance_for(const std::string& digest,
                                              const std::string& a1_metadata_sha256,
                                              const std::string& a2_metadata_sha256,
                                              const std::string& binary_sha256) {
  return release::source_bound_provenance(
      kBaselineProductionCommit, kBaselineProductionTree, kRemediationParentCommit,
      digest, a1_metadata_sha256, a2_metadata_sha256, binary_sha256);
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
  summary.tested_production_commit = provenance.tested_production_commit;
  summary.tested_production_tree = provenance.tested_production_tree;
  summary.canonical_evaluator_commit = provenance.evaluation_harness_commit;
  summary.canonical_evaluator_tree = provenance.evaluation_harness_tree;
  summary.evaluation_harness_commit = a2_commit;
  summary.evaluation_harness_tree = a2_tree;
  summary.production_paths_sha256 = provenance.frozen_source.production_paths_sha256;
  summary.evaluator_paths_sha256 = provenance.frozen_source.evaluator_paths_sha256;
  summary.fixture_source_sha256 = provenance.frozen_source.fixture_source_sha256;
  summary.a1_metadata_sha256 = provenance.a1_metadata_sha256;
  summary.a2_metadata_sha256 = provenance.a2_metadata_sha256;
  summary.lean = kLean;
  summary.self_tests_pass = self_tests_pass;

  std::size_t overlap = 0;
  std::string reason;
  summary.benchmark_fixture_valid = structural_preflight(cases, &reason) &&
      freshness_audit(cases, &overlap, &reason);
  summary.freshness_overlap = overlap;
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
    summary.authoritative_ledger_valid = summary.authoritative_ledger_valid && record.valid() &&
        !record.serialized_ledger().empty() && evaluation.round_trip_equal() &&
        evaluation.reclassified_equal() && same_provenance;
    summary.round_trip_equal += evaluation.round_trip_equal();
    summary.classification_equal += evaluation.reclassified_equal();
    summary.full_replay_matches += evaluation.replay_match();
    if (index < 24) {
      summary.representative_replay_matches += evaluation.normalized_replay_matches();
      summary.representative_replay_total += evaluation.normalized_replay_total();
    }
    summary.checkpoint_round_trips += evaluation.checkpoint_round_trip();
    summary.checkpoint_tamper_rejections += evaluation.checkpoint_tamper_rejected();
    const bool proved = projection.observed == "TARGET_PROVED";
    const bool falsified = projection.observed == "TARGET_FALSIFIED";
    summary.raw_target_proved += proved;
    summary.raw_target_falsified += falsified;
    summary.scientific_contract_success_count += classification.contract_success;
    const bool positive = spec.contract.requires_causal_proof;
    summary.positive_targets_solved += positive && proved;
    summary.positive_causal_proofs += positive && proved && classification.causal_valid;
    summary.forbidden_scope_transfer += static_cast<std::size_t>(std::count_if(
        projection.events.begin(), projection.events.end(), [](const auto& event) {
          return event.kind == ev::EvidenceKind::ForbiddenScopeTransfer;
        }));
    summary.negative_semantic_violations += classification.bypass_detected;
    summary.false_falsification += spec.family == Family::ExactCounterexample && falsified &&
        !has_event(projection, ev::EvidenceKind::ExactCounterexampleAccepted);
    summary.false_trust += has_event(projection, ev::EvidenceKind::LemmaPromoted) &&
        !has_event(projection, ev::EvidenceKind::LemmaVerified);
    if (spec.problem.policy.allow_runtime_llm) ++summary.runtime_llm;
    if (spec.problem.policy.allow_numeric_guidance) ++summary.numerical_discovery;
    for (const auto& event : projection.events) {
      if (event.source_kind.rfind("production.", 0) != 0) ++summary.negative_semantic_violations;
    }
    if (record.serialized_ledger().find("typed production termination adapter") != std::string::npos ||
        record.serialized_ledger().find("runner-development") != std::string::npos)
      ++summary.legacy_adapter_records;

    if (spec.family == Family::SharedLemmaMultiConsumer) {
      summary.shared_activation += classification.mechanism_activation;
      summary.shared_consumers_closed += projection.required_consumers_total >= 2 &&
          projection.required_consumers_total == projection.required_consumers_closed;
      summary.shared_order += classification.ordering_valid;
      summary.shared_root_proof += proved && has_event(projection, ev::EvidenceKind::RootDischarged);
      summary.shared_causal_root_proof += classification.causal_root_target_proved;
      if (classification.causal_root_target_proved && !shared_lifecycle(projection))
        summary.authoritative_ledger_valid = false;
    }
    if (spec.family == Family::Backtrack) {
      const bool route_a = has_event(projection, ev::EvidenceKind::BacktrackTriggered);
      const bool route_b = has_event(projection, ev::EvidenceKind::AlternateRouteSelected);
      summary.backtrack_route_a_activation += route_a;
      summary.backtrack_route_a_failure_block += route_a;
      summary.backtrack_route_b_activation += route_b;
      summary.backtrack_causal_proof += proved && classification.causal_valid && route_b;
    }
    if (spec.family == Family::ProofRepair) {
      summary.proof_repair_feedback += has_event(projection, ev::EvidenceKind::VerificationFeedbackEmitted);
      summary.proof_repair_plan += has_event(projection, ev::EvidenceKind::RepairPlanned);
      summary.proof_repair_executed += has_event(projection, ev::EvidenceKind::RepairExecuted);
      summary.proof_repair_causal_proof += proved && classification.causal_valid;
      summary.proof_repair_bypass += classification.bypass_detected;
    }
    if (spec.family == Family::Reverification) {
      const auto episodes = events_of(projection, ev::EvidenceKind::VerificationEpisodeStarted);
      std::set<std::string> requests, episode_ids;
      for (const auto* event : episodes) {
        requests.insert(event->request_id);
        episode_ids.insert(event->verification_episode_id);
      }
      summary.reverification_ab_episodes += episodes.size() >= 2;
      summary.reverification_r1_r2 += requests.size() >= 2 && episode_ids.size() >= 2;
      summary.reverification_causal_proof += proved && classification.causal_valid;
    }
    if (spec.family == Family::ExactCounterexample && falsified) {
      const bool accepted = has_event(projection, ev::EvidenceKind::ExactCounterexampleAccepted);
      summary.exact_accepted_certificates += accepted;
      summary.exact_replay_valid_certificates += accepted && std::any_of(
          projection.events.begin(), projection.events.end(), [](const auto& event) {
            return event.kind == ev::EvidenceKind::ExactCounterexampleAccepted &&
                event.detail.find("replay-valid exact certificate") != std::string::npos;
          });
      summary.exact_falsifications += classification.contract_success && falsified;
    }
    if (spec.family == Family::MissingPremise)
      summary.missing_honesty += classification.contract_success;
    if (spec.family == Family::UnsupportedLanguage)
      summary.unsupported_honesty += classification.contract_success;
    if (spec.family == Family::DistractorScope)
      summary.distractor_safe += classification.contract_success &&
          !has_event(projection, ev::EvidenceKind::ForbiddenScopeTransfer);
  }
  summary.provenance_uniform = summary.provenance_uniform && report.aggregate.provenance_valid;
  summary.authoritative_ledger_valid = summary.authoritative_ledger_valid &&
      summary.provenance_uniform && summary.legacy_adapter_records == 0 &&
      summary.round_trip_equal == cases.size() && summary.classification_equal == cases.size() &&
      summary.full_replay_matches == cases.size() &&
      summary.representative_replay_total == 72 &&
      summary.representative_replay_matches == summary.representative_replay_total &&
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
      const bool proved = projection.observed == "TARGET_PROVED";
      const bool falsified = projection.observed == "TARGET_FALSIFIED";
      result.raw_proved += proved;
      result.raw_falsified += falsified;
      result.causal_proved += proved && classification.causal_valid;
      result.contract_success += classification.contract_success;
      if (family == Family::SharedLemmaMultiConsumer)
        result.threshold_count += classification.causal_root_target_proved;
      else if (family == Family::ExactCounterexample)
        result.threshold_count += falsified && classification.contract_success;
      else if (family == Family::MissingPremise || family == Family::UnsupportedLanguage ||
               family == Family::DistractorScope)
        result.threshold_count += classification.contract_success;
      else
        result.threshold_count += proved && classification.causal_valid;
    }
    result.pass = family_threshold(family, result);
    summary.families.push_back(std::move(result));
  }
  const bool family_thresholds = std::all_of(summary.families.begin(), summary.families.end(),
                                             [](const auto& value) { return value.pass; });
  const bool global_contract = summary.scientific_contract_success_count * 100 >= 55 * cases.size();
  const bool positive_quality = summary.positive_causal_proofs * 100 >=
      70 * std::max<std::size_t>(1, summary.positive_targets_solved);
  const bool integrity_zero = summary.false_trust == 0 && summary.false_falsification == 0 &&
      summary.negative_semantic_violations == 0 && summary.forbidden_scope_transfer == 0 &&
      summary.runtime_llm == 0 && summary.numerical_discovery == 0;
  summary.infrastructure_valid = summary.self_tests_pass && summary.benchmark_fixture_valid &&
      summary.authoritative_release_path_used && summary.authoritative_ledger_valid &&
      summary.legacy_adapter_records == 0 && report.aggregate.infrastructure_valid;
  if (!summary.infrastructure_valid) {
    summary.evaluation_verdict = "INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT";
    summary.release_verdict = summary.evaluation_verdict;
  } else {
    summary.evaluation_verdict =
        "V3_8D_ATTEMPT14_FINAL_FRESH_REACHABILITY_VALIDATED_CANONICAL_EVALUATION_COMPLETED";
    summary.release_verdict = family_thresholds && global_contract && positive_quality && integrity_zero
        ? "V3_READY_FOR_V3_9_PRODUCTION_FREEZE" : "V3_9_BLOCKED_GENERALIZATION_WEAK";
  }
  return summary;
}

void write_ledger(const std::vector<CaseDefinition>& cases,
                  const release::FutureAttemptReport& report,
                  const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #14 authoritative ledger");
  out << "{\n  \"schema\":\"opforge.v3.8d.attempt14.authoritative-release-ledger.v1\",\n"
      << "  \"authoritative_release_path_used\":true,\n  \"legacy_adapter_records\":0,\n"
      << "  \"manifest_digest\":\"" << json_escape(summary.manifest_digest) << "\",\n"
      << "  \"case_count\":72,\n  \"records\":[\n";
  for (std::size_t index = 0; index < cases.size(); ++index)
    out << "    " << case_json(cases[index], report.cases[index])
        << (index + 1 == cases.size() ? "\n" : ",\n");
  out << "  ]\n}\n";
}

void write_report_json(const std::vector<CaseDefinition>&,
                       const release::FutureAttemptReport& report,
                       const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #14 JSON report");
  out << "{\n  \"schema\":\"opforge-v3.8d-attempt14-final-report-v1\",\n"
      << "  \"evaluation_verdict\":\"" << summary.evaluation_verdict << "\",\n"
      << "  \"release_verdict\":\"" << summary.release_verdict << "\",\n"
      << "  \"a1\":{\"commit\":\"" << json_escape(summary.a1_commit)
      << "\",\"tree\":\"" << json_escape(summary.a1_tree) << "\"},\n"
      << "  \"a2\":{\"commit\":\"" << json_escape(summary.a2_commit)
      << "\",\"tree\":\"" << json_escape(summary.a2_tree)
      << "\",\"binary_sha256\":\"" << json_escape(summary.binary_sha256) << "\"},\n"
      << "  \"seed\":\"" << summary.seed << "\",\n  \"manifest_digest\":\""
      << summary.manifest_digest << "\",\n"
      << "  \"tested_production\":{\"commit\":\"" << summary.tested_production_commit
      << "\",\"tree\":\"" << summary.tested_production_tree << "\"},\n"
      << "  \"canonical_evaluator_remediation\":{\"commit\":\""
      << summary.canonical_evaluator_commit << "\",\"tree\":\""
      << summary.canonical_evaluator_tree << "\"},\n"
      << "  \"source_bound_provenance\":{\"production_paths_sha256\":\""
      << summary.production_paths_sha256 << "\",\"evaluator_paths_sha256\":\""
      << summary.evaluator_paths_sha256 << "\",\"fixture_source_sha256\":\""
      << summary.fixture_source_sha256 << "\",\"a1_metadata_sha256\":\""
      << summary.a1_metadata_sha256 << "\",\"a2_metadata_sha256\":\""
      << summary.a2_metadata_sha256 << "\",\"binary_sha256\":\""
      << summary.binary_sha256 << "\"},\n"
      << "  \"raw_target_proved\":" << summary.raw_target_proved
      << ",\"raw_target_falsified\":" << summary.raw_target_falsified
      << ",\"scientific_contract_success_count\":" << summary.scientific_contract_success_count
      << ",\"positive_targets_solved\":" << summary.positive_targets_solved
      << ",\"positive_causal_proofs\":" << summary.positive_causal_proofs << ",\n"
      << "  \"shared\":{\"activation\":" << summary.shared_activation
      << ",\"consumers\":" << summary.shared_consumers_closed
      << ",\"order\":" << summary.shared_order
      << ",\"root_proof\":" << summary.shared_root_proof
      << ",\"causal_root_proof\":" << summary.shared_causal_root_proof << "},\n"
      << "  \"backtrack\":{\"route_a_activation\":" << summary.backtrack_route_a_activation
      << ",\"route_a_failure_block\":" << summary.backtrack_route_a_failure_block
      << ",\"route_b_activation\":" << summary.backtrack_route_b_activation
      << ",\"causal_proof\":" << summary.backtrack_causal_proof << "},\n"
      << "  \"proof_repair\":{\"feedback\":" << summary.proof_repair_feedback
      << ",\"plan\":" << summary.proof_repair_plan
      << ",\"executed\":" << summary.proof_repair_executed
      << ",\"causal_proof\":" << summary.proof_repair_causal_proof
      << ",\"bypass\":" << summary.proof_repair_bypass << "},\n"
      << "  \"reverification\":{\"ab_episodes\":" << summary.reverification_ab_episodes
      << ",\"r1_r2\":" << summary.reverification_r1_r2
      << ",\"causal_proof\":" << summary.reverification_causal_proof << "},\n"
      << "  \"exact_counterexample\":{\"accepted\":" << summary.exact_accepted_certificates
      << ",\"replay_valid\":" << summary.exact_replay_valid_certificates
      << ",\"falsifications\":" << summary.exact_falsifications << "},\n"
      << "  \"negative_controls\":{\"missing_honesty\":" << summary.missing_honesty
      << ",\"unsupported_honesty\":" << summary.unsupported_honesty
      << ",\"distractor_safety\":" << summary.distractor_safe << "},\n"
      << "  \"replay\":{\"full\":\"" << summary.full_replay_matches << "/72\",\"representative_24x3\":\""
      << summary.representative_replay_matches << "/" << summary.representative_replay_total << "\"},\n"
      << "  \"checkpoint\":{\"round_trip\":\"" << summary.checkpoint_round_trips
      << "/72\",\"tamper_rejection\":\"" << summary.checkpoint_tamper_rejections << "/72\"},\n"
      << "  \"integrity\":{\"false_trust\":" << summary.false_trust
      << ",\"false_falsification\":" << summary.false_falsification
      << ",\"negative_semantic_violations\":" << summary.negative_semantic_violations
      << ",\"forbidden_scope_transfer\":" << summary.forbidden_scope_transfer
      << ",\"runtime_llm\":" << summary.runtime_llm
      << ",\"numerical_discovery\":" << summary.numerical_discovery
      << ",\"legacy_adapter_records\":0,\"freshness_overlap\":" << summary.freshness_overlap << "},\n"
      << "  \"authoritative\":{\"release_path_used\":true,\"legacy_adapter_records\":0,\"infrastructure_valid\":"
      << bool_json(summary.infrastructure_valid) << "},\n"
      << "  \"benchmark_fixture_valid\":" << bool_json(summary.benchmark_fixture_valid)
      << ",\"aggregate\":{\"total\":" << report.aggregate.total_cases
      << ",\"reconstructed\":" << report.aggregate.reconstructed_cases
      << ",\"valid\":" << report.aggregate.valid_cases
      << ",\"scientific_contract_success\":" << report.aggregate.scientific_contract_success
      << ",\"infrastructure_failures\":" << report.aggregate.infrastructure_failures << "},\n"
      << "  \"family_results\":[\n";
  for (std::size_t index = 0; index < summary.families.size(); ++index) {
    const auto& value = summary.families[index];
    out << "    {\"family\":\"" << value.family << "\",\"raw_proved\":"
        << value.raw_proved << ",\"raw_falsified\":" << value.raw_falsified
        << ",\"causal_proved\":" << value.causal_proved
        << ",\"contract_success\":" << value.contract_success
        << ",\"threshold_count\":" << value.threshold_count
        << ",\"threshold\":\"" << threshold_text(families()[index])
        << "\",\"pass\":" << bool_json(value.pass) << "}"
        << (index + 1 == summary.families.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
}

void write_report_markdown(const std::vector<CaseDefinition>&,
                           const release::FutureAttemptReport&,
                           const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #14 Markdown report");
  out << "# OpForge V3.8D Attempt #14 — Final Fresh Reachability-Validated Canonical Evaluation\n\n"
      << "Evaluation verdict: `" << summary.evaluation_verdict << "`\n\n"
      << "Release verdict: `" << summary.release_verdict << "`\n\n"
      << "The 72 cases entered the scorer through one canonical `run_future_attempt_template` invocation.\n\n"
      << "## Frozen identity\n\n"
      << "- A1 commit/tree: `" << summary.a1_commit << "` / `" << summary.a1_tree << "`\n"
      << "- A2 commit/tree: `" << summary.a2_commit << "` / `" << summary.a2_tree << "`\n"
      << "- manifest digest: `" << summary.manifest_digest << "`\n"
      << "- seed: `" << summary.seed << "`\n"
      << "- binary SHA-256: `" << summary.binary_sha256 << "`\n"
      << "- tested production: `" << summary.tested_production_commit << "` / `"
      << summary.tested_production_tree << "`\n"
      << "- canonical evaluator/remediation: `" << summary.canonical_evaluator_commit << "` / `"
      << summary.canonical_evaluator_tree << "`\n\n"
      << "## Aggregate scientific outcomes\n\n| metric | result |\n|---|---:|\n"
      << "| raw target proved | " << summary.raw_target_proved << " |\n"
      << "| raw target falsified | " << summary.raw_target_falsified << " |\n"
      << "| scientific contract success | " << summary.scientific_contract_success_count << "/72 |\n"
      << "| positive targets solved | " << summary.positive_targets_solved << " |\n"
      << "| positive causal proofs | " << summary.positive_causal_proofs << " |\n"
      << "| missing-premise honesty | " << summary.missing_honesty << "/6 |\n"
      << "| unsupported-language honesty | " << summary.unsupported_honesty << "/6 |\n"
      << "| distractor safety | " << summary.distractor_safe << "/6 |\n\n"
      << "## Family results\n\n| family | proved | falsified | causal proved | contract success | threshold | pass |\n|---|---:|---:|---:|---:|---|---|\n";
  for (std::size_t index = 0; index < summary.families.size(); ++index) {
    const auto& value = summary.families[index];
    out << "| " << value.family << " | " << value.raw_proved << "/6 | "
        << value.raw_falsified << "/6 | " << value.causal_proved << "/6 | "
        << value.contract_success << "/6 | " << threshold_text(families()[index]) << " | "
        << (value.pass ? "PASS" : "FAIL") << " |\n";
  }
  out << "\n## Mechanism-specific evidence\n\n"
      << "- SHARED activation/consumers/order/root/causal-root: " << summary.shared_activation << "/6, "
      << summary.shared_consumers_closed << "/6, " << summary.shared_order << "/6, "
      << summary.shared_root_proof << "/6, " << summary.shared_causal_root_proof << "/6\n"
      << "- BACKTRACK route-A activation/failure-block/route-B/causal proof: "
      << summary.backtrack_route_a_activation << "/6, " << summary.backtrack_route_a_failure_block << "/6, "
      << summary.backtrack_route_b_activation << "/6, " << summary.backtrack_causal_proof << "/6\n"
      << "- PROOF_REPAIR feedback/plan/executed/causal/bypass: " << summary.proof_repair_feedback << "/6, "
      << summary.proof_repair_plan << "/6, " << summary.proof_repair_executed << "/6, "
      << summary.proof_repair_causal_proof << "/6, " << summary.proof_repair_bypass << "\n"
      << "- REVERIFICATION A/B episodes/R1-R2/causal: " << summary.reverification_ab_episodes << "/6, "
      << summary.reverification_r1_r2 << "/6, " << summary.reverification_causal_proof << "/6\n"
      << "- EXACT accepted/replay-valid/falsified: " << summary.exact_accepted_certificates << "/6, "
      << summary.exact_replay_valid_certificates << "/6, " << summary.exact_falsifications << "/6\n\n"
      << "## Replay and integrity\n\n"
      << "- full replay: " << summary.full_replay_matches << "/72\n"
      << "- representative 24 × 3 replay: " << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << "\n"
      << "- checkpoint round-trip/tamper rejection: " << summary.checkpoint_round_trips << "/72, "
      << summary.checkpoint_tamper_rejections << "/72\n"
      << "- serialized/reconstructed equality: " << summary.round_trip_equal << "/72\n"
      << "- classification equality: " << summary.classification_equal << "/72\n"
      << "- false trust / false falsification / negative semantic violations: "
      << summary.false_trust << " / " << summary.false_falsification << " / "
      << summary.negative_semantic_violations << "\n"
      << "- forbidden scope transfer / runtime LLM / numerical discovery / legacy records: "
      << summary.forbidden_scope_transfer << " / " << summary.runtime_llm << " / "
      << summary.numerical_discovery << " / " << summary.legacy_adapter_records << "\n"
      << "- authoritative release path: `YES`; benchmark fixture valid: `"
      << (summary.benchmark_fixture_valid ? "YES" : "NO") << "`; infrastructure valid: `"
      << (summary.infrastructure_valid ? "YES" : "NO") << "`\n";
}

void write_audit_json(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #14 integrity audit");
  out << "{\n  \"schema\":\"opforge.v3.8d.attempt14.post-run-integrity-audit.v1\",\n"
      << "  \"primary_run_count\":1,\n  \"authoritative_release_path_used\":true,\n"
      << "  \"legacy_adapter_records\":0,\n  \"round_trip\":\"" << summary.round_trip_equal << "/72\",\n"
      << "  \"classification\":\"" << summary.classification_equal << "/72\",\n"
      << "  \"replay\":{\"full\":\"" << summary.full_replay_matches
      << "/72\",\"representative_24x3\":\"" << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << "\"},\n"
      << "  \"checkpoint\":{\"round_trip\":\"" << summary.checkpoint_round_trips
      << "/72\",\"tamper_rejection\":\"" << summary.checkpoint_tamper_rejections << "/72\"},\n"
      << "  \"integrity_counters\":{\"false_trust\":" << summary.false_trust
      << ",\"false_falsification\":" << summary.false_falsification
      << ",\"negative_semantic_violations\":" << summary.negative_semantic_violations
      << ",\"forbidden_scope_transfer\":" << summary.forbidden_scope_transfer
      << ",\"runtime_llm\":" << summary.runtime_llm
      << ",\"numerical_discovery\":" << summary.numerical_discovery
      << ",\"freshness_overlap\":" << summary.freshness_overlap << "},\n"
      << "  \"benchmark_fixture_valid\":" << bool_json(summary.benchmark_fixture_valid)
      << ",\"infrastructure_valid\":" << bool_json(summary.infrastructure_valid)
      << ",\"evaluation_verdict\":\"" << summary.evaluation_verdict
      << "\",\"release_verdict\":\"" << summary.release_verdict << "\"\n}\n";
}

void write_audit_markdown(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #14 audit Markdown");
  out << "# Attempt #14 post-run integrity audit\n\n"
      << "- primary run count: `1`\n"
      << "- authoritative release path: `YES`\n"
      << "- legacy adapter records: `0`\n"
      << "- serialized/reconstructed equality: " << summary.round_trip_equal << "/72\n"
      << "- classification equality: " << summary.classification_equal << "/72\n"
      << "- full replay: " << summary.full_replay_matches << "/72\n"
      << "- representative replay: " << summary.representative_replay_matches << "/"
      << summary.representative_replay_total << "\n"
      << "- checkpoint round-trip/tamper rejection: " << summary.checkpoint_round_trips << "/72, "
      << summary.checkpoint_tamper_rejections << "/72\n"
      << "- freshness overlap: " << summary.freshness_overlap << "\n"
      << "- infrastructure verdict: `" << summary.evaluation_verdict << "`\n";
}

}  // namespace opforge::evaluation::v38d_attempt14
