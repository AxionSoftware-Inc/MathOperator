Layer18BenchmarkReport run_layer18_benchmarks() {
  Layer18BenchmarkReport report;
  report.outcomes.push_back(outcome("trusted-fact", "fully_discharged_trusted_fact", trusted_fact_case()));
  report.outcomes.push_back(outcome("open-premise", "open_obligation", open_obligation_case()));
  report.outcomes.push_back(outcome("unknown-regime", "unknown_regime", unknown_regime_case()));
  report.outcomes.push_back(outcome("falsified-target", "falsified", falsified_case()));
  report.outcomes.push_back(outcome("contradicted-regime", "contradicted", contradicted_case()));
  report.outcomes.push_back(outcome("shared-dag", "shared_obligation_dag", shared_dag_case()));
  report.outcomes.push_back(outcome("cyclic", "cyclic_dependency", cyclic_case()));
  report.indexed_plan = indexed_case();
  report.negative_controls.push_back(outcome("analogy-not-equality", "weak_relation_cannot_discharge", analogy_control()));
  report.negative_controls.push_back(outcome("unknown-side-condition", "unknown_cannot_discharge", unknown_side_condition_control()));
  report.negative_controls.push_back(outcome("display-name-only", "semantic_id_required", display_name_control()));
  report.negative_controls.push_back(outcome("numeric-vs-formal", "numeric_support_not_formal", numeric_formal_control()));
  report.negative_controls.push_back(outcome("missing-provenance", "provenance_required", missing_provenance_control()));
  report.negative_controls.push_back(outcome("numeric-support-only", "numeric_status_is_not_proof", numeric_support_only_case()));

  const auto layer17 = reasoning::run_layer17_benchmarks();
  const auto composition_case = reasoning::layer17_positive_cases()[0];
  std::vector<ProofRule> composition_proof_rules;
  for (const auto& rule : composition_case.problem.rules)
    composition_proof_rules.push_back(proof_rule_from_goal_rule(rule, true, ProofRuleKind::StructuralLineage));
  report.outcomes.push_back(outcome(
      "layer17-composition", "real_layer17_structural_candidate",
      ProofPlanner{}.plan(layer17.positive[0].result, 0, composition_case.problem.theory,
                          composition_case.problem.context, composition_proof_rules)));
  const auto multiple_case = reasoning::layer17_positive_cases()[4];
  for (std::size_t solution_index = 0; solution_index < layer17.positive[4].result.solutions.size(); ++solution_index) {
    const auto& solution = layer17.positive[4].result.solutions[solution_index];
    report.outcomes.push_back(outcome("layer17-alternative-" + solution.id, "separate_structural_solution",
                                      ProofPlanner{}.plan(layer17.positive[4].result, solution_index,
                                                          multiple_case.problem.theory,
                                                          multiple_case.problem.context)));
  }
  report.indexed_plan.refresh_id();
  std::vector<std::string> digests;
  for (const auto& item : report.outcomes) digests.push_back(item.plan.canonical());
  digests.push_back(report.indexed_plan.canonical());
  for (const auto& item : report.negative_controls) digests.push_back(item.plan.canonical());
  report.deterministic_digest = semantic::deterministic_id("layer18_benchmark_digest", list("plans", digests));
  return report;
}

