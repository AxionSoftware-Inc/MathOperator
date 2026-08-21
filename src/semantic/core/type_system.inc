TypeCheckResult type_check(const ExpressionPtr& expression, const Theory& theory, const Context& context) {
  if (!expression) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "null expression"};
  switch (expression->kind) {
    case ExpressionKind::VariableReference: {
      const auto* variable = context.find_variable(expression->reference_id);
      if (!variable) return {TypeCheckStatus::Unknown, TypeRef::unknown(), "variable is not in context"};
      return variable->type.is_unknown() ? TypeCheckResult{TypeCheckStatus::Unknown, TypeRef::unknown(), "variable type is unknown"}
                                         : TypeCheckResult{TypeCheckStatus::Valid, variable->type, {}};
    }
    case ExpressionKind::SymbolReference: {
      const auto* symbol = theory.find_symbol(expression->reference_id);
      if (!symbol) return {TypeCheckStatus::Unknown, TypeRef::unknown(), "symbol is unknown"};
      return symbol->type.is_unknown() ? TypeCheckResult{TypeCheckStatus::Unknown, TypeRef::unknown(), "symbol type is unknown"}
                                       : TypeCheckResult{TypeCheckStatus::Valid, symbol->type, {}};
    }
    case ExpressionKind::OperatorReference:
    case ExpressionKind::IndexedOperatorReference:
    case ExpressionKind::ParameterizedOperatorReference: {
      const auto operation = operator_type(expression, theory);
      if (operation.status != TypeCheckStatus::Valid)
        return {operation.status, TypeRef::unknown(), operation.reason};
      return {TypeCheckStatus::Valid, TypeRef::operator_type(operation.domain, operation.codomain), {}};
    }
    case ExpressionKind::OperatorApplication: {
      if (expression->children.size() != 2) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "application requires two children"};
      const auto operation = operator_type(expression->children[0], theory);
      const auto argument = type_check(expression->children[1], theory, context);
      if (operation.status != TypeCheckStatus::Valid || argument.status != TypeCheckStatus::Valid) {
        const auto status = operation.status == TypeCheckStatus::Invalid || argument.status == TypeCheckStatus::Invalid
                                ? TypeCheckStatus::Invalid
                                : TypeCheckStatus::Unknown;
        return {status, TypeRef::unknown(), "application type is unresolved"};
      }
      if (operation.domain != argument.type)
        return {TypeCheckStatus::Invalid, TypeRef::unknown(), "application argument does not inhabit operator domain"};
      return {TypeCheckStatus::Valid, operation.codomain, {}};
    }
    case ExpressionKind::Composition: {
      const auto operation = operator_type(expression, theory);
      if (operation.status != TypeCheckStatus::Valid)
        return {operation.status, TypeRef::unknown(), operation.reason};
      return {TypeCheckStatus::Valid, TypeRef::operator_type(operation.domain, operation.codomain), {}};
    }
    case ExpressionKind::Addition: {
      if (expression->children.size() != 2) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "addition requires two children"};
      const auto left = type_check(expression->children[0], theory, context);
      const auto right = type_check(expression->children[1], theory, context);
      if (left.status != TypeCheckStatus::Valid || right.status != TypeCheckStatus::Valid)
        return {left.status == TypeCheckStatus::Invalid || right.status == TypeCheckStatus::Invalid ? TypeCheckStatus::Invalid : TypeCheckStatus::Unknown,
                TypeRef::unknown(), "addition type is unresolved"};
      if (left.type != right.type) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "addition operands have different types"};
      return left;
    }
    case ExpressionKind::ScalarMultiplication:
      if (expression->children.size() != 1) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "scalar multiplication requires one child"};
      return type_check(expression->children[0], theory, context);
    case ExpressionKind::DirectSum: {
      if (expression->children.size() != 2) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "direct sum requires two children"};
      const auto left = type_check(expression->children[0], theory, context);
      const auto right = type_check(expression->children[1], theory, context);
      if (left.status != TypeCheckStatus::Valid || right.status != TypeCheckStatus::Valid)
        return {left.status == TypeCheckStatus::Invalid || right.status == TypeCheckStatus::Invalid ? TypeCheckStatus::Invalid : TypeCheckStatus::Unknown,
                TypeRef::unknown(), "direct sum type is unresolved"};
      return {TypeCheckStatus::Valid, TypeRef::indexed("DirectSum", {TypeArgument::literal(left.type.canonical()), TypeArgument::literal(right.type.canonical())}), {}};
    }
    case ExpressionKind::Adjoint:
    case ExpressionKind::InverseCandidate: {
      if (expression->children.size() != 1) return {TypeCheckStatus::Invalid, TypeRef::unknown(), "adjoint requires one child"};
      const auto operation = operator_type(expression->children[0], theory);
      if (operation.status != TypeCheckStatus::Valid) return {operation.status, TypeRef::unknown(), operation.reason};
      return {TypeCheckStatus::Valid, TypeRef::operator_type(operation.codomain, operation.domain), {}};
    }
    case ExpressionKind::Commutator:
    case ExpressionKind::Conjugation: {
      const auto operation = operator_type(expression, theory);
      if (operation.status != TypeCheckStatus::Valid) return {operation.status, TypeRef::unknown(), operation.reason};
      return {TypeCheckStatus::Valid, TypeRef::operator_type(operation.domain, operation.codomain), {}};
    }
    case ExpressionKind::Literal:
      return expression->declared_type.is_unknown()
                 ? TypeCheckResult{TypeCheckStatus::Unknown, TypeRef::unknown(), "literal type is unknown"}
                 : TypeCheckResult{TypeCheckStatus::Valid, expression->declared_type, {}};
    case ExpressionKind::Zero:
    case ExpressionKind::Identity:
      if (expression->declared_type.is_unknown())
        return {TypeCheckStatus::Unknown, TypeRef::unknown(), "zero/identity type is unknown"};
      if (expression->declared_type.constructor == "Operator") return {TypeCheckStatus::Valid, expression->declared_type, {}};
      return {TypeCheckStatus::Valid, TypeRef::operator_type(expression->declared_type, expression->declared_type), {}};
  }
  return {TypeCheckStatus::Unknown, TypeRef::unknown(), "unsupported expression kind"};
}

