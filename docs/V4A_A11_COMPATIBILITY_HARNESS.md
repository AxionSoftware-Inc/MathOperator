# V4-A A11.1 frozen V3.9 compatibility harness

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Boundary

The compatibility harness lives under `compatibility/v4a_v3_9/`, outside
`v4a/src`. It resolves the exact frozen reference
`math-core-v3.9.0-hardened` at commit
`4a737709000afa279ed582726ab928a19599c5df`, creates a temporary detached git
worktree, builds the V3.9 targets from that worktree, runs them through CTest,
and removes the temporary worktree afterward.

The V3.9 source, evaluator semantics, and release evidence are therefore not
modified by the harness. V4 production reasoning is not linked into the
baseline run. The frozen external evaluator data stays in the temporary V3.9
worktree and is outside `v4a/src`.

## Frozen suite

The durable target list is recorded in
[`../compatibility/v4a_v3_9/suite_manifest.tsv`](../compatibility/v4a_v3_9/suite_manifest.tsv):

- six V3.9 core algebra, normalization, proof, model, verification, and
  scheduler tests;
- the frozen X01-X12 evaluator;
- the frozen hard-batch evaluator.

The harness does not compare V4 outcomes yet. That comparison, including
classification and epistemic-state parity, is A11.2.

## Result

The compatibility boundary passed **8/8** targets from the exact frozen
commit. The generated result manifest records each target’s PASS/FAIL status.
The standalone harness CTest is the A11.1 gate. The Release and isolated
ASan/UBSan harness runs each passed **1/1**. Outcome and epistemic-state parity
with V4 are intentionally deferred to A11.2.
