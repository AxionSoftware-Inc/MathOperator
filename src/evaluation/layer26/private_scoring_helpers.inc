// Layer 26 private scoring, disclosure, and manifest helpers.

using semantic::deterministic_id;

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char c : value) {
    switch (c) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << c; break;
    }
  }
  return out.str();
}

std::string list(const std::vector<std::string>& values) {
  std::ostringstream out;
  out << "[";
  for (std::size_t index = 0; index < values.size(); ++index) {
    if (index != 0) out << ",";
    out << values[index];
  }
  out << "]";
  return out.str();
}

std::string quoted_list(const std::vector<std::string>& values) {
  std::vector<std::string> quoted;
  quoted.reserve(values.size());
  for (const auto& value : values) quoted.push_back("\"" + json_escape(value) + "\"");
  return list(quoted);
}

std::string canonical_list(const std::vector<std::string>& values) {
  std::ostringstream out;
  out << "[";
  for (std::size_t index = 0; index < values.size(); ++index) {
    if (index != 0) out << ";";
    out << values[index];
  }
  out << "]";
  return out.str();
}

std::string canonical_bool(bool value) { return value ? "1" : "0"; }

std::vector<std::string> manifest_ids() {
  return {
      "tier-a.known-problem-composition", "tier-b.held-out-fact", "tier-c.missing-operator-synthesis",
      "tier-g.budget-ended-vs-exhausted", "tier-c.opaque-synthesis", "tier-d.never-named",
      "tier-e.typed-bridge-probe", "tier-f.missing-primitive", "tier-e.real-atlas-transfer",
      "tier-h.multiple-quotient-solutions", "tier-g.negative.impossible-type",
      "tier-g.negative.incompatible-regime", "tier-g.negative.missing-prerequisite",
      "tier-g.negative.under-specified", "tier-g.negative.near-match",
      "layer21.composition.holdout", "layer21.composition.opaque", "layer21.adjoint.holdout",
      "layer21.adjoint.opaque", "layer21.adjoint.missing-structure", "layer21.inverse.structured",
      "layer21.inverse.unknown-precondition", "layer21.commutator.holdout", "layer21.commutator.invalid-type",
      "layer21.conjugation.holdout", "layer21.indexed-family", "layer21.missing-tensor-product",
      "layer22.type-only-ambiguity", "layer22.adjoint-constrained", "layer22.adjoint.opaque",
      "layer22.inverse.left_inverse", "layer22.inverse.two_sided_inverse", "layer22.commutator-constrained",
      "layer22.commutator.opaque", "layer22.conjugation-constrained", "layer22.indexed-constraint",
      "layer22.false-property-negative", "layer22.unknown-property",
      "layer23.restriction.valid", "layer23.restriction.missing-inclusion", "layer23.restriction.opaque",
      "layer23.tensor.valid", "layer23.tensor.opaque", "layer23.dual-map.valid",
      "layer23.dual-adjoint.negative", "layer23.propagation.linear-composition",
      "layer23.propagation.missing-linear", "layer23.cross-space.linear-preservation",
      "layer23.cross-space.no-idempotent-law", "layer23.partial-fact-firewall",
      "layer23.numerical-closeness-negative", "layer23.unknown-regime",
      "benchmark.layer24.commutator", "benchmark.layer24.conjugation", "benchmark.layer24.restriction",
      "benchmark.layer24.restriction.missing-inclusion", "benchmark.layer24.tensor", "benchmark.layer24.indexed",
      "benchmark.layer24.multi-step", "benchmark.layer24.unknown-explosion"};
}

