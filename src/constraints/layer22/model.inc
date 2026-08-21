// Layer 22 constraint model, extraction, entailment, and propagation.

const char* to_string(RequirementKind value) {
  switch (value) {
    case RequirementKind::RequiredType: return "REQUIRED_TYPE";
    case RequirementKind::Definedness: return "DEFINEDNESS";
    case RequirementKind::Equality: return "EQUALITY";
    case RequirementKind::Commutation: return "COMMUTATION";
    case RequirementKind::InverseLaw: return "INVERSE_LAW";
    case RequirementKind::AdjointRelation: return "ADJOINT_RELATION";
    case RequirementKind::Nilpotence: return "NILPOTENCE";
    case RequirementKind::IndexedRelation: return "INDEXED_RELATION";
    case RequirementKind::Membership: return "MEMBERSHIP";
    case RequirementKind::RegimeCondition: return "REGIME_CONDITION";
    case RequirementKind::StructuredProperty: return "STRUCTURED_PROPERTY";
  }
  return "STRUCTURED_PROPERTY";
}

const char* to_string(ConstraintStrength value) {
  return value == ConstraintStrength::HardConstraint ? "HARD_CONSTRAINT" : "OPEN_PROOF_CONSTRAINT";
}

const char* to_string(ConstraintOrigin value) {
  switch (value) {
    case ConstraintOrigin::TargetJudgment: return "TARGET_JUDGMENT";
    case ConstraintOrigin::ContextAssumption: return "CONTEXT_ASSUMPTION";
    case ConstraintOrigin::ValidityRegime: return "VALIDITY_REGIME";
    case ConstraintOrigin::BackwardRule: return "BACKWARD_RULE";
    case ConstraintOrigin::ConstructorSchema: return "CONSTRUCTOR_SCHEMA";
    case ConstraintOrigin::Unification: return "UNIFICATION";
    case ConstraintOrigin::DerivedType: return "DERIVED_TYPE";
    case ConstraintOrigin::InheritedChild: return "INHERITED_CHILD";
  }
  return "TARGET_JUDGMENT";
}

const char* to_string(ConstraintStatus value) {
  switch (value) {
    case ConstraintStatus::Satisfied: return "SATISFIED";
    case ConstraintStatus::Violated: return "VIOLATED";
    case ConstraintStatus::Unknown: return "UNKNOWN";
    case ConstraintStatus::Unsupported: return "UNSUPPORTED";
  }
  return "UNKNOWN";
}

const char* to_string(Applicability value) {
  switch (value) {
    case Applicability::Applicable: return "APPLICABLE";
    case Applicability::Inapplicable: return "INAPPLICABLE";
    case Applicability::Unknown: return "UNKNOWN";
  }
  return "UNKNOWN";
}

const char* to_string(SolutionClass value) {
  switch (value) {
    case SolutionClass::ExactConstraintSatisfaction: return "EXACT_CONSTRAINT_SATISFACTION";
    case SolutionClass::StructuralWithOpenConstraints: return "STRUCTURAL_WITH_OPEN_CONSTRAINTS";
    case SolutionClass::TypeOnlyMatch: return "TYPE_ONLY_MATCH";
    case SolutionClass::NoMatch: return "NO_MATCH";
    case SolutionClass::UnsupportedConstraintLanguage: return "UNSUPPORTED_CONSTRAINT_LANGUAGE";
  }
  return "NO_MATCH";
}

void SemanticConstraint::refresh_id() { id = deterministic_id("layer22_constraint", canonical()); }

std::string SemanticConstraint::canonical() const {
  return list("semantic_constraint", {id, to_string(kind), to_string(strength), to_string(origin), key, value,
                                       required_type.canonical(), has_judgment ? judgment.canonical() : "no-judgment",
                                       list("indices", canonical_values(index_terms, [](const auto& item) { return item.canonical(); }, false)),
                                       provenance.canonical()});
}

std::string ConstraintSet::canonical() const {
  return list("constraint_set", canonical_values(constraints, [](const auto& item) { return item.canonical(); }, true));
}

