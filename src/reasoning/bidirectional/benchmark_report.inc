std::vector<GoalBenchmarkCase> layer17_positive_cases() {
  return {positive_composition_case(), positive_identity_case(), positive_indexed_case(),
          positive_multistep_case(), positive_multiple_case()};
}

std::vector<GoalBenchmarkCase> layer17_negative_cases() {
  return {negative_impossible_type_case(), negative_regime_case(), negative_missing_prerequisite_case(),
          negative_under_specified_case(), negative_near_match_case()};
}

Layer17BenchmarkReport run_layer17_benchmarks() {
  Layer17BenchmarkReport report;
  for (const auto& test : layer17_positive_cases())
    report.positive.push_back({test.id, test.category, GoalSearchEngine{}.run(test.problem)});
  for (const auto& test : layer17_negative_cases())
    report.negative.push_back({test.id, test.category, GoalSearchEngine{}.run(test.problem)});

  auto finite = positive_multiple_case().problem;
  finite.scope.max_forward_depth = 0;
  finite.scope.quotient_scope.max_depth = 0;
  finite.scope.candidate_budget = 0;
  finite.scope.quotient_scope.candidate_budget = 0;
  finite.scope.refresh_id();
  finite.refresh_id();
  report.finite_exhaustive = GoalSearchEngine{}.run(finite);
  auto budgeted = finite;
  budgeted.scope.candidate_budget = 1;
  budgeted.scope.quotient_scope.candidate_budget = 1;
  budgeted.scope.refresh_id();
  budgeted.refresh_id();
  report.finite_budgeted = GoalSearchEngine{}.run(budgeted);
  std::vector<std::string> expected = {"op.A", "op.B", "op.C"};
  report.finite_expected_solution_digest = semantic::deterministic_id("finite_solution_set", list("solutions", expected));

  auto performance = positive_composition_case().problem;
  performance.theory = benchmark_theory({{"op.A", "Scalar", "Vector"}, {"op.B", "Vector", "Matrix"},
                                          {"op.C", "Scalar", "Scalar"}, {"op.D", "Scalar", "Scalar"},
                                          {"op.E", "Matrix", "Scalar"}, {"op.F", "Vector", "Scalar"}});
  performance.context = benchmark_context();
  performance.target = definedness(performance.context,
                                   Expression::composition(Expression::operator_reference("op.B"),
                                                          Expression::operator_reference("op.A")),
                                   performance.context.active_regime);
  performance.scope = benchmark_scope(performance.theory, performance.context, 1, 3);
  performance.rules = composition_rules(performance.theory, performance.context);
  performance.policy.stop_after_first = true;
  performance.refresh_id();
  report.bidirectional_metrics = GoalSearchEngine{}.run(performance).metrics;
  auto forward_only = performance;
  forward_only.rules.clear();
  forward_only.policy.stop_after_first = false;
  report.forward_only_metrics = GoalSearchEngine{}.run(forward_only).metrics;
  return report;
}

