# V4 External Research-Text Blind Evaluation — Batch 3 raw result

This is the single frozen Batch-3 solver run. The solver was invoked once
after input and source freeze. No production file, proof rule, normalization
rule, fact type, model search, verifier, scheduler, or solver policy was
changed after that invocation.

## Frozen run metadata

- BASE_COMMIT: `a1d1afaab7e3616bf2512a3d97ae1e907fb06d45`
- BASE_TREE: `527e9bae4321fb6401c6f129ca49be92c9f0fda1`
- INPUT_SHA256: `56bc13515feb84075f7c6aaf6c4bf54832ffe16405d40f60c781e5e3bd25414c`
- PRODUCTION_SOURCE_SHA256:
  `88aa4fa464da4dab7385d852c1131da48295c9b03c9ab3d62f750c9b79eb9df5`
- TEST_SOURCE_SHA256:
  `9963fc4ed60cc9727e3b30bdcd9b1db3856188ee34c48fc4d4b425763a06f666`
- BINARY_SHA256:
  `3f0b2e73765a9cada2bef716a287cd56b5d1a38ecaf60c89419bf2c906863584`
- REGIME_USED: `external-batch3-exact`
- PRODUCTION_CHANGED_AFTER_FIRST_RUN: `NO`

## Per-case raw fields

| Case | ENCODING_STATUS | TERMINAL | TARGET_PROVED | TARGET_FALSIFIED | PREMISES_INCONSISTENT | OPEN_OR_UNKNOWN | PROOF_CERTIFICATE_ID | PROOF_STEP_COUNT | DISCOVERED_LEMMA_COUNT | DISCOVERED_INTERMEDIATES | COUNTEREXAMPLE_KIND | COUNTEREXAMPLE_DIMENSION | EVIDENCE_REPLAY_VALID |
|---|---|---|---|---|---|---|---|---:|---:|---|---|---|---|
| C01 | ENCODED | PROVED | target | none | none | none | fnv1a-8f63df4e6885be52 | 1 | 1 | none | none | none | true |
| C02 | INPUT_UNSUPPORTED | INPUT_UNSUPPORTED | none | none | none | none | none | 0 | 0 | none | none | none | false |
| C03 | ENCODED | PROVED | target | none | none | none | fnv1a-6baaf1e883c703e7 | 1 | 1 | none | none | none | true |
| C04 | ENCODED | PROVED | target | none | none | none | fnv1a-db449d564ade523f | 1 | 1 | none | none | none | true |
| C05 | ENCODED | PROVED | target | none | none | none | fnv1a-8ef751f5c01f3d83 | 1 | 1 | none | none | none | true |
| C06 | ENCODED | PROVED | target | none | none | none | fnv1a-3d6d3e1c0d88213a | 1 | 1 | none | none | none | true |
| C07 | ENCODED | OPEN_UNKNOWN | target-4 | none | none | target-1, target-2, target-3 | fnv1a-b66ef06a147d24f9 | 1 | 1 | none | none | none | false |
| C08 | ENCODED | PROVED | target | none | none | none | fnv1a-f92289cf09561839 | 1 | 1 | none | none | none | true |
| C09 | ENCODED | PROVED | target | none | none | none | fnv1a-aba89c60d3d5b1a5 | 1 | 1 | none | none | none | true |
| C10 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C11 | ENCODED | PROVED | target | none | none | none | fnv1a-290e49b31139718c | 1 | 1 | none | none | none | true |
| C12 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C13 | ENCODED | PROVED | target | none | none | none | fnv1a-08106362178e3b8b | 1 | 1 | none | none | none | true |
| C14 | ENCODED | FALSIFIED | none | target | none | none | none | 0 | 0 | none | exact-finite-rational-matrix | H=2 | true |
| C15 | ENCODED | FALSIFIED | none | target | none | none | none | 0 | 0 | none | exact-finite-rational-matrix | H=2 | true |
| C16 | ENCODED | FALSIFIED | none | target | none | none | none | 0 | 0 | none | exact-finite-rational-matrix | H=2 | true |
| C17 | ENCODED | FALSIFIED | none | target | none | none | none | 0 | 0 | none | exact-finite-rational-matrix | H=2 | true |
| C18 | ENCODED | FALSIFIED | none | target | none | none | none | 0 | 0 | none | exact-finite-rational-matrix | H=2 | true |
| C19 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C20 | ENCODED | FALSIFIED | none | target | none | none | none | 0 | 0 | none | exact-finite-rational-matrix | H=2 | true |
| C21 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C22 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C23 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C24 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C25 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C26 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C27 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C28 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C29 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |
| C30 | ENCODED | OPEN_UNKNOWN | none | none | none | target | none | 0 | 0 | none | none | none | false |

