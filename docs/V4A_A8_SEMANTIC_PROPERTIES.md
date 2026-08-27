# V4-A A8.2 semantic property judgments

**Status:** DONE

**Branch:** `development/math-core-v4-remediation`

**Scope:** implement the first sound semantic-property closure on top of the
A8.1 provenance schema. The rules are typed, bounded by explicit regime
conditions where required, and replayable. This milestone does not claim a
general positivity decision procedure or complete operator theory.

## Implemented module

`v4a/include/opforge/v4a/property_rules.hpp` and
`v4a/src/property_rules.cpp` provide:

- direct normal and self-adjoint recognition from equality premises;
- authoritative explicit property-premise lookup;
- self-adjoint implies normal;
- normal/self-adjoint/positive transport through adjoint;
- normality of a two-child sum or composition when both children are normal,
  commute, and the Hilbert-space side condition is satisfied;
- self-adjointness of a normal idempotent under the Hilbert-space side
  condition;
- positivity of `A* A` under the Hilbert-space side condition;
- deterministic `property_rules::replay` for every derived judgment.

The proof kernel consumes authoritative normal and self-adjoint judgments
through a dedicated `property_judgment_match` path. The old equality-premise
recognizers remain as a compatibility path, so existing V4-A contexts do not
need to be rewritten in one step.

## Trust and fail-closed behavior

`EvaluatorDeclaration` and provenance `Unknown` are ignored by property
lookup. They cannot produce a proof. Derived judgments carry the canonical
dependencies of the judgments used to create them; changing the rule,
subject, or provenance causes replay to fail. Hilbert-dependent closure does
not run when the side condition is missing or explicitly incompatible.

An arbitrary operator is not marked positive merely because it is typed. A
positive premise is accepted explicitly, its adjoint transport is derived,
and the standard `A* A` constructor is handled under the declared Hilbert
regime. Broader order, spectrum, range, and kernel rules remain later A8
work.

## Tests and gate

`a8_semantic_property_tests.cpp` covers explicit property consumption,
evaluator isolation, direct and derived normality, self-adjoint and adjoint
closure, recursive commuting products, normal-idempotent closure, positive
transport, `A* A` positivity, tampered replay, arbitrary-positive negative
control, and an incompatible Hilbert regime. The complete isolated V4-A
suite passes **20/20**.

A8.2 is complete. The next task is A8.3: isometric, unitary, injective,
surjective, and invertible judgments with finite/infinite consequences kept
separate.