std::string export_text(const GoalSearchResult& result) {
  std::ostringstream out;
  out << "Status: " << to_string(result.status) << "\n"
      << "Status reason: " << result.status_reason << "\n"
      << "Relative complete: " << (result.relative_complete ? "yes" : "no") << "\n"
      << "Forward states generated: " << result.metrics.forward_states_generated << "\n"
      << "Forward constructions considered: " << result.metrics.forward_constructions_considered << "\n"
      << "Forward retained quotient classes: " << result.metrics.forward_retained_classes << "\n"
      << "Forward type invalid/unknown: " << result.metrics.forward_type_invalid << "/" << result.metrics.forward_type_unknown << "\n"
      << "Forward quotient merges exact/canonical/proven/symmetry/consequence: "
      << result.metrics.forward_exact_merges << "/" << result.metrics.forward_canonical_merges << "/"
      << result.metrics.forward_proven_equivalent_merges << "/" << result.metrics.forward_symmetry_merges << "/"
      << result.metrics.forward_known_consequence_merges << "\n"
      << "Forward quotient lossy/unresolved: " << result.metrics.forward_lossy_reductions << "/"
      << result.metrics.forward_unresolved << "\n"
      << "Forward quotient termination: " << result.metrics.forward_termination_status << "\n"
      << "Forward quotient peak frontier/runtime ms: " << result.metrics.forward_peak_retained_frontier << "/"
      << std::fixed << std::setprecision(3) << result.metrics.forward_quotient_runtime_ms << "\n"
      << "Backward states generated: " << result.metrics.backward_states_generated << "\n"
      << "Quotient merges: " << result.metrics.quotient_merges << "\n"
      << "Meetings attempted/successful/rejected: " << result.metrics.frontier_meetings_attempted << "/"
      << result.metrics.successful_meetings << "/" << result.metrics.rejected_meetings << "\n"
      << "Goal decompositions: " << result.metrics.goal_decompositions << "\n"
      << "Budget pruned: " << result.metrics.budget_pruned << "\n"
      << "Unresolved goals: " << result.metrics.unresolved_goals << "\n"
      << "Peak forward/backward frontier: " << result.metrics.peak_forward_frontier << "/"
      << result.metrics.peak_backward_frontier << "\n"
      << "Solutions: " << result.solutions.size() << "\n"
      << "Runtime ms: " << std::fixed << std::setprecision(3) << result.metrics.runtime_ms << "\n"
      << "Ledger digest: " << result.ledger.record_digest << "\n";
  for (const auto& [reason, count] : result.ledger.counts)
    out << "Ledger[" << to_string(reason) << "]: " << count << "\n";
  for (const auto& solution : result.solutions)
    out << "Solution " << solution.id << " status=" << semantic::to_string(solution.status)
        << " complete=" << (solution.complete ? "yes" : "no") << "\n";
  return out.str();
}

std::string export_json(const GoalSearchResult& result) {
  std::ostringstream out;
  out << "{\"status\":\"" << to_string(result.status) << "\",\"status_reason\":\""
      << json_escape(result.status_reason) << "\",\"relative_complete\":" << (result.relative_complete ? "true" : "false")
      << ",\"forward_states_generated\":" << result.metrics.forward_states_generated
      << ",\"forward_constructions_considered\":" << result.metrics.forward_constructions_considered
      << ",\"forward_retained_classes\":" << result.metrics.forward_retained_classes
      << ",\"forward_type_invalid\":" << result.metrics.forward_type_invalid
      << ",\"forward_type_unknown\":" << result.metrics.forward_type_unknown
      << ",\"forward_exact_merges\":" << result.metrics.forward_exact_merges
      << ",\"forward_canonical_merges\":" << result.metrics.forward_canonical_merges
      << ",\"forward_proven_equivalent_merges\":" << result.metrics.forward_proven_equivalent_merges
      << ",\"forward_symmetry_merges\":" << result.metrics.forward_symmetry_merges
      << ",\"forward_known_consequence_merges\":" << result.metrics.forward_known_consequence_merges
      << ",\"forward_lossy_reductions\":" << result.metrics.forward_lossy_reductions
      << ",\"forward_unresolved\":" << result.metrics.forward_unresolved
      << ",\"forward_termination_status\":\"" << result.metrics.forward_termination_status << "\""
      << ",\"backward_states_generated\":" << result.metrics.backward_states_generated
      << ",\"quotient_merges\":" << result.metrics.quotient_merges
      << ",\"meetings_attempted\":" << result.metrics.frontier_meetings_attempted
      << ",\"successful_meetings\":" << result.metrics.successful_meetings
      << ",\"goal_decompositions\":" << result.metrics.goal_decompositions
      << ",\"budget_pruned\":" << result.metrics.budget_pruned
      << ",\"unresolved_goals\":" << result.metrics.unresolved_goals
      << ",\"solutions\":[";
  for (std::size_t index = 0; index < result.solutions.size(); ++index) {
    if (index) out << ',';
    out << "{\"id\":\"" << json_escape(result.solutions[index].id) << "\",\"status\":\""
        << semantic::to_string(result.solutions[index].status) << "\",\"complete\":"
        << (result.solutions[index].complete ? "true" : "false") << "}";
  }
  out << "],\"ledger_digest\":\"" << json_escape(result.ledger.record_digest) << "\"}";
  return out.str();
}

