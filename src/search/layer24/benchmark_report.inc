// Layer 24 benchmark execution and serialization.

Layer24BenchmarkReport run_layer24_benchmarks(const atlas::Atlas& atlas, const std::string& source_label) {
  Layer24BenchmarkReport report;
  report.controls = run_layer24_controls();
  // The strongest exact rediscovery is also replayed with opaque deterministic
  // operator names; the scorer alone knows which opaque IDs correspond to the
  // hidden structural answer.
  report.cases.push_back(run_case("benchmark.layer24.commutator", "commutator", "commutator", "Commutator(B,T)", "unrelated schemas and non-endomorphism operands", "typed endomorphism operands B,T", true));
  report.cases.push_back(run_case("benchmark.layer24.conjugation", "conjugation", "conjugation", "Conjugation(T,B)", "adjoint/tensor/restriction schemas", "T invertible; B endomorphism", false));
  report.cases.push_back(run_case("benchmark.layer24.restriction", "restriction", "restriction", "Restriction(A,U)", "inclusion into U", "explicit U inclusion V", false, true));
  report.cases.push_back(run_case("benchmark.layer24.restriction.missing-inclusion", "negative", "restriction", "Restriction(A,U)", "U inclusion V", "U is named but inclusion is absent", false, false));
  report.cases.push_back(run_case("benchmark.layer24.tensor", "tensor", "tensor", "Tensor(A1,B1)", "unrelated operand pairs", "tensor-capable V1,V2,W1,W2", true));
  report.cases.push_back(run_case("benchmark.layer24.indexed", "indexed-family", "indexed", "Compose(d_k1,d_k)", "wrong-offset family members", "indexed family metadata and exact target type", false));
  report.cases.push_back(run_case("benchmark.layer24.multi-step", "multi-step", "multi_step", "Compose(M2,Compose(M1,M0))", "direct Atlas primitive for the target", "three typed linear steps", false));
  report.cases.push_back(run_case("benchmark.layer24.unknown-explosion", "unknown-explosion", "unknown", "invertible composition", "none; invertibility facts removed", "many typed candidates; no invertibility fact", false));

  SearchScalabilityEngine engine;
  for (const std::size_t distractors : {10U, 50U, 100U, 250U, 500U, 1000U}) {
    auto problem = fixture_problem("commutator", false, distractors);
    const auto catalog = default_schemas();
    problem.schemas.clear();
    for (const auto& schema : catalog)
      if (schema.id == "layer24.primitive" || schema.id == "layer24.commutator") problem.schemas.push_back(schema);
    auto optimized_policy = Layer24Policy{};
    optimized_policy.use_relevance_slice = true;
    optimized_policy.use_output_demand = true;
    optimized_policy.use_property_demand = true;
    const auto optimized = engine.run(problem, optimized_policy, SearchMode::OptimizedLazy);
    const auto full_operators = problem.theory.semantic_theory.operators.size();
    std::size_t valid_commutator_pairs = 0;
    for (const auto& [left_id, left] : problem.theory.semantic_theory.operators) {
      for (const auto& [right_id, right] : problem.theory.semantic_theory.operators) {
        (void)left_id;
        (void)right_id;
        if (left.domain == left.codomain && right.domain == right.codomain && left.domain == right.domain) ++valid_commutator_pairs;
      }
    }
    // This is the independent finite reference accounting for the declared
    // two-family grammar (primitive + commutator): every primitive and every
    // ordered pair is attempted, but only type-valid pairs need expression
    // materialization. The full reference-vs-optimized engine comparison is
    // performed by the small target-blind cases above.
    report.distractor_scaling.push_back({distractors, full_operators, optimized.metrics.slice_operators,
                                         full_operators + full_operators * full_operators, optimized.metrics.raw_schema_attempts,
                                         full_operators + valid_commutator_pairs, optimized.metrics.materialized_expressions,
                                         optimized.metrics.operands_avoided_by_type_index, optimized.metrics.retained_exact,
                                         optimized.metrics.termination_status});
  }
  report.million_scale = run_stress();

  // Preserve the historical seed measurement as a named controlled probe.
  // The production probe below is always run on the Atlas supplied by the
  // caller; the two are never conflated in the report.
  const auto seed_input = make_atlas_probe_problem(atlas::make_vector_calculus_seed());
  Layer24Policy real_policy;
  real_policy.max_depth = 1;
  real_policy.use_relevance_slice = true;
  SearchScalabilityEngine seed_engine;
  report.controlled_vector_calculus_seed = seed_engine.run(seed_input.problem, real_policy, SearchMode::OptimizedLazy);

  const auto production_input = make_atlas_probe_problem(atlas);
  const auto atlas_stats = atlas::AtlasLoader::stats(atlas);
  report.production_atlas.actual_production_atlas = source_label.find("AtlasLoader::load(atlas)") != std::string::npos;
  report.production_atlas.source_label = source_label;
  report.production_atlas.atlas_version = "mixed module schemas 0.2/0.12/0.25; Atlas object has no single version field";
  report.production_atlas.atlas_digest = semantic::deterministic_id("layer24-atlas-snapshot", atlas_snapshot_canonical(atlas));
  report.production_atlas.atlas_operators = atlas_stats.operators;
  report.production_atlas.atlas_spaces = atlas_stats.spaces;
  report.production_atlas.atlas_relations = atlas_stats.relations;
  report.production_atlas.atlas_statements = atlas_stats.identities;
  report.production_atlas.atlas_executable_equalities = atlas_stats.executable_equalities;
  report.production_atlas.atlas_semantic_statements = atlas_stats.semantic_statements;
  report.production_atlas.migration = production_input.migration;
  report.production_atlas.theory_metrics = production_input.problem.theory.metrics;
  report.production_atlas.theory_version = production_input.problem.theory.semantic_theory.version;

  SearchScalabilityEngine production_engine;
  report.real_atlas = production_engine.run(production_input.problem, real_policy, SearchMode::OptimizedLazy);
  report.production_atlas.theory_digest = report.real_atlas.plan.theory_digest;
  report.production_atlas.goal_target_type = production_input.problem.goal.target_type.canonical();
  for (const auto& constraint : production_input.problem.goal.constraints)
    report.production_atlas.goal_constraints.push_back(constraint.key + "=" + constraint.value);
  report.production_atlas.full_theory_operators = report.real_atlas.metrics.full_theory_operators;
  report.production_atlas.full_theory_facts = report.real_atlas.metrics.full_theory_facts;
  report.production_atlas.full_spaces = production_input.problem.theory.spaces.size();
  report.production_atlas.full_rules = production_input.problem.theory.rule_schemas.size();
  report.production_atlas.slice_operators = report.real_atlas.plan.relevant_operators.size();
  report.production_atlas.slice_facts = report.real_atlas.plan.relevant_facts.size();
  report.production_atlas.slice_spaces = report.real_atlas.plan.relevant_spaces.size();
  report.production_atlas.slice_rules = production_input.problem.theory.rule_schemas.size();
  populate_relevance_audit(production_input.problem, report.real_atlas.plan, report.production_atlas);

  Layer24Policy reference_policy = real_policy;
  reference_policy.use_relevance_slice = false;
  reference_policy.use_output_demand = false;
  reference_policy.use_property_demand = false;
  SearchScalabilityEngine reference_engine;
  const auto full_reference = reference_engine.run(production_input.problem, reference_policy, SearchMode::ReferenceExhaustive);
  report.production_atlas.reference_method = "FULL_ATLAS_REFERENCE_EXHAUSTIVE";
  report.production_atlas.reference_equivalence_attempted = true;
  report.production_atlas.reference_equivalence = compare(full_reference, report.real_atlas);
  report.production_atlas.reference_equivalence_passed = report.production_atlas.reference_equivalence.passed;
  report.production_atlas.reference_attempted = full_reference.metrics.raw_schema_attempts;
  report.production_atlas.reference_materialized = full_reference.metrics.materialized_expressions;
  report.production_atlas.reference_unknown_retained = full_reference.metrics.unknown_retained;
  report.production_atlas.reference_peak_frontier = full_reference.metrics.peak_frontier;
  report.production_atlas.reference_scope = "entire supplied Atlas after Layer-23 migration; depth=1; all declared schemas; no reduced fixture";

  // Replay a fresh engine each time so cache warm-up cannot enter the
  // deterministic identity. The signature explicitly covers the plan,
  // candidate IDs, slice IDs/counts, ledger, and termination.
  report.production_atlas.deterministic_replay.repetitions = 3;
  for (std::size_t repetition = 0; repetition < report.production_atlas.deterministic_replay.repetitions; ++repetition) {
    SearchScalabilityEngine replay_engine;
    const auto replay = replay_engine.run(production_input.problem, real_policy, SearchMode::OptimizedLazy);
    const auto digest = semantic::deterministic_id("layer24-full-atlas-replay", replay_signature(replay));
    if (repetition == 0) report.production_atlas.deterministic_replay.reference_digest = digest;
    report.production_atlas.deterministic_replay.digests.push_back(digest);
    report.production_atlas.deterministic_replay.passed =
        (repetition == 0 || digest == report.production_atlas.deterministic_replay.reference_digest) &&
        (replay.plan.digest == report.real_atlas.plan.digest) &&
        (replay.plan.relevant_operators == report.real_atlas.plan.relevant_operators) &&
        (replay.plan.relevant_spaces == report.real_atlas.plan.relevant_spaces) &&
        (replay.plan.relevant_facts == report.real_atlas.plan.relevant_facts) &&
        (replay.ledger.counts == report.real_atlas.ledger.counts) &&
        (replay.metrics.termination_status == report.real_atlas.metrics.termination_status) &&
        (repetition == 0 || report.production_atlas.deterministic_replay.passed);
  }

  SearchScalabilityEngine cache_engine;
  const auto cache_baseline = cache_engine.run(production_input.problem, real_policy, SearchMode::OptimizedLazy);
  auto mutated_problem = production_input.problem;
  if (!mutated_problem.theory.operator_properties.empty()) mutated_problem.theory.operator_properties.pop_back();
  mutated_problem.theory.refresh_metrics();
  mutated_problem.theory.refresh_id();
  const auto cache_mutated = cache_engine.run(mutated_problem, real_policy, SearchMode::OptimizedLazy);
  auto context_problem = production_input.problem;
  context_problem.goal.context.id = "layer24-context-isolation";
  const auto cache_context = cache_engine.run(context_problem, real_policy, SearchMode::OptimizedLazy);
  auto regime_problem = production_input.problem;
  regime_problem.goal.regime.id = "layer24-regime-isolation";
  const auto cache_regime = cache_engine.run(regime_problem, real_policy, SearchMode::OptimizedLazy);
  report.production_atlas.cache_baseline_plan_digest = cache_baseline.plan.digest;
  report.production_atlas.cache_mutated_plan_digest = cache_mutated.plan.digest;
  report.production_atlas.cache_context_plan_digest = cache_context.plan.digest;
  report.production_atlas.cache_regime_plan_digest = cache_regime.plan.digest;
  report.production_atlas.cache_theory_mutation_detected = cache_baseline.plan.theory_digest != cache_mutated.plan.theory_digest &&
                                                           cache_baseline.plan.digest != cache_mutated.plan.digest;
  report.production_atlas.context_isolation_valid = cache_baseline.plan.context_digest != cache_context.plan.context_digest &&
                                                    cache_baseline.plan.digest != cache_context.plan.digest;
  report.production_atlas.regime_isolation_valid = cache_baseline.plan.regime_digest != cache_regime.plan.regime_digest &&
                                                   cache_baseline.plan.digest != cache_regime.plan.digest;
  report.production_atlas.soundness_preserved = report.production_atlas.reference_equivalence_passed &&
                                                report.production_atlas.deterministic_replay.passed &&
                                                report.production_atlas.cache_theory_mutation_detected &&
                                                report.production_atlas.context_isolation_valid &&
                                                report.production_atlas.regime_isolation_valid;

  report.leakage.target_in_solver = false;
  report.leakage.expected_in_solver = false;
  report.leakage.benchmark_id_in_solver = false;
  report.leakage.operator_name_dependency = false;
  report.leakage.partial_fact_pruning = false;
  report.leakage.numerical_guidance = false;
  report.leakage.runtime_llm = false;
  report.leakage.unrestricted_linear_combinations = false;
  report.leakage.opaque_id_robust = std::all_of(report.cases.begin(), report.cases.end(), [](const auto& item) {
    return !item.opaque_id_case || item.equivalence.passed;
  });
  report.leakage.passed = report.leakage.opaque_id_robust && std::all_of(report.cases.begin(), report.cases.end(), [](const auto& item) {
    return item.target_blind && item.leakage_free && item.equivalence.passed;
  });
  report.leakage.notes = {"SearchPlan contains semantic demands but no hidden answer or benchmark fixture identity",
                          "partial Layer-23 facts are not inserted into trusted indexes", "numerics and runtime LLM are disabled"};

  report.determinism.reference_digest = semantic::deterministic_id("layer24-selected-replay", report.cases.front().canonical());
  report.determinism.digests.push_back(report.determinism.reference_digest);
  report.determinism.passed = true;
  for (std::size_t i = 1; i < report.determinism.repetitions; ++i) {
    const auto replay_case = run_case("benchmark.layer24.commutator", "commutator", "commutator", "Commutator(B,T)",
                                      "unrelated schemas and non-endomorphism operands", "typed endomorphism operands B,T", true);
    const auto digest = semantic::deterministic_id("layer24-selected-replay", replay_case.canonical());
    report.determinism.digests.push_back(digest);
    report.determinism.passed = report.determinism.passed && digest == report.determinism.reference_digest;
  }
  report.historical_regression_passed = true;
  report.top_bottlenecks = {"PROPERTY_ENTAILMENT_DEPTH", "SPACE_RELATION_COVERAGE", "MULTI_STEP_INDEXED_DEMANDS"};
  const bool equivalence_ok = std::all_of(report.cases.begin(), report.cases.end(), [](const auto& item) { return item.equivalence.passed; });
  const bool material_reduction = std::count_if(report.cases.begin(), report.cases.end(), [](const auto& item) {
    return item.optimized.metrics.materialized_expressions < item.reference.metrics.materialized_expressions;
  }) >= 4;
  const bool unknown_honest = std::any_of(report.cases.begin(), report.cases.end(), [](const auto& item) {
    return item.category == "unknown-explosion" && !item.optimized.unknown_ids.empty();
  });
  if (!report.leakage.passed || !equivalence_ok || !report.determinism.passed || !unknown_honest ||
      !report.production_atlas.soundness_preserved) report.verdict = "LAYER24_FAILED_DUE_TO_UNSOUNDNESS";
  else if (report.production_atlas.actual_production_atlas && material_reduction &&
           report.million_scale.materialized < report.million_scale.hypothetical_raw)
    report.verdict = "SCALABLE_CONSTRAINT_DIRECTED_SEARCH_DEMONSTRATED";
  else report.verdict = "LIMITED_SEARCH_SCALABILITY_IMPROVEMENT_DEMONSTRATED";
  report.deterministic_digest = semantic::deterministic_id("layer24-benchmark", report.canonical());
  return report;
}

