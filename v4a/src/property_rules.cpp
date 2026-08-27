#include "opforge/v4a/property_rules.hpp"

#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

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
using proof::SpaceRelation;
using proof::SpaceRelationKind;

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

std::optional<std::string> regime_dependency(const ProofContext& context,
                                              proof::SideConditionKind kind) {
  proof::SideCondition requested;
  switch (kind) {
    case proof::SideConditionKind::FiniteDimensional:
      requested = proof::SideCondition::finite_dimensional();
      break;
    case proof::SideConditionKind::HilbertSpace:
      requested = proof::SideCondition::hilbert_space();
      break;
    case proof::SideConditionKind::BanachAlgebra:
      requested = proof::SideCondition::banach_algebra();
      break;
    case proof::SideConditionKind::Invertible:
      return std::nullopt;
  }
  if (!proof::check_side_condition(context, requested).satisfied()) return std::nullopt;

  // Preserve the actual explicit declaration, including its evidence label,
  // in derived judgment dependencies. Legacy boolean compatibility inputs
  // fall back to the canonical requested condition.
  std::vector<std::string> declarations;
  for (const auto& condition : context.side_conditions) {
    if (condition.kind == kind && condition.state == proof::SideConditionState::Satisfied)
      declarations.push_back(condition.canonical());
  }
  if (!declarations.empty()) {
    std::sort(declarations.begin(), declarations.end());
    return declarations.front();
  }
  return requested.canonical();
}

std::optional<std::string> bounded_regime_dependency(const ProofContext& context) {
  if (const auto hilbert =
          regime_dependency(context, proof::SideConditionKind::HilbertSpace))
    return hilbert;
  return regime_dependency(context, proof::SideConditionKind::BanachAlgebra);
}

bool same_space_relation(const SpaceRelation& left, const SpaceRelation& right) {
  return left.kind == right.kind && left.subspace == right.subspace &&
         left.ambient == right.ambient &&
         (left.operator_term ? left.operator_term->canonical() : "none") ==
             (right.operator_term ? right.operator_term->canonical() : "none");
}

std::optional<std::string> space_relation_dependency(const ProofContext& context,
                                                      const SpaceRelation& requested) {
  if (!proof::check_space_relation(context, requested).satisfied()) return std::nullopt;
  std::vector<std::string> declarations;
  for (const auto& relation : context.space_relations) {
    if (relation.state == proof::SideConditionState::Satisfied &&
        same_space_relation(relation, requested))
      declarations.push_back(relation.canonical());
  }
  if (declarations.empty()) return std::nullopt;
  std::sort(declarations.begin(), declarations.end());
  return declarations.front();
}

std::optional<PropertyJudgment> relation_property(PropertyKind kind,
                                                   const TermPtr& subject,
                                                   const ProofContext& context) {
  SpaceRelationKind relation_kind;
  switch (kind) {
    case PropertyKind::Range:
      relation_kind = SpaceRelationKind::RangeContainedIn;
      break;
    case PropertyKind::Kernel:
      relation_kind = SpaceRelationKind::KernelEqual;
      break;
    case PropertyKind::InvariantSubspace:
      relation_kind = SpaceRelationKind::InvariantSubspace;
      break;
    default:
      return std::nullopt;
  }

  std::vector<const SpaceRelation*> matches;
  for (const auto& relation : context.space_relations) {
    if (relation.kind != relation_kind ||
        relation.state != proof::SideConditionState::Satisfied || !relation.operator_term ||
        !same_term(relation.operator_term, subject) ||
        !proof::check_space_relation(context, relation).satisfied())
      continue;
    matches.push_back(&relation);
  }
  std::sort(matches.begin(), matches.end(), [](const auto* left, const auto* right) {
    return left->canonical() < right->canonical();
  });
  if (matches.empty()) return std::nullopt;
  const auto& relation = *matches.front();
  const auto related_space = kind == PropertyKind::Range ? relation.ambient : relation.subspace;
  if (!related_space.is_space()) return std::nullopt;
  return PropertyJudgment::premise_on_space(
      kind, subject, related_space, PropertyStatus::Affirmed,
      relation.evidence.empty() ? "space-relation-premise" : relation.evidence);
}