bool ConstraintSet::has_non_type_requirement() const {
  return std::any_of(constraints.begin(), constraints.end(), [](const auto& item) {
    return item.kind != RequirementKind::RequiredType && item.kind != RequirementKind::Definedness;
  });
}

bool SubstitutionEnvironment::bind_expression(const SemanticId& id, ExpressionPtr expression, std::string* reason) {
  const auto found = expressions.find(id);
  if (found != expressions.end() && !same_expression(found->second, expression)) {
    if (reason) *reason = "conflicting expression substitution";
    return false;
  }
  expressions[id] = std::move(expression);
  return true;
}

bool SubstitutionEnvironment::bind_index(const std::string& name, const IndexTerm& index, std::string* reason) {
  const auto found = indices.find(name);
  if (found != indices.end() && !(found->second == index)) {
    if (reason) *reason = "conflicting index substitution";
    return false;
  }
  indices[name] = index;
  return true;
}

bool SubstitutionEnvironment::bind_parameter(const std::string& name, const std::string& value, std::string* reason) {
  const auto found = parameters.find(name);
  if (found != parameters.end() && found->second != value) {
    if (reason) *reason = "conflicting parameter substitution";
    return false;
  }
  parameters[name] = value;
  return true;
}

std::string SubstitutionEnvironment::canonical() const {
  std::vector<std::string> expression_values;
  for (const auto& [id, expression] : expressions) expression_values.push_back(list("expression_binding", {id, expression_key(expression)}));
  std::vector<std::string> index_values;
  for (const auto& [name, index] : indices) index_values.push_back(list("index_binding", {name, index.canonical()}));
  std::vector<std::string> parameter_values;
  for (const auto& [name, value] : parameters) parameter_values.push_back(list("parameter_binding", {name, value}));
  return list("substitutions", {list("expressions", expression_values), list("indices", index_values), list("parameters", parameter_values)});
}

std::string ConstraintGraphNode::canonical() const {
  return list("constraint_node", {id, constraint.canonical(), to_string(status), candidate_id, reason});
}

std::string ConstraintGraphEdge::canonical() const {
  return list("constraint_edge", {id, source_id, target_id, relation, provenance.canonical()});
}

void ConstraintGraph::add_requirement(const SemanticConstraint& requirement) {
  ConstraintGraphNode node;
  node.id = deterministic_id("layer22_constraint_node", requirement.id);
  node.constraint = requirement;
  nodes.push_back(std::move(node));
}

void ConstraintGraph::add_derived(const SemanticConstraint& requirement, const SemanticId& source, std::string relation) {
  add_requirement(requirement);
  ConstraintGraphEdge edge;
  edge.source_id = source;
  edge.target_id = nodes.back().id;
  edge.relation = std::move(relation);
  edge.provenance.entries.push_back({"layer22", "constraint-graph", "layer22-v1", edge.relation});
  edge.id = deterministic_id("layer22_constraint_edge", edge.canonical());
  edges.push_back(std::move(edge));
}

std::string ConstraintGraph::canonical() const {
  return list("constraint_graph", {list("nodes", canonical_values(nodes, [](const auto& item) { return item.canonical(); }, true), true),
                                    list("edges", canonical_values(edges, [](const auto& item) { return item.canonical(); }, true), true)});
}

std::string RequirementExtraction::canonical() const {
  return list("requirement_extraction", {constraints.canonical(), graph.canonical(), unsupported_reason});
}