std::string export_text(const ProofPlan& plan) {
  std::ostringstream out;
  out << "Status: " << to_string(plan.status) << "\n"
      << "Status reason: " << plan.status_reason << "\n"
      << "Plan ID: " << plan.id << "\n"
      << "Target: " << plan.target.id << "\n"
      << "Required evidence: " << to_string(plan.required_evidence) << "\n"
      << "Structural candidate: " << (plan.structural_candidate_id.empty() ? "none" : plan.structural_candidate_id) << "\n"
      << "Obligations generated/unique/duplicates: " << plan.accounting.generated_obligations << "/"
      << plan.accounting.unique_obligations << "/" << plan.accounting.duplicate_obligations << "\n"
      << "Discharged/open/unknown/falsified/contradicted/cyclic/unsupported/numeric: "
      << plan.accounting.automatically_discharged << "/" << plan.accounting.open << "/" << plan.accounting.unknown << "/"
      << plan.accounting.falsified << "/" << plan.accounting.contradicted << "/" << plan.accounting.cyclic << "/"
      << plan.accounting.unsupported << "/" << plan.accounting.numerically_supported << "\n"
      << "DAG nodes/edges: " << plan.nodes.size() << "/" << plan.edges.size() << "\n"
      << "Cycles: " << plan.cycles.size() << "\n"
      << "Accounting consistent: " << (plan.accounting_consistent() ? "yes" : "no") << "\n";
  for (const auto& obligation : plan.obligations)
    out << "Obligation " << obligation.id << " status=" << semantic::to_string(obligation.status)
        << " label=" << obligation.label << " reason=" << obligation.reason << "\n";
  return out.str();
}

std::string export_json(const ProofPlan& plan) {
  std::ostringstream out;
  out << "{\"id\":\"" << plan.id << "\",\"status\":\"" << to_string(plan.status)
      << "\",\"status_reason\":\"" << plan.status_reason << "\",\"required_evidence\":\""
      << to_string(plan.required_evidence) << "\",\"candidate\":\"" << plan.structural_candidate_id
      << "\",\"generated\":" << plan.accounting.generated_obligations << ",\"unique\":"
      << plan.accounting.unique_obligations << ",\"duplicates\":" << plan.accounting.duplicate_obligations
      << ",\"discharged\":" << plan.accounting.automatically_discharged << ",\"open\":" << plan.accounting.open
      << ",\"unknown\":" << plan.accounting.unknown << ",\"falsified\":" << plan.accounting.falsified
      << ",\"contradicted\":" << plan.accounting.contradicted << ",\"cyclic\":" << plan.accounting.cyclic
      << ",\"unsupported\":" << plan.accounting.unsupported << ",\"numeric\":"
      << plan.accounting.numerically_supported << ",\"nodes\":" << plan.nodes.size() << ",\"edges\":"
      << plan.edges.size() << ",\"cycles\":" << plan.cycles.size() << ",\"accounting_consistent\":"
      << (plan.accounting_consistent() ? "true" : "false") << "}";
  return out.str();
}

std::string export_text(const Layer18BenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 18 proof-planning benchmarks:\n";
  for (const auto& item : report.outcomes)
    out << item.id << " category=" << item.category << "\n" << export_text(item.plan);
  out << "Indexed benchmark:\n" << export_text(report.indexed_plan);
  out << "Layer 18 negative controls:\n";
  for (const auto& item : report.negative_controls)
    out << item.id << " category=" << item.category << "\n" << export_text(item.plan);
  out << "Deterministic digest: " << report.deterministic_digest << "\n";
  return out.str();
}

std::string export_json(const Layer18BenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"outcomes\":[";
  for (std::size_t index = 0; index < report.outcomes.size(); ++index) {
    if (index) out << ',';
    out << "{\"id\":\"" << report.outcomes[index].id << "\",\"category\":\""
        << report.outcomes[index].category << "\",\"plan\":" << export_json(report.outcomes[index].plan) << "}";
  }
  out << "],\"indexed\":" << export_json(report.indexed_plan) << ",\"negative_controls\":[";
  for (std::size_t index = 0; index < report.negative_controls.size(); ++index) {
    if (index) out << ',';
    out << "{\"id\":\"" << report.negative_controls[index].id << "\",\"category\":\""
        << report.negative_controls[index].category << "\",\"plan\":"
        << export_json(report.negative_controls[index].plan) << "}";
  }
  out << "],\"digest\":\"" << report.deterministic_digest << "\"}";
  return out.str();
}