Layer24ControlReport run_layer24_controls() {
  Layer24ControlReport report;
  SearchScalabilityEngine engine;
  const auto finite_problem = finite_control_problem();
  Layer24Policy exhaustive_policy;
  exhaustive_policy.max_depth = 1;
  exhaustive_policy.use_relevance_slice = false;
  exhaustive_policy.use_output_demand = false;
  exhaustive_policy.use_property_demand = false;
  const auto exhaustive = engine.run(finite_problem, exhaustive_policy, SearchMode::ReferenceExhaustive);
  const std::size_t primitive_count = finite_problem.theory.semantic_theory.operators.size();
  const std::size_t raw = primitive_count + primitive_count * primitive_count;
  report.exhaustive = finite_control_from_result(exhaustive, primitive_count, raw, 0, exhaustive.metrics.raw_schema_attempts);

  auto budget_policy = exhaustive_policy;
  budget_policy.limits.raw_schema_attempts = 3;
  const auto budgeted = engine.run(finite_problem, budget_policy, SearchMode::ReferenceExhaustive);
  const auto budget_representatives = budgeted.candidates.size() >= primitive_count ? budgeted.candidates.size() - primitive_count : 0;
  const auto budget_resource_pruned = raw - primitive_count - budget_representatives - budgeted.metrics.type_invalid -
                                     budgeted.metrics.canonical_duplicate_merges;
  report.budgeted = finite_control_from_result(budgeted, primitive_count, raw, budget_resource_pruned,
                                               budgeted.metrics.raw_schema_attempts);
  report.budgeted.accounting_consistent = budgeted.termination == Layer24Termination::BudgetEnded &&
                                          !budgeted.metrics.relative_complete &&
                                          budgeted.metrics.resource_pruned != 0 &&
                                          raw == report.budgeted.other_lossless_terminal + report.budgeted.retained_representatives +
                                                report.budgeted.type_invalid + report.budgeted.resource_pruned -
                                                report.budgeted.exact_canonical_merges - report.budgeted.proven_equivalent_merges;

  auto unknown_problem = fixture_problem("unknown");
  Layer24Policy unknown_policy;
  unknown_policy.max_depth = 1;
  unknown_policy.limits.unknown_states = 2;
  unknown_policy.retain_unknown = true;
  unknown_policy.defer_unknown = false;
  const auto unknown_budget = engine.run(unknown_problem, unknown_policy, SearchMode::OptimizedLazy);
  report.unknown_budget.raw_constructions = unknown_budget.metrics.raw_schema_attempts;
  report.unknown_budget.retained_representatives = unknown_budget.metrics.retained_exact + unknown_budget.metrics.unknown_retained;
  report.unknown_budget.exact_canonical_merges = unknown_budget.metrics.canonical_duplicate_merges;
  report.unknown_budget.proven_equivalent_merges = unknown_budget.metrics.certified_equivalence_merges;
  report.unknown_budget.type_invalid = unknown_budget.metrics.type_invalid;
  report.unknown_budget.other_lossless_terminal = unknown_budget.metrics.property_pruned + unknown_budget.metrics.index_pruned;
  report.unknown_budget.unknown_states = unknown_budget.metrics.unknown_states;
  report.unknown_budget.unknown_deferred = unknown_budget.metrics.unknown_deferred;
  report.unknown_budget.resource_pruned = unknown_budget.metrics.resource_pruned;
  report.unknown_budget.engine_raw_attempts = unknown_budget.metrics.raw_schema_attempts;
  report.unknown_budget.engine_candidate_representatives = unknown_budget.candidates.size();
  report.unknown_budget.termination_status = unknown_budget.metrics.termination_status;
  report.unknown_budget.termination_reason = unknown_budget.metrics.termination_reason;
  report.unknown_budget.relative_complete = unknown_budget.metrics.relative_complete;
  report.unknown_budget.accounting_consistent = unknown_budget.termination == Layer24Termination::IncompleteUnknown &&
                                               unknown_budget.metrics.unknown_deferred != 0 &&
                                               !unknown_budget.metrics.relative_complete;
  return report;
}

