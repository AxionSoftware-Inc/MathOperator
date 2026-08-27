# V4-A A8.5 — Range, kernel, and restriction judgments

**Status:** DONE

**Branch:** `development/math-core-v4-remediation`

## Scope

A8.5 adds the missing typed boundary for space-specific operator reasoning.
The implementation keeps an operator term separate from the space relation
that describes its range, kernel, invariant subspace, or restriction domain.
This prevents a named space from being treated as a proved subspace without
evidence.

The new `SpaceRelation` records are:

- `Inclusion(M, H)`: an explicit subspace inclusion `M ⊆ H`;
- `InvariantSubspace(T, M)`: an explicit invariance fact for `T` and `M`;
- `RangeContainedIn(T, R)`: an explicit `Ran(T) ⊆ R` statement;
- `KernelEqual(T, K)`: an explicit `ker(T) = K` statement.

Each relation has a state (`Satisfied`, `Missing`, or `Incompatible`) and an
evidence label. A relation is accepted only when its involved terms/types are
structurally valid. `ProofContext` includes these relations in its canonical
identity, so context changes are visible to replay and scheduler keys.

## Typed restriction

`Term::restriction(T, M)` is a structural constructor. If `T : H → W` and
`M` is a known space, its type is `M → W`. The constructor itself does not
claim that `M ⊆ H`; `PropertyKind::Restriction` is derived only after an
explicit `Inclusion(M, H)` relation is present.

If an explicit `InvariantSubspace(T, M)` relation is also present, the
restriction judgment records both dependencies and uses the
`restriction-to-invariant-subspace` rule. Without it, the more general
domain-restriction rule is used. No extension uniqueness or endomorphic
restriction claim is inferred from the constructor alone.

## Range, kernel, and invariance

`PropertyKind::Range`, `Kernel`, and `InvariantSubspace` are space-bearing
judgments. They are returned from their corresponding trusted relations and
carry the related space in `PropertyJudgment::related_space`. There is no
automatic claim that an arbitrary operator has a known range or kernel.

Evaluator declarations and unknown records remain non-authoritative. Missing
or incompatible relations leave lookup unresolved; they cannot produce a
proof or a restriction candidate. Ill-typed restriction children and unknown
subspace witnesses are rejected by the A1 type layer.

## Tests and gate

`a8_range_kernel_restriction_tests.cpp` covers structural restriction typing,
explicit inclusion gating, range/kernel/invariant relation lookup, invariant
restriction routing, stale evidence replay, missing and incompatible
relations, malformed space-bearing judgments, and evaluator/unknown
isolation.

The full Release CTest suite passed **23/23**. The prior A8.1–A8.4 tests and
all preserved external/model/verifier/scheduler tests remained green.

## Deliberate boundary

This milestone does not synthesize range or kernel descriptions from matrices,
nor does it decide subspace inclusion from names or numerical approximations.
Those obligations require explicit structured evidence or later exact-model
backends. A8.6 addresses property composition and invalidation.
