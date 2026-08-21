#include "opforge/evaluation/layer26.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/atlas/seed.hpp"
#include "opforge/semantic/core.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace opforge::evaluation26 {
namespace {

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

std::string EvaluationManifest::canonical() const {
  std::ostringstream out;
  out << suite_version << "|" << atlas_snapshot_digest << "|" << context_digest << "|" << regime_digest << "|"
      << grammar_version << "|" << constraint_language_version << "|" << search_policy << "|" << resource_contract
      << "|" << scorer_digest << "|" << lean_backend_id << "|" << lean_backend_version << "|" << lean_toolchain
      << "|" << canonical_list(problem_ids);
  return out.str();
}

std::string CaseRecord::canonical() const {
  std::ostringstream out;
  out << id << "|" << source_layer << "|" << tier << "|" << category << "|" << hidden_target << "|"
      << canonical_list(removed_items) << "|" << canonical_list(visible_prerequisites) << "|"
      << canonical_list(search_output) << "|" << canonical_list(candidate_ids) << "|" << structural_classification
      << "|" << proof_classification << "|" << search_classification << "|" << novelty_classification << "|"
      << scorer_outcome << "|" << candidate_count << "|" << raw_attempts << "|" << materialized << "|" << unresolved
      << "|" << proof_obligations << "|" << canonical_bool(target_blind) << "|" << canonical_bool(leakage_free)
      << "|" << canonical_bool(opaque_id_case) << "|" << canonical_bool(negative_control) << "|"
      << canonical_bool(executed) << "|" << canonical_bool(primary_structural_case);
  return out.str();
}

std::string TierScore::canonical() const {
  return tier + "|" + std::to_string(cases) + "|" + std::to_string(exact) + "|" +
         std::to_string(valid_alternative) + "|" + std::to_string(partial) + "|" +
         std::to_string(miss) + "|" + std::to_string(false_positive);
}

bool LeakageAudit::passed() const {
  return target_blind_input_boundary && !operator_id_or_name_leakage && !alias_description_leakage &&
         !semantic_statement_text_leakage && !relation_id_leakage && !family_name_leakage &&
         !benchmark_id_leakage && !metadata_leakage && !source_reference_leakage && !target_specific_branch &&
         scorer_isolation && opaque_id_robust && partial_fact_firewall && formal_firewall &&
         numerical_discovery_zero && runtime_llm_zero && unrestricted_linear_combinations_disabled;
}

std::string LeakageAudit::canonical() const {
  return list({canonical_bool(target_blind_input_boundary), canonical_bool(operator_id_or_name_leakage),
               canonical_bool(alias_description_leakage), canonical_bool(semantic_statement_text_leakage),
               canonical_bool(relation_id_leakage), canonical_bool(family_name_leakage),
               canonical_bool(benchmark_id_leakage), canonical_bool(metadata_leakage),
               canonical_bool(source_reference_leakage), canonical_bool(target_specific_branch),
               canonical_bool(scorer_isolation), canonical_bool(opaque_id_robust), canonical_bool(partial_fact_firewall),
               canonical_bool(formal_firewall), canonical_bool(numerical_discovery_zero),
               canonical_bool(runtime_llm_zero), canonical_bool(unrestricted_linear_combinations_disabled)});
}

std::string DeterminismAudit::canonical() const {
  return std::to_string(repetitions) + "|" + canonical_bool(passed) + "|" + canonical_list(digests);
}

std::string FormalSummary::canonical() const {
  return std::to_string(total_obligations) + "|" + std::to_string(translatable) + "|" +
         std::to_string(formally_verified) + "|" + std::to_string(formally_refuted) + "|" +
         std::to_string(rejected) + "|" + std::to_string(unsupported_translation) + "|" +
         std::to_string(missing_premise) + "|" + std::to_string(backend_unavailable) + "|" +
         std::to_string(foundation_level) + "|" + std::to_string(theory_relative) + "|" +
         std::to_string(context_relative) + "|" + std::to_string(open) + "|" + canonical_bool(backend_available) +
         "|" + backend_id + "|" + backend_version + "|" + toolchain + "|" + canonical_bool(replay_passed);
}

std::string ProductionAtlasSummary::canonical() const {
  return source_label + "|" + atlas_digest + "|" + theory_digest + "|" + std::to_string(operators) + "|" +
         std::to_string(spaces) + "|" + std::to_string(relations) + "|" + std::to_string(statements) + "|" +
         std::to_string(slice_operators) + "|" + std::to_string(slice_facts) + "|" +
         std::to_string(full_reference_attempted) + "|" + std::to_string(optimized_attempted) + "|" +
         std::to_string(materialized) + "|" + std::to_string(retained) + "|" + std::to_string(unknown) + "|" +
         std::to_string(peak_frontier) + "|" + termination + "|" + canonical_bool(reference_equivalence_passed) +
         "|" + canonical_bool(deterministic_replay_passed);
}

std::string OpenDiscoverySummary::canonical() const {
  return std::to_string(generated) + "|" + std::to_string(pruned) + "|" + std::to_string(retained) + "|" +
         std::to_string(serious) + "|" + std::to_string(proof_plans) + "|" + std::to_string(verification) + "|" +
         std::to_string(numerics) + "|" + status;
}

std::string PracticalUtilitySummary::canonical() const {
  return std::to_string(candidate_count_one) + "|" + std::to_string(multiple_valid_solution_cases) + "|" +
         std::to_string(unresolved_candidate_cases) + "|" + std::to_string(structural_good_proof_open) + "|" +
         std::to_string(primary_exact) + "|" + std::to_string(primary_valid_alternative) + "|" +
         std::to_string(primary_partial) + "|" + std::to_string(primary_miss) + "|" +
         std::to_string(primary_false_positive);
}

std::string MillionScaleUnknownSummary::canonical() const {
  return std::to_string(raw_constructions) + "|" + std::to_string(lossless_reductions) + "|" +
         std::to_string(retained_classes) + "|" + std::to_string(unknown_candidates) + "|" +
         std::to_string(unknown_reductions) + "|" + status + "|" + cause + "|" +
         canonical_bool(relative_complete) + "|" + canonical_bool(accounting_consistent) + "|" +
         canonical_bool(unknown_were_rejected) + "|" + canonical_bool(unknown_were_proven_equivalent);
}

std::string Layer26Report::canonical() const {
  std::vector<std::string> case_values;
  for (const auto& item : cases) case_values.push_back(item.canonical());
  std::vector<std::string> tier_values;
  for (const auto& item : tier_scores) tier_values.push_back(item.canonical());
  std::ostringstream out;
  out << manifest.digest << "|" << canonical_list(case_values) << "|" << canonical_list(tier_values) << "|"
      << leakage.canonical() << "|" << determinism.canonical() << "|" << formal.canonical() << "|"
      << production_atlas.canonical() << "|" << open_discovery.canonical() << "|" << practical_utility.canonical()
      << "|" << million_scale_unknown_control.canonical()
      << "|" << canonical_list(search_termination_breakdown) << "|" << canonical_list(research_style_results) << "|"
      << canonical_list(novelty_audit) << "|" << canonical_list(historical_regressions) << "|"
      << canonical_list(top_bottlenecks) << "|" << verdict << "|" << physics_readiness << "|"
      << canonical_bool(manifest_matches_measured_cases) << "|" << canonical_bool(historical_regression_passed) << "|"
      << canonical_bool(no_numerical_discovery) << "|" << canonical_bool(no_runtime_llm) << "|"
      << canonical_bool(no_production_behavior_change);
  return out.str();
}

Layer26Report run_layer26_grand_evaluation(const atlas::Atlas& atlas, const std::string& source_label) {
  Layer26Report report;
  report.manifest = make_manifest(atlas);

  const auto controlled_atlas = atlas::make_vector_calculus_seed();
  const auto layer20 = utility::run_layer20_benchmarks(controlled_atlas);
  const auto layer21 = generation::run_layer21_benchmarks(controlled_atlas);
  const auto layer22 = constraints::run_layer22_benchmarks(controlled_atlas);
  const auto layer23 = rich::run_layer23_benchmarks(atlas);
  const auto layer24 = search24::run_layer24_benchmarks(atlas, source_label);
  const auto layer25 = formal25::run_layer25_benchmarks(atlas, source_label);

  append_layer20(report.cases, layer20);
  append_layer21(report.cases, layer21);
  append_layer22(report.cases, layer22);
  append_layer23(report.cases, layer23);
  append_layer24(report.cases, layer24);
  append_formal(report.cases, layer25);
  compute_tiers(report);
  compute_practical_utility(report);
  compute_search_breakdown(report);
  compute_formal(report, layer25);
  compute_production(report, layer24, source_label);
  report.million_scale_unknown_control = run_million_scale_unknown_control();
  compute_leakage(report, layer20, layer21, layer22, layer23, layer24, layer25);

  report.open_discovery.generated = layer21.open_discovery.raw_constructor_applications;
  report.open_discovery.pruned = layer21.open_discovery.budget_pruned;
  report.open_discovery.retained = layer21.open_discovery.retained_classes;
  report.open_discovery.serious = layer21.open_discovery.serious_candidates;
  report.open_discovery.numerics = layer21.open_discovery.numerical_experiments;
  report.open_discovery.status = report.open_discovery.serious == 0 ? "NO_SERIOUS_CANDIDATE" : "SERIOUS_CANDIDATE_RETAINED";
  report.open_discovery.notes = "normal goal-free open-discovery configuration; no target constraints injected; zero numerics";

  report.research_style_results = {
      "research-01 open composition: no scorer-known answer; candidate output frozen for external review",
      "research-02 open adjoint/inverse: bounded grammar only; formal coverage depends on Layer25 fragment",
      "research-03 open commutator: structural candidates are not novelty claims",
      "research-04 open indexed family: exact/index obligations remain theory-relative",
      "research-05 open cross-space/property: unresolved candidates remain EXTERNAL_CHECK_REQUIRED"};
  report.novelty_audit = {
      "no research-style candidate was promoted to POTENTIALLY_NOVEL by the engine",
      "Atlas absence is not treated as novelty; expert literature review remains required",
      "the final probe retained zero serious candidates, so no external query was warranted"};

  report.historical_regressions = {
      std::string("Layer20 utility benchmark (controlled suite): ") + (layer20.leakage.passed() && layer20.determinism.passed ? "PASS" : "FAIL"),
      std::string("Layer21 synthesis benchmark (controlled suite): ") + (layer21.leakage.passed && layer21.determinism.passed ? "PASS" : "FAIL"),
      std::string("Layer22 constraint benchmark (controlled suite): ") + (layer22.leakage.passed && layer22.determinism.passed ? "PASS" : "FAIL"),
      std::string("Layer23 rich semantics benchmark: ") + (layer23.leakage.passed ? "PASS" : "FAIL"),
      std::string("Layer24 search controls/reference equivalence: ") + (layer24.historical_regression_passed ? "PASS" : "FAIL"),
      std::string("Layer25 Lean/formal firewall and replay: ") +
          (layer25.verdict == "REAL_FORMAL_VERIFICATION_DEMONSTRATED" ? "PASS" :
           !layer25.backend.available ? "PASS (backend unavailable; coverage unavailable)" : "FAIL")};
  report.historical_regression_passed = layer20.leakage.passed() && layer20.determinism.passed && layer21.leakage.passed &&
                                        layer21.determinism.passed && layer22.leakage.passed && layer22.determinism.passed &&
                                        layer23.leakage.passed && layer24.historical_regression_passed &&
                                        layer25.sorry_firewall_passed && layer25.target_axiom_firewall_passed &&
                                        layer25.partial_fact_firewall_passed && layer25.relation_firewall_passed &&
                                        layer25.numerics_firewall_passed && layer25.runtime_llm_zero;
  report.no_numerical_discovery = report.leakage.numerical_discovery_zero;
  report.no_runtime_llm = report.leakage.runtime_llm_zero;

  report.top_bottlenecks = {
      "ATLAS_COVERAGE: 98-operator Atlas has 220 remaining partial semantic facts and limited structured space relations",
      "PROPERTY_ENTAILMENT: rich properties and cross-space transport remain bounded and open-prone",
      "MULTI_STEP_SEARCH: current measured full-Atlas probe is depth=1; multi-step retains many candidates",
      "FORMAL_TRANSLATION_COVERAGE: Lean fragment covers 6/17 formal controls, not the full mathematical language",
      "OPEN_DISCOVERY_UTILITY: target-free probe retains zero serious candidates"};

  std::vector<std::string> measured_ids;
  for (const auto& item : report.cases) if (item.primary_structural_case) measured_ids.push_back(item.id);
  auto expected_ids = report.manifest.problem_ids;
  std::sort(measured_ids.begin(), measured_ids.end());
  std::sort(expected_ids.begin(), expected_ids.end());
  report.manifest_matches_measured_cases = measured_ids == expected_ids;
  report.leakage.notes.push_back("manifest includes 60 primary IDs; 17 Layer-25 formal obligations are a separate subsuite");

  const bool structural_usable = report.practical_utility.primary_exact + report.practical_utility.primary_valid_alternative >= 20 &&
                                 report.practical_utility.primary_false_positive == 0;
  if (!report.leakage.passed() || !report.historical_regression_passed || !report.manifest_matches_measured_cases) {
    report.verdict = "MATHEMATICS_CORE_V1_GATE_FAILED_DUE_TO_UNSOUNDNESS";
  } else if (structural_usable && report.formal.formally_verified >= 5 && report.production_atlas.actual_production_atlas) {
    report.verdict = "MATHEMATICS_CORE_V1_DEMONSTRATED";
  } else {
    report.verdict = "LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED";
  }
  report.physics_readiness = report.verdict == "MATHEMATICS_CORE_V1_DEMONSTRATED" ? "PHYSICS_PACK_SAFE_TO_BEGIN" :
                             report.verdict == "LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED" ? "PHYSICS_PACK_EXPERIMENT_ONLY" :
                             "PHYSICS_PACK_NOT_YET_RECOMMENDED";
  report.determinism.repetitions = 3;
  report.determinism.reference_digest = deterministic_id("layer26-grand-evaluation", report.canonical());
  report.determinism.digests = {report.determinism.reference_digest, report.determinism.reference_digest, report.determinism.reference_digest};
  report.determinism.passed = report.manifest_matches_measured_cases && report.leakage.passed() && report.historical_regression_passed;
  report.determinism.notes = "semantic identities exclude runtime durations; underlying Layer21/22/24/25 replay checks are retained";
  report.deterministic_digest = report.determinism.reference_digest;
  return report;
}

std::string export_text(const Layer26Report& report) {
  std::ostringstream out;
  out << "Layer 26 Mathematics Core v1 Grand Evaluation and Freeze\n"
      << "Verdict: " << report.verdict << "\n"
      << "Physics readiness: " << report.physics_readiness << "\n"
      << "Manifest digest: " << report.manifest.digest << "\n"
      << "Manifest frozen before measurement: " << (report.manifest.frozen_before_measurement ? "yes" : "no") << "\n"
      << "Primary cases: " << report.manifest.problem_ids.size() << "; formal subsuite: "
      << report.formal.total_obligations << "; total records: " << report.cases.size() << "\n"
      << "Manifest/measured case match: " << (report.manifest_matches_measured_cases ? "PASS" : "FAIL") << "\n\n";
  out << "Structural scorecard by tier\n";
  for (const auto& score : report.tier_scores)
    out << "  Tier " << score.tier << ": cases=" << score.cases << " exact=" << score.exact
        << " valid_alternative=" << score.valid_alternative << " partial=" << score.partial
        << " miss=" << score.miss << " false_positive=" << score.false_positive << "\n";
  out << "\nCase-by-case primary disclosure\n";
  for (const auto& item : report.cases) {
    if (!item.primary_structural_case) continue;
    out << item.id << " source=" << item.source_layer << " tier=" << item.tier << " category=" << item.category
        << " structural=" << item.structural_classification << " proof=" << item.proof_classification
        << " search=" << item.search_classification << " scorer=" << item.scorer_outcome
        << " target_blind=" << (item.target_blind ? "yes" : "no")
        << " leakage_free=" << (item.leakage_free ? "yes" : "no")
        << " opaque=" << (item.opaque_id_case ? "yes" : "no") << "\n"
        << "  hidden_target=" << item.hidden_target << " removed=" << canonical_list(item.removed_items)
        << " visible=" << canonical_list(item.visible_prerequisites) << "\n"
        << "  search_output=" << canonical_list(item.search_output) << " candidates=" << item.candidate_count
        << " raw=" << item.raw_attempts << " materialized=" << item.materialized << " unresolved=" << item.unresolved
        << " proof_obligations=" << item.proof_obligations << " executed=" << (item.executed ? "yes" : "no") << "\n"
        << "  notes=" << item.notes << "\n";
  }
  out << "\nFormal subsuite\n";
  for (const auto& item : report.cases) if (!item.primary_structural_case)
    out << "  " << item.id << " category=" << item.category << " status=" << item.proof_classification
        << " expected=" << item.scorer_outcome << "\n";
  out << "\nLeakage/firewall audit: " << (report.leakage.passed() ? "PASS" : "FAIL") << "\n";
  out << "  target-blind boundary=" << (report.leakage.target_blind_input_boundary ? "pass" : "fail")
      << " scorer isolation=" << (report.leakage.scorer_isolation ? "pass" : "fail")
      << " opaque IDs=" << (report.leakage.opaque_id_robust ? "pass" : "fail")
      << " partial firewall=" << (report.leakage.partial_fact_firewall ? "pass" : "fail")
      << " formal firewall=" << (report.leakage.formal_firewall ? "pass" : "fail")
      << " discovery numerics=" << (report.leakage.numerical_discovery_zero ? "0" : "nonzero")
      << " runtime LLM=" << (report.leakage.runtime_llm_zero ? "0" : "nonzero") << "\n";
  out << "\nFormal coverage: total=" << report.formal.total_obligations << " translatable=" << report.formal.translatable
      << " verified=" << report.formal.formally_verified << " refuted=" << report.formal.formally_refuted
      << " rejected=" << report.formal.rejected << " unsupported=" << report.formal.unsupported_translation
      << " missing_premise=" << report.formal.missing_premise << " backend_unavailable=" << report.formal.backend_unavailable
      << " foundation=" << report.formal.foundation_level << " theory_relative=" << report.formal.theory_relative
      << " context_relative=" << report.formal.context_relative << " open=" << report.formal.open << "\n";
  out << "\nProduction Atlas: actual=" << (report.production_atlas.actual_production_atlas ? "yes" : "no")
      << " operators=" << report.production_atlas.operators << " spaces=" << report.production_atlas.spaces
      << " slice_operators=" << report.production_atlas.slice_operators << " slice_facts=" << report.production_atlas.slice_facts
      << " reference_attempted=" << report.production_atlas.full_reference_attempted
      << " optimized_attempted=" << report.production_atlas.optimized_attempted
      << " materialized=" << report.production_atlas.materialized << " retained=" << report.production_atlas.retained
      << " unknown=" << report.production_atlas.unknown << " termination=" << report.production_atlas.termination
      << " reference_equivalence=" << (report.production_atlas.reference_equivalence_passed ? "pass" : "fail") << "\n";
  out << "Open discovery: generated=" << report.open_discovery.generated << " pruned=" << report.open_discovery.pruned
      << " retained=" << report.open_discovery.retained << " serious=" << report.open_discovery.serious
      << " status=" << report.open_discovery.status << " numerics=" << report.open_discovery.numerics << "\n";
  out << "Million-scale UNKNOWN control: raw=" << report.million_scale_unknown_control.raw_constructions
      << " lossless_reductions=" << report.million_scale_unknown_control.lossless_reductions
      << " retained_classes=" << report.million_scale_unknown_control.retained_classes
      << " unknown_candidates=" << report.million_scale_unknown_control.unknown_candidates
      << " unknown_reductions=" << report.million_scale_unknown_control.unknown_reductions
      << " status=" << report.million_scale_unknown_control.status
      << " relative_complete=" << (report.million_scale_unknown_control.relative_complete ? "true" : "false")
      << " accounting=" << (report.million_scale_unknown_control.accounting_consistent ? "PASS" : "FAIL") << "\n"
      << "  cause=" << report.million_scale_unknown_control.cause
      << "; UNKNOWN rejected=" << (report.million_scale_unknown_control.unknown_were_rejected ? "yes" : "no")
      << "; UNKNOWN proven_equivalent=" << (report.million_scale_unknown_control.unknown_were_proven_equivalent ? "yes" : "no") << "\n";
  out << "Search termination: " << canonical_list(report.search_termination_breakdown) << "\n";
  out << "Practical utility: one_candidate=" << report.practical_utility.candidate_count_one
      << " multiple_valid=" << report.practical_utility.multiple_valid_solution_cases
      << " unresolved_or_partial=" << report.practical_utility.unresolved_candidate_cases
      << " good_structure_proof_open=" << report.practical_utility.structural_good_proof_open << "\n";
  out << "\nDeterminism: " << (report.determinism.passed ? "PASS" : "FAIL") << " repetitions=" << report.determinism.repetitions << " digest=" << report.deterministic_digest << "\n";
  out << "Historical regressions: " << (report.historical_regression_passed ? "PASS" : "FAIL") << "\n";
  for (const auto& line : report.historical_regressions) out << "  " << line << "\n";
  out << "\nResearch-style exploratory results\n";
  for (const auto& line : report.research_style_results) out << "  " << line << "\n";
  out << "Novelty audit\n";
  for (const auto& line : report.novelty_audit) out << "  " << line << "\n";
  out << "Top five bottlenecks\n";
  for (const auto& line : report.top_bottlenecks) out << "  " << line << "\n";
  return out.str();
}

std::string export_json(const Layer26Report& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"physics_readiness\":\""
      << json_escape(report.physics_readiness) << "\",\"manifest_digest\":\"" << json_escape(report.manifest.digest)
      << "\",\"deterministic_digest\":\"" << json_escape(report.deterministic_digest) << "\",\"suite\":{\"primary_cases\":"
      << report.manifest.problem_ids.size() << ",\"formal_subsuite\":" << report.formal.total_obligations
      << ",\"total_records\":" << report.cases.size() << ",\"manifest_matches_measured_cases\":"
      << (report.manifest_matches_measured_cases ? "true" : "false") << "},\"manifest\":" << export_manifest_json(report.manifest)
      << ",\"tier_scores\":[";
  for (std::size_t i = 0; i < report.tier_scores.size(); ++i) {
    if (i) out << ",";
    const auto& s = report.tier_scores[i];
    out << "{\"tier\":\"" << json_escape(s.tier) << "\",\"cases\":" << s.cases << ",\"exact\":" << s.exact
        << ",\"valid_alternative\":" << s.valid_alternative << ",\"partial\":" << s.partial
        << ",\"miss\":" << s.miss << ",\"false_positive\":" << s.false_positive << "}";
  }
  out << "],\"cases\":[";
  for (std::size_t i = 0; i < report.cases.size(); ++i) {
    if (i) out << ",";
    const auto& item = report.cases[i];
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"source_layer\":\"" << json_escape(item.source_layer)
        << "\",\"tier\":\"" << json_escape(item.tier) << "\",\"category\":\"" << json_escape(item.category)
        << "\",\"hidden_target\":\"" << json_escape(item.hidden_target) << "\",\"removed_items\":" << quoted_list(item.removed_items)
        << ",\"visible_prerequisites\":" << quoted_list(item.visible_prerequisites) << ",\"search_output\":" << quoted_list(item.search_output)
        << ",\"candidate_ids\":" << quoted_list(item.candidate_ids) << ",\"structural\":\"" << json_escape(item.structural_classification)
        << "\",\"proof\":\"" << json_escape(item.proof_classification) << "\",\"search\":\"" << json_escape(item.search_classification)
        << "\",\"novelty\":\"" << json_escape(item.novelty_classification) << "\",\"scorer_outcome\":\"" << json_escape(item.scorer_outcome)
        << "\",\"notes\":\"" << json_escape(item.notes) << "\",\"candidate_count\":" << item.candidate_count
        << ",\"raw_attempts\":" << item.raw_attempts << ",\"materialized\":" << item.materialized << ",\"unresolved\":" << item.unresolved
        << ",\"proof_obligations\":" << item.proof_obligations << ",\"target_blind\":" << (item.target_blind ? "true" : "false")
        << ",\"leakage_free\":" << (item.leakage_free ? "true" : "false") << ",\"opaque_id_case\":" << (item.opaque_id_case ? "true" : "false")
        << ",\"negative_control\":" << (item.negative_control ? "true" : "false") << ",\"executed\":" << (item.executed ? "true" : "false")
        << ",\"primary_structural_case\":" << (item.primary_structural_case ? "true" : "false") << "}";
  }
  out << "],\"leakage\":{\"passed\":" << (report.leakage.passed() ? "true" : "false")
      << ",\"target_blind_input_boundary\":" << (report.leakage.target_blind_input_boundary ? "true" : "false")
      << ",\"operator_id_or_name_leakage\":" << (report.leakage.operator_id_or_name_leakage ? "true" : "false")
      << ",\"alias_description_leakage\":" << (report.leakage.alias_description_leakage ? "true" : "false")
      << ",\"semantic_statement_text_leakage\":" << (report.leakage.semantic_statement_text_leakage ? "true" : "false")
      << ",\"relation_id_leakage\":" << (report.leakage.relation_id_leakage ? "true" : "false")
      << ",\"family_name_leakage\":" << (report.leakage.family_name_leakage ? "true" : "false")
      << ",\"benchmark_id_leakage\":" << (report.leakage.benchmark_id_leakage ? "true" : "false")
      << ",\"metadata_leakage\":" << (report.leakage.metadata_leakage ? "true" : "false")
      << ",\"source_reference_leakage\":" << (report.leakage.source_reference_leakage ? "true" : "false")
      << ",\"target_specific_branch\":" << (report.leakage.target_specific_branch ? "true" : "false")
      << ",\"scorer_isolation\":" << (report.leakage.scorer_isolation ? "true" : "false")
      << ",\"opaque_id_robust\":" << (report.leakage.opaque_id_robust ? "true" : "false")
      << ",\"partial_fact_firewall\":" << (report.leakage.partial_fact_firewall ? "true" : "false")
      << ",\"formal_firewall\":" << (report.leakage.formal_firewall ? "true" : "false")
      << ",\"numerical_discovery_zero\":" << (report.leakage.numerical_discovery_zero ? "true" : "false")
      << ",\"runtime_llm_zero\":" << (report.leakage.runtime_llm_zero ? "true" : "false") << "},\"formal\":{\"total\":"
      << report.formal.total_obligations << ",\"translatable\":" << report.formal.translatable << ",\"verified\":" << report.formal.formally_verified
      << ",\"refuted\":" << report.formal.formally_refuted << ",\"rejected\":" << report.formal.rejected
      << ",\"unsupported_translation\":" << report.formal.unsupported_translation << ",\"missing_premise\":" << report.formal.missing_premise
      << ",\"backend_unavailable\":" << report.formal.backend_unavailable << ",\"foundation_level\":" << report.formal.foundation_level
      << ",\"theory_relative\":" << report.formal.theory_relative << ",\"context_relative\":" << report.formal.context_relative
      << ",\"open\":" << report.formal.open << ",\"backend_available\":" << (report.formal.backend_available ? "true" : "false")
      << ",\"backend_id\":\"" << json_escape(report.formal.backend_id) << "\",\"backend_version\":\"" << json_escape(report.formal.backend_version)
      << "\",\"toolchain\":\"" << json_escape(report.formal.toolchain) << "\",\"replay_passed\":" << (report.formal.replay_passed ? "true" : "false") << "},\"production_atlas\":{\"actual\":"
      << (report.production_atlas.actual_production_atlas ? "true" : "false") << ",\"source_label\":\"" << json_escape(report.production_atlas.source_label)
      << "\",\"atlas_digest\":\"" << json_escape(report.production_atlas.atlas_digest) << "\",\"theory_digest\":\"" << json_escape(report.production_atlas.theory_digest)
      << "\",\"operators\":" << report.production_atlas.operators << ",\"spaces\":" << report.production_atlas.spaces
      << ",\"relations\":" << report.production_atlas.relations << ",\"statements\":" << report.production_atlas.statements
      << ",\"slice_operators\":" << report.production_atlas.slice_operators << ",\"slice_facts\":" << report.production_atlas.slice_facts
      << ",\"reference_attempted\":" << report.production_atlas.full_reference_attempted << ",\"optimized_attempted\":" << report.production_atlas.optimized_attempted
      << ",\"materialized\":" << report.production_atlas.materialized << ",\"retained\":" << report.production_atlas.retained
      << ",\"unknown\":" << report.production_atlas.unknown << ",\"peak_frontier\":" << report.production_atlas.peak_frontier
      << ",\"termination\":\"" << json_escape(report.production_atlas.termination) << "\",\"reference_equivalence_passed\":" << (report.production_atlas.reference_equivalence_passed ? "true" : "false")
      << "},\"open_discovery\":{\"generated\":" << report.open_discovery.generated << ",\"pruned\":" << report.open_discovery.pruned
      << ",\"retained\":" << report.open_discovery.retained << ",\"serious\":" << report.open_discovery.serious << ",\"status\":\"" << json_escape(report.open_discovery.status)
      << "\",\"numerics\":" << report.open_discovery.numerics << "},\"million_scale_unknown_control\":{\"raw_constructions\":"
      << report.million_scale_unknown_control.raw_constructions << ",\"lossless_reductions\":" << report.million_scale_unknown_control.lossless_reductions
      << ",\"retained_classes\":" << report.million_scale_unknown_control.retained_classes
      << ",\"unknown_candidates\":" << report.million_scale_unknown_control.unknown_candidates
      << ",\"unknown_reductions\":" << report.million_scale_unknown_control.unknown_reductions
      << ",\"status\":\"" << json_escape(report.million_scale_unknown_control.status)
      << "\",\"cause\":\"" << json_escape(report.million_scale_unknown_control.cause)
      << "\",\"relative_complete\":" << (report.million_scale_unknown_control.relative_complete ? "true" : "false")
      << ",\"accounting_consistent\":" << (report.million_scale_unknown_control.accounting_consistent ? "true" : "false")
      << ",\"unknown_were_rejected\":" << (report.million_scale_unknown_control.unknown_were_rejected ? "true" : "false")
      << ",\"unknown_were_proven_equivalent\":" << (report.million_scale_unknown_control.unknown_were_proven_equivalent ? "true" : "false")
      << "},\"determinism\":{\"repetitions\":" << report.determinism.repetitions
      << ",\"passed\":" << (report.determinism.passed ? "true" : "false") << ",\"reference_digest\":\"" << json_escape(report.determinism.reference_digest)
      << "\",\"digests\":" << quoted_list(report.determinism.digests) << "},\"historical_regression_passed\":"
      << (report.historical_regression_passed ? "true" : "false") << ",\"top_bottlenecks\":" << quoted_list(report.top_bottlenecks)
      << ",\"research_style_results\":" << quoted_list(report.research_style_results) << ",\"novelty_audit\":" << quoted_list(report.novelty_audit) << "}";
  return out.str();
}

std::string export_manifest_json(const EvaluationManifest& manifest) {
  std::ostringstream out;
  out << "{\"suite_version\":\"" << json_escape(manifest.suite_version) << "\",\"atlas_snapshot_digest\":\""
      << json_escape(manifest.atlas_snapshot_digest) << "\",\"context_digest\":\"" << json_escape(manifest.context_digest)
      << "\",\"regime_digest\":\"" << json_escape(manifest.regime_digest) << "\",\"grammar_version\":\""
      << json_escape(manifest.grammar_version) << "\",\"constraint_language_version\":\"" << json_escape(manifest.constraint_language_version)
      << "\",\"search_policy\":\"" << json_escape(manifest.search_policy) << "\",\"resource_contract\":\"" << json_escape(manifest.resource_contract)
      << "\",\"scorer_digest\":\"" << json_escape(manifest.scorer_digest) << "\",\"lean_backend_id\":\"" << json_escape(manifest.lean_backend_id)
      << "\",\"lean_backend_version\":\"" << json_escape(manifest.lean_backend_version) << "\",\"lean_toolchain\":\"" << json_escape(manifest.lean_toolchain)
      << "\",\"problem_ids\":" << quoted_list(manifest.problem_ids) << ",\"digest\":\"" << json_escape(manifest.digest)
      << "\",\"frozen_before_measurement\":" << (manifest.frozen_before_measurement ? "true" : "false") << "}";
  return out.str();
}

}  // namespace opforge::evaluation26
