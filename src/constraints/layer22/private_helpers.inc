// Layer 22 private type, schema, and constraint helpers.
namespace {

using namespace semantic;
using generation::ConstructorFamily;
using generation::ConstructorSchema;
using reasoning::Problem;

std::string token(const std::string& value) {
  return std::to_string(value.size()) + ":" + value;
}

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = false) {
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

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const auto character : value) {
    switch (character) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << character; break;
    }
  }
  return out.str();
}

std::string expression_key(const ExpressionPtr& expression) {
  return expression ? expression->canonical() : "null";
}

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

TypeRef named_operator(const std::string& domain, const std::string& codomain) {
  return TypeRef::operator_type(TypeRef::named(domain), TypeRef::named(codomain));
}

std::string type_domain(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return type.arguments[0].value;
}

std::string type_codomain(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return type.arguments[1].value;
}

void add_assumption(Context& context, Constraint constraint) {
  Assumption assumption;
  assumption.predicate = "layer22.controlled-structure";
  assumption.constraint = std::move(constraint);
  assumption.structure = MigrationClass::FullyStructured;
  assumption.refresh_id();
  context.assumptions.push_back(std::move(assumption));
  context.refresh_id();
}

Theory controlled_theory(const std::string& version,
                         const std::vector<std::tuple<std::string, TypeRef, TypeRef>>& operators) {
  Theory theory;
  theory.version = version;
  theory.provenance = "layer22-controlled-fixture";
  for (const auto& [id, domain, codomain] : operators) {
    OperatorDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.domain = domain;
    declaration.codomain = codomain;
    declaration.provenance = "layer22-controlled-fixture";
    theory.add_operator(std::move(declaration));
  }
  theory.refresh_id();
  return theory;
}

Problem base_problem(Theory theory, Context context, const TypeRef& target_type) {
  VariableDeclaration variable;
  variable.id = "var.layer22.goal";
  variable.name = "goal";
  variable.type = target_type;
  context.variables.push_back(variable);
  context.refresh_id();

  Judgment target;
  target.kind = JudgmentKind::Definedness;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.operands = {Expression::variable(variable.id, target_type)};
  target.status = EpistemicStatus::StructuralCandidate;
  target.provenance.entries.push_back({"layer22-problem", "machine-readable-target", "layer22-v1", "fixture-independent target"});
  target.refresh_id();

  Problem problem;
  problem.theory = std::move(theory);
  problem.context = std::move(context);
  problem.target = std::move(target);
  problem.scope.quotient_scope.theory_id = problem.theory.id;
  problem.scope.quotient_scope.theory_version = problem.theory.version;
  problem.scope.quotient_scope.grammar_id = "layer22-constraint-constructor-grammar-v1";
  problem.scope.quotient_scope.allowed_construction_kinds = {"constructor", "composition", "indexed"};
  problem.scope.quotient_scope.max_depth = 1;
  problem.scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  problem.scope.quotient_scope.context_id = problem.context.id;
  problem.scope.quotient_scope.regime = problem.context.active_regime;
  problem.scope.quotient_scope.deterministic_seed = 22;
  problem.scope.forward_grammar_id = "layer22-constraint-constructor-grammar-v1";
  problem.scope.backward_rule_set_id = "layer22-backward-constraint-rules-v1";
  problem.scope.max_forward_depth = 1;
  problem.scope.max_backward_depth = 2;
  problem.scope.deterministic_seed = 22;
  problem.scope.refresh_id();
  problem.refresh_id();
  return problem;
}

ExpressionPtr goal_variable(const Problem& problem) {
  if (!problem.target.operands.empty()) return problem.target.operands.front();
  return nullptr;
}

void set_target(Problem& problem, JudgmentKind kind, std::string relation_name,
                std::vector<ExpressionPtr> operands) {
  problem.target.kind = kind;
  problem.target.relation_name = std::move(relation_name);
  problem.target.operands = std::move(operands);
  problem.target.refresh_id();
  problem.refresh_id();
}