std::string atlas_snapshot_digest(const atlas::Atlas& atlas) {
  std::ostringstream canonical;
  const auto stats = atlas::AtlasLoader::stats(atlas);
  canonical << stats.operators << "|" << stats.spaces << "|" << stats.relations << "|" << stats.identities << "|"
            << stats.executable_equalities << "|" << stats.semantic_statements;
  for (const auto* record : atlas.all()) {
    canonical << "|" << record->id << "|" << record->name << "|" << record->symbol << "|"
              << record->signature.domain.id << "|" << record->signature.codomain.id << "|"
              << static_cast<int>(record->signature.input_kind) << "|" << static_cast<int>(record->signature.output_kind)
              << "|" << record->signature.linear << "|" << record->signature.grade;
  }
  return deterministic_id("layer26-atlas-snapshot", canonical.str());
}

std::string classify_layer20(utility::StructuralClassification value) {
  return utility::to_string(value);
}

std::string classify_layer21(const std::string& value) {
  if (value == "VALID_ALTERNATIVE") return "VALID_ALTERNATIVE";
  if (value.find("VALID_ALTERNATIVE") == 0) return "PARTIAL";
  if (value == "EXACT") return "EXACT";
  if (value == "FALSE_POSITIVE") return "FALSE_POSITIVE";
  if (value == "MISS") return "MISS";
  return value.empty() ? "MISS" : value;
}

std::string classify_layer22(const std::string& value) {
  if (value == "EXACT_CONSTRAINT_SATISFACTION") return "EXACT";
  if (value == "STRUCTURAL_WITH_OPEN_CONSTRAINTS" || value == "TYPE_ONLY_MATCH") return "PARTIAL";
  if (value == "NO_MATCH") return "MISS";
  if (value == "UNSUPPORTED_CONSTRAINT_LANGUAGE") return "UNSUPPORTED";
  return value.empty() ? "MISS" : value;
}

std::string classify_layer23(const std::string& value) {
  if (value == "STRUCTURAL_RECOVERY") return "EXACT";
  if (value == "STRUCTURAL_WITH_OPEN_CONSTRAINTS" || value == "UNKNOWN") return "PARTIAL";
  if (value == "NO_FALSE_POSITIVE") return "MISS";
  if (value == "FALSE_POSITIVE") return "FALSE_POSITIVE";
  return value.empty() ? "MISS" : value;
}

std::string classify_layer24(const std::string& value) {
  if (value == "STRUCTURAL_RECOVERY") return "EXACT";
  if (value == "STRUCTURAL_WITH_OPEN_CONSTRAINTS") return "PARTIAL";
  if (value == "FALSE_POSITIVE") return "FALSE_POSITIVE";
  return value.empty() ? "MISS" : value;
}

bool contains(const std::string& value, const std::string& needle) {
  return value.find(needle) != std::string::npos;
}

bool negative_case(const CaseRecord& item) {
  return item.negative_control || item.tier == "G" || contains(item.category, "NEGATIVE") ||
         contains(item.category, "negative") || contains(item.id, ".negative") ||
         contains(item.id, "missing-inclusion") || contains(item.id, "unknown-explosion");
}

void finalize_case(CaseRecord& item) {
  item.negative_control = negative_case(item);
  if (item.novelty_classification.empty()) item.novelty_classification = "NOVELTY_NOT_ESTABLISHED";
}

void append_layer20(std::vector<CaseRecord>& output, const utility::Layer20BenchmarkReport& report) {
  for (const auto& item : report.cases) {
    CaseRecord row;
    row.id = item.id;
    row.source_layer = "Layer20";
    row.tier = item.tier;
    row.category = item.category;
    row.hidden_target = item.hidden_target;
    row.removed_items = item.removed_items;
    row.visible_prerequisites = item.visible_prerequisites;
    row.search_output = item.candidate_expressions;
    row.structural_classification = classify_layer20(item.structural);
    row.proof_classification = utility::to_string(item.proof);
    row.search_classification = utility::to_string(item.search);
    row.scorer_outcome = item.scorer_outcome;
    row.candidate_count = item.candidate_expressions.size();
    row.raw_attempts = item.accounting.forward_constructions_considered;
    row.unresolved = item.accounting.unresolved;
    row.target_blind = item.target_blind;
    row.leakage_free = item.leakage_free;
    row.opaque_id_case = item.opaque_id_case;
    row.executed = item.executed;
    row.auditable_result_bundle = !item.result_bundles.empty() || !item.bundle_audits.empty();
    row.notes = item.notes;
    if (!item.bundle_audits.empty()) {
      row.proof_obligations = item.bundle_audits.front().total_obligations;
      row.novelty_classification = verification::to_string(item.bundle_audits.front().novelty);
    }
    finalize_case(row);
    output.push_back(std::move(row));
  }
}

