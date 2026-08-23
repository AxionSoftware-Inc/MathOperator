#pragma once

#include "opforge/research/v3/model.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

struct ResearchProblem;

// Relation names are input data, not a discovery heuristic. A name is usable
// only when it is one of the explicit built-ins or is declared by the
// ResearchProblem contract. Everything else remains opaque.
enum class RelationContractKind {
  BuiltIn,
  ExplicitAlias,
  DeclaredTheoryRelation,
  Opaque
};

const char* to_string(RelationContractKind value);

struct RelationContract {
  std::string relation_name;
  std::string canonical_name;
  RelationContractKind kind{RelationContractKind::ExplicitAlias};
  std::vector<StableId> usable_rule_ids;
  std::string provenance;

  static RelationContract alias(std::string relation_name, std::string canonical_name,
                                std::string provenance = {});
  static RelationContract declared(std::string relation_name, std::string canonical_name,
                                   std::vector<StableId> usable_rule_ids,
                                   std::string provenance = {});

  void refresh_id();
  std::string canonical() const;
};

struct RelationResolution {
  RelationContractKind kind{RelationContractKind::Opaque};
  std::string requested_relation;
  std::string canonical_name;
  std::vector<StableId> usable_rule_ids;
  std::string reason;

  bool usable() const { return kind != RelationContractKind::Opaque; }
  std::string canonical() const;
};

RelationResolution resolve_relation(const ResearchProblem& problem, const std::string& relation_name);

// This comparison deliberately ignores semantic IDs, evidence and
// provenance, but never ignores context, regime, operands, side conditions,
// judgment kind, or an unresolved relation name.
bool judgments_equivalent_under_contract(const ResearchProblem& problem,
                                          const semantic::Judgment& left,
                                          const semantic::Judgment& right);

bool relation_contracts_valid(const ResearchProblem& problem, std::string* reason = nullptr);

}  // namespace opforge::research::v3
