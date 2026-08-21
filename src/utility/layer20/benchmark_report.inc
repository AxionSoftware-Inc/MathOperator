std::string export_text(const Layer20BenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 20 Practical Utility Gate\n"
      << "Verdict: " << report.practical_utility_verdict << "\n"
      << "Formal backend: " << report.formal_backend_status << "\n"
      << "Cases: " << report.cases.size() << "\n";
  for (const auto& item : report.cases) {
    out << item.id << " tier=" << item.tier << " category=" << item.category
        << " structural=" << to_string(item.structural) << " proof=" << to_string(item.proof)
        << " search=" << to_string(item.search) << " scorer=" << item.scorer_outcome
        << " executed=" << (item.executed ? "yes" : "no")
        << " target_blind=" << (item.target_blind ? "yes" : "no")
        << " leakage_free=" << (item.leakage_free ? "yes" : "no") << "\n"
        << "  hidden_target=" << item.hidden_target << " expected=" << item.expected_expression << "\n"
        << "  candidates=" << item.candidate_expressions.size()
        << " raw=" << item.accounting.forward_constructions_considered
        << " forward_states=" << item.accounting.forward_states
        << " backward_states=" << item.accounting.backward_states
        << " meetings=" << item.accounting.meetings_attempted
        << " quotient_reductions=" << item.accounting.quotient_reductions
        << " budget_pruned=" << item.accounting.budget_pruned
        << " unresolved=" << item.accounting.unresolved
        << " relative_complete=" << (item.accounting.relative_complete ? "yes" : "no")
        << " reason=" << item.search_status_reason << "\n";
    for (const auto& expression : item.candidate_expressions) out << "  candidate=" << expression << "\n";
    for (const auto& removed : item.removed_items) out << "  removed=" << removed << "\n";
    for (const auto& audit : item.bundle_audits)
      out << "  audit candidate=" << audit.candidate_expression
          << " type=" << audit.candidate_type
          << " domain=" << audit.candidate_domain
          << " codomain=" << audit.candidate_codomain
          << " obligations=" << audit.total_obligations
          << " exact=" << audit.exact_discharged
          << " structural=" << audit.structural_discharged
          << " numeric=" << audit.numerically_supported
          << " unsupported=" << audit.unsupported
          << " open=" << audit.open
          << " falsified=" << audit.falsified
          << " evidence=" << audit.final_evidence_status
          << " novelty=" << verification::to_string(audit.novelty) << "\n";
    out << "  notes=" << item.notes << "\n";
  }
  out << "Forward discovery legacy generated=" << report.forward_discovery.legacy_raw_or_generated
      << " pruned=" << report.forward_discovery.legacy_pruned
      << " serious=" << report.forward_discovery.legacy_serious_candidates
      << " numerical=" << report.forward_discovery.legacy_numerical_experiments << "\n"
      << "Forward hidden fixture raw=" << report.forward_discovery.hidden_fixture_raw
      << " lossless_reductions=" << report.forward_discovery.hidden_fixture_lossless_reductions
      << " unresolved=" << report.forward_discovery.hidden_fixture_unresolved
      << " retained_classes=" << report.forward_discovery.hidden_fixture_retained_classes
      << " status=" << report.forward_discovery.hidden_fixture_status
      << " reconstructed=" << (report.forward_discovery.hidden_fixture_reconstructed ? "yes" : "no") << "\n"
      << "Summary exact=" << report.summary.exact
      << " valid_alternative=" << report.summary.valid_alternative
      << " partial=" << report.summary.partial
      << " miss=" << report.summary.miss
      << " false_positive=" << report.summary.false_positive
      << " negative_controls=" << report.summary.negative_controls
      << " negative_controls_passed=" << report.summary.negative_controls_passed
      << " search_exhausted=" << report.summary.search_exhausted
      << " search_budget_ended=" << report.summary.search_budget_ended
      << " search_unsupported_language=" << report.summary.search_unsupported_language << "\n"
      << "Leakage audit: " << (report.leakage.passed() ? "PASS" : "FAIL")
      << " opaque_ids=" << (report.leakage.opaque_id_robust ? "PASS" : "FAIL")
      << " discovery_numerics=" << report.leakage.discovery_numerical_experiments << "\n"
      << "Determinism: " << (report.determinism.passed ? "PASS" : "FAIL")
      << " repetitions=" << report.determinism.repetitions << " digest=" << report.deterministic_digest << "\n"
      << "Top bottlenecks: " << list("bottlenecks", report.top_bottlenecks, false) << "\n";
  return out.str();
}

