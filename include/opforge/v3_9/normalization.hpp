#pragma once

#include "opforge/v3_9/algebra.hpp"

#include <string>
#include <vector>

namespace opforge::v3_9::normalization {

struct NormalizationTheory {
  bool addition_associative{true};
  bool addition_commutative{true};
  bool composition_associative{true};
  bool composition_distributive{true};
  bool eliminate_identity{true};
  bool eliminate_zero{true};
  bool adjoint_additivity{true};
  bool adjoint_composition_reversal{true};
  bool commutator_definition{true};

  static NormalizationTheory operator_algebra();
};

struct NormalizationStep {
  std::string rule;
  std::string before;
  std::string after;
};

struct NormalizationResult {
  algebra::TypeStatus status{algebra::TypeStatus::Unknown};
  algebra::TermPtr term;
  algebra::Type type{algebra::Type::unknown()};
  std::vector<NormalizationStep> steps;
  std::string reason;

  bool valid() const { return status == algebra::TypeStatus::Valid; }
  bool changed() const { return !steps.empty() && steps.back().before != steps.back().after; }
};

NormalizationResult normalize(const algebra::TermPtr& term,
                              const NormalizationTheory& theory = NormalizationTheory::operator_algebra());

bool replay(const algebra::TermPtr& source, const NormalizationResult& result,
            const NormalizationTheory& theory = NormalizationTheory::operator_algebra());

}  // namespace opforge::v3_9::normalization

