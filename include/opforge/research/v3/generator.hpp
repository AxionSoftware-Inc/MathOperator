#pragma once

#include "opforge/research/v3/generation.hpp"

namespace opforge::research::v3 {

class ConjectureGenerator {
public:
  ConjectureGenerationResult generate(const ResearchState& state,
                                      const ConjectureGenerationPolicy& policy = {}) const;

  // Materialization is explicit and separate from generation.  When the
  // caller declares the generic evidence-preserving closure policy, eligible
  // conjectures additionally become GENERATED LemmaRecords.  They remain
  // untrusted until an accepted verifier route promotes them.
  GenerationMaterialization materialize(const ResearchState& state,
                                         const ConjectureGenerationResult& result) const;
};

}  // namespace opforge::research::v3