RequirementExtraction GoalRequirementExtractor::extract(const Problem& problem) const {
  RequirementExtraction result;
  auto type = target_type_constraint(problem);
  result.constraints.constraints.push_back(type);
  result.graph.add_requirement(type);

  SemanticConstraint defined;
  defined.kind = RequirementKind::Definedness;
  defined.strength = ConstraintStrength::HardConstraint;
  defined.origin = ConstraintOrigin::TargetJudgment;
  defined.key = "definedness";
  defined.value = problem.target.id;
  defined.has_judgment = true;
  defined.judgment = problem.target;
  defined.provenance.entries.push_back({problem.target.id, "target-judgment", "layer22-v1", "definedness"});
  defined.refresh_id();
  result.constraints.constraints.push_back(defined);
  result.graph.add_derived(defined, type.id, "target-type-implies-definedness");

  const auto& relation = problem.target.relation_name;
  if (problem.target.kind == JudgmentKind::Equality) {
    auto equality = property_constraint(problem, RequirementKind::Equality, "equality", ConstraintStrength::HardConstraint);
    result.constraints.constraints.push_back(equality);
    result.graph.add_derived(equality, type.id, "target-equality");
  } else if (problem.target.kind == JudgmentKind::Commutation || relation == "commutes_with") {
    auto commutation = property_constraint(problem, RequirementKind::Commutation, "commutes_with", ConstraintStrength::OpenProofConstraint);
    result.constraints.constraints.push_back(commutation);
    result.graph.add_derived(commutation, type.id, "target-commutation");
  } else if (problem.target.kind == JudgmentKind::InverseLaw || relation == "left_inverse" || relation == "right_inverse" ||
             relation == "two_sided_inverse") {
    auto inverse = property_constraint(problem, RequirementKind::InverseLaw, "inverse_law", ConstraintStrength::OpenProofConstraint);
    result.constraints.constraints.push_back(inverse);
    result.graph.add_derived(inverse, type.id, "target-inverse-law");
  } else if (relation == "adjoint_of") {
    auto adjoint = property_constraint(problem, RequirementKind::AdjointRelation, "adjoint_of", ConstraintStrength::HardConstraint);
    result.constraints.constraints.push_back(adjoint);
    result.graph.add_derived(adjoint, type.id, "target-adjoint-relation");
  } else if (relation == "commutator_form") {
    auto commutator = property_constraint(problem, RequirementKind::StructuredProperty, "commutator_form", ConstraintStrength::HardConstraint);
    result.constraints.constraints.push_back(commutator);
    result.graph.add_derived(commutator, type.id, "target-commutator-form");
  } else if (relation == "conjugation_of") {
    auto conjugation = property_constraint(problem, RequirementKind::StructuredProperty, "conjugation_of", ConstraintStrength::HardConstraint);
    result.constraints.constraints.push_back(conjugation);
    result.graph.add_derived(conjugation, type.id, "target-conjugation-relation");
  } else if (relation == "indexed_relationship") {
    auto indexed = property_constraint(problem, RequirementKind::IndexedRelation, "indexed_relationship", ConstraintStrength::HardConstraint);
    result.constraints.constraints.push_back(indexed);
    result.graph.add_derived(indexed, type.id, "target-index-relationship");
  } else if (relation == "self_adjoint" || relation == "nilpotent" || relation == "preserves_property") {
    auto unsupported = property_constraint(problem, RequirementKind::StructuredProperty, relation,
                                           ConstraintStrength::OpenProofConstraint);
    result.constraints.constraints.push_back(unsupported);
    result.graph.add_derived(unsupported, type.id, "target-structured-property");
  }

  for (const auto& constraint : problem.context.active_regime.constraints) {
    SemanticConstraint regime;
    regime.kind = RequirementKind::RegimeCondition;
    regime.strength = ConstraintStrength::HardConstraint;
    regime.origin = ConstraintOrigin::ValidityRegime;
    regime.key = "regime";
    regime.value = constraint.canonical();
    regime.provenance.entries.push_back({problem.context.active_regime.id, "validity-regime", "layer22-v1", "inherited regime condition"});
    regime.refresh_id();
    result.constraints.constraints.push_back(regime);
    result.graph.add_derived(regime, type.id, "inherited-validity-regime");
  }
  return result;
}

std::string EntailmentResult::canonical() const { return list("entailment", {to_string(status), reason}); }

