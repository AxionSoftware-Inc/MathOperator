const char* to_string(StructuralClassification value) {
  switch (value) {
    case StructuralClassification::Exact: return "EXACT";
    case StructuralClassification::ValidAlternative: return "VALID_ALTERNATIVE";
    case StructuralClassification::Partial: return "PARTIAL";
    case StructuralClassification::Miss: return "MISS";
    case StructuralClassification::FalsePositive: return "FALSE_POSITIVE";
  }
  return "MISS";
}

const char* to_string(ProofClassification value) {
  switch (value) {
    case ProofClassification::CompleteAtRequiredLevel: return "COMPLETE_AT_REQUIRED_LEVEL";
    case ProofClassification::Partial: return "PARTIAL";
    case ProofClassification::Open: return "OPEN";
    case ProofClassification::Falsified: return "FALSIFIED";
    case ProofClassification::Unsupported: return "UNSUPPORTED";
  }
  return "UNSUPPORTED";
}

const char* to_string(SearchClassification value) {
  switch (value) {
    case SearchClassification::ExhaustedRelativeSpace: return "EXHAUSTED_RELATIVE_SPACE";
    case SearchClassification::SolutionFoundInIncompleteSearch: return "SOLUTION_FOUND_IN_INCOMPLETE_SEARCH";
    case SearchClassification::BudgetEnded: return "BUDGET_ENDED";
    case SearchClassification::IncompleteUnknown: return "INCOMPLETE_UNKNOWN";
    case SearchClassification::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case SearchClassification::UnderSpecified: return "UNDER_SPECIFIED";
    case SearchClassification::InvalidProblem: return "INVALID_PROBLEM";
  }
  return "INCOMPLETE_UNKNOWN";
}

std::string UtilitySearchAccounting::identity_canonical() const {
  return list("utility_accounting", {std::to_string(forward_constructions_considered),
                                     std::to_string(forward_states), std::to_string(backward_states),
                                     std::to_string(quotient_reductions), std::to_string(quotient_lossless_reductions),
                                     std::to_string(meetings_attempted), std::to_string(solution_candidates),
                                     std::to_string(budget_pruned), std::to_string(unresolved),
                                     std::to_string(type_invalid), std::to_string(type_unknown),
                                     std::to_string(retained_frontier), termination_status,
                                     relative_complete ? "complete" : "incomplete"});
}

std::string UtilityBundleAudit::identity_canonical() const {
  return list("bundle_audit", {candidate_expression, candidate_type, candidate_domain, candidate_codomain,
                                context, list("assumptions", assumptions, true), validity_regime,
                                list("forward", forward_lineage, false), list("backward", backward_lineage, false),
                                list("quotient", quotient_provenance, true), proof_plan_id,
                                std::to_string(total_obligations), std::to_string(exact_discharged),
                                std::to_string(structural_discharged), std::to_string(numerically_supported),
                                std::to_string(unsupported), std::to_string(open), std::to_string(falsified),
                                formal_verification_available ? "formal" : "no-formal",
                                final_evidence_status, verification::to_string(novelty), theory_version});
}

std::string UtilityCaseResult::identity_canonical() const {
  std::vector<std::string> bundles;
  for (const auto& bundle : result_bundles) bundles.push_back(bundle.id + "|" + bundle.proof_plan.id);
  std::vector<std::string> audits;
  for (const auto& audit : bundle_audits) audits.push_back(audit.identity_canonical());
  return list("utility_case", {id, tier, category, hidden_target, expected_expression,
                                list("removed", removed_items, true), list("visible", visible_prerequisites, true),
                                problem_id, target_id, search_status_reason, to_string(structural), to_string(proof), to_string(search),
                                scorer_outcome, executed ? "executed" : "not-run", target_blind ? "blind" : "goal-directed",
                                leakage_free ? "leakage-free" : "leakage", opaque_id_case ? "opaque" : "named",
                                list("candidates", candidate_expressions, true), list("bundles", bundles, true),
                                list("audits", audits, true), accounting.identity_canonical()});
}

