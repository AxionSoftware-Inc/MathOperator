// Layer 22 search candidate helpers.
namespace {

bool enabled_schema(const ConstructorSchema& schema, const ConstraintSearchPolicy& policy) {
  return policy.enabled_schema_ids.empty() ||
         std::find(policy.enabled_schema_ids.begin(), policy.enabled_schema_ids.end(), schema.id) != policy.enabled_schema_ids.end();
}

bool has_status(const std::vector<ConstraintObservation>& observations, ConstraintStatus status) {
  return std::any_of(observations.begin(), observations.end(), [&](const auto& item) { return item.status == status; });
}

ConstraintCandidate make_candidate(const Problem& problem, const ConstraintSet& requirements,
                                   const ConstraintSearchPolicy& policy, const std::string& schema_id,
                                   const std::string& family, const ExpressionPtr& expression,
                                   const TypeCheckResult& type, Applicability applicability,
                                   const ConstraintSearchState& state) {
  ConstraintCandidate candidate;
  candidate.schema_id = schema_id;
  candidate.family = family;
  candidate.expression = expression;
  candidate.type = type;
  candidate.applicability = applicability;
  candidate.state = state;
  PropertyEntailment entailment;
  for (const auto& requirement : requirements.constraints) {
    const auto outcome = entailment.evaluate(problem.theory, problem.context, expression, requirement, state.substitutions);
    candidate.observations.push_back({requirement.id, outcome.status, outcome.reason});
  }
  const bool violated = has_status(candidate.observations, ConstraintStatus::Violated);
  const bool unsupported = has_status(candidate.observations, ConstraintStatus::Unsupported);
  const bool unknown = has_status(candidate.observations, ConstraintStatus::Unknown);
  if (violated) candidate.classification = SolutionClass::NoMatch;
  else if (unsupported) candidate.classification = SolutionClass::UnsupportedConstraintLanguage;
  else if (unknown) candidate.classification = SolutionClass::StructuralWithOpenConstraints;
  else if (requirements.has_non_type_requirement()) candidate.classification = SolutionClass::ExactConstraintSatisfaction;
  else candidate.classification = SolutionClass::TypeOnlyMatch;
  candidate.retained = !violated && (!unsupported || !policy.reject_unsupported) && (!unknown || policy.retain_unknown);
  candidate.refresh_id();
  if (candidate.retained) candidate.proof_obligations = make_open_obligations(candidate, requirements, problem.context, problem.context.active_regime);
  candidate.refresh_id();
  return candidate;
}

std::string termination_for(const ConstraintSynthesisResult& result) {
  if (result.termination_status == "BUDGET_ENDED") return "BUDGET_ENDED";
  if (result.metrics.unsupported_constraints != 0) return "INCOMPLETE_UNKNOWN";
  return "EXHAUSTED_RELATIVE_SPACE";
}

}  // namespace
