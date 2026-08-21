// Layer 26 evaluation model and canonicalization.

std::string EvaluationManifest::canonical() const {
  std::ostringstream out;
  out << suite_version << "|" << atlas_snapshot_digest << "|" << context_digest << "|" << regime_digest << "|"
      << grammar_version << "|" << constraint_language_version << "|" << search_policy << "|" << resource_contract
      << "|" << scorer_digest << "|" << lean_backend_id << "|" << lean_backend_version << "|" << lean_toolchain
      << "|" << canonical_list(problem_ids);
  return out.str();
}

std::string CaseRecord::canonical() const {
  std::ostringstream out;
  out << id << "|" << source_layer << "|" << tier << "|" << category << "|" << hidden_target << "|"
      << canonical_list(removed_items) << "|" << canonical_list(visible_prerequisites) << "|"
      << canonical_list(search_output) << "|" << canonical_list(candidate_ids) << "|" << structural_classification
      << "|" << proof_classification << "|" << search_classification << "|" << novelty_classification << "|"
      << scorer_outcome << "|" << candidate_count << "|" << raw_attempts << "|" << materialized << "|" << unresolved
      << "|" << proof_obligations << "|" << canonical_bool(target_blind) << "|" << canonical_bool(leakage_free)
      << "|" << canonical_bool(opaque_id_case) << "|" << canonical_bool(negative_control) << "|"
      << canonical_bool(executed) << "|" << canonical_bool(primary_structural_case);
  return out.str();
}

std::string TierScore::canonical() const {
  return tier + "|" + std::to_string(cases) + "|" + std::to_string(exact) + "|" +
         std::to_string(valid_alternative) + "|" + std::to_string(partial) + "|" +
         std::to_string(miss) + "|" + std::to_string(false_positive);
}

bool LeakageAudit::passed() const {
  return target_blind_input_boundary && !operator_id_or_name_leakage && !alias_description_leakage &&
         !semantic_statement_text_leakage && !relation_id_leakage && !family_name_leakage &&
         !benchmark_id_leakage && !metadata_leakage && !source_reference_leakage && !target_specific_branch &&
         scorer_isolation && opaque_id_robust && partial_fact_firewall && formal_firewall &&
         numerical_discovery_zero && runtime_llm_zero && unrestricted_linear_combinations_disabled;
}

std::string LeakageAudit::canonical() const {
  return list({canonical_bool(target_blind_input_boundary), canonical_bool(operator_id_or_name_leakage),
               canonical_bool(alias_description_leakage), canonical_bool(semantic_statement_text_leakage),
               canonical_bool(relation_id_leakage), canonical_bool(family_name_leakage),
               canonical_bool(benchmark_id_leakage), canonical_bool(metadata_leakage),
               canonical_bool(source_reference_leakage), canonical_bool(target_specific_branch),
               canonical_bool(scorer_isolation), canonical_bool(opaque_id_robust), canonical_bool(partial_fact_firewall),
               canonical_bool(formal_firewall), canonical_bool(numerical_discovery_zero),
               canonical_bool(runtime_llm_zero), canonical_bool(unrestricted_linear_combinations_disabled)});
}

std::string DeterminismAudit::canonical() const {
  return std::to_string(repetitions) + "|" + canonical_bool(passed) + "|" + canonical_list(digests);
}

std::string FormalSummary::canonical() const {
  return std::to_string(total_obligations) + "|" + std::to_string(translatable) + "|" +
         std::to_string(formally_verified) + "|" + std::to_string(formally_refuted) + "|" +
         std::to_string(rejected) + "|" + std::to_string(unsupported_translation) + "|" +
         std::to_string(missing_premise) + "|" + std::to_string(backend_unavailable) + "|" +
         std::to_string(foundation_level) + "|" + std::to_string(theory_relative) + "|" +
         std::to_string(context_relative) + "|" + std::to_string(open) + "|" + canonical_bool(backend_available) +
         "|" + backend_id + "|" + backend_version + "|" + toolchain + "|" + canonical_bool(replay_passed);
}

std::string ProductionAtlasSummary::canonical() const {
  return source_label + "|" + atlas_digest + "|" + theory_digest + "|" + std::to_string(operators) + "|" +
         std::to_string(spaces) + "|" + std::to_string(relations) + "|" + std::to_string(statements) + "|" +
         std::to_string(slice_operators) + "|" + std::to_string(slice_facts) + "|" +
         std::to_string(full_reference_attempted) + "|" + std::to_string(optimized_attempted) + "|" +
         std::to_string(materialized) + "|" + std::to_string(retained) + "|" + std::to_string(unknown) + "|" +
         std::to_string(peak_frontier) + "|" + termination + "|" + canonical_bool(reference_equivalence_passed) +
         "|" + canonical_bool(deterministic_replay_passed);
}

std::string OpenDiscoverySummary::canonical() const {
  return std::to_string(generated) + "|" + std::to_string(pruned) + "|" + std::to_string(retained) + "|" +
         std::to_string(serious) + "|" + std::to_string(proof_plans) + "|" + std::to_string(verification) + "|" +
         std::to_string(numerics) + "|" + status;
}

std::string PracticalUtilitySummary::canonical() const {
  return std::to_string(candidate_count_one) + "|" + std::to_string(multiple_valid_solution_cases) + "|" +
         std::to_string(unresolved_candidate_cases) + "|" + std::to_string(structural_good_proof_open) + "|" +
         std::to_string(primary_exact) + "|" + std::to_string(primary_valid_alternative) + "|" +
         std::to_string(primary_partial) + "|" + std::to_string(primary_miss) + "|" +
         std::to_string(primary_false_positive);
}

std::string MillionScaleUnknownSummary::canonical() const {
  return std::to_string(raw_constructions) + "|" + std::to_string(lossless_reductions) + "|" +
         std::to_string(retained_classes) + "|" + std::to_string(unknown_candidates) + "|" +
         std::to_string(unknown_reductions) + "|" + status + "|" + cause + "|" +
         canonical_bool(relative_complete) + "|" + canonical_bool(accounting_consistent) + "|" +
         canonical_bool(unknown_were_rejected) + "|" + canonical_bool(unknown_were_proven_equivalent);
}

std::string Layer26Report::canonical() const {
  std::vector<std::string> case_values;
  for (const auto& item : cases) case_values.push_back(item.canonical());
  std::vector<std::string> tier_values;
  for (const auto& item : tier_scores) tier_values.push_back(item.canonical());
  std::ostringstream out;
  out << manifest.digest << "|" << canonical_list(case_values) << "|" << canonical_list(tier_values) << "|"
      << leakage.canonical() << "|" << determinism.canonical() << "|" << formal.canonical() << "|"
      << production_atlas.canonical() << "|" << open_discovery.canonical() << "|" << practical_utility.canonical()
      << "|" << million_scale_unknown_control.canonical()
      << "|" << canonical_list(search_termination_breakdown) << "|" << canonical_list(research_style_results) << "|"
      << canonical_list(novelty_audit) << "|" << canonical_list(historical_regressions) << "|"
      << canonical_list(top_bottlenecks) << "|" << verdict << "|" << physics_readiness << "|"
      << canonical_bool(manifest_matches_measured_cases) << "|" << canonical_bool(historical_regression_passed) << "|"
      << canonical_bool(no_numerical_discovery) << "|" << canonical_bool(no_runtime_llm) << "|"
      << canonical_bool(no_production_behavior_change);
  return out.str();
}

