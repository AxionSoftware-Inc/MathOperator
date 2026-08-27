# V4-A A8.3 bijection and isometry judgments

**Status:** DONE

**Branch:** `development/math-core-v4-remediation`

**Scope:** add typed, replayable judgments for isometric, unitary, injective,
surjective, and invertible operators, with finite- versus infinite-dimensional
consequences kept explicit.

## Implemented rules

`v4a/include/opforge/v4a/property_rules.hpp` and
`v4a/src/property_rules.cpp` now recognize or derive:

- `A* A = I` as an isometry;
- `A A* = I` as a surjectivity witness under a Hilbert-space regime;
- an isometry as injective under a Hilbert-space regime, including infinite
  dimensional spaces;
- a finite-dimensional isometric endomorphism as unitary, surjective, and
  invertible;
- a unitary operator as injective, surjective, and invertible;
- unitary transport through adjoint;
- explicit/fact/side-condition invertibility as an authoritative invertible
  judgment.

The inverse goal path now consults the authoritative invertible judgment, so
an explicit unitary or a sound finite-dimensional derivation can satisfy an
invertibility goal and replay under the same context.

## Finite/infinite boundary

The engine does not infer surjectivity, unitarity, or invertibility from an
isometry merely because the operator is typed or because a Hilbert regime is
present. Those consequences require a finite-dimensional endomorphism (or an
explicit unitary judgment). A rectangular coisometry is not marked injective
or invertible without further evidence. Missing and incompatible regime
conditions remain unresolved.

## Trust and replay

Property-premise, derived, equality-premise, and explicit side-condition
records retain their provenance. Derived records carry the canonical source
judgment; `property_rules::replay` recomputes the route and rejects a changed
rule or stale record. Evaluator declarations and unknown records remain
non-authoritative.

## Tests and gate

`a8_bijection_property_tests.cpp` covers infinite-dimensional controls,
finite-dimensional endomorphism closure, rectangular coisometry, explicit
unitary transport, invertibility-goal integration, and tampered replay. The
complete isolated V4-A suite passes **21/21** in Release mode. The test
assertions use runtime failure checks for state-changing and negative cases,
so the gate is active even when `NDEBUG` is enabled.

A8.3 is complete. The next task is A8.4: boundedness and Hilbert/Banach
regime propagation.
