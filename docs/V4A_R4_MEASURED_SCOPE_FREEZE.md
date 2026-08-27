# V4-A R.4 measured-scope freeze

**Status:** complete

**Tag:** `math-core-v4.0.0-a1`

**Branch:** `development/math-core-v4-remediation`

## Freeze decision

The V4-A measured scope is frozen at the commit identified by the annotated
tag above. The tag is a release boundary for the tested, replay-verified
capability; it is not a claim of universal mathematical theorem proving.

The V3.9 tags, source tree, evaluator semantics, and release evidence remain
unchanged and reference-only. Any broader capability work must begin as a new
phase/branch with its own design, tests, blind inputs, and release review.

## Required gates

- V4-A Release CTest: **43/43**;
- fresh ASan/UBSan V4-A suite: **43/43**;
- frozen V3.9 compatibility suite: **8/8**;
- V3.9/V4-A outcome and replay parity: **27/27**;
- compatibility matrix after R.3: **8/8**;
- R.3 fresh-blind generalization gate: **1/1**;
- R.3 fresh input digest checks: **4/4**;
- R.3 repeated fresh runner outputs: **4/4 byte-identical**;
- leakage/evaluator isolation: **PASS**;
- measured evidence: 111 observed cases, 72 proved, 28 falsified, 11
  open/unknown, and 100/100 accepted proof/counterexample evidences
  replay-valid.

## Frozen capability statement

Within the recorded scope, V4-A provides reusable typed operator algebra,
premise-directed proof search, semantic-property propagation, exact bounded
model construction, replayable evidence, and evidence-sensitive scheduling.
The documented limitations remain binding: bounded search, declared finite
models and scalar fields, limited infinite counterexample families, explicit
side-condition requirements, and unsupported restriction/Atlas/indexed-family
boundaries.

R.4 is complete. The V4-A scope is now frozen and ready for use as the
measured V4 reference; no further implementation task is implied by this tag.
