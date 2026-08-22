// Layer 21 data model and canonicalization.

const char* to_string(ConstructorFamily value) {
  switch (value) {
    case ConstructorFamily::Composition: return "COMPOSITION";
    case ConstructorFamily::Adjoint: return "ADJOINT";
    case ConstructorFamily::InverseCandidate: return "INVERSE_CANDIDATE";
    case ConstructorFamily::Commutator: return "COMMUTATOR";
    case ConstructorFamily::Conjugation: return "CONJUGATION";
    case ConstructorFamily::IndexedInstantiation: return "INDEXED_INSTANTIATION";
    case ConstructorFamily::AntiCommutator: return "ANTI_COMMUTATOR";
    case ConstructorFamily::RestrictionExtension: return "RESTRICTION_EXTENSION";
  }
  return "UNKNOWN";
}

const char* to_string(GrammarMode value) {
  return value == GrammarMode::OpenDiscovery ? "OPEN_DISCOVERY_GRAMMAR" : "GOAL_DIRECTED_SYNTHESIS_GRAMMAR";
}

const char* to_string(PreconditionStatus value) {
  switch (value) {
    case PreconditionStatus::Valid: return "VALID";
    case PreconditionStatus::Invalid: return "INVALID";
    case PreconditionStatus::Unknown: return "UNKNOWN";
  }
  return "UNKNOWN";
}

const char* to_string(CandidateOrigin value) {
  switch (value) {
    case CandidateOrigin::AtlasPrimitive: return "ATLAS_PRIMITIVE";
    case CandidateOrigin::GeneratedExpression: return "GENERATED_EXPRESSION";
    case CandidateOrigin::KnownEquivalentToAtlas: return "KNOWN_EQUIVALENT_TO_ATLAS";
    case CandidateOrigin::UnresolvedEquivalence: return "UNRESOLVED_EQUIVALENCE";
  }
  return "UNRESOLVED_EQUIVALENCE";
}

void ConstructorSchema::refresh_id() {
  if (id.empty()) id = semantic::deterministic_id("constructor_schema", canonical());
}

std::string ConstructorSchema::canonical() const {
  return list("constructor_schema", {id, to_string(family), name, std::to_string(arity),
                                      list("inputs", input_expression_requirements), output_type_derivation,
                                      list("context", canonical_values(context_requirements, [](const auto& item) { return item.canonical(); })),
                                      list("regime", canonical_values(regime_requirements, [](const auto& item) { return item.canonical(); })),
                                      list("parameters", parameter_constraints), list("side", generated_side_conditions),
                                      std::to_string(construction_cost), std::to_string(depth_cost), provenance.canonical(),
                                      usable_in_open_discovery ? "open" : "goal-only",
                                      usable_in_goal_directed_synthesis ? "goal" : "disabled",
                                      allow_unknown_prerequisites ? "allow-unknown" : "conservative"});
}

void ConstructorApplication::refresh_id() {
  id = semantic::deterministic_id("constructor_application", canonical());
}

std::string ConstructorApplication::canonical() const {
  return list("constructor_application", {id, schema_id, to_string(family), expression ? expression->canonical() : "null",
                                           type.type.canonical(), to_string(type.status), to_string(precondition), precondition_reason,
                                           list("required", canonical_values(required_constraints, [](const auto& item) { return item.canonical(); })),
                                           list("obligations", canonical_values(obligations, [](const auto& item) { return item.canonical(); })),
                                           list("children", child_expression_ids), list("indices", canonical_values(indices, [](const auto& item) { return item.canonical(); }, false)),
                                           list("parameters", parameters), context.canonical(), regime.canonical(), provenance.canonical(),
                                           to_string(origin), std::to_string(depth), std::to_string(cost), inverse_kind});
}

