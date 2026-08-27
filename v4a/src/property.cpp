#include "opforge/v4a/property.hpp"

#include <utility>

namespace opforge::v4a::property {
namespace {

std::string field(const std::string& name, const std::string& value) {
  return name + "=" + std::to_string(value.size()) + ":" + value + ";";
}

bool typed_operator(const algebra::TermPtr& subject) {
  if (!subject) return false;
  const auto type = algebra::infer_type(subject);
  return type.status == algebra::TypeStatus::Valid && type.type.is_operator();
}

bool requires_related_space(PropertyKind kind) {
  return kind == PropertyKind::Range || kind == PropertyKind::Kernel ||
         kind == PropertyKind::InvariantSubspace || kind == PropertyKind::Restriction;
}

}  // namespace

PropertyJudgment PropertyJudgment::premise(PropertyKind kind, algebra::TermPtr subject,
                                           PropertyStatus status, std::string evidence) {
  return {kind, status, PropertyProvenance::Premise, std::move(subject),
          std::nullopt, std::move(evidence), {}, {}};
}

PropertyJudgment PropertyJudgment::premise_on_space(
    PropertyKind kind, algebra::TermPtr subject, algebra::Type related_space,
    PropertyStatus status, std::string evidence) {
  return {kind, status, PropertyProvenance::Premise, std::move(subject),
          std::move(related_space), std::move(evidence), {}, {}};
}

PropertyJudgment PropertyJudgment::derived(PropertyKind kind, algebra::TermPtr subject,
                                           PropertyStatus status,
                                           std::string derivation_rule,
                                           std::vector<std::string> dependencies,
                                           std::string evidence) {
  return {kind, status, PropertyProvenance::Derived, std::move(subject),
          std::nullopt, std::move(evidence), std::move(derivation_rule),
          std::move(dependencies)};
}

PropertyJudgment PropertyJudgment::derived_on_space(
    PropertyKind kind, algebra::TermPtr subject, algebra::Type related_space,
    PropertyStatus status, std::string derivation_rule,
    std::vector<std::string> dependencies, std::string evidence) {
  return {kind, status, PropertyProvenance::Derived, std::move(subject),
          std::move(related_space), std::move(evidence), std::move(derivation_rule),
          std::move(dependencies)};
}

PropertyJudgment PropertyJudgment::evaluator_declaration(PropertyKind kind,
                                                          algebra::TermPtr subject,
                                                          PropertyStatus status,
                                                          std::string evidence) {
  return {kind, status, PropertyProvenance::EvaluatorDeclaration, std::move(subject),
          std::nullopt, std::move(evidence), {}, {}};
}

PropertyJudgment PropertyJudgment::evaluator_declaration_on_space(
    PropertyKind kind, algebra::TermPtr subject, algebra::Type related_space,
    PropertyStatus status, std::string evidence) {
  return {kind, status, PropertyProvenance::EvaluatorDeclaration, std::move(subject),
          std::move(related_space), std::move(evidence), {}, {}};
}

PropertyJudgment PropertyJudgment::unknown(PropertyKind kind, algebra::TermPtr subject,
                                           std::string evidence) {
  return {kind, PropertyStatus::Unknown, PropertyProvenance::Unknown, std::move(subject),
          std::nullopt, std::move(evidence), {}, {}};
}

PropertyJudgment PropertyJudgment::unknown_on_space(
    PropertyKind kind, algebra::TermPtr subject, algebra::Type related_space,
    std::string evidence) {
  return {kind, PropertyStatus::Unknown, PropertyProvenance::Unknown,
          std::move(subject), std::move(related_space), std::move(evidence), {}, {}};
}

bool PropertyJudgment::valid() const {
  if (!typed_operator(subject)) return false;
  if (requires_related_space(kind) &&
      (!related_space.has_value() || !related_space->is_space()))
    return false;
  switch (provenance) {
    case PropertyProvenance::Premise:
      return status != PropertyStatus::Unknown;
    case PropertyProvenance::Derived:
      return status != PropertyStatus::Unknown && !derivation_rule.empty();
    case PropertyProvenance::EvaluatorDeclaration:
      return !evidence.empty();
    case PropertyProvenance::Unknown:
      return status == PropertyStatus::Unknown && derivation_rule.empty() &&
             dependencies.empty();
  }
  return false;
}

bool PropertyJudgment::authoritative() const {
  return valid() && (provenance == PropertyProvenance::Premise ||
                     provenance == PropertyProvenance::Derived);
}

bool PropertyJudgment::usable_for_positive_reasoning() const {
  return authoritative() && status == PropertyStatus::Affirmed;
}

bool PropertyJudgment::usable_for_negative_reasoning() const {
  return authoritative() && status == PropertyStatus::Refuted;
}

std::string PropertyJudgment::canonical() const {
  std::string result = "property{";
  result += field("kind", to_string(kind));
  result += field("status", to_string(status));
  result += field("provenance", to_string(provenance));
  result += field("subject", subject ? subject->canonical() : "null");
  result += field("related_space",
                  related_space.has_value() ? related_space->canonical() : "none");
  result += field("evidence", evidence);
  result += field("rule", derivation_rule);
  result += "dependencies=" + std::to_string(dependencies.size()) + ":[";
  for (const auto& dependency : dependencies) result += field("item", dependency);
  result += "]}";
  return result;
}

const char* to_string(PropertyKind kind) {
  switch (kind) {
    case PropertyKind::Normal: return "normal";
    case PropertyKind::SelfAdjoint: return "self_adjoint";
    case PropertyKind::Positive: return "positive";
    case PropertyKind::Isometric: return "isometric";
    case PropertyKind::Unitary: return "unitary";
    case PropertyKind::Injective: return "injective";
    case PropertyKind::Surjective: return "surjective";
    case PropertyKind::Invertible: return "invertible";
    case PropertyKind::Bounded: return "bounded";
    case PropertyKind::Range: return "range";
    case PropertyKind::Kernel: return "kernel";
    case PropertyKind::InvariantSubspace: return "invariant_subspace";
    case PropertyKind::Restriction: return "restriction";
  }
  return "unknown";
}

const char* to_string(PropertyStatus status) {
  switch (status) {
    case PropertyStatus::Affirmed: return "affirmed";
    case PropertyStatus::Refuted: return "refuted";
    case PropertyStatus::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(PropertyProvenance provenance) {
  switch (provenance) {
    case PropertyProvenance::Premise: return "premise";
    case PropertyProvenance::Derived: return "derived";
    case PropertyProvenance::EvaluatorDeclaration: return "evaluator_declaration";
    case PropertyProvenance::Unknown: return "unknown";
  }
  return "unknown";
}

}  // namespace opforge::v4a::property
