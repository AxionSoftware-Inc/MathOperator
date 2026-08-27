#pragma once

#include "opforge/v4a/algebra.hpp"

#include <string>
#include <vector>

namespace opforge::v4a::property {

// A property kind names a semantic judgment about one typed operator term.
// Regime assumptions such as Hilbert-space or finite-dimensional remain
// SideCondition values until the later A8 regime-propagation milestone.
enum class PropertyKind {
  Normal,
  SelfAdjoint,
  Positive,
  Isometric,
  Unitary,
  Injective,
  Surjective,
  Invertible,
  Bounded
};

enum class PropertyStatus { Affirmed, Refuted, Unknown };

// Provenance is deliberately separate from truth status. In particular, an
// evaluator may declare an expected property status, but that declaration is
// never authoritative proof evidence.
enum class PropertyProvenance { Premise, Derived, EvaluatorDeclaration, Unknown };

struct PropertyJudgment {
  PropertyKind kind{PropertyKind::Normal};
  PropertyStatus status{PropertyStatus::Unknown};
  PropertyProvenance provenance{PropertyProvenance::Unknown};
  algebra::TermPtr subject;
  std::string evidence;
  std::string derivation_rule;
  std::vector<std::string> dependencies;

  static PropertyJudgment premise(PropertyKind kind, algebra::TermPtr subject,
                                  PropertyStatus status = PropertyStatus::Affirmed,
                                  std::string evidence = {});
  static PropertyJudgment derived(PropertyKind kind, algebra::TermPtr subject,
                                  PropertyStatus status, std::string derivation_rule,
                                  std::vector<std::string> dependencies = {},
                                  std::string evidence = {});
  static PropertyJudgment evaluator_declaration(
      PropertyKind kind, algebra::TermPtr subject, PropertyStatus status,
      std::string evidence);
  static PropertyJudgment unknown(PropertyKind kind, algebra::TermPtr subject,
                                  std::string evidence = {});

  // A judgment is valid only when its typed subject and provenance payload
  // are structurally complete. Validity does not make evaluator metadata
  // admissible to the proof kernel.
  bool valid() const;
  bool authoritative() const;
  bool usable_for_positive_reasoning() const;
  bool usable_for_negative_reasoning() const;
  std::string canonical() const;
};

const char* to_string(PropertyKind kind);
const char* to_string(PropertyStatus status);
const char* to_string(PropertyProvenance provenance);

}  // namespace opforge::v4a::property
