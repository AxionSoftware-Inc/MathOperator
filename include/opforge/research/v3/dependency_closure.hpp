#pragma once

#include "opforge/research/v3/state.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::research::v3 {

struct ParentClosureAssessment {
  StableId parent_goal_id;
  std::vector<StableId> child_goal_ids;
  // Optional children are not blocking dependencies. For an AnyOf group,
  // the materialized obligation carries the closed witness only.
  std::vector<StableId> obligation_dependency_ids;
  std::size_t required_children{0};
  std::size_t closed_required_children{0};
  bool has_any_of_children{false};
  bool any_of_child_closed{false};
  bool ready{false};

  std::string canonical() const;
};

ParentClosureAssessment assess_parent_closure(const ResearchState& state,
                                              const GoalRecord& parent);

std::vector<StableId> parent_goal_ids(const ResearchState& state);

bool has_open_parent_obligation(const ResearchState& state,
                                const GoalRecord& parent);

semantic::ProofObligation make_parent_closure_obligation(
    const ResearchState& state, const GoalRecord& parent,
    const ParentClosureAssessment& assessment);

}  // namespace opforge::research::v3
