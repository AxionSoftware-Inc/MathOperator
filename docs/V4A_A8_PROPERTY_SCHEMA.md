# V4-A A8.1 property-judgment schema

**Status:** DONE

**Branch:** `development/math-core-v4-remediation`

**Scope:** define the typed semantic-property record and its provenance
boundary. Later A8 milestones extend the record with space-bearing judgments;
this document remains the schema baseline.

## Record model

`v4a/include/opforge/v4a/property.hpp` and
`v4a/src/property.cpp` define `property::PropertyJudgment`.

| Field | Meaning |
| --- | --- |
| `PropertyKind` | Normal, self-adjoint, positive, isometric, unitary, injective, surjective, invertible, bounded, range, kernel, invariant-subspace, or restriction |
| `PropertyStatus` | `Affirmed`, `Refuted`, or `Unknown` |
| `PropertyProvenance` | `Premise`, `Derived`, `EvaluatorDeclaration`, or `Unknown` |
| `subject` | A well-typed operator term; scalar, space, invalid, and null subjects are rejected |
| `related_space` | Optional for ordinary properties; required and typed as a space for range, kernel, invariant-subspace, and restriction judgments |
| `evidence` | Source or evidence label preserved in canonical form |
| `derivation_rule` | Required for derived judgments |
| `dependencies` | Canonical dependency references for a derived judgment |

The truth status and provenance are independent. Thus an evaluator may carry
an `Unknown` classification without being the same record as an engine-side
unknown, and an evaluator affirmation remains non-authoritative.

## Trust boundary

Only valid `Premise` and `Derived` judgments are authoritative. Their
affirmed/refuted forms are exposed separately through
`usable_for_positive_reasoning()` and `usable_for_negative_reasoning()`.
`EvaluatorDeclaration` and provenance `Unknown` are deliberately excluded
from both proof-admission helpers. `ProofContext::add_property` rejects
malformed records and includes accepted records in the deterministic context
canonical, but the existing proof kernel does not consume property judgments
until the later A8 semantic-rule milestones.

Regime assumptions (`HilbertSpace`, `BanachAlgebra`, and
`FiniteDimensional`) remain explicit `SideCondition` records. Space-specific
obligations such as inclusion, invariance, range containment, and kernel
identification are separate `SpaceRelation` records in `ProofContext`; they
are never inferred from a space label alone.

## Tests and gate

`a8_property_schema_tests.cpp` covers authoritative premise/derived records,
evaluator and unknown separation, refutations, invalid subjects, missing
derivation payloads, deterministic context integration, and the assertion
that evaluator metadata cannot prove an equality. The isolated V4-A suite
passes **19/19**.

A8.1 is complete. The next task is A8.2: semantic judgment implementation
for normal, self-adjoint, positive, and adjoint-related properties.
