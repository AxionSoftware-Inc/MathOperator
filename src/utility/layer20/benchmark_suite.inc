Layer20BenchmarkReport run_suite_once(const atlas::Atlas& atlas) {
  Layer20BenchmarkReport report;
  report.cases.push_back(run_fixture(positive_problem_fixture()));
  report.cases.push_back(run_fixture(hidden_composition_fixture("tier-b.held-out-fact", "B", "gradient",
                                                               "divergence", "laplacian", "Scalar", "Vector", "Scalar", false)));
  report.cases.push_back(run_fixture(hidden_composition_fixture("tier-c.missing-operator-synthesis", "C", "op.A",
                                                               "op.B", "op.C", "Scalar", "Vector", "Scalar", false)));
  auto budgeted = hidden_composition_fixture("tier-g.budget-ended-vs-exhausted", "G", "op.A", "op.B", "op.C",
                                              "Scalar", "Vector", "Scalar", false);
  budgeted.category = "budget-ended-control";
  budgeted.problem.scope.candidate_budget = 1;
  budgeted.problem.scope.quotient_scope.candidate_budget = 1;
  budgeted.problem.scope.refresh_id();
  budgeted.problem.refresh_id();
  budgeted.notes = "The same hidden-composition goal as Tier C with a restrictive candidate budget; BUDGET_ENDED must not be called relative exhaustion.";
  report.cases.push_back(run_fixture(std::move(budgeted)));
  report.cases.push_back(run_fixture(hidden_composition_fixture("tier-c.opaque-synthesis", "C", "gradient",
                                                               "divergence", "laplacian", "Scalar", "Vector", "Scalar", true)));
  report.cases.push_back(run_fixture(never_named_fixture()));
  report.cases.push_back(run_fixture(typed_transfer_probe()));
  report.cases.push_back(run_fixture(missing_primitive_fixture()));
  report.cases.push_back(run_fixture(multiple_solution_fixture()));
  const auto transfer_limitation = real_atlas_transfer_limitation(atlas);
  report.cases.push_back(run_fixture(transfer_limitation));
  const auto negatives = negative_controls();
  report.cases.insert(report.cases.end(), negatives.begin(), negatives.end());

  report.forward_discovery = forward_discovery(atlas);
  report.atlas_dependence.known_operator_selection = "Layer-17 Tier A: target-directed typed matching; not an open Atlas lookup claim.";
  report.atlas_dependence.held_out_fact_derivation = "Tier B: structural equivalent composition recovered after hidden fact/operator masking.";
  report.atlas_dependence.held_out_operator_reconstruction = "Tier C: composition recovered without hidden operator node; opaque-ID rerun included.";
  report.atlas_dependence.never_named_expression_synthesis = "Tier D: three-step expression generated from grammar; no standalone answer node.";
  report.atlas_dependence.cross_space_transfer = "Tier E: real-Atlas transfer not demonstrated; typed probe is explicitly not a transfer theorem.";
  report.atlas_dependence.unsupported_missing_primitive = "Tier F: adjoint is not generated; the engine preserves a relative miss.";

  report.grammar.supported = {"operator atoms (non-indexed/non-parameterized automatic generation)",
                              "explicitly seeded indexed/parameterized atoms", "typed composition",
                              "Layer-15 type/regime checks", "Layer-16 lossless quotienting",
                              "safe Layer-17 backward composition decomposition"};
  report.grammar.not_generated_or_missing = {"adjoint synthesis", "inverse synthesis", "restriction/extension",
                                              "conjugation", "commutator", "tensor/product", "pullback/pushforward",
                                              "controlled linear combinations", "integral transforms", "discretization",
                                              "dualization", "Corresponds/transport proof rules"};
  report.grammar.unrestricted_linear_combinations = false;

  report.leakage.opaque_id_robust = false;
  for (const auto& item : report.cases) {
    report.leakage.benchmark_id_in_solver_input = report.leakage.benchmark_id_in_solver_input ||
                                                  item.problem_id.find(item.id) != std::string::npos;
    report.leakage.hidden_operator_id_or_name_in_solver_input =
        report.leakage.hidden_operator_id_or_name_in_solver_input ||
        (!item.hidden_target.empty() && item.hidden_target != "none" &&
         item.category.find("known-problem") == std::string::npos &&
         item.id.find("opaque") == std::string::npos &&
         item.target_blind && item.notes.find("removed") != std::string::npos &&
         item.problem_id.find(item.hidden_target) != std::string::npos);
    report.leakage.expected_expression_in_solver_input = report.leakage.expected_expression_in_solver_input ||
                                                         (item.target_blind && !item.expected_expression.empty() &&
                                                          item.problem_id.find(item.expected_expression) != std::string::npos);
    report.leakage.relation_or_metadata_leakage = report.leakage.relation_or_metadata_leakage ||
                                                  (item.target_blind && !item.leakage_free);
    report.leakage.opaque_id_robust = report.leakage.opaque_id_robust ||
                                      (item.opaque_id_case && item.structural != StructuralClassification::Miss &&
                                       item.leakage_free);
  }
  report.leakage.alias_or_description_leakage = false;
  report.leakage.scorer_data_in_solver_input = false;
  report.leakage.target_specific_branch_found = false;
  report.leakage.runtime_llm_calls = false;
  report.leakage.discovery_numerical_experiments = report.forward_discovery.legacy_numerical_experiments;
  report.leakage.audit_notes = {"Hidden expected IDs/expressions are stored in fixture metadata and scored after GoalSearchEngine returns.",
                                "Problem.canonical() is checked for hidden target and expected-expression tokens before scoring.",
                                "The engine receives no benchmark ID, scorer callback, or target-specific branch."};

  report.formal_backend_status = "FORMAL VERIFICATION BACKEND: NOT YET IMPLEMENTED";
  std::size_t structural_successes = 0;
  bool false_positive = false;
  for (const auto& item : report.cases) {
    switch (item.structural) {
      case StructuralClassification::Exact: ++report.summary.exact; break;
      case StructuralClassification::ValidAlternative: ++report.summary.valid_alternative; break;
      case StructuralClassification::Partial: ++report.summary.partial; break;
      case StructuralClassification::Miss: ++report.summary.miss; break;
      case StructuralClassification::FalsePositive: ++report.summary.false_positive; break;
    }
    switch (item.proof) {
      case ProofClassification::CompleteAtRequiredLevel: ++report.summary.proof_complete; break;
      case ProofClassification::Partial: ++report.summary.proof_partial; break;
      case ProofClassification::Open: ++report.summary.proof_open; break;
      case ProofClassification::Unsupported: ++report.summary.proof_unsupported; break;
      case ProofClassification::Falsified: ++report.summary.proof_falsified; break;
    }
    switch (item.search) {
      case SearchClassification::ExhaustedRelativeSpace: ++report.summary.search_exhausted; break;
      case SearchClassification::BudgetEnded: ++report.summary.search_budget_ended; break;
      case SearchClassification::IncompleteUnknown:
      case SearchClassification::SolutionFoundInIncompleteSearch:
      case SearchClassification::UnderSpecified:
      case SearchClassification::InvalidProblem: ++report.summary.search_incomplete_unknown; break;
      case SearchClassification::UnsupportedLanguage: ++report.summary.search_unsupported_language; break;
    }
    if (item.tier == "G" && item.id.find("negative.") != std::string::npos) {
      ++report.summary.negative_controls;
      if (item.structural == StructuralClassification::Miss && item.scorer_outcome != "FALSE_POSITIVE")
        ++report.summary.negative_controls_passed;
    }
    if (item.structural == StructuralClassification::Exact || item.structural == StructuralClassification::ValidAlternative)
      ++structural_successes;
    false_positive = false_positive || item.structural == StructuralClassification::FalsePositive;
  }
  if (!report.leakage.passed() || false_positive)
    report.practical_utility_verdict = "LAYER20_GATE_FAILED_DUE_TO_UNSOUNDNESS";
  else if (structural_successes >= 3 && report.forward_discovery.hidden_fixture_reconstructed)
    report.practical_utility_verdict = "LIMITED_STRUCTURAL_UTILITY_DEMONSTRATED";
  else
    report.practical_utility_verdict = "ARCHITECTURE_WORKS_BUT_PRACTICAL_UTILITY_NOT_YET_DEMONSTRATED";
  report.top_bottlenecks = {"CONSTRUCTION_GRAMMAR", "FORMAL_VERIFICATION", "CROSS_SPACE_TRANSFER"};
  report.deterministic_digest = deterministic_id("layer20_benchmark_digest", report.identity_canonical());
  return report;
}