bool restriction_parts(const TermPtr& subject, TermPtr& value,
                       algebra::Type& subspace) {
  if (!subject || subject->kind() != TermKind::Restriction ||
      subject->operands().size() != 2)
    return false;
  const auto value_type = algebra::infer_type(subject->operands()[0]);
  const auto subspace_type = algebra::infer_type(subject->operands()[1]);
  if (value_type.status != algebra::TypeStatus::Valid || !value_type.type.is_operator() ||
      subspace_type.status != algebra::TypeStatus::Valid || !subspace_type.type.is_space())
    return false;
  value = subject->operands()[0];
  subspace = subspace_type.type;
  return true;
}

bool has_authoritative_refutation(PropertyKind kind, const TermPtr& subject,
                                  const ProofContext& context) {
  for (const auto& judgment : context.property_judgments) {
    if (judgment.kind != kind || judgment.status != PropertyStatus::Refuted ||
        judgment.provenance != property::PropertyProvenance::Premise ||
        !same_term(judgment.subject, subject))
      continue;
    if (judgment.authoritative()) return true;
  }
  return false;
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
        judgment.provenance == property::PropertyProvenance::Premise &&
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

  // A trusted negative premise invalidates every positive route for the same
  // property/subject. The engine stays unresolved instead of choosing one
  // side of contradictory evidence by insertion order.
  if (has_authoritative_refutation(kind, subject, context)) {
    active.erase(active_key);
    return std::nullopt;
  }

  if (const auto explicit_match = explicit_property(kind, subject, context)) {
    active.erase(active_key);
    return explicit_match;
  }
  if (const auto equality_match = direct_equality(kind, subject, context)) {
    active.erase(active_key);
    return equality_match;
  }
  if (const auto relation_match = relation_property(kind, subject, context)) {
    active.erase(active_key);
    return relation_match;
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
            commutes_under_context(left, right, context)) {
          std::vector<std::string> dependencies{left_judgment->canonical(),
                                                 right_judgment->canonical()};
          if (const auto regime =
                  regime_dependency(context, proof::SideConditionKind::HilbertSpace))
            dependencies.push_back(*regime);
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed,
              subject->kind() == TermKind::Composition ? "commuting-normal-composition"
                                                       : "commuting-normal-sum",
              std::move(dependencies)));
        }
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
        if (const auto normal = find_child(PropertyKind::Normal, subject, context, active)) {
          std::vector<std::string> dependencies{normal->canonical()};
          if (const auto regime =
                  regime_dependency(context, proof::SideConditionKind::HilbertSpace))
            dependencies.push_back(*regime);
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed,
              "normal-idempotent-self-adjoint", std::move(dependencies)));
        }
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
        left->operands().size() == 1 && same_term(left->operands()[0], right)) {
      std::vector<std::string> dependencies;
      if (const auto regime =
              regime_dependency(context, proof::SideConditionKind::HilbertSpace))
        dependencies.push_back(*regime);
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "adjoint-product-positive",
          std::move(dependencies)));
    }
  }

  if (kind == PropertyKind::SelfAdjoint && subject->kind() == TermKind::Addition &&
      subject->operands().size() == 2) {
    const auto left = find_child(kind, subject->operands()[0], context, active);
    const auto right = find_child(kind, subject->operands()[1], context, active);
    if (left && right)
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "self-adjoint-addition-closure",
          {left->canonical(), right->canonical()}));
  }

  if (kind == PropertyKind::Positive && subject->kind() == TermKind::Addition &&
      subject->operands().size() == 2) {
    if (const auto regime =
            regime_dependency(context, proof::SideConditionKind::HilbertSpace)) {
      const auto left = find_child(kind, subject->operands()[0], context, active);
      const auto right = find_child(kind, subject->operands()[1], context, active);
      if (left && right)
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "positive-addition-closure",
            {left->canonical(), right->canonical(), *regime}));
    }
  }

  if (kind == PropertyKind::InvariantSubspace &&
      subject->kind() == TermKind::Composition && subject->operands().size() == 2) {
    const auto outer = find_child(kind, subject->operands()[0], context, active);
    const auto inner = find_child(kind, subject->operands()[1], context, active);
    if (outer && inner && outer->related_space.has_value() &&
        inner->related_space.has_value() &&
        *outer->related_space == *inner->related_space)
      return finish(PropertyJudgment::derived_on_space(
          kind, subject, *outer->related_space, PropertyStatus::Affirmed,
          "invariant-subspace-composition-closure",
          {outer->canonical(), inner->canonical()}));
  }

  if (subject->kind() == TermKind::Composition && subject->operands().size() == 2) {
    const auto outer = subject->operands()[0];
    const auto inner = subject->operands()[1];
    if (kind == PropertyKind::Isometric) {
      if (const auto regime =
              regime_dependency(context, proof::SideConditionKind::HilbertSpace)) {
        const auto outer_judgment = find_child(kind, outer, context, active);
        const auto inner_judgment = find_child(kind, inner, context, active);
        if (outer_judgment && inner_judgment)
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed,
              "hilbert-isometric-composition-closure",
              {outer_judgment->canonical(), inner_judgment->canonical(), *regime}));
      }
    }
    if (kind == PropertyKind::Unitary || kind == PropertyKind::Injective ||
        kind == PropertyKind::Surjective || kind == PropertyKind::Invertible) {
      const auto outer_judgment = find_child(kind, outer, context, active);
      const auto inner_judgment = find_child(kind, inner, context, active);
      if (outer_judgment && inner_judgment) {
        const char* rule = kind == PropertyKind::Unitary
                               ? "unitary-composition-closure"
                               : kind == PropertyKind::Injective
                                     ? "injective-composition-closure"
                                     : kind == PropertyKind::Surjective
                                           ? "surjective-composition-closure"
                                           : "invertible-composition-closure";
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, rule,
            {outer_judgment->canonical(), inner_judgment->canonical()}));
      }
    }
  }

  if (kind == PropertyKind::Bounded) {
    if (subject->kind() == TermKind::Zero || subject->kind() == TermKind::Identity)
      return finish(PropertyJudgment::derived(
          kind, subject, PropertyStatus::Affirmed, "canonical-bounded-operator", {}));

    if (subject->kind() == TermKind::Adjoint && subject->operands().size() == 1) {
      if (const auto regime =
              regime_dependency(context, proof::SideConditionKind::HilbertSpace)) {
        if (const auto child =
                find_child(kind, subject->operands()[0], context, active))
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed,
              "hilbert-adjoint-preserves-bounded", {child->canonical(), *regime}));
      }
    }

    if (subject->kind() == TermKind::InverseCandidate && subject->operands().size() == 1) {
      if (const auto regime = bounded_regime_dependency(context)) {
        const auto base = subject->operands()[0];
        if (const auto bounded = find_child(kind, base, context, active)) {
          if (const auto invertible =
                  find_child(PropertyKind::Invertible, base, context, active))
            return finish(PropertyJudgment::derived(
                kind, subject, PropertyStatus::Affirmed,
                "bounded-inverse-of-bounded-invertible", {
                    bounded->canonical(), invertible->canonical(), *regime}));
        }
      }
    }

    const bool compound = subject->kind() == TermKind::Addition ||
                          subject->kind() == TermKind::Composition ||
                          subject->kind() == TermKind::Commutator;
    if (compound && subject->operands().size() == 2) {
      if (const auto regime = bounded_regime_dependency(context)) {
        const auto left = find_child(kind, subject->operands()[0], context, active);
        const auto right = find_child(kind, subject->operands()[1], context, active);
        if (left && right) {
          const auto rule = subject->kind() == TermKind::Addition
                                ? "bounded-addition-closure"
                                : subject->kind() == TermKind::Composition
                                      ? "bounded-composition-closure"
                                      : "bounded-commutator-closure";
          return finish(PropertyJudgment::derived(
              kind, subject, PropertyStatus::Affirmed, rule,
              {left->canonical(), right->canonical(), *regime}));
        }
      }
    }

    if (subject->kind() == TermKind::ScalarMultiplication &&
        subject->operands().size() == 2) {
      if (const auto regime = bounded_regime_dependency(context)) {
        const auto scalar_type = algebra::infer_type(subject->operands()[0]);
        if (scalar_type.status == algebra::TypeStatus::Valid && scalar_type.type.is_scalar()) {
          if (const auto child = find_child(kind, subject->operands()[1], context, active))
            return finish(PropertyJudgment::derived(
                kind, subject, PropertyStatus::Affirmed,
                "bounded-scalar-multiplication-closure", {child->canonical(), *regime}));
        }
      }
    }

    if (const auto regime =
            regime_dependency(context, proof::SideConditionKind::HilbertSpace)) {
      if (const auto isometric =
              find_child(PropertyKind::Isometric, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "hilbert-isometry-is-bounded",
            {isometric->canonical(), *regime}));
      if (const auto unitary =
              find_child(PropertyKind::Unitary, subject, context, active))
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "hilbert-unitary-is-bounded",
            {unitary->canonical(), *regime}));
    }
  }

  if (kind == PropertyKind::Restriction) {
    TermPtr value;
    algebra::Type subspace = algebra::Type::unknown();
    if (restriction_parts(subject, value, subspace)) {
      const auto value_type = algebra::infer_type(value);
      const auto inclusion = SpaceRelation::inclusion(subspace, value_type.type.domain());
      if (const auto inclusion_evidence =
              space_relation_dependency(context, inclusion)) {
        std::vector<std::string> dependencies{*inclusion_evidence};
        const char* rule = "restriction-from-explicit-inclusion";
        if (const auto invariant =
                find_child(PropertyKind::InvariantSubspace, value, context, active)) {
          if (invariant->related_space.has_value() &&
              *invariant->related_space == subspace) {
            dependencies.push_back(invariant->canonical());
            rule = "restriction-to-invariant-subspace";
          }
        }
        return finish(PropertyJudgment::derived_on_space(
            kind, subject, subspace, PropertyStatus::Affirmed, rule,
            std::move(dependencies)));
      }
    }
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
      {
        std::vector<std::string> dependencies{isometric->canonical()};
        if (const auto regime =
                regime_dependency(context, proof::SideConditionKind::FiniteDimensional))
          dependencies.push_back(*regime);
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed,
            "finite-dimensional-endomorphism-isometry-is-unitary",
            std::move(dependencies)));
      }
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
      {
        std::vector<std::string> dependencies{isometric->canonical()};
        if (const auto regime =
                regime_dependency(context, proof::SideConditionKind::HilbertSpace))
          dependencies.push_back(*regime);
        return finish(PropertyJudgment::derived(
            kind, subject, PropertyStatus::Affirmed, "hilbert-isometry-implies-injective",
            std::move(dependencies)));
      }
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

