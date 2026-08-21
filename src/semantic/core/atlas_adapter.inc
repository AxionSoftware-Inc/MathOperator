TheoryMigration AtlasTheoryAdapter::migrate(const atlas::Atlas& source) const {
  TheoryMigration result;
  result.theory.version = "atlas-semantic-core-v1";
  result.theory.provenance = "legacy-atlas-adapter";
  for (const auto& space : source.spaces()) {
    SpaceDeclaration migrated{space.id, space.name, space.dimension, space.grade, space.continuous, space.discrete,
                              space.geometry_regime, space.regularity};
    result.theory.add_space(std::move(migrated));
  }
  for (const auto* op : source.all()) {
    OperatorDeclaration migrated;
    migrated.id = op->id;
    migrated.name = op->name;
    migrated.domain = TypeRef::named(op->signature.domain.id);
    migrated.codomain = TypeRef::named(op->signature.codomain.id);
    migrated.provenance = "atlas:" + op->id;
    result.theory.add_operator(std::move(migrated));
  }
  result.report.identity_count = source.identities().size();
  for (const auto& identity : source.identities()) {
    MigrationClass structure = MigrationClass::Unsupported;
    std::string reason;
    const auto left = migrate_expression(identity.left);
    const auto right = migrate_expression(identity.right);
    if (!left || !right) {
      structure = identity.left || identity.right ? MigrationClass::LegacyUnparsed : MigrationClass::Unsupported;
      reason = "legacy expression cannot be represented by the Layer-15 term subset";
    } else {
      Judgment judgment;
      judgment.context_id = "legacy-atlas-context";
      judgment.regime.refresh_id();
      judgment.operands = {*left, *right};
      judgment.provenance = provenance_from_atlas(identity.id, identity.name);
      judgment.status = migrated_status(identity.verification);
      Evidence evidence;
      evidence.type = identity.executable_equality ? "machine_executable_equality" : "legacy_semantic_statement";
      evidence.checker = "atlas-adapter";
      evidence.version = "1";
      evidence.result = identity.executable_equality ? "executable" : "non_executable";
      evidence.refresh_id();
      judgment.evidence.push_back(std::move(evidence));
      if (identity.executable_equality) {
        judgment.kind = JudgmentKind::Equality;
        judgment.rewrite_direction = RewriteDirection::Both;
        structure = MigrationClass::FullyStructured;
        ++result.report.equality_judgments;
        reason = "complete equality AST migrated";
      } else {
        judgment.kind = JudgmentKind::GenericRelation;
        judgment.relation_name = "legacy_identity";
        judgment.legacy_payload = identity.name;
        structure = MigrationClass::PartiallyStructured;
        ++result.report.semantic_judgments;
        reason = "semantic statement preserved as non-rewriteable generic relation";
      }
      judgment.refresh_id();
      result.theory.add_fact(std::move(judgment));
      record_migration(result.report, structure, identity.id, result.theory.facts.back().id, reason);
      continue;
    }
    record_migration(result.report, structure, identity.id, {}, reason);
  }
  for (const auto* op : source.all()) {
    for (const auto& relation : op->relations) {
      ++result.report.relation_count;
      Judgment judgment;
      judgment.kind = JudgmentKind::GenericRelation;
      judgment.context_id = "legacy-atlas-context";
      judgment.relation_name = atlas::to_string(relation.kind);
      judgment.operands = {Expression::operator_reference(op->id), Expression::operator_reference(relation.target_id)};
      judgment.legacy_payload = relation.condition;
      judgment.regime.refresh_id();
      judgment.status = EpistemicStatus::Observation;
      judgment.provenance = provenance_from_atlas(op->id + "|" + atlas::to_string(relation.kind) + "|" + relation.target_id,
                                                  relation.evidence);
      judgment.refresh_id();
      result.theory.add_fact(std::move(judgment));
      record_migration(result.report, MigrationClass::PartiallyStructured,
                       op->id + "|" + atlas::to_string(relation.kind) + "|" + relation.target_id,
                       result.theory.facts.back().id, "relation preserved as generic non-equality judgment");
    }
  }
  result.theory.refresh_id();
  return result;
}
