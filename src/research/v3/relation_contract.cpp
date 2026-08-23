#include "opforge/research/v3/relation_contract.hpp"

#include "opforge/research/v3/problem.hpp"

#include <algorithm>
#include <array>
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
std::string values(std::string tag, const std::vector<T>& input, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(input.size());
  for (const auto& item : input) result.push_back(function(item));
  return list(std::move(tag), std::move(result), sort_values);
}

bool builtin_relation(const std::string& relation) {
  // This is an intentionally closed, reviewable vocabulary. It is not a
  // prefix/fuzzy matcher and does not contain benchmark case identifiers.
  static constexpr std::array<const char*, 12> names = {
      "adjoint_defined", "commutes_with", "composable", "counterexample_for", "defined", "definedness",
      "generalizes", "indexed_graded_compatible", "invertible", "inverse_defined",
      "linear", "preserves"};
  return std::find(names.begin(), names.end(), relation) != names.end();
}

bool rule_declares_relation(const semantic::Theory& theory, const StableId& rule_id,
                            const std::string& canonical_name) {
  const auto rule = std::find_if(theory.rewrite_rules.begin(), theory.rewrite_rules.end(),
                                 [&](const auto& item) { return item.id == rule_id; });
  return rule != theory.rewrite_rules.end() && rule->judgment.relation_name == canonical_name;
}

bool same_shape(const semantic::Judgment& left, const semantic::Judgment& right) {
  return left.kind == right.kind && left.context_id == right.context_id &&
         left.regime.canonical() == right.regime.canonical() &&
         left.operands.size() == right.operands.size() &&
         std::equal(left.operands.begin(), left.operands.end(), right.operands.begin(),
                    [](const auto& a, const auto& b) {
                      return (a ? a->canonical() : "none") == (b ? b->canonical() : "none");
                    }) &&
         values("side_conditions", left.side_conditions,
                [](const auto& value) { return value.canonical(); }) ==
             values("side_conditions", right.side_conditions,
                    [](const auto& value) { return value.canonical(); });
}

}  // namespace

const char* to_string(RelationContractKind value) {
  switch (value) {
    case RelationContractKind::BuiltIn: return "built_in";
    case RelationContractKind::ExplicitAlias: return "explicit_alias";
    case RelationContractKind::DeclaredTheoryRelation: return "declared_theory_relation";
    case RelationContractKind::Opaque: return "opaque";
  }
  return "opaque";
}

RelationContract RelationContract::alias(std::string relation_name, std::string canonical_name,
                                         std::string provenance) {
  RelationContract result;
  result.relation_name = std::move(relation_name);
  result.canonical_name = std::move(canonical_name);
  result.kind = RelationContractKind::ExplicitAlias;
  result.provenance = std::move(provenance);
  result.refresh_id();
  return result;
}

RelationContract RelationContract::declared(std::string relation_name, std::string canonical_name,
                                            std::vector<StableId> usable_rule_ids,
                                            std::string provenance) {
  RelationContract result;
  result.relation_name = std::move(relation_name);
  result.canonical_name = std::move(canonical_name);
  result.kind = RelationContractKind::DeclaredTheoryRelation;
  result.usable_rule_ids = std::move(usable_rule_ids);
  result.provenance = std::move(provenance);
  result.refresh_id();
  return result;
}

void RelationContract::refresh_id() {}

std::string RelationContract::canonical() const {
  return list("relation_contract", {relation_name, canonical_name, to_string(kind),
                                     values("rules", usable_rule_ids,
                                            [](const auto& value) { return value; }),
                                     provenance}, false);
}

std::string RelationResolution::canonical() const {
  return list("relation_resolution", {to_string(kind), requested_relation, canonical_name,
                                       values("rules", usable_rule_ids,
                                              [](const auto& value) { return value; }),
                                       reason}, false);
}

RelationResolution resolve_relation(const ResearchProblem& problem, const std::string& relation_name) {
  RelationResolution result;
  result.requested_relation = relation_name;
  if (builtin_relation(relation_name)) {
    result.kind = RelationContractKind::BuiltIn;
    result.canonical_name = relation_name;
    result.reason = "explicit built-in relation contract";
    return result;
  }

  const auto contract = std::find_if(problem.relation_contracts.begin(), problem.relation_contracts.end(),
                                      [&](const auto& item) { return item.relation_name == relation_name; });
  if (contract == problem.relation_contracts.end()) {
    result.reason = "relation is opaque: no built-in or explicit ResearchProblem contract";
    return result;
  }
  if (contract->canonical_name.empty()) {
    result.reason = "relation contract has no canonical relation";
    return result;
  }
  if (contract->kind == RelationContractKind::DeclaredTheoryRelation) {
    const bool rules_valid = !contract->usable_rule_ids.empty() &&
                             std::all_of(contract->usable_rule_ids.begin(), contract->usable_rule_ids.end(),
                                         [&](const auto& id) {
                                           return rule_declares_relation(problem.theory, id,
                                                                         contract->canonical_name);
                                         });
    if (!rules_valid) {
      result.reason = "declared relation has no usable matching theory rules";
      return result;
    }
    result.kind = RelationContractKind::DeclaredTheoryRelation;
    result.usable_rule_ids = contract->usable_rule_ids;
  } else if (contract->kind == RelationContractKind::ExplicitAlias &&
             builtin_relation(contract->canonical_name)) {
    result.kind = RelationContractKind::ExplicitAlias;
  } else {
    result.reason = "relation contract canonical target is not explicitly supported";
    return result;
  }
  result.canonical_name = contract->canonical_name;
  result.reason = "explicit ResearchProblem relation contract";
  return result;
}

bool judgments_equivalent_under_contract(const ResearchProblem& problem,
                                          const semantic::Judgment& left,
                                          const semantic::Judgment& right) {
  if (!same_shape(left, right)) return false;
  const auto left_relation = resolve_relation(problem, left.relation_name);
  const auto right_relation = resolve_relation(problem, right.relation_name);
  return left_relation.usable() && right_relation.usable() &&
         left_relation.canonical_name == right_relation.canonical_name &&
         left.rewrite_direction == right.rewrite_direction;
}

bool relation_contracts_valid(const ResearchProblem& problem, std::string* reason) {
  for (const auto& contract : problem.relation_contracts) {
    if (contract.relation_name.empty() || contract.canonical_name.empty()) {
      if (reason) *reason = "relation contracts require source and canonical names";
      return false;
    }
    if (contract.kind == RelationContractKind::ExplicitAlias &&
        !builtin_relation(contract.canonical_name)) {
      if (reason) *reason = "explicit aliases must target a supported built-in relation";
      return false;
    }
    if (contract.kind == RelationContractKind::DeclaredTheoryRelation) {
      if (contract.usable_rule_ids.empty() ||
          !std::all_of(contract.usable_rule_ids.begin(), contract.usable_rule_ids.end(),
                       [&](const auto& id) { return rule_declares_relation(problem.theory, id,
                                                                            contract.canonical_name); })) {
        if (reason) *reason = "declared relation contract contains unusable rule IDs";
        return false;
      }
    }
  }
  if (reason) reason->clear();
  return true;
}

}  // namespace opforge::research::v3
