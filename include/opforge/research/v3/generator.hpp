#pragma once

#include "opforge/research/v3/generation.hpp"

namespace opforge::research::v3 {

class ConjectureGenerator {
public:
  ConjectureGenerationResult generate(const ResearchState& state,
                                      const ConjectureGenerationPolicy& policy = {}) const;

  // Materialization is explicit and separate from generation. It records
  // accepted/open candidates, obligations, failure memory, and trace nodes;
  // it never promotes a generated conjecture into accepted_derived_lemmas.
  GenerationMaterialization materialize(const ResearchState& state,
                                         const ConjectureGenerationResult& result) const;
};

}  // namespace opforge::research::v3
