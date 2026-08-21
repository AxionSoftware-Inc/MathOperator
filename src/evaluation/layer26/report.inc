// Layer 26 report and manifest serialization.
std::string export_text(const Layer26Report& report) {
  std::ostringstream out;
  out << "Layer 26 Mathematics Core v1 Grand Evaluation and Freeze\n"
      << "Verdict: " << report.verdict << "\n"
      << "Physics readiness: " << report.physics_readiness << "\n"
      << "Manifest digest: " << report.manifest.digest << "\n"
      << "Manifest frozen before measurement: " << (report.manifest.frozen_before_measurement ? "yes" : "no") << "\n"
      << "Primary cases: " << report.manifest.problem_ids.size() << "; formal subsuite: "
      << report.formal.total_obligations << "; total records: " << report.cases.size() << "\n"
      << "Manifest/measured case match: " << (report.manifest_matches_measured_cases ? "PASS" : "FAIL") << "\n\n";
  out << "Structural scorecard by tier\n";
  for (const auto& score : report.tier_scores)
    out << "  Tier " << score.tier << ": cases=" << score.cases << " exact=" << score.exact
        << " valid_alternative=" << score.valid_alternative << " partial=" << score.partial
        << " miss=" << score.miss << " false_positive=" << score.false_positive << "\n";
  out << "\nCase-by-case primary disclosure\n";
  for (const auto& item : report.cases) {
    if (!item.primary_structural_case) continue;
    out << item.id << " source=" << item.source_layer << " tier=" << item.tier << " category=" << item.category
        << " structural=" << item.structural_classification << " proof=" << item.proof_classification
        << " search=" << item.search_classification << " scorer=" << item.scorer_outcome
        << " target_blind=" << (item.target_blind ? "yes" : "no")
        << " leakage_free=" << (item.leakage_free ? "yes" : "no")
        << " opaque=" << (item.opaque_id_case ? "yes" : "no") << "\n"
        << "  hidden_target=" << item.hidden_target << " removed=" << canonical_list(item.removed_items)
        << " visible=" << canonical_list(item.visible_prerequisites) << "\n"
        << "  search_output=" << canonical_list(item.search_output) << " candidates=" << item.candidate_count
        << " raw=" << item.raw_attempts << " materialized=" << item.materialized << " unresolved=" << item.unresolved
        << " proof_obligations=" << item.proof_obligations << " executed=" << (item.executed ? "yes" : "no") << "\n"
        << "  notes=" << item.notes << "\n";
  }
  out << "\nFormal subsuite\n";
  for (const auto& item : report.cases) if (!item.primary_structural_case)
    out << "  " << item.id << " category=" << item.category << " status=" << item.proof_classification
        << " expected=" << item.scorer_outcome << "\n";
  out << "\nLeakage/firewall audit: " << (report.leakage.passed() ? "PASS" : "FAIL") << "\n";
  out << "  target-blind boundary=" << (report.leakage.target_blind_input_boundary ? "pass" : "fail")
      << " scorer isolation=" << (report.leakage.scorer_isolation ? "pass" : "fail")
      << " opaque IDs=" << (report.leakage.opaque_id_robust ? "pass" : "fail")
      << " partial firewall=" << (report.leakage.partial_fact_firewall ? "pass" : "fail")
      << " formal firewall=" << (report.leakage.formal_firewall ? "pass" : "fail")
      << " discovery numerics=" << (report.leakage.numerical_discovery_zero ? "0" : "nonzero")
      << " runtime LLM=" << (report.leakage.runtime_llm_zero ? "0" : "nonzero") << "\n";
  out << "\nFormal coverage: total=" << report.formal.total_obligations << " translatable=" << report.formal.translatable
      << " verified=" << report.formal.formally_verified << " refuted=" << report.formal.formally_refuted
      << " rejected=" << report.formal.rejected << " unsupported=" << report.formal.unsupported_translation
      << " missing_premise=" << report.formal.missing_premise << " backend_unavailable=" << report.formal.backend_unavailable
      << " foundation=" << report.formal.foundation_level << " theory_relative=" << report.formal.theory_relative
      << " context_relative=" << report.formal.context_relative << " open=" << report.formal.open << "\n";
  out << "\nProduction Atlas: actual=" << (report.production_atlas.actual_production_atlas ? "yes" : "no")
      << " operators=" << report.production_atlas.operators << " spaces=" << report.production_atlas.spaces
      << " slice_operators=" << report.production_atlas.slice_operators << " slice_facts=" << report.production_atlas.slice_facts
      << " reference_attempted=" << report.production_atlas.full_reference_attempted
      << " optimized_attempted=" << report.production_atlas.optimized_attempted
      << " materialized=" << report.production_atlas.materialized << " retained=" << report.production_atlas.retained
      << " unknown=" << report.production_atlas.unknown << " termination=" << report.production_atlas.termination
      << " reference_equivalence=" << (report.production_atlas.reference_equivalence_passed ? "pass" : "fail") << "\n";
  out << "Open discovery: generated=" << report.open_discovery.generated << " pruned=" << report.open_discovery.pruned
      << " retained=" << report.open_discovery.retained << " serious=" << report.open_discovery.serious
      << " status=" << report.open_discovery.status << " numerics=" << report.open_discovery.numerics << "\n";
  out << "Million-scale UNKNOWN control: raw=" << report.million_scale_unknown_control.raw_constructions
      << " lossless_reductions=" << report.million_scale_unknown_control.lossless_reductions
      << " retained_classes=" << report.million_scale_unknown_control.retained_classes
      << " unknown_candidates=" << report.million_scale_unknown_control.unknown_candidates
      << " unknown_reductions=" << report.million_scale_unknown_control.unknown_reductions
      << " status=" << report.million_scale_unknown_control.status
      << " relative_complete=" << (report.million_scale_unknown_control.relative_complete ? "true" : "false")
      << " accounting=" << (report.million_scale_unknown_control.accounting_consistent ? "PASS" : "FAIL") << "\n"
      << "  cause=" << report.million_scale_unknown_control.cause
      << "; UNKNOWN rejected=" << (report.million_scale_unknown_control.unknown_were_rejected ? "yes" : "no")
      << "; UNKNOWN proven_equivalent=" << (report.million_scale_unknown_control.unknown_were_proven_equivalent ? "yes" : "no") << "\n";
  out << "Search termination: " << canonical_list(report.search_termination_breakdown) << "\n";
  out << "Practical utility: one_candidate=" << report.practical_utility.candidate_count_one
      << " multiple_valid=" << report.practical_utility.multiple_valid_solution_cases
      << " unresolved_or_partial=" << report.practical_utility.unresolved_candidate_cases
      << " good_structure_proof_open=" << report.practical_utility.structural_good_proof_open << "\n";
  out << "\nDeterminism: " << (report.determinism.passed ? "PASS" : "FAIL") << " repetitions=" << report.determinism.repetitions << " digest=" << report.deterministic_digest << "\n";
  out << "Historical regressions: " << (report.historical_regression_passed ? "PASS" : "FAIL") << "\n";
  for (const auto& line : report.historical_regressions) out << "  " << line << "\n";
  out << "\nResearch-style exploratory results\n";
  for (const auto& line : report.research_style_results) out << "  " << line << "\n";
  out << "Novelty audit\n";
  for (const auto& line : report.novelty_audit) out << "  " << line << "\n";
  out << "Top five bottlenecks\n";
  for (const auto& line : report.top_bottlenecks) out << "  " << line << "\n";
  return out.str();
}

