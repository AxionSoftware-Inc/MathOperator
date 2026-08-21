// Layer 21 private helper and construction plumbing.
namespace {

using namespace semantic;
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

Constraint has_structure(const std::string& key, const std::string& value) {
  return {ConstraintKind::Structure, ConstraintRelation::Has, key, value};
}

std::string type_domain(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return type.arguments[0].value;
}

std::string type_codomain(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return type.arguments[1].value;
}

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

void add_assumption(Context& context, Constraint constraint) {
  Assumption assumption;
  assumption.predicate = "layer21.explicit-structure";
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
  theory.provenance = "layer21-controlled-fixture";
  for (const auto& [id, domain, codomain] : operators) {
    OperatorDeclaration declaration;
    declaration.id = id;
    declaration.name = id;
    declaration.domain = domain;
    declaration.codomain = codomain;
    declaration.provenance = "layer21-controlled-fixture";
    theory.add_operator(std::move(declaration));
  }
  theory.refresh_id();
  return theory;
}

Problem variable_goal(Theory theory, Context context, const TypeRef& target_type,
                      std::size_t depth, std::size_t budget = 0) {
  VariableDeclaration variable;
  variable.id = "var.layer21.goal";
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
  target.refresh_id();
  Problem problem;
  problem.theory = std::move(theory);
  problem.context = std::move(context);
  problem.target = std::move(target);
  problem.scope.quotient_scope.theory_id = problem.theory.id;
  problem.scope.quotient_scope.theory_version = problem.theory.version;
  problem.scope.quotient_scope.grammar_id = "layer21-constructor-grammar-v1";
  problem.scope.quotient_scope.allowed_construction_kinds = {"constructor", "composition", "indexed"};
  problem.scope.quotient_scope.max_depth = depth;
  problem.scope.quotient_scope.candidate_budget = budget;
  problem.scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  problem.scope.quotient_scope.context_id = problem.context.id;
  problem.scope.quotient_scope.regime = problem.context.active_regime;
  problem.scope.quotient_scope.deterministic_seed = 21;
  problem.scope.forward_grammar_id = "layer21-constructor-grammar-v1";
  problem.scope.backward_rule_set_id = "layer21-goal-directed-constructor-matching-v1";
  problem.scope.max_forward_depth = depth;
  problem.scope.max_backward_depth = depth + 2;
  problem.scope.candidate_budget = budget;
  problem.scope.deterministic_seed = 21;
  problem.scope.refresh_id();
  problem.refresh_id();
  return problem;
}

TypeRef named_operator(const std::string& domain, const std::string& codomain) {
  return TypeRef::operator_type(TypeRef::named(domain), TypeRef::named(codomain));
}

Judgment generic_obligation(const std::string& label, const std::string& payload,
                            const Context& context, const ValidityRegime& regime,
                            const ExpressionPtr& operand = nullptr) {
  Judgment judgment;
  judgment.kind = JudgmentKind::GenericRelation;
  judgment.context_id = context.id;
  judgment.regime = regime;
  judgment.relation_name = label;
  judgment.legacy_payload = payload;
  if (operand) judgment.operands = {operand};
  judgment.status = EpistemicStatus::StructuralCandidate;
  judgment.provenance.entries.push_back({"layer21.constructor", "generated-obligation", "layer21-v1", label});
  judgment.refresh_id();
  return judgment;
}

ProofObligation make_obligation(const std::string& label, const std::string& payload,
                                const Context& context, const ValidityRegime& regime,
                                const ExpressionPtr& operand = nullptr) {
  ProofObligation obligation;
  obligation.label = label;
  obligation.target = generic_obligation(label, payload, context, regime, operand);
  obligation.context = context;
  obligation.regime = regime;
  obligation.reason = payload;
  obligation.required_evidence = "STRUCTURAL";
  obligation.provenance.entries.push_back({"layer21.constructor", "constructor-obligation", "layer21-v1", payload});
  obligation.refresh_id();
  return obligation;
}

const ConstructorSchema* find_schema(const std::vector<ConstructorSchema>& schemas, const SemanticId& id) {
  const auto found = std::find_if(schemas.begin(), schemas.end(), [&](const auto& schema) { return schema.id == id; });
  return found == schemas.end() ? nullptr : &*found;
}

bool enabled_schema(const ConstructorSchema& schema, const ConstructorGrammarPolicy& policy) {
  if (!policy.enabled_schema_ids.empty())
    return std::find(policy.enabled_schema_ids.begin(), policy.enabled_schema_ids.end(), schema.id) != policy.enabled_schema_ids.end();
  return policy.mode == GrammarMode::OpenDiscovery ? schema.usable_in_open_discovery
                                                   : schema.usable_in_goal_directed_synthesis;
}

PreconditionStatus required_status(const Context& context, const std::vector<Constraint>& constraints,
                                   std::string* reason) {
  bool unknown = false;
  for (const auto& constraint : constraints) {
    const auto status = context.satisfies({constraint});
    if (status == RegimeCompatibility::Incompatible) {
      if (reason) *reason = "required structured context is incompatible";
      return PreconditionStatus::Invalid;
    }
    if (status == RegimeCompatibility::Unknown) unknown = true;
  }
  if (unknown) {
    if (reason) *reason = "required structured context is unknown";
    return PreconditionStatus::Unknown;
  }
  if (reason) *reason = constraints.empty() ? "no additional precondition" : "required structured context is present";
  return PreconditionStatus::Valid;
}

std::vector<IndexTerm> family_indices(const OperatorDeclaration& declaration) {
  std::vector<IndexTerm> result;
  if (declaration.index_parameters.empty()) return result;
  const auto& parameter = declaration.index_parameters.front();
  result.push_back(IndexTerm::literal(parameter));
  result.push_back(IndexTerm{IndexTerm::Kind::Literal, parameter, 1});
  result.push_back(IndexTerm{IndexTerm::Kind::Literal, parameter, 2});
  return result;
}

std::string expression_key(const ExpressionPtr& expression) {
  return expression ? expression->canonical() : "null";
}

struct InternalState {
  ConstructorApplication application;
  search::Construction construction;
};

bool target_type_matches(const TypeCheckResult& type, const TypeRef& target) {
  return type.status == TypeCheckStatus::Valid && !target.is_unknown() && type.type == target;
}

bool output_type_can_match(ConstructorFamily family, const TypeCheckResult& left,
                           const TypeCheckResult& right, const TypeRef& target) {
  if (target.is_unknown() || target.constructor != "Operator" || target.arguments.size() != 2 ||
      left.status != TypeCheckStatus::Valid)
    return false;
  const auto target_domain = type_domain(target);
  const auto target_codomain = type_codomain(target);
  const auto left_domain = type_domain(left.type);
  const auto left_codomain = type_codomain(left.type);
  if (family == ConstructorFamily::Adjoint || family == ConstructorFamily::InverseCandidate)
    return left_domain == target_codomain && left_codomain == target_domain;
  if (family == ConstructorFamily::Commutator)
    return target_domain == target_codomain && left_domain == target_domain && left_codomain == target_codomain &&
           right.status == TypeCheckStatus::Valid && type_domain(right.type) == target_domain &&
           type_codomain(right.type) == target_codomain;
  if (family == ConstructorFamily::Conjugation)
    return right.status == TypeCheckStatus::Valid && target_domain == target_codomain && left_domain == target_domain &&
           type_domain(right.type) == left_codomain && type_codomain(right.type) == left_codomain;
  return false;
}

TypeRef goal_type(const Problem& problem) {
  if (problem.target.operands.size() != 1) return TypeRef::unknown();
  const auto& operand = problem.target.operands.front();
  if (operand && operand->kind == ExpressionKind::VariableReference) return operand->declared_type;
  return type_check(operand, problem.theory, problem.context).type;
}

std::string inverse_kind_for_schema(ConstructorFamily family, const std::string& id) {
  if (family != ConstructorFamily::InverseCandidate) return {};
  if (id.find("left") != std::string::npos) return "LEFT_INVERSE";
  if (id.find("right") != std::string::npos) return "RIGHT_INVERSE";
  return "TWO_SIDED_INVERSE_CANDIDATE";
}

std::vector<ProofObligation> obligations_for(const ConstructorSchema& schema,
                                             const ExpressionPtr& expression,
                                             const std::vector<ExpressionPtr>& children,
                                             const Context& context, const ValidityRegime& regime,
                                             const std::string& inverse_kind) {
  std::vector<ProofObligation> obligations;
  if (schema.family == ConstructorFamily::Adjoint && !children.empty()) {
    obligations.push_back(make_obligation("adjoint.space_structure",
                                          "source and target spaces require represented inner-product/Hilbert-like structure",
                                          context, regime, expression));
  } else if (schema.family == ConstructorFamily::InverseCandidate && !children.empty()) {
    const auto inverse = Expression::inverse_candidate(children.front(), inverse_kind);
    const auto forward = children.front();
    const auto left_law = Expression::composition(inverse, forward);
    const auto right_law = Expression::composition(forward, inverse);
    if (inverse_kind == "LEFT_INVERSE")
      obligations.push_back(make_obligation("inverse.left_law",
                                            "B compose A = I on the source space; candidate law=" + left_law->canonical(),
                                            context, regime, left_law));
    else if (inverse_kind == "RIGHT_INVERSE")
      obligations.push_back(make_obligation("inverse.right_law",
                                            "A compose B = I on the target space; candidate law=" + right_law->canonical(),
                                            context, regime, right_law));
    else {
      obligations.push_back(make_obligation("inverse.left_law",
                                            "B compose A = I on the source space; candidate law=" + left_law->canonical(),
                                            context, regime, left_law));
      obligations.push_back(make_obligation("inverse.right_law",
                                            "A compose B = I on the target space; candidate law=" + right_law->canonical(),
                                            context, regime, right_law));
    }
  } else if (schema.family == ConstructorFamily::Commutator) {
    obligations.push_back(make_obligation("commutator.additive_structure",
                                          "commutator requires represented additive/linear endomorphism structure",
                                          context, regime, expression));
    obligations.push_back(make_obligation("commutator.composition_defined",
                                          "both ordered compositions must be defined before the explicit commutator constructor is used",
                                          context, regime, expression));
  } else if (schema.family == ConstructorFamily::Conjugation && children.size() == 2) {
    obligations.push_back(make_obligation("conjugation.transform_invertibility",
                                          "the transform must have an inverse; reversed type alone is insufficient",
                                          context, regime, expression));
    obligations.push_back(make_obligation("conjugation.transport_compatibility",
                                          "the inner operator must be an endomorphism on the transform target space",
                                          context, regime, expression));
  } else if (schema.family == ConstructorFamily::IndexedInstantiation) {
    obligations.push_back(make_obligation("indexed.parameter_constraints",
                                          "family index instantiation must preserve declared index relationships",
                                          context, regime, expression));
  }
  return obligations;
}

ConstructorApplication apply_schema(const ConstructorSchema& schema, const std::vector<ExpressionPtr>& children,
                                     const std::vector<IndexTerm>& indices, const Problem& problem,
                                     std::size_t depth, std::size_t cost,
                                     std::string inverse_kind = {}) {
  ConstructorApplication application;
  application.schema_id = schema.id;
  application.family = schema.family;
  application.context = problem.context;
  application.regime = problem.context.active_regime;
  application.depth = depth;
  application.cost = cost;
  application.indices = indices;
  application.inverse_kind = std::move(inverse_kind);
  application.provenance.entries.push_back({schema.id, "constructor-schema", "layer21-v1", schema.name});
  for (const auto& child : children) if (child) application.child_expression_ids.push_back(child->id);

  switch (schema.family) {
    case ConstructorFamily::Composition:
      if (children.size() == 2) application.expression = Expression::composition(children[0], children[1]);
      break;
    case ConstructorFamily::Adjoint:
      if (children.size() == 1) application.expression = Expression::adjoint(children[0]);
      break;
    case ConstructorFamily::InverseCandidate:
      if (children.size() == 1) application.expression = Expression::inverse_candidate(children[0], application.inverse_kind);
      break;
    case ConstructorFamily::Commutator:
      if (children.size() == 2) application.expression = Expression::commutator(children[0], children[1]);
      break;
    case ConstructorFamily::Conjugation:
      if (children.size() == 2) application.expression = Expression::conjugation(children[0], children[1]);
      break;
    case ConstructorFamily::IndexedInstantiation:
      if (children.size() == 1) {
        application.expression = Expression::indexed_operator_reference(children[0]->reference_id, indices);
      }
      break;
    case ConstructorFamily::AntiCommutator:
    case ConstructorFamily::RestrictionExtension:
      break;
  }
  application.type = type_check(application.expression, problem.theory, problem.context);
  if (application.type.status == TypeCheckStatus::Invalid) {
    application.precondition = PreconditionStatus::Invalid;
    application.precondition_reason = application.type.reason;
    application.refresh_id();
    return application;
  }
  if (application.type.status == TypeCheckStatus::Unknown) {
    application.precondition = PreconditionStatus::Unknown;
    application.precondition_reason = application.type.reason;
    application.refresh_id();
    return application;
  }

  switch (schema.family) {
    case ConstructorFamily::Adjoint: {
      const auto child_type = type_check(children.front(), problem.theory, problem.context).type;
      application.required_constraints = {has_structure(type_domain(child_type), "inner_product"),
                                           has_structure(type_codomain(child_type), "inner_product")};
      break;
    }
    case ConstructorFamily::InverseCandidate:
      application.required_constraints = {has_structure(children.front()->canonical(), "invertible")};
      break;
    case ConstructorFamily::Commutator:
      application.required_constraints = {has_structure(type_domain(application.type.type), "additive_linear_structure")};
      break;
    case ConstructorFamily::Conjugation:
      application.required_constraints = {has_structure(children.front()->canonical(), "invertible")};
      break;
    default: break;
  }
  application.precondition = required_status(problem.context, application.required_constraints,
                                             &application.precondition_reason);
  application.obligations = obligations_for(schema, application.expression, children,
                                            problem.context, problem.context.active_regime, application.inverse_kind);
  application.origin = CandidateOrigin::GeneratedExpression;
  application.refresh_id();
  return application;
}

ConstructorApplication primitive_application(const OperatorDeclaration& declaration,
                                              const ExpressionPtr& expression, const Problem& problem) {
  ConstructorApplication application;
  application.schema_id = "atlas.primitive";
  application.family = ConstructorFamily::Composition;
  application.expression = expression;
  application.type = type_check(expression, problem.theory, problem.context);
  application.precondition = application.type.status == TypeCheckStatus::Valid ? PreconditionStatus::Valid :
                             application.type.status == TypeCheckStatus::Invalid ? PreconditionStatus::Invalid : PreconditionStatus::Unknown;
  application.precondition_reason = "Atlas primitive";
  application.context = problem.context;
  application.regime = problem.context.active_regime;
  application.origin = CandidateOrigin::AtlasPrimitive;
  application.provenance.entries.push_back({declaration.id, "atlas-primitive", problem.theory.version, "input primitive; not generated"});
  application.refresh_id();
  return application;
}

search::Construction make_construction(const ConstructorApplication& application, std::uint64_t ordinal) {
  search::Construction construction;
  construction.grammar_rule = application.schema_id;
  construction.depth = application.depth;
  construction.ordinal = ordinal;
  construction.expression = application.expression;
  for (const auto& constraint : application.required_constraints)
    construction.side_conditions.push_back(constraint);
  construction.refresh_id();
  return construction;
}

void append_proof_obligations(proof::ProofPlan& plan, const std::vector<ProofObligation>& obligations) {
  for (auto obligation : obligations) {
    plan.obligations.push_back(obligation);
    plan.root_obligation_ids.push_back(obligation.id);
    proof::ProofPlanNode node;
    node.kind = proof::ProofNodeKind::Obligation;
    node.obligation_id = obligation.id;
    node.context_id = obligation.context.id;
    node.regime_id = obligation.regime.id;
    node.status = obligation.status;
    node.label = obligation.label;
    node.provenance = obligation.provenance;
    node.refresh_id();
    plan.nodes.push_back(std::move(node));
  }
}

verification::ResultBundle make_bundle(const Problem& problem, const ConstructorApplication& application) {
  Judgment target;
  target.kind = JudgmentKind::Definedness;
  target.context_id = problem.context.id;
  target.regime = problem.context.active_regime;
  target.operands = {application.expression};
  target.status = EpistemicStatus::StructuralCandidate;
  target.provenance = application.provenance;
  target.refresh_id();
  proof::ProofPlan plan = proof::ProofPlanner{}.plan(target, problem.theory, problem.context);
  plan.structural_candidate_id = application.id;
  append_proof_obligations(plan, application.obligations);
  plan.provenance = application.provenance;
  plan.refresh_id();
  verification::VerificationOrchestrator orchestrator;
  auto report = orchestrator.verify_plan(plan, problem.theory, problem.context);
  auto bundle = orchestrator.make_result_bundle(report, problem.theory,
                                                "layer21." + application.schema_id,
                                                problem.canonical());
  bundle.novelty = verification::NoveltyStatus::ExternalCheckRequired;
  bundle.refresh_id();
  return bundle;
}

std::string proof_classification(const verification::ResultBundle& bundle) {
  if (bundle.proof_plan.status == proof::ProofPlanStatus::CompleteAtRequiredLevel) return "COMPLETE_AT_REQUIRED_LEVEL";
  if (bundle.proof_plan.status == proof::ProofPlanStatus::Falsified) return "FALSIFIED";
  if (bundle.proof_plan.status == proof::ProofPlanStatus::Unsupported) return "UNSUPPORTED";
  if (bundle.proof_plan.status == proof::ProofPlanStatus::BlockedUnknown) return "BLOCKED_UNKNOWN";
  return "OPEN";
}

std::vector<std::string> candidate_strings(const SynthesisResult& result) {
  std::vector<std::string> values;
  for (const auto& candidate : result.candidates)
    if (candidate.application.expression) values.push_back(candidate.application.expression->canonical());
  std::sort(values.begin(), values.end());
  values.erase(std::unique(values.begin(), values.end()), values.end());
  return values;
}

}  // namespace