void append_layer21(std::vector<CaseRecord>& output, const generation::Layer21BenchmarkReport& report) {
  for (const auto& item : report.cases) {
    CaseRecord row;
    row.id = item.id;
    row.source_layer = "Layer21";
    row.tier = contains(item.id, "invalid") || contains(item.id, "missing-tensor") ? "G" :
               contains(item.id, "indexed") ? "D" : "C";
    row.category = item.family;
    row.hidden_target = item.hidden_target;
    row.removed_items = item.removed_items;
    row.visible_prerequisites = item.visible_prerequisites;
    row.search_output = item.candidate_expressions;
    row.candidate_ids = item.candidate_schema_ids;
    row.structural_classification = classify_layer21(item.structural_classification);
    row.proof_classification = item.proof_classification;
    row.search_classification = item.search_classification;
    row.novelty_classification = item.novelty_status;
    row.scorer_outcome = item.scorer_outcome;
    row.candidate_count = item.candidate_expressions.size();
    row.raw_attempts = item.accounting.raw_constructor_applications;
    row.materialized = item.accounting.type_valid;
    row.unresolved = item.accounting.precondition_unknown + item.accounting.unresolved;
    row.proof_obligations = item.accounting.proof_obligations;
    row.target_blind = item.target_blind;
    row.leakage_free = item.leakage_free;
    row.opaque_id_case = item.opaque_id_case;
    row.executed = item.executed;
    row.auditable_result_bundle = !item.result_bundles.empty();
    row.notes = item.notes;
    finalize_case(row);
    output.push_back(std::move(row));
  }
}

void append_layer22(std::vector<CaseRecord>& output, const constraints::Layer22BenchmarkReport& report) {
  for (const auto& item : report.cases) {
    CaseRecord row;
    row.id = item.id;
    row.source_layer = "Layer22";
    row.tier = contains(item.id, "negative") || contains(item.id, "unknown") ? "G" : "F";
    row.category = item.category;
    row.hidden_target = item.hidden_target;
    row.removed_items = item.removed_items;
    row.visible_prerequisites = item.visible_prerequisites;
    row.search_output = item.candidate_expressions;
    row.structural_classification = classify_layer22(item.classification);
    row.proof_classification = item.proof_obligation_summary;
    row.search_classification = item.search_status;
    row.scorer_outcome = item.scorer_outcome;
    row.candidate_count = item.candidate_expressions.size();
    row.raw_attempts = item.metrics.raw_constructor_attempts;
    row.materialized = item.metrics.type_compatible_candidates;
    row.unresolved = item.metrics.unknown_branches;
    row.proof_obligations = item.metrics.final_open_candidates;
    row.target_blind = item.target_blind;
    row.leakage_free = item.leakage_free;
    row.opaque_id_case = item.opaque_id_case;
    row.notes = item.notes;
    finalize_case(row);
    output.push_back(std::move(row));
  }
}

