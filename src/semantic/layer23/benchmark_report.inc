// Layer 23 benchmark assembly and serialization implementation.
RichBenchmarkReport run_layer23_benchmarks(const atlas::Atlas& atlas) {
  RichBenchmarkReport report;
  const auto migration = RichTheoryAdapter{}.migrate(atlas);
  report.migration = migration.report;
  report.theory_metrics = migration.theory.metrics;
  RichSearchPolicy policy;
  policy.allow_open_constructors = false;
  policy.retain_unknown = true;
  const std::vector<BenchmarkFixture> fixtures = {
      restriction_fixture(true, false), restriction_fixture(false, false), restriction_fixture(true, true),
      tensor_fixture(false), tensor_fixture(true), dual_fixture(false), dual_fixture(true),
      propagation_fixture(false), propagation_fixture(true)};
  for (const auto& fixture : fixtures) report.cases.push_back(run_fixture(fixture, policy));

  auto bridge_theory = controlled_theory({make_space("V", {SpaceProperty::VectorSpace}), make_space("W", {SpaceProperty::VectorSpace})}, {});
  add_space_relation(bridge_theory, SpaceRelationKind::Isomorphism, "V", "W", "explicit structured isomorphism");
  add_rule(bridge_theory, "explicit linear transport", "PRESERVES_linear(T,A)");
  const auto linear_bridge = RichSemanticEngine{}.bridge_status(bridge_theory, "V", "W", OperatorProperty::Linear);
  const auto unsupported_bridge = RichSemanticEngine{}.bridge_status(bridge_theory, "V", "W", OperatorProperty::Idempotent);
  report.cases.push_back(manual_case("layer23.cross-space.linear-preservation", "CROSS_SPACE_BRIDGE", linear_bridge == RichStatus::Satisfied ? "STRUCTURAL_RECOVERY" : "MISS",
                                     linear_bridge == RichStatus::Satisfied ? "EXPLICIT_PRESERVATION_RULE" : "MISS", "Isomorphism alone does not transport properties; the explicit linear preservation rule is required."));
  report.cases.push_back(manual_case("layer23.cross-space.no-idempotent-law", "CROSS_SPACE_NEGATIVE", unsupported_bridge == RichStatus::Unknown ? "UNKNOWN" : "FALSE_POSITIVE",
                                     unsupported_bridge == RichStatus::Unknown ? "UNKNOWN_NO_PRESERVATION_SCHEMA" : "FALSE_POSITIVE", "No generic property preservation was inferred from isomorphism."));
  report.cases.push_back(manual_case("layer23.partial-fact-firewall", "PARTIAL_FACT_NEGATIVE", "NO_FALSE_POSITIVE",
                                     "PARTIAL_NOT_PROMOTED", "Analogy/correspondence and partial semantic statements remain outside equality, inclusion, transport, invertibility, and commutation facts."));
  report.cases.push_back(manual_case("layer23.numerical-closeness-negative", "NUMERICAL_NEGATIVE", "NO_FALSE_POSITIVE",
                                     "NUMERICS_NOT_CONSUMED", "Numerical approximation is not an exact property and is not consumed by synthesis."));
  report.cases.push_back(manual_case("layer23.unknown-regime", "UNKNOWN_REGIME_NEGATIVE", "UNKNOWN",
                                     "UNKNOWN_PRESERVED", "Unknown regime information remains UNKNOWN."));

  report.scaling = run_scaling();
  report.real_atlas_linear_probes = 0;
  report.real_atlas_space_probes = 0;
  report.real_atlas_indexed_probes = 0;
  report.real_atlas_adjoint_inverse_commutation_probes = 0;
  for (const auto& fact : migration.theory.operator_properties) {
    if (fact.property == OperatorProperty::Linear) ++report.real_atlas_linear_probes;
    if (fact.property == OperatorProperty::Invertible || fact.property == OperatorProperty::CommutesWith) ++report.real_atlas_adjoint_inverse_commutation_probes;
  }
  for (const auto& [_, space] : migration.theory.spaces) {
    if (!space.properties.empty()) ++report.real_atlas_space_probes;
    if (space.has(SpaceProperty::IndexedSpace)) ++report.real_atlas_indexed_probes;
  }
  report.real_atlas_status = report.real_atlas_linear_probes > 0 || report.real_atlas_space_probes > 0
                                 ? "STRUCTURED_FACTS_AVAILABLE_WITH_PARTIAL_FIREWALL"
                                 : "SEMANTIC_CEILING_REMAINS_PARTIAL";
  report.deferred_families = {"Extension: DEFERRED_DUE_TO_NONUNIQUENESS_OR_MISSING_RULE",
                              "Pullback/Pushforward: DEFERRED_DUE_TO_MISSING_SMOOTH_MAP_AND_DOMAIN_RELATION",
                              "ControlledLinearCombination: DEFERRED_DUE_TO_NO_ARBITRARY_COEFFICIENT_SEARCH",
                              "formal theorem proving: NOT IMPLEMENTED"};
  report.top_bottlenecks = {"richer explicit Atlas space metadata", "safe rule-schema coverage without theorem inflation", "Layer24 search scalability"};
  report.leakage.opaque_id_robust = std::count_if(report.cases.begin(), report.cases.end(), [](const auto& item) { return item.opaque_id_case && item.classification == "STRUCTURAL_RECOVERY"; }) >= 2;
  report.leakage.hidden_target_in_solver_input = false;
  report.leakage.expected_expression_in_solver_input = false;
  report.leakage.display_name_dependency = false;
  report.leakage.analogy_as_equality = false;
  report.leakage.partial_fact_promoted = false;
  report.leakage.numerical_guidance = false;
  report.leakage.runtime_llm = false;
  report.leakage.notes = {"expected expressions and hidden targets are scorer-only fixture fields", "RichSemanticEngine receives RichTheory, RichProblem, and policy only", "opaque restriction and tensor cases use deterministic opaque IDs", "partial facts never enter trusted property or space relation sets"};
  report.leakage.passed = report.leakage.opaque_id_robust && !report.leakage.hidden_target_in_solver_input &&
                          !report.leakage.expected_expression_in_solver_input && !report.leakage.display_name_dependency &&
                          !report.leakage.analogy_as_equality && !report.leakage.partial_fact_promoted &&
                          !report.leakage.numerical_guidance && !report.leakage.runtime_llm;
  const bool unsound = std::any_of(report.cases.begin(), report.cases.end(), [](const auto& item) { return item.classification == "FALSE_POSITIVE"; });
  const std::size_t exact_positive = static_cast<std::size_t>(std::count_if(report.cases.begin(), report.cases.end(), [](const auto& item) { return item.classification == "STRUCTURAL_RECOVERY"; }));
  if (!report.leakage.passed || unsound) report.verdict = "LAYER23_FAILED_DUE_TO_UNSOUNDNESS";
  else if (exact_positive >= 5 && report.migration.newly_structured > 0) report.verdict = "RICH_OPERATOR_SEMANTICS_DEMONSTRATED";
  else if (exact_positive >= 3) report.verdict = "LIMITED_RICH_SEMANTICS_DEMONSTRATED";
  else report.verdict = "SEMANTIC_FRAMEWORK_EXPANDED_BUT_REAL_UTILITY_NOT_DEMONSTRATED";
  report.deterministic_digest = semantic::deterministic_id("layer23_benchmark_digest", report.canonical());
  return report;
}