EntailmentResult PropertyEntailment::evaluate(const Theory& theory, const Context& context,
                                              const ExpressionPtr& candidate,
                                              const SemanticConstraint& requirement,
                                              const SubstitutionEnvironment&) const {
  if (!candidate) return {ConstraintStatus::Violated, "candidate expression is null"};
  if (requirement.kind == RequirementKind::RequiredType) {
    const auto type = type_check(candidate, theory, context);
    if (type.status == TypeCheckStatus::Invalid) return {ConstraintStatus::Violated, type.reason};
    if (type.status == TypeCheckStatus::Unknown) return {ConstraintStatus::Unknown, type.reason};
    return type.type == requirement.required_type
               ? EntailmentResult{ConstraintStatus::Satisfied, "exact type equality"}
               : EntailmentResult{ConstraintStatus::Violated, "candidate type differs from required type"};
  }
  if (requirement.kind == RequirementKind::Definedness) {
    const auto type = type_check(candidate, theory, context);
    if (type.status == TypeCheckStatus::Valid) return {ConstraintStatus::Satisfied, "candidate is exactly typed"};
    if (type.status == TypeCheckStatus::Invalid) return {ConstraintStatus::Violated, type.reason};
    return {ConstraintStatus::Unknown, type.reason};
  }
  if (requirement.kind == RequirementKind::RegimeCondition) {
    return {ConstraintStatus::Satisfied, "inherited validity regime is present"};
  }
  if (requirement.key == "linear" || requirement.key == "invertible" || requirement.key == "continuous" ||
      requirement.key == "bounded" || requirement.key == "projection" || requirement.key == "idempotent") {
    if (has_trusted_property_fact(theory, context, candidate, requirement))
      return {ConstraintStatus::Satisfied, "Layer-23 structured declared/derived property fact"};
    return {ConstraintStatus::Unknown, "no Layer-23 structured property fact is available"};
  }
  if (!requirement.has_judgment) return {ConstraintStatus::Unsupported, "structured requirement has no semantic judgment"};

  const auto& operands = requirement.judgment.operands;
  const auto source = operands.size() > 1 ? operands[1] : nullptr;
  if (requirement.key == "adjoint_of") {
    if (candidate->kind != ExpressionKind::Adjoint || !candidate->children.size() || !same_expression(candidate->children.front(), source))
      return {ConstraintStatus::Violated, "candidate is not the required adjoint-form construction"};
    return {ConstraintStatus::Satisfied, "ADJOINT_CANDIDATE form is guaranteed by the constructor"};
  }
  if (requirement.key == "inverse_law") {
    const auto wanted = requirement.judgment.relation_name;
    if (candidate->kind != ExpressionKind::InverseCandidate)
      return {ConstraintStatus::Violated, "candidate is not an inverse-candidate construction"};
    const auto kind = candidate->literal_value;
    if (wanted == "left_inverse" && kind == "RIGHT_INVERSE")
      return {ConstraintStatus::Violated, "right-only inverse cannot satisfy a left-inverse requirement"};
    if (wanted == "right_inverse" && kind == "LEFT_INVERSE")
      return {ConstraintStatus::Violated, "left-only inverse cannot satisfy a right-inverse requirement"};
    if (wanted == "two_sided_inverse" && kind != "TWO_SIDED_INVERSE_CANDIDATE")
      return {ConstraintStatus::Violated, "one-sided inverse candidate cannot satisfy a two-sided inverse requirement"};
    // A constructor form is not an inverse theorem.  A trusted fact may
    // discharge it, otherwise the result remains an explicit open obligation.
    if (has_trusted_property_fact(theory, context, candidate, requirement))
      return {ConstraintStatus::Satisfied, "trusted structured inverse-law fact"};
    return {ConstraintStatus::Unknown, "inverse candidate does not prove its requested law"};
  }
  if (requirement.key == "commutator_form") {
    if (candidate->kind != ExpressionKind::Commutator || operands.size() < 3 || candidate->children.size() != 2 ||
        !same_expression(candidate->children[0], operands[1]) || !same_expression(candidate->children[1], operands[2]))
      return {ConstraintStatus::Violated, "candidate is not the requested structured commutator form"};
    return {ConstraintStatus::Satisfied, "COMMUTATOR_FORM is guaranteed by the explicit constructor"};
  }
  if (requirement.key == "conjugation_of") {
    if (candidate->kind != ExpressionKind::Conjugation || operands.size() < 3 || candidate->children.size() != 2 ||
        !same_expression(candidate->children[0], operands[1]) || !same_expression(candidate->children[1], operands[2]))
      return {ConstraintStatus::Violated, "candidate is not the requested structured conjugation form"};
    return {ConstraintStatus::Satisfied, "CONJUGATION_FORM is guaranteed by the explicit constructor"};
  }
  if (requirement.key == "indexed_relationship") {
    if (candidate->kind != ExpressionKind::Composition || operands.size() < 3 || candidate->children.size() != 2 ||
        !same_expression(candidate->children[0], operands[1]) || !same_expression(candidate->children[1], operands[2]))
      return {ConstraintStatus::Violated, "candidate does not preserve the requested indexed composition"};
    return {ConstraintStatus::Satisfied, "index identity and offset are exact structural terms"};
  }
  if (requirement.key == "commutes_with") {
    if (has_trusted_property_fact(theory, context, candidate, requirement))
      return {ConstraintStatus::Satisfied, "trusted structured commutation fact"};
    return {ConstraintStatus::Unknown, "no trusted commutation law is available"};
  }
  if (requirement.key == "equality") {
    if (operands.size() != 2) return {ConstraintStatus::Unsupported, "equality target does not have two operands"};
    return same_expression(candidate, operands[0]) || same_expression(candidate, operands[1])
               ? EntailmentResult{ConstraintStatus::Satisfied, "exact equality operand match"}
               : EntailmentResult{ConstraintStatus::Unknown, "general equality solving is outside the narrow solver"};
  }
  return {ConstraintStatus::Unsupported, "property is outside the Layer-22 exact constraint fragment"};
}

