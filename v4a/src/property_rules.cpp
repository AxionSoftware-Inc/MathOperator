#include "opforge/v4a/property_rules.hpp"

#include <set>
#include <string>
#include <utility>

namespace opforge::v4a::property_rules {
namespace {

using algebra::Term;
using algebra::TermKind;
using algebra::TermPtr;
using property::PropertyJudgment;
using property::PropertyKind;
using property::PropertyStatus;
using proof::Equality;
using proof::FactKind;
using proof::ProofContext;

bool same_term(const TermPtr& left, const TermPtr& right) {
  return left && right && left->canonical() == right->canonical();
}

bool composition_parts(const TermPtr& term, TermPtr& left, TermPtr& right) {
  if (!term || term->kind() != TermKind::Composition || term->operands().size() != 2)
    return false;
  left = term->operands()[0];
  right = term->operands()[1];
  return left && right;
}

bool is_typed_operator(const TermPtr& subject) {
  if (!subject) return false;
  const auto type = algebra::infer_type(subject);
  return type.status == algebra::TypeStatus::Valid && type.type.is_operator();
}

bool is_endomorphism(const TermPtr& subject) {
  if (!is_typed_operator(subject)) return false;
  const auto type = algebra::infer_type(subject).type;
  return type.domain() == type.codomain();
}

bool identity_on(const TermPtr& term, const algebra::Type& space,
                const std::string& scalar_field) {
  if (!term || term->kind() != TermKind::Identity) return false;
  const auto type = algebra::infer_type(term);
  return type.status == algebra::TypeStatus::Valid && type.type.is_operator() &&
         type.type.domain() == space && type.type.codomain() == space &&
         type.type.scalar_field() == scalar_field;
}

bool normal_relation(const Equality& equality, TermPtr& value) {
  auto inspect = [&](const TermPtr& left, const TermPtr& right) {
    TermPtr left_outer;
    TermPtr left_inner;
    TermPtr right_outer;
    TermPtr right_inner;
    if (!composition_parts(left, left_outer, left_inner) ||
        !composition_parts(right, right_outer, right_inner) ||
        left_outer->kind() != TermKind::Adjoint ||
        right_inner->kind() != TermKind::Adjoint ||
        left_outer->operands().size() != 1 || right_inner->operands().size() != 1)
      return false;
    if (!same_term(left_outer->operands()[0], right_outer) ||
        !same_term(left_inner, right_inner->operands()[0]))
      return false;
    value = left_inner;
    return same_term(value, right_outer);
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool self_adjoint_relation(const Equality& equality, TermPtr& value) {
  auto inspect = [&](const TermPtr& left, const TermPtr& right) {
    if (!left || left->kind() != TermKind::Adjoint || left->operands().size() != 1)
      return false;
    if (!same_term(left->operands()[0], right)) return false;
    value = right;
    return true;
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool isometric_relation(const Equality& equality, TermPtr& value) {
  auto inspect = [&](const TermPtr& product, const TermPtr& identity) {
    TermPtr first;
    TermPtr second;
    if (!composition_parts(product, first, second) || first->kind() != TermKind::Adjoint ||
        first->operands().size() != 1 || !same_term(first->operands()[0], second))
      return false;
    const auto type = algebra::infer_type(second);
    if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
        !identity_on(identity, type.type.domain(), type.type.scalar_field()))
      return false;
    value = second;
    return true;
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool coisometric_relation(const Equality& equality, TermPtr& value) {
  auto inspect = [&](const TermPtr& product, const TermPtr& identity) {
    TermPtr first;
    TermPtr second;
    if (!composition_parts(product, first, second) || second->kind() != TermKind::Adjoint ||
        second->operands().size() != 1 || !same_term(second->operands()[0], first))
      return false;
    const auto type = algebra::infer_type(first);
    if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
        !identity_on(identity, type.type.codomain(), type.type.scalar_field()))
      return false;
    value = first;
    return true;
  };
  // The product A A* is the symmetric counterpart of the isometry relation
  // A* A = I, so the adjoint is the second composition factor.
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool idempotent_relation(const Equality& equality, TermPtr& value) {
  auto inspect = [&](const TermPtr& square, const TermPtr& other) {
    TermPtr left;
    TermPtr right;
    if (!composition_parts(square, left, right) || !same_term(left, right) ||
        !same_term(left, other))
      return false;
    value = left;
    return true;
  };
  return inspect(equality.left, equality.right) || inspect(equality.right, equality.left);
}

bool commutation_relation(const Equality& equality, TermPtr& left, TermPtr& right) {
  TermPtr left_outer;
  TermPtr left_inner;
  TermPtr right_outer;
  TermPtr right_inner;
  if (!composition_parts(equality.left, left_outer, left_inner) ||
      !composition_parts(equality.right, right_outer, right_inner))
    return false;
  if (!same_term(left_outer, right_inner) || !same_term(left_inner, right_outer))
    return false;
  left = left_outer;
  right = left_inner;
  return true;
}

bool commutes_under_context(const TermPtr& left, const TermPtr& right,
                            const ProofContext& context) {
  if (!left || !right) return false;
  if (same_term(left, right)) return true;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr fact_left;
    TermPtr fact_right;
    if (!commutation_relation(fact.equality, fact_left, fact_right)) continue;
    if ((same_term(fact_left, left) && same_term(fact_right, right)) ||
        (same_term(fact_left, right) && same_term(fact_right, left)))
      return true;
  }
  if ((left->kind() == TermKind::Addition || left->kind() == TermKind::Composition) &&
      left->operands().size() == 2) {
    return commutes_under_context(left->operands()[0], right, context) &&
           commutes_under_context(left->operands()[1], right, context);
  }
  if ((right->kind() == TermKind::Addition || right->kind() == TermKind::Composition) &&
      right->operands().size() == 2) {
    return commutes_under_context(left, right->operands()[0], context) &&
           commutes_under_context(left, right->operands()[1], context);
  }
  return false;
}

std::optional<PropertyJudgment> direct_equality(PropertyKind kind,
                                                 const TermPtr& subject,
                                                 const ProofContext& context) {
  bool has_isometric = false;
  bool has_coisometric = false;
  std::string isometric_label;
  std::string coisometric_label;
  for (const auto& fact : context.facts) {
    if (fact.kind != FactKind::Equality) continue;
    TermPtr candidate;
    if (kind == PropertyKind::Normal && normal_relation(fact.equality, candidate) &&
        same_term(candidate, subject))
      return PropertyJudgment::premise(kind, subject, PropertyStatus::Affirmed,
                                       fact.equality.label.empty() ? "equality-premise"
                                                                    : fact.equality.label);
    if (kind == PropertyKind::SelfAdjoint &&
        self_adjoint_relation(fact.equality, candidate) && same_term(candidate, subject))
      return PropertyJudgment::premise(kind, subject, PropertyStatus::Affirmed,
                                       fact.equality.label.empty() ? "equality-premise"
                                                                    : fact.equality.label);
    if (kind == PropertyKind::Isometric &&
        isometric_relation(fact.equality, candidate) && same_term(candidate, subject))
      return PropertyJudgment::premise(kind, subject, PropertyStatus::Affirmed,
                                       fact.equality.label.empty() ? "equality-premise"
                                                                    : fact.equality.label);
    if (kind == PropertyKind::Surjective &&
        coisometric_relation(fact.equality, candidate) && same_term(candidate, subject) &&
        proof::check_side_condition(context, proof::SideCondition::hilbert_space())
            .satisfied())
      return PropertyJudgment::premise(kind, subject, PropertyStatus::Affirmed,
                                       fact.equality.label.empty() ? "equality-premise"
                                                                    : fact.equality.label);
    if (kind == PropertyKind::Unitary) {
      if (isometric_relation(fact.equality, candidate) && same_term(candidate, subject)) {
        has_isometric = true;
        isometric_label = fact.equality.label;
      }
      if (coisometric_relation(fact.equality, candidate) && same_term(candidate, subject)) {
        has_coisometric = true;
        coisometric_label = fact.equality.label;
      }
    }
  }
  if (kind == PropertyKind::Unitary && has_isometric && has_coisometric)
    return PropertyJudgment::premise(
        kind, subject, PropertyStatus::Affirmed,
        "isometric=" + (isometric_label.empty() ? "equality-premise" : isometric_label) +
            ";coisometric=" +
            (coisometric_label.empty() ? "equality-premise" : coisometric_label));
  return std::nullopt;
}

std::optional<PropertyJudgment> explicit_property(PropertyKind kind,
                                                   const TermPtr& subject,
                                                   const ProofContext& context) {
  for (const auto& judgment : context.property_judgments) {
    if (judgment.kind == kind && judgment.status == PropertyStatus::Affirmed &&
        judgment.authoritative() && same_term(judgment.subject, subject))
      return judgment;
  }
  return std::nullopt;
}

std::optional<PropertyJudgment> find_internal(PropertyKind kind, const TermPtr& subject,
                                              const ProofContext& context,
                                              std::set<std::string>& active);

std::optional<PropertyJudgment> find_child(PropertyKind kind, const TermPtr& subject,
                                           const ProofContext& context,
                                           std::set<std::string>& active) {
  return find_internal(kind, subject, context, active);
}

std::optional<PropertyJudgment> find_internal(PropertyKind kind, const TermPtr& subject,
                                              const ProofContext& context,
                                              std::set<std::string>& active) {
  if (!is_typed_operator(subject)) return std::nullopt;
  const auto active_key = std::to_string(static_cast<int>(kind)) + ":" + subject->canonical();
  if (!active.insert(active_key).second) return std::nullopt;

  if (const auto explicit_match = explicit_property(kind, subject, context)) {
    active.erase(active_key);
    return explicit_match;
  }
  if (const auto equality_match = direct_equality(kind, subject, context)) {
    active.erase(active_key);
    return equality_match;
  }

  const auto finish = [&](PropertyJudgment judgment) -> std::optional<PropertyJudgment> {
    active.erase(active_key);
    return judgment;
  };

  if (kind == PropertyKind::Invertible &&
      proof::check_side_condition(context, proof::SideCondition::invertible(subject))
          .satisfied()) {
    return finish(PropertyJudgment::premise(
        kind, subject, PropertyStatus::Affirmed, "explicit-invertibility-side-condition"));
  }

  if (kind == PropertyKind::Normal) {
    if (subject->kind() == TermKind::Adjoint && subject->operands().size() == 1) {
      const auto base = subject->operands()[0];
      if (const auto base_judgment = find_child(kind, base, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "adjoint-preserves-normality",
            {base_judgment->canonical()}));
    }
    if (subject->kind() == TermKind::Addition || subject->kind() == TermKind::Composition) {
      if (subject->operands().size() == 2 &&
          proof::check_side_condition(context, proof::SideCondition::hilbert_space())
              .satisfied()) {
        const auto left = subject->operands()[0];
        const auto right = subject->operands()[1];
        const auto left_judgment = find_child(kind, left, context, active);
        const auto right_judgment = find_child(kind, right, context, active);
        if (left_judgment && right_judgment &&
            commutes_under_context(left, right, context))
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed,
              subject->kind() == TermKind::Composition ? "commuting-normal-composition"
                                                       : "commuting-normal-sum",
              {left_judgment->canonical(), right_judgment->canonical()}));
      }
    }
    if (const auto self_adjoint = find_child(PropertyKind::SelfAdjoint, subject, context, active))
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "self-adjoint-implies-normal",
          {self_adjoint->canonical()}));
  }

  if (kind == PropertyKind::SelfAdjoint) {
    if (subject->kind() == TermKind::Adjoint && subject->operands().size() == 1) {
      const auto base = subject->operands()[0];
      if (const auto base_judgment = find_child(kind, base, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "adjoint-preserves-self-adjoint",
            {base_judgment->canonical()}));
    }
    if (proof::check_side_condition(context, proof::SideCondition::hilbert_space()).satisfied()) {
      TermPtr idempotent_value;
      bool has_idempotence = false;
      for (const auto& fact : context.facts) {
        if (fact.kind == FactKind::Equality && idempotent_relation(fact.equality, idempotent_value) &&
            same_term(idempotent_value, subject)) {
          has_idempotence = true;
          break;
        }
      }
      if (has_idempotence) {
        if (const auto normal = find_child(PropertyKind::Normal, subject, context, active))
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed,
              "normal-idempotent-self-adjoint", {normal->canonical()}));
      }
    }
  }

