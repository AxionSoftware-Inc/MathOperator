#pragma once

#include "opforge/v4a/proof.hpp"

#include <optional>
#include <string>

namespace opforge::v4a::property_rules {

// A lookup result distinguishes absence of evidence from an ill-typed query
// and from an explicit trusted refutation.  Only Affirmed carries a usable
// positive judgment; the other states are deliberately fail-closed.
enum class PropertyLookupStatus { Affirmed, Unknown, Conflicted, Invalid };

struct PropertyLookupResult {
  PropertyLookupStatus status{PropertyLookupStatus::Unknown};
  std::optional<property::PropertyJudgment> judgment;
  std::string reason;

  bool affirmed() const {
    return status == PropertyLookupStatus::Affirmed && judgment.has_value();
  }
};

// Find one authoritative affirmed property judgment for a typed operator.
// Direct equality facts and explicit property premises are both accepted;
// semantic closure returns a Derived judgment with replayable dependencies.
std::optional<property::PropertyJudgment> find(
    property::PropertyKind kind, const algebra::TermPtr& subject,
    const proof::ProofContext& context);

// Inspect a property query without collapsing every negative outcome into a
// bare nullopt.  Evaluator-only and unknown declarations remain UNKNOWN;
// trusted refuted premises produce CONFLICTED; malformed or non-operator
// subjects produce INVALID.
PropertyLookupResult inspect(property::PropertyKind kind,
                             const algebra::TermPtr& subject,
                             const proof::ProofContext& context);

// Recompute the same generic judgment from the context and reject a tampered,
// stale, evaluator-only, or otherwise non-authoritative record.
bool replay(const property::PropertyJudgment& judgment,
            const proof::ProofContext& context);

const char* to_string(PropertyLookupStatus status);

}  // namespace opforge::v4a::property_rules
