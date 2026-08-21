// Layer 22 benchmark execution and serialization.

Layer22BenchmarkReport run_layer22_benchmarks(const atlas::Atlas& atlas) {
  auto report = run_suite_once(atlas);
  report.determinism.reference_digest = semantic::deterministic_id("layer22_benchmark_digest", report.canonical());
  report.deterministic_digest = report.determinism.reference_digest;
  report.determinism.digests.push_back(report.deterministic_digest);
  report.determinism.passed = true;
  for (std::size_t index = 1; index < report.determinism.repetitions; ++index) {
    const auto replay = run_suite_once(atlas);
    const auto digest = semantic::deterministic_id("layer22_benchmark_digest", replay.canonical());
    report.determinism.digests.push_back(digest);
    report.determinism.passed = report.determinism.passed && digest == report.deterministic_digest;
  }
  return report;
}

std::string export_text(const Layer22BenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 22 Constraint-Guided Mathematical Synthesis v1\n"
      << "Verdict: " << report.verdict << "\n"
      << "Cases: " << report.cases.size() << "\n"
      << "Leakage: " << (report.leakage.passed ? "PASS" : "FAIL") << " opaque_id="
      << (report.leakage.opaque_id_robust ? "PASS" : "FAIL") << " numerics="
      << (report.leakage.numerical_guidance ? "USED" : "0") << " runtime_llm="
      << (report.leakage.runtime_llm ? "USED" : "0") << "\n";
  for (const auto& item : report.cases) {
    out << item.id << " category=" << item.category << " classification=" << item.classification
        << " scorer=" << item.scorer_outcome << " search=" << item.search_status
        << " target_blind=" << (item.target_blind ? "yes" : "no")
        << " leakage_free=" << (item.leakage_free ? "yes" : "no")
        << " opaque=" << (item.opaque_id_case ? "yes" : "no") << "\n"
        << "  candidates=" << item.candidate_expressions.size()
        << " raw_attempts=" << item.metrics.raw_constructor_attempts
        << " type_compatible=" << item.metrics.type_compatible_candidates
        << " avoided_before_child_expansion=" << item.metrics.branches_avoided_before_child_expansion
        << " hard_prunes=" << item.metrics.hard_constraint_prunes
        << " unknown=" << item.metrics.unknown_branches
        << " unsupported=" << item.metrics.unsupported_constraints
        << " exact=" << item.metrics.exact_constraint_compatible
        << " obligations=" << item.proof_obligation_summary << "\n";
  }
  out << "Scaling\n";
  for (const auto& point : report.scaling)
    out << "  operators=" << point.primitive_operators << " layer21_compatible=" << point.layer21_compatible
        << " layer22_raw=" << point.layer22_raw_attempts << " avoided=" << point.layer22_branches_avoided
        << " hard_prunes=" << point.layer22_hard_prunes << " unknown=" << point.layer22_unknown
        << " retained=" << point.layer22_retained << " peak=" << point.layer22_peak_frontier << "\n";
  out << "Real Atlas: fully_structured_facts=" << report.real_atlas_fully_structured_facts
      << " status=" << report.real_atlas_status << "\n"
      << "Determinism: " << (report.determinism.passed ? "PASS" : "FAIL") << " digest=" << report.deterministic_digest << "\n";
  return out.str();
}

std::string export_json(const Layer22BenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"deterministic_digest\":\""
      << json_escape(report.deterministic_digest) << "\",\"determinism\":{\"repetitions\":"
      << report.determinism.repetitions << ",\"passed\":" << (report.determinism.passed ? "true" : "false") << ",\"digests\":[";
  for (std::size_t i = 0; i < report.determinism.digests.size(); ++i) {
    if (i) out << ",";
    out << "\"" << json_escape(report.determinism.digests[i]) << "\"";
  }
  out << "]},\"leakage\":{\"passed\":" << (report.leakage.passed ? "true" : "false")
      << ",\"opaque_id_robust\":" << (report.leakage.opaque_id_robust ? "true" : "false")
      << ",\"operator_id_or_name_leak\":" << (report.leakage.operator_id_or_name_leak ? "true" : "false")
      << ",\"scorer_in_search\":" << (report.leakage.scorer_in_search ? "true" : "false")
      << ",\"numerical_guidance\":" << (report.leakage.numerical_guidance ? "true" : "false")
      << ",\"runtime_llm\":" << (report.leakage.runtime_llm ? "true" : "false") << "},\"cases\":[";
  for (std::size_t i = 0; i < report.cases.size(); ++i) {
    if (i) out << ",";
    out << case_json(report.cases[i]);
  }
  out << "],\"scaling\":[";
  for (std::size_t i = 0; i < report.scaling.size(); ++i) {
    if (i) out << ",";
    const auto& item = report.scaling[i];
    out << "{\"operators\":" << item.primitive_operators << ",\"layer21_compatible\":" << item.layer21_compatible
        << ",\"layer22_raw_attempts\":" << item.layer22_raw_attempts << ",\"branches_avoided\":"
        << item.layer22_branches_avoided << ",\"hard_prunes\":" << item.layer22_hard_prunes
        << ",\"unknown\":" << item.layer22_unknown << ",\"retained\":" << item.layer22_retained
        << ",\"peak_frontier\":" << item.layer22_peak_frontier << "}";
  }
  out << "],\"real_atlas\":{\"fully_structured_facts\":" << report.real_atlas_fully_structured_facts
      << ",\"status\":\"" << json_escape(report.real_atlas_status) << "\",\"notes\":\""
      << json_escape(report.real_atlas_notes) << "\"},\"bottlenecks\":[";
  for (std::size_t i = 0; i < report.top_bottlenecks.size(); ++i) {
    if (i) out << ",";
    out << "\"" << json_escape(report.top_bottlenecks[i]) << "\"";
  }
  out << "]}";
  return out.str();
}

