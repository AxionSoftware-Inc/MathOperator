#include "opforge/research/v3/result.hpp"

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

LifecycleTermination termination_of(ResearchTermination value) {
  switch (value) {
    case ResearchTermination::Proved: return LifecycleTermination::Proved;
    case ResearchTermination::Falsified: return LifecycleTermination::Falsified;
    case ResearchTermination::SearchExhaustedRelative: return LifecycleTermination::ExhaustedRelativeScope;
    case ResearchTermination::ResourceBudgetEnded: return LifecycleTermination::ResourceBudgetEnded;
    case ResearchTermination::UnsupportedLanguage: return LifecycleTermination::Unsupported;
    case ResearchTermination::InvalidProblem: return LifecycleTermination::InvalidProblem;
    case ResearchTermination::Active:
    case ResearchTermination::UnresolvedOpen: return LifecycleTermination::OpenUnresolved;
  }
  return LifecycleTermination::OpenUnresolved;
}

}  // namespace

const char* to_string(LifecycleTermination value) {
  switch (value) {
    case LifecycleTermination::Proved: return "proved";
    case LifecycleTermination::Falsified: return "falsified";
    case LifecycleTermination::OpenUnresolved: return "open_unresolved";
    case LifecycleTermination::Unsupported: return "unsupported";
    case LifecycleTermination::InvalidProblem: return "invalid_problem";
    case LifecycleTermination::ExhaustedRelativeScope: return "exhausted_relative_scope";
    case LifecycleTermination::ResourceBudgetEnded: return "resource_budget_ended";
  }
  return "unknown";
}

ResultBundle ResultBundle::from_state(const ResearchState& state) {
  ResultBundle bundle;
  bundle.problem_identity = state.problem.stable_id.empty()
                                ? semantic::deterministic_id("research-problem", state.problem.canonical())
                                : state.problem.stable_id;
  bundle.final_state_identity = state.stable_id.empty()
                                    ? semantic::deterministic_id("research-state", state.canonical())
                                    : state.stable_id;
  bundle.termination = termination_of(state.termination);
  bundle.solved_goals = state.solved_goals;
  bundle.unresolved_goals = state.active_goals;
  bundle.unresolved_goals.insert(bundle.unresolved_goals.end(), state.unresolved_goals.begin(),
                                 state.unresolved_goals.end());
  bundle.accepted_lemmas = state.accepted_derived_lemmas;
  bundle.conjectures = state.generated_conjectures;
  bundle.failures = state.failure_memory.records;
  bundle.open_proof_obligations = state.open_proof_obligations;
  for (const auto& evidence : state.evidence) bundle.verification_evidence_references.push_back(evidence.stable_id);
  bundle.provenance_trace_digest = state.provenance_graph.replay_identity();
  bundle.resources = state.resources;
  bundle.replay_digest = state.replay_identity();
  return bundle;
}

std::string ResultBundle::canonical() const {
  return list("result_bundle", {problem_identity, final_state_identity, to_string(termination),
                                 canonical_values("solved_goals", solved_goals,
                                                   [](const auto& value) { return value.canonical(); }),
                                 canonical_values("unresolved_goals", unresolved_goals,
                                                   [](const auto& value) { return value.canonical(); }),
                                 canonical_values("lemmas", accepted_lemmas,
                                                   [](const auto& value) { return value.canonical(); }),
                                 canonical_values("conjectures", conjectures,
                                                   [](const auto& value) { return value.canonical(); }),
                                 canonical_values("failures", failures,
                                                   [](const auto& value) { return value.canonical(); }),
                                 canonical_values("obligations", open_proof_obligations,
                                                   [](const auto& value) { return value.canonical(); }),
                                 canonical_values("evidence", verification_evidence_references,
                                                   [](const auto& value) { return value; }),
                                 provenance_trace_digest, resources.canonical(), replay_digest}, false);
}

}  // namespace opforge::research::v3
