# V4-A A8.4 — Boundedness and regime propagation

**Status:** DONE

**Branch:** `development/math-core-v4-remediation`

**Implementation record:** the code, tests, and this result record are kept
together in the V4-A git history.

## Scope

A8.4 adds a reusable boundedness judgment for typed operator terms and makes
the analytic regime needed by each closure explicit. This is a semantic
property layer change, not a rule keyed to any external challenge or target.

The implementation supports these generic constructors:

- zero and identity operators are canonically bounded;
- in a Hilbert regime, adjoints of bounded operators are bounded;
- in a Hilbert or Banach regime, bounded operators are closed under addition,
  composition, commutators, and scalar multiplication;
- in a Hilbert or Banach regime, the inverse candidate of a bounded,
  invertible operator is bounded;
- in a Hilbert regime, isometric and unitary operators are bounded.

Every derived judgment carries the child judgments and the selected explicit
regime declaration in its dependency list. The declaration includes its
evidence label, so removing or changing the regime invalidates replay.

## Trust and fail-closed boundaries

- A missing regime does not authorize a boundedness closure.
- An explicitly incompatible Hilbert or Banach regime blocks the relevant
  closure, even if another legacy boolean is set.
- Banach algebra evidence is not used to justify the Hilbert-only adjoint or
  isometry rules.
- Evaluator declarations are stored as metadata but are not authoritative
  boundedness premises.
- Ill-typed terms, including scalar-field mismatches, are rejected before a
  property judgment can be returned.
- The inverse closure requires both boundedness and independently replayable
  invertibility evidence.

## Tests and gate

The new target is
`opforge_v4a_a8_regime_boundedness_tests`. It covers Hilbert constructor
closure, Banach-only closure, missing and incompatible regimes,
evaluator-isolation, wrong scalar fields, canonical operators, inverse
boundedness, stale replay, and Hilbert-only isometry boundedness.

The full Release CTest suite passed **22/22** after adding A8.4. Existing A0–A8.3,
model, verifier, scheduler, and preserved external blind targets remained
green.

## Deliberate boundary

A8.4 does not claim that every mathematically bounded operator can be inferred
without a premise. It provides constructor-aware closure from trusted
boundedness judgments and explicit regimes. Range/kernel and restriction
semantics remain the next A8 work item.