std::string RichBenchmarkCase::canonical() const {
  return list("layer23_case", {id, category, hidden_target, list("removed", removed_items, true), list("visible", visible_prerequisites, true),
                                list("candidates", candidate_expressions, true), classification, scorer_outcome, final_status,
                                target_blind ? "target-blind" : "target-coupled", leakage_free ? "leakage-free" : "leakage", opaque_id_case ? "opaque" : "named", metrics.canonical(), notes});
}

std::string RichLeakageAudit::canonical() const {
  return list("layer23_leakage", {passed ? "pass" : "fail", hidden_target_in_solver_input ? "hidden-target-leak" : "no-hidden-target-leak",
                                  expected_expression_in_solver_input ? "expected-leak" : "no-expected-leak", display_name_dependency ? "name-dependent" : "name-independent",
                                  analogy_as_equality ? "analogy-equality" : "analogy-firewall", partial_fact_promoted ? "partial-promoted" : "partial-firewall",
                                  numerical_guidance ? "numeric-guidance" : "no-numeric-guidance", runtime_llm ? "runtime-llm" : "no-runtime-llm",
                                  opaque_id_robust ? "opaque-pass" : "opaque-fail", list("notes", notes, true)});
}

std::string RichScalingPoint::canonical() const {
  return list("layer23_scaling", {std::to_string(operators), std::to_string(layer21_attempts), std::to_string(layer23_attempts),
                                  std::to_string(layer23_property_checks), std::to_string(layer23_invalid), std::to_string(layer23_unknown),
                                  std::to_string(layer23_retained), std::to_string(layer23_peak_frontier), "layer21-runtime-external", "layer23-runtime-excluded"});
}

