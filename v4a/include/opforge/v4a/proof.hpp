#pragma once

#include "opforge/v4a/normalization.hpp"
#include "opforge/v4a/property.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::v4a::proof {

struct Equality {
  algebra::TermPtr left;
  algebra::TermPtr right;
  std::string label;

  std::string canonical() const;
};

enum class GoalKind { Equality, Invertible, Contradiction };

struct Goal {
  GoalKind kind{GoalKind::Equality};
  Equality equality;
  algebra::TermPtr term;
  std::string label;

  static Goal equality_goal(Equality equality);
  static Goal invertible_goal(algebra::TermPtr term, std::string label = {});
  static Goal contradiction_goal(Equality equality);
  std::string canonical() const;
};

enum class FactKind { Equality, Invertible };

struct Fact {
  FactKind kind{FactKind::Equality};
  Equality equality;
  algebra::TermPtr term;
  std::string label;

  static Fact equality_fact(Equality equality);
  static Fact invertible_fact(algebra::TermPtr term, std::string label = {});
  std::string canonical() const;
};

enum class SubstitutionStatus { Applied, Unchanged, Rejected };

struct SubstitutionResult {
  SubstitutionStatus status{SubstitutionStatus::Rejected};
  algebra::TermPtr source;
  algebra::TermPtr from;
  algebra::TermPtr to;
  algebra::TermPtr result;
  std::string reason;

  bool accepted() const {
    return status == SubstitutionStatus::Applied || status == SubstitutionStatus::Unchanged;
  }
  bool changed() const { return status == SubstitutionStatus::Applied; }
};

enum class SideConditionKind { FiniteDimensional, HilbertSpace, BanachAlgebra, Invertible };
enum class SideConditionState { Satisfied, Missing, Incompatible };

struct SideCondition {
  SideConditionKind kind{SideConditionKind::FiniteDimensional};
  SideConditionState state{SideConditionState::Missing};
  algebra::TermPtr subject;
  std::string evidence;

  static SideCondition finite_dimensional(
      SideConditionState state = SideConditionState::Satisfied, std::string evidence = {});
  static SideCondition hilbert_space(
      SideConditionState state = SideConditionState::Satisfied, std::string evidence = {});
  static SideCondition banach_algebra(
      SideConditionState state = SideConditionState::Satisfied, std::string evidence = {});
  static SideCondition invertible(
      algebra::TermPtr term, SideConditionState state = SideConditionState::Satisfied,
      std::string evidence = {});

  std::string canonical() const;
};

enum class SpaceRelationKind {
  Inclusion,
  InvariantSubspace,
  RangeContainedIn,
  KernelEqual
};

struct SpaceRelation {
  SpaceRelationKind kind{SpaceRelationKind::Inclusion};
  algebra::Type subspace{algebra::Type::unknown()};
  algebra::Type ambient{algebra::Type::unknown()};
  algebra::TermPtr operator_term;
  SideConditionState state{SideConditionState::Missing};
  std::string evidence;

  static SpaceRelation inclusion(
      algebra::Type subspace, algebra::Type ambient,
      SideConditionState state = SideConditionState::Satisfied,
      std::string evidence = {});
  static SpaceRelation invariant_subspace(
      algebra::TermPtr operator_term, algebra::Type subspace,
      SideConditionState state = SideConditionState::Satisfied,
      std::string evidence = {});
  static SpaceRelation range_contained_in(
      algebra::TermPtr operator_term, algebra::Type ambient,
      SideConditionState state = SideConditionState::Satisfied,
      std::string evidence = {});
  static SpaceRelation kernel_equal(
      algebra::TermPtr operator_term, algebra::Type subspace,
      SideConditionState state = SideConditionState::Satisfied,
      std::string evidence = {});

  std::string canonical() const;
};

struct ProofContext {
  std::vector<Fact> facts;
  std::vector<SideCondition> side_conditions;
  std::vector<SpaceRelation> space_relations;
  std::vector<property::PropertyJudgment> property_judgments;
  std::string id;
  std::string regime_id{"default"};
  // Legacy compatibility inputs. New V4-A proof code queries these through
  // check_side_condition rather than reading them directly.
  bool finite_dimensional{false};
  bool hilbert_space{false};
  bool banach_algebra{false};

