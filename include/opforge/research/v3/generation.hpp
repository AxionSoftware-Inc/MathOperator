#pragma once

#include "opforge/research/v3/failure.hpp"
#include "opforge/research/v3/state.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class GenerationSchema {
  CompositionConsequence,
  PropertyPropagation,
  InverseConsequence,
  AdjointConsequence,
  CommutationEqualityConsequence,
  IndexedGradedConsequence,
  DecompositionLemma,
  BridgeLemma
};

enum class GenerationAttemptStatus { Generated, Open, Duplicate, Rejected, Unsupported };

enum class GenerationTermination {
  ExhaustedRelativeScope,
  BudgetEnded,
  IncompleteUnknown,
  UnsupportedLanguage,
  InvalidProblem
};

const char* to_string(GenerationSchema value);
const char* to_string(GenerationAttemptStatus value);
const char* to_string(GenerationTermination value);

struct ConjectureGenerationPolicy {
  std::size_t max_generated_statements{64};
  std::size_t max_expression_depth{3};
  std::size_t max_dependency_count{8};
  std::size_t max_proof_obligations{64};
  std::vector<GenerationSchema> allowed_schemas;
  bool require_active_goal_relevance{true};
  bool retain_open_candidates{true};
  bool retain_unknown_candidates{true};
  std::size_t constructor_budget{256};
  std::size_t semantic_check_budget{512};
  std::uint64_t deterministic_seed{0};

  std::string canonical() const;
  bool allows(GenerationSchema schema) const;
};

struct GenerationAttempt {
  GenerationSchema schema{GenerationSchema::CompositionConsequence};
  GenerationAttemptStatus status{GenerationAttemptStatus::Rejected};
  FailureReason failure_reason{FailureReason::NoProgress};
  StableId candidate_id;
  std::string statement_canonical;
  std::string reason;
  std::vector<StableId> visible_fact_ids;
  std::vector<std::string> constructed_expressions;
  bool target_restatement{false};
  bool intermediate_claim{false};

  std::string canonical() const;
};

struct GenerationRelevanceSlice {
  std::size_t full_theory_size{0};
  std::vector<StableId> operator_ids;
  std::vector<StableId> fact_ids;
  std::vector<StableId> goal_ids;

  std::size_t size() const { return operator_ids.size() + fact_ids.size(); }
  std::string canonical() const;
};

struct GenerationMetrics {
  std::size_t generated_candidates{0};
  std::size_t unique_conjectures{0};
  std::size_t known_duplicates{0};
  std::size_t known_equivalent{0};
  std::size_t syntactic_variants{0};
  std::size_t novelty_candidates{0};
  std::size_t open_candidates{0};
  std::size_t unsupported_candidates{0};
  std::size_t exact_or_formal_verified{0};
  std::size_t falsified_candidates{0};
  std::size_t false_trusted_promotions{0};
  std::size_t negative_control_violations{0};
  std::size_t proof_obligations{0};
  std::size_t raw_constructor_attempts{0};
  std::size_t pre_generation_branches_avoided{0};
  std::size_t quotient_reductions{0};
  std::size_t budget_ended_cases{0};
  std::size_t relative_exhaustion_cases{0};
  std::size_t semantic_checks{0};
  std::size_t unknown_decisions{0};
  std::size_t target_restatements_rejected{0};
  std::size_t multi_candidate_cases{0};

  std::string canonical() const;
};

struct ConjectureGenerationResult {
  std::vector<Conjecture> generated_conjectures;
  std::vector<Conjecture> generated_auxiliary_lemmas;
  std::vector<GenerationAttempt> rejected_generation_attempts;
  std::vector<GenerationAttempt> duplicate_or_equivalent_candidates;
  std::vector<GenerationAttempt> unsupported_candidates;
  std::vector<semantic::ProofObligation> proof_obligations;
  std::vector<FailureRecord> failures;
  ResearchTrace provenance;
  GenerationRelevanceSlice relevance_slice;
  GenerationMetrics metrics;
  ResourceUsage resources;
  GenerationTermination termination{GenerationTermination::ExhaustedRelativeScope};
  std::string generation_digest;
  // This digest is captured before any optional verifier is called. The
  // production generator never rewrites the pre-verification candidate set.
  std::string pre_verification_candidate_digest;
  std::string status_reason;

  std::string canonical() const;
  bool budget_ended() const { return termination == GenerationTermination::BudgetEnded; }
  bool relative_exhaustion() const { return termination == GenerationTermination::ExhaustedRelativeScope; }
};

struct GenerationMaterialization {
  bool applied{false};
  std::string reason;
  ResearchState state;
  std::vector<StableId> generated_lemma_ids;
  StableId generation_digest;
};

}  // namespace opforge::research::v3
