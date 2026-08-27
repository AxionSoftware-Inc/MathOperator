# V4-A A11.6 certificate trust-boundary controls

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Coverage

The dedicated regression is
`v4a/tests/a11_trust_boundary_tests.cpp`. It exercises the verifier together
with the proof and exact-model replay APIs; no external evaluator data is
used.

The test covers:

- acceptance and replay of a valid typed proof certificate;
- rejection of a proof certificate for a wrong target;
- rejection under a changed context or wrong regime;
- rejection of tampered proof theory metadata and missing evidence;
- acceptance and replay of an exact counterexample certificate;
- rejection of wrong-target, stale-context, wrong-regime, and tampered-model
  counterexample evidence;
- rejection of mixed proof/counterexample evidence;
- finite-dimensional one-sided-inverse reasoning only when the finite regime
  premise is present;
- Hilbert-space property reasoning only when the Hilbert premise is present;
- Banach-algebra commutator contradiction only when the Banach premise is
  present;
- fail-closed behavior for explicitly incompatible finite, Hilbert, and
  Banach regimes.

## Result

- dedicated A11.6 Release CTest: **1/1 passed**;
- full V4-A Release CTest: **42/42 passed**;
- dedicated A11.6 fresh ASan/UBSan CTest: **1/1 passed**;
- full V4-A fresh ASan/UBSan CTest: **42/42 passed**.

The trust boundary therefore accepts only evidence replayed under the exact
requested target, context, regime, and certificate theory. Missing or
incompatible side conditions remain unresolved rather than being promoted to
proof. The deterministic, sanitizer, and resource-bound follow-up is recorded
in [`V4A_A11_DETERMINISM_RESOURCE.md`](V4A_A11_DETERMINISM_RESOURCE.md), and
the measured capability/limitation report is recorded in
[`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md). The
next gate is R.1, the release-record review.