ConstructorApplicabilityResult ConstructorApplicabilityEngine::evaluate(
    const ConstructorSchema& schema, const Theory&, const Context& context, const TypeRef& target_type,
    const ConstraintSet& requirements, const std::vector<TypeCheckResult>& children) const {
  ConstructorApplicabilityResult result;
  if (!schema_family_allowed(schema, requirements)) {
    result.status = Applicability::Inapplicable;
    result.reason = "structured target property selects a different constructor contract";
    return result;
  }
  for (const auto& requirement : requirements.constraints) {
    if (requirement.kind == RequirementKind::RegimeCondition) continue;
    if (requirement.kind == RequirementKind::StructuredProperty &&
        (requirement.key == "self_adjoint" || requirement.key == "nilpotent" || requirement.key == "preserves_property")) {
      result.status = Applicability::Unknown;
      result.reason = "property language is intentionally unsupported by constructor applicability";
      result.blocking_constraint_ids.push_back(requirement.id);
      return result;
    }
  }
  for (const auto& child : children) {
    if (child.status == TypeCheckStatus::Invalid) {
      result.status = Applicability::Inapplicable;
      result.reason = "child has an impossible type";
      return result;
    }
    if (child.status == TypeCheckStatus::Unknown) {
      result.status = Applicability::Unknown;
      result.reason = "child type is unknown";
      return result;
    }
  }
  if (!output_type_matches(schema.family, children, target_type, inverse_kind(schema))) {
    result.status = Applicability::Inapplicable;
    result.reason = "constructor output cannot unify with required target type";
    return result;
  }
  if (context.satisfies(schema.context_requirements) == RegimeCompatibility::Incompatible ||
      context.satisfies(schema.regime_requirements) == RegimeCompatibility::Incompatible) {
    result.status = Applicability::Inapplicable;
    result.reason = "constructor context or validity regime is incompatible";
    return result;
  }
  if (context.satisfies(schema.context_requirements) == RegimeCompatibility::Unknown ||
      context.satisfies(schema.regime_requirements) == RegimeCompatibility::Unknown) {
    result.status = Applicability::Unknown;
    result.reason = "constructor context or validity regime is unknown";
    return result;
  }
  result.status = Applicability::Applicable;
  result.reason = "type/property constructor contract is applicable";
  return result;
}

