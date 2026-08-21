#pragma once

#include "opforge/atlas/model.hpp"
#include "opforge/constraints/layer22.hpp"
#include "opforge/formal/layer25.hpp"
#include "opforge/generation/layer21.hpp"
#include "opforge/semantic/layer23.hpp"
#include "opforge/search/layer24.hpp"
#include "opforge/utility/layer20.hpp"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace opforge::evaluation26 {

struct EvaluationManifest {
  std::string suite_version{"layer26-mathematics-core-v1"};
  std::string atlas_snapshot_digest;
  std::string context_digest;
  std::string regime_digest;
  std::string grammar_version;
  std::string constraint_language_version;
  std::string search_policy;
  std::string resource_contract;
  std::string scorer_digest;
  std::string lean_backend_id;
  std::string lean_backend_version;
  std::string lean_toolchain;
  std::vector<std::string> problem_ids;
  std::string digest;
  bool frozen_before_measurement{false};

  std::string canonical() const;
};

struct CaseRecord {
  std::string id;
  std::string source_layer;
  std::string tier;
  std::string category;
  std::string hidden_target;
  std::vector<std::string> removed_items;
  std::vector<std::string> visible_prerequisites;
  std::vector<std::string> search_output;
  std::vector<std::string> candidate_ids;
  std::string structural_classification;
  std::string proof_classification;
  std::string search_classification;
  std::string novelty_classification;
  std::string scorer_outcome;
  std::string notes;
  std::size_t candidate_count{0};
  std::size_t raw_attempts{0};
  std::size_t materialized{0};
  std::size_t unresolved{0};
  std::size_t proof_obligations{0};
  bool target_blind{true};
  bool leakage_free{false};
  bool opaque_id_case{false};
  bool negative_control{false};
  bool executed{true};
  bool auditable_result_bundle{false};
  bool primary_structural_case{true};

  std::string canonical() const;
};

struct TierScore {
  std::string tier;
  std::size_t cases{0};
  std::size_t exact{0};
  std::size_t valid_alternative{0};
  std::size_t partial{0};
  std::size_t miss{0};
  std::size_t false_positive{0};

  std::string canonical() const;
};

struct LeakageAudit {
  bool target_blind_input_boundary{false};
  bool operator_id_or_name_leakage{false};
  bool alias_description_leakage{false};
  bool semantic_statement_text_leakage{false};
  bool relation_id_leakage{false};
  bool family_name_leakage{false};
  bool benchmark_id_leakage{false};
  bool metadata_leakage{false};
  bool source_reference_leakage{false};
  bool target_specific_branch{false};
  bool scorer_isolation{false};
  bool opaque_id_robust{false};
  bool partial_fact_firewall{false};
  bool formal_firewall{false};
  bool numerical_discovery_zero{false};
  bool runtime_llm_zero{false};
  bool unrestricted_linear_combinations_disabled{false};
  std::vector<std::string> notes;

  bool passed() const;
  std::string canonical() const;
};

struct DeterminismAudit {
  std::size_t repetitions{3};
  bool passed{false};
  std::vector<std::string> digests;
  std::string reference_digest;
  std::string notes;

  std::string canonical() const;
};

struct FormalSummary {
  std::size_t total_obligations{0};
  std::size_t translatable{0};
  std::size_t formally_verified{0};
  std::size_t formally_refuted{0};
  std::size_t rejected{0};
  std::size_t unsupported_translation{0};
  std::size_t missing_premise{0};
  std::size_t backend_unavailable{0};
  std::size_t foundation_level{0};
  std::size_t theory_relative{0};
  std::size_t context_relative{0};
  std::size_t open{0};
  bool backend_available{false};
  std::string backend_id;
  std::string backend_version;
  std::string toolchain;
  bool replay_passed{false};

  std::string canonical() const;
};

struct ProductionAtlasSummary {
  bool actual_production_atlas{false};
  std::string source_label;
  std::string atlas_digest;
  std::string theory_digest;
  std::size_t operators{0};
  std::size_t spaces{0};
  std::size_t relations{0};
  std::size_t statements{0};
  std::size_t executable_equalities{0};
  std::size_t semantic_statements{0};
  std::size_t slice_operators{0};
  std::size_t slice_facts{0};
  std::size_t full_reference_attempted{0};
  std::size_t optimized_attempted{0};
  std::size_t materialized{0};
  std::size_t retained{0};
  std::size_t unknown{0};
  std::size_t peak_frontier{0};
  std::string termination;
  bool reference_equivalence_passed{false};
  bool deterministic_replay_passed{false};

  std::string canonical() const;
};

struct OpenDiscoverySummary {
  std::size_t generated{0};
  std::size_t pruned{0};
  std::size_t retained{0};
  std::size_t serious{0};
  std::size_t proof_plans{0};
  std::size_t verification{0};
  std::size_t numerics{0};
  std::string status;
  std::string notes;

  std::string canonical() const;
};

struct PracticalUtilitySummary {
  std::size_t candidate_count_one{0};
  std::size_t multiple_valid_solution_cases{0};
  std::size_t unresolved_candidate_cases{0};
  std::size_t structural_good_proof_open{0};
  std::size_t primary_exact{0};
  std::size_t primary_valid_alternative{0};
  std::size_t primary_partial{0};
  std::size_t primary_miss{0};
  std::size_t primary_false_positive{0};

  std::string canonical() const;
};

struct MillionScaleUnknownSummary {
  std::size_t raw_constructions{0};
  std::size_t lossless_reductions{0};
  std::size_t retained_classes{0};
  std::size_t unknown_candidates{0};
  std::size_t unknown_reductions{0};
  std::string status;
  std::string cause;
  bool relative_complete{false};
  bool accounting_consistent{false};
  bool unknown_were_rejected{false};
  bool unknown_were_proven_equivalent{false};

  std::string canonical() const;
};

struct Layer26Report {
  EvaluationManifest manifest;
  std::vector<CaseRecord> cases;
  std::vector<TierScore> tier_scores;
  LeakageAudit leakage;
  DeterminismAudit determinism;
  FormalSummary formal;
  ProductionAtlasSummary production_atlas;
  OpenDiscoverySummary open_discovery;
  PracticalUtilitySummary practical_utility;
  MillionScaleUnknownSummary million_scale_unknown_control;
  std::vector<std::string> search_termination_breakdown;
  std::vector<std::string> research_style_results;
  std::vector<std::string> novelty_audit;
  std::vector<std::string> historical_regressions;
  std::vector<std::string> top_bottlenecks;
  std::string verdict;
  std::string physics_readiness;
  bool manifest_matches_measured_cases{false};
  bool historical_regression_passed{false};
  bool no_numerical_discovery{true};
  bool no_runtime_llm{true};
  bool no_production_behavior_change{true};
  std::string deterministic_digest;

  std::string canonical() const;
};

Layer26Report run_layer26_grand_evaluation(const atlas::Atlas&, const std::string& source_label = "caller-supplied Atlas");
std::string export_text(const Layer26Report&);
std::string export_json(const Layer26Report&);
std::string export_manifest_json(const EvaluationManifest&);

}  // namespace opforge::evaluation26
