#include "opforge/research/v3/goal_dependency.hpp"

#include <sstream>
#include <vector>

namespace opforge::research::v3 {
const char* to_string(GoalDependencyKind value) {
  switch (value) {
    case GoalDependencyKind::GoalPrerequisite: return "goal_prerequisite";
    case GoalDependencyKind::VerificationPremise: return "verification_premise";
    case GoalDependencyKind::SharedLemma: return "shared_lemma";
    case GoalDependencyKind::Decomposition: return "decomposition";
  }
  return "unknown";
}

const char* to_string(GoalDependencyAggregation value) {
  switch (value) {
    case GoalDependencyAggregation::AllOf: return "all_of";
    case GoalDependencyAggregation::AnyOf: return "any_of";
    case GoalDependencyAggregation::Optional: return "optional";
  }
  return "unknown";
}

std::string GoalDependencyDeclaration::canonical() const {
  std::vector<std::string> fields = {to_string(kind), consumer.canonical(),
                                     prerequisite.canonical(), branch_scope};
  // Keep the historical identity of the default ALL_OF declarations byte for
  // byte stable.  Non-default aggregation is part of the typed contract.
  if (aggregation != GoalDependencyAggregation::AllOf)
    fields.push_back(to_string(aggregation));
  std::ostringstream out;
  out << "goal_dependency_declaration[";
  for (const auto& field : fields) out << field.size() << ':' << field << ';';
  out << ']';
  return out.str();
}

bool GoalDependencyDeclaration::valid_for(const semantic::Context& context,
                                          std::string* reason) const {
  if (consumer.id.empty() || prerequisite.id.empty()) {
    if (reason) *reason = "dependency judgments require deterministic identities";
    return false;
  }
  if (consumer.context_id != context.id || prerequisite.context_id != context.id) {
    if (reason) *reason = "dependency consumer and prerequisite must use the active context";
    return false;
  }
  if (consumer.regime.canonical() != context.active_regime.canonical() ||
      prerequisite.regime.canonical() != context.active_regime.canonical()) {
    if (reason) *reason = "dependency consumer and prerequisite must use the active regime";
    return false;
  }
  if (consumer.canonical() == prerequisite.canonical()) {
    if (reason) *reason = "a goal may not depend on itself";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

}  // namespace opforge::research::v3
