// Layer 24 semantic search model, index, and canonicalization.

const char* to_string(const SearchMode value) {
  switch (value) {
    case SearchMode::ReferenceExhaustive: return "REFERENCE_EXHAUSTIVE";
    case SearchMode::OptimizedLazy: return "OPTIMIZED_LAZY";
  }
  return "UNKNOWN_MODE";
}

const char* to_string(const Layer24Termination value) {
  switch (value) {
    case Layer24Termination::ExhaustedRelativeSpace: return "EXHAUSTED_RELATIVE_SPACE";
    case Layer24Termination::BudgetEnded: return "BUDGET_ENDED";
    case Layer24Termination::IncompleteUnknown: return "INCOMPLETE_UNKNOWN";
    case Layer24Termination::Failed: return "FAILED";
  }
  return "FAILED";
}

void Layer24Schema::refresh_id() { if (id.empty()) id = semantic::deterministic_id("layer24-schema", canonical()); }
std::string Layer24Schema::canonical() const {
  return list("layer24-schema", {id, name, family_name(family), std::to_string(arity), list("forms", output_forms, true),
                                  list("guaranteed", guaranteed_properties, true), list("required", required_properties, true),
                                  list("side", side_conditions, true), std::to_string(construction_cost), std::to_string(depth_cost),
                                  usable_in_reference ? "reference" : "no-reference", usable_in_optimized ? "optimized" : "no-optimized"});
}

std::string Layer24ResourceLimits::canonical() const {
  return list("layer24-limits", {std::to_string(raw_schema_attempts), std::to_string(materialized_expressions),
                                  std::to_string(canonical_states), std::to_string(frontier_size), std::to_string(depth),
                                  std::to_string(cost), std::to_string(meeting_attempts), std::to_string(unknown_states),
                                  std::to_string(time_ms)});
}

std::string TheoryIndex::canonical() const {
  std::vector<std::string> domains, codomains, pairs, properties, spaces, relations, indexed;
  for (const auto& [key, values] : operators_by_domain) domains.push_back(key + list("ids", values, true));
  for (const auto& [key, values] : operators_by_codomain) codomains.push_back(key + list("ids", values, true));
  for (const auto& [key, values] : operators_by_pair) pairs.push_back(key + list("ids", values, true));
  for (const auto& [key, values] : operators_by_property) properties.push_back(key + list("ids", values, true));
  for (const auto& [key, values] : spaces_by_property) spaces.push_back(key + list("ids", values, true));
  for (const auto& [key, values] : relations_by_key) relations.push_back(key + list("ids", values, true));
  for (const auto& [key, values] : indexed_members_by_family) indexed.push_back(key + list("ids", values, true));
  return list("layer24-index", {theory_digest, list("domain", domains, true), list("codomain", codomains, true),
                                 list("pair", pairs, true), list("operator-properties", properties, true), list("space-properties", spaces, true),
                                 list("relations", relations, true), list("indexed", indexed, true), std::to_string(operator_count),
                                 std::to_string(structured_fact_count)});
}
std::string TheoryIndex::digest() const { return semantic::deterministic_id("layer24-index", canonical()); }

