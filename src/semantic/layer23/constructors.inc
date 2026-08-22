// Layer 23 expression constructors and rich type checking.
RichExpressionPtr RichExpression::operator_reference(const SemanticId& id) {
  RichExpression expression;
  expression.kind = Kind::OperatorReference;
  expression.reference_id = id;
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::composition(RichExpressionPtr outer, RichExpressionPtr inner) {
  RichExpression expression;
  expression.kind = Kind::Composition;
  expression.children = {std::move(outer), std::move(inner)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::restriction(RichExpressionPtr child, const SemanticId& subspace) {
  RichExpression expression;
  expression.kind = Kind::Restriction;
  expression.reference_id = subspace;
  expression.children = {std::move(child)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::tensor(RichExpressionPtr left, RichExpressionPtr right) {
  RichExpression expression;
  expression.kind = Kind::Tensor;
  expression.children = {std::move(left), std::move(right)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::dual_map(RichExpressionPtr child) {
  RichExpression expression;
  expression.kind = Kind::DualMap;
  expression.children = {std::move(child)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::adjoint(RichExpressionPtr child) {
  RichExpression expression;
  expression.kind = Kind::Adjoint;
  expression.children = {std::move(child)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::product(RichExpressionPtr left, RichExpressionPtr right) {
  RichExpression expression;
  expression.kind = Kind::Product;
  expression.children = {std::move(left), std::move(right)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::scalar_combination(std::string scalar, RichExpressionPtr child) {
  RichExpression expression;
  expression.kind = Kind::ScalarCombination;
  expression.scalar = std::move(scalar);
  expression.children = {std::move(child)};
  return make_expression(std::move(expression));
}

RichExpressionPtr RichExpression::inverse(RichExpressionPtr child) {
  RichExpression expression;
  expression.kind = Kind::Inverse;
  expression.children = {std::move(child)};
  return make_expression(std::move(expression));
}

std::string RichExpression::canonical() const {
  return list("rich_expression", {std::to_string(static_cast<int>(kind)), reference_id, scalar, declared_type.canonical(),
                                   list("children", canonical_values(children, [](const auto& value) { return expression_key(value); }, false), false)});
}

RichTypeResult type_check(const RichExpressionPtr& expression, const RichTheory& theory) {
  if (!expression) return {RichStatus::Violated, TypeRef::unknown(), "null rich expression"};
  if (expression->kind == RichExpression::Kind::OperatorReference) {
    const auto result = semantic::type_check(semantic::Expression::operator_reference(expression->reference_id), theory.semantic_theory);
    if (result.status == TypeCheckStatus::Valid && result.type.arguments.size() == 2)
      return {RichStatus::Satisfied, TypeRef::operator_type(endpoint_from_encoded(result.type.arguments[0].value),
                                                             endpoint_from_encoded(result.type.arguments[1].value)), {}};
    return {result.status == TypeCheckStatus::Invalid ? RichStatus::Violated : RichStatus::Unknown, TypeRef::unknown(), result.reason};
  }
  if (expression->kind == RichExpression::Kind::Composition && expression->children.size() == 2) {
    const auto outer = type_check(expression->children[0], theory);
    const auto inner = type_check(expression->children[1], theory);
    if (outer.status != RichStatus::Satisfied || inner.status != RichStatus::Satisfied)
      return {outer.status == RichStatus::Violated || inner.status == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown,
              TypeRef::unknown(), "composition child typing unresolved"};
    if (domain_of(outer.type) != codomain_of(inner.type)) return {RichStatus::Violated, TypeRef::unknown(), "composition spaces do not match"};
    return {RichStatus::Satisfied, TypeRef::operator_type(named_type(domain_of(inner.type)), named_type(codomain_of(outer.type))), {}};
  }
  if (expression->kind == RichExpression::Kind::Restriction && expression->children.size() == 1) {
    const auto child = type_check(expression->children.front(), theory);
    if (child.status != RichStatus::Satisfied) return child;
    const auto domain = domain_of(child.type);
    const auto* subspace = theory.find_space(expression->reference_id);
    if (!subspace) return {RichStatus::Unknown, TypeRef::unknown(), "restriction subspace is not structured"};
    if (!has_relation(theory, SpaceRelationKind::Inclusion, expression->reference_id, domain))
      return {RichStatus::Unknown, TypeRef::unknown(), "restriction requires an explicit U inclusion into the operator domain"};
    return {RichStatus::Satisfied, TypeRef::operator_type(named_type(expression->reference_id), named_type(codomain_of(child.type))), {}};
  }
  if (expression->kind == RichExpression::Kind::Tensor && expression->children.size() == 2) {
    const auto left = type_check(expression->children[0], theory);
    const auto right = type_check(expression->children[1], theory);
    if (left.status != RichStatus::Satisfied || right.status != RichStatus::Satisfied)
      return {left.status == RichStatus::Violated || right.status == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown,
              TypeRef::unknown(), "tensor child typing unresolved"};
    if (!tensor_capable(theory, domain_of(left.type)) || !tensor_capable(theory, domain_of(right.type)) ||
        !tensor_capable(theory, codomain_of(left.type)) || !tensor_capable(theory, codomain_of(right.type)))
      return {RichStatus::Unknown, TypeRef::unknown(), "tensor requires explicit tensor-capable spaces"};
    return {RichStatus::Satisfied,
            TypeRef::operator_type(TypeRef::named(tensor_type(named_type(domain_of(left.type)), named_type(domain_of(right.type))).canonical()),
                                   TypeRef::named(tensor_type(named_type(codomain_of(left.type)), named_type(codomain_of(right.type))).canonical())), {}};
  }
  if (expression->kind == RichExpression::Kind::Inverse && expression->children.size() == 1) {
    const auto child = type_check(expression->children.front(), theory);
    if (child.status != RichStatus::Satisfied) return child;
    const auto invertibility = property_status(theory, expression->children.front(), OperatorProperty::Invertible);
    if (invertibility == RichStatus::Violated)
      return {RichStatus::Violated, TypeRef::unknown(), "inverse requires an established invertibility premise"};
    if (invertibility != RichStatus::Satisfied)
      return {RichStatus::Unknown, TypeRef::unknown(), "inverse requires explicit or derived invertibility"};
    return {RichStatus::Satisfied, TypeRef::operator_type(named_type(codomain_of(child.type)), named_type(domain_of(child.type))), {}};
  }
  if ((expression->kind == RichExpression::Kind::DualMap || expression->kind == RichExpression::Kind::Adjoint) &&
      expression->children.size() == 1) {
    const auto child = type_check(expression->children.front(), theory);
    if (child.status != RichStatus::Satisfied) return child;
    const auto domain = domain_of(child.type);
    const auto codomain = codomain_of(child.type);
    if (expression->kind == RichExpression::Kind::DualMap) {
      const auto dual_domain = dual_space_for(theory, codomain);
      const auto dual_codomain = dual_space_for(theory, domain);
      if (!dual_domain || !dual_codomain) return {RichStatus::Unknown, TypeRef::unknown(), "dual spaces are not explicitly related"};
      return {RichStatus::Satisfied, TypeRef::operator_type(named_type(*dual_domain), named_type(*dual_codomain)), {}};
    }
    const auto* domain_space = theory.find_space(domain);
    const auto* codomain_space = theory.find_space(codomain);
    if (!domain_space || !codomain_space || !domain_space->has(SpaceProperty::InnerProductSpace) ||
        !codomain_space->has(SpaceProperty::InnerProductSpace))
      return {RichStatus::Unknown, TypeRef::unknown(), "adjoint requires explicit inner-product structure on both spaces"};
    return {RichStatus::Satisfied, TypeRef::operator_type(named_type(codomain), named_type(domain)), {}};
  }
  if (expression->kind == RichExpression::Kind::Product && expression->children.size() == 2) {
    const auto left = type_check(expression->children[0], theory);
    const auto right = type_check(expression->children[1], theory);
    if (left.status != RichStatus::Satisfied || right.status != RichStatus::Satisfied)
      return {left.status == RichStatus::Violated || right.status == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown,
              TypeRef::unknown(), "product child typing unresolved"};
    return {RichStatus::Satisfied, TypeRef::operator_type(TypeRef::named(product_type(named_type(domain_of(left.type)), named_type(domain_of(right.type))).canonical()),
                                                           TypeRef::named(product_type(named_type(codomain_of(left.type)), named_type(codomain_of(right.type))).canonical())), {}};
  }
  if (expression->kind == RichExpression::Kind::ScalarCombination && expression->children.size() == 1)
    return type_check(expression->children.front(), theory);
  return {RichStatus::Unsupported, TypeRef::unknown(), "rich expression kind is not implemented"};
}

void RichConstraint::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer23_constraint", canonical()); }
std::string RichConstraint::canonical() const { return list("rich_constraint", {id, key, value, to_string(strength), provenance.canonical()}); }
std::string RichProblem::canonical() const {
  return list("rich_problem", {target_type.canonical(), list("visible", canonical_values(visible_operands, [](const auto& value) { return expression_key(value); }), true),
                                list("constraints", canonical_values(constraints, [](const auto& value) { return value.canonical(); }), true), context.canonical(), regime.canonical()});
}

void RichProofObligation::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer23_obligation", canonical()); }
std::string RichProofObligation::canonical() const { return list("rich_obligation", {id, predicate, to_string(status), reason, provenance.canonical()}); }
std::string RichPropertyObservation::canonical() const { return list("rich_observation", {key, to_string(status), reason, list("provenance", provenance_chain, true)}); }
void RichCandidate::refresh_id() { id = semantic::deterministic_id("layer23_candidate", canonical()); }
std::string RichCandidate::canonical() const {
  return list("rich_candidate", {id, to_string(family), expression_key(expression), to_string(type.status), type.type.canonical(),
                                  to_string(applicability), list("observations", canonical_values(observations, [](const auto& value) { return value.canonical(); }), true),
                                  list("obligations", canonical_values(obligations, [](const auto& value) { return value.canonical(); }), true), retained ? "retained" : "rejected"});
}
std::string RichSearchPolicy::canonical() const {
  return list("rich_policy", {std::to_string(max_depth), std::to_string(candidate_budget), allow_open_constructors ? "open" : "goal-only",
                               retain_unknown ? "retain-unknown" : "drop-unknown", record_provenance ? "provenance" : "no-provenance",
                               allow_intermediate_states ? "intermediate" : "target-only",
                               semantic_proof_obligations ? "semantic-obligations" : "no-semantic-obligations",
                               require_explicit_tensor_capability ? "explicit-tensor" : "vector-tensor",
                               std::to_string(deterministic_seed)});
}
bool RichSearchMetrics::internally_consistent() const {
  return constructor_attempts >= invalid_branches && retained_classes <= constructor_attempts &&
         peak_frontier >= retained_classes && numerical_experiments == 0 && !runtime_llm;
}
std::string RichSearchMetrics::canonical() const {
  return list("rich_metrics", {std::to_string(constructor_attempts), std::to_string(semantic_property_checks), std::to_string(invalid_branches),
                                std::to_string(unknown_branches), std::to_string(deferred_branches), std::to_string(retained_classes),
                                std::to_string(peak_frontier), std::to_string(derived_properties), std::to_string(proof_obligations),
                                std::to_string(open_obligations), "runtime-excluded", std::to_string(numerical_experiments), runtime_llm ? "llm" : "no-llm",
                                std::to_string(primitives_total), std::to_string(primitives_type_slice),
                                std::to_string(primitives_semantic_slice), std::to_string(primitives_relevant_slice),
                                std::to_string(constructors_considered), std::to_string(generated_states),
                                std::to_string(unsupported_obligations)});
}
std::string RichSynthesisResult::canonical() const {
  return list("rich_result", {problem.canonical(), policy.canonical(), list("candidates", canonical_values(candidates, [](const auto& value) { return value.canonical(); }), true),
                               metrics.canonical(), termination_status, status, status_reason});
}