  void refresh_id();
  std::string canonical() const;
  void add_equality(Equality equality);
  void add_invertible(algebra::TermPtr term, std::string label = {});
  void add_side_condition(SideCondition condition);
  void add_space_relation(SpaceRelation relation);
  void add_subspace_inclusion(algebra::Type subspace, algebra::Type ambient,
                              std::string evidence = {});
  void add_invariant_subspace(algebra::TermPtr operator_term,
                              algebra::Type subspace, std::string evidence = {});
  void add_range_containment(algebra::TermPtr operator_term,
                             algebra::Type ambient, std::string evidence = {});
  void add_kernel_equality(algebra::TermPtr operator_term,
                           algebra::Type subspace, std::string evidence = {});
  bool add_property(property::PropertyJudgment judgment);
  void add_finite_dimensional(std::string evidence = {});
  void add_hilbert_space(std::string evidence = {});
  void add_banach_algebra(std::string evidence = {});
};

struct SideConditionCheck {
  SideConditionState state{SideConditionState::Missing};
  std::string reason;

  bool satisfied() const { return state == SideConditionState::Satisfied; }
};

struct SpaceRelationCheck {
  SideConditionState state{SideConditionState::Missing};
  std::string reason;

  bool satisfied() const { return state == SideConditionState::Satisfied; }
};

SideConditionCheck check_side_condition(const ProofContext& context,
                                        const SideCondition& requested);

SpaceRelationCheck check_space_relation(const ProofContext& context,
                                        const SpaceRelation& requested);

enum class ProofStatus { Proved, Unresolved, Rejected };

struct ProofStep {
  std::string rule;
  Equality conclusion;
  std::vector<std::string> premise_labels;
};

struct ProofCertificate {
  Equality target;
  std::string context_id;
  std::string regime_id{"default"};
  std::string theory_id;
  std::vector<ProofStep> steps;
};

struct GoalProofCertificate {
  Goal target;
  std::string context_id;
  std::string regime_id{"default"};
  std::string theory_id;
  algebra::TermPtr inverse_witness;
  std::optional<ProofCertificate> equality_certificate;
  std::optional<ProofCertificate> right_witness_certificate;
  std::optional<ProofCertificate> left_witness_certificate;
};

struct ProofResult {
  ProofStatus status{ProofStatus::Unresolved};
  ProofCertificate certificate;
  std::string reason;

  bool proved() const { return status == ProofStatus::Proved; }
};

struct GoalResult {
  ProofStatus status{ProofStatus::Unresolved};
  GoalProofCertificate certificate;
  std::string reason;

  bool proved() const { return status == ProofStatus::Proved; }
};

ProofResult prove(const Equality& target, const ProofContext& context,
                  const normalization::NormalizationTheory& theory =
                      normalization::NormalizationTheory::operator_algebra());

SubstitutionResult substitute(const algebra::TermPtr& source,
                              const algebra::TermPtr& from,
                              const algebra::TermPtr& to);

bool replay(const SubstitutionResult& result);

struct PowerZeroDerivation {
  algebra::TermPtr value;
  algebra::TermPtr base;
  std::size_t value_exponent{0};
  std::size_t premise_exponent{0};
  Equality premise;

  bool valid() const {
    return value && base && value_exponent > 0 && premise_exponent > 1 &&
           premise_exponent % value_exponent == 0;
  }
};

std::optional<PowerZeroDerivation> derive_power_zero(const algebra::TermPtr& value,
                                                     const ProofContext& context);

bool replay(const PowerZeroDerivation& derivation, const ProofContext& context);

bool replay(const ProofCertificate& certificate, const ProofContext& context,
            const normalization::NormalizationTheory& theory =
                normalization::NormalizationTheory::operator_algebra());

GoalResult prove_goal(const Goal& goal, const ProofContext& context,
                      const normalization::NormalizationTheory& theory =
                          normalization::NormalizationTheory::operator_algebra());

bool replay(const GoalProofCertificate& certificate, const ProofContext& context,
            const normalization::NormalizationTheory& theory =
                normalization::NormalizationTheory::operator_algebra());

const char* to_string(FactKind kind);
const char* to_string(GoalKind kind);
const char* to_string(ProofStatus status);
const char* to_string(SubstitutionStatus status);
const char* to_string(SideConditionKind kind);
const char* to_string(SideConditionState state);
const char* to_string(SpaceRelationKind kind);

}  // namespace opforge::v4a::proof