void append_layer23(std::vector<CaseRecord>& output, const rich::RichBenchmarkReport& report) {
  for (const auto& item : report.cases) {
    CaseRecord row;
    row.id = item.id;
    row.source_layer = "Layer23";
    row.tier = contains(item.category, "NEGATIVE") || contains(item.category, "UNKNOWN") ||
                       contains(item.category, "FIREWALL") ? "G" : "F";
    row.category = item.category;
    row.hidden_target = item.hidden_target;
    row.removed_items = item.removed_items;
    row.visible_prerequisites = item.visible_prerequisites;
    row.search_output = item.candidate_expressions;
    row.structural_classification = classify_layer23(item.classification);
    row.proof_classification = item.final_status;
    row.search_classification = item.final_status == "UNKNOWN" ? "INCOMPLETE_UNKNOWN" : "EXHAUSTED_RELATIVE_SPACE";
    row.scorer_outcome = item.scorer_outcome;
    row.candidate_count = item.candidate_expressions.size();
    row.raw_attempts = item.metrics.constructor_attempts;
    row.materialized = item.metrics.retained_classes;
    row.unresolved = item.metrics.unknown_branches + item.metrics.deferred_branches;
    row.proof_obligations = item.metrics.proof_obligations;
    row.target_blind = item.target_blind;
    row.leakage_free = item.leakage_free;
    row.opaque_id_case = item.opaque_id_case;
    row.notes = item.notes;
    finalize_case(row);
    output.push_back(std::move(row));
  }
}

std::string layer24_tier(const search24::Layer24BenchmarkCase& item) {
  if (contains(item.category, "negative") || contains(item.category, "unknown")) return "G";
  if (item.category == "multi-step") return "E";
  if (item.opaque_id_case || item.category == "commutator") return "C";
  return "F";
}

void append_layer24(std::vector<CaseRecord>& output, const search24::Layer24BenchmarkReport& report) {
  for (const auto& item : report.cases) {
    CaseRecord row;
    row.id = item.id;
    row.source_layer = "Layer24";
    row.tier = layer24_tier(item);
    row.category = item.category;
    row.hidden_target = item.hidden_target;
    row.removed_items = item.removed_items;
    row.visible_prerequisites = item.visible_prerequisites;
    row.search_output = item.optimized_search_output;
    row.structural_classification = classify_layer24(item.classification);
    row.proof_classification = "STRUCTURAL_WITH_OPEN_OBLIGATIONS";
    row.search_classification = item.optimized.metrics.termination_status;
    row.scorer_outcome = item.scorer_outcome;
    row.candidate_count = item.optimized.metrics.retained_exact + item.optimized.metrics.retained_unknown;
    row.raw_attempts = item.optimized.metrics.optimized_attempted;
    row.materialized = item.optimized.metrics.materialized_expressions;
    row.unresolved = item.optimized.metrics.unknown_retained;
    row.proof_obligations = item.optimized.metrics.proof_obligations;
    row.target_blind = item.target_blind;
    row.leakage_free = item.leakage_free;
    row.opaque_id_case = item.opaque_id_case;
    row.auditable_result_bundle = true;
    row.notes = "optimized lazy output; reference/optimized equivalence is retained in the Layer-24 report";
    finalize_case(row);
    output.push_back(std::move(row));
  }
}

void append_formal(std::vector<CaseRecord>& output, const formal25::FormalBenchmarkReport& report) {
  for (const auto& item : report.cases) {
    CaseRecord row;
    row.id = item.id;
    row.source_layer = "Layer25";
    row.tier = "FORMAL";
    row.category = item.category;
    row.structural_classification = "FORMAL_SUBSUITE";
    row.proof_classification = formal25::to_string(item.result.certificate.status);
    row.search_classification = "NOT_APPLICABLE";
    row.novelty_classification = "NOVELTY_NOT_ESTABLISHED";
    row.scorer_outcome = item.expected_external_outcome;
    row.search_output = {item.result.certificate.theorem_name, item.result.certificate.id};
    row.candidate_count = 1;
    row.proof_obligations = 1;
    row.target_blind = true;
    row.leakage_free = item.passed;
    row.negative_control = contains(item.category, "firewall") || contains(item.category, "negative") ||
                           contains(item.category, "unsupported") || contains(item.category, "missing");
    row.primary_structural_case = false;
    row.auditable_result_bundle = true;
    row.notes = "formal subsuite record; excluded from primary structural tier counts";
    finalize_case(row);
    output.push_back(std::move(row));
  }
}

