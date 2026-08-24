#pragma once

#include "opforge/research/v3/model.hpp"
#include "opforge/research/v3/goal_dependency.hpp"
#include "opforge/research/v3/relation_contract.hpp"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace opforge::research::v3 {

struct ResearchQuestion {
  ResearchQuestionKind kind{ResearchQuestionKind::OpenEnded};
  std::optional<semantic::Judgment> target_judgment;
  std::string subject;
  std::string relation;
  std::vector<std::string> requested_objects;

  std::string canonical() const;
};

struct ResearchScope {
  std::vector<std::string> theory_slices;
  std::vector<std::string> allowed_constructor_families;
  std::vector<std::string> bounds;
  ResourceBudget resources;

  std::string canonical() const;
};

struct ResearchPolicy {
  bool deterministic{true};
  bool allow_numeric_guidance{false};
  bool allow_runtime_llm{false};
  bool allow_automatic_trust_promotion{false};
  bool allow_unrestricted_linear_combinations{false};
  // The evidence-preserving closure pipeline is an explicit generic
  // capability switch. Keeping the default
  // disabled preserves the historical V3.1-V3.8R execution contract while
  // allowing a caller to opt into the evidence-preserving closure pipeline.
  bool enable_evidence_preserving_closure{false};
  std::string selection_policy{"structural-only-placeholder"};

  std::string canonical() const;
};

// This separates facts that may be used from propositions that remain open or
// explicitly forbidden.  The model is data only; it does not infer trust.
struct ResearchKnowledge {
  std::vector<semantic::Judgment> axioms;
  std::vector<semantic::Judgment> trusted_facts;
  std::vector<semantic::Judgment> derived_trusted_facts;
  std::vector<semantic::ProofObligation> open_obligations;
  std::vector<semantic::Judgment> unresolved_propositions;
  std::vector<semantic::Judgment> forbidden_assumptions;
  // Explicit typed edges only.  Ordinary co-visible facts are never inferred
  // to be prerequisites merely because they occur in the same problem.
  std::vector<GoalDependencyDeclaration> goal_dependencies;

  std::string canonical() const;
};

struct ResearchProblem {
  StableId stable_id;
  semantic::Theory theory;
  semantic::Context context;
  ResearchQuestion question;
  ResearchScope scope;
  ResearchPolicy policy;
  std::vector<RelationContract> relation_contracts;
  ResearchKnowledge knowledge;
  ResearchMetadata metadata;

  void refresh_id();
  std::string canonical() const;
  std::string serialize() const { return canonical(); }
  bool valid(std::string* reason = nullptr) const;
};

// A branch identity must survive state-ID changes caused by recording
// evidence, candidates, and consumers.  It is intentionally derived from the
// declared problem, never from an evaluator or target-specific label.
inline StableId evidence_preserving_branch_scope(const ResearchProblem& problem) {
  return semantic::deterministic_id("evidence-preserving-research-branch-v1", problem.stable_id);
}

}  // namespace opforge::research::v3
