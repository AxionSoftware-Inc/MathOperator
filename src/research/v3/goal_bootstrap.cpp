#include "opforge/research/v3/goal_bootstrap.hpp"

#include "opforge/research/v3/lifecycle.hpp"
#include "opforge/research/v3/validation.hpp"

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

std::size_t expression_depth(const semantic::ExpressionPtr& expression) {
  if (!expression) return 0;
  std::size_t result = 1;
  for (const auto& child : expression->children)
    result = std::max(result, 1 + expression_depth(child));
  return result;
}

bool nested_composition(const semantic::ExpressionPtr& expression) {
  if (!expression) return false;
  if (expression->kind == semantic::ExpressionKind::Composition) {
    for (const auto& child : expression->children) {
      if (child && child->kind == semantic::ExpressionKind::Composition) return true;
    }
  }
  return std::any_of(expression->children.begin(), expression->children.end(),
                     nested_composition);
}

bool verification_ready(const GoalRecord& goal) {
  if (goal.judgment.operands.empty()) return false;
  const auto depth = expression_depth(goal.judgment.operands.front());
  switch (goal.judgment.kind) {
    case semantic::JudgmentKind::Definedness:
      return depth <= 1;
    case semantic::JudgmentKind::Equality:
    case semantic::JudgmentKind::Equivalence:
      return goal.judgment.operands.size() == 2 &&
             expression_depth(goal.judgment.operands[0]) <= 1 &&
             expression_depth(goal.judgment.operands[1]) <= 1;
    case semantic::JudgmentKind::GenericRelation:
      return goal.judgment.relation_name == "validity_regime" && depth <= 1;
    default:
      return false;
  }
}

bool has_open_obligation(const ResearchState& state, const GoalRecord& goal) {
  return std::any_of(state.open_proof_obligations.begin(),
                     state.open_proof_obligations.end(), [&](const auto& obligation) {
                       return obligation.target.canonical() == goal.judgment.canonical();
                     });
}

std::optional<semantic::Judgment> verification_premise(const ResearchProblem& problem,
                                                       const GoalRecord& goal) {
  for (const auto& declaration : problem.knowledge.goal_dependencies) {
    if (declaration.kind == GoalDependencyKind::VerificationPremise &&
        declaration.consumer.canonical() == goal.judgment.canonical()) {
      return declaration.prerequisite;
    }
  }
  return std::nullopt;
}

semantic::ProofObligation obligation_for(const ResearchState& state,
                                         const GoalRecord& goal) {
  semantic::ProofObligation obligation;
  obligation.label = "autonomous-goal-bootstrap-verification";
  obligation.origin_id = goal.stable_id;
  obligation.target = goal.judgment;
  obligation.context = state.problem.context;
  obligation.regime = state.problem.context.active_regime;
  obligation.required_evidence = goal.judgment.kind == semantic::JudgmentKind::Definedness
                                     ? "structural" : "symbolic";
  obligation.dependency_ids = goal.dependencies;
  obligation.missing_premise = verification_premise(state.problem, goal);
  obligation.provenance.entries.push_back(
      {state.problem.stable_id, "research_problem", state.problem.theory.version,
       "v3.8c-s|goal-bootstrap|verification"});
  obligation.refresh_id();
  return obligation;
}

LemmaRecord shared_lemma_for(const ResearchState& state,
                             const GoalDependencyDeclaration& declaration) {
  LemmaRecord lemma;
  lemma.statement = declaration.prerequisite;
  lemma.context = state.problem.context;
  lemma.regime = state.problem.context.active_regime;
  lemma.origin_state_id = state.stable_id;
  lemma.origin_strategy_id = "v3.8c-s-declared-shared-lemma-bootstrap";
  for (const auto& assumption : state.problem.context.assumptions)
    lemma.assumption_scope.push_back(assumption.id);
  lemma.branch_scope = declaration.branch_scope.empty()
                             ? evidence_preserving_branch_scope(state.problem)
                             : declaration.branch_scope;
  lemma.lifecycle = LemmaLifecycleState::Generated;
  lemma.trusted = false;
  lemma.refresh_id();

  semantic::ProofObligation obligation;
  obligation.label = "declared-shared-lemma-verification";
  obligation.origin_id = lemma.lemma_id;
  obligation.target = lemma.statement;
  obligation.context = lemma.context;
  obligation.regime = lemma.regime;
  obligation.required_evidence = "exact-or-formal-verification";
  obligation.provenance.entries.push_back(
      {state.problem.stable_id, "research_problem", state.problem.theory.version,
       "v3.8c-s|declared-shared-lemma|verification"});
  obligation.refresh_id();
  lemma.proof_obligations.push_back(std::move(obligation));
  return lemma;
}