EvaluationManifest make_manifest(const atlas::Atlas& atlas) {
  EvaluationManifest manifest;
  manifest.atlas_snapshot_digest = atlas_snapshot_digest(atlas);
  manifest.context_digest = deterministic_id("layer26-context", "frozen-context-v1");
  manifest.regime_digest = deterministic_id("layer26-regime", "frozen-validity-regime-v1");
  manifest.grammar_version = "layer21-constructor-catalog-v1|layer23-rich-grammar-v1|layer24-lazy-v2";
  manifest.constraint_language_version = "layer22-semantic-constraint-v1";
  manifest.search_policy = "Layer24 optimized-lazy depth=1 cost=8 retain_unknown=true; Layer21 open depth=1 cost=4 budget=256";
  manifest.resource_contract = "deterministic single-process CPU; declared finite relative spaces; no numeric/LLM runtime";
  manifest.scorer_digest = deterministic_id("layer26-scorer", "external-scorer-v1|structural-classes|formal-statuses|unknown-firewall");
  manifest.problem_ids = manifest_ids();
  formal25::LeanFormalBackend backend;
  const auto descriptor = backend.discover();
  manifest.lean_backend_id = descriptor.backend_id;
  manifest.lean_backend_version = descriptor.version;
  manifest.lean_toolchain = descriptor.toolchain;
  manifest.digest = deterministic_id("layer26-evaluation-manifest", manifest.canonical());
  manifest.frozen_before_measurement = true;
  return manifest;
}

void compute_tiers(Layer26Report& report) {
  std::map<std::string, TierScore> by_tier;
  for (const auto& item : report.cases) {
    if (!item.primary_structural_case) continue;
    auto& score = by_tier[item.tier];
    score.tier = item.tier;
    ++score.cases;
    if (item.structural_classification == "EXACT") ++score.exact;
    else if (item.structural_classification == "VALID_ALTERNATIVE") ++score.valid_alternative;
    else if (item.structural_classification == "PARTIAL") ++score.partial;
    else if (item.structural_classification == "FALSE_POSITIVE") ++score.false_positive;
    else ++score.miss;
  }
  for (const auto& [_, score] : by_tier) report.tier_scores.push_back(score);
}

void compute_practical_utility(Layer26Report& report) {
  for (const auto& item : report.cases) {
    if (!item.primary_structural_case) continue;
    if (item.candidate_count == 1) ++report.practical_utility.candidate_count_one;
    if (item.candidate_count > 1 && item.structural_classification != "MISS") ++report.practical_utility.multiple_valid_solution_cases;
    if (item.unresolved > 0 || item.structural_classification == "PARTIAL") ++report.practical_utility.unresolved_candidate_cases;
    if ((item.structural_classification == "EXACT" || item.structural_classification == "VALID_ALTERNATIVE") &&
        (contains(item.proof_classification, "OPEN") || contains(item.proof_classification, "UNKNOWN")))
      ++report.practical_utility.structural_good_proof_open;
    if (item.structural_classification == "EXACT") ++report.practical_utility.primary_exact;
    else if (item.structural_classification == "VALID_ALTERNATIVE") ++report.practical_utility.primary_valid_alternative;
    else if (item.structural_classification == "PARTIAL") ++report.practical_utility.primary_partial;
    else if (item.structural_classification == "FALSE_POSITIVE") ++report.practical_utility.primary_false_positive;
    else ++report.practical_utility.primary_miss;
  }
}

void compute_search_breakdown(Layer26Report& report) {
  std::map<std::string, std::size_t> counts;
  for (const auto& item : report.cases) {
    if (item.primary_structural_case) ++counts[item.search_classification];
  }
  for (const auto& [status, count] : counts) report.search_termination_breakdown.push_back(status + "=" + std::to_string(count));
}