std::string export_text(const Layer17BenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 17 positive goal benchmarks:\n";
  for (const auto& outcome : report.positive)
    out << outcome.id << " category=" << outcome.category << "\n" << export_text(outcome.result);
  out << "Layer 17 negative goal controls:\n";
  for (const auto& outcome : report.negative)
    out << outcome.id << " category=" << outcome.category << "\n" << export_text(outcome.result);
  out << "Finite exhaustive solution benchmark:\n" << export_text(report.finite_exhaustive)
      << "Finite expected solution-set digest: " << report.finite_expected_solution_digest << "\n"
      << "Finite budgeted solution benchmark:\n" << export_text(report.finite_budgeted)
      << "Performance comparison:\n"
      << "Forward-only states=" << report.forward_only_metrics.forward_states_generated
      << " constructions=" << report.forward_only_metrics.forward_constructions_considered
      << " retained=" << report.forward_only_metrics.forward_retained_classes
      << " type-invalid=" << report.forward_only_metrics.forward_type_invalid
      << " peak-forward=" << report.forward_only_metrics.peak_forward_frontier
      << " runtime-ms=" << std::fixed << std::setprecision(3) << report.forward_only_metrics.runtime_ms
      << " backward-states=0 meetings=" << report.forward_only_metrics.frontier_meetings_attempted << "\n"
      << "Bidirectional forward states=" << report.bidirectional_metrics.forward_states_generated
      << " constructions=" << report.bidirectional_metrics.forward_constructions_considered
      << " retained=" << report.bidirectional_metrics.forward_retained_classes
      << " backward states=" << report.bidirectional_metrics.backward_states_generated
      << " meetings=" << report.bidirectional_metrics.frontier_meetings_attempted
      << " peak-forward/backward=" << report.bidirectional_metrics.peak_forward_frontier << "/"
      << report.bidirectional_metrics.peak_backward_frontier
      << " runtime-ms=" << std::fixed << std::setprecision(3) << report.bidirectional_metrics.runtime_ms
      << " successful-meetings=" << report.bidirectional_metrics.successful_meetings << "\n";
  return out.str();
}

std::string export_json(const Layer17BenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"positive\":[";
  for (std::size_t index = 0; index < report.positive.size(); ++index) {
    if (index) out << ',';
    out << "{\"id\":\"" << report.positive[index].id << "\",\"category\":\""
        << report.positive[index].category << "\",\"result\":" << export_json(report.positive[index].result) << "}";
  }
  out << "],\"negative\":[";
  for (std::size_t index = 0; index < report.negative.size(); ++index) {
    if (index) out << ',';
    out << "{\"id\":\"" << report.negative[index].id << "\",\"category\":\""
        << report.negative[index].category << "\",\"result\":" << export_json(report.negative[index].result) << "}";
  }
  out << "],\"finite_exhaustive\":" << export_json(report.finite_exhaustive)
      << ",\"finite_budgeted\":" << export_json(report.finite_budgeted)
      << ",\"forward_only_states\":" << report.forward_only_metrics.forward_states_generated
      << ",\"forward_only_constructions\":" << report.forward_only_metrics.forward_constructions_considered
      << ",\"bidirectional_forward_states\":" << report.bidirectional_metrics.forward_states_generated
      << ",\"bidirectional_constructions\":" << report.bidirectional_metrics.forward_constructions_considered
      << ",\"bidirectional_backward_states\":" << report.bidirectional_metrics.backward_states_generated << "}";
  return out.str();
}



