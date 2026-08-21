// Layer 23 controlled benchmark fixture implementation.
namespace {

struct BenchmarkFixture {
  std::string id;
  std::string category;
  std::string hidden_target;
  std::string expected_expression;
  std::vector<std::string> removed_items;
  std::vector<std::string> visible_prerequisites;
  RichTheory theory;
  RichProblem problem;
  bool opaque{false};
  std::string expected_outcome;
  std::string notes;
};

void add_space_relation(RichTheory& theory, SpaceRelationKind kind, const std::string& left, const std::string& right,
                        const std::string& detail) {
  SpaceRelation relation;
  relation.kind = kind;
  relation.left = left;
  relation.right = right;
  relation.condition = detail;
  relation.provenance.entries.push_back({left + "->" + right, "layer23-fixture", "layer23-v2", detail});
  relation.refresh_id();
  theory.add_space_relation(std::move(relation));
}

void add_rule(RichTheory& theory, const std::string& name, const std::string& conclusion) {
  RuleSchema rule;
  rule.name = name;
  rule.conclusions = {{conclusion, {"A", "B"}}};
  rule.context_requirements = empty_context();
  rule.regime = rule.context_requirements.active_regime;
  rule.provenance.entries.push_back({"layer23-fixture-rule", "benchmark", "layer23-v2", name});
  rule.refresh_id();
  theory.add_rule_schema(std::move(rule));
}

BenchmarkFixture restriction_fixture(bool inclusion, bool opaque) {
  const std::string a = opaque ? "op_017" : "A";
  const std::string u = opaque ? "space_031" : "U";
  const std::string v = opaque ? "space_044" : "V";
  const std::string w = opaque ? "space_052" : "W";
  auto theory = controlled_theory({make_space(u, {SpaceProperty::VectorSpace, SpaceProperty::Subspace}),
                                   make_space(v, {SpaceProperty::VectorSpace}), make_space(w, {SpaceProperty::VectorSpace})},
                                  {{a, v, w, true}});
  if (inclusion) add_space_relation(theory, SpaceRelationKind::Inclusion, u, v, "explicit subspace relation");
  const auto source = RichExpression::operator_reference(a);
  const auto expected = RichExpression::restriction(source, u);
  auto problem = problem_for(TypeRef::operator_type(TypeRef::named(u), TypeRef::named(w)), {source},
                             {make_constraint("restriction_form", u)});
  return {opaque ? "layer23.restriction.opaque" : inclusion ? "layer23.restriction.valid" : "layer23.restriction.missing-inclusion",
          "RESTRICTION_SPACE_INCLUSION", "Restriction(A,U)", expected->canonical(),
          {"hidden restriction result"}, {a + ": " + v + " -> " + w, u + " is a visible named space",
                                           inclusion ? "explicit U inclusion into V" : "no U inclusion relation"},
          std::move(theory), std::move(problem), opaque, inclusion ? "STRUCTURAL_RECOVERY" : "OPEN_NOT_PROVEN",
          inclusion ? "Restriction is enabled only from an explicit inclusion relation." : "Missing inclusion remains UNKNOWN; it is not promoted from the Subspace label."};
}

BenchmarkFixture tensor_fixture(bool opaque) {
  const std::string a = opaque ? "op_017" : "A";
  const std::string b = opaque ? "op_044" : "B";
  const std::string v1 = opaque ? "space_101" : "V1";
  const std::string v2 = opaque ? "space_102" : "V2";
  const std::string w1 = opaque ? "space_103" : "W1";
  const std::string w2 = opaque ? "space_104" : "W2";
  auto tensor_space = [](const std::string& id) { return make_space(id, {SpaceProperty::VectorSpace, SpaceProperty::TensorProductSpace}); };
  auto theory = controlled_theory({tensor_space(v1), tensor_space(v2), tensor_space(w1), tensor_space(w2)},
                                  {{a, v1, v2, true}, {b, w1, w2, true}});
  const auto left = RichExpression::operator_reference(a);
  const auto right = RichExpression::operator_reference(b);
  const auto expected = RichExpression::tensor(left, right);
  auto problem = problem_for(TypeRef::operator_type(tensor_type(TypeRef::named(v1), TypeRef::named(w1)),
                                                    tensor_type(TypeRef::named(v2), TypeRef::named(w2))), {left, right},
                             {make_constraint("tensor_form")});
  return {opaque ? "layer23.tensor.opaque" : "layer23.tensor.valid", "TENSOR_OPERATOR_CONSTRUCTION", "Tensor(A,B)", expected->canonical(),
          {"hidden tensor result"}, {a + ": " + v1 + " -> " + v2, b + ": " + w1 + " -> " + w2,
                                      "all tensor factors have explicit tensor-capable structure"}, std::move(theory), std::move(problem), opaque,
          "STRUCTURAL_RECOVERY", "Tensor is typed as V1⊗W1 -> V2⊗W2; no tensor algebra is enumerated."};
}

BenchmarkFixture dual_fixture(bool adjoint_negative) {
  const std::string v = "V";
  const std::string w = "W";
  const std::string vd = "V*";
  const std::string wd = "W*";
  auto theory = controlled_theory({make_space(v, {SpaceProperty::VectorSpace}), make_space(w, {SpaceProperty::VectorSpace}),
                                   make_space(vd, {SpaceProperty::VectorSpace, SpaceProperty::DualSpace}),
                                   make_space(wd, {SpaceProperty::VectorSpace, SpaceProperty::DualSpace})},
                                  {{"A", v, w, true}});
  add_space_relation(theory, SpaceRelationKind::DualOf, v, vd, "explicit dual-space relation");
  add_space_relation(theory, SpaceRelationKind::DualOf, w, wd, "explicit dual-space relation");
  const auto source = RichExpression::operator_reference("A");
  if (adjoint_negative) {
    auto problem = problem_for(TypeRef::operator_type(TypeRef::named(w), TypeRef::named(v)), {source}, {make_constraint("adjoint_form")});
    return {"layer23.dual-adjoint.negative", "DUAL_ADJOINT_DISTINCTION", "Adjoint(A)", RichExpression::adjoint(source)->canonical(),
            {"hidden adjoint result"}, {"A: V -> W", "dual spaces exist, but neither V nor W is declared inner-product"}, std::move(theory), std::move(problem), false,
            "OPEN_NOT_PROVEN", "Dual-space relations do not discharge adjoint semantics."};
  }
  auto problem = problem_for(TypeRef::operator_type(TypeRef::named(wd), TypeRef::named(vd)), {source}, {make_constraint("dual_form")});
  return {"layer23.dual-map.valid", "DUAL_MAP_CONSTRUCTION", "DualMap(A)", RichExpression::dual_map(source)->canonical(),
          {"hidden dual map result"}, {"A: V -> W", "V* and W* are explicit dual spaces", "DualOf(V,V*) and DualOf(W,W*)"}, std::move(theory), std::move(problem), false,
          "STRUCTURAL_RECOVERY", "Dual map is represented separately from adjoint and inverse."};
}

BenchmarkFixture propagation_fixture(bool missing_right_property) {
  auto theory = controlled_theory({make_space("V", {SpaceProperty::VectorSpace}), make_space("W", {SpaceProperty::VectorSpace}),
                                   make_space("X", {SpaceProperty::VectorSpace})},
                                  {{"A", "V", "W", true}, {"B", "W", "X", !missing_right_property}});
  const auto a = RichExpression::operator_reference("A");
  const auto b = RichExpression::operator_reference("B");
  const auto expected = RichExpression::composition(b, a);
  auto problem = problem_for(TypeRef::operator_type(TypeRef::named("V"), TypeRef::named("X")), {b, a},
                             {make_constraint("composition_form"), make_constraint("linear", {}, RichConstraintStrength::OpenProof)});
  return {missing_right_property ? "layer23.propagation.missing-linear" : "layer23.propagation.linear-composition",
          "GENERIC_RULE_SCHEMA_PROPAGATION", "Compose(B,A)", expected->canonical(), {"hidden composition result"},
          {"A: V -> W", "B: W -> X", "A explicitly LINEAR", missing_right_property ? "B has no LINEAR fact" : "B explicitly LINEAR"},
          std::move(theory), std::move(problem), false, missing_right_property ? "OPEN_NOT_PROVEN" : "STRUCTURAL_RECOVERY",
          missing_right_property ? "Removing one essential premise leaves LINEAR(Compose(B,A)) UNKNOWN." : "Derived property carries the trusted composition rule ID."};
}

RichBenchmarkCase run_fixture(const BenchmarkFixture& fixture, const RichSearchPolicy& policy) {
  RichBenchmarkCase output;
  output.id = fixture.id;
  output.category = fixture.category;
  output.hidden_target = fixture.hidden_target;
  output.removed_items = fixture.removed_items;
  output.visible_prerequisites = fixture.visible_prerequisites;
  output.opaque_id_case = fixture.opaque;
  output.notes = fixture.notes;
  const auto result = RichSemanticEngine{}.synthesize(fixture.theory, fixture.problem, policy);
  for (const auto& candidate : result.candidates) if (candidate.retained && candidate.expression) output.candidate_expressions.push_back(candidate.expression->canonical());
  std::sort(output.candidate_expressions.begin(), output.candidate_expressions.end());
  const bool hidden_leak = fixture.problem.canonical().find(fixture.hidden_target) != std::string::npos;
  const bool expected_leak = fixture.problem.canonical().find(fixture.expected_expression) != std::string::npos;
  output.leakage_free = !hidden_leak && !expected_leak;
  const bool expected_found = std::find(output.candidate_expressions.begin(), output.candidate_expressions.end(), fixture.expected_expression) != output.candidate_expressions.end();
  const bool exact = std::any_of(result.candidates.begin(), result.candidates.end(), [&](const auto& candidate) {
    return candidate.retained && candidate.type.status == RichStatus::Satisfied && candidate.expression && candidate.expression->canonical() == fixture.expected_expression &&
           std::all_of(candidate.observations.begin(), candidate.observations.end(), [](const auto& item) { return item.status == RichStatus::Satisfied; });
  });
  output.classification = exact ? "STRUCTURAL_RECOVERY" : expected_found ? "STRUCTURAL_WITH_OPEN_CONSTRAINTS" :
                          result.candidates.empty() ? "MISS" : "OPEN_OR_NON_TARGET_CANDIDATES";
  output.scorer_outcome = exact ? "EXPECTED_EXPRESSION_REDISCOVERED" : fixture.expected_outcome;
  output.final_status = result.status;
  output.metrics = result.metrics;
  return output;
}

RichBenchmarkCase manual_case(const std::string& id, const std::string& category, const std::string& classification,
                              const std::string& scorer, const std::string& notes) {
  RichBenchmarkCase result;
  result.id = id;
  result.category = category;
  result.classification = classification;
  result.scorer_outcome = scorer;
  result.final_status = classification;
  result.leakage_free = true;
  result.notes = notes;
  return result;
}

std::vector<RichScalingPoint> run_scaling() {
  std::vector<RichScalingPoint> points;
  for (const std::size_t count : {3U, 6U, 9U}) {
    std::vector<RichSpace> spaces;
    std::vector<std::tuple<std::string, std::string, std::string, bool>> operators;
    for (std::size_t index = 0; index < count; ++index) {
      spaces.push_back(make_space("V" + std::to_string(index), {SpaceProperty::VectorSpace}));
      operators.emplace_back("op." + std::to_string(index), "V" + std::to_string(index), "V" + std::to_string(index), true);
    }
    auto theory = controlled_theory(spaces, operators);
    RichProblem problem = problem_for(TypeRef::operator_type(TypeRef::named("V0"), TypeRef::named("V0")), {}, {make_constraint("linear")});
    RichSearchPolicy policy;
    policy.allow_open_constructors = false;
    const auto rich = RichSemanticEngine{}.synthesize(theory, problem, policy);
    reasoning::Problem layer21_problem;
    layer21_problem.theory = theory.semantic_theory;
    layer21_problem.context = problem.context;
    semantic::VariableDeclaration variable;
    variable.id = "var.layer23.scale";
    variable.name = "scale_goal";
    variable.type = problem.target_type;
    layer21_problem.context.variables.push_back(variable);
    layer21_problem.context.refresh_id();
    layer21_problem.target.kind = semantic::JudgmentKind::Definedness;
    layer21_problem.target.context_id = layer21_problem.context.id;
    layer21_problem.target.regime = layer21_problem.context.active_regime;
    layer21_problem.target.operands = {semantic::Expression::variable(variable.id, variable.type)};
    layer21_problem.target.status = semantic::EpistemicStatus::StructuralCandidate;
    layer21_problem.target.refresh_id();
    layer21_problem.scope.quotient_scope.theory_id = layer21_problem.theory.id;
    layer21_problem.scope.quotient_scope.theory_version = layer21_problem.theory.version;
    layer21_problem.scope.quotient_scope.grammar_id = "layer23-layer21-comparison-v1";
    layer21_problem.scope.quotient_scope.max_depth = 1;
    layer21_problem.scope.forward_grammar_id = "layer21-constructor-grammar-v1";
    layer21_problem.scope.backward_rule_set_id = "layer21-goal-directed-constructor-matching-v1";
    layer21_problem.scope.max_forward_depth = 1;
    layer21_problem.scope.max_backward_depth = 3;
    layer21_problem.scope.refresh_id();
    layer21_problem.refresh_id();
    generation::ConstructorGrammarPolicy layer21_policy;
    layer21_policy.max_depth = 1;
    layer21_policy.max_cost = 8;
    const auto layer21 = generation::Layer21Synthesizer{}.synthesize(layer21_problem, layer21_policy);
    points.push_back({count, layer21.accounting.raw_constructor_applications, rich.metrics.constructor_attempts, rich.metrics.semantic_property_checks,
                      rich.metrics.invalid_branches, rich.metrics.unknown_branches, rich.metrics.retained_classes,
                      rich.metrics.peak_frontier, layer21.accounting.runtime_ms, rich.metrics.runtime_ms});
  }
  return points;
}

}  // namespace
