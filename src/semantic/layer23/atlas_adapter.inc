// Layer 23 Atlas-to-rich-theory migration implementation.
RichTheoryMigration RichTheoryAdapter::migrate(const atlas::Atlas& atlas) const {
  RichTheoryMigration result;
  const auto migrated = semantic::AtlasTheoryAdapter{}.migrate(atlas);
  result.theory.semantic_theory = migrated.theory;
  result.report.atlas_facts_before_layer23 = atlas.identities().size();
  for (const auto* operation : atlas.all()) result.report.atlas_facts_before_layer23 += operation->relations.size();
  result.report.pre_layer23_fully_structured = migrated.report.fully_structured;
  result.report.remaining_partial = migrated.report.partially_structured;
  result.report.unsupported = migrated.report.unsupported + migrated.report.legacy_unparsed;

  for (const auto& source : atlas.spaces()) {
    RichSpace space;
    space.id = source.id;
    space.name = source.name;
    space.dimension = source.dimension;
    space.grade = source.grade;
    space.provenance = "atlas-space:" + source.id;
    space.explicitly_declared = source.dimension_explicit || source.grade_explicit || source.scalar_field_explicit ||
                                source.metric_explicit || source.orientation_explicit || source.boundary_explicit ||
                                source.continuous_explicit || source.discrete_explicit || source.geometry_explicit;
    if (source.dimension_explicit) space.properties.insert(source.dimension >= 0 ? SpaceProperty::FiniteDimensional : SpaceProperty::InfiniteDimensional);
    if (source.grade_explicit) {
      space.properties.insert(SpaceProperty::GradedSpace);
      space.properties.insert(SpaceProperty::IndexedSpace);
    }
    if (source.scalar_field_explicit)
      space.properties.insert(source.scalar_field == atlas::ScalarField::Complex ? SpaceProperty::ComplexScalarField : SpaceProperty::RealScalarField);
    // A metric is retained as explicit metadata, but is not silently promoted
    // to an inner product: the Atlas field does not state the required algebra.
    if (source.metric_explicit) result.report.examples_partial.push_back(source.id + ": metric retained without inner-product promotion");
    result.theory.add_space(std::move(space));
  }

  for (const auto* operation : atlas.all()) {
    if (operation->signature.linear_explicit) {
      add_property_fact(result.theory, operation->id, OperatorProperty::Linear, RichFactKind::DeclaredPropertyFact,
                        "explicit operator signature linear=true");
      ++result.report.migrated_operator_properties;
      result.report.examples_newly_structured.push_back(operation->id + ":linear");
    }
    if (operation->signature.continuous_explicit)
      add_property_fact(result.theory, operation->id, OperatorProperty::Continuous, RichFactKind::DeclaredPropertyFact,
                        "explicit operator signature continuous");
    if (operation->signature.local_explicit)
      add_property_fact(result.theory, operation->id, operation->signature.local ? OperatorProperty::Local : OperatorProperty::Nonlocal,
                        RichFactKind::DeclaredPropertyFact, "explicit operator signature local");
    for (const auto& relation : operation->relations) {
      if (relation.kind == atlas::RelationKind::Inclusion || relation.kind == atlas::RelationKind::InclusionInto ||
          relation.kind == atlas::RelationKind::Dual || relation.kind == atlas::RelationKind::RestrictsTo ||
          relation.kind == atlas::RelationKind::Extends) {
        if (result.theory.find_space(operation->id) && result.theory.find_space(relation.target_id)) {
          SpaceRelation structured;
          structured.kind = relation.kind == atlas::RelationKind::Dual ? SpaceRelationKind::DualOf :
                            relation.kind == atlas::RelationKind::RestrictsTo ? SpaceRelationKind::Restriction :
                            relation.kind == atlas::RelationKind::Extends ? SpaceRelationKind::Extension : SpaceRelationKind::Inclusion;
          structured.left = operation->id;
          structured.right = relation.target_id;
          structured.condition = relation.condition;
          structured.provenance.entries.push_back({operation->id, "atlas-relation", "layer23-v3", "explicit structured space relation"});
          structured.refresh_id();
          result.theory.add_space_relation(std::move(structured));
          ++result.report.migrated_space_relations;
        } else {
          result.report.examples_partial.push_back(operation->id + "|inclusion|" + relation.target_id + ": endpoints are not both spaces");
        }
      } else if (relation.kind == atlas::RelationKind::CommutesWith) {
        add_property_fact(result.theory, operation->id, OperatorProperty::CommutesWith, RichFactKind::DeclaredPropertyFact,
                          "explicit commutes_with relation", relation.target_id);
      } else if (relation.kind == atlas::RelationKind::InverseOf) {
        add_property_fact(result.theory, operation->id, OperatorProperty::Invertible, RichFactKind::DeclaredPropertyFact,
                          "explicit inverse_of relation", relation.target_id);
      } else if (relation.kind == atlas::RelationKind::AnalogueOf || relation.kind == atlas::RelationKind::RelatedTo ||
                 relation.kind == atlas::RelationKind::ContinuousAnalog || relation.kind == atlas::RelationKind::DiscreteAnalog ||
                 relation.kind == atlas::RelationKind::TransformCorrespondence) {
        ++result.report.remaining_partial;
        result.report.examples_partial.push_back(operation->id + "|" + atlas::to_string(relation.kind) + "|" + relation.target_id + ": bridge retained as non-proof relation");
      }
    }
  }

  result.theory.rule_schemas = RichSemanticEngine{}.trusted_rule_catalog();
  for (auto& rule : result.theory.rule_schemas) rule.refresh_id();
  result.theory.refresh_metrics();
  result.report.migrated_space_facts = result.theory.metrics.structured_space_property_facts;
  result.report.migrated_operator_properties = result.theory.metrics.structured_operator_property_facts;
  result.report.newly_structured = result.report.migrated_space_facts + result.report.migrated_space_relations + result.report.migrated_operator_properties;
  result.report.fully_structured = result.report.pre_layer23_fully_structured + result.report.newly_structured;
  result.report.examples_rejected.push_back("analogy/correspondence facts: not promoted to equality, inclusion, or transport law");
  result.report.examples_rejected.push_back("partial semantic statements without explicit AST/evidence: not promoted");
  result.theory.semantic_theory.refresh_id();
  return result;
}
