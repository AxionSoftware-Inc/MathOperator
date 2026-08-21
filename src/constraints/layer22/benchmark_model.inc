// Layer 22 benchmark result canonicalization.

std::string Layer22CaseResult::canonical() const {
  return list("layer22_case", {id, category, hidden_target, list("removed", removed_items, true),
                                list("visible", visible_prerequisites, true), list("candidates", candidate_expressions, true),
                                classification, scorer_outcome, proof_obligation_summary, search_status,
                                target_blind ? "blind" : "not-blind", leakage_free ? "leakage-free" : "leakage",
                                opaque_id_case ? "opaque" : "named", metrics.canonical(), problem_canonical, notes});
}

std::string Layer22LeakageAudit::canonical() const {
  return list("layer22_leakage", {passed ? "pass" : "fail",
                                   operator_id_or_name_leak ? "operator-leak" : "no-operator-leak",
                                   alias_leak ? "alias-leak" : "no-alias-leak",
                                   description_leak ? "description-leak" : "no-description-leak",
                                   relation_id_leak ? "relation-leak" : "no-relation-leak",
                                   family_name_leak ? "family-leak" : "no-family-leak",
                                   benchmark_id_leak ? "benchmark-leak" : "no-benchmark-leak",
                                   metadata_leak ? "metadata-leak" : "no-metadata-leak",
                                   source_reference_leak ? "source-leak" : "no-source-leak",
                                   target_specific_branch ? "branch-leak" : "no-branch-leak",
                                   scorer_in_search ? "scorer-leak" : "no-scorer-leak",
                                   numerical_guidance ? "numeric-guidance" : "no-numeric-guidance",
                                   runtime_llm ? "llm" : "llm-zero", opaque_id_robust ? "opaque-pass" : "opaque-fail",
                                   list("notes", notes, true)});
}

std::string Layer22ScalingPoint::canonical() const {
  return list("layer22_scaling", {std::to_string(primitive_operators), std::to_string(layer21_compatible),
                                   std::to_string(layer22_raw_attempts), std::to_string(layer22_branches_avoided),
                                   std::to_string(layer22_hard_prunes), std::to_string(layer22_unknown),
                                   std::to_string(layer22_retained), std::to_string(layer22_peak_frontier),
                                   "runtime-excluded"});
}

std::string Layer22BenchmarkReport::canonical() const {
  return list("layer22_report", {list("cases", canonical_values(cases, [](const auto& item) { return item.canonical(); }, false), true),
                                  list("scaling", canonical_values(scaling, [](const auto& item) { return item.canonical(); }, false), true),
                                  leakage.canonical(), std::to_string(real_atlas_fully_structured_facts), real_atlas_status,
                                  real_atlas_notes, verdict, list("bottlenecks", top_bottlenecks, true)});
}