SemanticConstraint target_type_constraint(const Problem& problem) {
  SemanticConstraint requirement;
  requirement.kind = RequirementKind::RequiredType;
  requirement.strength = ConstraintStrength::HardConstraint;
  requirement.origin = ConstraintOrigin::TargetJudgment;
  requirement.key = "target.type";
  requirement.required_type = goal_variable(problem) ? goal_variable(problem)->declared_type : TypeRef::unknown();
  requirement.value = requirement.required_type.canonical();
  requirement.provenance.entries.push_back({problem.target.id, "target-judgment", "layer22-v1", "required output type"});
  requirement.refresh_id();
  return requirement;
}

SemanticConstraint property_constraint(const Problem& problem, RequirementKind kind,
                                      std::string key, ConstraintStrength strength) {
  SemanticConstraint requirement;
  requirement.kind = kind;
  requirement.strength = strength;
  requirement.origin = ConstraintOrigin::TargetJudgment;
  requirement.key = std::move(key);
  requirement.value = requirement.key;
  requirement.has_judgment = true;
  requirement.judgment = problem.target;
  requirement.provenance.entries.push_back({problem.target.id, "target-judgment", "layer22-v1", requirement.key});
  requirement.refresh_id();
  return requirement;
}

bool is_type_match(const TypeCheckResult& type, const TypeRef& target) {
  return type.status == TypeCheckStatus::Valid && !target.is_unknown() && type.type == target;
}

std::string property_key(const ConstraintSet& set) {
  for (const auto& requirement : set.constraints)
    if (requirement.kind != RequirementKind::RequiredType && requirement.kind != RequirementKind::Definedness)
      return requirement.key;
  return {};
}

const SemanticConstraint* find_requirement(const ConstraintSet& set, RequirementKind kind) {
  const auto found = std::find_if(set.constraints.begin(), set.constraints.end(),
                                  [&](const auto& item) { return item.kind == kind; });
  return found == set.constraints.end() ? nullptr : &*found;
}

const SemanticConstraint* find_property(const ConstraintSet& set, const std::string& key) {
  const auto found = std::find_if(set.constraints.begin(), set.constraints.end(),
                                  [&](const auto& item) { return item.key == key; });
  return found == set.constraints.end() ? nullptr : &*found;
}

bool same_expression(const ExpressionPtr& left, const ExpressionPtr& right) {
  return expression_key(left) == expression_key(right);
}

