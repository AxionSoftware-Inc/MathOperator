# V4-A A9.7 model-evidence trust boundary

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A9.7 hardens replay of exact finite counterexample certificates. A certificate
must describe the same typed target, declared model, exact assignment, search
policy, and evaluation values that produced it. Partial or approximate
evidence remains rejected rather than being upgraded to a falsification.

## Controls implemented

Replay now rejects:

- a wrong or ill-typed target, including a target digest mismatch;
- a declaration that does not match the target, premises, facts, and declared
  dimensions;
- an incomplete or wrongly shaped operator assignment;
- a non-exact rational matrix entry (invalid denominator sentinel);
- an entry-value domain or search-policy mismatch;
- an assignment outside the recorded exact matrix-family policy;
- a zero, inconsistent, or tampered search-bound record;
- missing, stale, or altered left/right evaluation traces;
- exact target values that do not match the independently replayed traces.

The rational model backend has no floating-point value path. `Rational::valid`
and `Matrix::valid` make that boundary explicit; an approximate value cannot be
accepted as exact model evidence. The finite-field and Gaussian-rational
complex trace APIs retain their own exact field/value checks.

## Provenance binding

Generated finite certificates now carry:

- `target_digest` bound to the typed equality;
- a search-space digest covering declaration, policy, entry domain, and bound;
- exact entry values and family policy;
- split declaration/assignment/evaluation evidence;
- exact separated target values.

Replay recomputes these relations. This protects against partial tampering;
as with any self-contained certificate, an external caller must preserve the
certificate object and its source request boundary.

## Test gate

`v4a/tests/a9_trust_boundary_tests.cpp` covers wrong-target, stale-trace,
incomplete-assignment, missing-evidence, entry-domain, and non-exact-value
negative controls. The gate passed with full V4-A Release CTest **32/32** and
an AddressSanitizer/UndefinedBehaviorSanitizer isolated test **1/1**.

## Remaining boundary

A9.8 will exercise these controls and the exact model families against a new
blind falsification batch. Passing A9.7 does not claim that finite search is
complete over all operators, dimensions, or scalar fields.
