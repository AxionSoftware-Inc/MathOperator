std::string token(std::string_view value) {
  return std::to_string(value.size()) + ":" + std::string(value);
}

std::string list(std::string_view tag, std::vector<std::string> values, bool sort_values = false) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

template <typename T, typename F>
std::vector<std::string> canonical_values(const std::vector<T>& values, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  if (sort_values) std::sort(result.begin(), result.end());
  return result;
}

bool is_trusted_status(EpistemicStatus status) {
  return status == EpistemicStatus::StructuralDerivation ||
         status == EpistemicStatus::SymbolicVerification ||
         status == EpistemicStatus::FormalVerification;
}

bool has_machine_equality_evidence(const Judgment& judgment) {
  return std::any_of(judgment.evidence.begin(), judgment.evidence.end(), [](const auto& evidence) {
    return evidence.type == "machine_executable_equality" || evidence.type == "type_checked" ||
           evidence.type == "symbolic_derivation" || evidence.type == "formal_certificate";
  });
}

struct OperatorTypeResult {
  TypeCheckStatus status{TypeCheckStatus::Unknown};
  TypeRef domain{TypeRef::unknown()};
  TypeRef codomain{TypeRef::unknown()};
  std::string reason;
};

OperatorTypeResult operator_type(const ExpressionPtr& expression, const Theory& theory);

std::optional<IndexTerm> binding_for(const std::map<std::string, IndexTerm>& bindings,
                                     const std::string& name) {
  const auto found = bindings.find(name);
  if (found == bindings.end()) return std::nullopt;
  return found->second;
}

TypeRef instantiate(const TypeRef& pattern, const std::map<std::string, IndexTerm>& bindings) {
  if (pattern.is_unknown()) return TypeRef::unknown();
  TypeRef result = pattern;
  for (auto& argument : result.arguments) {
    if (argument.kind != TypeArgument::Kind::Index) continue;
    const auto bound = binding_for(bindings, argument.value);
    if (!bound) return TypeRef::unknown();
    argument.value = bound->value;
    argument.offset += bound->offset;
    argument.kind = TypeArgument::Kind::Index;
  }
  return result;
}

OperatorTypeResult operator_type(const ExpressionPtr& expression, const Theory& theory) {
  if (!expression) return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(), "null expression"};
  if (expression->kind == ExpressionKind::Composition && expression->children.size() == 2) {
    const auto outer = operator_type(expression->children[0], theory);
    const auto inner = operator_type(expression->children[1], theory);
    if (outer.status != TypeCheckStatus::Valid || inner.status != TypeCheckStatus::Valid) {
      const auto status = outer.status == TypeCheckStatus::Invalid || inner.status == TypeCheckStatus::Invalid
                              ? TypeCheckStatus::Invalid
                              : TypeCheckStatus::Unknown;
      return {status, TypeRef::unknown(), TypeRef::unknown(), "operator composition type is unresolved"};
    }
    if (outer.domain != inner.codomain)
      return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(),
              "outer operator domain does not match inner operator codomain"};
    return {TypeCheckStatus::Valid, inner.domain, outer.codomain, {}};
  }
  if (expression->kind == ExpressionKind::Adjoint ||
      expression->kind == ExpressionKind::InverseCandidate) {
    if (expression->children.size() != 1)
      return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(), "unary operator constructor requires one child"};
    const auto child = operator_type(expression->children[0], theory);
    if (child.status != TypeCheckStatus::Valid)
      return {child.status, TypeRef::unknown(), TypeRef::unknown(), "unary operator constructor type is unresolved"};
    return {TypeCheckStatus::Valid, child.codomain, child.domain, {}};
  }
  if (expression->kind == ExpressionKind::Commutator && expression->children.size() == 2) {
    const auto left = operator_type(expression->children[0], theory);
    const auto right = operator_type(expression->children[1], theory);
    if (left.status != TypeCheckStatus::Valid || right.status != TypeCheckStatus::Valid) {
      const auto status = left.status == TypeCheckStatus::Invalid || right.status == TypeCheckStatus::Invalid
                              ? TypeCheckStatus::Invalid : TypeCheckStatus::Unknown;
      return {status, TypeRef::unknown(), TypeRef::unknown(), "commutator operand type is unresolved"};
    }
    if (left.domain != left.codomain || right.domain != right.codomain ||
        left.domain != right.domain)
      return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(),
              "commutator requires compatible endomorphisms"};
    return {TypeCheckStatus::Valid, left.domain, left.codomain, {}};
  }
  if (expression->kind == ExpressionKind::Conjugation && expression->children.size() == 2) {
    const auto transform = operator_type(expression->children[0], theory);
    const auto operation = operator_type(expression->children[1], theory);
    if (transform.status != TypeCheckStatus::Valid || operation.status != TypeCheckStatus::Valid) {
      const auto status = transform.status == TypeCheckStatus::Invalid || operation.status == TypeCheckStatus::Invalid
                              ? TypeCheckStatus::Invalid : TypeCheckStatus::Unknown;
      return {status, TypeRef::unknown(), TypeRef::unknown(), "conjugation operand type is unresolved"};
    }
    if (transform.codomain != operation.domain || operation.domain != operation.codomain)
      return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(),
              "conjugation requires an endomorphism on the transform target space"};
    return {TypeCheckStatus::Valid, transform.domain, transform.domain, {}};
  }
  if (expression->kind != ExpressionKind::OperatorReference &&
      expression->kind != ExpressionKind::IndexedOperatorReference &&
      expression->kind != ExpressionKind::ParameterizedOperatorReference) {
    return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(), "expression is not an operator"};
  }
  const auto* declaration = theory.find_operator(expression->reference_id);
  if (!declaration) return {TypeCheckStatus::Unknown, TypeRef::unknown(), TypeRef::unknown(), "operator is unknown"};
  if (declaration->indexed()) {
    if (expression->indices.size() != declaration->index_parameters.size())
      return {TypeCheckStatus::Unknown, TypeRef::unknown(), TypeRef::unknown(), "indexed operator requires explicit indices"};
  } else if (!expression->indices.empty()) {
    return {TypeCheckStatus::Invalid, TypeRef::unknown(), TypeRef::unknown(), "non-indexed operator has indices"};
  }
  if (!declaration->parameter_names.empty() &&
      expression->kind == ExpressionKind::ParameterizedOperatorReference &&
      expression->parameters.size() != declaration->parameter_names.size()) {
    return {TypeCheckStatus::Unknown, TypeRef::unknown(), TypeRef::unknown(), "parameterized operator has incomplete parameters"};
  }
  std::map<std::string, IndexTerm> bindings;
  for (size_t index = 0; index < declaration->index_parameters.size(); ++index)
    bindings.emplace(declaration->index_parameters[index], expression->indices[index]);
  const auto domain = instantiate(declaration->domain, bindings);
  const auto codomain = instantiate(declaration->codomain, bindings);
  if (domain.is_unknown() || codomain.is_unknown())
    return {TypeCheckStatus::Unknown, TypeRef::unknown(), TypeRef::unknown(), "indexed type pattern is unresolved"};
  return {TypeCheckStatus::Valid, domain, codomain, {}};
}

