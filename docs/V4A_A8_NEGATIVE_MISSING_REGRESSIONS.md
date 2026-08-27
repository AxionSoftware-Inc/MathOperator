# V4-A A8.7 negative and missing-side-condition regressions

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

**Commit:** recorded with the A8.7 implementation

## Purpose

A semantic-property lookup must not collapse every non-success into a silent
negative or a guessed proof. A8.7 adds a diagnostic boundary around the
existing fail-closed property kernel and tests the general boundaries between
missing evidence, incompatible evidence, trusted refutation, and ill-typed
input.

## Lookup contract

`property_rules::inspect` returns one of four statuses:

| Status | Meaning | Positive judgment exposed? |
| --- | --- | --- |
| `AFFIRMED` | An authoritative premise or replayable derived judgment exists. | Yes |
| `UNKNOWN` | The term is typed, but a premise, regime, relation, or derivation is unavailable. | No |
| `CONFLICTED` | A trusted refuted premise directly conflicts with the requested property. | No |
| `INVALID` | The query is null, ill-typed, unresolved as a malformed value, or not an operator query. | No |

Evaluator declarations and `PropertyStatus::Unknown` records remain
non-authoritative. They therefore leave a valid query `UNKNOWN`, rather than
promoting it to `AFFIRMED`. `find` remains the compatibility API: it returns
only an affirmed judgment and otherwise returns `nullopt`.

For a derived subject whose child evidence becomes invalid, the subject is
`UNKNOWN` unless the subject itself has a trusted refuted premise. A direct
trusted contradiction is `CONFLICTED`. This keeps the diagnostic status
evidence-local and avoids inventing a transitive negative theorem.

## Regression families

The test executable
`v4a/tests/a8_negative_missing_regression_tests.cpp` covers:

- missing property and missing type evidence;
- invalid scalar, mismatched-domain, null, and wrong-field queries;
- missing and incompatible Hilbert/Banach side conditions;
- wrong operator and wrong ambient-space relations;
- evaluator-only affirmed/refuted declarations and unknown records;
- trusted refutations and contradictory premise pairs;
- recovery only after adding new authoritative evidence;
- replay of every affirmed result and absence of a positive judgment for all
  other statuses.

## Gate

- A8.7 test target: 1/1;
- complete V4-A Release CTest: 25/25;
- no challenge ID, expected classification, or evaluator data was added to
  production reasoning.