std::string ConstraintPropagationResult::canonical() const {
  return list("constraint_propagation", {child_constraints.canonical(),
                                          list("obligations", canonical_values(open_obligations, [](const auto& item) { return item.canonical(); }, true)),
                                          reason});
}

ConstraintPropagationResult ConstraintPropagator::propagate(const ConstructorSchema& schema,
                                                            const ConstraintSet& parent,
                                                            const std::vector<TypeCheckResult>& children,
                                                            const Context& context,
                                                            const ValidityRegime& regime) const {
  ConstraintPropagationResult result;
  auto derived_type = [&](std::size_t index, const TypeRef& type, const std::string& key) {
    SemanticConstraint constraint;
    constraint.kind = RequirementKind::RequiredType;
    constraint.strength = ConstraintStrength::HardConstraint;
    constraint.origin = ConstraintOrigin::DerivedType;
    constraint.key = key;
    constraint.required_type = type;
    constraint.value = type.canonical();
    constraint.provenance.entries.push_back({schema.id, "constructor-schema", "layer22-v1", "backward child type propagation"});
    constraint.refresh_id();
    result.child_constraints.constraints.push_back(std::move(constraint));
    (void)index;
  };
  if (schema.family == ConstructorFamily::Composition && children.size() == 2 &&
      children[0].status == TypeCheckStatus::Valid && children[1].status == TypeCheckStatus::Valid) {
    derived_type(0, TypeRef::operator_type(TypeRef::named(type_domain(children[1].type)),
                                           TypeRef::named(type_domain(children[0].type))), "composition.inner-compatible");
    result.reason = "composition propagated the intermediate space requirement backward to both children";
  } else if ((schema.family == ConstructorFamily::Adjoint || schema.family == ConstructorFamily::InverseCandidate) &&
             children.size() == 1 && children[0].status == TypeCheckStatus::Valid) {
    derived_type(0, TypeRef::operator_type(TypeRef::named(type_domain(children[0].type)),
                                           TypeRef::named(type_codomain(children[0].type))), "unary.child-reverse-type");
    result.reason = "unary constructor propagated the reversed child type";
  } else if (schema.family == ConstructorFamily::Conjugation && children.size() == 2) {
    SemanticConstraint transport;
    transport.kind = RequirementKind::StructuredProperty;
    transport.strength = ConstraintStrength::OpenProofConstraint;
    transport.origin = ConstraintOrigin::ConstructorSchema;
    transport.key = "conjugation.transport";
    transport.value = "transform invertibility and transported endomorphism";
    transport.provenance.entries.push_back({schema.id, "constructor-schema", "layer22-v1", "open transport side condition"});
    transport.refresh_id();
    result.child_constraints.constraints.push_back(std::move(transport));
    result.reason = "conjugation preserved transform typing and retained transport proof obligations";
  } else if (schema.family == ConstructorFamily::Commutator) {
    SemanticConstraint algebra;
    algebra.kind = RequirementKind::StructuredProperty;
    algebra.strength = ConstraintStrength::OpenProofConstraint;
    algebra.origin = ConstraintOrigin::ConstructorSchema;
    algebra.key = "commutator.additive_structure";
    algebra.value = "additive_linear_endomorphism_structure";
    algebra.provenance.entries.push_back({schema.id, "constructor-schema", "layer22-v1", "open algebraic side condition"});
    algebra.refresh_id();
    result.child_constraints.constraints.push_back(std::move(algebra));
    result.reason = "commutator propagated algebraic structure without inferring a commutation theorem";
  } else if (parent.constraints.empty()) {
    result.reason = "no child constraint was derived";
  } else {
    result.reason = "constructor contract has no additional supported backward propagation rule";
  }
  (void)context;
  (void)regime;
  return result;
}

std::string ConstraintSearchPolicy::canonical() const {
  return list("layer22_policy", {std::to_string(max_depth), std::to_string(max_cost), std::to_string(candidate_budget),
                                  retain_unknown ? "retain-unknown" : "reject-unknown",
                                  reject_unsupported ? "reject-unsupported" : "retain-unsupported",
                                  record_graph ? "record-graph" : "no-graph", std::to_string(deterministic_seed),
                                  list("schemas", enabled_schema_ids, true)});
}