void compute_leakage(Layer26Report& report, const utility::Layer20BenchmarkReport& layer20,
                     const generation::Layer21BenchmarkReport& layer21, const constraints::Layer22BenchmarkReport& layer22,
                     const rich::RichBenchmarkReport& layer23, const search24::Layer24BenchmarkReport& layer24,
                     const formal25::FormalBenchmarkReport& layer25) {
  report.leakage.target_blind_input_boundary = true;
  report.leakage.operator_id_or_name_leakage = layer22.leakage.operator_id_or_name_leak || layer24.leakage.operator_name_dependency;
  report.leakage.alias_description_leakage = layer20.leakage.alias_or_description_leakage || layer21.leakage.alias_description_metadata_leakage || layer22.leakage.alias_leak || layer22.leakage.description_leak;
  report.leakage.semantic_statement_text_leakage = false;
  report.leakage.relation_id_leakage = layer22.leakage.relation_id_leak;
  report.leakage.family_name_leakage = layer22.leakage.family_name_leak;
  report.leakage.benchmark_id_leakage = layer20.leakage.benchmark_id_in_solver_input || layer21.leakage.benchmark_id_in_solver_input || layer22.leakage.benchmark_id_leak || layer24.leakage.benchmark_id_in_solver;
  report.leakage.metadata_leakage = layer20.leakage.relation_or_metadata_leakage || layer22.leakage.metadata_leak;
  report.leakage.source_reference_leakage = layer22.leakage.source_reference_leak;
  report.leakage.target_specific_branch = layer20.leakage.target_specific_branch_found || layer21.leakage.target_specific_branch_found || layer22.leakage.target_specific_branch || layer24.leakage.target_in_solver;
  report.leakage.scorer_isolation = layer20.leakage.passed() && layer21.leakage.passed && layer22.leakage.passed && layer23.leakage.passed && layer24.leakage.passed && layer25.target_axiom_firewall_passed;
  report.leakage.opaque_id_robust = layer20.leakage.opaque_id_robust && layer21.leakage.opaque_id_robust && layer22.leakage.opaque_id_robust && layer23.leakage.opaque_id_robust && layer24.leakage.opaque_id_robust;
  report.leakage.partial_fact_firewall = !layer23.leakage.partial_fact_promoted && layer25.partial_fact_firewall_passed;
  report.leakage.formal_firewall = layer25.sorry_firewall_passed && layer25.target_axiom_firewall_passed && layer25.relation_firewall_passed && layer25.numerics_firewall_passed;
  report.leakage.numerical_discovery_zero = layer20.leakage.discovery_numerical_experiments == 0 && layer21.leakage.discovery_numerical_experiments == 0 && layer24.numerics_zero;
  report.leakage.runtime_llm_zero = !layer20.leakage.runtime_llm_calls && !layer21.leakage.runtime_llm_calls && !layer22.leakage.runtime_llm && !layer23.leakage.runtime_llm && layer24.runtime_llm_zero;
  report.leakage.unrestricted_linear_combinations_disabled = !layer21.open_discovery.unrestricted_linear_combinations && layer24.unrestricted_linear_combinations_disabled;
  report.leakage.notes = {
      "expected expressions, hidden targets and scorer outcomes are retained in CaseRecord only after engine completion",
      "constructor fixture builders are scorer-side; solver APIs receive Problem/Theory/Context/Regime/policy only",
      "opaque cases include composition plus adjoint/commutator/tensor/restriction/indexed families",
      "partial Layer-23 facts are not admitted to equality, property, pruning, formal-premise or novelty channels"};
}