TheoryIndex build_index(const rich::RichTheory& theory) {
  TheoryIndex index;
  index.theory_digest = semantic::deterministic_id("layer24-theory", theory.canonical());
  index.operator_count = theory.semantic_theory.operators.size();
  for (const auto& [id, operation] : theory.semantic_theory.operators) {
    const auto domain = operation.domain.canonical();
    const auto codomain = operation.codomain.canonical();
    index.operators_by_domain[domain].push_back(id);
    index.operators_by_domain[decode_type_name(domain)].push_back(id);
    index.operators_by_codomain[codomain].push_back(id);
    index.operators_by_codomain[decode_type_name(codomain)].push_back(id);
    index.operators_by_pair[pair_key(domain, codomain)].push_back(id);
    if (operation.indexed()) index.indexed_members_by_family[operation.index_parameters.front()].push_back(id);
  }
  for (const auto& fact : theory.operator_properties) {
    if (!is_trusted(fact.fact_kind)) continue;
    index.operators_by_property[rich::to_string(fact.property)].push_back(fact.operator_id);
    ++index.structured_fact_count;
  }
  for (const auto& [id, space] : theory.spaces) {
    for (const auto property : space.properties) {
      index.spaces_by_property[rich::to_string(property)].push_back(id);
      ++index.structured_fact_count;
    }
  }
  for (const auto& relation : theory.space_relations) {
    if (!is_trusted(relation.fact_kind)) continue;
    const auto key = std::to_string(static_cast<int>(relation.kind)) + "|" + relation.left + "|" + relation.right;
    index.relations_by_key[key].push_back(relation.id);
    ++index.structured_fact_count;
  }
  for (auto* values : {&index.operators_by_domain, &index.operators_by_codomain, &index.operators_by_pair,
                       &index.operators_by_property, &index.spaces_by_property, &index.relations_by_key,
                       &index.indexed_members_by_family}) {
    for (auto& [_, ids] : *values) sort_unique_ids(ids);
  }
  return index;
}

std::string Layer24Problem::canonical() const {
  return list("layer24-problem", {theory.canonical(), goal.canonical(), list("schemas", canonical_values(schemas, [](const auto& value) { return value.canonical(); }), true),
                                   equivalence_theory_id, contract_id});
}

std::string Layer24Policy::canonical() const {
  return list("layer24-policy", {std::to_string(max_depth), std::to_string(max_cost), limits.canonical(), retain_unknown ? "retain-unknown" : "drop-unknown",
                                  defer_unknown ? "defer-unknown" : "explore-unknown", use_relevance_slice ? "slice" : "full-theory",
                                  use_output_demand ? "output-demand" : "no-output-demand", use_property_demand ? "property-demand" : "no-property-demand",
                                  use_indexed_meetings ? "indexed-meetings" : "naive-meetings", retain_provenance ? "provenance" : "no-provenance",
                                  std::to_string(deterministic_seed)});
}

std::string SearchPlan::canonical() const {
  return list("layer24-plan", {theory_id, theory_version, theory_digest, context_digest, regime_digest, target_type,
                                list("forms", required_forms, true), list("properties", required_properties, true),
                                list("relations", required_relations, true), list("operators", relevant_operators, true),
                                list("spaces", relevant_spaces, true), list("facts", relevant_facts, true),
                                list("schemas", canonical_values(schemas_considered, [](const auto& value) { return value.canonical(); }), true),
                                list("avoided", schemas_avoided, true), list("demands", backward_demands, true),
                                list("impossible", impossible_families, true), index.digest(), limits.canonical(), equivalence_theory_id});
}

std::string Layer24LedgerRecord::canonical() const { return list("layer24-ledger-entry", {candidate_id, reason, detail}); }
void Layer24Ledger::record(const std::string& reason, const std::string& candidate_id, const std::string& detail, bool retain) {
  ++counts[reason];
  if (retain) records.push_back({candidate_id, reason, detail});
}
std::size_t Layer24Ledger::count(const std::string& reason) const {
  const auto found = counts.find(reason);
  return found == counts.end() ? 0 : found->second;
}
std::string Layer24Ledger::canonical() const {
  std::vector<std::string> values;
  for (const auto& [key, value] : counts) values.push_back(key + "=" + std::to_string(value));
  for (const auto& record : records) values.push_back(record.canonical());
  return list("layer24-ledger", values, false);
}

void Layer24Candidate::refresh_id() { id = semantic::deterministic_id("layer24-candidate", canonical()); }
std::string Layer24Candidate::canonical() const {
  return list("layer24-candidate", {id, schema_id, family, expression_key(expression), rich_status(type.status), type.type.canonical(),
                                     rich_status(property_status), form_satisfied ? "form" : "no-form", retained ? "retained" : "dropped",
                                     unknown ? "unknown" : "known", std::to_string(depth), std::to_string(cost), std::to_string(provenance_paths),
                                     list("obligations", canonical_values(obligations, [](const auto& value) { return value.canonical(); }), true)});
}

