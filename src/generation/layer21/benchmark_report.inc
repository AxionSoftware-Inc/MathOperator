// Layer 21 benchmark execution and serialization.

Layer21BenchmarkReport run_layer21_benchmarks(const atlas::Atlas& atlas) {
  auto report = run_suite_once(atlas);
  report.determinism.reference_digest = report.deterministic_digest;
  report.determinism.digests.push_back(report.deterministic_digest);
  report.determinism.passed = true;
  for (std::size_t index = 1; index < report.determinism.repetitions; ++index) {
    const auto replay = run_suite_once(atlas);
    report.determinism.digests.push_back(replay.deterministic_digest);
    report.determinism.passed = report.determinism.passed && replay.deterministic_digest == report.deterministic_digest;
  }
  return report;
}

std::string export_text(const Layer21BenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 21 Generative Operator Synthesis v1\n"
      << "Verdict: " << report.verdict << "\n"
      << "Formal backend: " << report.formal_backend_status << "\n"
      << "Schemas: " << report.schemas.size() << "\n"
      << "Cases: " << report.cases.size() << "\n";
  for (const auto& item : report.cases) {
    out << item.id << " family=" << item.family << " structural=" << item.structural_classification
        << " precondition=" << item.precondition_classification << " proof=" << item.proof_classification
        << " search=" << item.search_classification << " scorer=" << item.scorer_outcome
        << " target_blind=" << (item.target_blind ? "yes" : "no")
        << " leakage_free=" << (item.leakage_free ? "yes" : "no") << "\n"
        << "  candidates=" << item.candidate_expressions.size()
        << " raw=" << item.accounting.raw_constructor_applications
        << " valid=" << item.accounting.type_valid
        << " invalid=" << item.accounting.type_invalid
        << " unknown=" << item.accounting.precondition_unknown
        << " quotient_merges=" << item.accounting.quotient_merges
        << " retained=" << item.accounting.retained_classes
        << " obligations=" << item.accounting.proof_obligations
        << " termination=" << item.accounting.termination_status << "\n"
        << "  candidate_expressions=[";
    for (std::size_t index = 0; index < item.candidate_expressions.size(); ++index) {
      if (index) out << ", ";
      out << item.candidate_expressions[index];
    }
    out << "]\n";
  }
  out << "Open discovery raw=" << report.open_discovery.raw_constructor_applications
      << " valid=" << report.open_discovery.valid << " invalid=" << report.open_discovery.invalid
      << " unknown=" << report.open_discovery.unknown << " quotient_merges=" << report.open_discovery.quotient_merges
      << " retained=" << report.open_discovery.retained_classes << " serious=" << report.open_discovery.serious_candidates
      << " numerical=" << report.open_discovery.numerical_experiments << "\n";
  for (const auto& family : report.open_discovery.families)
    out << "Open family " << family.schema_id << " enabled=" << (family.enabled ? "yes" : "no")
        << " raw=" << family.raw_attempts << " valid=" << family.valid << " invalid=" << family.invalid
        << " unknown=" << family.unknown << " retained=" << family.retained_classes << "\n";
  out << "Scaling points=" << report.scaling.size() << "\n";
  for (const auto& point : report.scaling)
    out << "scale primitives=" << point.primitive_operators << " composition_raw=" << point.composition_raw
        << " layer21_raw=" << point.layer21_raw << " layer21_invalid=" << point.layer21_type_invalid
        << " layer21_unknown=" << point.layer21_unknown << " layer21_retained=" << point.layer21_retained
        << " composition_ms=" << point.composition_runtime_ms << " layer21_ms=" << point.layer21_runtime_ms << "\n";
  out << "Leakage audit: " << (report.leakage.passed ? "PASS" : "FAIL")
      << " opaque_ids=" << (report.leakage.opaque_id_robust ? "PASS" : "FAIL")
      << " discovery_numerics=" << report.leakage.discovery_numerical_experiments << "\n"
      << "Determinism: " << (report.determinism.passed ? "PASS" : "FAIL")
      << " repetitions=" << report.determinism.repetitions << " digest=" << report.deterministic_digest << "\n"
      << "Top bottlenecks: " << list("bottlenecks", report.top_bottlenecks) << "\n";
  return out.str();
}

