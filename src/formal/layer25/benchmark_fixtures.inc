// Layer 25 benchmark request fixtures and Layer24 probe helpers.
namespace {

semantic::Context benchmark_context(const std::string& id = "layer25-context") {
  semantic::Context context;
  context.id = id;
  context.active_regime.id = "layer25-regime";
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

semantic::Judgment benchmark_target(semantic::JudgmentKind kind, const std::string& relation = "layer25.target") {
  auto context = benchmark_context();
  semantic::Judgment target;
  target.kind = kind;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.relation_name = relation;
  target.operands = {semantic::Expression::literal("layer25-structured-target", semantic::TypeRef::unknown())};
  target.refresh_id();
  return target;
}

FormalPremise premise(const std::string& label, FormalPremiseKind kind, const semantic::Judgment& target,
                      const semantic::Context& context, const std::string& fact_id = {}) {
  FormalPremise result;
  result.id = semantic::deterministic_id("layer25-premise", std::string(to_string(kind)) + "|" + label);
  result.kind = kind;
  result.semantic_equivalent_key = kind == FormalPremiseKind::PartialSemanticFact || kind == FormalPremiseKind::TheoryTrustedFact
                                       ? "structured-premise:" + label
                                       : std::string{};
  result.originating_fact_id = fact_id;
  result.theory_digest = "layer25-theory-digest";
  result.evidence_level = kind == FormalPremiseKind::TheoryTrustedFact ? "TRUSTED_FACT" : "FORMAL";
  result.context_digest = semantic::deterministic_id("layer25-context", context.canonical());
  result.regime_digest = semantic::deterministic_id("layer25-regime", context.active_regime.canonical());
  result.provenance = "layer25-controlled-structured-premise";
  if (label == "target-equivalent") result.semantic_equivalent_key = target.canonical();
  return result;
}

FormalRequest request_for(FormalFragment fragment, const std::vector<FormalPremise>& premises = {}, bool refutation = false) {
  FormalRequest request;
  request.target = benchmark_target(fragment == FormalFragment::RelationAsEquality ? semantic::JudgmentKind::Analogy : semantic::JudgmentKind::Equality,
                                     to_string(fragment));
  request.context = benchmark_context();
  request.regime = request.context.active_regime;
  request.obligation_id = semantic::deterministic_id("layer25-obligation", request.target.canonical() + "|" + to_string(fragment));
  request.theory_id = "layer25-controlled-theory";
  request.theory_version = "layer25-theory-v1";
  request.theory_digest = semantic::deterministic_id("layer25-theory", request.theory_id + "|" + request.theory_version);
  request.fragment = fragment;
  request.premises = premises;
  request.request_refutation = refutation;
  return request;
}

FormalCaseResult run_case(const std::string& id, const std::string& category, const FormalRequest& request,
                          const std::string& expected, LeanFormalBackend& backend, FormalBackendOptions options = {}) {
  FormalCaseResult result;
  result.id = id;
  result.category = category;
  result.expected_external_outcome = expected;
  result.result = backend.verify(request, options);
  result.passed = to_string(result.result.certificate.status) == expected;
  return result;
}

semantic::ExpressionPtr semantic_expression_from_rich(const rich::RichExpressionPtr& expression) {
  if (!expression) return nullptr;
  using Kind = rich::RichExpression::Kind;
  if (expression->kind == Kind::OperatorReference) return semantic::Expression::operator_reference(expression->reference_id);
  if (expression->kind == Kind::Composition && expression->children.size() == 2) {
    return semantic::Expression::composition(semantic_expression_from_rich(expression->children[0]),
                                              semantic_expression_from_rich(expression->children[1]));
  }
  return nullptr;
}

std::optional<std::pair<search24::Layer24Result, rich::RichTheoryMigration>> run_layer24_probe(const atlas::Atlas& atlas) {
  auto migrated = rich::RichTheoryAdapter{}.migrate(atlas);
  if (migrated.theory.semantic_theory.operators.empty()) return std::nullopt;
  search24::Layer24Problem problem;
  problem.theory = migrated.theory;
  const auto& first = problem.theory.semantic_theory.operators.begin()->second;
  problem.goal.target_type = semantic::TypeRef::operator_type(first.domain, first.codomain);
  problem.goal.context = benchmark_context("layer25-pipeline-context");
  rich::RichConstraint composition_constraint;
  composition_constraint.key = "constructor_form";
  composition_constraint.value = "composition";
  composition_constraint.strength = rich::RichConstraintStrength::Hard;
  problem.goal.constraints.push_back(std::move(composition_constraint));
  rich::RichConstraint property_constraint;
  property_constraint.key = "property";
  property_constraint.value = "linear";
  property_constraint.strength = rich::RichConstraintStrength::Hard;
  problem.goal.constraints.push_back(std::move(property_constraint));
  for (auto& constraint : problem.goal.constraints) constraint.refresh_id();
  problem.goal.regime = problem.goal.context.active_regime;
  search24::Layer24Policy policy;
  policy.max_depth = 1;
  policy.use_relevance_slice = true;
  policy.use_output_demand = true;
  policy.use_property_demand = true;
  search24::SearchScalabilityEngine engine;
  auto result = engine.run(problem, policy, search24::SearchMode::OptimizedLazy);
  return std::make_pair(std::move(result), std::move(migrated));
}

std::optional<search24::Layer24Candidate> first_composition_candidate(const search24::Layer24Result& result) {
  for (const auto& candidate : result.candidates)
    if (candidate.retained && !candidate.unknown && candidate.expression &&
        candidate.expression->kind == rich::RichExpression::Kind::Composition)
      return candidate;
  return std::nullopt;
}

}  // namespace
