# V4-A A9.6 search-bound and provenance record

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A finite-model result has two different meanings:

1. an exact witness was found; or
2. no witness was found in the explicitly requested finite search space.

The second meaning is not a theorem that the target is universally true. It
may also be only a bounded failure if the global model budget stopped the
enumeration early. A9.6 makes these meanings explicit in both the search
result and the counterexample certificate.

## Recorded search provenance

`ModelSearchResult` reports:

- `WitnessFound` when an exact separating model was found;
- `CompleteFiniteEnumeration` when the requested finite candidate space was
  fully visited without a witness;
- `BoundLimited` when `max_models` stopped the search before that space was
  exhausted.

The result also reports `models_checked` and a reason string. A bound-limited
result remains unresolved; it cannot be projected as `FALSIFIED` or `PROVED`.

`ExactCounterexampleCertificate` records the provenance needed to interpret a
found witness:

- the model family policy;
- the exact entry-value domain;
- the global search bound;
- the number of complete assignments checked;
- the separated declaration, assignment, and evaluation traces already
  required by A9.1.

The certificate coverage is `WitnessFound` for generated finite certificates.
Replay rejects a decomposed certificate whose coverage does not identify a
found witness, and rejects inconsistent bound accounting. The legacy model
view remains checked against the separated assignment for compatibility.

## Deliberate interpretation boundary

`CompleteFiniteEnumeration` means complete only relative to the declared
dimensions, scalar entry domain, matrix family, candidate caps, and search
policy. It does not mean complete over all operators or all scalar fields.
`BoundLimited` is an accounting state, not a mathematical classification.
Exact inequality remains mandatory for a falsification certificate; a
numerical approximation cannot upgrade any of these states.

## Tests and gate

`v4a/tests/a9_search_provenance_tests.cpp` covers:

- distinction between bound-limited and complete finite enumeration;
- provenance on a found certificate and independent replay;
- rejection after coverage or search-bound tampering;
- deterministic string serialization of coverage;
- candidate caps being interpreted as part of the requested finite policy.

The A9.6 gate passed with full V4-A Release CTest **31/31** and an
AddressSanitizer/UndefinedBehaviorSanitizer isolated test **1/1**.

## Remaining boundary

A9.7 will extend the trust controls to tampered entry domains, wrong targets,
incomplete assignments, stale traces, and approximate values. Until then,
the A9.6 record should be read as provenance accounting, not as a claim that
all possible certificate mutations are already rejected.
