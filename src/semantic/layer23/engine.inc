// Layer 23 rule catalog, entailment, propagation, and synthesis.
std::vector<RuleSchema> RichSemanticEngine::trusted_rule_catalog() const {
  Context context = empty_context();
  ValidityRegime regime = context.active_regime;
  RuleSchema linear;
  linear.name = "composition preserves linearity";
  linear.metavariables = {"A", "B"};
  linear.premises = {{"LINEAR(A)", {"A"}}, {"LINEAR(B)", {"B"}}, {"COMPOSABLE(B,A)", {"A", "B"}}};
  linear.conclusions = {{"LINEAR(COMPOSE(B,A))", {"A", "B"}}};
  linear.context_requirements = context;
  linear.regime = regime;
  linear.side_conditions = {"typed composition"};
  linear.provenance.entries.push_back({"layer23.rule.linear-composition", "rule-schema", "layer23-v2", "generic typed rule"});
  linear.refresh_id();
  RuleSchema invertible = linear;
  invertible.id.clear();
  invertible.name = "composition preserves invertibility";
  invertible.premises = {{"INVERTIBLE(A)", {"A"}}, {"INVERTIBLE(B)", {"B"}}, {"COMPOSABLE(B,A)", {"A", "B"}}};
  invertible.conclusions = {{"INVERTIBLE(COMPOSE(B,A))", {"A", "B"}}};
  invertible.provenance.entries.front().source_id = "layer23.rule.invertible-composition";
  invertible.refresh_id();
  RuleSchema tensor = linear;
  tensor.id.clear();
  tensor.name = "tensor operator typing and linearity";
  tensor.premises = {{"LINEAR(A)", {"A"}}, {"LINEAR(B)", {"B"}}, {"TENSOR_CAPABLE(DOMAIN(A),DOMAIN(B))", {"A", "B"}}};
  tensor.conclusions = {{"LINEAR(TENSOR(A,B))", {"A", "B"}}};
  tensor.side_conditions = {"explicit tensor-capable spaces", "typed tensor product"};
  tensor.provenance.entries.front().source_id = "layer23.rule.tensor-linear";
  tensor.refresh_id();
  RuleSchema restriction = linear;
  restriction.id.clear();
  restriction.name = "restriction preserves typed action";
  restriction.premises = {{"INCLUSION(U,V)", {"U", "V"}}, {"A:V->W", {"A", "V", "W"}}};
  restriction.conclusions = {{"RESTRICTION(A,U):U->W", {"A", "U", "W"}}};
  restriction.side_conditions = {"explicit inclusion; no extension uniqueness claim"};
  restriction.provenance.entries.front().source_id = "layer23.rule.restriction";
  restriction.refresh_id();
  return {linear, invertible, tensor, restriction};
}

RichStatus RichSemanticEngine::entail_property(const RichTheory& theory, const RichExpressionPtr& expression,
                                                const RichConstraint& requirement, std::vector<SemanticId>* provenance) const {
  if (requirement.key == "linear") return property_status(theory, expression, OperatorProperty::Linear, provenance);
  if (requirement.key == "invertible") return property_status(theory, expression, OperatorProperty::Invertible, provenance);
  if (requirement.key == "commutes_with") {
    if (expression && expression->kind == RichExpression::Kind::OperatorReference) {
      for (const auto* fact : theory.facts_for(expression->reference_id, OperatorProperty::CommutesWith)) {
        if (fact->related_operator == requirement.value && trusted(fact->fact_kind)) {
          if (provenance) provenance->push_back(fact->id);
          return RichStatus::Satisfied;
        }
      }
      return RichStatus::Unknown;
    }
    return RichStatus::Unsupported;
  }
  if (requirement.key == "space_inner_product") {
    const auto* space = theory.find_space(requirement.value);
    return space && space->has(SpaceProperty::InnerProductSpace) ? RichStatus::Satisfied : RichStatus::Unknown;
  }
  return RichStatus::Unsupported;
}

