# V4-A A8.6 — Property composition and invalidation

**Status:** DONE

**Branch:** `development/math-core-v4-remediation`

## Composition closure

The property kernel now derives reusable composition results from authoritative
child judgments rather than relying on challenge-specific expressions:

- self-adjoint addition;
- positive addition under an explicit Hilbert-space regime;
- isometric composition under an explicit Hilbert-space regime;
- unitary, injective, surjective, and invertible composition;
- invariant-subspace composition when both factors preserve the same space.

Existing bounded, normal, and other A8 closures remain active. Every new
derived judgment includes its child judgments, and Hilbert-dependent rules
also include the selected regime evidence. The result is deterministic and
replayable.

## Invalidation and trust boundary

- A trusted `Refuted` premise for the same property and subject blocks every
  positive route for that subject. The engine returns unresolved rather than
  choosing an affirmative fact by insertion order.
- A refuted child invalidates a derived property of its composition, and a
  refuted composite invalidates its old certificate directly.
- Evaluator-only refutations do not override trusted premises.
- `Derived` records stored in a context are treated as cache metadata, not as
  proof premises. The kernel recomputes the derivation from trusted premises;
  forged or stale cache entries therefore cannot create a property.
- Space-relation conflicts are checked through their structured relation
  state, so an incompatible relation invalidates dependent invariant results.

These controls preserve the epistemic boundary: contradiction and stale
evidence become `OPEN`/unresolved, never a stronger claim.

## Tests and gate

`a8_composition_invalidation_tests.cpp` covers the generic closure families,
invariant-subspace composition, direct contradiction invalidation, child
invalidation, stale replay, derived-cache rejection, evaluator isolation,
and space-bearing range conflict.

The full Release CTest suite passed **24/24**. The new A8.6 target also passed
under ASAN/UBSAN. Prior A0–A8.5, model, verifier, scheduler, and preserved
external blind tests remained green.

## Deliberate boundary

This milestone does not infer arbitrary property negations from the absence of
a premise, and it does not resolve contradictions by confidence or recency.
Broader negative/missing-side-condition regression families are the next A8.7
task.
