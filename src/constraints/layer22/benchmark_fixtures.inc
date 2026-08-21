// Layer 22 benchmark fixtures and case execution.
namespace {

struct BenchmarkFixture {
  std::string id;
  std::string category;
  std::string hidden_target;
  std::string expected_expression;
  std::vector<std::string> removed_items;
  std::vector<std::string> visible_prerequisites;
  Problem problem;
  std::string scorer_outcome;
  bool opaque{false};
  ConstraintSearchPolicy policy;
  std::string notes;
};

BenchmarkFixture type_only_fixture() {
  auto theory = controlled_theory("layer22-type-only-v1", {{"op.A", TypeRef::named("V"), TypeRef::named("W")}});
  auto problem = base_problem(std::move(theory), empty_context(), named_operator("W", "V"));
  return {"layer22.type-only-ambiguity", "TYPE_ONLY_AMBIGUITY", "inverse(op.A)",
          Expression::inverse_candidate(Expression::operator_reference("op.A"), "LEFT_INVERSE")->canonical(),
          {"inverse(op.A) answer fixture", "no inverse/adjoint property in target"},
          {"op.A: V -> W", "target only declares W -> V", "no inner-product or invertibility assumption"},
          std::move(problem), "MULTIPLE_TYPE_COMPATIBLE_CANDIDATES", false, {},
          "same type intentionally leaves adjoint and inverse constructor families ambiguous"};
}

BenchmarkFixture adjoint_fixture(bool opaque) {
  const auto id = opaque ? "op_017" : "op.A";
  auto theory = controlled_theory(opaque ? "layer22-adjoint-opaque-v1" : "layer22-adjoint-v1",
                                  {{id, TypeRef::named("V"), TypeRef::named("W")}});
  auto context = empty_context();
  auto problem = base_problem(std::move(theory), std::move(context), named_operator("W", "V"));
  const auto source = Expression::operator_reference(id);
  set_target(problem, JudgmentKind::GenericRelation, "adjoint_of", {goal_variable(problem), source});
  const auto expected = Expression::adjoint(source);
  return {opaque ? "layer22.adjoint.opaque" : "layer22.adjoint-constrained", "ADJOINT_PROPERTY", "adjoint(op.A)", expected->canonical(),
          {"the hidden adjoint expression", "no expected expression in the target"},
          {id + std::string(": V -> W"), "target carries only the structured adjoint relation", "no inverse-law fact"},
          std::move(problem), "ADJOINT_STRUCTURAL_FORM_RETAINED", opaque, {},
          "adjoint form is exact syntactic constructor semantics; its defining identity remains an open proof obligation"};
}

BenchmarkFixture inverse_fixture(const std::string& direction) {
  auto theory = controlled_theory("layer22-inverse-" + direction + "-v1",
                                  {{"op.A", TypeRef::named("V"), TypeRef::named("W")}});
  auto problem = base_problem(std::move(theory), empty_context(), named_operator("W", "V"));
  auto source = Expression::operator_reference("op.A");
  set_target(problem, JudgmentKind::InverseLaw, direction, {goal_variable(problem), source});
  const auto left = Expression::inverse_candidate(source, "LEFT_INVERSE");
  const auto right = Expression::inverse_candidate(source, "RIGHT_INVERSE");
  const auto two = Expression::inverse_candidate(source, "TWO_SIDED_INVERSE_CANDIDATE");
  const auto expected = direction == "left_inverse" ? left : direction == "right_inverse" ? right : two;
  return {"layer22.inverse." + direction, "INVERSE_LAW_DISTINCTION", expected->canonical(), expected->canonical(),
          {"hidden inverse candidate", "no invertibility fact supplied"},
          {"op.A: V -> W", "target explicitly names the requested law direction", "constructor form is not a theorem"},
          std::move(problem), "INVERSE_CANDIDATE_RETAINED_WITH_OPEN_LAW", false, {},
          "left and two-sided requirements are kept distinct; no inverse law is silently proven"};
}

BenchmarkFixture commutator_fixture(bool opaque) {
  const auto left_id = opaque ? "op_017" : "op.A";
  const auto right_id = opaque ? "op_044" : "op.B";
  auto theory = controlled_theory(opaque ? "layer22-commutator-opaque-v1" : "layer22-commutator-v1",
                                  {{left_id, TypeRef::named("V"), TypeRef::named("V")},
                                   {right_id, TypeRef::named("V"), TypeRef::named("V")}});
  auto problem = base_problem(std::move(theory), empty_context(), named_operator("V", "V"));
  auto left = Expression::operator_reference(left_id);
  auto right = Expression::operator_reference(right_id);
  set_target(problem, JudgmentKind::GenericRelation, "commutator_form", {goal_variable(problem), left, right});
  const auto expected = Expression::commutator(left, right);
  return {opaque ? "layer22.commutator.opaque" : "layer22.commutator-constrained", "COMMUTATOR_PROPERTY", "commutator(op.A,op.B)", expected->canonical(),
          {"hidden commutator expression", "no commutation theorem supplied"},
          {left_id + std::string(": V -> V"), right_id + std::string(": V -> V"), "target requires COMMUTATOR_FORM, not arbitrary commutation"},
          std::move(problem), "COMMUTATOR_FORM_ONLY", opaque, {},
          "the form is structurally selected; additive structure and ordered products remain proof obligations"};
}

BenchmarkFixture conjugation_fixture() {
  auto theory = controlled_theory("layer22-conjugation-v1",
                                  {{"op.T", TypeRef::named("V"), TypeRef::named("W")},
                                   {"op.A", TypeRef::named("W"), TypeRef::named("W")},
                                   {"op.plain", TypeRef::named("V"), TypeRef::named("V")}});
  auto context = empty_context();
  add_assumption(context, {ConstraintKind::Structure, ConstraintRelation::Has,
                           Expression::operator_reference("op.T")->canonical(), "invertible"});
  auto problem = base_problem(std::move(theory), std::move(context), named_operator("V", "V"));
  auto transform = Expression::operator_reference("op.T");
  auto operation = Expression::operator_reference("op.A");
  set_target(problem, JudgmentKind::GenericRelation, "conjugation_of", {goal_variable(problem), transform, operation});
  const auto expected = Expression::conjugation(transform, operation);
  return {"layer22.conjugation-constrained", "CONJUGATION_PROPERTY", "conjugation(op.T,op.A)", expected->canonical(),
          {"hidden conjugation expression", "no transport theorem supplied"},
          {"op.T: V -> W", "op.A: W -> W", "invertibility assumption for op.T", "plain V -> V near-miss is visible"},
          std::move(problem), "CONJUGATION_FORM_RETAINED_WITH_OPEN_OBLIGATIONS", false, {},
          "transform typing is propagated, while invertibility and transport are not inferred"};
}

BenchmarkFixture indexed_fixture() {
  auto theory = controlled_theory("layer22-indexed-v1",
                                  {{"d", TypeRef::indexed("X", {TypeArgument::index("k")}),
                                    TypeRef::indexed("X", {TypeArgument::index("k", 1)})}});
  theory.operators.at("d").index_parameters = {"k"};
  theory.operators.at("d").refresh_id();
  theory.refresh_id();
  auto problem = base_problem(std::move(theory), empty_context(),
                              TypeRef::operator_type(TypeRef::indexed("X", {TypeArgument::index("k")}),
                                                     TypeRef::indexed("X", {TypeArgument::index("k", 2)})));
  auto d_k = Expression::indexed_operator_reference("d", {IndexTerm::literal("k")});
  auto d_k1 = Expression::indexed_operator_reference("d", {IndexTerm{IndexTerm::Kind::Literal, "k", 1}});
  set_target(problem, JudgmentKind::GenericRelation, "indexed_relationship", {goal_variable(problem), d_k1, d_k});
  const auto expected = Expression::composition(d_k1, d_k);
  return {"layer22.indexed-constraint", "INDEXED_PARAMETER_CONSTRAINT", "d_(k+1) compose d_k", expected->canonical(),
          {"hidden d_(k+1) compose d_k expression", "no base-name collapse allowed"},
          {"d_k: X_k -> X_(k+1)", "d_(k+1): X_(k+1) -> X_(k+2)", "index offsets are represented in TypeRef/IndexTerm"},
          std::move(problem), "INDEX_RELATION_EXACT", false, {},
          "index terms are compared structurally; d_k and d_(k+1) remain distinct"};
}

BenchmarkFixture false_property_fixture() {
  auto theory = controlled_theory("layer22-false-property-v1",
                                  {{"op.A", TypeRef::named("V"), TypeRef::named("W")},
                                   {"op.false", TypeRef::named("W"), TypeRef::named("V")}});
  auto problem = base_problem(std::move(theory), empty_context(), named_operator("W", "V"));
  set_target(problem, JudgmentKind::GenericRelation, "adjoint_of",
             {goal_variable(problem), Expression::operator_reference("op.A")});
  ConstraintSearchPolicy policy;
  policy.enabled_schema_ids = {"layer21.schema.composition.v1"};
  return {"layer22.false-property-negative", "FALSE_PROPERTY_NEGATIVE", "adjoint(op.A)", "",
          {"hidden adjoint answer", "adjoint schema intentionally absent from this negative control"},
          {"op.A: V -> W", "op.false: W -> V", "target requires adjoint relation, not just type"},
          std::move(problem), "NO_FALSE_PROPERTY_SOLUTION", false, std::move(policy),
          "a same-type primitive is rejected by the semantic property even though the type matches"};
}

BenchmarkFixture unknown_property_fixture() {
  auto theory = controlled_theory("layer22-unknown-property-v1",
                                  {{"op.A", TypeRef::named("V"), TypeRef::named("V")},
                                   {"op.B", TypeRef::named("V"), TypeRef::named("V")}});
  auto problem = base_problem(std::move(theory), empty_context(), named_operator("V", "V"));
  set_target(problem, JudgmentKind::GenericRelation, "commutes_with",
             {goal_variable(problem), Expression::operator_reference("op.A")});
  ConstraintSearchPolicy policy;
  policy.retain_unknown = true;
  return {"layer22.unknown-property", "UNKNOWN_PROPERTY_CONTROL", "commutes_with(goal,op.A)", "",
          {"no trusted commutation fact", "no numerical experiment"},
          {"op.A/op.B: V -> V", "target property is represented but no theory law discharges it"},
          std::move(problem), "STRUCTURAL_OPEN_NOT_EXACT", false, std::move(policy),
          "UNKNOWN is retained as an explicit proof obligation and never promoted to exact satisfaction"};
}

std::vector<BenchmarkFixture> fixtures() {
  return {type_only_fixture(), adjoint_fixture(false), adjoint_fixture(true), inverse_fixture("left_inverse"),
          inverse_fixture("two_sided_inverse"), commutator_fixture(false), commutator_fixture(true), conjugation_fixture(),
          indexed_fixture(), false_property_fixture(), unknown_property_fixture()};
}

Layer22CaseResult run_case(const BenchmarkFixture& fixture) {
  Layer22CaseResult output;
  output.id = fixture.id;
  output.category = fixture.category;
  output.hidden_target = fixture.hidden_target;
  output.removed_items = fixture.removed_items;
  output.visible_prerequisites = fixture.visible_prerequisites;
  output.opaque_id_case = fixture.opaque;
  output.notes = fixture.notes;
  output.problem_canonical = fixture.problem.canonical();
  output.leakage_free = output.problem_canonical.find(fixture.hidden_target) == std::string::npos &&
                        (fixture.expected_expression.empty() || output.problem_canonical.find(fixture.expected_expression) == std::string::npos);
  const auto result = ConstraintGuidedSynthesizer{}.synthesize(fixture.problem, fixture.policy);
  output.metrics = result.metrics;
  output.search_status = result.termination_status;
  output.scorer_outcome = fixture.scorer_outcome;
  for (const auto& candidate : result.candidates) {
    if (!candidate.retained || !candidate.expression) continue;
    output.candidate_expressions.push_back(candidate.expression->canonical());
  }
  std::sort(output.candidate_expressions.begin(), output.candidate_expressions.end());
  std::size_t obligations = 0;
  std::size_t exact = 0;
  std::size_t open = 0;
  bool expected_found = false;
  for (const auto& candidate : result.candidates) {
    if (candidate.retained) {
      obligations += candidate.proof_obligations.size();
      if (candidate.classification == SolutionClass::ExactConstraintSatisfaction) ++exact;
      if (candidate.classification == SolutionClass::StructuralWithOpenConstraints) ++open;
      expected_found = expected_found || (!fixture.expected_expression.empty() && candidate.expression &&
                                          candidate.expression->canonical() == fixture.expected_expression);
    }
  }
  output.proof_obligation_summary = "total=" + std::to_string(obligations) + ";exact=" + std::to_string(exact) + ";open=" + std::to_string(open);
  if (fixture.category == "TYPE_ONLY_AMBIGUITY") output.classification = output.candidate_expressions.size() > 1 ? "TYPE_ONLY_MATCH" : "NO_MATCH";
  else if (fixture.category == "FALSE_PROPERTY_NEGATIVE") output.classification = output.candidate_expressions.empty() ? "NO_MATCH" : "FALSE_POSITIVE";
  else if (fixture.category == "UNKNOWN_PROPERTY_CONTROL") output.classification = open != 0 ? "STRUCTURAL_WITH_OPEN_CONSTRAINTS" : "NO_MATCH";
  else if (expected_found) {
    if (open != 0 && exact == 0) output.classification = "STRUCTURAL_WITH_OPEN_CONSTRAINTS";
    else output.classification = "EXACT_CONSTRAINT_SATISFACTION";
  } else output.classification = output.candidate_expressions.empty() ? "NO_MATCH" : "STRUCTURAL_WITH_OPEN_CONSTRAINTS";
  return output;
}

Layer22ScalingPoint scaling_point(std::size_t count) {
  std::vector<std::tuple<std::string, TypeRef, TypeRef>> operators;
  for (std::size_t index = 0; index < count; ++index)
    operators.emplace_back("op." + std::to_string(index), TypeRef::named("V"), TypeRef::named("V"));
  auto problem = base_problem(controlled_theory("layer22-scaling-v1", operators), empty_context(), named_operator("V", "V"));
  const auto left = Expression::operator_reference("op.0");
  const auto right = Expression::operator_reference("op.1");
  set_target(problem, JudgmentKind::GenericRelation, "commutator_form", {goal_variable(problem), left, right});

  generation::ConstructorGrammarPolicy legacy_policy;
  legacy_policy.max_depth = 1;
  legacy_policy.max_cost = 8;
  auto legacy_problem = problem;
  legacy_problem.target.kind = JudgmentKind::Definedness;
  legacy_problem.target.relation_name.clear();
  legacy_problem.target.operands = {goal_variable(problem)};
  legacy_problem.target.refresh_id();
  legacy_problem.refresh_id();
  const auto legacy_started = std::chrono::steady_clock::now();
  const auto legacy = generation::Layer21Synthesizer{}.synthesize(legacy_problem, legacy_policy);
  const auto legacy_runtime = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - legacy_started).count();

