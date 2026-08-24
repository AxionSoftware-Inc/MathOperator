#include "opforge/research/v3/dependency_closure.hpp"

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

bool proved(const GoalRecord& goal) {
  return goal.status == GoalStatus::Proved;
}

const GoalRecord* find_goal(const ResearchState& state, const StableId& id) {
  const auto find = [&](const auto& goals) -> const GoalRecord* {
    const auto it = std::find_if(goals.begin(), goals.end(),
                                 [&](const auto& goal) { return goal.stable_id == id; });
    return it == goals.end() ? nullptr : &*it;
  };
  if (const auto* goal = find(state.active_goals)) return goal;
  if (const auto* goal = find(state.solved_goals)) return goal;
  return find(state.unresolved_goals);
}

}  // namespace

std::string ParentClosureAssessment::canonical() const {
  return list("parent_closure_assessment",
              {parent_goal_id, std::to_string(required_children),
               std::to_string(closed_required_children),
               has_any_of_children ? "has_any_of" : "no_any_of",
               any_of_child_closed ? "any_of_closed" : "no_any_of_closed",
               ready ? "ready" : "not_ready",
               list("children", child_goal_ids),
               list("obligation_dependencies", obligation_dependency_ids)}, false);
}

ParentClosureAssessment assess_parent_closure(const ResearchState& state,
                                              const GoalRecord& parent) {
  ParentClosureAssessment result;
  result.parent_goal_id = parent.stable_id;
  const auto collect = [&](const auto& goals) {
    for (const auto& goal : goals) {
      if (goal.parent_goal_id != parent.stable_id) continue;
      result.child_goal_ids.push_back(goal.stable_id);
      if (goal.parent_aggregation == GoalDependencyAggregation::Optional) continue;
      ++result.required_children;
      if (goal.parent_aggregation == GoalDependencyAggregation::AnyOf) {
        result.has_any_of_children = true;
        if (proved(goal)) {
          result.any_of_child_closed = true;
          result.obligation_dependency_ids.push_back(goal.stable_id);
        }
      } else if (proved(goal)) {
        ++result.closed_required_children;
        result.obligation_dependency_ids.push_back(goal.stable_id);
      } else {
        result.obligation_dependency_ids.push_back(goal.stable_id);
      }
    }
  };
  collect(state.active_goals);
  collect(state.solved_goals);
  collect(state.unresolved_goals);
  std::sort(result.child_goal_ids.begin(), result.child_goal_ids.end());
  std::sort(result.obligation_dependency_ids.begin(), result.obligation_dependency_ids.end());
  const bool all_of_closed = result.closed_required_children ==
                             result.required_children -
                                 (result.has_any_of_children ?
                                      std::count_if(result.child_goal_ids.begin(), result.child_goal_ids.end(),
                                                    [&](const auto& id) {
                                                      const auto* child = find_goal(state, id);
                                                      return child && child->parent_aggregation ==
                                                               GoalDependencyAggregation::AnyOf;
                                                    }) : 0);
  result.ready = result.required_children > 0 && all_of_closed &&
                (!result.has_any_of_children || result.any_of_child_closed);
  return result;
}

std::vector<StableId> parent_goal_ids(const ResearchState& state) {
  std::vector<StableId> result;
  const auto collect = [&](const auto& goals) {
    for (const auto& goal : goals) {
      if (goal.parent_goal_id.empty() ||
          std::find(result.begin(), result.end(), goal.parent_goal_id) != result.end()) continue;
      result.push_back(goal.parent_goal_id);
    }
  };
  collect(state.active_goals);
  collect(state.solved_goals);
  collect(state.unresolved_goals);
  std::sort(result.begin(), result.end());
  return result;
}

bool has_open_parent_obligation(const ResearchState& state,
                                const GoalRecord& parent) {
  return std::any_of(state.open_proof_obligations.begin(),
                     state.open_proof_obligations.end(),
                     [&](const auto& obligation) {
                       return obligation.origin_id == parent.stable_id ||
                              obligation.target.canonical() == parent.judgment.canonical();
                     });
}

semantic::ProofObligation make_parent_closure_obligation(
    const ResearchState& state, const GoalRecord& parent,
    const ParentClosureAssessment& assessment) {
  semantic::ProofObligation obligation;
  obligation.label = "decomposition-parent-closure-verification";
  obligation.origin_id = parent.stable_id;
  obligation.target = parent.judgment;
  obligation.context = state.problem.context;
  obligation.regime = state.problem.context.active_regime;
  obligation.required_evidence = "exact-or-formal-verification";
  obligation.dependency_ids = assessment.obligation_dependency_ids;
  obligation.provenance.entries.push_back(
      {state.problem.stable_id, "research_problem", state.problem.theory.version,
       "v3.8e|parent-closure|verification"});
  obligation.refresh_id();
  return obligation;
}

}  // namespace opforge::research::v3