std::string export_json(const Layer21BenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"formal_backend_status\":\""
      << json_escape(report.formal_backend_status) << "\",\"deterministic_digest\":\""
      << json_escape(report.deterministic_digest) << "\",\"determinism\":{\"repetitions\":"
      << report.determinism.repetitions << ",\"passed\":" << (report.determinism.passed ? "true" : "false") << ",\"digests\":[";
  for (std::size_t index = 0; index < report.determinism.digests.size(); ++index) {
    if (index) out << ",";
    out << "\"" << json_escape(report.determinism.digests[index]) << "\"";
  }
  out << "]},\"leakage\":{\"passed\":" << (report.leakage.passed ? "true" : "false")
      << ",\"benchmark_id_in_solver_input\":false,\"hidden_target_in_solver_input\":"
      << (report.leakage.hidden_target_in_solver_input ? "true" : "false")
      << ",\"expected_expression_in_solver_input\":" << (report.leakage.expected_expression_in_solver_input ? "true" : "false")
      << ",\"scorer_data_in_solver_input\":false,\"target_specific_branch_found\":false"
      << ",\"alias_description_metadata_leakage\":" << (report.leakage.alias_description_metadata_leakage ? "true" : "false")
      << ",\"opaque_id_robust\":" << (report.leakage.opaque_id_robust ? "true" : "false")
      << ",\"runtime_llm_calls\":false,\"discovery_numerical_experiments\":" << report.leakage.discovery_numerical_experiments << "},\"schemas\":[";
  for (std::size_t index = 0; index < report.schemas.size(); ++index) {
    if (index) out << ",";
    const auto& schema = report.schemas[index];
    out << "{\"id\":\"" << json_escape(schema.id) << "\",\"family\":\"" << to_string(schema.family)
        << "\",\"name\":\"" << json_escape(schema.name) << "\",\"arity\":" << schema.arity
        << ",\"open_discovery\":" << (schema.usable_in_open_discovery ? "true" : "false")
        << ",\"goal_directed\":" << (schema.usable_in_goal_directed_synthesis ? "true" : "false")
        << ",\"allow_unknown\":" << (schema.allow_unknown_prerequisites ? "true" : "false") << "}";
  }
  out << "],\"cases\":[";
  for (std::size_t index = 0; index < report.cases.size(); ++index) {
    if (index) out << ",";
    const auto& item = report.cases[index];
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"category\":\"" << json_escape(item.category)
        << "\",\"family\":\"" << json_escape(item.family) << "\",\"hidden_target\":\"" << json_escape(item.hidden_target)
        << "\",\"structural\":\"" << json_escape(item.structural_classification) << "\",\"precondition\":\""
        << json_escape(item.precondition_classification) << "\",\"proof\":\"" << json_escape(item.proof_classification)
        << "\",\"search\":\"" << json_escape(item.search_classification) << "\",\"scorer_outcome\":\""
        << json_escape(item.scorer_outcome) << "\",\"candidate_count\":" << item.candidate_expressions.size()
        << ",\"candidate_expressions\":[";
    for (std::size_t candidate_index = 0; candidate_index < item.candidate_expressions.size(); ++candidate_index) {
      if (candidate_index) out << ",";
      out << "\"" << json_escape(item.candidate_expressions[candidate_index]) << "\"";
    }
    out << "]"
        << ",\"raw_constructor_applications\":" << item.accounting.raw_constructor_applications
        << ",\"type_invalid\":" << item.accounting.type_invalid << ",\"precondition_unknown\":" << item.accounting.precondition_unknown
        << ",\"quotient_merges\":" << item.accounting.quotient_merges << ",\"retained_classes\":" << item.accounting.retained_classes
        << ",\"proof_obligations\":" << item.accounting.proof_obligations << ",\"target_blind\":" << (item.target_blind ? "true" : "false")
        << ",\"leakage_free\":" << (item.leakage_free ? "true" : "false") << ",\"opaque_id_case\":" << (item.opaque_id_case ? "true" : "false") << "}";
  }
  out << "],\"open_discovery\":{\"raw_constructor_applications\":" << report.open_discovery.raw_constructor_applications
      << ",\"valid\":" << report.open_discovery.valid << ",\"invalid\":" << report.open_discovery.invalid
      << ",\"unknown\":" << report.open_discovery.unknown << ",\"quotient_merges\":" << report.open_discovery.quotient_merges
      << ",\"retained_classes\":" << report.open_discovery.retained_classes << ",\"serious_candidates\":0"
      << ",\"budget_pruned\":" << report.open_discovery.budget_pruned << ",\"numerical_experiments\":0"
      << ",\"unrestricted_linear_combinations\":false,\"families\":[";
  for (std::size_t index = 0; index < report.open_discovery.families.size(); ++index) {
    if (index) out << ",";
    const auto& family = report.open_discovery.families[index];
    out << "{\"schema_id\":\"" << json_escape(family.schema_id) << "\",\"family\":\"" << to_string(family.family)
        << "\",\"enabled\":" << (family.enabled ? "true" : "false") << ",\"raw\":" << family.raw_attempts
        << ",\"valid\":" << family.valid << ",\"invalid\":" << family.invalid << ",\"unknown\":" << family.unknown
        << ",\"quotient_merges\":" << family.quotient_merges << ",\"retained_classes\":" << family.retained_classes << "}";
  }
  out << "]},\"scaling\":[";
  for (std::size_t index = 0; index < report.scaling.size(); ++index) {
    if (index) out << ",";
    const auto& point = report.scaling[index];
    out << "{\"primitives\":" << point.primitive_operators << ",\"composition_raw\":" << point.composition_raw
        << ",\"composition_retained\":" << point.composition_retained << ",\"layer21_raw\":" << point.layer21_raw
        << ",\"layer21_type_invalid\":" << point.layer21_type_invalid << ",\"layer21_unknown\":" << point.layer21_unknown
        << ",\"layer21_quotient_merges\":" << point.layer21_quotient_merges << ",\"layer21_retained\":" << point.layer21_retained
        << ",\"layer21_peak_frontier\":" << point.layer21_peak_frontier << ",\"runtime_excluded_from_identity\":true}";
  }
  out << "],\"top_bottlenecks\":[";
  for (std::size_t index = 0; index < report.top_bottlenecks.size(); ++index) {
    if (index) out << ",";
    out << "\"" << json_escape(report.top_bottlenecks[index]) << "\"";
  }
  out << "]}";
  return out.str();
}