ResearchFrontierEntry frontier_entry(const ResearchState& state, const GoalRecord& goal,
                                     StrategyCandidateSet candidates) {
  ResearchFrontierEntry entry;
  entry.state = state;
  entry.state_id = state.stable_id;
  entry.active_goal_ids = {goal.stable_id};
  entry.alternatives_remaining = std::move(candidates.candidates);
  entry.provenance = state.provenance_graph;
  entry.priority_key = semantic::deterministic_id(
      "v3.8c-s-bootstrap-frontier", state.strategy_context_id() + "|" + goal.stable_id);
  entry.refresh_id();
  return entry;
}

}  // namespace

const char* to_string(GoalBootstrapClass value) {
  switch (value) {
    case GoalBootstrapClass::ImmediatelyVerificationReady: return "IMMEDIATELY_VERIFICATION_READY";
    case GoalBootstrapClass::StructuralResearchRequired: return "STRUCTURAL_RESEARCH_REQUIRED";
    case GoalBootstrapClass::DecompositionRequired: return "DECOMPOSITION_REQUIRED";
    case GoalBootstrapClass::LemmaDependencyWorkRequired: return "LEMMA_DEPENDENCY_WORK_REQUIRED";
    case GoalBootstrapClass::Unsupported: return "UNSUPPORTED";
    case GoalBootstrapClass::Invalid: return "INVALID";
    case GoalBootstrapClass::BlockedByExplicitDependency: return "BLOCKED_BY_EXPLICIT_DEPENDENCY";
  }
  return "INVALID";
}

std::string GoalBootstrapDecision::canonical() const {
  return list("goal_bootstrap_decision",
              {goal_id, to_string(classification),
               values("dependencies", dependency_ids,
                      [](const auto& value) { return value; }),
               values("candidates", candidate_ids,
                      [](const auto& value) { return value; }),
               values("obligations", obligation_ids,
                      [](const auto& value) { return value; }), reason}, false);
}

void GoalBootstrapResult::refresh_digest() {
  bootstrap_digest = semantic::deterministic_id("v3.8c-s-goal-bootstrap", canonical());
}

std::string GoalBootstrapResult::canonical() const {
  return list("goal_bootstrap_result",
              {state.canonical(), frontier.canonical(), agenda.canonical(),
               values("decisions", decisions,
                      [](const auto& value) { return value.canonical(); }, false),
               std::to_string(obligations_created),
               std::to_string(frontier_entries_created)}, false);
}