TypeCheckResult type_check(const ExpressionPtr& expression, const Theory& theory) {
  Context empty;
  empty.refresh_id();
  return type_check(expression, theory, empty);
}

RewriteSafetyResult rewrite_safety(const Judgment& judgment, const Theory& theory, const Context& context) {
  if (judgment.kind != JudgmentKind::Equality)
    return {RewriteSafety::Rejected, "only an Equality judgment may enter equality rewrite closure"};
  if (judgment.operands.size() != 2)
    return {RewriteSafety::Rejected, "equality requires exactly two operands"};
  if (!judgment.context_id.empty() && judgment.context_id != context.id)
    return {RewriteSafety::Rejected, "judgment context does not match supplied context"};
  const auto regime = context.active_regime.compare(judgment.regime);
  if (regime == RegimeCompatibility::Incompatible)
    return {RewriteSafety::Rejected, "judgment validity regime is incompatible with context"};
  if (regime == RegimeCompatibility::Unknown)
    return {RewriteSafety::Unknown, "judgment/context regime overlap is unknown"};
  const auto left = type_check(judgment.operands[0], theory, context);
  const auto right = type_check(judgment.operands[1], theory, context);
  if (left.status == TypeCheckStatus::Invalid || right.status == TypeCheckStatus::Invalid)
    return {RewriteSafety::Rejected, "equality operand is ill-typed"};
  if (left.status == TypeCheckStatus::Unknown || right.status == TypeCheckStatus::Unknown)
    return {RewriteSafety::Unknown, "equality operand type is unknown"};
  if (left.type != right.type)
    return {RewriteSafety::Rejected, "equality operands have different types"};
  const auto side_conditions = context.satisfies(judgment.side_conditions);
  if (side_conditions == RegimeCompatibility::Incompatible)
    return {RewriteSafety::Rejected, "equality side conditions are not satisfied"};
  if (side_conditions == RegimeCompatibility::Unknown)
    return {RewriteSafety::Unknown, "equality side conditions are unresolved"};
  if (judgment.rewrite_direction == RewriteDirection::None)
    return {RewriteSafety::Rejected, "rewrite orientation is not explicit"};
  if (!is_trusted_status(judgment.status) && !has_machine_equality_evidence(judgment))
    return {RewriteSafety::Rejected, "judgment evidence is not trusted for rewriting"};
  return {RewriteSafety::Allowed, "typed, regime-compatible, evidence-backed equality"};
}

ConflictResult classify_conflict(const Judgment& left, const Context& left_context,
                                 const Judgment& right, const Context& right_context,
                                 const Theory& theory) {
  if (left.kind != JudgmentKind::Equality || right.kind != JudgmentKind::Equality ||
      left.operands.size() != 2 || right.operands.size() != 2)
    return {ConflictStatus::Incomparable, "only aligned equality judgments are comparable for this conservative check"};
  const auto left_regime = left_context.active_regime.compare(left.regime);
  const auto right_regime = right_context.active_regime.compare(right.regime);
  if (left_regime == RegimeCompatibility::Incompatible || right_regime == RegimeCompatibility::Incompatible)
    return {ConflictStatus::DisjointRegimes, "judgment regime is incompatible with its context"};
  if (left_regime == RegimeCompatibility::Unknown || right_regime == RegimeCompatibility::Unknown)
    return {ConflictStatus::Unknown, "judgment/context regime overlap is unknown"};
  const auto regime = left_context.active_regime.compare(right_context.active_regime);
  const auto judgment_regime = left.regime.compare(right.regime);
  if (regime == RegimeCompatibility::Incompatible || judgment_regime == RegimeCompatibility::Incompatible)
    return {ConflictStatus::DisjointRegimes, "contexts have clearly incompatible active regimes"};
  if (regime == RegimeCompatibility::Unknown || judgment_regime == RegimeCompatibility::Unknown)
    return {ConflictStatus::Unknown, "context/regime overlap is unknown"};
  const auto left_types = type_check(left.operands[0], theory, left_context);
  const auto right_types = type_check(right.operands[0], theory, right_context);
  if (left_types.status != TypeCheckStatus::Valid || right_types.status != TypeCheckStatus::Valid)
    return {ConflictStatus::Unknown, "comparison term typing is unresolved"};
  if (left_types.type != right_types.type)
    return {ConflictStatus::Incomparable, "left-hand terms do not have the same type"};
  const auto left_canonical = left.canonical();
  const auto right_canonical = right.canonical();
  if (left_canonical == right_canonical) return {ConflictStatus::NoContradiction, "judgments are the same proposition"};
  return {ConflictStatus::PotentialConflict,
          "different equality conclusions are not a contradiction without an explicit incompatible proposition"};
}