std::string ForwardDiscoveryResult::identity_canonical() const {
  return list("forward_discovery", {std::to_string(legacy_raw_or_generated), std::to_string(legacy_pruned),
                                    std::to_string(legacy_serious_candidates), std::to_string(legacy_numerical_experiments),
                                    std::to_string(hidden_fixture_raw), std::to_string(hidden_fixture_lossless_reductions),
                                    std::to_string(hidden_fixture_unresolved), std::to_string(hidden_fixture_retained_classes),
                                    hidden_fixture_candidate, hidden_fixture_status,
                                    hidden_fixture_reconstructed ? "reconstructed" : "not-reconstructed",
                                    relative_complete ? "complete" : "incomplete"});
}

std::string UtilityOutcomeSummary::identity_canonical() const {
  return list("utility_summary", {std::to_string(exact), std::to_string(valid_alternative), std::to_string(partial),
                                  std::to_string(miss), std::to_string(false_positive), std::to_string(proof_complete),
                                  std::to_string(proof_partial), std::to_string(proof_open),
                                  std::to_string(proof_unsupported), std::to_string(proof_falsified),
                                  std::to_string(search_exhausted), std::to_string(search_budget_ended),
                                  std::to_string(search_incomplete_unknown), std::to_string(search_unsupported_language),
                                  std::to_string(negative_controls), std::to_string(negative_controls_passed)});
}

std::string AtlasDependenceScorecard::identity_canonical() const {
  return list("atlas_dependence", {known_operator_selection, held_out_fact_derivation,
                                   held_out_operator_reconstruction, never_named_expression_synthesis,
                                   cross_space_transfer, unsupported_missing_primitive});
}

std::string ConstructionGrammarCoverage::identity_canonical() const {
  return list("grammar", {list("supported", supported, true), list("missing", not_generated_or_missing, true),
                           unrestricted_linear_combinations ? "unrestricted-linear-combinations" : "linear-combinations-disabled"});
}

bool LeakageAudit::passed() const {
  return !benchmark_id_in_solver_input && !hidden_operator_id_or_name_in_solver_input &&
         !alias_or_description_leakage && !expected_expression_in_solver_input &&
         !relation_or_metadata_leakage && !scorer_data_in_solver_input &&
         !target_specific_branch_found && opaque_id_robust && !runtime_llm_calls &&
         discovery_numerical_experiments == 0;
}

std::string LeakageAudit::identity_canonical() const {
  return list("leakage", {benchmark_id_in_solver_input ? "benchmark-leak" : "no-benchmark-leak",
                           hidden_operator_id_or_name_in_solver_input ? "target-leak" : "no-target-leak",
                           alias_or_description_leakage ? "alias-leak" : "no-alias-leak",
                           expected_expression_in_solver_input ? "expression-leak" : "no-expression-leak",
                           relation_or_metadata_leakage ? "metadata-leak" : "no-metadata-leak",
                           scorer_data_in_solver_input ? "scorer-leak" : "no-scorer-leak",
                           target_specific_branch_found ? "branch-leak" : "no-target-branch",
                           opaque_id_robust ? "opaque-pass" : "opaque-fail",
                           runtime_llm_calls ? "llm-used" : "llm-zero",
                           std::to_string(discovery_numerical_experiments)});
}

std::string Layer20BenchmarkReport::identity_canonical() const {
  std::vector<std::string> cases_identity;
  for (const auto& item : cases) cases_identity.push_back(item.identity_canonical());
  return list("layer20_identity", {list("cases", cases_identity, true), summary.identity_canonical(),
                                    forward_discovery.identity_canonical(),
                                    atlas_dependence.identity_canonical(), grammar.identity_canonical(),
                                    leakage.identity_canonical(), formal_backend_status,
                                    practical_utility_verdict, list("bottlenecks", top_bottlenecks, true)});
}

Layer20BenchmarkReport run_layer20_benchmarks(const atlas::Atlas& atlas) {
  auto report = run_suite_once(atlas);
  const auto reference = report.deterministic_digest;
  report.determinism.reference_digest = reference;
  report.determinism.compared_digests.push_back(reference);
  report.determinism.passed = true;
  for (std::size_t repetition = 1; repetition < report.determinism.repetitions; ++repetition) {
    const auto replay = run_suite_once(atlas);
    report.determinism.compared_digests.push_back(replay.deterministic_digest);
    report.determinism.passed = report.determinism.passed && replay.deterministic_digest == reference;
  }
  report.determinism.notes = "Runtime durations are excluded from identity_canonical and deterministic_digest.";
  return report;
}

