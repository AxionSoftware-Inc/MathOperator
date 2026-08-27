# V4-A A8 semantic-property capability matrix

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

**Scope:** measured A8 implementation boundary, not a claim of general
mathematical completeness

## Reading the matrix

`AFFIRMED` means the property engine produced an authoritative premise or a
derived judgment whose dependencies replay. `UNKNOWN` is the correct result
when a required premise, relation, regime, or supported derivation is absent.
`CONFLICTED` is reserved for a trusted refuted premise on the queried
property/term. Ill-typed queries are `INVALID`.

The matrix describes reusable term shapes and context conditions. It contains
no external challenge IDs, expected answers, or evaluator classifications.

| Property | General routes implemented | Required evidence or side condition | Deliberate boundary |
| --- | --- | --- | --- |
| Normal | Direct premise; self-adjoint implication; adjoint preservation; commuting addition/composition | Normal children; Hilbert space and a supplied commutation equality for compound closure | No commutation inferred from syntax; arbitrary normal products remain `UNKNOWN` without the relation |
| Self-adjoint | Direct premise/equality; adjoint preservation; addition closure; normal idempotent closure | Child judgments for sums; Hilbert space plus normality and idempotence for the projection-style route | No self-adjointness from an arbitrary idempotence fact alone |
| Positive | Direct premise; adjoint preservation; `A* A`; addition closure | Hilbert space for `A* A` and sums; positive children for sums | No positivity inferred for an arbitrary operator or without Hilbert evidence |
| Isometric | Equality `A* A = I`; composition closure | Typed operator equality; Hilbert space for composition closure | Equality parsing is exact and does not accept a merely similar expression |
| Unitary | Isometric plus coisometric equality; adjoint preservation; composition closure; finite-dimensional endomorphism isometry route | Both equality facts for direct route; finite-dimensional regime for the finite-dimensional route | Infinite-dimensional isometry is not promoted to unitary |
| Injective | Direct premise; unitary implication; Hilbert isometry implication; finite-dimensional endomorphism/surjectivity route; composition closure | Appropriate property child; Hilbert or finite-dimensional regime where required | No one-sided inverse promotion without a valid theorem condition |
| Surjective | Direct premise; coisometric equality in Hilbert space; unitary implication; finite-dimensional endomorphism/isometry/injective routes; composition closure | Hilbert or finite-dimensional regime where required | No surjectivity inferred from unrelated range text |
| Invertible | Explicit invertibility fact/side condition; unitary implication; finite-dimensional endomorphism injective/surjective routes; composition closure | Explicit invertibility or valid child route; finite-dimensional regime for finite-dimensional implications | A candidate inverse term is not itself an invertibility proof |
| Bounded | Direct premise; zero/identity; Hilbert adjoint; bounded addition/composition/commutator/scalar multiplication; bounded inverse; Hilbert isometry/unitary | Bounded children plus Hilbert or Banach regime; bounded and invertible evidence for inverse | No boundedness from evaluator metadata or from a Banach-free Hilbert-only rule |
| Range | Explicit structured range-containment relation; direct space-bearing premise | Typed operator and target ambient space | No range computation or automatic image inference yet |
| Kernel | Explicit structured kernel-equality relation; direct space-bearing premise | Typed operator and target kernel space | No kernel computation or null-space inference yet |
| Invariant subspace | Explicit invariant-subspace relation; composition closure on the same related space | Endomorphism, invariant relation, and matching subspace | Rectangular maps and mismatched subspaces remain unavailable |
| Restriction | Typed restriction term; derivation from domain inclusion; stronger invariant-subspace route | Typed subspace, explicit inclusion `M ⊆ domain(T)`; invariant relation when using the stronger route | No automatic inclusion, restricted action evaluation, or extension theorem |

## Cross-cutting evidence results

- Property judgments carry explicit provenance: premise, derived, evaluator
  declaration, or unknown.
- Only premise and replayable derived judgments can drive positive reasoning.
- Trusted refuted premises block positive reuse for the same property and
  subject; evaluator-only refutations do not alter trusted premises.
- Derived judgments are recomputed from trusted context rather than accepted
  from a cached derived record.
- Side conditions and space relations have explicit `Satisfied`, `Missing`,
  and `Incompatible` states.
- `property_rules::inspect` exposes the status-aware boundary, while the
  existing `find` API remains compatible and returns only affirmed judgments.

## Evidence and acceptance gates

The A8 implementation is covered by the schema, semantic, bijection,
boundedness, range/kernel/restriction, composition/invalidation, and
negative/missing regression families. The complete V4-A Release CTest is
**25/25**. The A8.7 negative/missing target also passed its sanitizer run
**1/1**.

The next capability expansion is A9 exact model backends. A8 does not claim
automatic theorem discovery, arbitrary range/kernel calculation, or a
general infinite-dimensional model search.