std::vector<OperatorPropertyFact> RichSemanticEngine::derive_properties(RichTheory& theory, const RichExpressionPtr& expression) const {
  std::vector<OperatorPropertyFact> result;
  if (!expression || expression->kind != RichExpression::Kind::Composition || expression->children.size() != 2) return result;
  for (const auto property : {OperatorProperty::Linear, OperatorProperty::Invertible}) {
    if (property_status(theory, expression->children[0], property) == RichStatus::Satisfied &&
        property_status(theory, expression->children[1], property) == RichStatus::Satisfied) {
      OperatorPropertyFact fact;
      fact.operator_id = expression->canonical();
      fact.property = property;
      fact.fact_kind = RichFactKind::DerivedProperty;
      fact.provenance.entries.push_back({property == OperatorProperty::Linear ? "layer23.rule.linear-composition" : "layer23.rule.invertible-composition",
                                         "rule-schema", "layer23-v2", "generic composition propagation"});
      fact.refresh_id();
      result.push_back(fact);
      theory.operator_properties.push_back(fact);
    }
  }
  theory.refresh_metrics();
  return result;
}

RichStatus RichSemanticEngine::bridge_status(const RichTheory& theory, const SemanticId& source, const SemanticId& target,
                                             OperatorProperty property, std::vector<SemanticId>* provenance) const {
  for (const auto& relation : theory.space_relations) {
    if (relation.left != source || relation.right != target ||
        (relation.kind != SpaceRelationKind::Isomorphism && relation.kind != SpaceRelationKind::Embedding)) continue;
    for (const auto& rule : theory.rule_schemas) {
      const auto wanted = std::string("PRESERVES_") + to_string(property);
      if (std::any_of(rule.conclusions.begin(), rule.conclusions.end(), [&](const auto& conclusion) {
            return conclusion.predicate.find(wanted) != std::string::npos;
          })) {
        if (provenance) { provenance->push_back(relation.id); provenance->push_back(rule.id); }
        return RichStatus::Satisfied;
      }
    }
    return RichStatus::Unknown;
  }
  return RichStatus::Unknown;
}

