# V4-A R.1 release-record review

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

**Review date:** 2026-08-27

## Review scope

This review checks that the V4-A phase register is complete, every completed
phase has a durable record, unresolved mathematical boundaries are visible,
and the V3.9 freeze/reference boundary has not been silently crossed. It is a
release review, not a new reasoning implementation step.

## Register and evidence audit

- Every phase row A0-A11.8 in
  [`V4A_EXECUTION_CHECKLIST.md`](V4A_EXECUTION_CHECKLIST.md) is `DONE`.
- No phase row is silently `TODO`, `BLOCKED`, or `DEFERRED`.
- All checklist result-record links resolve to files in the repository.
- The measured capability record reports 111 observed cases: 72 proved, 28
  falsified, 11 open/unknown, and 100/100 accepted evidence replays valid.
- Release V4-A CTest is **43/43**; fresh ASan/UBSan is **43/43**.
- Compatibility CTest is **6/6**; V3.9/V4-A outcome and replay parity is
  **27/27**.
- Leakage/evaluator isolation scans are PASS, and the 12-case deterministic
  external rerun is byte-identical.

## Unresolved boundaries carried forward

The following are explicit scope limits, not omitted tasks:

- one-sided inverse claims without finite-dimensional, injective, or
  surjective evidence remain open in the infinite-dimensional regime;
- finite-model results are relative to their declared dimension, exact scalar
  domain, matrix family, candidate policy, and hard model bound;
- infinite counterexample synthesis is currently limited to the exact
  unilateral-shift family;
- bounded proof planning does not invent missing semantic assumptions or
  search an unrestricted theorem space;
- automatic restriction inclusion, range/kernel computation, extension
  theorems, Atlas lookup, and indexed-family APIs are outside the measured
  scope;
- missing premises, incompatible regimes, and unsupported scalar-symbol model
  assignments remain visible as unresolved/unsupported states.

These limits are recorded in
[`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md) and
are not converted into false proofs or falsifications.

## V3.9 and ancestry check

The frozen references resolve as follows:

- original `math-core-v3.9.0` peeled commit:
  `c6da3b83ebea12903e7fd52b1bde4e3568242abd`;
- hardened `math-core-v3.9.0-hardened` commit: `4a737709000afa279ed582726ab928a19599c5df`;
- V4 branch common ancestor with the hardened reference:
  `c6da3b83ebea12903e7fd52b1bde4e3568242abd`.

The V4 remediation branch uses the frozen hardened V3.9 tree as a
reference-only compatibility target; the harness builds it in a detached
worktree. The V4 branch is intentionally a sibling from the original V3.9
freeze ancestor rather than a descendant of the later hardened tag. This
matches the isolated V4 architecture and is confirmed by the R.2 record in
[`V4A_R2_REFERENCE_ANCESTRY.md`](V4A_R2_REFERENCE_ANCESTRY.md).

The protected V3 paths (`CMakeLists.txt`, `src/`, `include/`, `evaluation/`,
and `tests/`) have **no drift** from the V4 branch base. The V3.9 frozen suite,
parity comparison, preserved reruns, post-freeze batch, leakage scan, and
determinism gate all passed through the compatibility harness.

## Decision

R.1 is complete: no silently incomplete phase or unexplained release-gate
failure was found. This does not yet freeze/tag V4-A. The remaining release
tasks are R.2 reference/ancestry confirmation, R.3 fresh-blind and leakage
confirmation, and R.4 measured-scope tagging.