std::vector<ProofObligation> make_open_obligations(const ConstraintCandidate& candidate,
                                                    const ConstraintSet& set,
                                                    const Context& context,
                                                    const ValidityRegime& regime) {
  std::vector<ProofObligation> result;
  auto add = [&](const std::string& label, const std::string& reason, const SemanticConstraint* requirement) {
    ProofObligation obligation;
    obligation.label = label;
    obligation.context = context;
    obligation.regime = regime;
    obligation.reason = reason;
    obligation.required_evidence = "SYMBOLIC";
    if (requirement && requirement->has_judgment) obligation.target = requirement->judgment;
    else {
      obligation.target.kind = JudgmentKind::GenericRelation;
      obligation.target.context_id = context.id;
      obligation.target.regime = regime;
      obligation.target.relation_name = label;
      obligation.target.legacy_payload = reason;
      obligation.target.operands = {candidate.expression};
      obligation.target.status = EpistemicStatus::StructuralCandidate;
      obligation.target.provenance.entries.push_back({"layer22", "constraint-obligation", "layer22-v1", label});
      obligation.target.refresh_id();
    }
    obligation.origin_id = candidate.id;
    obligation.provenance.entries.push_back({"layer22", "constraint-obligation", "layer22-v1", reason});
    obligation.refresh_id();
    result.push_back(std::move(obligation));
  };

  for (const auto& requirement : set.constraints) {
    if (requirement.strength != ConstraintStrength::OpenProofConstraint) continue;
    const auto observation = std::find_if(candidate.observations.begin(), candidate.observations.end(),
                                          [&](const auto& item) { return item.requirement_id == requirement.id; });
    if (observation == candidate.observations.end() || observation->status != ConstraintStatus::Unknown) continue;
    if (requirement.key == "inverse_law") {
      const auto direction = requirement.judgment.relation_name == "two_sided_inverse" ? "left" : requirement.judgment.relation_name;
      add("inverse." + direction + ".law", "inverse candidate form does not prove the requested inverse law", &requirement);
      if (requirement.judgment.relation_name == "two_sided_inverse")
        add("inverse.right.law", "two-sided inverse requires a separate right-inverse proof", &requirement);
    } else {
      add("constraint." + requirement.key, observation->reason, &requirement);
    }
  }

  if (candidate.expression) {
    if (candidate.expression->kind == ExpressionKind::Adjoint)
      add("adjoint.defining_identity", "adjoint constructor form does not discharge the defining adjoint identity", nullptr);
    if (candidate.expression->kind == ExpressionKind::InverseCandidate) {
      if (candidate.expression->literal_value == "LEFT_INVERSE")
        add("inverse.left.law", "inverse candidate form does not prove a left inverse law", nullptr);
      else if (candidate.expression->literal_value == "RIGHT_INVERSE")
        add("inverse.right.law", "inverse candidate form does not prove a right inverse law", nullptr);
      else {
        add("inverse.left.law", "two-sided inverse candidate form does not prove a left inverse law", nullptr);
        add("inverse.right.law", "two-sided inverse candidate form does not prove a right inverse law", nullptr);
      }
    }
    if (candidate.expression->kind == ExpressionKind::Commutator) {
      add("commutator.additive_structure", "commutator form requires represented additive/linear structure", nullptr);
      add("commutator.compositions_defined", "both ordered products require a proof of definedness", nullptr);
    }
    if (candidate.expression->kind == ExpressionKind::Conjugation) {
      add("conjugation.transform_invertibility", "conjugation form does not prove transform invertibility", nullptr);
      add("conjugation.transport", "property transport requires a trusted theory law", nullptr);
    }
  }
  return result;
}

std::string inverse_kind(const ConstructorSchema& schema) {
  if (schema.id.find("inverse.left") != std::string::npos) return "LEFT_INVERSE";
  if (schema.id.find("inverse.right") != std::string::npos) return "RIGHT_INVERSE";
  return "TWO_SIDED_INVERSE_CANDIDATE";
}

bool schema_family_allowed(const ConstructorSchema& schema, const ConstraintSet& set) {
  const auto key = property_key(set);
  if (key.empty()) return true;
  if (key == "adjoint_of") return schema.family == ConstructorFamily::Adjoint;
  if (key == "commutator_form") return schema.family == ConstructorFamily::Commutator;
  if (key == "conjugation_of") return schema.family == ConstructorFamily::Conjugation;
  if (key == "indexed_relationship") return schema.family == ConstructorFamily::Composition ||
                                                   schema.family == ConstructorFamily::IndexedInstantiation;
  if (key == "inverse_law") return schema.family == ConstructorFamily::InverseCandidate;
  return true;
}

std::string schema_family(const ConstructorSchema& schema) {
  return generation::to_string(schema.family);
}

std::vector<ExpressionPtr> primitive_expressions(const Theory& theory) {
  std::vector<ExpressionPtr> result;
  for (const auto& [id, declaration] : theory.operators) {
    if (!declaration.indexed()) {
      result.push_back(Expression::operator_reference(id));
      continue;
    }
    const auto parameter = declaration.index_parameters.front();
    for (const auto offset : {0, 1, 2})
      result.push_back(Expression::indexed_operator_reference(id, {IndexTerm{IndexTerm::Kind::Literal, parameter, offset}}));
  }
  return result;
}

