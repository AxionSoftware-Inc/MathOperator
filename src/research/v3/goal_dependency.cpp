#include "opforge/research/v3/goal_dependency.hpp"

#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string field_list(const std::string& tag,
                       const std::initializer_list<std::string>& fields) {
  std::ostringstream out;
  out << tag << '[';
  for (const auto& field : fields) out << field.size() << ':' << field << ';';
  out << ']';
  return out.str();
}

}  // namespace

const char* to_string(GoalDependencyKind value) {
  switch (value) {
    case GoalDependencyKind::GoalPrerequisite: return "goal_prerequisite";
    case GoalDependencyKind::VerificationPremise: return "verification_premise";
    case GoalDependencyKind::SharedLemma: return "shared_lemma";
  }
  return "unknown";
}

std::string GoalDependencyDeclaration::canonical() const {
  return field_list("goal_dependency_declaration",
                    {to_string(kind), consumer.canonical(), prerequisite.canonical(),
                     branch_scope});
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
