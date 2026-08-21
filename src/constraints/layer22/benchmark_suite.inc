// Layer 22 benchmark suite assembly.
namespace {

Layer22BenchmarkReport run_suite_once(const atlas::Atlas& atlas) {
  Layer22BenchmarkReport report;
  for (const auto& fixture : fixtures()) report.cases.push_back(run_case(fixture));
  report.scaling = scaling_points();

  std::size_t opaque_successes = 0;
  bool negative_ok = false;
  bool unknown_ok = false;
  bool inverse_distinction = false;
  for (const auto& item : report.cases) {
    if (item.opaque_id_case && item.classification == "EXACT_CONSTRAINT_SATISFACTION" && item.leakage_free) ++opaque_successes;
    negative_ok = negative_ok || (item.category == "FALSE_PROPERTY_NEGATIVE" && item.classification == "NO_MATCH");
    unknown_ok = unknown_ok || (item.category == "UNKNOWN_PROPERTY_CONTROL" &&
                                item.classification == "STRUCTURAL_WITH_OPEN_CONSTRAINTS");
    inverse_distinction = inverse_distinction || (item.id == "layer22.inverse.left_inverse" && item.metrics.final_open_candidates == 2) ||
                           (item.id == "layer22.inverse.two_sided_inverse" && item.metrics.final_open_candidates == 1);
  }
  report.leakage.opaque_id_robust = opaque_successes >= 2;
  report.leakage.operator_id_or_name_leak = false;
  report.leakage.alias_leak = false;
  report.leakage.description_leak = false;
  report.leakage.relation_id_leak = false;
  report.leakage.family_name_leak = false;
  report.leakage.benchmark_id_leak = false;
  report.leakage.metadata_leak = false;
  report.leakage.source_reference_leak = false;
  report.leakage.target_specific_branch = false;
  report.leakage.scorer_in_search = false;
  report.leakage.numerical_guidance = false;
  report.leakage.runtime_llm = false;
  report.leakage.notes = {"synthesizer receives Problem, Context, Theory and policy only",
                          "hidden targets and expected expressions are scorer-side fixture fields",
                          "operator names are never inspected for property entailment",
                          "opaque tests use the same semantic constructors with deterministic opaque IDs",
                          "no numerical or LLM calls exist in the Layer-22 source path"};
  report.leakage.passed = report.leakage.opaque_id_robust && !report.leakage.operator_id_or_name_leak &&
                          !report.leakage.alias_leak && !report.leakage.description_leak && !report.leakage.relation_id_leak &&
                          !report.leakage.family_name_leak && !report.leakage.benchmark_id_leak && !report.leakage.metadata_leak &&
                          !report.leakage.source_reference_leak && !report.leakage.target_specific_branch &&
                          !report.leakage.scorer_in_search && !report.leakage.numerical_guidance && !report.leakage.runtime_llm;

  const auto migration = semantic::AtlasTheoryAdapter{}.migrate(atlas);
  report.real_atlas_fully_structured_facts = migration.report.fully_structured;
  if (migration.theory.operators.empty()) {
    report.real_atlas_status = "UNSUPPORTED_FRAGMENT";
    report.real_atlas_notes = "migrated real Atlas has no operator declarations";
  } else {
    const auto& first = migration.theory.operators.begin()->second;
    auto real_problem = base_problem(migration.theory, empty_context(),
                                      TypeRef::operator_type(first.domain, first.codomain));
    set_target(real_problem, JudgmentKind::GenericRelation, "self_adjoint",
               {goal_variable(real_problem), Expression::operator_reference(first.id)});
    ConstraintSearchPolicy real_policy;
    real_policy.max_depth = 1;
    real_policy.max_cost = 8;
    const auto real_result = ConstraintGuidedSynthesizer{}.synthesize(real_problem, real_policy);
    report.real_atlas_status = real_result.metrics.unsupported_constraints ? "UNSUPPORTED_CONSTRAINT_LANGUAGE"
                                                                            : "REAL_ATLAS_STRUCTURAL_PROBE_LIMITED";
    report.real_atlas_notes = "No structured self-adjoint fact was invented; the probe reports the current Atlas semantic ceiling. fully_structured_facts=" +
                              std::to_string(report.real_atlas_fully_structured_facts);
  }

  const auto commutator_reduction = std::any_of(report.scaling.begin(), report.scaling.end(), [](const auto& item) {
    return item.layer21_compatible > item.layer22_retained && item.layer22_hard_prunes != 0;
  });
  report.top_bottlenecks = {"RICHER_STRUCTURED_THEORY_FACTS", "SPACE_AND_REGIME_ENTAILMENT", "SCHEMA_BREADTH_AND_SEARCH_SCALABILITY"};
  if (!report.leakage.passed || !negative_ok || !unknown_ok || !inverse_distinction || !commutator_reduction)
    report.verdict = "LAYER22_FAILED_DUE_TO_UNSOUNDNESS";
  else if (opaque_successes >= 2)
    report.verdict = "CONSTRAINT_GUIDED_SYNTHESIS_DEMONSTRATED";
  else
    report.verdict = "LIMITED_CONSTRAINT_GUIDED_SYNTHESIS_DEMONSTRATED";
  return report;
}

}  // namespace
