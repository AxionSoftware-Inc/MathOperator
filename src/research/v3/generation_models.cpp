#include "opforge/research/v3/generation.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::research::v3 {
namespace {

std::string list(std::string tag, std::vector<std::string> values, bool sort_values = true) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << '[';
  for (const auto& value : values) out << value.size() << ':' << value << ';';
  out << ']';
  return out.str();
}

template <typename T, typename F>
std::string canonical_values(std::string tag, const std::vector<T>& values, F function,
                             bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  return list(std::move(tag), std::move(result), sort_values);
}

}  // namespace

const char* to_string(GenerationSchema value) {
  switch (value) {
    case GenerationSchema::CompositionConsequence: return "COMPOSITION_CONSEQUENCE";
    case GenerationSchema::PropertyPropagation: return "PROPERTY_PROPAGATION";
    case GenerationSchema::InverseConsequence: return "INVERSE_CONSEQUENCE";
    case GenerationSchema::AdjointConsequence: return "ADJOINT_CONSEQUENCE";
    case GenerationSchema::CommutationEqualityConsequence: return "COMMUTATION_EQUALITY_CONSEQUENCE";
    case GenerationSchema::IndexedGradedConsequence: return "INDEXED_GRADED_CONSEQUENCE";
    case GenerationSchema::DecompositionLemma: return "DECOMPOSITION_LEMMA";
    case GenerationSchema::BridgeLemma: return "BRIDGE_LEMMA";
  }
  return "UNKNOWN_SCHEMA";
}

const char* to_string(GenerationAttemptStatus value) {
  switch (value) {
    case GenerationAttemptStatus::Generated: return "GENERATED";
    case GenerationAttemptStatus::Open: return "OPEN";
    case GenerationAttemptStatus::Duplicate: return "DUPLICATE";
    case GenerationAttemptStatus::Rejected: return "REJECTED";
    case GenerationAttemptStatus::Unsupported: return "UNSUPPORTED";
  }
  return "UNKNOWN";
}

const char* to_string(GenerationTermination value) {
  switch (value) {
    case GenerationTermination::ExhaustedRelativeScope: return "EXHAUSTED_RELATIVE_SCOPE";
    case GenerationTermination::BudgetEnded: return "BUDGET_ENDED";
    case GenerationTermination::IncompleteUnknown: return "INCOMPLETE_UNKNOWN";
    case GenerationTermination::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case GenerationTermination::InvalidProblem: return "INVALID_PROBLEM";
  }
  return "UNKNOWN";
}

bool ConjectureGenerationPolicy::allows(GenerationSchema schema) const {
  return allowed_schemas.empty() ||
         std::find(allowed_schemas.begin(), allowed_schemas.end(), schema) != allowed_schemas.end();
}

std::string ConjectureGenerationPolicy::canonical() const {
  std::vector<std::string> schemas;
  schemas.reserve(allowed_schemas.size());
  for (const auto schema : allowed_schemas) schemas.emplace_back(to_string(schema));
  return list("generation_policy", {std::to_string(max_generated_statements),
                                    std::to_string(max_expression_depth),
                                    std::to_string(max_dependency_count),
                                    std::to_string(max_proof_obligations), list("schemas", schemas),
                                    require_active_goal_relevance ? "require_relevance" : "allow_irrelevance",
                                    retain_open_candidates ? "retain_open" : "drop_open",
                                    retain_unknown_candidates ? "retain_unknown" : "drop_unknown",
                                    std::to_string(constructor_budget), std::to_string(semantic_check_budget),
                                    std::to_string(deterministic_seed)}, false);
}

std::string GenerationAttempt::canonical() const {
  return list("generation_attempt", {to_string(schema), to_string(status), to_string(failure_reason), candidate_id,
                                      statement_canonical, reason,
                                      canonical_values("facts", visible_fact_ids,
                                                       [](const auto& value) { return value; }),
                                      canonical_values("expressions", constructed_expressions,
                                                       [](const auto& value) { return value; }, false),
                                      target_restatement ? "target_restatement" : "not_target_restatement",
                                      intermediate_claim ? "intermediate_claim" : "not_intermediate_claim"}, false);
}

std::string GenerationRelevanceSlice::canonical() const {
  return list("relevance_slice", {std::to_string(full_theory_size),
                                   canonical_values("operators", operator_ids,
                                                    [](const auto& value) { return value; }),
                                   canonical_values("facts", fact_ids,
                                                    [](const auto& value) { return value; }),
                                   canonical_values("goals", goal_ids,
                                                    [](const auto& value) { return value; })}, false);
}

std::string GenerationMetrics::canonical() const {
  return list("generation_metrics", {std::to_string(generated_candidates), std::to_string(unique_conjectures),
                                      std::to_string(known_duplicates), std::to_string(known_equivalent),
                                      std::to_string(syntactic_variants), std::to_string(novelty_candidates),
                                      std::to_string(open_candidates), std::to_string(unsupported_candidates),
                                      std::to_string(exact_or_formal_verified), std::to_string(falsified_candidates),
                                      std::to_string(false_trusted_promotions),
                                      std::to_string(negative_control_violations),
                                      std::to_string(proof_obligations), std::to_string(raw_constructor_attempts),
                                      std::to_string(pre_generation_branches_avoided),
                                      std::to_string(quotient_reductions), std::to_string(budget_ended_cases),
                                      std::to_string(relative_exhaustion_cases), std::to_string(semantic_checks),
                                      std::to_string(unknown_decisions),
                                      std::to_string(target_restatements_rejected),
                                      std::to_string(multi_candidate_cases)}, false);
}

std::string ConjectureGenerationResult::canonical() const {
  return list("generation_result", {
      canonical_values("conjectures", generated_conjectures,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("auxiliary", generated_auxiliary_lemmas,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("rejected", rejected_generation_attempts,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("duplicates", duplicate_or_equivalent_candidates,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("unsupported", unsupported_candidates,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("obligations", proof_obligations,
                       [](const auto& value) { return value.canonical(); }),
      canonical_values("failures", failures,
                       [](const auto& value) { return value.canonical(); }),
      provenance.canonical(), relevance_slice.canonical(), metrics.canonical(), resources.canonical(),
      to_string(termination), generation_digest, pre_verification_candidate_digest, status_reason}, false);
}

}  // namespace opforge::research::v3