const char* to_string(ConstructorLedgerReason value) {
  switch (value) {
    case ConstructorLedgerReason::ConstructorTypeInvalid: return "CONSTRUCTOR_TYPE_INVALID";
    case ConstructorLedgerReason::ConstructorRegimeInvalid: return "CONSTRUCTOR_REGIME_INVALID";
    case ConstructorLedgerReason::ConstructorPreconditionUnknown: return "CONSTRUCTOR_PRECONDITION_UNKNOWN";
    case ConstructorLedgerReason::ConstructorDuplicate: return "CONSTRUCTOR_DUPLICATE";
    case ConstructorLedgerReason::ConstructorProvenEquivalent: return "CONSTRUCTOR_PROVEN_EQUIVALENT";
    case ConstructorLedgerReason::ConstructorUnsupported: return "CONSTRUCTOR_UNSUPPORTED";
    case ConstructorLedgerReason::ConstructorDepthLimit: return "CONSTRUCTOR_DEPTH_LIMIT";
    case ConstructorLedgerReason::ConstructorDemandPruned: return "CONSTRUCTOR_DEMAND_PRUNED";
    case ConstructorLedgerReason::ConstructorBudget: return "CONSTRUCTOR_BUDGET";
    case ConstructorLedgerReason::ConstructorRetained: return "CONSTRUCTOR_RETAINED";
  }
  return "CONSTRUCTOR_UNSUPPORTED";
}

std::string ConstructorLedgerRecord::canonical() const {
  return list("constructor_ledger_record", {candidate_id, schema_id, to_string(reason), to_string(precondition), detail});
}

void ConstructorLedger::record(const ConstructorLedgerRecord& entry, bool retain_record) {
  ++counts[entry.reason];
  if (retain_record) records.push_back(entry);
  record_digest = semantic::deterministic_id("constructor_ledger_digest", canonical());
}

std::size_t ConstructorLedger::count(ConstructorLedgerReason reason) const {
  const auto found = counts.find(reason);
  return found == counts.end() ? 0 : found->second;
}

std::string ConstructorLedger::canonical() const {
  std::vector<std::string> count_values;
  for (const auto& [reason, count_value] : counts)
    count_values.push_back(list("count", {to_string(reason), std::to_string(count_value)}));
  return list("constructor_ledger", {list("counts", count_values, true), list("records", canonical_values(records, [](const auto& item) { return item.canonical(); }, false))});
}

std::string ConstructorGrammarPolicy::canonical() const {
  return list("constructor_policy", {to_string(mode), std::to_string(max_depth), std::to_string(max_cost),
                                      std::to_string(candidate_budget), std::to_string(frontier_budget),
                                      allow_unknown_goal_candidates ? "allow-unknown" : "reject-unknown",
                                      retain_ledger_records ? "retain-ledger" : "count-only", std::to_string(deterministic_seed),
                                      list("schemas", enabled_schema_ids, true)});
}

bool ConstructorAccounting::internally_consistent() const {
  return raw_constructor_applications >= type_valid + type_invalid + type_unknown &&
         retained_classes <= raw_constructor_applications &&
         proof_obligations >= proof_open + proof_unsupported;
}

std::string ConstructorAccounting::canonical() const {
  return list("constructor_accounting", {std::to_string(raw_constructor_applications), std::to_string(type_valid),
                                          std::to_string(type_invalid), std::to_string(type_unknown),
                                          std::to_string(precondition_valid), std::to_string(precondition_invalid),
                                          std::to_string(precondition_unknown), std::to_string(quotient_merges),
                                          std::to_string(retained_classes), std::to_string(retained_candidates),
                                          std::to_string(peak_frontier), std::to_string(budget_pruned), std::to_string(unsupported),
                                          std::to_string(unresolved), std::to_string(proof_obligations), std::to_string(proof_open),
                                          std::to_string(proof_unsupported), relative_complete ? "complete" : "incomplete",
                                          termination_status, termination_reason, ledger.canonical()});
}

std::string DeepSearchMetrics::canonical() const {
  return list("deep_search_metrics", {enabled ? "enabled" : "disabled", std::to_string(demand_signatures),
                                      std::to_string(demand_expansions), std::to_string(indexed_states),
                                      std::to_string(generated_intermediate_states), std::to_string(constructor_attempts),
                                      std::to_string(intermediate_reuses), std::to_string(unknown_retained),
                                      std::to_string(unknown_deferred), std::to_string(generated_state_budget_pruned),
                                      std::to_string(frontier_budget_pruned), std::to_string(peak_frontier),
                                      std::to_string(maximum_depth_reached), std::to_string(primitives_total),
                                      std::to_string(primitives_type_slice), std::to_string(primitives_semantic_slice),
                                      std::to_string(primitives_relevant_slice), std::to_string(constructors_considered),
                                      std::to_string(constructors_attempted), termination_status, termination_reason});
}

std::string DeepSynthesisPolicy::canonical() const {
  return list("deep_synthesis_policy", {grammar.canonical(), std::to_string(max_generated_states),
                                         std::to_string(max_unknown_states), std::to_string(max_frontier)});
}

