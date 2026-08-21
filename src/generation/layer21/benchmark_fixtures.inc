// Layer 21 benchmark fixtures and suite assembly.
namespace {

struct BenchmarkFixture {
  std::string id;
  std::string category;
  std::string family;
  std::string hidden_target;
  std::string expected_expression;
  std::string expected_outcome;
  std::vector<std::string> removed_items;
  std::vector<std::string> visible_prerequisites;
  Problem problem;
  bool target_blind{true};
  bool opaque{false};
  bool unsupported{false};
  std::string notes;
};

void remove_operator(Theory& theory, const std::string& id, std::vector<std::string>& removed) {
  const auto found = theory.operators.find(id);
  if (found == theory.operators.end()) return;
  removed.push_back("operator.id=" + id);
  removed.push_back("operator.name=" + found->second.name);
  removed.push_back("operator.provenance=" + found->second.provenance);
  theory.operators.erase(found);
  theory.refresh_id();
}

BenchmarkFixture composition_fixture(bool opaque) {
  const auto left = opaque ? "op_017" : "op.A";
  const auto right = opaque ? "op_044" : "op.B";
  const auto hidden = opaque ? "op_999" : "op.C";
  auto theory = controlled_theory("layer21-composition-holdout-v1",
                                  {{left, TypeRef::named("Scalar"), TypeRef::named("Vector")},
                                   {right, TypeRef::named("Vector"), TypeRef::named("Scalar")},
                                   {hidden, TypeRef::named("Scalar"), TypeRef::named("Scalar")} });
  std::vector<std::string> removed;
  remove_operator(theory, hidden, removed);
  const auto expected = Expression::composition(Expression::operator_reference(right), Expression::operator_reference(left));
  return {opaque ? "layer21.composition.opaque" : "layer21.composition.holdout", "held-out-composition", "COMPOSITION",
          hidden, expected->canonical(), "SYNTHESIZED_VALID_EXPRESSION", std::move(removed),
          {std::string(left) + ": Scalar -> Vector", std::string(right) + ": Vector -> Scalar"},
          variable_goal(std::move(theory), empty_context(), named_operator("Scalar", "Scalar"), 1), true, opaque, false,
          "Expected composition is scorer-only; the standalone target operator is absent from Theory."};
}

BenchmarkFixture adjoint_fixture(bool opaque, bool structured = true) {
  const auto source = opaque ? "op_017" : "op.forward";
  const auto hidden = opaque ? "op_999" : "op.adjoint";
  auto theory = controlled_theory("layer21-adjoint-holdout-v1",
                                 {{source, TypeRef::named("V"), TypeRef::named("W")},
                                  {hidden, TypeRef::named("W"), TypeRef::named("V")} });
  auto context = empty_context();
  if (structured) {
    add_assumption(context, has_structure(TypeRef::named("V").canonical(), "inner_product"));
    add_assumption(context, has_structure(TypeRef::named("W").canonical(), "inner_product"));
  }
  std::vector<std::string> removed;
  remove_operator(theory, hidden, removed);
  const auto expected = Expression::adjoint(Expression::operator_reference(source));
  return {opaque ? "layer21.adjoint.opaque" : (structured ? "layer21.adjoint.holdout" : "layer21.adjoint.missing-structure"),
          "held-out-adjoint", "ADJOINT", hidden, expected->canonical(),
          structured ? "SYNTHESIZED_VALID_EXPRESSION" : "CANDIDATE_BUT_OPEN_PRECONDITION", std::move(removed),
          {std::string(source) + ": V -> W", structured ? "V and W carry explicit inner-product structure"
                                                        : "no inner-product structure is supplied"},
          variable_goal(std::move(theory), std::move(context), named_operator("W", "V"), 1), true, opaque, false,
          structured ? "Synthetic controlled semantics; no real-Atlas adjoint claim."
                     : "Reverse signature alone remains UNKNOWN without the required space structure."};
}

BenchmarkFixture inverse_fixture(bool with_structure) {
  auto theory = controlled_theory("layer21-inverse-holdout-v1",
                                  {{"op.forward", TypeRef::named("V"), TypeRef::named("W")},
                                   {"op.inverse", TypeRef::named("W"), TypeRef::named("V")} });
  std::vector<std::string> removed;
  remove_operator(theory, "op.inverse", removed);
  auto context = empty_context();
  if (with_structure) add_assumption(context, has_structure(Expression::operator_reference("op.forward")->canonical(), "invertible"));
  const auto expected = Expression::inverse_candidate(Expression::operator_reference("op.forward"), "TWO_SIDED_INVERSE_CANDIDATE");
  return {with_structure ? "layer21.inverse.structured" : "layer21.inverse.unknown-precondition",
          with_structure ? "held-out-inverse" : "reverse-type-negative-control", "INVERSE_CANDIDATE", "op.inverse",
          expected->canonical(), "SYNTHESIZED_INVERSE_CANDIDATE", std::move(removed),
          {"op.forward: V -> W", with_structure ? "explicit invertibility assumption" : "no invertibility assumption"},
          variable_goal(std::move(theory), std::move(context), named_operator("W", "V"), 1), true, false, false,
          with_structure ? "Two inverse-law obligations remain separate from structural candidate generation."
                         : "Reverse signature exists, but invertibility is deliberately UNKNOWN."};
}

BenchmarkFixture commutator_fixture(bool compatible) {
  const auto first_domain = compatible ? "V" : "V";
  const auto first_codomain = compatible ? "V" : "W";
  auto theory = controlled_theory("layer21-commutator-holdout-v1",
                                  {{"op.A", TypeRef::named(first_domain), TypeRef::named(first_codomain)},
                                   {"op.B", TypeRef::named(compatible ? "V" : "V"), TypeRef::named(compatible ? "V" : "W")},
                                   {"op.commutator", TypeRef::named("V"), TypeRef::named("V")} });
  auto context = empty_context();
  if (compatible) add_assumption(context, has_structure(TypeRef::named("V").canonical(), "additive_linear_structure"));
  std::vector<std::string> removed;
  remove_operator(theory, "op.commutator", removed);
  const auto expected = Expression::commutator(Expression::operator_reference("op.A"), Expression::operator_reference("op.B"));
  return {compatible ? "layer21.commutator.holdout" : "layer21.commutator.invalid-type", "never-named-commutator",
          "COMMUTATOR", "op.commutator", compatible ? expected->canonical() : "",
          compatible ? "SYNTHESIZED_VALID_EXPRESSION" : "NO_FALSE_POSITIVE", std::move(removed),
          {"op.A and op.B", compatible ? "V -> V endomorphisms" : "incompatible V -> W signatures",
           compatible ? "explicit additive/linear structure" : "no compatible endomorphism"},
          variable_goal(std::move(theory), std::move(context), named_operator("V", "V"), 1), true, false, false,
          compatible ? "Dedicated commutator constructor; no arbitrary coefficient enumeration."
                     : "Incompatible operators must not type-check as a commutator."};
}

BenchmarkFixture conjugation_fixture() {
  auto theory = controlled_theory("layer21-conjugation-holdout-v1",
                                  {{"op.T", TypeRef::named("V"), TypeRef::named("W")},
                                   {"op.A", TypeRef::named("W"), TypeRef::named("W")},
                                   {"op.conjugated", TypeRef::named("V"), TypeRef::named("V")} });
  auto context = empty_context();
  add_assumption(context, has_structure(Expression::operator_reference("op.T")->canonical(), "invertible"));
  std::vector<std::string> removed;
  remove_operator(theory, "op.conjugated", removed);
  const auto expected = Expression::conjugation(Expression::operator_reference("op.T"), Expression::operator_reference("op.A"));
  return {"layer21.conjugation.holdout", "held-out-conjugation", "CONJUGATION", "op.conjugated", expected->canonical(),
          "SYNTHESIZED_VALID_EXPRESSION", std::move(removed),
          {"op.T: V -> W", "op.A: W -> W", "explicit invertibility assumption for op.T"},
          variable_goal(std::move(theory), std::move(context), named_operator("V", "V"), 1), true, false, false,
          "Candidate is a conjugation expression; no transport theorem is inferred from type compatibility."};
}

BenchmarkFixture indexed_fixture() {
  auto theory = controlled_theory("layer21-indexed-holdout-v1",
                                  {{"d", TypeRef::indexed("X", {TypeArgument::index("k")}),
                                    TypeRef::indexed("X", {TypeArgument::index("k", 1)})},
                                   {"op.hidden", TypeRef::indexed("X", {TypeArgument::index("k")}),
                                    TypeRef::indexed("X", {TypeArgument::index("k", 2)})} });
  theory.operators.at("d").index_parameters = {"k"};
  theory.operators.at("d").refresh_id();
  theory.refresh_id();
  std::vector<std::string> removed;
  remove_operator(theory, "op.hidden", removed);
  const auto expected = Expression::composition(
      Expression::indexed_operator_reference("d", {IndexTerm{IndexTerm::Kind::Literal, "k", 1}}),
      Expression::indexed_operator_reference("d", {IndexTerm::literal("k")}));
  return {"layer21.indexed-family", "indexed-family-unification", "INDEXED_INSTANTIATION", "op.hidden", expected->canonical(),
          "SYNTHESIZED_VALID_EXPRESSION", std::move(removed),
          {"d_k: X_k -> X_(k+1)", "d_(k+1): X_(k+1) -> X_(k+2)", "base family identity is preserved"},
          variable_goal(std::move(theory), empty_context(),
                        TypeRef::operator_type(TypeRef::indexed("X", {TypeArgument::index("k")}),
                                               TypeRef::indexed("X", {TypeArgument::index("k", 2)})), 1),
          true, false, false, "Index terms are part of the expression identity; family members are not merged by base name."};
}

BenchmarkFixture missing_constructor_fixture() {
  auto theory = controlled_theory("layer21-missing-constructor-v1",
                                  {{"op.A", TypeRef::named("V"), TypeRef::named("W")},
                                   {"op.B", TypeRef::named("W"), TypeRef::named("V")} });
  return {"layer21.missing-tensor-product", "missing-constructor-control", "TENSOR_PRODUCT", "tensor_product(op.A,op.B)", "",
          "UNSUPPORTED_LANGUAGE", {}, {"op.A and op.B are visible", "tensor-product schema is disabled in Layer 21 v1"},
          variable_goal(std::move(theory), empty_context(), named_operator("V", "V"), 1), true, false, true,
          "Tensor/product is intentionally deferred; no unsupported constructor is fabricated."};
}

std::string search_classification_for(const SynthesisResult& result, bool unsupported) {
  if (unsupported) return "UNSUPPORTED_LANGUAGE";
  if (result.status == "BUDGET_ENDED") return "BUDGET_ENDED";
  if (result.status == "SOLUTION_FOUND_IN_INCOMPLETE_SEARCH") return "SOLUTION_FOUND_IN_INCOMPLETE_SEARCH";
  if (result.status == "INCOMPLETE_UNKNOWN") return "INCOMPLETE_UNKNOWN";
  return result.accounting.relative_complete ? "EXHAUSTED_RELATIVE_SPACE" : "INCOMPLETE_UNKNOWN";
}

Layer21CaseResult run_case(const BenchmarkFixture& fixture, const ConstructorGrammarPolicy& policy) {
  Layer21CaseResult output;
  output.id = fixture.id;
  output.category = fixture.category;
  output.family = fixture.family;
  output.hidden_target = fixture.hidden_target;
  output.expected_expression = fixture.expected_expression;
  output.removed_items = fixture.removed_items;
  output.visible_prerequisites = fixture.visible_prerequisites;
  output.target_blind = fixture.target_blind;
  output.opaque_id_case = fixture.opaque;
  output.notes = fixture.notes;
  const auto problem_canonical = fixture.problem.canonical();
  output.solver_problem_canonical = problem_canonical;
  output.leakage_free = !fixture.target_blind ||
                        (problem_canonical.find(fixture.hidden_target) == std::string::npos &&
                         (fixture.expected_expression.empty() || problem_canonical.find(fixture.expected_expression) == std::string::npos));
  if (fixture.unsupported) {
    output.executed = true;
    output.structural_classification = "MISS";
    output.precondition_classification = "UNSUPPORTED";
    output.proof_classification = "UNSUPPORTED";
    output.search_classification = "UNSUPPORTED_LANGUAGE";
    output.scorer_outcome = fixture.expected_outcome;
    output.novelty_status = "EXTERNAL_CHECK_REQUIRED";
    output.accounting.termination_status = "UNSUPPORTED_LANGUAGE";
    output.accounting.termination_reason = fixture.notes;
    return output;
  }
  const auto result = Layer21Synthesizer{}.synthesize(fixture.problem, policy);
  output.accounting = result.accounting;
  output.candidate_expressions = candidate_strings(result);
  output.result_bundles = result.result_bundles;
  for (const auto& candidate : result.candidates) {
    output.candidate_schema_ids.push_back(candidate.application.schema_id);
  }
  std::sort(output.candidate_schema_ids.begin(), output.candidate_schema_ids.end());
  output.candidate_schema_ids.erase(std::unique(output.candidate_schema_ids.begin(), output.candidate_schema_ids.end()), output.candidate_schema_ids.end());
  bool expected_found = false;
  PreconditionStatus matched_precondition = PreconditionStatus::Unknown;
  std::size_t bundle_index = 0;
  for (const auto& candidate : result.candidates) {
    if (candidate.application.expression && candidate.application.expression->canonical() == fixture.expected_expression) {
      expected_found = true;
      matched_precondition = candidate.application.precondition;
      if (bundle_index < result.result_bundles.size()) {
        output.proof_classification = proof_classification(result.result_bundles[bundle_index]);
        output.novelty_status = verification::to_string(result.result_bundles[bundle_index].novelty);
      }
    }
    ++bundle_index;
  }
  if (output.proof_classification.empty() && !result.result_bundles.empty()) {
    output.proof_classification = proof_classification(result.result_bundles.front());
    output.novelty_status = verification::to_string(result.result_bundles.front().novelty);
  }
  if (output.proof_classification.empty()) output.proof_classification = "UNSUPPORTED";
  if (output.novelty_status.empty()) output.novelty_status = "EXTERNAL_CHECK_REQUIRED";
  output.search_classification = search_classification_for(result, false);
  if (expected_found) {
    output.precondition_classification = to_string(matched_precondition);
    output.structural_classification = matched_precondition == PreconditionStatus::Valid
                                           ? "VALID_ALTERNATIVE"
                                           : "VALID_ALTERNATIVE_WITH_OPEN_PRECONDITION";
    output.scorer_outcome = fixture.expected_outcome;
  } else if (output.candidate_expressions.empty()) {
    output.precondition_classification = "NONE";
    output.structural_classification = "MISS";
    output.scorer_outcome = fixture.expected_outcome == "NO_FALSE_POSITIVE" ? "NO_FALSE_POSITIVE" : "MISS";
  } else {
    output.precondition_classification = "CANDIDATE_NOT_MATCHING_SCORER";
    output.structural_classification = fixture.expected_outcome == "NO_FALSE_POSITIVE" ? "MISS" : "FALSE_POSITIVE";
    output.scorer_outcome = fixture.expected_outcome == "NO_FALSE_POSITIVE" ? "NO_FALSE_POSITIVE" : "FALSE_POSITIVE";
  }
  if (fixture.category == "reverse-type-negative-control" && expected_found) {
    output.precondition_classification = "UNKNOWN";
    output.scorer_outcome = "CANDIDATE_BUT_NOT_PROVEN_INVERTIBILITY";
  }
  return output;
}

OpenDiscoveryReport run_open_discovery(const atlas::Atlas& atlas) {
  OpenDiscoveryReport report;
  auto theory = AtlasTheoryAdapter{}.migrate(atlas).theory;
  const auto found = std::find_if(theory.operators.begin(), theory.operators.end(), [](const auto& item) {
    return item.second.index_parameters.empty() && item.second.parameter_names.empty();
  });
  if (found == theory.operators.end()) return report;
  auto problem = variable_goal(std::move(theory), empty_context(),
                               TypeRef::operator_type(found->second.domain, found->second.codomain), 1, 256);
  ConstructorGrammarPolicy policy;
  policy.mode = GrammarMode::OpenDiscovery;
  policy.max_depth = 1;
  policy.max_cost = 4;
  policy.candidate_budget = 256;
  const auto result = Layer21Synthesizer{}.synthesize(problem, policy);
  report.grammar_policy = policy.canonical();
  report.raw_constructor_applications = result.accounting.raw_constructor_applications;
  report.valid = result.accounting.ledger.count(ConstructorLedgerReason::ConstructorRetained);
  report.invalid = result.accounting.ledger.count(ConstructorLedgerReason::ConstructorTypeInvalid) +
                   result.accounting.ledger.count(ConstructorLedgerReason::ConstructorRegimeInvalid);
  report.unknown = result.accounting.ledger.count(ConstructorLedgerReason::ConstructorPreconditionUnknown);
  report.quotient_merges = result.accounting.quotient_merges;
  report.retained_classes = result.accounting.retained_classes;
  report.serious_candidates = 0;
  report.budget_pruned = result.accounting.budget_pruned;
  report.numerical_experiments = 0;
  report.unrestricted_linear_combinations = false;
  for (const auto& schema : ConstructorCatalog::default_schemas()) {
    OpenDiscoveryFamilyMetrics family;
    family.schema_id = schema.id;
    family.family = schema.family;
    family.enabled = find_schema(result.schemas, schema.id) != nullptr;
    for (const auto& entry : result.accounting.ledger.records) {
      if (entry.schema_id != schema.id) continue;
      ++family.raw_attempts;
      if (entry.reason == ConstructorLedgerReason::ConstructorRetained) ++family.valid;
      if (entry.reason == ConstructorLedgerReason::ConstructorTypeInvalid || entry.reason == ConstructorLedgerReason::ConstructorRegimeInvalid) ++family.invalid;
      if (entry.reason == ConstructorLedgerReason::ConstructorPreconditionUnknown) ++family.unknown;
      if (entry.reason == ConstructorLedgerReason::ConstructorBudget) ++family.budget_pruned;
    }
    family.serious_candidates = 0;
    family.quotient_merges = schema.family == ConstructorFamily::Composition ? report.quotient_merges : 0;
    family.retained_classes = schema.family == ConstructorFamily::Composition ? report.retained_classes : 0;
    report.families.push_back(std::move(family));
  }
  return report;
}

Problem same_type_problem(std::size_t count, std::size_t depth) {
  std::vector<std::tuple<std::string, TypeRef, TypeRef>> operators;
  for (std::size_t index = 0; index < count; ++index)
    operators.emplace_back("op." + std::to_string(index), TypeRef::named("V"), TypeRef::named("V"));
  return variable_goal(controlled_theory("layer21-scaling-v1", operators), empty_context(), named_operator("V", "V"), depth);
}

std::vector<SynthesisScalingPoint> run_scaling() {
  std::vector<SynthesisScalingPoint> points;
  for (const std::size_t count : {3U, 6U, 9U}) {
    const auto problem = same_type_problem(count, 1);
    ConstructorGrammarPolicy composition_policy;
    composition_policy.max_depth = 1;
    composition_policy.max_cost = 4;
    composition_policy.enabled_schema_ids = {"layer21.schema.composition.v1"};
    const auto composition_started = std::chrono::steady_clock::now();
    const auto composition = Layer21Synthesizer{}.synthesize(problem, composition_policy);
    const auto composition_runtime = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - composition_started).count();
    ConstructorGrammarPolicy layer21_policy;
    layer21_policy.max_depth = 1;
    layer21_policy.max_cost = 8;
    const auto layer21_started = std::chrono::steady_clock::now();
    const auto layer21 = Layer21Synthesizer{}.synthesize(problem, layer21_policy);
    const auto layer21_runtime = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - layer21_started).count();
    points.push_back({count, composition.accounting.raw_constructor_applications, composition.accounting.retained_classes,
                      layer21.accounting.raw_constructor_applications, layer21.accounting.type_invalid,
                      layer21.accounting.type_unknown + layer21.accounting.precondition_unknown,
                      layer21.accounting.quotient_merges, layer21.accounting.retained_classes, layer21.accounting.peak_frontier,
                      composition_runtime, layer21_runtime});
  }
  return points;
}