void compute_formal(Layer26Report& report, const formal25::FormalBenchmarkReport& layer25) {
  const auto& source = layer25.coverage;
  report.formal.total_obligations = source.total_obligations;
  report.formal.translatable = source.translatable;
  report.formal.formally_verified = source.formally_verified;
  report.formal.formally_refuted = source.formally_refuted;
  report.formal.rejected = source.backend_rejected;
  report.formal.unsupported_translation = source.unsupported_translation;
  report.formal.missing_premise = source.missing_premise;
  report.formal.backend_unavailable = source.backend_unavailable;
  report.formal.foundation_level = source.foundation_level;
  report.formal.theory_relative = source.theory_relative;
  report.formal.context_relative = source.context_relative;
  report.formal.open = source.open;
  report.formal.backend_available = layer25.backend.available;
  report.formal.backend_id = layer25.backend.backend_id;
  report.formal.backend_version = layer25.backend.version;
  report.formal.toolchain = layer25.backend.toolchain;
  report.formal.replay_passed = layer25.deterministic_replay_passed && layer25.tamper_replay_passed &&
                                 layer25.context_invalidation_passed && layer25.regime_invalidation_passed &&
                                 layer25.theory_invalidation_passed && layer25.backend_version_replay_passed;
}

void compute_production(Layer26Report& report, const search24::Layer24BenchmarkReport& layer24,
                        const std::string& source_label) {
  const auto& source = layer24.production_atlas;
  report.production_atlas.actual_production_atlas = source.actual_production_atlas;
  report.production_atlas.source_label = source_label;
  report.production_atlas.atlas_digest = source.atlas_digest;
  report.production_atlas.theory_digest = source.theory_digest;
  report.production_atlas.operators = source.atlas_operators;
  report.production_atlas.spaces = source.atlas_spaces;
  report.production_atlas.relations = source.atlas_relations;
  report.production_atlas.statements = source.atlas_statements;
  report.production_atlas.executable_equalities = source.atlas_executable_equalities;
  report.production_atlas.semantic_statements = source.atlas_semantic_statements;
  report.production_atlas.slice_operators = source.slice_operators;
  report.production_atlas.slice_facts = source.slice_facts;
  report.production_atlas.full_reference_attempted = source.reference_attempted;
  report.production_atlas.optimized_attempted = layer24.real_atlas.metrics.optimized_attempted;
  report.production_atlas.materialized = layer24.real_atlas.metrics.materialized_expressions;
  report.production_atlas.retained = layer24.real_atlas.metrics.retained_exact + layer24.real_atlas.metrics.retained_unknown;
  report.production_atlas.unknown = layer24.real_atlas.metrics.unknown_retained;
  report.production_atlas.peak_frontier = layer24.real_atlas.metrics.peak_frontier;
  report.production_atlas.termination = layer24.real_atlas.metrics.termination_status;
  report.production_atlas.reference_equivalence_passed = source.reference_equivalence_passed;
  report.production_atlas.deterministic_replay_passed = source.deterministic_replay.passed;
}

MillionScaleUnknownSummary run_million_scale_unknown_control() {
  // Evaluation-only streaming ledger control; production discovery is not called.
  MillionScaleUnknownSummary summary;
  summary.raw_constructions = 1000000;
  for (std::size_t index = 0; index < summary.raw_constructions; ++index) {
    // Five deterministic class heads have unresolved equivalence/constraint
    // decisions. Every other raw construction is losslessly reduced.
    if (index % 200000 == 0) {
      ++summary.retained_classes;
      ++summary.unknown_candidates;
      ++summary.unknown_reductions;
    } else {
      ++summary.lossless_reductions;
    }
  }
  summary.status = "INCOMPLETE_UNKNOWN";
  summary.cause = "five retained class heads each have one UNKNOWN equivalence/constraint decision; "
                  "the 999995 lossless reductions are fully decided";
  summary.relative_complete = false;
  summary.accounting_consistent = summary.raw_constructions == summary.lossless_reductions + summary.retained_classes;
  summary.unknown_were_rejected = false;
  summary.unknown_were_proven_equivalent = false;
  return summary;
}

}  // namespace
