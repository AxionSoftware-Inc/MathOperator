# V4-A R.2 V3.9 reference and ancestry confirmation

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Guard

The compatibility guard is
`compatibility/v4a_v3_9/run_reference_integrity.sh`. It verifies the exact
frozen references, required files in the frozen tree, the V4/frozen common
ancestor, and protected V3-path drift from the V4 branch base. It does not
modify or link the frozen V3.9 tree into V4 production reasoning.

## Confirmed identities

- original `math-core-v3.9.0` peeled commit:
  `c6da3b83ebea12903e7fd52b1bde4e3568242abd`;
- hardened `math-core-v3.9.0-hardened` commit:
  `4a737709000afa279ed582726ab928a19599c5df`;
- V4 branch common ancestor with the hardened reference:
  `c6da3b83ebea12903e7fd52b1bde4e3568242abd`.

The V4 remediation branch is intentionally a sibling from the original V3.9
freeze ancestor, while the later hardened V3.9 tag is the frozen reference
target. The compatibility harness checks out the hardened tag in a detached
temporary worktree and runs the V3.9 suite independently. This is the
reference/ancestry arrangement approved for V4-A; it is not a mutation of the
frozen baseline.

## Results

- exact hardened reference resolution: **PASS**;
- original V3.9 reference resolution: **PASS**;
- frozen tree required V3 files: **PRESENT**;
- V4/frozen common ancestor: **PASS**;
- protected V3-path drift from V4 base: **NONE**;
- full compatibility CTest after adding the guard: **7/7 passed**;
- frozen V3.9 internal targets remain **8/8 passed**.

R.2 is complete. V3.9 remains reference-only and unchanged; R.3 is the next
release task: confirm fresh-blind generalization and no leakage.
