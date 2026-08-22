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
  RuleSchema inverse;
  inverse.name = "inverse preserves typed invertible map orientation";
  inverse.metavariables = {"A"};
  inverse.premises = {{"INVERTIBLE(A)", {"A"}}, {"A:V->W", {"A", "V", "W"}}};
  inverse.conclusions = {{"INVERSE(A):W->V", {"A", "V", "W"}}};
  inverse.context_requirements = context;
  inverse.regime = regime;
  inverse.side_conditions = {"explicit or derived invertibility; UNKNOWN is preserved"};
  inverse.provenance.entries.push_back({"layer23.rule.inverse-reachability", "rule-schema", "layer23-v3", "generic reverse-signature demand"});
  inverse.refresh_id();
  RuleSchema dual;
  dual.name = "dual map preserves linearity under explicit dual relations";
  dual.metavariables = {"A", "V", "W"};
  dual.premises = {{"LINEAR(A)", {"A"}}, {"DUAL_OF(V,V*)", {"V"}}, {"DUAL_OF(W,W*)", {"W"}}};
  dual.conclusions = {{"LINEAR(DUAL(A))", {"A"}}};
  dual.context_requirements = context;
  dual.regime = regime;
  dual.side_conditions = {"both dual-space relations are explicit"};
  dual.provenance.entries.push_back({"layer23.rule.dual-linear", "rule-schema", "layer23-v3", "conservative dual propagation"});
  dual.refresh_id();
  RuleSchema adjoint;
  adjoint.name = "adjoint preserves linearity under inner products";
  adjoint.metavariables = {"A", "V", "W"};
  adjoint.premises = {{"LINEAR(A)", {"A"}}, {"INNER_PRODUCT(V)", {"V"}}, {"INNER_PRODUCT(W)", {"W"}}};
  adjoint.conclusions = {{"LINEAR(ADJOINT(A))", {"A"}}};
  adjoint.context_requirements = context;
  adjoint.regime = regime;
  adjoint.side_conditions = {"inner-product assumptions are explicit"};
  adjoint.provenance.entries.push_back({"layer23.rule.adjoint-linear", "rule-schema", "layer23-v3", "conservative adjoint propagation"});
  adjoint.refresh_id();
  RuleSchema indexed;
  indexed.name = "graded successor preserves indexed compatibility";
  indexed.metavariables = {"U", "V"};
  indexed.premises = {{"GRADED_NEXT(U,V)", {"U", "V"}}};
  indexed.conclusions = {{"INDEX_COMPATIBLE(U,V)", {"U", "V"}}};
  indexed.context_requirements = context;
  indexed.regime = regime;
  indexed.side_conditions = {"explicit graded/index relation only"};
  indexed.provenance.entries.push_back({"layer23.rule.indexed-compatibility", "rule-schema", "layer23-v3", "no name-based index inference"});
  indexed.refresh_id();
  return {linear, invertible, tensor, restriction, inverse, dual, adjoint, indexed};
}