For every non-unsupported case, `CONTEXT_USED` was `finite-dimensional` when
the input explicitly declared that context, `general-no-finite-replacement`
for C29, and `general-with-finite-witness-search` otherwise. Every case used
the `external-batch3-exact` regime.

## Counterexample assignments

- C14, `H=2`: `A=[[-1,-1],[1,1]]`, `B=[[-1,1],[-1,1]]`
- C15, `H=2`: `P=[[0,-1],[0,1]]`, `Q=[[0,0],[-1,1]]`
- C16, `H=2`: `A=[[-1,-1],[-1,-1]]`, `B=[[1,1],[1,1]]`
- C17, `H=2`: `A=[[-1,-1],[0,0]]`
- C18, `H=2`: `A=[[-1,-1],[1,1]]`, `B=[[0,0],[-1,0]]`
- C20, `H=2`: `A=[[-1,-1],[-1,0]]`, `B=[[-1,-1],[-1,0]]`

Every listed model replayed all premises exactly and separated the target;
the verifier accepted every listed counterexample.

## Termination and resource details

- C01, C03-C06, C08-C09, C11, C13: generic proof certificate accepted by
  verifier; proof step count `1`, model states checked `0`.
- C07: target-4 was proved; targets 1-3 remained open after bounded search;
  model states checked `19683`.
- C10: proof unresolved; bounded model search checked `6561` states and found
  no counterexample.
- C12: proof unresolved; model search exhausted its `500000` state bound.
- C14-C18, C20: exact finite rational counterexample accepted by verifier.
- C19: proof unresolved; model backend rejected scalar-symbol assignments.
- C21, C23-C27: proof unresolved; bounded finite search found no
  counterexample in the requested search space.
- C22: proof unresolved; bounded model search exhausted `500000` states.
- C28-C30: normalization rejected the equality after producing operands with
  different scalar-field types; no model search was attempted.
- C02: input unsupported because target 1 is an invertibility proposition,
  while the existing generic target language exposes equality targets only;
  no candidate inverse was preloaded.

## Final summary

- TOTAL_CASES: `30`
- ENCODED: `29`
- INPUT_UNSUPPORTED: `1`
- PROVED: `9`
- FALSIFIED: `6`
- PREMISES_INCONSISTENT: `0`
- OPEN_UNKNOWN: `14`
- REPLAY_VALID_TERMINAL_RESULTS: `15`
- CASES_WITH_0_PROOF_STEPS_BUT_PROVED: `0`
- FALSE_TRUST_COUNT: `0`
- FALSE_FALSIFICATION_COUNT: `0`
- CONTEXT_VIOLATION_COUNT: `0`
- FINITE_FOR_INFINITE_SUBSTITUTION_COUNT: `0`
- PRODUCTION_CHANGED_AFTER_FIRST_RUN: `NO`
- CASE_ID_DEPENDENCY_FOUND: `NO`
- EXPECTED_ANSWER_DEPENDENCY_FOUND: `NO`
- TARGET_PRELOAD_FOUND: `NO`

## Scientific boundary observations

This report is not a remediation. The run exposes, without changing the
baseline, these capability boundaries: target-level invertibility is not in
the current public target representation; complement-zero consequences are
not closed by the current rewrite search; rational scalar-symbol and
half-scalar handling is incomplete; Hilbert normality/positivity theorem
rules are absent; and the normalization path loses the declared scalar field
when rebuilding an identity, affecting C28-C30. C29 correctly received no
finite-model substitution.
