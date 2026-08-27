# V4-A A9.5 exact structured model families

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Scope

A9.5 extends the bounded finite model generator with reusable exact matrix
families selected through `ModelSearchPolicy`:

- `Projection`: diagonal idempotents with zero off-diagonal entries;
- `Nilpotent`: strictly upper-triangular matrices, optionally limited by a
  nonzero-entry bound;
- `WeightedShift`: upper first-band matrices with exact caller-supplied
  weights.

The existing `SparseBoundedEntries` family remains available, and the exact
infinite unilateral-shift path remains independent. These are generic model
families, not challenge-specific generators.

## Bounds and auditability

Structured candidate generation is deterministic. `max_candidates_per_symbol`
limits each symbol’s family enumeration, while `max_models` limits complete
model evaluations. A finite counterexample certificate records the selected
family, nonzero bound, candidate cap, global search bound, and models checked.
Replay validates the policy record and exact witness data.

The dense family remains the default, preserving existing rational-model
behavior. A cap that leaves no separating witness returns `NotFound`; it does
not become a proof or an exhaustive mathematical claim.

## Tests and gate

`v4a/tests/a9_structured_model_tests.cpp` covers exact projection structure,
nilpotent structure and bounded square witnesses, weighted-shift structure,
deterministic repeated search, policy visibility, invalid caps, and replay.

- A9.5 isolated target: 1/1;
- complete V4-A Release CTest after registration: 30/30;
- sanitizer target: 1/1.

The next step is A9.6: model-bound and provenance accounting that separates
search exhaustion from theorem truth.

