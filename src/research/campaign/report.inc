std::string ResearchOrchestrator::report_text(const CampaignReport& report) const {
  std::ostringstream out;
  out << "Campaign ID: " << report.state.id << "\n"
      << "Atlas snapshot: " << report.atlas_snapshot << "\n"
      << "Mode: " << to_string(report.state.mode) << "\n"
      << "AI: " << (report.ai_enabled ? "enabled" : "disabled") << "\n"
      << "Target: " << report.target << "\n"
      << "Atlas frozen: " << (report.atlas_frozen ? "yes" : "no") << "\n";
  if (!report.deep_discovery.campaigns.empty()) {
    out << "Deep open discovery:\n" << DeepDiscoveryEngine{}.export_text(report.deep_discovery);
    return out.str();
  }
  if (!report.axiomatic_discovery.campaigns.empty()) {
    out << "Axiomatic open discovery:\n" << axiomatic::AxiomaticEngine{}.export_text(report.axiomatic_discovery);
    return out.str();
  }
  if (!report.unknown_discovery.campaigns.empty()) {
    out << "Unknown-structure discovery:\n" << axiomatic::UnknownStructureEngine{}.export_text(report.unknown_discovery);
    return out.str();
  }
  out << "Cycles: " << report.state.cycle << "\n"
      << "Actions executed: " << report.state.actions_executed << "\n"
      << "Patterns discovered: " << report.memory.discovered_patterns.size() << "\n"
      << "Meta-pattern families: " << report.meta_patterns.size() << "\n"
      << "Predicted roles: " << report.predicted_roles.size() << "\n"
      << "Induced schemas: " << report.schema_discovery.schemas.size() << "\n"
      << "Parameterized families: " << report.schema_discovery.parameterized_families.size() << "\n"
      << "Schema completions: " << report.schema_discovery.completions.size() << "\n"
      << "Law candidates: " << report.schema_discovery.laws.size() << "\n"
      << "Discovery leads: " << report.schema_discovery.discovery_leads.size() << "\n"
      << "Closure findings: " << report.structure_analysis.closures.size() << "\n"
      << "Commutator findings: " << report.structure_analysis.commutators.size() << "\n"
      << "Invariant hypotheses: " << report.structure_analysis.invariants.size() << "\n"
      << "Validity regions: " << report.structure_analysis.validity_regions.size() << "\n"
      << "Cross-domain patterns: " << report.cross_domain_patterns.size() << "\n"
      << "Structural gaps: " << report.structural_gaps.size() << "\n"
      << "Candidates generated: " << report.memory.generated_candidates.size() << "\n"
      << "Candidates pruned by budget: " << report.pruned_candidates << "\n"
      << "Candidates rejected: " << report.memory.rejected_candidates.size() << "\n"
      << "Known-equivalent: " << report.known_equivalent << "\n"
      << "Known constructions: " << report.known_constructions << "\n"
      << "Counterexamples found: " << report.counterexamples_found << "\n"
      << "Numerical experiments: " << report.numerical_experiments << "\n"
      << "Surviving candidates: " << report.surviving_candidates.size() << "\n"
      << "Serious candidates: " << report.serious_candidates.size() << "\n"
      << "False-interest cases: " << report.false_interest_cases.size() << "\n"
      << "Failure patterns: " << report.failure_patterns.size() << "\n"
      << "Residual clusters: " << report.residual_clusters << "\n"
      << "Correction attempts: " << report.correction_attempts << "\n"
      << "Successful repairs: " << report.successful_repairs << "\n"
      << "Residual benchmark: " << report.residual_benchmark.id
      << " | repaired=" << (report.residual_benchmark.repaired ? "yes" : "no") << "\n"
      << "Schema benchmark: " << report.schema_benchmark.id
      << " | inferred=" << (report.schema_benchmark.inferred ? "yes" : "no")
      << " | compression=" << report.schema_benchmark.compression_gain << "\n"
      << "Geometry/numeric diagnostics: " << (report.geometry_diagnostics_ran ? "run" : "not_run") << "\n";
  if (report.geometry_diagnostics_ran) {
    out << "Geometry regimes: " << report.geometry_benchmark.regimes.size()
        << " | bridges=" << report.geometry_benchmark.bridges.size()
        << " | hard=" << report.geometry_benchmark.hard_recovered << "/" << report.geometry_benchmark.hard_total
        << " | convergence=" << report.geometry_benchmark.convergence.size() << "\n"
        << "Numerical truth records: " << report.geometry_benchmark.numerical_truth.records.size()
        << " | curved executions=" << report.geometry_benchmark.curved_executions.size()
        << " | coordinate consistency=" << (report.geometry_benchmark.coordinate_consistency.passed ? "passed" : "failed") << "\n";
  }
  out
      << "Unresolved questions: " << report.unresolved.size() << "\n"
      << "Epistemic status: " << report.epistemic_status << "\n";
  out << "Top candidate dossiers:\n";
  for (const auto& dossier : report.top_candidate_dossiers) {
    out << "- " << dossier.candidate.id << " | category=" << dossier.category
        << " | state=" << to_string(dossier.evaluation.state)
        << " | status=" << dossier.evaluation.epistemic_status
        << " | score=" << dossier.candidate.score.total() << "\n"
        << "  signature=" << signature_text(dossier.candidate.signature) << "\n"
        << "  canonical=" << dossier.candidate.canonical_form << "\n"
        << "  semantic_category=" << dossier.candidate.semantic_category << "\n"
        << "  interestingness=" << dossier.candidate.interestingness.total() << "\n"
        << "  interestingness_components=novelty:" << dossier.candidate.interestingness.semantic_novelty
        << ",generalization:" << dossier.candidate.interestingness.generalization_power
        << ",recovery:" << dossier.candidate.interestingness.recovery_power
        << ",relations:" << dossier.candidate.interestingness.independent_relations
        << ",compression:" << dossier.candidate.interestingness.compression_reduction
        << ",invariants:" << dossier.candidate.interestingness.invariant_potential
        << ",cross_domain:" << dossier.candidate.interestingness.cross_domain_reach
        << ",utility:" << dossier.candidate.interestingness.computational_utility << "\n"
        << "  semantic_equivalence=" << (dossier.candidate.equivalence.equivalent ? "yes" : "no")
        << " | level=" << dossier.candidate.equivalence.level
        << " | matched=" << dossier.candidate.equivalence.matched_id
        << " | explanation=" << dossier.candidate.equivalence.explanation << "\n"
        << "  equivalence_assumptions=" << join(dossier.candidate.equivalence.assumptions) << "\n"
        << "  lineage.patterns=" << join(dossier.candidate.lineage.source_patterns) << "\n"
        << "  assumptions=" << join(dossier.candidate.assumptions) << "\n"
        << "  requirements=" << join(dossier.candidate.required_structures) << "\n"
        << "  derived_properties=" << join(dossier.candidate.derived_properties) << "\n"
        << "  recovered_operators=" << join(dossier.candidate.lineage.atlas_operators) << "\n"
        << "  expected_identities=" << join(dossier.candidate.expected_identities) << "\n"
        << "  numerical_evidence=";
    for (const auto& experiment : dossier.evaluation.experiments) {
      if (experiment.type == ExperimentType::Numerical) out << to_string(experiment.status) << " ";
    }
    out << "\n"
        << "  oracle_evidence=";
    for (const auto& oracle : dossier.oracle_results) out << to_string(oracle.kind) << ":" << to_string(oracle.status) << " ";
    out << "\n"
        << "  why=" << dossier.expected_value << "\n"
        << "  weakness=" << dossier.weakness << "\n"
        << "  next=" << dossier.next_test << "\n";
  }
  out << "Meta-pattern families:\n";
  for (const auto& meta : report.meta_patterns) {
    out << "- " << meta.id << " | law=" << meta.law
        << " | score=" << meta.family_score
        << " | independent_realizations=" << meta.independent_realizations
        << " | members=" << join(meta.member_pattern_ids) << "\n";
  }
  out << "Predicted roles:\n";
  for (const auto& prediction : report.predicted_roles) {
    out << "- " << prediction.id << " | source=" << prediction.source_meta_pattern
        << " | role=" << prediction.predicted_role << " | confidence=" << prediction.confidence
        << " | justified=" << (prediction.justified ? "yes" : "no") << "\n";
  }
  out << "Induced schemas:\n";
  for (const auto& schema : report.schema_discovery.schemas) {
    out << "- " << schema.id << " | kind=" << synthesis::to_string(schema.kind)
        << " | form=" << schema.canonical_form << " | compression=" << schema.compression_gain
        << " | status=" << schema.status << "\n";
  }
  out << "Parameterized families:\n";
  for (const auto& family : report.schema_discovery.parameterized_families)
    out << "- " << family.id << " | parameters=" << join(family.parameters)
        << " | constraints=" << join(family.constraints) << "\n";
  out << "Closure findings: " << report.structure_analysis.closures.size() << "\n";
  for (const auto& closure : report.structure_analysis.closures)
    out << "- " << closure.id << " | family=" << closure.family_id
        << " | value=" << closure.value << " | missing=" << closure.missing_role << "\n";
  out << "Commutator findings: " << report.structure_analysis.commutators.size() << "\n";
  for (const auto& commutator : report.structure_analysis.commutators)
    out << "- " << commutator.id << " | " << commutator.left << "," << commutator.right
        << " | status=" << commutator.status << " | class=" << commutator.classification << "\n";
  out << "Invariant hypotheses: " << report.structure_analysis.invariants.size() << "\n";
  for (const auto& invariant : report.structure_analysis.invariants)
    out << "- " << invariant.id << " | target=" << invariant.target
        << " | property=" << invariant.property << " | confidence=" << invariant.confidence << "\n";
  out << "Validity regions: " << report.structure_analysis.validity_regions.size() << "\n";
  for (const auto& region : report.structure_analysis.validity_regions)
    out << "- " << region.id << " | target=" << region.target
        << " | valid=" << join(region.valid_regimes)
        << " | failed=" << join(region.failed_regimes)
        << " | generalized=" << (region.generalized ? "yes" : "no") << "\n";
  out << "Residual clusters:\n";
  for (const auto& cluster : report.residual_cluster_details) {
    out << "- " << cluster.id << " | classification=" << cluster.classification
        << " | candidates=" << join(cluster.candidate_ids)
        << " | corrections=" << join(cluster.correction_requirements) << "\n";
  }
  out << "Lead audits:\n";
  for (const auto& audit : report.lead_audits) out << "- " << audit << "\n";
  out << "Correction candidates: " << report.correction_candidates.size() << "\n";
  if (report.geometry_diagnostics_ran)
    out << report.geometry_benchmark.id << ":\n" << benchmarks::GeometryBenchmarkSuite{}.export_text(report.geometry_benchmark);
  out << "Scientific validation:\n" << ScientificValidator{}.export_text(report.scientific);
  return out.str();
}
std::string ResearchOrchestrator::report_json(const CampaignReport& report) const {
  std::ostringstream out;
  out << "{\"campaign_id\":\"" << report.state.id
      << "\",\"atlas_snapshot\":\"" << report.atlas_snapshot
      << "\",\"mode\":\"" << to_string(report.state.mode)
      << "\",\"ai_enabled\":" << (report.ai_enabled ? "true" : "false")
      << ",\"target\":\"" << report.target
      << "\",\"atlas_frozen\":" << (report.atlas_frozen ? "true" : "false")
      << ",\"cycles\":" << report.state.cycle
      << ",\"actions\":" << report.state.actions_executed
      << ",\"patterns\":" << report.memory.discovered_patterns.size()
      << ",\"meta_patterns\":" << report.meta_patterns.size()
      << ",\"predicted_roles\":" << report.predicted_roles.size()
      << ",\"schemas\":" << report.schema_discovery.schemas.size()
      << ",\"parameterized_families\":" << report.schema_discovery.parameterized_families.size()
      << ",\"schema_completions\":" << report.schema_discovery.completions.size()
      << ",\"law_candidates\":" << report.schema_discovery.laws.size()
      << ",\"discovery_leads\":" << report.schema_discovery.discovery_leads.size()
      << ",\"closure_findings\":" << report.structure_analysis.closures.size()
      << ",\"commutator_findings\":" << report.structure_analysis.commutators.size()
      << ",\"invariant_hypotheses\":" << report.structure_analysis.invariants.size()
      << ",\"validity_regions\":" << report.structure_analysis.validity_regions.size()
      << ",\"cross_domain_patterns\":" << report.cross_domain_patterns.size()
      << ",\"structural_gaps\":" << report.structural_gaps.size()
      << ",\"candidates_generated\":" << report.memory.generated_candidates.size()
      << ",\"candidates_pruned\":" << report.pruned_candidates
      << ",\"candidates_rejected\":" << report.memory.rejected_candidates.size()
      << ",\"known_equivalent\":" << report.known_equivalent
      << ",\"known_constructions\":" << report.known_constructions
      << ",\"counterexamples\":" << report.counterexamples_found
      << ",\"numerical_experiments\":" << report.numerical_experiments
      << ",\"surviving_candidates\":" << report.surviving_candidates.size()
      << ",\"serious_candidates\":" << report.serious_candidates.size()
      << ",\"false_interest_cases\":" << report.false_interest_cases.size()
      << ",\"failure_patterns\":" << report.failure_patterns.size()
      << ",\"residual_clusters\":" << report.residual_clusters
      << ",\"correction_attempts\":" << report.correction_attempts
      << ",\"successful_repairs\":" << report.successful_repairs
      << ",\"residual_benchmark_repaired\":" << (report.residual_benchmark.repaired ? "true" : "false")
      << ",\"schema_benchmark_inferred\":" << (report.schema_benchmark.inferred ? "true" : "false")
      << ",\"schema_compression_gain\":" << report.schema_benchmark.compression_gain
      << ",\"geometry_diagnostics_ran\":" << (report.geometry_diagnostics_ran ? "true" : "false")
      << ",\"geometry_regimes\":" << report.geometry_benchmark.regimes.size()
      << ",\"geometry_bridges\":" << report.geometry_benchmark.bridges.size()
      << ",\"geometry_hard_recovered\":" << report.geometry_benchmark.hard_recovered
      << ",\"geometry_hard_total\":" << report.geometry_benchmark.hard_total
      << ",\"geometry_leakage\":" << report.geometry_benchmark.leakage
      << ",\"numerical_truth_records\":" << report.geometry_benchmark.numerical_truth.records.size()
      << ",\"curved_executions\":" << report.geometry_benchmark.curved_executions.size()
      << ",\"coordinate_consistency\":" << (report.geometry_diagnostics_ran ? (report.geometry_benchmark.coordinate_consistency.passed ? "true" : "false") : "null")
      << ",\"boundary_policy_discrepancy\":" << report.geometry_benchmark.boundary_policy_discrepancy
      << ",\"deep_campaigns\":" << report.deep_discovery.campaigns.size()
      << ",\"deep_external_check_candidates\":" << report.deep_discovery.external_check_candidates
      << ",\"deep_serious_candidates\":" << report.deep_discovery.serious_candidates
      << ",\"deep_out_of_sample_recovery\":" << report.deep_discovery.out_of_sample_recovery_rate
      << ",\"axiomatic_campaigns\":" << report.axiomatic_discovery.campaigns.size()
      << ",\"axiomatic_predictions\":" << report.axiomatic_discovery.benchmarks.predictions
      << ",\"axiomatic_successes\":" << report.axiomatic_discovery.benchmarks.successful_predictions
      << ",\"axiomatic_out_of_sample\":" << report.axiomatic_discovery.benchmarks.out_of_sample_recoveries
      << ",\"unknown_campaigns\":" << report.unknown_discovery.campaigns.size()
      << ",\"unknown_hypotheses\":" << report.unknown_discovery.hypotheses_generated
      << ",\"unknown_held_out_successes\":" << report.unknown_discovery.stress.held_out.successes
      << ",\"scientific_leads\":" << report.scientific.leads.size()
      << ",\"scientific_eliminated\":" << report.scientific.eliminated_leads
      << ",\"scientific_unresolved\":" << report.scientific.unresolved_leads
      << ",\"scientific_leakage\":" << report.scientific.metrics.leakage
      << ",\"scientific_f1\":" << report.scientific.metrics.f1
      << ",\"unresolved_questions\":" << report.unresolved.size()
      << ",\"epistemic_status\":\"" << report.epistemic_status << "\"}";
  return out.str();
}