PropertyLookupResult inspect(property::PropertyKind kind, const algebra::TermPtr& subject,
                             const proof::ProofContext& context) {
  if (!subject)
    return {PropertyLookupStatus::Invalid, std::nullopt,
            "property query requires a non-null subject"};

  const auto type = algebra::infer_type(subject);
  if (type.status == algebra::TypeStatus::Invalid)
    return {PropertyLookupStatus::Invalid, std::nullopt,
            type.reason.empty() ? "property subject has an invalid type" : type.reason};
  if (type.status == algebra::TypeStatus::Unknown)
    return {PropertyLookupStatus::Unknown, std::nullopt,
            type.reason.empty() ? "property subject type is unresolved" : type.reason};
  if (!type.type.is_operator())
    return {PropertyLookupStatus::Invalid, std::nullopt,
            "property query requires a typed operator subject"};

  if (has_authoritative_refutation(kind, subject, context))
    return {PropertyLookupStatus::Conflicted, std::nullopt,
            "a trusted refuted premise conflicts with the requested property"};

  const auto result = find(kind, subject, context);
  if (result)
    return {PropertyLookupStatus::Affirmed, result,
            "an authoritative property judgment is available"};
  return {PropertyLookupStatus::Unknown, std::nullopt,
          "no authoritative premise or derivation is available"};
}

bool replay(const property::PropertyJudgment& judgment, const proof::ProofContext& context) {
  if (!judgment.valid() || !judgment.authoritative() ||
      judgment.status != property::PropertyStatus::Affirmed)
    return false;
  const auto replayed = find(judgment.kind, judgment.subject, context);
  return replayed.has_value() && replayed->canonical() == judgment.canonical();
}

const char* to_string(PropertyLookupStatus status) {
  switch (status) {
    case PropertyLookupStatus::Affirmed: return "affirmed";
    case PropertyLookupStatus::Unknown: return "unknown";
    case PropertyLookupStatus::Conflicted: return "conflicted";
    case PropertyLookupStatus::Invalid: return "invalid";
  }
  return "unknown";
}

}  // namespace opforge::v4a::property_rules