std::string ConstraintObservation::canonical() const {
  return list("constraint_observation", {requirement_id, to_string(status), reason});
}

std::string ConstraintSearchState::canonical() const {
  return list("constraint_search_state", {partial_expression ? partial_expression->canonical() : "null",
                                           list("holes", unresolved_holes, true), constraints.canonical(), substitutions.canonical(),
                                           context.canonical(), regime.canonical(), std::to_string(depth), std::to_string(cost),
                                           list("observations", canonical_values(observations, [](const auto& item) { return item.canonical(); }, true))});
}

void ConstraintCandidate::refresh_id() {
  id = deterministic_id("layer22_candidate", canonical());
}

std::string ConstraintCandidate::canonical() const {
  return list("layer22_candidate", {id, schema_id, family, expression ? expression->canonical() : "null",
                                     type.type.canonical(), semantic::to_string(type.status), to_string(applicability),
                                     list("observations", canonical_values(observations, [](const auto& item) { return item.canonical(); }, true)),
                                     list("obligations", canonical_values(proof_obligations, [](const auto& item) { return item.canonical(); }, true)),
                                     state.canonical(), to_string(classification), retained ? "retained" : "rejected"});
}

std::string ConstraintLedgerRecord::canonical() const {
  return list("constraint_ledger_record", {candidate_id, reason, detail});
}

void ConstraintLedger::record(const std::string& reason, const SemanticId& candidate_id, const std::string& detail) {
  ++counts[reason];
  records.push_back({candidate_id, reason, detail});
}

std::size_t ConstraintLedger::count(const std::string& reason) const {
  const auto found = counts.find(reason);
  return found == counts.end() ? 0 : found->second;
}

std::string ConstraintLedger::canonical() const {
  std::vector<std::string> count_values;
  for (const auto& [reason, count_value] : counts) count_values.push_back(list("count", {reason, std::to_string(count_value)}));
  return list("constraint_ledger", {list("counts", count_values, true),
                                     list("records", canonical_values(records, [](const auto& item) { return item.canonical(); }, false))});
}

bool ConstraintSearchMetrics::accounting_consistent() const {
  return raw_constructor_attempts >= type_invalid + type_unknown + type_compatible_candidates &&
         branches_avoided_before_child_expansion <= raw_constructor_attempts &&
         hard_constraint_prunes >= branches_avoided_before_child_expansion &&
         exact_constraint_compatible <= type_compatible_candidates &&
         final_structural_candidates <= type_compatible_candidates &&
         final_exact_candidates + final_open_candidates <= final_structural_candidates;
}

std::string ConstraintSearchMetrics::canonical() const {
  return list("layer22_metrics", {std::to_string(raw_constructor_attempts), std::to_string(type_compatible_candidates),
                                   std::to_string(type_invalid), std::to_string(type_unknown),
                                   std::to_string(branches_avoided_before_child_expansion), std::to_string(hard_constraint_prunes),
                                   std::to_string(pruned_type), std::to_string(pruned_regime), std::to_string(pruned_index),
                                   std::to_string(pruned_property), std::to_string(substitution_conflicts),
                                   std::to_string(unknown_branches), std::to_string(unsupported_constraints),
                                   std::to_string(exact_constraint_compatible), std::to_string(quotient_merges),
                                   std::to_string(retained_equivalence_classes), std::to_string(final_structural_candidates),
                                   std::to_string(final_exact_candidates), std::to_string(final_open_candidates),
                                   std::to_string(peak_frontier), "runtime-excluded"});
}

std::string ConstraintSynthesisResult::canonical() const {
  return list("layer22_result", {problem.canonical(), policy.canonical(), extraction.canonical(), substitutions.canonical(),
                                  graph.canonical(), list("candidates", canonical_values(candidates, [](const auto& item) { return item.canonical(); }, true)),
                                  ledger.canonical(), metrics.canonical(), termination_status, status, status_reason});
}

