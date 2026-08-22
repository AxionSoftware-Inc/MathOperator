#include "opforge/semantic/layer23.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/generation/layer21.hpp"
#include "opforge/semantic/layer23/semantic_index.hpp"

#include <algorithm>
#include <chrono>
#include <optional>
#include <sstream>
#include <tuple>
#include <utility>

namespace opforge::rich {
namespace {

std::string token(const std::string& value) { return std::to_string(value.size()) + ":" + value; }

std::string decode_named_canonical(std::string value) {
  for (int depth = 0; depth < 4 && value.rfind("type[", 0) == 0; ++depth) {
    const auto colon = value.find(':', 5);
    if (colon == std::string::npos) break;
    const auto length = static_cast<std::size_t>(std::stoul(value.substr(5, colon - 5)));
    const auto start = colon + 1;
    if (start + length > value.size() || (value.substr(start + length) != "6:args[]" && value.substr(start + length) != "6:args[]]")) break;
    value = value.substr(start, length);
  }
  return value;
}

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = false) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

template <typename T, typename F>
std::vector<std::string> canonical_values(const std::vector<T>& values, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  if (sort_values) std::sort(result.begin(), result.end());
  return result;
}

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

std::string expression_key(const RichExpressionPtr& expression) {
  return expression ? expression->canonical() : "null";
}

std::string domain_of(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return decode_named_canonical(type.arguments[0].value);
}

std::string codomain_of(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return decode_named_canonical(type.arguments[1].value);
}

TypeRef named_type(const std::string& value) { return TypeRef::named(value); }

TypeRef tensor_type(const TypeRef& left, const TypeRef& right) {
  return TypeRef::indexed("TensorProduct", {semantic::TypeArgument::literal(left.canonical()),
                                               semantic::TypeArgument::literal(right.canonical())});
}

TypeRef product_type(const TypeRef& left, const TypeRef& right) {
  return TypeRef::indexed("ProductSpace", {semantic::TypeArgument::literal(left.canonical()),
                                             semantic::TypeArgument::literal(right.canonical())});
}

TypeRef endpoint_from_encoded(const std::string& value) {
  return TypeRef::named(decode_named_canonical(value));
}

TypeRef normalize_operator_target(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return type;
  return TypeRef::operator_type(endpoint_from_encoded(type.arguments[0].value), endpoint_from_encoded(type.arguments[1].value));
}

bool trusted(RichFactKind kind) {
  return kind == RichFactKind::DeclaredPropertyFact || kind == RichFactKind::DerivedProperty;
}

bool has_constraint(const RichProblem& problem, const std::string& key) {
  return std::any_of(problem.constraints.begin(), problem.constraints.end(),
                     [&](const auto& item) { return item.key == key; });
}

const RichConstraint* find_constraint(const RichProblem& problem, const std::string& key) {
  const auto found = std::find_if(problem.constraints.begin(), problem.constraints.end(),
                                  [&](const auto& item) { return item.key == key; });
  return found == problem.constraints.end() ? nullptr : &*found;
}

RichExpressionPtr make_expression(RichExpression expression) {
  return std::make_shared<const RichExpression>(std::move(expression));
}

void add_property_fact(RichTheory& theory, const SemanticId& id, OperatorProperty property,
                       RichFactKind kind, const std::string& detail, const std::string& related = {}) {
  OperatorPropertyFact fact;
  fact.operator_id = id;
  fact.property = property;
  fact.related_operator = related;
  fact.fact_kind = kind;
  fact.provenance.entries.push_back({id, "layer23", "layer23-v2", detail});
  fact.refresh_id();
  theory.operator_properties.push_back(std::move(fact));
}

bool has_fact(const RichTheory& theory, const SemanticId& id, OperatorProperty property,
              std::vector<SemanticId>* chain = nullptr) {
  const auto facts = theory.facts_for(id, property);
  for (const auto* fact : facts) {
    if (!trusted(fact->fact_kind)) continue;
    if (chain) chain->push_back(fact->id);
    return true;
  }
  return false;
}

std::optional<SemanticId> dual_space_for(const RichTheory& theory, const SemanticId& space) {
  for (const auto& relation : theory.space_relations)
    if (relation.kind == SpaceRelationKind::DualOf && relation.left == space && trusted(relation.fact_kind)) return relation.right;
  return std::nullopt;
}

bool tensor_capable(const RichTheory& theory, const std::string& space) {
  const auto* declaration = theory.find_space(space);
  return declaration && (declaration->has(SpaceProperty::VectorSpace) || declaration->has(SpaceProperty::TensorProductSpace));
}

RichPropertyObservation observe_form(const RichExpressionPtr& candidate, const RichConstraint& requirement,
                                     const RichProblem& problem) {
  RichPropertyObservation observation;
  observation.key = requirement.key;
  const auto& visible = problem.visible_operands;
  const auto same = [](const RichExpressionPtr& left, const RichExpressionPtr& right) {
    return left && right && left->canonical() == right->canonical();
  };
  if (requirement.key == "restriction_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::Restriction && visible.size() == 1 &&
                         same(candidate->children.empty() ? nullptr : candidate->children.front(), visible.front()) &&
                         candidate->reference_id == requirement.value
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "explicit Restriction constructor form" : "candidate is not the requested restriction form";
    return observation;
  }
  if (requirement.key == "tensor_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::Tensor && visible.size() == 2 &&
                         candidate->children.size() == 2 && same(candidate->children[0], visible[0]) && same(candidate->children[1], visible[1])
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "explicit Tensor constructor form" : "candidate is not the requested tensor form";
    return observation;
  }
  if (requirement.key == "dual_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::DualMap && visible.size() == 1 &&
                         !candidate->children.empty() && same(candidate->children.front(), visible.front())
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "dual map remains distinct from adjoint" : "candidate is not a dual map";
    return observation;
  }
  if (requirement.key == "adjoint_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::Adjoint && visible.size() == 1 &&
                         !candidate->children.empty() && same(candidate->children.front(), visible.front())
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "explicit adjoint constructor form" : "candidate is not an adjoint";
    return observation;
  }
  if (requirement.key == "inverse_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::Inverse && visible.size() == 1 &&
                         !candidate->children.empty() && same(candidate->children.front(), visible.front())
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "explicit inverse candidate form" : "candidate is not an inverse candidate";
    return observation;
  }
  if (requirement.key == "composition_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::Composition && visible.size() == 2 &&
                         candidate->children.size() == 2 && same(candidate->children[0], visible[0]) && same(candidate->children[1], visible[1])
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "explicit composition constructor form" : "candidate is not the requested composition";
    return observation;
  }
  if (requirement.key == "product_form") {
    observation.status = candidate && candidate->kind == RichExpression::Kind::Product && visible.size() == 2 &&
                         candidate->children.size() == 2 && same(candidate->children[0], visible[0]) && same(candidate->children[1], visible[1])
                             ? RichStatus::Satisfied : RichStatus::Violated;
    observation.reason = observation.status == RichStatus::Satisfied ? "explicit Product constructor form" : "candidate is not the requested product form";
    return observation;
  }
  observation.status = RichStatus::Unsupported;
  observation.reason = "form constraint is outside the rich v2 fragment";
  return observation;
}

std::string family_for(const RichExpressionPtr& expression) {
  if (!expression) return "none";
  switch (expression->kind) {
    case RichExpression::Kind::Composition: return "composition";
    case RichExpression::Kind::Restriction: return "restriction";
    case RichExpression::Kind::Tensor: return "tensor";
    case RichExpression::Kind::DualMap: return "dual_map";
    case RichExpression::Kind::Adjoint: return "adjoint";
    case RichExpression::Kind::Product: return "product";
    case RichExpression::Kind::ScalarCombination: return "controlled_linear_combination";
    case RichExpression::Kind::Inverse: return "inverse";
    case RichExpression::Kind::OperatorReference: return "primitive";
  }
  return "unknown";
}

RichConstraint make_constraint(const std::string& key, const std::string& value = {},
                              RichConstraintStrength strength = RichConstraintStrength::Hard) {
  RichConstraint constraint;
  constraint.key = key;
  constraint.value = value;
  constraint.strength = strength;
  constraint.provenance.entries.push_back({"layer23-fixture", "benchmark", "layer23-v2", key});
  constraint.refresh_id();
  return constraint;
}

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

RichSpace make_space(const std::string& id, std::initializer_list<SpaceProperty> properties, int dimension = -1) {
  RichSpace space;
  space.id = id;
  space.name = id;
  space.dimension = dimension;
  space.explicitly_declared = true;
  space.properties.insert(properties.begin(), properties.end());
  space.refresh_id();
  return space;
}

void add_semantic_operator(RichTheory& theory, const std::string& id, const std::string& domain,
                           const std::string& codomain, bool linear = false) {
  semantic::OperatorDeclaration operation;
  operation.id = id;
  operation.name = id;
  operation.domain = TypeRef::named(domain);
  operation.codomain = TypeRef::named(codomain);
  operation.provenance = "layer23-controlled-fixture";
  theory.semantic_theory.add_operator(std::move(operation));
  if (linear) add_property_fact(theory, id, OperatorProperty::Linear, RichFactKind::DeclaredPropertyFact,
                                "explicit fixture property");
}

RichTheory controlled_theory(const std::vector<RichSpace>& spaces,
                             const std::vector<std::tuple<std::string, std::string, std::string, bool>>& operators) {
  RichTheory theory;
  theory.semantic_theory.version = "layer23-controlled-v2";
  theory.semantic_theory.provenance = "layer23-controlled-fixture";
  for (auto space : spaces) theory.add_space(std::move(space));
  for (const auto& [id, domain, codomain, linear] : operators) add_semantic_operator(theory, id, domain, codomain, linear);
  theory.semantic_theory.refresh_id();
  theory.refresh_metrics();
  theory.refresh_id();
  return theory;
}

RichProblem problem_for(const TypeRef& target, std::vector<RichExpressionPtr> visible,
                        std::vector<RichConstraint> constraints) {
  RichProblem problem;
  problem.target_type = normalize_operator_target(target);
  problem.visible_operands = std::move(visible);
  problem.constraints = std::move(constraints);
  problem.context = empty_context();
  problem.regime = problem.context.active_regime;
  return problem;
}

RichStatus property_status(const RichTheory& theory, const RichExpressionPtr& expression,
                           OperatorProperty property, std::vector<SemanticId>* chain = nullptr) {
  if (!expression) return RichStatus::Violated;
  if (expression->kind == RichExpression::Kind::OperatorReference) {
    return has_fact(theory, expression->reference_id, property, chain) ? RichStatus::Satisfied : RichStatus::Unknown;
  }
  if ((expression->kind == RichExpression::Kind::Composition || expression->kind == RichExpression::Kind::Tensor ||
       expression->kind == RichExpression::Kind::Product) && expression->children.size() == 2) {
    const auto left = property_status(theory, expression->children[0], property, chain);
    const auto right = property_status(theory, expression->children[1], property, chain);
    const bool composition_rule = expression->kind == RichExpression::Kind::Composition;
    const bool supported = property == OperatorProperty::Linear ||
                           (composition_rule && (property == OperatorProperty::Bounded || property == OperatorProperty::Continuous ||
                                                 property == OperatorProperty::Invertible));
    if (!supported) return RichStatus::Unknown;
    if (left == RichStatus::Satisfied && right == RichStatus::Satisfied) {
      if (chain) chain->push_back("rule.layer23." + std::string(composition_rule ? "composition" : "product-like") + "." + to_string(property));
      return RichStatus::Satisfied;
    }
    if (left == RichStatus::Violated || right == RichStatus::Violated) return RichStatus::Violated;
    return RichStatus::Unknown;
  }
  if (expression->kind == RichExpression::Kind::Restriction && expression->children.size() == 1) {
    const auto child = property_status(theory, expression->children.front(), property, chain);
    const auto child_type = type_check(expression->children.front(), theory);
    const auto domain = domain_of(child_type.type);
    if (property != OperatorProperty::Linear) return RichStatus::Unknown;
    if (child == RichStatus::Satisfied && theory.has_space_relation(SpaceRelationKind::Inclusion, expression->reference_id, domain)) {
      if (chain) chain->push_back("rule.layer23.restriction." + std::string(to_string(property)));
      return RichStatus::Satisfied;
    }
    return child == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown;
  }
  if (expression->kind == RichExpression::Kind::DualMap && expression->children.size() == 1) {
    const auto child = property_status(theory, expression->children.front(), property, chain);
    const auto child_type = type_check(expression->children.front(), theory);
    const auto domain = domain_of(child_type.type);
    const auto codomain = codomain_of(child_type.type);
    if (property != OperatorProperty::Linear) return RichStatus::Unknown;
    if (child == RichStatus::Satisfied && dual_space_for(theory, domain) && dual_space_for(theory, codomain)) {
      if (chain) chain->push_back("rule.layer23.dual-map." + std::string(to_string(property)));
      return RichStatus::Satisfied;
    }
    return child == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown;
  }
  if (expression->kind == RichExpression::Kind::Adjoint && expression->children.size() == 1) {
    const auto child = property_status(theory, expression->children.front(), property, chain);
    const auto child_type = type_check(expression->children.front(), theory);
    const auto* domain_space = theory.find_space(domain_of(child_type.type));
    const auto* codomain_space = theory.find_space(codomain_of(child_type.type));
    if (property != OperatorProperty::Linear && property != OperatorProperty::Invertible) return RichStatus::Unknown;
    if (child == RichStatus::Satisfied && domain_space && codomain_space &&
        domain_space->has(SpaceProperty::InnerProductSpace) && codomain_space->has(SpaceProperty::InnerProductSpace)) {
      if (chain) chain->push_back("rule.layer23.adjoint." + std::string(to_string(property)));
      return RichStatus::Satisfied;
    }
    return child == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown;
  }
  if (expression->kind == RichExpression::Kind::Inverse && expression->children.size() == 1) {
    const auto child_invertible = property_status(theory, expression->children.front(), OperatorProperty::Invertible, chain);
    const auto child_linear = property_status(theory, expression->children.front(), OperatorProperty::Linear, chain);
    if (property == OperatorProperty::Invertible && child_invertible == RichStatus::Satisfied) {
      if (chain) chain->push_back("rule.layer23.inverse.invertible");
      return RichStatus::Satisfied;
    }
    if (property == OperatorProperty::Linear && child_invertible == RichStatus::Satisfied && child_linear == RichStatus::Satisfied) {
      if (chain) chain->push_back("rule.layer23.inverse.linear");
      return RichStatus::Satisfied;
    }
    return child_invertible == RichStatus::Violated || child_linear == RichStatus::Violated ? RichStatus::Violated : RichStatus::Unknown;
  }
  return RichStatus::Unknown;
}

bool has_relation(const RichTheory& theory, SpaceRelationKind kind, const std::string& left, const std::string& right) {
  return theory.has_space_relation(kind, left, right);
}

void add_obligation(RichCandidate& candidate, const std::string& predicate, RichStatus status, const std::string& reason) {
  RichProofObligation obligation;
  obligation.predicate = predicate;
  obligation.status = status;
  obligation.reason = reason;
  obligation.provenance.entries.push_back({candidate.id, "layer23-constructor", "layer23-v2", predicate});
  obligation.refresh_id();
  candidate.obligations.push_back(std::move(obligation));
}

}  // namespace


#include "layer23/model.inc"
#include "layer23/atlas_adapter.inc"
#include "layer23/constructors.inc"
#include "layer23/engine.inc"
#include "layer23/benchmark_fixtures.inc"
#include "layer23/benchmark_report.inc"

}  // namespace opforge::rich
