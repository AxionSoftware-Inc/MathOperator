#pragma once

#include "opforge/research/v3/model.hpp"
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

}  // namespace opforge::research::v3