GoalBootstrapResult GoalAgendaBootstrapper::materialize(
    const ResearchState& initialized_state,
    const ResearchControlPolicy& control_policy,
    const ResearchSchedulingPolicy& scheduling_policy) const {
  GoalBootstrapResult result;
  result.state = initialized_state;
  result.state.refresh_id();
  const auto validation = ResearchProblemValidator{}.validate(result.state.problem);

  if (validation.status == ValidationStatus::Valid) {
    for (const auto& declaration : result.state.problem.knowledge.goal_dependencies) {
      if (declaration.kind != GoalDependencyKind::SharedLemma) continue;
      auto lemma = shared_lemma_for(result.state, declaration);
      if (result.state.lemma_repository.find(lemma.lemma_id)) continue;
      const auto recorded = ResearchLifecycle::record_lemma_candidate(result.state,
                                                                       std::move(lemma));
      if (recorded.applied()) result.state = recorded.state;
    }
  }

  std::vector<GoalRecord> goals = result.state.active_goals;
  goals.insert(goals.end(), result.state.unresolved_goals.begin(),
               result.state.unresolved_goals.end());
  for (const auto& goal : goals) {
    GoalBootstrapDecision decision;
    decision.goal_id = goal.stable_id;
    decision.dependency_ids = goal.dependencies;
    if (validation.status == ValidationStatus::Invalid) {
      decision.classification = GoalBootstrapClass::Invalid;
      decision.reason = "ResearchProblem validation is INVALID";
    } else if (validation.status == ValidationStatus::Unsupported ||
               validation.status == ValidationStatus::Unknown) {
      decision.classification = GoalBootstrapClass::Unsupported;
      decision.reason = "goal is outside the supported typed production language";
    } else if (!goal.dependencies.empty()) {
      const bool has_lemma_dependency = std::any_of(
          goal.dependencies.begin(), goal.dependencies.end(), [&](const auto& dependency_id) {
            return result.state.lemma_repository.find(dependency_id) != nullptr;
          });
      decision.classification = has_lemma_dependency
                                    ? GoalBootstrapClass::LemmaDependencyWorkRequired
                                    : GoalBootstrapClass::BlockedByExplicitDependency;
      decision.reason = has_lemma_dependency
                            ? "declared lemma dependency must be verified and reused first"
                            : "explicit typed prerequisite must be discharged first";
      // Materialize the eventual verification task now, but retain its typed
      // dependency IDs. The scheduler keeps it BLOCKED until the prerequisite
      // goal is actually proved; visibility alone is not evidence.
      if (verification_ready(goal) && !has_open_obligation(result.state, goal)) {
        auto obligation = obligation_for(result.state, goal);
        const auto opened = ResearchLifecycle::record_open_obligation(
            result.state, goal.stable_id, obligation);
        if (opened.applied()) {
          result.state = opened.state;
          decision.obligation_ids.push_back(obligation.id);
          ++result.obligations_created;
        } else {
          decision.classification = GoalBootstrapClass::Invalid;
          decision.reason = "lifecycle rejected the dependency-bearing obligation: " + opened.reason;
        }
      }
    } else if (verification_ready(goal)) {
      decision.classification = GoalBootstrapClass::ImmediatelyVerificationReady;
      decision.reason = "goal has a bounded exact Layer-19 verification route";
      if (!has_open_obligation(result.state, goal)) {
        auto obligation = obligation_for(result.state, goal);
        const auto opened = ResearchLifecycle::record_open_obligation(
            result.state, goal.stable_id, obligation);
        if (opened.applied()) {
          result.state = opened.state;
          decision.obligation_ids.push_back(obligation.id);
          ++result.obligations_created;
        } else {
          decision.classification = GoalBootstrapClass::Invalid;
          decision.reason = "lifecycle rejected the bootstrap proof obligation: " + opened.reason;
        }
      }
    } else {
      auto strategy_policy = control_policy.strategy_policy;
      strategy_policy.max_candidates = std::min(strategy_policy.max_candidates,
                                                 control_policy.max_alternatives_per_state * 8);
      const auto candidates = StrategyPlanner{}.enumerate_for_goal(
          result.state, goal.stable_id, strategy_policy);
      for (const auto& candidate : candidates.candidates)
        decision.candidate_ids.push_back(candidate.stable_id);
      if (candidates.candidates.empty()) {
        decision.classification = GoalBootstrapClass::Unsupported;
        decision.reason = "no supported strategy exists in the declared bounded language";
      } else {
        const auto target = goal.judgment.operands.empty()
                                ? semantic::ExpressionPtr{}
                                : goal.judgment.operands.front();
        const bool decomposable = nested_composition(target) &&
            std::any_of(candidates.candidates.begin(), candidates.candidates.end(),
                        [](const auto& candidate) {
                          return candidate.family == StrategyFamily::DecomposeTarget;
                        });
        decision.classification = decomposable
                                      ? GoalBootstrapClass::DecompositionRequired
                                      : GoalBootstrapClass::StructuralResearchRequired;
        decision.reason = decomposable
                              ? "visible nested typed composition requires decomposition"
                              : "existing StrategyPlanner produced bounded structural work";
        auto entry = frontier_entry(result.state, goal, candidates);
        if (result.frontier.push(std::move(entry))) ++result.frontier_entries_created;
      }
    }
    result.decisions.push_back(std::move(decision));
  }

  result.agenda = ResearchScheduler{}.build_agenda(
      result.state, result.frontier, result.state.lemma_repository, scheduling_policy);
  result.refresh_digest();
  return result;
}

}  // namespace opforge::research::v3
