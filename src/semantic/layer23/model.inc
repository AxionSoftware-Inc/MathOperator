// Layer 23 data model and canonicalization implementation.
const char* to_string(SpaceProperty value) {
  switch (value) {
    case SpaceProperty::VectorSpace: return "vector_space";
    case SpaceProperty::InnerProductSpace: return "inner_product_space";
    case SpaceProperty::HilbertLike: return "hilbert_like";
    case SpaceProperty::NormedSpace: return "normed_space";
    case SpaceProperty::DualSpace: return "dual_space";
    case SpaceProperty::Subspace: return "subspace";
    case SpaceProperty::ProductSpace: return "product_space";
    case SpaceProperty::TensorProductSpace: return "tensor_product_space";
    case SpaceProperty::DirectSumSpace: return "direct_sum_space";
    case SpaceProperty::GradedSpace: return "graded_space";
    case SpaceProperty::IndexedSpace: return "indexed_space";
    case SpaceProperty::FunctionSpace: return "function_space";
    case SpaceProperty::FiniteDimensional: return "finite_dimensional";
    case SpaceProperty::InfiniteDimensional: return "infinite_dimensional";
    case SpaceProperty::RealScalarField: return "real_scalar_field";
    case SpaceProperty::ComplexScalarField: return "complex_scalar_field";
  }
  return "unknown_space_property";
}

const char* to_string(SpaceRelationKind value) {
  switch (value) {
    case SpaceRelationKind::Equality: return "equality";
    case SpaceRelationKind::Inclusion: return "inclusion";
    case SpaceRelationKind::Embedding: return "embedding";
    case SpaceRelationKind::Isomorphism: return "isomorphism";
    case SpaceRelationKind::DualOf: return "dual_of";
    case SpaceRelationKind::ProductOf: return "product_of";
    case SpaceRelationKind::TensorProductOf: return "tensor_product_of";
    case SpaceRelationKind::GradedNext: return "graded_next";
    case SpaceRelationKind::Indexed: return "indexed";
    case SpaceRelationKind::Restriction: return "restriction";
    case SpaceRelationKind::Extension: return "extension";
  }
  return "unknown_space_relation";
}

const char* to_string(OperatorProperty value) {
  switch (value) {
    case OperatorProperty::Linear: return "linear";
    case OperatorProperty::Bounded: return "bounded";
    case OperatorProperty::Continuous: return "continuous";
    case OperatorProperty::SelfAdjoint: return "self_adjoint";
    case OperatorProperty::SkewAdjoint: return "skew_adjoint";
    case OperatorProperty::Unitary: return "unitary";
    case OperatorProperty::Isometric: return "isometric";
    case OperatorProperty::Invertible: return "invertible";
    case OperatorProperty::Injective: return "injective";
    case OperatorProperty::Surjective: return "surjective";
    case OperatorProperty::Projection: return "projection";
    case OperatorProperty::Idempotent: return "idempotent";
    case OperatorProperty::Nilpotent: return "nilpotent";
    case OperatorProperty::CommutesWith: return "commutes_with";
    case OperatorProperty::AntiCommutesWith: return "anti_commutes_with";
    case OperatorProperty::Symmetric: return "symmetric";
    case OperatorProperty::PositiveSemidefinite: return "positive_semidefinite";
    case OperatorProperty::Local: return "local";
    case OperatorProperty::Nonlocal: return "nonlocal";
  }
  return "unknown_operator_property";
}

const char* to_string(RichFactKind value) {
  switch (value) {
    case RichFactKind::DeclaredPropertyFact: return "DECLARED_PROPERTY_FACT";
    case RichFactKind::DerivedProperty: return "DERIVED_PROPERTY";
    case RichFactKind::OpenPropertyCandidate: return "OPEN_PROPERTY_CANDIDATE";
    case RichFactKind::UnknownProperty: return "UNKNOWN_PROPERTY";
  }
  return "UNKNOWN_PROPERTY";
}

const char* to_string(RichStatus value) {
  switch (value) {
    case RichStatus::Satisfied: return "SATISFIED";
    case RichStatus::Violated: return "VIOLATED";
    case RichStatus::Unknown: return "UNKNOWN";
    case RichStatus::Unsupported: return "UNSUPPORTED";
    case RichStatus::Deferred: return "DEFERRED";
  }
  return "UNKNOWN";
}

const char* to_string(RichConstraintStrength value) { return value == RichConstraintStrength::Hard ? "HARD" : "OPEN_PROOF"; }