  if (kind == PropertyKind::Positive) {
    if (subject->kind() == TermKind::Adjoint && subject->operands().size() == 1) {
      const auto base = subject->operands()[0];
      if (const auto base_judgment = find_child(kind, base, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "adjoint-preserves-positive",
            {base_judgment->canonical()}));
    }
    TermPtr left;
    TermPtr right;
    if (proof::check_side_condition(context, proof::SideCondition::hilbert_space()).satisfied() &&
        composition_parts(subject, left, right) && left->kind() == TermKind::Adjoint &&
        left->operands().size() == 1 && same_term(left->operands()[0], right))
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "adjoint-product-positive", {}));
  }

  if (kind == PropertyKind::Unitary) {
    if (subject->kind() == TermKind::Adjoint && subject->operands().size() == 1) {
      if (const auto base = find_child(kind, subject->operands()[0], context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "adjoint-preserves-unitary",
            {base->canonical()}));
    }
    if (is_endomorphism(subject) &&
        proof::check_side_condition(context, proof::SideCondition::finite_dimensional())
            .satisfied()) {
      if (const auto isometric =
              find_child(PropertyKind::Isometric, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-isometry-is-unitary",
            {isometric->canonical()}));
    }
  }

  if (kind == PropertyKind::Injective) {
    if (const auto unitary = find_child(PropertyKind::Unitary, subject, context, active))
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "unitary-implies-injective",
          {unitary->canonical()}));
    if (proof::check_side_condition(context, proof::SideCondition::hilbert_space())
            .satisfied()) {
      if (const auto isometric =
              find_child(PropertyKind::Isometric, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "hilbert-isometry-implies-injective",
            {isometric->canonical()}));
    }
    if (is_endomorphism(subject) &&
        proof::check_side_condition(context, proof::SideCondition::finite_dimensional())
            .satisfied()) {
      if (const auto surjective =
              find_child(PropertyKind::Surjective, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-surjective-implies-injective",
            {surjective->canonical()}));
    }
  }

  if (kind == PropertyKind::Surjective) {
    if (const auto unitary = find_child(PropertyKind::Unitary, subject, context, active))
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "unitary-implies-surjective",
          {unitary->canonical()}));
    if (is_endomorphism(subject) &&
        proof::check_side_condition(context, proof::SideCondition::finite_dimensional())
            .satisfied()) {
      if (const auto isometric =
              find_child(PropertyKind::Isometric, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-isometry-implies-surjective",
            {isometric->canonical()}));
      if (const auto injective =
              find_child(PropertyKind::Injective, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-injective-implies-surjective",
            {injective->canonical()}));
    }
  }

  if (kind == PropertyKind::Invertible) {
    if (const auto unitary = find_child(PropertyKind::Unitary, subject, context, active))
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "unitary-implies-invertible",
          {unitary->canonical()}));
    if (is_endomorphism(subject) &&
        proof::check_side_condition(context, proof::SideCondition::finite_dimensional())
            .satisfied()) {
      if (const auto injective =
              find_child(PropertyKind::Injective, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-injective-implies-invertible",
            {injective->canonical()}));
      if (const auto surjective =
              find_child(PropertyKind::Surjective, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-surjective-implies-invertible",
            {surjective->canonical()}));
    }
  }

  active.erase(active_key);
  return std::nullopt;
}

}  // namespace

std::optional<property::PropertyJudgment> find(property::PropertyKind kind,
                                               const algebra::TermPtr& subject,
                                               const proof::ProofContext& context) {
  std::set<std::string> active;
  return find_internal(kind, subject, context, active);
}

bool replay(const property::PropertyJudgment& judgment, const proof::ProofContext& context) {
  if (!judgment.valid() || !judgment.authoritative() ||
      judgment.status != property::PropertyStatus::Affirmed)
    return false;
  const auto replayed = find(judgment.kind, judgment.subject, context);
  return replayed.has_value() && replayed->canonical() == judgment.canonical();
}

}  // namespace opforge::v4a::property_rules