std::string GeneratedOperator::canonical() const {
  return list("generated_operator", {application.canonical(), construction.canonical(), quotient_class.canonical(),
                                      atlas_status, equivalence_status});
}

std::string SynthesisResult::canonical() const {
  std::vector<std::string> values = {problem.canonical(), policy.canonical(),
                                     list("schemas", canonical_values(schemas, [](const auto& item) { return item.canonical(); }, true)),
                                     list("candidates", canonical_values(candidates, [](const auto& item) { return item.canonical(); }, true)),
                                     quotient.canonical(), accounting.canonical(), target_type, status, status_reason};
  if (deep.enabled) values.push_back(deep.canonical());
  return list("synthesis_result", values);
}

std::string OpenDiscoveryFamilyMetrics::canonical() const {
  return list("open_family", {schema_id, to_string(family), enabled ? "enabled" : "disabled", std::to_string(raw_attempts),
                               std::to_string(valid), std::to_string(invalid), std::to_string(unknown), std::to_string(quotient_merges),
                               std::to_string(retained_classes), std::to_string(serious_candidates), std::to_string(budget_pruned)});
}

std::string OpenDiscoveryReport::canonical() const {
  return list("open_discovery", {list("families", canonical_values(families, [](const auto& item) { return item.canonical(); }, false)),
                                  std::to_string(raw_constructor_applications), std::to_string(valid), std::to_string(invalid),
                                  std::to_string(unknown), std::to_string(quotient_merges), std::to_string(retained_classes),
                                  std::to_string(serious_candidates), std::to_string(budget_pruned), std::to_string(numerical_experiments),
                                  unrestricted_linear_combinations ? "linear-combinations" : "explicit-constructors-only", grammar_policy});
}

std::string SynthesisScalingPoint::canonical() const {
  return list("scaling_point", {std::to_string(primitive_operators), std::to_string(composition_raw), std::to_string(composition_retained),
                                 std::to_string(layer21_raw), std::to_string(layer21_type_invalid), std::to_string(layer21_unknown),
                                 std::to_string(layer21_quotient_merges), std::to_string(layer21_retained), std::to_string(layer21_peak_frontier),
                                 "runtime-excluded-from-identity"});
}

std::string Layer21CaseResult::canonical() const {
  return list("layer21_case", {id, category, family, hidden_target, expected_expression, list("removed", removed_items, true),
                                list("visible", visible_prerequisites, true), list("candidates", candidate_expressions, true),
                                list("schemas", candidate_schema_ids, true), structural_classification, precondition_classification,
                                proof_classification, search_classification, scorer_outcome, novelty_status,
                                executed ? "executed" : "not-run", target_blind ? "blind" : "goal-directed",
                                leakage_free ? "leakage-free" : "leakage", opaque_id_case ? "opaque" : "named",
                                solver_problem_canonical, accounting.canonical(), notes});
}

std::string Layer21LeakageAudit::canonical() const {
  return list("layer21_leakage", {passed ? "pass" : "fail", benchmark_id_in_solver_input ? "benchmark-leak" : "no-benchmark-leak",
                                   hidden_target_in_solver_input ? "target-leak" : "no-target-leak",
                                   expected_expression_in_solver_input ? "expression-leak" : "no-expression-leak",
                                   scorer_data_in_solver_input ? "scorer-leak" : "no-scorer-leak",
                                   target_specific_branch_found ? "branch-leak" : "no-branch-leak",
                                   alias_description_metadata_leakage ? "metadata-leak" : "no-metadata-leak",
                                   opaque_id_robust ? "opaque-pass" : "opaque-fail", runtime_llm_calls ? "llm" : "llm-zero",
                                   std::to_string(discovery_numerical_experiments), list("notes", notes, true)});
}

std::string Layer21BenchmarkReport::canonical() const {
  return list("layer21_report", {list("cases", canonical_values(cases, [](const auto& item) { return item.canonical(); }, false), true),
                                  open_discovery.canonical(), list("scaling", canonical_values(scaling, [](const auto& item) { return item.canonical(); }, false), true),
                                  list("schemas", canonical_values(schemas, [](const auto& item) { return item.canonical(); }, true)), leakage.canonical(),
                                  formal_backend_status, verdict, list("bottlenecks", top_bottlenecks, true)});
}