const char* to_string(RichConstructorFamily value) {
  switch (value) {
    case RichConstructorFamily::Composition: return "composition";
    case RichConstructorFamily::Restriction: return "restriction";
    case RichConstructorFamily::Tensor: return "tensor";
    case RichConstructorFamily::DualMap: return "dual_map";
    case RichConstructorFamily::Adjoint: return "adjoint";
    case RichConstructorFamily::ProductSpace: return "product_space";
    case RichConstructorFamily::ControlledLinearCombination: return "controlled_linear_combination";
    case RichConstructorFamily::Extension: return "extension";
    case RichConstructorFamily::Pullback: return "pullback";
    case RichConstructorFamily::Pushforward: return "pushforward";
    case RichConstructorFamily::Inverse: return "inverse";
  }
  return "unknown_constructor";
}

std::string ScalarDescriptor::canonical() const {
  const char* kind_name = "unknown";
  switch (kind) {
    case Kind::ExactInteger: kind_name = "exact_integer"; break;
    case Kind::ExactRational: kind_name = "exact_rational"; break;
    case Kind::SymbolicParameter: kind_name = "symbolic_parameter"; break;
    case Kind::Unknown: kind_name = "unknown"; break;
    case Kind::NumericalApproximation: kind_name = "numerical_approximation"; break;
  }
  return list("scalar", {kind_name, value});
}

bool RichSpace::has(SpaceProperty property) const { return properties.contains(property); }
void RichSpace::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer23_space", canonical()); }
std::string RichSpace::canonical() const {
  std::vector<std::string> props;
  for (const auto property : properties) props.push_back(to_string(property));
  return list("rich_space", {id, name, list("properties", props, true), scalar.canonical(), std::to_string(dimension),
                              std::to_string(grade), provenance, explicitly_declared ? "explicit" : "inferred"});
}

void SpaceRelation::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer23_space_relation", canonical()); }
std::string SpaceRelation::canonical() const {
  return list("space_relation", {id, to_string(kind), left, right, condition, to_string(fact_kind), provenance.canonical()});
}

void OperatorPropertyFact::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer23_operator_property", canonical()); }
std::string OperatorPropertyFact::canonical() const {
  return list("operator_property", {id, operator_id, to_string(property), related_operator, to_string(fact_kind), context_id,
                                     regime.canonical(), provenance.canonical()});
}

std::string RulePremise::canonical() const { return list("premise", {predicate, list("metavariables", metavariables, true)}); }
std::string RuleConclusion::canonical() const { return list("conclusion", {predicate, list("metavariables", metavariables, true)}); }

void RuleSchema::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer23_rule", canonical()); }
std::string RuleSchema::canonical() const {
  return list("rule_schema", {id, name, list("metavariables", metavariables, true),
                               list("premises", canonical_values(premises, [](const auto& value) { return value.canonical(); }), true),
                               list("conclusions", canonical_values(conclusions, [](const auto& value) { return value.canonical(); }), true),
                               context_requirements.canonical(), regime.canonical(), list("side_conditions", side_conditions, true),
                               provenance.canonical(), evidence_level});
}

std::string RichTheoryMetrics::canonical() const {
  return list("rich_theory_metrics", {std::to_string(spaces_total), std::to_string(structured_space_property_facts),
                                      std::to_string(structured_space_relations), std::to_string(structured_operator_property_facts),
                                      std::to_string(structured_rule_schemas), std::to_string(fully_structured_facts),
                                      std::to_string(partially_structured_facts), std::to_string(unsupported_semantic_statements),
                                      std::to_string(open_property_candidates), std::to_string(declared_space_relations),
                                      std::to_string(derived_space_relations), std::to_string(open_space_relations),
                                      std::to_string(unknown_space_relations), std::to_string(declared_operator_properties),
                                      std::to_string(derived_operator_properties), std::to_string(open_operator_properties),
                                      std::to_string(unknown_operator_properties)});
}

const RichSpace* RichTheory::find_space(const SemanticId& id) const {
  const auto found = spaces.find(id);
  return found == spaces.end() ? nullptr : &found->second;
}

std::vector<const OperatorPropertyFact*> RichTheory::facts_for(const SemanticId& id, OperatorProperty property) const {
  std::vector<const OperatorPropertyFact*> result;
  for (const auto& fact : operator_properties)
    if (fact.operator_id == id && fact.property == property) result.push_back(&fact);
  return result;
}

bool RichTheory::has_space_relation(SpaceRelationKind kind, const SemanticId& left, const SemanticId& right) const {
  return std::any_of(space_relations.begin(), space_relations.end(), [&](const auto& relation) {
    return relation.kind == kind && relation.left == left && relation.right == right && trusted(relation.fact_kind);
  });
}

bool RichTheory::add_space(RichSpace space) {
  if (space.id.empty()) space.refresh_id();
  const auto [_, inserted] = spaces.emplace(space.id, std::move(space));
  refresh_metrics();
  return inserted;
}

void RichTheory::add_space_relation(SpaceRelation relation) {
  if (relation.id.empty()) relation.refresh_id();
  space_relations.push_back(std::move(relation));
  refresh_metrics();
}