RichStatus RichSemanticEngine::entail_property(const RichTheory& theory, const RichExpressionPtr& expression,
                                                const RichConstraint& requirement, std::vector<SemanticId>* provenance) const {
  if (requirement.key == "linear") return property_status(theory, expression, OperatorProperty::Linear, provenance);
  if (requirement.key == "invertible") return property_status(theory, expression, OperatorProperty::Invertible, provenance);
  if (requirement.key == "bounded") return property_status(theory, expression, OperatorProperty::Bounded, provenance);
  if (requirement.key == "continuous") return property_status(theory, expression, OperatorProperty::Continuous, provenance);
  if (requirement.key == "self_adjoint") return property_status(theory, expression, OperatorProperty::SelfAdjoint, provenance);
  if (requirement.key == "indexed_compatible") {
    for (const auto& relation : theory.space_relations) {
      if ((relation.kind == SpaceRelationKind::GradedNext || relation.kind == SpaceRelationKind::Indexed) && trusted(relation.fact_kind)) {
        if (provenance) provenance->push_back(relation.id);
        return RichStatus::Satisfied;
      }
    }
    return RichStatus::Unknown;
  }
  if (requirement.key == "dual_related") {
    const auto type = type_check(expression, theory);
    const auto domain = domain_of(type.type);
    const auto codomain = codomain_of(type.type);
    if (dual_space_for(theory, domain) && dual_space_for(theory, codomain)) {
      if (provenance) {
        for (const auto& relation : theory.space_relations)
          if (relation.kind == SpaceRelationKind::DualOf && (relation.left == domain || relation.left == codomain)) provenance->push_back(relation.id);
      }
      return RichStatus::Satisfied;
    }
    return RichStatus::Unknown;
  }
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
  if (!expression) return result;
  const auto add_derived = [&](OperatorProperty property, const std::string& rule, const std::string& detail) {
    OperatorPropertyFact fact;
    fact.operator_id = expression->canonical();
    fact.property = property;
    fact.fact_kind = RichFactKind::DerivedProperty;
    fact.provenance.entries.push_back({rule, "rule-schema", "layer23-v3", detail});
    fact.refresh_id();
    result.push_back(fact);
    theory.operator_properties.push_back(fact);
  };
  const auto child_property = [&](std::size_t index, OperatorProperty property) {
    return index < expression->children.size() ? property_status(theory, expression->children[index], property) : RichStatus::Unknown;
  };
  if ((expression->kind == RichExpression::Kind::Composition || expression->kind == RichExpression::Kind::Tensor ||
       expression->kind == RichExpression::Kind::Product) && expression->children.size() == 2) {
    if (child_property(0, OperatorProperty::Linear) == RichStatus::Satisfied && child_property(1, OperatorProperty::Linear) == RichStatus::Satisfied)
      add_derived(OperatorProperty::Linear, expression->kind == RichExpression::Kind::Composition ? "layer23.rule.linear-composition" : "layer23.rule.linear-product-like",
                  "typed composition/product/tensor linearity propagation");
    if (expression->kind == RichExpression::Kind::Composition &&
        child_property(0, OperatorProperty::Invertible) == RichStatus::Satisfied && child_property(1, OperatorProperty::Invertible) == RichStatus::Satisfied)
      add_derived(OperatorProperty::Invertible, "layer23.rule.invertible-composition", "invertibility propagated only from two established premises");
  } else if (expression->kind == RichExpression::Kind::Restriction && expression->children.size() == 1) {
    const auto child_type = type_check(expression->children.front(), theory);
    if (child_property(0, OperatorProperty::Linear) == RichStatus::Satisfied &&
        theory.has_space_relation(SpaceRelationKind::Inclusion, expression->reference_id, domain_of(child_type.type)))
      add_derived(OperatorProperty::Linear, "layer23.rule.restriction-linear", "explicit inclusion supports restriction linearity");
  } else if (expression->kind == RichExpression::Kind::DualMap && expression->children.size() == 1) {
    const auto child_type = type_check(expression->children.front(), theory);
    if (child_property(0, OperatorProperty::Linear) == RichStatus::Satisfied && dual_space_for(theory, domain_of(child_type.type)) &&
        dual_space_for(theory, codomain_of(child_type.type)))
      add_derived(OperatorProperty::Linear, "layer23.rule.dual-linear", "explicit dual relations support dual-map linearity");
  } else if (expression->kind == RichExpression::Kind::Adjoint && expression->children.size() == 1) {
    const auto child_type = type_check(expression->children.front(), theory);
    const auto* domain_space = theory.find_space(domain_of(child_type.type));
    const auto* codomain_space = theory.find_space(codomain_of(child_type.type));
    if (domain_space && codomain_space && domain_space->has(SpaceProperty::InnerProductSpace) && codomain_space->has(SpaceProperty::InnerProductSpace)) {
      if (child_property(0, OperatorProperty::Linear) == RichStatus::Satisfied)
        add_derived(OperatorProperty::Linear, "layer23.rule.adjoint-linear", "explicit inner-product assumptions support adjoint linearity");
      if (child_property(0, OperatorProperty::Invertible) == RichStatus::Satisfied)
        add_derived(OperatorProperty::Invertible, "layer23.rule.adjoint-invertible", "adjoint invertibility requires inner products and invertibility");
    }
  } else if (expression->kind == RichExpression::Kind::Inverse && expression->children.size() == 1) {
    if (child_property(0, OperatorProperty::Linear) == RichStatus::Satisfied && child_property(0, OperatorProperty::Invertible) == RichStatus::Satisfied)
      add_derived(OperatorProperty::Linear, "layer23.rule.inverse-linear", "inverse linearity requires linearity and invertibility");
    if (child_property(0, OperatorProperty::Invertible) == RichStatus::Satisfied)
      add_derived(OperatorProperty::Invertible, "layer23.rule.inverse-invertible", "inverse of an established invertible map remains invertible");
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
  const auto semantic_index = RichSemanticIndex::build(theory);
  SemanticIndexQuery index_query;
  index_query.target_type = problem.target_type;
  index_query.max_depth = policy.max_depth;
  for (const auto& constraint : problem.constraints) {
    if (constraint.key == "linear") index_query.required_properties.push_back(OperatorProperty::Linear);
    else if (constraint.key == "bounded") index_query.required_properties.push_back(OperatorProperty::Bounded);
    else if (constraint.key == "continuous") index_query.required_properties.push_back(OperatorProperty::Continuous);
    else if (constraint.key == "invertible") index_query.required_properties.push_back(OperatorProperty::Invertible);
  }
  const auto semantic_slice = semantic_index.slice(index_query);
  result.metrics.primitives_total = semantic_index.metrics().primitive_total;
  result.metrics.primitives_type_slice = semantic_slice.type_admitted.size();
  result.metrics.primitives_semantic_slice = semantic_slice.semantic_admitted.size();
  result.metrics.primitives_relevant_slice = semantic_slice.relevant.size();
  std::vector<RichExpressionPtr> primitives;
  for (const auto& [id, _] : theory.semantic_theory.operators) primitives.push_back(RichExpression::operator_reference(id));
  std::set<std::string> seen;

  auto submit = [&](RichConstructorFamily family, RichExpressionPtr expression) {
    ++result.metrics.constructor_attempts;
    if (policy.candidate_budget != 0 && result.metrics.retained_classes >= policy.candidate_budget) {
      result.termination_status = "BUDGET_ENDED";
      return;
    }
    auto type = type_check(expression, theory);
    if (family == RichConstructorFamily::Tensor && policy.require_explicit_tensor_capability &&
        type.status == RichStatus::Satisfied && expression && expression->children.size() == 2) {
      const auto left = type_check(expression->children[0], theory);
      const auto right = type_check(expression->children[1], theory);
      const bool explicit_tensor = left.status == RichStatus::Satisfied && right.status == RichStatus::Satisfied &&
                                   theory.find_space(domain_of(left.type)) && theory.find_space(domain_of(right.type)) &&
                                   theory.find_space(codomain_of(left.type)) && theory.find_space(codomain_of(right.type)) &&
                                   theory.find_space(domain_of(left.type))->has(SpaceProperty::TensorProductSpace) &&
                                   theory.find_space(domain_of(right.type))->has(SpaceProperty::TensorProductSpace) &&
                                   theory.find_space(codomain_of(left.type))->has(SpaceProperty::TensorProductSpace) &&
                                   theory.find_space(codomain_of(right.type))->has(SpaceProperty::TensorProductSpace);
      if (!explicit_tensor) type = {RichStatus::Unknown, TypeRef::unknown(), "tensor requires explicit TensorProductSpace declarations"};
    }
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
      if (requirement.key == "linear" || requirement.key == "invertible" || requirement.key == "bounded" ||
          requirement.key == "continuous" || requirement.key == "self_adjoint" || requirement.key == "indexed_compatible" ||
          requirement.key == "dual_related" || requirement.key == "commutes_with" || requirement.key == "space_inner_product") {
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
    if (unsupported) {
      ++result.metrics.deferred_branches;
      ++result.metrics.unsupported_obligations;
    }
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
  result.metrics.constructors_considered =
      (wants("composition_form") || wants("linear") || wants("invertible") ? 1U : 0U) +
      (wants("restriction_form") ? 1U : 0U) + (wants("tensor_form") || wants("linear") ? 1U : 0U) +
      (wants("dual_form") ? 1U : 0U) + (wants("adjoint_form") ? 1U : 0U) +
      (wants("inverse_form") ? 1U : 0U) + (wants("product_form") ? 1U : 0U);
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
  if (wants("inverse_form")) for (const auto& child : primitives) submit(RichConstructorFamily::Inverse, RichExpression::inverse(child));
  if (wants("product_form"))
    for (const auto& left : primitives) for (const auto& right : primitives)
      submit(RichConstructorFamily::ProductSpace, RichExpression::product(left, right));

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
