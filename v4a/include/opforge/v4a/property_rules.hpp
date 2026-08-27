#pragma once

#include "opforge/v4a/proof.hpp"

#include <optional>

namespace opforge::v4a::property_rules {

// Find one authoritative affirmed property judgment for a typed operator.
// Direct equality facts and explicit property premises are both accepted;
// semantic closure returns a Derived judgment with replayable dependencies.
std::optional<property::PropertyJudgment> find(
    property::PropertyKind kind, const algebra::TermPtr& subject,
    const proof::ProofContext& context);

// Recompute the same generic judgment from the context and reject a tampered,
// stale, evaluator-only, or otherwise non-authoritative record.
bool replay(const property::PropertyJudgment& judgment,
            const proof::ProofContext& context);

}  // namespace opforge::v4a::property_rules
