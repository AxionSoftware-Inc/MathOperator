# V4-A External Blind Challenge — Batch 2 final run

This report is the post-remediation run of B01-B20 through the same generic
proof, verifier, and semantically admissible exact-model policy. The runner
did not read expected classifications and contains no case-specific
production rule.

Input fixture: `batch2_b01_b20_inputs.md`
Input SHA-256: `72eeb65b4a521afb447a7015fb870fe86216825ac3fbf25755d6ca6f4335f6b3`
Baseline report: `batch2_baseline_results.md`

## Raw result fields

| Case | ENCODING_STATUS | TERMINAL | TARGET_PROVED | TARGET_FALSIFIED | OPEN_OR_UNKNOWN | PROOF_STEPS | COUNTEREXAMPLE_DIMENSION | EVIDENCE_REPLAY_VALID |
|---|---|---|---|---|---|---:|---|---|
| B01 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B02 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B03 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B04 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B05 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B06 | ENCODED | PROVED | target-1, target-2 | none | none | 2 | none | true |
| B07 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B08 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B09 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B10 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B11 | ENCODED | FALSIFIED | none | target | none | 0 | H=2 | true |
| B12 | ENCODED | FALSIFIED | none | target | none | 0 | H=2 | true |
| B13 | ENCODED | FALSIFIED | none | target | none | 0 | H=2 | true |
| B14 | ENCODED | FALSIFIED | none | target | none | 0 | H=2 | true |
| B15 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B16 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B17 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B18 | ENCODED | OPEN/UNKNOWN | none | none | target | 0 | none | false |
| B19 | ENCODED | PROVED | target | none | none | 1 | none | true |
| B20 | ENCODED | PROVED | target | none | none | 1 | none | true |

## Counterexample assignments

- B11, `H=2`: `A=[[-1,-1],[-1,-1]]`, `B=[[-1,0],[0,-1]]`,
  `C=[[-1,-1],[-1,0]]`
- B12, `H=2`: `A=[[-1,-1],[1,1]]`, `B=[[-1,1],[-1,1]]`
- B13, `H=2`: `P=[[0,-1],[0,1]]`, `Q=[[0,0],[-1,1]]`
- B14, `H=2`: `A=[[-1,-1],[-1,-1]]`, `B=[[-1,-1],[-1,0]]`

Each listed counterexample is an exact rational model satisfying all input
premises and violating the target; verifier replay returned `true`.

## Per-case termination reasons

- B01-B10, B15-B17, B19-B20: generic proof certificate accepted by verifier.
- For these proved targets, `DISCOVERED_INTERMEDIATES` is the accepted target
  itself; B06 records `target-1, target-2` independently.
- B11-B14: exact finite rational model satisfies premises and separates target.
- B18: no replayable typed derivation; finite model search is not semantically
  admissible because the input explicitly forbids a finite-dimensional
  replacement.
- For B11-B14 and B18, `DISCOVERED_INTERMEDIATES` is `none`.

## Summary

- ENCODED_COUNT: `20`
- INPUT_UNSUPPORTED_COUNT: `0`
- PROVED_COUNT: `15`
- FALSIFIED_COUNT: `4`
- OPEN_UNKNOWN_COUNT: `1`
- REPLAY_VALID_COUNT: `19`
- PRODUCTION_CHANGED_AFTER_FREEZE: `YES` (only after the preserved baseline,
  for the generic remediation recorded in the V4 branch)
- CASE_SPECIFIC_RULES_FOUND: `NO`
- EXPECTED_ANSWER_DEPENDENCY_FOUND: `NO`
- CASE_ID_DEPENDENCY_FOUND: `NO`