std::string export_json(const Layer20BenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.practical_utility_verdict)
      << "\",\"formal_backend_status\":\"" << json_escape(report.formal_backend_status)
      << "\",\"deterministic_digest\":\"" << json_escape(report.deterministic_digest)
      << "\",\"determinism\":{\"repetitions\":" << report.determinism.repetitions
      << ",\"passed\":" << (report.determinism.passed ? "true" : "false")
      << ",\"reference_digest\":\"" << json_escape(report.determinism.reference_digest) << "\",\"digests\":[";
  for (std::size_t index = 0; index < report.determinism.compared_digests.size(); ++index) {
    if (index != 0) out << ",";
    out << "\"" << json_escape(report.determinism.compared_digests[index]) << "\"";
  }
  out << "]},\"leakage\":{\"passed\":" << (report.leakage.passed() ? "true" : "false")
      << ",\"benchmark_id_in_solver_input\":" << (report.leakage.benchmark_id_in_solver_input ? "true" : "false")
      << ",\"hidden_operator_in_solver_input\":" << (report.leakage.hidden_operator_id_or_name_in_solver_input ? "true" : "false")
      << ",\"alias_or_description_leakage\":" << (report.leakage.alias_or_description_leakage ? "true" : "false")
      << ",\"expected_expression_in_solver_input\":" << (report.leakage.expected_expression_in_solver_input ? "true" : "false")
      << ",\"relation_or_metadata_leakage\":" << (report.leakage.relation_or_metadata_leakage ? "true" : "false")
      << ",\"scorer_data_in_solver_input\":" << (report.leakage.scorer_data_in_solver_input ? "true" : "false")
      << ",\"target_specific_branch_found\":" << (report.leakage.target_specific_branch_found ? "true" : "false")
      << ",\"opaque_id_robust\":" << (report.leakage.opaque_id_robust ? "true" : "false")
      << ",\"runtime_llm_calls\":" << (report.leakage.runtime_llm_calls ? "true" : "false")
      << ",\"discovery_numerical_experiments\":" << report.leakage.discovery_numerical_experiments
      << "},\"summary\":{\"exact\":" << report.summary.exact
      << ",\"valid_alternative\":" << report.summary.valid_alternative
      << ",\"partial\":" << report.summary.partial
      << ",\"miss\":" << report.summary.miss
      << ",\"false_positive\":" << report.summary.false_positive
      << ",\"proof_complete\":" << report.summary.proof_complete
      << ",\"proof_partial\":" << report.summary.proof_partial
      << ",\"proof_open\":" << report.summary.proof_open
      << ",\"proof_unsupported\":" << report.summary.proof_unsupported
      << ",\"proof_falsified\":" << report.summary.proof_falsified
      << ",\"search_exhausted\":" << report.summary.search_exhausted
      << ",\"search_budget_ended\":" << report.summary.search_budget_ended
      << ",\"search_incomplete_unknown\":" << report.summary.search_incomplete_unknown
      << ",\"search_unsupported_language\":" << report.summary.search_unsupported_language
      << ",\"negative_controls\":" << report.summary.negative_controls
      << ",\"negative_controls_passed\":" << report.summary.negative_controls_passed
      << "},\"cases\":[";
  for (std::size_t index = 0; index < report.cases.size(); ++index) {
    if (index != 0) out << ",";
    const auto& item = report.cases[index];
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"tier\":\"" << json_escape(item.tier)
        << "\",\"category\":\"" << json_escape(item.category) << "\",\"hidden_target\":\""
        << json_escape(item.hidden_target) << "\",\"expected_expression\":\""
        << json_escape(item.expected_expression) << "\",\"structural\":\"" << to_string(item.structural)
        << "\",\"proof\":\"" << to_string(item.proof) << "\",\"search\":\"" << to_string(item.search)
        << "\",\"scorer_outcome\":\"" << json_escape(item.scorer_outcome)
        << "\",\"executed\":" << (item.executed ? "true" : "false")
        << ",\"target_blind\":" << (item.target_blind ? "true" : "false")
        << ",\"leakage_free\":" << (item.leakage_free ? "true" : "false")
        << ",\"opaque_id_case\":" << (item.opaque_id_case ? "true" : "false")
        << ",\"problem_id\":\"" << json_escape(item.problem_id) << "\",\"target_id\":\""
        << json_escape(item.target_id) << "\",\"search_status_reason\":\""
        << json_escape(item.search_status_reason) << "\",\"candidate_expressions\":[";
    for (std::size_t candidate = 0; candidate < item.candidate_expressions.size(); ++candidate) {
      if (candidate != 0) out << ",";
      out << "\"" << json_escape(item.candidate_expressions[candidate]) << "\"";
    }
    out << "],\"removed_items\":[";
    for (std::size_t removed = 0; removed < item.removed_items.size(); ++removed) {
      if (removed != 0) out << ",";
      out << "\"" << json_escape(item.removed_items[removed]) << "\"";
    }
    out << "],\"visible_prerequisites\":[";
    for (std::size_t prerequisite = 0; prerequisite < item.visible_prerequisites.size(); ++prerequisite) {
      if (prerequisite != 0) out << ",";
      out << "\"" << json_escape(item.visible_prerequisites[prerequisite]) << "\"";
    }
    out << "],\"accounting\":{\"forward_constructions_considered\":"
        << item.accounting.forward_constructions_considered
        << ",\"forward_states\":" << item.accounting.forward_states
        << ",\"backward_states\":" << item.accounting.backward_states
        << ",\"quotient_reductions\":" << item.accounting.quotient_reductions
        << ",\"meetings_attempted\":" << item.accounting.meetings_attempted
        << ",\"solution_candidates\":" << item.accounting.solution_candidates
        << ",\"budget_pruned\":" << item.accounting.budget_pruned
        << ",\"unresolved\":" << item.accounting.unresolved
        << ",\"type_invalid\":" << item.accounting.type_invalid
        << ",\"type_unknown\":" << item.accounting.type_unknown
        << ",\"retained_frontier\":" << item.accounting.retained_frontier
        << ",\"termination_status\":\"" << json_escape(item.accounting.termination_status)
        << "\",\"relative_complete\":" << (item.accounting.relative_complete ? "true" : "false")
        << ",\"search_runtime_ms\":" << item.accounting.search_runtime_ms
        << ",\"proof_plan_runtime_ms\":" << item.accounting.proof_plan_runtime_ms
        << ",\"verification_runtime_ms\":" << item.accounting.verification_runtime_ms << "},\"notes\":\""
        << json_escape(item.notes) << "\",\"result_bundles\":[";
    for (std::size_t bundle = 0; bundle < item.result_bundles.size(); ++bundle) {
      if (bundle != 0) out << ",";
      out << verification::export_json(item.result_bundles[bundle]);
    }
    out << "],\"bundle_audits\":[";
    for (std::size_t audit = 0; audit < item.bundle_audits.size(); ++audit) {
      if (audit != 0) out << ",";
      const auto& value = item.bundle_audits[audit];
      out << "{\"candidate_expression\":\"" << json_escape(value.candidate_expression)
          << "\",\"candidate_type\":\"" << json_escape(value.candidate_type)
          << "\",\"candidate_domain\":\"" << json_escape(value.candidate_domain)
          << "\",\"candidate_codomain\":\"" << json_escape(value.candidate_codomain)
          << "\",\"context\":\"" << json_escape(value.context)
          << "\",\"assumptions\":[";
      for (std::size_t assumption = 0; assumption < value.assumptions.size(); ++assumption) {
        if (assumption != 0) out << ",";
        out << "\"" << json_escape(value.assumptions[assumption]) << "\"";
      }
      out << "],\"validity_regime\":\"" << json_escape(value.validity_regime)
          << "\",\"forward_lineage\":[";
      for (std::size_t lineage = 0; lineage < value.forward_lineage.size(); ++lineage) {
        if (lineage != 0) out << ",";
        out << "\"" << json_escape(value.forward_lineage[lineage]) << "\"";
      }
      out << "],\"backward_lineage\":[";
      for (std::size_t lineage = 0; lineage < value.backward_lineage.size(); ++lineage) {
        if (lineage != 0) out << ",";
        out << "\"" << json_escape(value.backward_lineage[lineage]) << "\"";
      }
      out << "],\"quotient_provenance\":[";
      for (std::size_t provenance = 0; provenance < value.quotient_provenance.size(); ++provenance) {
        if (provenance != 0) out << ",";
        out << "\"" << json_escape(value.quotient_provenance[provenance]) << "\"";
      }
      out << "],\"proof_plan_id\":\"" << json_escape(value.proof_plan_id)
          << "\",\"total_obligations\":" << value.total_obligations
          << ",\"exact_discharged\":" << value.exact_discharged
          << ",\"structural_discharged\":" << value.structural_discharged
          << ",\"numerically_supported\":" << value.numerically_supported
          << ",\"unsupported\":" << value.unsupported
          << ",\"open\":" << value.open
          << ",\"falsified\":" << value.falsified
          << ",\"formal_verification_available\":" << (value.formal_verification_available ? "true" : "false")
          << ",\"final_evidence_status\":\"" << json_escape(value.final_evidence_status)
          << "\",\"novelty\":\"" << verification::to_string(value.novelty)
          << "\",\"theory_version\":\"" << json_escape(value.theory_version) << "\"}";
    }
    out << "]}";
  }
  out << "],\"forward_discovery\":{\"legacy_raw_or_generated\":"
      << report.forward_discovery.legacy_raw_or_generated
      << ",\"legacy_pruned\":" << report.forward_discovery.legacy_pruned
      << ",\"legacy_serious_candidates\":" << report.forward_discovery.legacy_serious_candidates
      << ",\"legacy_numerical_experiments\":" << report.forward_discovery.legacy_numerical_experiments
      << ",\"hidden_fixture_raw\":" << report.forward_discovery.hidden_fixture_raw
      << ",\"hidden_fixture_lossless_reductions\":" << report.forward_discovery.hidden_fixture_lossless_reductions
      << ",\"hidden_fixture_unresolved\":" << report.forward_discovery.hidden_fixture_unresolved
      << ",\"hidden_fixture_retained_classes\":" << report.forward_discovery.hidden_fixture_retained_classes
      << ",\"hidden_fixture_candidate\":\"" << json_escape(report.forward_discovery.hidden_fixture_candidate)
      << "\",\"hidden_fixture_status\":\"" << json_escape(report.forward_discovery.hidden_fixture_status)
      << "\",\"hidden_fixture_reconstructed\":" << (report.forward_discovery.hidden_fixture_reconstructed ? "true" : "false")
      << ",\"relative_complete\":" << (report.forward_discovery.relative_complete ? "true" : "false") << "},\"atlas_dependence\":{\"known_operator_selection\":\""
      << json_escape(report.atlas_dependence.known_operator_selection) << "\",\"held_out_fact_derivation\":\""
      << json_escape(report.atlas_dependence.held_out_fact_derivation) << "\",\"held_out_operator_reconstruction\":\""
      << json_escape(report.atlas_dependence.held_out_operator_reconstruction) << "\",\"never_named_expression_synthesis\":\""
      << json_escape(report.atlas_dependence.never_named_expression_synthesis) << "\",\"cross_space_transfer\":\""
      << json_escape(report.atlas_dependence.cross_space_transfer) << "\",\"unsupported_missing_primitive\":\""
      << json_escape(report.atlas_dependence.unsupported_missing_primitive) << "\"";
  out << "},\"grammar\":{\"supported\":[";
  for (std::size_t index = 0; index < report.grammar.supported.size(); ++index) {
    if (index != 0) out << ",";
    out << "\"" << json_escape(report.grammar.supported[index]) << "\"";
  }
  out << "],\"not_generated_or_missing\":[";
  for (std::size_t index = 0; index < report.grammar.not_generated_or_missing.size(); ++index) {
    if (index != 0) out << ",";
    out << "\"" << json_escape(report.grammar.not_generated_or_missing[index]) << "\"";
  }
  out << "],\"unrestricted_linear_combinations\":"
      << (report.grammar.unrestricted_linear_combinations ? "true" : "false") << "},\"top_bottlenecks\":[";
  for (std::size_t index = 0; index < report.top_bottlenecks.size(); ++index) {
    if (index != 0) out << ",";
    out << "\"" << json_escape(report.top_bottlenecks[index]) << "\"";
  }
  out << "]}";
  return out.str();
}

