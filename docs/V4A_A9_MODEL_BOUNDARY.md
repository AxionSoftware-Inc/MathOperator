# V4-A A9.1 model declaration, assignment, evaluation, and replay boundary

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Design

A9.1 separates four concerns that were previously carried through one flat
`Model` structure:

1. `ModelDeclaration` records finite space dimensions and the typed operator
   symbols allowed in the model.
2. `ModelAssignment` records exact rational matrices for those symbols.
3. `EvaluationTrace` records the term, declaration digest, assignment digest,
   and exact evaluation result.
4. Replay recomputes the evaluation under the supplied separated inputs and
   rejects changed inputs, changed results, incomplete assignments, or
   invalid evaluations.

The old `Model` and `evaluate(term, Model)` API remain available as a
compatibility adapter for existing V4-A and external callers. New model
search certificates carry both separated objects and the legacy view; replay
requires the two views to agree. This makes the migration observable without
breaking the frozen external harness.

## Declaration and assignment rules

`declare` collects typed operator symbols from the supplied roots and checks
that every referenced domain and codomain has a declared finite dimension.
`assign` requires exactly one matrix per declared symbol and checks the
matrix shape against the declared operator type (`rows = codomain`,
`columns = domain`). Extra symbols, missing symbols, and wrong shapes are
invalid.

An invalid assignment may be reported by evaluation, but its trace is not
replayable evidence. This keeps “evaluation failed” separate from an exact
model result.

## Certificate integration

Finite counterexample search now constructs a `ModelDeclaration`, freezes a
`ModelAssignment`, evaluates both target sides through `EvaluationTrace`,
and stores the results in the certificate. Certificate replay checks:

- declaration/assignment validity;
- agreement with the compatibility `Model` view;
- both evaluation traces and their input digests;
- premise/fact satisfaction;
- exact unequal target values.

Tampering with either the separated assignment or the compatibility model
view is rejected. Infinite unilateral-shift certificates remain on their
existing independent path.

## Tests and gate

`v4a/tests/a9_model_boundary_tests.cpp` covers independent declaration and
assignment validation, separated exact evaluation, trace replay, changed
input/result rejection, invalid-trace rejection, and split-evidence
counterexample certificate tamper controls.

- A9.1 isolated target: 1/1;
- complete V4-A Release CTest after registration: 26/26;
- existing model and external suites remain replay-valid.

The next A9 step is a finite-field exact scalar backend. It must extend this
boundary rather than bypass it.