  ConstraintSearchPolicy constraint_policy;
  constraint_policy.max_depth = 1;
  constraint_policy.max_cost = 8;
  const auto constrained_started = std::chrono::steady_clock::now();
  const auto constrained = ConstraintGuidedSynthesizer{}.synthesize(problem, constraint_policy);
  const auto constrained_runtime = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - constrained_started).count();
  return {count, legacy.candidates.size(), constrained.metrics.raw_constructor_attempts,
          constrained.metrics.branches_avoided_before_child_expansion, constrained.metrics.hard_constraint_prunes,
          constrained.metrics.unknown_branches, constrained.metrics.final_structural_candidates,
          constrained.metrics.peak_frontier, legacy_runtime, constrained_runtime};
}

std::vector<Layer22ScalingPoint> scaling_points() {
  return {scaling_point(3), scaling_point(6), scaling_point(9)};
}

std::string case_json(const Layer22CaseResult& item) {
  std::ostringstream out;
  out << "{\"id\":\"" << json_escape(item.id) << "\",\"category\":\"" << json_escape(item.category)
      << "\",\"classification\":\"" << json_escape(item.classification) << "\",\"scorer_outcome\":\""
      << json_escape(item.scorer_outcome) << "\",\"search_status\":\"" << json_escape(item.search_status)
      << "\",\"target_blind\":" << (item.target_blind ? "true" : "false") << ",\"leakage_free\":"
      << (item.leakage_free ? "true" : "false") << ",\"opaque_id\":" << (item.opaque_id_case ? "true" : "false")
      << ",\"hidden_target\":\"" << json_escape(item.hidden_target) << "\",\"candidate_count\":"
      << item.candidate_expressions.size() << ",\"candidates\":[";
  for (std::size_t i = 0; i < item.candidate_expressions.size(); ++i) {
    if (i) out << ",";
    out << "\"" << json_escape(item.candidate_expressions[i]) << "\"";
  }
  out << "],\"metrics\":{";
  out << "\"raw_constructor_attempts\":" << item.metrics.raw_constructor_attempts
      << ",\"type_compatible\":" << item.metrics.type_compatible_candidates
      << ",\"branches_avoided\":" << item.metrics.branches_avoided_before_child_expansion
      << ",\"hard_prunes\":" << item.metrics.hard_constraint_prunes
      << ",\"unknown\":" << item.metrics.unknown_branches
      << ",\"unsupported\":" << item.metrics.unsupported_constraints
      << ",\"exact\":" << item.metrics.exact_constraint_compatible
      << ",\"retained\":" << item.metrics.final_structural_candidates
      << ",\"peak_frontier\":" << item.metrics.peak_frontier << "},\"proof_obligations\":\""
      << json_escape(item.proof_obligation_summary) << "\",\"notes\":\"" << json_escape(item.notes) << "\"}";
  return out.str();
}

}  // namespace