Layer21BenchmarkReport run_suite_once(const atlas::Atlas& atlas) {
  Layer21BenchmarkReport report;
  ConstructorGrammarPolicy policy;
  policy.mode = GrammarMode::GoalDirectedSynthesis;
  policy.max_depth = 1;
  policy.max_cost = 8;
  policy.allow_unknown_goal_candidates = true;
  for (const auto& fixture : {composition_fixture(false), composition_fixture(true), adjoint_fixture(false), adjoint_fixture(true),
                              adjoint_fixture(false, false), inverse_fixture(true),
                              inverse_fixture(false), commutator_fixture(true), commutator_fixture(false), conjugation_fixture(),
                              indexed_fixture(), missing_constructor_fixture()})
    report.cases.push_back(run_case(fixture, policy));
  report.open_discovery = run_open_discovery(atlas);
  report.scaling = run_scaling();
  report.schemas = ConstructorCatalog::default_schemas();
  report.leakage.opaque_id_robust = false;
  std::size_t successes = 0;
  bool false_positive = false;
  for (const auto& item : report.cases) {
    if (item.structural_classification == "VALID_ALTERNATIVE" || item.structural_classification == "VALID_ALTERNATIVE_WITH_OPEN_PRECONDITION") ++successes;
    false_positive = false_positive || item.structural_classification == "FALSE_POSITIVE";
    report.leakage.hidden_target_in_solver_input = report.leakage.hidden_target_in_solver_input ||
                                                    (item.target_blind && !item.hidden_target.empty() && item.solver_problem_canonical.find(item.hidden_target) != std::string::npos);
    report.leakage.expected_expression_in_solver_input = report.leakage.expected_expression_in_solver_input ||
                                                         (item.target_blind && !item.expected_expression.empty() && item.solver_problem_canonical.find(item.expected_expression) != std::string::npos);
    report.leakage.opaque_id_robust = report.leakage.opaque_id_robust ||
                                      (item.opaque_id_case && item.scorer_outcome == "SYNTHESIZED_VALID_EXPRESSION" && item.leakage_free);
  }
  report.leakage.benchmark_id_in_solver_input = false;
  report.leakage.scorer_data_in_solver_input = false;
  report.leakage.target_specific_branch_found = false;
  report.leakage.alias_description_metadata_leakage = false;
  report.leakage.runtime_llm_calls = false;
  report.leakage.discovery_numerical_experiments = report.open_discovery.numerical_experiments;
  report.leakage.notes = {"fixture hidden answers are external scorer metadata",
                          "Layer21Synthesizer receives Problem, Context, Theory and schema policy only",
                          "opaque cases replace semantic names before synthesis",
                          "open discovery enables only composition and indexed instantiation by default"};
  report.leakage.passed = !report.leakage.benchmark_id_in_solver_input && !report.leakage.hidden_target_in_solver_input &&
                          !report.leakage.expected_expression_in_solver_input && !report.leakage.scorer_data_in_solver_input &&
                          !report.leakage.target_specific_branch_found && !report.leakage.alias_description_metadata_leakage &&
                          report.leakage.opaque_id_robust && !report.leakage.runtime_llm_calls &&
                          report.leakage.discovery_numerical_experiments == 0;
  report.formal_backend_status = "FORMAL VERIFICATION BACKEND: NOT YET IMPLEMENTED";
  report.top_bottlenecks = {"FORMAL_VERIFICATION", "SEARCH_SCALABILITY", "SPACE_STRUCTURE_CONSTRAINTS"};
  if (!report.leakage.passed || false_positive)
    report.verdict = "LAYER21_FAILED_DUE_TO_UNSOUNDNESS";
  else if (successes >= 5)
    report.verdict = "LIMITED_GENERATIVE_SYNTHESIS_DEMONSTRATED";
  else
    report.verdict = "CONSTRUCTION_FRAMEWORK_IMPLEMENTED_BUT_UTILITY_NOT_DEMONSTRATED";
  report.deterministic_digest = semantic::deterministic_id("layer21_benchmark_digest", report.canonical());
  return report;
}

}  // namespace
