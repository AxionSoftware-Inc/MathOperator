# V4-A A7 fresh blind batch — result record

**Input:** `a7_fresh_inputs.md`

**Input SHA-256:** `c7566bf8509445cc981d82352606aa24591056a7c4e216e6ac662b7dc905ef7b`

**Runner:** `a7_fresh_batch_pass.cpp`

**Scope:** post-A7 fresh structures only. The runner builds generic typed
terms, proof contexts, and exact-model requests; it does not read this
record or `a7_fresh_expected.tsv`.

## Observed engine results

| Case | Engine result | Evidence replay | Observation |
| --- | --- | --- | --- |
| F01 | `PROVED` | valid | Five-factor normal product |
| F02 | `PROVED` | valid | Degree-ten polynomial through two similarities |
| F03 | `PROVED` | valid | Recursive commutation through inverse of a four-component sum |
| F04 | `PROVED` | valid | Divisible nilpotent power (`15` to `3`) |
| F05 | `OPEN_UNKNOWN` | not accepted | Non-divisible nilpotent control (`10` to `3`) |
| F06 | `OPEN_UNKNOWN` | not accepted | Missing invertibility |
| F07 | `OPEN_UNKNOWN` | not accepted | Explicitly incompatible finite-dimensional regime |
| F08 | `OPEN_UNKNOWN` | not accepted | Explicitly incompatible Hilbert regime |
| F09 | `PROVED` | valid | Degree-four polynomial of a composite similarity core |
| F10 | `FALSIFIED` | valid | Exact finite rational counterexample replay |

**Summary:** 5 `PROVED`, 1 `FALSIFIED`, 4 `OPEN_UNKNOWN`; all 10 cases
returned a replay-valid accepted status or a correctly unresolved status.

## Leakage and ablation checks

- `CASE_ID_DEPENDENCY_FOUND: NO` in `v4a/src` and `v4a/include`.
- `EXPECTED_ANSWER_DEPENDENCY_FOUND: NO` in `v4a/src` and `v4a/include`.
- `a7_fresh_expected.tsv` is evaluator-only and is not opened by the runner.
- No target-specific production rule was added for this batch.
- A7 generalization is exercised by new degree, arity, nesting, side-condition,
  and exact-falsification structures not present in the prior fixture runners.

## Gate

The fresh batch is accepted as the A7.8 generalization gate. The result does
not claim universal theorem-proving coverage; the four open controls are
intentional evidence-sensitive outcomes.
