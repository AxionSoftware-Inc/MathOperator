# V4-A R.3 fresh-blind generalization and leakage confirmation

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

**Review date:** 2026-08-27

## Gate

The durable gate is
`compatibility/v4a_v3_9/run_fresh_blind_generalization_gate.sh`. It checks
the immutable input digests for four fresh batches, runs each production-linked
runner twice, requires byte-identical output, validates the result/evidence
record shape, and invokes the independent production leakage/isolation scan.
It does not open evaluator-only expected-classification files.

## Results

The dedicated gate passed with input digest count **4**, runner count **4**,
and leakage isolation **PASS**:

| Fresh runner | Cases | Accepted proof/falsification | Open/unknown | Repeat |
| --- | ---: | ---: | ---: | --- |
| A7 fresh | 10 | 6 | 4 | byte-identical |
| Batch 4 hard | 15 | 14 | 1 | byte-identical |
| Batch 5 exact-model | 12 | 8 | 4 | byte-identical |
| Batch 6 post-freeze | 12 | 11 | 1 | byte-identical |

Every accepted `PROVED` or `FALSIFIED` result carried replay-valid evidence;
unresolved results remained `OPEN_UNKNOWN`. The gate therefore confirms
transfer of the measured generic capability across fresh structures and exact
model families, while preserving honest unresolved boundaries.

## Leakage boundary

- Production scanning covered `v4a/src`, `v4a/include`, and the linked
  `libopforge_v4a_algebra.a` archive.
- Case IDs, evaluator artifacts, filesystem ingress, target preload, and
  evaluator-only strings all passed the fail-closed scan.
- The fresh runners use typed inputs and declared contexts/models only;
  evaluator comparison files remain outside the production link path.
- `batch4_hard_inputs.md` now has a separate immutable SHA-256 record in
  `batch4_hard_inputs.sha256`.

## Decision

R.3 is complete. The result supports the measured V4-A generalization claim;
it does not claim universal theorem proving or completeness over arbitrary
operators, dimensions, scalar fields, or infinite models. R.4 is the final
measured-scope tag step.