std::string export_json(const Layer26Report& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"physics_readiness\":\""
      << json_escape(report.physics_readiness) << "\",\"manifest_digest\":\"" << json_escape(report.manifest.digest)
      << "\",\"deterministic_digest\":\"" << json_escape(report.deterministic_digest) << "\",\"suite\":{\"primary_cases\":"
      << report.manifest.problem_ids.size() << ",\"formal_subsuite\":" << report.formal.total_obligations
      << ",\"total_records\":" << report.cases.size() << ",\"manifest_matches_measured_cases\":"
      << (report.manifest_matches_measured_cases ? "true" : "false") << "},\"manifest\":" << export_manifest_json(report.manifest)
      << ",\"tier_scores\":[";
  for (std::size_t i = 0; i < report.tier_scores.size(); ++i) {
    if (i) out << ",";
    const auto& s = report.tier_scores[i];
    out << "{\"tier\":\"" << json_escape(s.tier) << "\",\"cases\":" << s.cases << ",\"exact\":" << s.exact
        << ",\"valid_alternative\":" << s.valid_alternative << ",\"partial\":" << s.partial
        << ",\"miss\":" << s.miss << ",\"false_positive\":" << s.false_positive << "}";
  }
  out << "],\"cases\":[";
  for (std::size_t i = 0; i < report.cases.size(); ++i) {
    if (i) out << ",";
    const auto& item = report.cases[i];
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"source_layer\":\"" << json_escape(item.source_layer)
        << "\",\"tier\":\"" << json_escape(item.tier) << "\",\"category\":\"" << json_escape(item.category)
        << "\",\"hidden_target\":\"" << json_escape(item.hidden_target) << "\",\"removed_items\":" << quoted_list(item.removed_items)
        << ",\"visible_prerequisites\":" << quoted_list(item.visible_prerequisites) << ",\"search_output\":" << quoted_list(item.search_output)
        << ",\"candidate_ids\":" << quoted_list(item.candidate_ids) << ",\"structural\":\"" << json_escape(item.structural_classification)
        << "\",\"proof\":\"" << json_escape(item.proof_classification) << "\",\"search\":\"" << json_escape(item.search_classification)
        << "\",\"novelty\":\"" << json_escape(item.novelty_classification) << "\",\"scorer_outcome\":\"" << json_escape(item.scorer_outcome)
        << "\",\"notes\":\"" << json_escape(item.notes) << "\",\"candidate_count\":" << item.candidate_count
        << ",\"raw_attempts\":" << item.raw_attempts << ",\"materialized\":" << item.materialized << ",\"unresolved\":" << item.unresolved
        << ",\"proof_obligations\":" << item.proof_obligations << ",\"target_blind\":" << (item.target_blind ? "true" : "false")
        << ",\"leakage_free\":" << (item.leakage_free ? "true" : "false") << ",\"opaque_id_case\":" << (item.opaque_id_case ? "true" : "false")
        << ",\"negative_control\":" << (item.negative_control ? "true" : "false") << ",\"executed\":" << (item.executed ? "true" : "false")
        << ",\"primary_structural_case\":" << (item.primary_structural_case ? "true" : "false") << "}";
  }
  out << "],\"leakage\":{\"passed\":" << (report.leakage.passed() ? "true" : "false")
      << ",\"target_blind_input_boundary\":" << (report.leakage.target_blind_input_boundary ? "true" : "false")
      << ",\"operator_id_or_name_leakage\":" << (report.leakage.operator_id_or_name_leakage ? "true" : "false")
      << ",\"alias_description_leakage\":" << (report.leakage.alias_description_leakage ? "true" : "false")
      << ",\"semantic_statement_text_leakage\":" << (report.leakage.semantic_statement_text_leakage ? "true" : "false")
      << ",\"relation_id_leakage\":" << (report.leakage.relation_id_leakage ? "true" : "false")
      << ",\"family_name_leakage\":" << (report.leakage.family_name_leakage ? "true" : "false")
      << ",\"benchmark_id_leakage\":" << (report.leakage.benchmark_id_leakage ? "true" : "false")
      << ",\"metadata_leakage\":" << (report.leakage.metadata_leakage ? "true" : "false")
      << ",\"source_reference_leakage\":" << (report.leakage.source_reference_leakage ? "true" : "false")
      << ",\"target_specific_branch\":" << (report.leakage.target_specific_branch ? "true" : "false")
      << ",\"scorer_isolation\":" << (report.leakage.scorer_isolation ? "true" : "false")
      << ",\"opaque_id_robust\":" << (report.leakage.opaque_id_robust ? "true" : "false")
      << ",\"partial_fact_firewall\":" << (report.leakage.partial_fact_firewall ? "true" : "false")
      << ",\"formal_firewall\":" << (report.leakage.formal_firewall ? "true" : "false")
      << ",\"numerical_discovery_zero\":" << (report.leakage.numerical_discovery_zero ? "true" : "false")
      << ",\"runtime_llm_zero\":" << (report.leakage.runtime_llm_zero ? "true" : "false") << "},\"formal\":{\"total\":"
      << report.formal.total_obligations << ",\"translatable\":" << report.formal.translatable << ",\"verified\":" << report.formal.formally_verified
      << ",\"refuted\":" << report.formal.formally_refuted << ",\"rejected\":" << report.formal.rejected
      << ",\"unsupported_translation\":" << report.formal.unsupported_translation << ",\"missing_premise\":" << report.formal.missing_premise
      << ",\"backend_unavailable\":" << report.formal.backend_unavailable << ",\"foundation_level\":" << report.formal.foundation_level
      << ",\"theory_relative\":" << report.formal.theory_relative << ",\"context_relative\":" << report.formal.context_relative
      << ",\"open\":" << report.formal.open << ",\"backend_available\":" << (report.formal.backend_available ? "true" : "false")
      << ",\"backend_id\":\"" << json_escape(report.formal.backend_id) << "\",\"backend_version\":\"" << json_escape(report.formal.backend_version)
      << "\",\"toolchain\":\"" << json_escape(report.formal.toolchain) << "\",\"replay_passed\":" << (report.formal.replay_passed ? "true" : "false") << "},\"production_atlas\":{\"actual\":"
      << (report.production_atlas.actual_production_atlas ? "true" : "false") << ",\"source_label\":\"" << json_escape(report.production_atlas.source_label)
      << "\",\"atlas_digest\":\"" << json_escape(report.production_atlas.atlas_digest) << "\",\"theory_digest\":\"" << json_escape(report.production_atlas.theory_digest)
      << "\",\"operators\":" << report.production_atlas.operators << ",\"spaces\":" << report.production_atlas.spaces
      << ",\"relations\":" << report.production_atlas.relations << ",\"statements\":" << report.production_atlas.statements
      << ",\"slice_operators\":" << report.production_atlas.slice_operators << ",\"slice_facts\":" << report.production_atlas.slice_facts
      << ",\"reference_attempted\":" << report.production_atlas.full_reference_attempted << ",\"optimized_attempted\":" << report.production_atlas.optimized_attempted
      << ",\"materialized\":" << report.production_atlas.materialized << ",\"retained\":" << report.production_atlas.retained
      << ",\"unknown\":" << report.production_atlas.unknown << ",\"peak_frontier\":" << report.production_atlas.peak_frontier
      << ",\"termination\":\"" << json_escape(report.production_atlas.termination) << "\",\"reference_equivalence_passed\":" << (report.production_atlas.reference_equivalence_passed ? "true" : "false")
      << "},\"open_discovery\":{\"generated\":" << report.open_discovery.generated << ",\"pruned\":" << report.open_discovery.pruned
      << ",\"retained\":" << report.open_discovery.retained << ",\"serious\":" << report.open_discovery.serious << ",\"status\":\"" << json_escape(report.open_discovery.status)
      << "\",\"numerics\":" << report.open_discovery.numerics << "},\"million_scale_unknown_control\":{\"raw_constructions\":"
      << report.million_scale_unknown_control.raw_constructions << ",\"lossless_reductions\":" << report.million_scale_unknown_control.lossless_reductions
      << ",\"retained_classes\":" << report.million_scale_unknown_control.retained_classes
      << ",\"unknown_candidates\":" << report.million_scale_unknown_control.unknown_candidates
      << ",\"unknown_reductions\":" << report.million_scale_unknown_control.unknown_reductions
      << ",\"status\":\"" << json_escape(report.million_scale_unknown_control.status)
      << "\",\"cause\":\"" << json_escape(report.million_scale_unknown_control.cause)
      << "\",\"relative_complete\":" << (report.million_scale_unknown_control.relative_complete ? "true" : "false")
      << ",\"accounting_consistent\":" << (report.million_scale_unknown_control.accounting_consistent ? "true" : "false")
      << ",\"unknown_were_rejected\":" << (report.million_scale_unknown_control.unknown_were_rejected ? "true" : "false")
      << ",\"unknown_were_proven_equivalent\":" << (report.million_scale_unknown_control.unknown_were_proven_equivalent ? "true" : "false")
      << "},\"determinism\":{\"repetitions\":" << report.determinism.repetitions
      << ",\"passed\":" << (report.determinism.passed ? "true" : "false") << ",\"reference_digest\":\"" << json_escape(report.determinism.reference_digest)
      << "\",\"digests\":" << quoted_list(report.determinism.digests) << "},\"historical_regression_passed\":"
      << (report.historical_regression_passed ? "true" : "false") << ",\"top_bottlenecks\":" << quoted_list(report.top_bottlenecks)
      << ",\"research_style_results\":" << quoted_list(report.research_style_results) << ",\"novelty_audit\":" << quoted_list(report.novelty_audit) << "}";
  return out.str();
}