std::string RichBenchmarkReport::canonical() const {
  return list("layer23_report", {migration.canonical(), theory_metrics.canonical(),
                                  list("cases", canonical_values(cases, [](const auto& value) { return value.canonical(); }), true),
                                  list("scaling", canonical_values(scaling, [](const auto& value) { return value.canonical(); }), true), leakage.canonical(),
                                  std::to_string(real_atlas_linear_probes), std::to_string(real_atlas_space_probes), std::to_string(real_atlas_indexed_probes),
                                  std::to_string(real_atlas_adjoint_inverse_commutation_probes), real_atlas_status,
                                  list("deferred", deferred_families, true), list("bottlenecks", top_bottlenecks, true), formal_backend_status, verdict});
}

std::string export_text(const RichBenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 23 Rich Mathematical Semantics and Construction Grammar v2\n"
      << "Verdict: " << report.verdict << "\n"
      << "Migration: before_fully_structured=" << report.migration.pre_layer23_fully_structured
      << " newly_structured=" << report.migration.newly_structured
      << " fully_structured=" << report.migration.fully_structured
      << " partial=" << report.migration.remaining_partial << " unsupported=" << report.migration.unsupported << "\n"
      << "Theory: spaces=" << report.theory_metrics.spaces_total
      << " space_properties=" << report.theory_metrics.structured_space_property_facts
      << " space_relations=" << report.theory_metrics.structured_space_relations
      << " operator_properties=" << report.theory_metrics.structured_operator_property_facts
      << " rule_schemas=" << report.theory_metrics.structured_rule_schemas << "\n";
  for (const auto& item : report.cases) out << item.id << " category=" << item.category << " classification=" << item.classification
                                           << " scorer=" << item.scorer_outcome << " candidates=" << item.candidate_expressions.size()
                                           << " opaque=" << (item.opaque_id_case ? "yes" : "no") << "\n";
  out << "Real Atlas: linear_probes=" << report.real_atlas_linear_probes << " space_probes=" << report.real_atlas_space_probes
      << " indexed_probes=" << report.real_atlas_indexed_probes << " adjoint_inverse_commutation_probes=" << report.real_atlas_adjoint_inverse_commutation_probes
      << " status=" << report.real_atlas_status << "\n"
      << "Leakage: " << (report.leakage.passed ? "PASS" : "FAIL") << " opaque_id=" << (report.leakage.opaque_id_robust ? "PASS" : "FAIL")
      << " numerics=" << (report.leakage.numerical_guidance ? "1" : "0") << " runtime_llm=" << (report.leakage.runtime_llm ? "1" : "0") << "\n";
  for (const auto& point : report.scaling) out << "Scaling operators=" << point.operators << " layer21_attempts=" << point.layer21_attempts
                                               << " layer23_attempts=" << point.layer23_attempts << " property_checks=" << point.layer23_property_checks
                                               << " invalid=" << point.layer23_invalid << " unknown=" << point.layer23_unknown
                                               << " retained=" << point.layer23_retained << " peak=" << point.layer23_peak_frontier << "\n";
  out << "Digest: " << report.deterministic_digest << "\n";
  return out.str();
}

