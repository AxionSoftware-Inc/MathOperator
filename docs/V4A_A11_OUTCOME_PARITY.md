# V4-A A11.2 V3.9 outcome and epistemic-state parity

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Comparison boundary

The parity runner is outside `v4a/src` at
`compatibility/v4a_v3_9/compare_outcomes.sh`. It obtains the observed V3.9
output from the exact frozen-tag harness and obtains the V4-A output from the
ordinary external runners. It normalizes only the declared outcome fields:

`(case ID, ENGINE_RESULT, EVIDENCE_REPLAY_VALID)`

The comparator validates one row per case on each side, sorts by case ID, and
fails on any classification, replay flag, missing case, or duplicate case
difference. It does not provide V4 production reasoning with evaluator data.

## Result

The exact frozen V3.9 reference
`math-core-v3.9.0-hardened` at commit
`4a737709000afa279ed582726ab928a19599c5df` matched V4-A for **27/27** cases:

- X01-X12: 12/12 parity;
- H01-H15: 15/15 parity;
- classification parity: PASS;
- evidence replay flag parity: PASS.

The standalone outcome-parity CTest passed **1/1**. The generated manifest is
`build-v4a-v3-9-compat/v3_9_v4_parity.tsv` and records the frozen reference,
comparison mode, and `case_count=27`.

## Interpretation

This is measured parity for the preserved V3.9 external suite, not proof that
V4 solves all mathematics or that every V3.9 capability is generalized. The
preserved rerun and answer-blindness gate is recorded in
[`V4A_A11_PRESERVED_RERUN.md`](V4A_A11_PRESERVED_RERUN.md); the next gate is
the post-freeze unseen blind batch under A11.4.