bool Layer24Metrics::internally_consistent() const {
  return retained_exact + retained_unknown <= exact_valid_states + unknown_retained + property_pruned + type_invalid +
             materialized_expressions + canonical_duplicate_merges + resource_pruned + unknown_deferred + 1;
}
std::string Layer24Metrics::canonical() const {
  std::vector<std::string> values;
  const auto add = [&](const char* name, std::size_t value) { values.push_back(std::string(name) + "=" + std::to_string(value)); };
  add("schemas", schema_families_total); add("schema_considered", schema_families_considered); add("schema_output_skip", schema_skipped_by_output_demand);
  add("schema_property_skip", schema_skipped_by_property_demand); add("operands", operands_total); add("operand_type_skip", operands_avoided_by_type_index);
  add("operand_property_skip", operands_avoided_by_property_index); add("raw", raw_schema_attempts); add("baseline", baseline_attempted);
  add("optimized", optimized_attempted); add("materialized", materialized_expressions); add("memo_hits", expression_memo_hits);
  add("type_invalid", type_invalid); add("regime_invalid", regime_invalid); add("property_pruned", property_pruned); add("index_pruned", index_pruned);
  add("substitution_conflicts", substitution_conflicts); add("canonical_duplicates", canonical_duplicate_merges); add("equivalent_merges", certified_equivalence_merges);
  add("dominated", dominated_states); add("exact", exact_valid_states); add("unknown", unknown_states); add("unknown_retained", unknown_retained);
  add("unknown_deferred", unknown_deferred); add("resource_pruned", resource_pruned); add("retained_exact", retained_exact); add("retained_unknown", retained_unknown);
  add("peak", peak_frontier); add("naive_meetings", naive_potential_meetings); add("meetings", frontier_meeting_attempts); add("meeting_success", frontier_meeting_successes);
  add("proof", proof_obligations); add("open_proof", open_obligations); add("full_ops", full_theory_operators); add("slice_ops", slice_operators);
  add("full_facts", full_theory_facts); add("slice_facts", slice_facts); add("cache_type_hits", cache_type_hits); add("cache_type_misses", cache_type_misses);
  add("cache_property_hits", cache_property_hits); add("cache_property_misses", cache_property_misses);
  values.push_back(termination_status);
  values.push_back(termination_reason);
  values.push_back(relative_complete ? "complete" : "incomplete");
  values.push_back("runtime-excluded");
  return list("layer24-metrics", values, false);
}

std::vector<std::string> Layer24Result::canonical_solution_set() const {
  std::vector<std::string> result;
  for (const auto& candidate : candidates) if (candidate.retained && !candidate.unknown) result.push_back(candidate.id);
  sort_unique(result);
  return result;
}
std::vector<std::string> Layer24Result::canonical_unknown_set() const {
  std::vector<std::string> result;
  for (const auto& candidate : candidates) if (candidate.retained && candidate.unknown) result.push_back(candidate.id);
  sort_unique(result);
  return result;
}
std::string Layer24Result::canonical() const {
  return list("layer24-result", {problem.canonical(), policy.canonical(), plan.digest, to_string(mode), to_string(termination), metrics.canonical(),
                                  ledger.canonical(), list("candidates", canonical_values(candidates, [](const auto& value) { return value.canonical(); }), true),
                                  status_reason});
}

std::string Layer24CacheStats::canonical() const {
  return list("layer24-cache-stats", {std::to_string(type_hits), std::to_string(type_misses), std::to_string(property_hits), std::to_string(property_misses),
                                       std::to_string(applicability_hits), std::to_string(applicability_misses), std::to_string(invalidation_events)});
}
std::string ReferenceEquivalenceResult::canonical() const {
  return list("layer24-equivalence", {passed ? "pass" : "fail", list("ref", reference_exact, true), list("opt", optimized_exact, true),
                                       list("ref_unknown", reference_unknown, true), list("opt_unknown", optimized_unknown, true), reason});
}