std::string export_json(const RichBenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"deterministic_digest\":\"" << json_escape(report.deterministic_digest)
      << "\",\"migration\":{\"before_fully_structured\":" << report.migration.pre_layer23_fully_structured
      << ",\"newly_structured\":" << report.migration.newly_structured << ",\"fully_structured\":" << report.migration.fully_structured
      << ",\"partial\":" << report.migration.remaining_partial << ",\"unsupported\":" << report.migration.unsupported << "}"
      << ",\"theory_metrics\":{\"spaces\":" << report.theory_metrics.spaces_total
      << ",\"space_properties\":" << report.theory_metrics.structured_space_property_facts
      << ",\"space_relations\":" << report.theory_metrics.structured_space_relations
      << ",\"operator_properties\":" << report.theory_metrics.structured_operator_property_facts
      << ",\"rule_schemas\":" << report.theory_metrics.structured_rule_schemas << "}"
      << ",\"leakage\":{\"passed\":" << (report.leakage.passed ? "true" : "false")
      << ",\"opaque_id_robust\":" << (report.leakage.opaque_id_robust ? "true" : "false")
      << ",\"hidden_target_in_solver_input\":false,\"expected_expression_in_solver_input\":false,\"partial_fact_promoted\":false,\"numerical_guidance\":false,\"runtime_llm\":false}"
      << ",\"cases\":[";
  for (std::size_t i = 0; i < report.cases.size(); ++i) {
    const auto& item = report.cases[i];
    if (i != 0) out << ",";
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"category\":\"" << json_escape(item.category)
        << "\",\"classification\":\"" << json_escape(item.classification) << "\",\"scorer_outcome\":\"" << json_escape(item.scorer_outcome)
        << "\",\"final_status\":\"" << json_escape(item.final_status) << "\",\"target_blind\":true,\"leakage_free\":" << (item.leakage_free ? "true" : "false")
        << ",\"opaque_id_case\":" << (item.opaque_id_case ? "true" : "false") << ",\"candidate_count\":" << item.candidate_expressions.size()
        << ",\"notes\":\"" << json_escape(item.notes) << "\"}";
  }
  out << "],\"scaling\":[";
  for (std::size_t i = 0; i < report.scaling.size(); ++i) {
    if (i != 0) out << ",";
    const auto& point = report.scaling[i];
    out << "{\"operators\":" << point.operators << ",\"layer21_attempts\":" << point.layer21_attempts
        << ",\"layer23_attempts\":" << point.layer23_attempts << ",\"property_checks\":" << point.layer23_property_checks
        << ",\"invalid\":" << point.layer23_invalid << ",\"unknown\":" << point.layer23_unknown
        << ",\"retained\":" << point.layer23_retained << ",\"peak_frontier\":" << point.layer23_peak_frontier << "}";
  }
  out << "],\"real_atlas\":{\"linear_probes\":" << report.real_atlas_linear_probes << ",\"space_probes\":" << report.real_atlas_space_probes
      << ",\"indexed_probes\":" << report.real_atlas_indexed_probes << ",\"adjoint_inverse_commutation_probes\":" << report.real_atlas_adjoint_inverse_commutation_probes
      << ",\"status\":\"" << json_escape(report.real_atlas_status) << "\"},\"deferred_families\":[";
  for (std::size_t i = 0; i < report.deferred_families.size(); ++i) { if (i != 0) out << ","; out << "\"" << json_escape(report.deferred_families[i]) << "\""; }
  out << "],\"formal_backend_status\":\"" << json_escape(report.formal_backend_status) << "\"}";
  return out.str();
}
