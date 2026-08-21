// Layer 24 result, benchmark, and control model canonicalization.
std::string Layer24DistractorPoint::canonical() const {
  return list("layer24-distractor", {std::to_string(distractors), std::to_string(full_operators), std::to_string(slice_operators),
                                      std::to_string(baseline_attempted), std::to_string(optimized_attempted), std::to_string(baseline_materialized),
                                      std::to_string(optimized_materialized), std::to_string(optimized_operand_skips),
                                      std::to_string(retained), termination_status});
}
std::string Layer24StressResult::canonical() const {
  return list("layer24-stress", {std::to_string(hypothetical_raw), std::to_string(schema_operand_avoided), std::to_string(materialized),
                                  std::to_string(canonical_retained), std::to_string(unknown), std::to_string(resource_pruned),
                                  std::to_string(peak_state_count), termination_status, relative_complete ? "complete" : "incomplete"});
}
std::string Layer24LeakageAudit::canonical() const {
  return list("layer24-leakage", {passed ? "pass" : "fail", target_in_solver ? "target" : "no-target", expected_in_solver ? "expected" : "no-expected",
                                   benchmark_id_in_solver ? "benchmark-id" : "no-benchmark-id", operator_name_dependency ? "names" : "no-names",
                                   partial_fact_pruning ? "partial-prune" : "no-partial-prune", numerical_guidance ? "numerics" : "no-numerics",
                                   runtime_llm ? "llm" : "no-llm", unrestricted_linear_combinations ? "linear-combinations" : "no-linear-combinations",
                                   opaque_id_robust ? "opaque-pass" : "opaque-fail", list("notes", notes, true)});
}
std::string Layer24Determinism::canonical() const { return list("layer24-determinism", {std::to_string(repetitions), passed ? "pass" : "fail", reference_digest, list("digests", digests, true)}); }
std::string Layer24ProductionAtlasReport::canonical() const {
  return list("layer24-production-atlas", {actual_production_atlas ? "production" : "not-production", source_label,
                                            atlas_version, atlas_digest, std::to_string(atlas_operators), std::to_string(atlas_spaces),
                                            std::to_string(atlas_relations), std::to_string(atlas_statements),
                                            std::to_string(atlas_executable_equalities), std::to_string(atlas_semantic_statements),
                                            migration.canonical(), theory_metrics.canonical(), theory_version, theory_digest,
                                            goal_target_type, list("goal", goal_constraints, true), std::to_string(full_theory_operators),
                                            std::to_string(full_theory_facts), std::to_string(full_spaces), std::to_string(full_rules),
                                            std::to_string(slice_operators), std::to_string(slice_facts), std::to_string(slice_spaces),
                                            std::to_string(slice_rules), std::to_string(target_type_dependencies),
                                            std::to_string(target_property_dependencies), std::to_string(constructor_dependencies),
                                            std::to_string(trusted_rule_dependencies), std::to_string(space_relation_dependencies),
                                            std::to_string(context_dependencies), list("slice-audit", slice_inclusion_audit, true),
                                            list("exclusions", exclusion_audit, true), reference_method,
                                            reference_equivalence_attempted ? "reference-attempted" : "reference-not-attempted",
                                            reference_equivalence_passed ? "reference-pass" : "reference-fail", reference_equivalence.canonical(),
                                            std::to_string(reference_attempted), std::to_string(reference_materialized),
                                            std::to_string(reference_unknown_retained), std::to_string(reference_peak_frontier),
                                            reference_scope, deterministic_replay.canonical(), cache_theory_mutation_detected ? "cache-theory-pass" : "cache-theory-fail",
                                            context_isolation_valid ? "cache-context-pass" : "cache-context-fail",
                                            regime_isolation_valid ? "cache-regime-pass" : "cache-regime-fail", cache_baseline_plan_digest,
                                            cache_mutated_plan_digest, cache_context_plan_digest, cache_regime_plan_digest,
                                            soundness_preserved ? "soundness-preserved" : "soundness-failed"});
}
std::string Layer24FiniteControl::canonical() const {
  return list("layer24-finite-control", {std::to_string(raw_constructions), std::to_string(retained_representatives),
                                          std::to_string(exact_canonical_merges), std::to_string(proven_equivalent_merges),
                                          std::to_string(type_invalid), std::to_string(known_consequences),
                                          std::to_string(other_lossless_terminal), std::to_string(unknown_states),
                                          std::to_string(unknown_deferred), std::to_string(resource_pruned),
                                          std::to_string(engine_raw_attempts), std::to_string(engine_candidate_representatives),
                                          termination_status, termination_reason, relative_complete ? "complete" : "incomplete",
                                          accounting_consistent ? "accounting-pass" : "accounting-fail"});
}
std::string Layer24ControlReport::canonical() const { return list("layer24-controls", {exhaustive.canonical(), budgeted.canonical(), unknown_budget.canonical()}); }
std::string Layer24BenchmarkCase::canonical() const {
  return list("layer24-case", {id, category, hidden_target, expected_expression, list("removed", removed_items, true), list("visible", visible_prerequisites, true),
                                classification, scorer_outcome, reference.canonical(), optimized.canonical(), equivalence.canonical(),
                                list("reference-output", reference_search_output, true), list("optimized-output", optimized_search_output, true),
                                target_blind ? "target-blind" : "target-aware", leakage_free ? "leakage-free" : "leakage-fail", opaque_id_case ? "opaque" : "named"});
}
std::string Layer24BenchmarkReport::canonical() const {
  return list("layer24-report", {list("cases", canonical_values(cases, [](const auto& value) { return value.canonical(); }), true),
                                  list("distractors", canonical_values(distractor_scaling, [](const auto& value) { return value.canonical(); }), true), million_scale.canonical(),
                                  controlled_vector_calculus_seed.canonical(), real_atlas.canonical(), production_atlas.canonical(),
                                  leakage.canonical(), determinism.canonical(), controls.canonical(), historical_regression_passed ? "historical-pass" : "historical-fail",
                                  open_discovery_unchanged ? "open-unchanged" : "open-changed", numerics_zero ? "numerics-zero" : "numerics-used",
                                  runtime_llm_zero ? "llm-zero" : "llm-used", unrestricted_linear_combinations_disabled ? "linear-disabled" : "linear-enabled",
                                  list("bottlenecks", top_bottlenecks, true), verdict});
}