RichSynthesisResult RichSemanticEngine::synthesize(const RichTheory& theory, const RichProblem& problem,
                                                   const RichSearchPolicy& policy) const {
  const auto started = std::chrono::steady_clock::now();
  RichSynthesisResult result;
  result.problem = problem;
  result.policy = policy;
  std::vector<RichExpressionPtr> primitives;
  for (const auto& [id, _] : theory.semantic_theory.operators) primitives.push_back(RichExpression::operator_reference(id));
  std::set<std::string> seen;

  auto submit = [&](RichConstructorFamily family, RichExpressionPtr expression) {
    ++result.metrics.constructor_attempts;
    if (policy.candidate_budget != 0 && result.metrics.retained_classes >= policy.candidate_budget) {
      result.termination_status = "BUDGET_ENDED";
      return;
    }
    const auto type = type_check(expression, theory);
    if (type.status == RichStatus::Violated) { ++result.metrics.invalid_branches; return; }
    if (type.status == RichStatus::Unknown || type.status == RichStatus::Deferred) ++result.metrics.unknown_branches;
    if (type.status == RichStatus::Unsupported) { ++result.metrics.deferred_branches; return; }
    if (type.status == RichStatus::Satisfied && type.type != problem.target_type) { ++result.metrics.invalid_branches; return; }
    RichCandidate candidate;
    candidate.family = family;
    candidate.expression = expression;
    candidate.type = type;
    candidate.applicability = type.status;
    for (const auto& requirement : problem.constraints) {
      ++result.metrics.semantic_property_checks;
      auto observation = observe_form(expression, requirement, problem);
      if (requirement.key == "linear" || requirement.key == "invertible" || requirement.key == "commutes_with" || requirement.key == "space_inner_product") {
        std::vector<SemanticId> chain;
        observation.key = requirement.key;
        observation.status = entail_property(theory, expression, requirement, &chain);
        observation.provenance_chain = std::move(chain);
        observation.reason = observation.status == RichStatus::Satisfied ? "declared or trusted generic rule-schema entailment" :
                             observation.status == RichStatus::Unknown ? "no trusted fact or rule discharges the property" : "property requirement is violated";
      }
      candidate.observations.push_back(std::move(observation));
    }
    const bool violated = std::any_of(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Violated; });
    const bool unsupported = std::any_of(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Unsupported; });
    const bool unknown = type.status == RichStatus::Unknown || std::any_of(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Unknown || item.status == RichStatus::Deferred; });
    candidate.retained = !violated && !unsupported && (!unknown || policy.retain_unknown);
    candidate.refresh_id();
    if (candidate.retained && unknown) {
      for (const auto& observation : candidate.observations) if (observation.status == RichStatus::Unknown || observation.status == RichStatus::Deferred)
        add_obligation(candidate, observation.key, observation.status, observation.reason);
      if (type.status == RichStatus::Unknown) add_obligation(candidate, family_for(expression) + ".definedness", RichStatus::Unknown, type.reason);
    }
    if (candidate.retained) {
      if (!seen.insert(expression->canonical()).second) return;
      if (family == RichConstructorFamily::Composition || family == RichConstructorFamily::Tensor) {
        RichTheory local = theory;
        const auto derived = derive_properties(local, expression);
        result.metrics.derived_properties += derived.size();
      }
      ++result.metrics.retained_classes;
      result.metrics.proof_obligations += candidate.obligations.size();
      result.metrics.open_obligations += static_cast<std::size_t>(std::count_if(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Unknown || item.status == RichStatus::Deferred; }));
      result.metrics.peak_frontier = std::max(result.metrics.peak_frontier, result.metrics.retained_classes);
    }
    result.candidates.push_back(std::move(candidate));
  };

  auto wants = [&](const std::string& key) { return has_constraint(problem, key); };
  for (const auto& primitive : primitives) submit(RichConstructorFamily::Composition, primitive);
  if (wants("composition_form") || wants("linear") || wants("invertible")) {
    for (const auto& outer : primitives) for (const auto& inner : primitives) submit(RichConstructorFamily::Composition, RichExpression::composition(outer, inner));
  }
  if (wants("restriction_form")) {
    const auto* requirement = find_constraint(problem, "restriction_form");
    if (requirement) for (const auto& child : primitives) submit(RichConstructorFamily::Restriction, RichExpression::restriction(child, requirement->value));
  }
  if (wants("tensor_form") || wants("linear")) {
    for (const auto& left : primitives) for (const auto& right : primitives) submit(RichConstructorFamily::Tensor, RichExpression::tensor(left, right));
  }
  if (wants("dual_form")) for (const auto& child : primitives) submit(RichConstructorFamily::DualMap, RichExpression::dual_map(child));
  if (wants("adjoint_form")) for (const auto& child : primitives) submit(RichConstructorFamily::Adjoint, RichExpression::adjoint(child));

  if (result.termination_status != "BUDGET_ENDED") result.termination_status = "EXHAUSTED_RELATIVE_SPACE";
  const auto has_exact = std::any_of(result.candidates.begin(), result.candidates.end(), [](const auto& candidate) {
    return candidate.retained && candidate.type.status == RichStatus::Satisfied &&
           std::all_of(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Satisfied; });
  });
  const auto has_open = std::any_of(result.candidates.begin(), result.candidates.end(), [](const auto& candidate) {
    return candidate.retained && (candidate.type.status == RichStatus::Unknown || candidate.type.status == RichStatus::Deferred ||
                                  std::any_of(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Unknown || item.status == RichStatus::Deferred; }));
  });
  result.status = has_exact ? "EXACT_CONSTRAINT_SATISFACTION" : has_open ? "STRUCTURAL_WITH_OPEN_CONSTRAINTS" : "NO_MATCH";
  result.status_reason = has_exact ? "candidate satisfies all supported rich constraints" : has_open ? "candidate retained with explicit open obligations" : "no candidate satisfies the supported constraints";
  result.metrics.runtime_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  return result;
}

