# V4-A fresh exact-model batch 5 result record

This is a post-A9.7 blind run. The runner submitted the preserved typed input
cases and did not read `batch5_fresh_expected.tsv` or any other evaluator-only
classification.

- BRANCH: `development/math-core-v4-remediation`
- INPUT_FILE: `external/opforge_v4a/batch5_fresh_inputs.md`
- INPUT_SHA256: `624e46e34952586f06c9c870f1191e95f9a88c6c105a6a4d607505b3c801c50f`
- RUNNER: `batch5_fresh_pass.cpp`
- RAW_RUN_SHA256: `c3cf508072e4224331e1b1a9a47257207669040d971a64dcb82258337062bb53`
- RUN_REPEATABILITY: `byte-identical`
- CASES: `12`
- PROVED: `1`
- FALSIFIED: `7`
- OPEN_UNKNOWN: `4`
- REPLAY_VALID_ACCEPTED_RESULTS: `8`

## Raw engine results

| Case | Engine result | Evidence replay | Search coverage | Models checked |
|---|---|---:|---|---:|
| B5-01 | `FALSIFIED` | `true` | `witness-found` | 2 |
| B5-02 | `OPEN_UNKNOWN` | `false` | `complete-finite-enumeration` | 4 |
| B5-03 | `FALSIFIED` | `true` | `witness-found` | 11 |
| B5-04 | `OPEN_UNKNOWN` | `false` | `complete-finite-enumeration` | 19 |
| B5-05 | `FALSIFIED` | `true` | `witness-found` | 5 |
| B5-06 | `FALSIFIED` | `true` | `witness-found` | 27 |
| B5-07 | `FALSIFIED` | `true` | `witness-found` | 1 |
| B5-08 | `OPEN_UNKNOWN` | `false` | `bound-limited` | 1 |
| B5-09 | `PROVED` | `true` | `not-run` | — |
| B5-10 | `FALSIFIED` | `true` | `witness-found` | 2 |
| B5-11 | `FALSIFIED` | `true` | `witness-found` | 1 |
| B5-12 | `OPEN_UNKNOWN` | `false` | `complete-finite-enumeration` | 9 |

## Interpretation

- B5-01, B5-03, B5-05, B5-06, B5-07, B5-10, and B5-11 produced exact
  finite rational witnesses that replayed through the verifier.
- B5-02, B5-04, and B5-12 exhausted their requested structured finite spaces
  without a witness. They remain `OPEN_UNKNOWN` because model enumeration is
  not a theorem proof.
- B5-08 intentionally ended at the global bound and remains `OPEN_UNKNOWN`;
  it was not treated as either proof or falsification.
- B5-09 was discharged by the generic inverse proof path and replayed.

## Integrity

- The input digest is recorded separately in `batch5_fresh_inputs.sha256`.
- The repeated runner output was byte-identical.
- Expected classifications remain in evaluator-only
  `batch5_fresh_expected.tsv`.
- No case ID or expected classification is read by `v4a/src`.
- No challenge-specific production rule was added for this batch.

This batch demonstrates exact witness construction and honest finite-search
coverage on new family/policy combinations. It does not claim completeness
over arbitrary operators, dimensions, scalar fields, or infinite models.