std::vector<ConstructorSchema> goal_schemas(const ConstraintSet&) {
  std::vector<ConstructorSchema> result;
  for (auto schema : generation::ConstructorCatalog::default_schemas()) {
    if (!schema.usable_in_goal_directed_synthesis) continue;
    result.push_back(std::move(schema));
  }
  return result;
}

bool output_type_matches(const ConstructorFamily family, const std::vector<TypeCheckResult>& children,
                         const TypeRef& target, const std::string& inverse = {}) {
  if (target.is_unknown()) return true;
  if (family == ConstructorFamily::Composition && children.size() == 2 &&
      children[0].status == TypeCheckStatus::Valid && children[1].status == TypeCheckStatus::Valid)
    return true; // exact composition typing is discharged by type_check after construction
  if ((family == ConstructorFamily::Adjoint || family == ConstructorFamily::InverseCandidate) && children.size() == 1 &&
      children[0].status == TypeCheckStatus::Valid)
    return type_domain(children[0].type) == type_codomain(target) && type_codomain(children[0].type) == type_domain(target);
  if (family == ConstructorFamily::Commutator && children.size() == 2 &&
      children[0].status == TypeCheckStatus::Valid && children[1].status == TypeCheckStatus::Valid)
    return type_domain(target) == type_codomain(target) && children[0].type == target && children[1].type == target;
  if (family == ConstructorFamily::Conjugation && children.size() == 2 &&
      children[0].status == TypeCheckStatus::Valid && children[1].status == TypeCheckStatus::Valid)
    return type_domain(target) == type_codomain(target) && type_domain(children[0].type) == type_domain(target) &&
           type_domain(children[1].type) == type_codomain(children[0].type) &&
           type_codomain(children[1].type) == type_codomain(children[0].type);
  if (family == ConstructorFamily::IndexedInstantiation) return true;
  (void)inverse;
  return false;
}

ExpressionPtr construct_expression(const ConstructorSchema& schema, const std::vector<ExpressionPtr>& children) {
  switch (schema.family) {
    case ConstructorFamily::Composition:
      return children.size() == 2 ? Expression::composition(children[0], children[1]) : nullptr;
    case ConstructorFamily::Adjoint:
      return children.size() == 1 ? Expression::adjoint(children[0]) : nullptr;
    case ConstructorFamily::InverseCandidate:
      return children.size() == 1 ? Expression::inverse_candidate(children[0], inverse_kind(schema)) : nullptr;
    case ConstructorFamily::Commutator:
      return children.size() == 2 ? Expression::commutator(children[0], children[1]) : nullptr;
    case ConstructorFamily::Conjugation:
      return children.size() == 2 ? Expression::conjugation(children[0], children[1]) : nullptr;
    case ConstructorFamily::IndexedInstantiation:
      return children.size() == 1 ? children[0] : nullptr;
    case ConstructorFamily::AntiCommutator:
    case ConstructorFamily::RestrictionExtension:
      return nullptr;
  }
  return nullptr;
}

bool has_trusted_property_fact(const Theory& theory, const Context& context,
                               const ExpressionPtr& candidate, const SemanticConstraint& requirement) {
  for (const auto& fact : theory.facts) {
    const bool rich_property = fact.kind == JudgmentKind::GenericRelation &&
                               fact.relation_name.rfind("layer23.property.", 0) == 0;
    if (!rich_property && fact.kind != JudgmentKind::Commutation && fact.kind != JudgmentKind::InverseLaw) continue;
    if (fact.operands.empty() || !same_expression(fact.operands.front(), candidate)) continue;
    const bool requested_match = fact.relation_name == requirement.judgment.relation_name ||
                                 fact.relation_name == "layer23.property." + requirement.key;
    if (!requested_match) continue;
    if (fact.context_id != context.id && !fact.context_id.empty()) continue;
    if (fact.status == EpistemicStatus::StructuralDerivation || fact.status == EpistemicStatus::SymbolicVerification ||
        fact.status == EpistemicStatus::FormalVerification || (rich_property && fact.status == EpistemicStatus::Observation))
      return true;
  }
  return false;
}

}  // namespace
