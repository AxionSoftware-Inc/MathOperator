#include "opforge/semantic/rich_to_reasoning.hpp"

#include <algorithm>
#include <sstream>
#include <string_view>
#include <utility>

namespace opforge::rich {
namespace {

using semantic::Constraint;
using semantic::ConstraintKind;
using semantic::ConstraintRelation;
using semantic::EpistemicStatus;
using semantic::ExpressionPtr;
using semantic::Expression;
using semantic::Judgment;
using semantic::JudgmentKind;
using semantic::Provenance;
using semantic::ProvenanceEntry;
using semantic::SpaceDeclaration;
using semantic::SymbolDeclaration;
using semantic::TypeCheckStatus;

std::string list(std::string_view tag, const std::vector<std::string>& values) {
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << value.size() << ":" << value;
  out << "]";
  return out.str();
}

bool same_regime(const semantic::ValidityRegime& left, const semantic::ValidityRegime& right) {
  return left.canonical() == right.canonical();
}

void add_provenance(Provenance& provenance, const std::string& source_id,
                    const std::string& source_kind, const std::string& version,
                    const std::string& detail) {
  provenance.entries.push_back({source_id, source_kind, version, detail});
}

std::string space_property_payload(const RichSpace& space) {
  return space.canonical();
}

EpistemicStatus fact_status(RichFactKind kind) {
  if (kind == RichFactKind::DerivedProperty) return EpistemicStatus::StructuralDerivation;
  if (kind == RichFactKind::DeclaredPropertyFact) return EpistemicStatus::Observation;
  return EpistemicStatus::Unresolved;
}

bool add_space_metadata(semantic::Theory& theory, const RichSpace& space,
                        const semantic::Context& context,
                        const semantic::ValidityRegime& regime,
                        std::size_t& preserved) {
  SpaceDeclaration declaration;
  declaration.id = space.id;
  declaration.name = space.name;
  declaration.dimension = space.dimension;
  declaration.grade = space.grade;
  if (const auto* existing = theory.find_space(space.id)) {
    if (existing->canonical() != declaration.canonical()) return false;
  } else {
    theory.add_space(declaration);
  }

  SymbolDeclaration symbol;
  symbol.id = space.id;
  symbol.name = space.name;
  symbol.type = semantic::TypeRef::named("Space");
  if (const auto* existing = theory.find_symbol(space.id)) {
    if (existing->canonical() != symbol.canonical()) return false;
  } else {
    theory.add_symbol(symbol);
  }

  if (space.properties.empty() && space.scalar.kind == ScalarDescriptor::Kind::Unknown &&
      space.dimension < 0 && space.grade < 0 && space.provenance.empty()) {
    return true;
  }

  Judgment metadata;
  metadata.kind = JudgmentKind::GenericRelation;
  metadata.context_id = context.id;
  metadata.regime = regime;
  metadata.relation_name = "rich.space.metadata";
  metadata.operands = {Expression::symbol(space.id, semantic::TypeRef::named("Space"))};
  metadata.legacy_payload = space_property_payload(space);
  metadata.status = space.explicitly_declared ? EpistemicStatus::Observation : EpistemicStatus::StructuralCandidate;
  add_provenance(metadata.provenance, space.id, "rich-space", theory.version,
                 "metadata preserved without promoting a new rule");
  metadata.refresh_id();
  theory.add_fact(std::move(metadata));
  ++preserved;
  return true;
}

bool add_space_relation(semantic::Theory& theory, const SpaceRelation& relation,
                        const semantic::Context& context,
                        const semantic::ValidityRegime& regime) {
  for (const auto& id : {relation.left, relation.right}) {
    if (id.empty()) return false;
    if (!theory.find_symbol(id)) {
      SymbolDeclaration symbol;
      symbol.id = id;
      symbol.name = id;
      symbol.type = semantic::TypeRef::named("Space");
      theory.add_symbol(std::move(symbol));
    }
  }
  Judgment fact;
  fact.kind = JudgmentKind::GenericRelation;
  fact.context_id = context.id;
  fact.regime = regime;
  fact.relation_name = std::string("rich.space.relation.") + to_string(relation.kind);
  fact.operands = {Expression::symbol(relation.left, semantic::TypeRef::named("Space")),
                   Expression::symbol(relation.right, semantic::TypeRef::named("Space"))};
  fact.legacy_payload = relation.condition;
  fact.status = fact_status(relation.fact_kind);
  fact.provenance = relation.provenance;
  fact.refresh_id();
  theory.add_fact(std::move(fact));
  return true;
}

bool translate_expression(const RichExpressionPtr& source, const semantic::Theory& theory,
                           const semantic::Context& context, ExpressionPtr& result,
                           std::string& reason) {
  if (!source) {
    reason = "null Rich expression";
    return false;
  }
  switch (source->kind) {
    case RichExpression::Kind::OperatorReference:
      if (!theory.find_operator(source->reference_id)) {
        reason = "Rich operator reference is absent from the semantic theory: " + source->reference_id;
        return false;
      }
      result = Expression::operator_reference(source->reference_id);
      break;
    case RichExpression::Kind::Composition: {
      if (source->children.size() != 2) {
        reason = "composition must have exactly two children";
        return false;
      }
      ExpressionPtr outer;
      ExpressionPtr inner;
      if (!translate_expression(source->children[0], theory, context, outer, reason) ||
          !translate_expression(source->children[1], theory, context, inner, reason)) return false;
      result = Expression::composition(std::move(outer), std::move(inner));
      break;
    }
    case RichExpression::Kind::Adjoint: {
      if (source->children.size() != 1) {
        reason = "adjoint must have exactly one child";
        return false;
      }
      ExpressionPtr child;
      if (!translate_expression(source->children[0], theory, context, child, reason)) return false;
      result = Expression::adjoint(std::move(child));
      break;
    }
    case RichExpression::Kind::Inverse: {
      if (source->children.size() != 1) {
        reason = "inverse must have exactly one child";
        return false;
      }
      ExpressionPtr child;
      if (!translate_expression(source->children[0], theory, context, child, reason)) return false;
      result = Expression::inverse_candidate(std::move(child), "RICH_INVERSE");
      break;
    }
    case RichExpression::Kind::ScalarCombination: {
      if (source->children.size() != 1 || source->scalar.empty()) {
        reason = "scalar combination is missing its scalar or child";
        return false;
      }
      ExpressionPtr child;
      if (!translate_expression(source->children[0], theory, context, child, reason)) return false;
      result = Expression::scalar_multiplication(source->scalar, std::move(child));
      break;
    }
    case RichExpression::Kind::Restriction:
      reason = "Rich restriction has no faithful reasoning expression constructor";
      return false;
    case RichExpression::Kind::Tensor:
      reason = "Rich tensor has no faithful reasoning expression constructor";
      return false;
    case RichExpression::Kind::DualMap:
      reason = "Rich dual map has no faithful reasoning expression constructor";
      return false;
    case RichExpression::Kind::Product:
      reason = "Rich product has no faithful reasoning expression constructor";
      return false;
  }

  if (!source->declared_type.is_unknown()) {
    const auto checked = semantic::type_check(result, theory, context);
    if (checked.status == TypeCheckStatus::Unknown) {
      reason = "Rich declared type cannot be checked in the reasoning subset";
      return false;
    }
    if (checked.status != TypeCheckStatus::Valid || checked.type != source->declared_type) {
      reason = "Rich declared type disagrees with the translated reasoning expression";
      return false;
    }
  }
  return true;
}

}  // namespace

const char* to_string(TranslationStatus status) {
  switch (status) {
    case TranslationStatus::Translated: return "TRANSLATED";
    case TranslationStatus::Unsupported: return "ADAPTER_UNSUPPORTED";
    case TranslationStatus::Unknown: return "ADAPTER_UNKNOWN";
  }
  return "ADAPTER_UNKNOWN";
}

std::string TranslationResult::canonical() const {
  return list("rich_to_reasoning_result", {
      to_string(status), problem.canonical(), reason,
      list("notes", notes), std::to_string(translated_visible_operands),
      std::to_string(preserved_rich_facts), std::to_string(preserved_rich_relations),
      std::to_string(preserved_rich_space_metadata)});
}

TranslationResult RichToReasoningAdapter::translate(const RichToReasoningRequest& request) const {
  TranslationResult result;
  if (request.theory.semantic_theory.id.empty() || request.theory.semantic_theory.version.empty()) {
    result.status = TranslationStatus::Unknown;
    result.reason = "Rich semantic theory identity/version is missing";
    return result;
  }
  if (request.problem.context.id.empty() || request.problem.regime.id.empty() || request.target.context_id.empty()) {
    result.status = TranslationStatus::Unknown;
    result.reason = "Rich context, validity regime, or target identity is missing";
    return result;
  }
  if (request.target.context_id != request.problem.context.id) {
    result.status = TranslationStatus::Unsupported;
    result.reason = "target context does not match the Rich problem context";
    return result;
  }
  if (!same_regime(request.problem.context.active_regime, request.problem.regime) ||
      !same_regime(request.target.regime, request.problem.regime)) {
    result.status = TranslationStatus::Unsupported;
    result.reason = "Rich problem, context, and target validity regimes do not agree";
    return result;
  }
  if (!request.scope.quotient_scope.theory_id.empty() &&
      request.scope.quotient_scope.theory_id != request.theory.semantic_theory.id) {
    result.status = TranslationStatus::Unsupported;
    result.reason = "search scope points at a different source theory";
    return result;
  }
  if (!request.scope.quotient_scope.context_id.empty() &&
      request.scope.quotient_scope.context_id != request.problem.context.id) {
    result.status = TranslationStatus::Unsupported;
    result.reason = "search scope points at a different context";
    return result;
  }
  if (!request.scope.quotient_scope.regime.id.empty() &&
      !same_regime(request.scope.quotient_scope.regime, request.problem.regime)) {
    result.status = TranslationStatus::Unsupported;
    result.reason = "search scope points at a different validity regime";
    return result;
  }
  if (!request.theory.rule_schemas.empty()) {
    result.status = TranslationStatus::Unsupported;
    result.reason = "Rich rule schemas have no faithful GoalRule translation in this bridge";
    return result;
  }

  result.problem.theory = request.theory.as_semantic_theory();
  result.problem.context = request.problem.context;
  result.problem.target = request.target;
  result.problem.scope = request.scope;

  for (const auto& [_, space] : request.theory.spaces) {
    if (!add_space_metadata(result.problem.theory, space, result.problem.context,
                            request.problem.regime, result.preserved_rich_space_metadata)) {
      result.status = TranslationStatus::Unsupported;
      result.reason = "Rich space metadata conflicts with the semantic theory";
      return result;
    }
  }
  for (const auto& relation : request.theory.space_relations) {
    if (!add_space_relation(result.problem.theory, relation, result.problem.context,
                            request.problem.regime)) {
      result.status = TranslationStatus::Unsupported;
      result.reason = "Rich space relation cannot be represented conservatively";
      return result;
    }
    ++result.preserved_rich_relations;
  }
  result.preserved_rich_facts = request.theory.operator_properties.size();

  for (const auto& constraint : request.problem.constraints) {
    Constraint translated;
    translated.kind = ConstraintKind::Generic;
    translated.relation = ConstraintRelation::Unknown;
    translated.key = constraint.key;
    translated.value = constraint.value;
    result.problem.target.side_conditions.push_back(std::move(translated));
  }
  if (!request.problem.constraints.empty()) {
    result.notes.push_back("Rich problem constraints retained as conservative unknown side conditions");
  }

  for (const auto& operand : request.problem.visible_operands) {
    ExpressionPtr translated;
    std::string reason;
    if (!translate_expression(operand, result.problem.theory, result.problem.context, translated, reason)) {
      result.status = reason.find("no faithful") != std::string::npos ? TranslationStatus::Unsupported
                                                                       : TranslationStatus::Unknown;
      result.reason = "visible Rich operand: " + reason;
      return result;
    }
    search::Construction seed;
    seed.grammar_rule = "rich.visible_operand";
    seed.depth = 1;
    seed.ordinal = result.translated_visible_operands++;
    seed.expression = std::move(translated);
    seed.refresh_id();
    result.problem.forward_seed_constructions.push_back(std::move(seed));
  }

  result.problem.theory.refresh_id();
  result.problem.scope.quotient_scope.theory_id = result.problem.theory.id;
  result.problem.scope.quotient_scope.theory_version = result.problem.theory.version;
  result.problem.scope.quotient_scope.context_id = result.problem.context.id;
  result.problem.scope.quotient_scope.regime = result.problem.context.active_regime;
  result.problem.scope.refresh_id();
  result.problem.target.refresh_id();
  result.status = TranslationStatus::Translated;
  result.reason = "shared Rich structural subset translated without search or rule synthesis";
  return result;
}

std::string rich_to_reasoning_adapter_version() {
  return "rich-to-reasoning-bridge-v1";
}

std::string rich_to_reasoning_adapter_digest() {
  return semantic::deterministic_id(
      "rich-to-reasoning-adapter",
      "rich-to-reasoning-bridge-v1|operator-reference|composition|adjoint|inverse|scalar-combination|"
      "typed-theory-context-regime-target-scope|unknown-side-conditions|no-rule-synthesis");
}

}  // namespace opforge::rich