std::optional<ExpressionPtr> migrate_expression(const atlas::ExpressionPtr& expression) {
  if (!expression) return std::nullopt;
  using Legacy = atlas::Expression;
  switch (expression->kind) {
    case Legacy::Kind::OperatorReference:
      return Expression::operator_reference(expression->value);
    case Legacy::Kind::Composition:
      if (expression->children.size() != 2) return std::nullopt;
      {
        const auto outer = migrate_expression(expression->children[0]);
        const auto inner = migrate_expression(expression->children[1]);
        if (!outer || !inner) return std::nullopt;
        return Expression::composition(*outer, *inner);
      }
    case Legacy::Kind::Addition:
      if (expression->children.size() != 2) return std::nullopt;
      {
        const auto left = migrate_expression(expression->children[0]);
        const auto right = migrate_expression(expression->children[1]);
        if (!left || !right) return std::nullopt;
        return Expression::addition(*left, *right);
      }
    case Legacy::Kind::ScalarMultiplication:
      if (expression->children.size() != 1) return std::nullopt;
      {
        const auto child = migrate_expression(expression->children[0]);
        if (!child) return std::nullopt;
        return Expression::scalar_multiplication(expression->value, *child);
      }
    case Legacy::Kind::ZeroOperator:
      return Expression::zero(TypeRef::unknown());
    case Legacy::Kind::IdentityOperator:
      return Expression::identity(TypeRef::unknown());
    case Legacy::Kind::DirectSum:
      if (expression->children.size() != 2) return std::nullopt;
      {
        const auto left = migrate_expression(expression->children[0]);
        const auto right = migrate_expression(expression->children[1]);
        if (!left || !right) return std::nullopt;
        return Expression::direct_sum(*left, *right);
      }
    case Legacy::Kind::Adjoint:
      if (expression->children.size() != 1) return std::nullopt;
      {
        const auto child = migrate_expression(expression->children[0]);
        if (!child) return std::nullopt;
        return Expression::adjoint(*child);
      }
    case Legacy::Kind::Equality:
      return std::nullopt;
    case Legacy::Kind::Projection:
    case Legacy::Kind::Inclusion:
    case Legacy::Kind::ParameterReference:
      return std::nullopt;
  }
  return std::nullopt;
}

EpistemicStatus migrated_status(atlas::VerificationStatus status) {
  switch (status) {
    case atlas::VerificationStatus::SymbolicallyVerified: return EpistemicStatus::SymbolicVerification;
    case atlas::VerificationStatus::FormallyVerified: return EpistemicStatus::FormalVerification;
    case atlas::VerificationStatus::NumericallyVerified: return EpistemicStatus::NumericalSupport;
    case atlas::VerificationStatus::PartiallyVerified: return EpistemicStatus::StructuralDerivation;
    case atlas::VerificationStatus::Proposed: return EpistemicStatus::Observation;
  }
  return EpistemicStatus::Unresolved;
}

Provenance provenance_from_atlas(const std::string& source_id, const std::string& detail) {
  return {{{source_id, "atlas", "current", detail}}};
}

void record_migration(MigrationReport& report, MigrationClass structure, const std::string& source_id,
                      const SemanticId& judgment_id, const std::string& reason) {
  switch (structure) {
    case MigrationClass::FullyStructured: ++report.fully_structured; break;
    case MigrationClass::PartiallyStructured: ++report.partially_structured; break;
    case MigrationClass::LegacyUnparsed: ++report.legacy_unparsed; break;
    case MigrationClass::Unsupported: ++report.unsupported; break;
  }
  report.records.push_back({source_id, structure, judgment_id, reason});
}