void RichTheory::add_operator_property(OperatorPropertyFact fact) {
  if (fact.id.empty()) fact.refresh_id();
  operator_properties.push_back(std::move(fact));
  refresh_metrics();
}

void RichTheory::add_rule_schema(RuleSchema schema) {
  if (schema.id.empty()) schema.refresh_id();
  rule_schemas.push_back(std::move(schema));
  refresh_metrics();
}

Theory RichTheory::as_semantic_theory() const {
  Theory result = semantic_theory;
  for (const auto& fact : operator_properties) {
    semantic::Judgment judgment;
    judgment.kind = semantic::JudgmentKind::GenericRelation;
    judgment.context_id = fact.context_id;
    judgment.regime = fact.regime;
    judgment.relation_name = std::string("layer23.property.") + to_string(fact.property);
    judgment.operands.push_back(semantic::Expression::operator_reference(fact.operator_id));
    if (!fact.related_operator.empty()) judgment.operands.push_back(semantic::Expression::operator_reference(fact.related_operator));
    judgment.status = fact.fact_kind == RichFactKind::DerivedProperty ? semantic::EpistemicStatus::StructuralDerivation :
                         (fact.fact_kind == RichFactKind::DeclaredPropertyFact ? semantic::EpistemicStatus::Observation : semantic::EpistemicStatus::Unresolved);
    judgment.provenance = fact.provenance;
    judgment.refresh_id();
    result.add_fact(std::move(judgment));
  }
  result.refresh_id();
  return result;
}

void RichTheory::refresh_metrics() {
  metrics.spaces_total = spaces.size();
  metrics.structured_space_property_facts = 0;
  for (const auto& [_, space] : spaces) metrics.structured_space_property_facts += space.properties.size();
  metrics.structured_space_relations = space_relations.size();
  metrics.structured_operator_property_facts = operator_properties.size();
  metrics.structured_rule_schemas = rule_schemas.size();
  metrics.fully_structured_facts = metrics.structured_space_property_facts + metrics.structured_space_relations +
                                   metrics.structured_operator_property_facts + metrics.structured_rule_schemas;
  metrics.open_property_candidates = 0;
  for (const auto& fact : operator_properties) if (fact.fact_kind == RichFactKind::OpenPropertyCandidate) ++metrics.open_property_candidates;
  metrics.declared_space_relations = metrics.derived_space_relations = metrics.open_space_relations = metrics.unknown_space_relations = 0;
  for (const auto& relation : space_relations) {
    if (relation.fact_kind == RichFactKind::DeclaredPropertyFact) ++metrics.declared_space_relations;
    else if (relation.fact_kind == RichFactKind::DerivedProperty) ++metrics.derived_space_relations;
    else if (relation.fact_kind == RichFactKind::OpenPropertyCandidate) ++metrics.open_space_relations;
    else ++metrics.unknown_space_relations;
  }
  metrics.declared_operator_properties = metrics.derived_operator_properties = metrics.open_operator_properties = metrics.unknown_operator_properties = 0;
  for (const auto& fact : operator_properties) {
    if (fact.fact_kind == RichFactKind::DeclaredPropertyFact) ++metrics.declared_operator_properties;
    else if (fact.fact_kind == RichFactKind::DerivedProperty) ++metrics.derived_operator_properties;
    else if (fact.fact_kind == RichFactKind::OpenPropertyCandidate) ++metrics.open_operator_properties;
    else ++metrics.unknown_operator_properties;
  }
}

void RichTheory::refresh_id() { semantic_theory.refresh_id(); }
std::string RichTheory::canonical() const {
  std::vector<std::string> space_values;
  for (const auto& [_, space] : spaces) space_values.push_back(space.canonical());
  return list("rich_theory", {semantic_theory.canonical(), list("spaces", space_values, true),
                               list("space_relations", canonical_values(space_relations, [](const auto& value) { return value.canonical(); }), true),
                               list("operator_properties", canonical_values(operator_properties, [](const auto& value) { return value.canonical(); }), true),
                               list("rules", canonical_values(rule_schemas, [](const auto& value) { return value.canonical(); }), true), metrics.canonical()});
}

std::string RichMigrationReport::canonical() const {
  return list("rich_migration", {std::to_string(atlas_facts_before_layer23), std::to_string(pre_layer23_fully_structured),
                                  std::to_string(newly_structured), std::to_string(fully_structured), std::to_string(remaining_partial),
                                  std::to_string(unsupported), std::to_string(migrated_space_facts), std::to_string(migrated_space_relations),
                                  std::to_string(migrated_operator_properties), list("new", examples_newly_structured, true),
                                  list("partial", examples_partial, true), list("rejected", examples_rejected, true)});
}