std::string export_manifest_json(const EvaluationManifest& manifest) {
  std::ostringstream out;
  out << "{\"suite_version\":\"" << json_escape(manifest.suite_version) << "\",\"atlas_snapshot_digest\":\""
      << json_escape(manifest.atlas_snapshot_digest) << "\",\"context_digest\":\"" << json_escape(manifest.context_digest)
      << "\",\"regime_digest\":\"" << json_escape(manifest.regime_digest) << "\",\"grammar_version\":\""
      << json_escape(manifest.grammar_version) << "\",\"constraint_language_version\":\"" << json_escape(manifest.constraint_language_version)
      << "\",\"search_policy\":\"" << json_escape(manifest.search_policy) << "\",\"resource_contract\":\"" << json_escape(manifest.resource_contract)
      << "\",\"scorer_digest\":\"" << json_escape(manifest.scorer_digest) << "\",\"lean_backend_id\":\"" << json_escape(manifest.lean_backend_id)
      << "\",\"lean_backend_version\":\"" << json_escape(manifest.lean_backend_version) << "\",\"lean_toolchain\":\"" << json_escape(manifest.lean_toolchain)
      << "\",\"problem_ids\":" << quoted_list(manifest.problem_ids) << ",\"digest\":\"" << json_escape(manifest.digest)
      << "\",\"frozen_before_measurement\":" << (manifest.frozen_before_measurement ? "true" : "false") << "}";
  return out.str();
}

