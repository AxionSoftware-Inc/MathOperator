# V4-A A7.1 proof-kernel audit

**Status:** DONE

**Audited branch:** `development/math-core-v4-remediation`

**Audit point:** commit `8fc8d841ce1cc6fb93628ce0e77cf089ab5ada`

**Scope:** identify genuine degree/arity limitations before changing the
V4-A proof kernel. Binary constructors are part of the current AST grammar;
they are not automatically defects. The defect is a proof path that accepts
only one surface shape when an equivalent recursively structured term should
be handled by the same generic rule.

## Already generic and retained

- The AST is recursive. Nested additions and compositions are represented as
  binary trees, so a three-or-more-factor expression is not a new constructor
  arity.
- `normalization::from_term` recursively expands addition, composition,
  scalar multiplication, adjoint, and commutator terms into a typed
  noncommutative polynomial.
- `proof::power_of` recursively recognizes arbitrary repeated compositions;
  it is not limited to a fixed exponent.
- `proof::structural_replace` traverses every current term constructor and
  preserves the constructor type while replacing a proved subterm.
- Existing tests already cover nested sums, three-factor products,
  degree-six polynomial transport, and derived nilpotence. These tests are
  regression controls, not proof that all A7 closure is complete.

## Genuine A7 boundaries

| Boundary | Current location | Why it is a limitation | A7 replacement |
| --- | --- | --- | --- |
| Similarity recognition requires exactly three flattened factors | `v4a/src/proof.cpp`, `similarity_relation` | A conjugation written with additional associative factors is rejected even when the same typed inverse boundary is present | Recognize a typed prefix/suffix inverse pair over an arbitrary product and transport recursively |
| Commutation closure combines only pairs of facts in one materialization pass | `v4a/src/proof.cpp`, `expanded_facts` | A sum/product with three or more independently commuting components is not closed generically | Build recursive commutation closure from a normalized factor/term set |
| Some semantic rules inspect one binary surface node | `v4a/src/proof.cpp`, `hilbert_property_match` and related helpers | Nested terms can be handled by normalization but property derivation may stop at the outer binary node | Derive properties over normalized recursive structure with explicit premises |
| Side conditions are partly encoded as context booleans and helper predicates | `ProofContext` and private helpers | The result does not expose whether a condition was supplied, derived, incompatible, or absent | Introduce typed side-condition evidence objects and certificate steps |
| Rewrite search has a fixed state bound | `v4a/src/proof.cpp`, `closure` | This is an intentional resource limit, but it is not yet part of a first-class search outcome | Preserve the bound and expose accounting through A10 rather than treating exhaustion as failure/proof |
| Affine resolvent and commutator recognition intentionally target declared law shapes | `v4a/src/proof.cpp` | These are valid specialized laws, but they must not be mistaken for universal polynomial reasoning | Keep them as named theory rules and route broader forms through generic A7 closure |

## A7 invariants

1. Every new derivation recurses over the complete term grammar or explicitly
   reports an unsupported fragment.
2. Composition remains associative only through the declared normalization
   theory; factor order is never silently commuted.
3. A proof rule cannot manufacture an invertibility, commutation, property,
   or regime premise from the target expression.
4. Every accepted A7 proof has a deterministic certificate that replays under
   the same typed context, regime, and theory.
5. A missing or incompatible side condition remains unresolved/rejected; it
   never becomes a proof through a score or a pattern name.
6. Resource exhaustion remains distinguishable from relative exhaustion and
   from mathematical falsity.
7. No production source may contain external case identifiers, expected
   classifications, or evaluator-only data.

## A7 implementation order after this audit

1. Generalize similarity recognition and transport without changing the
   existing certificate contract.
2. Generalize commutation/property closure over recursive normalized terms.
3. Introduce explicit side-condition records at the proof-kernel boundary.
4. Add fresh higher-degree, higher-arity, negative, missing-premise, and
   wrong-regime tests.
5. Run a new blind batch and only then mark A7 complete.

The audit is complete. The next task is `A7.2`.

## A7.2 result

`proof::substitute` now exposes the audited recursive traversal as a typed
operation with `Applied`, `Unchanged`, and `Rejected` outcomes. It validates
the source, replacement, replacement type, and rebuilt result. The matching
`proof::replay` call recomputes the substitution and rejects a changed result
or changed status.

The A7.2 test covers nested addition, scalar multiplication, composition,
adjoint, inverse candidate, commutator, zero/identity leaves, scalar-leaf
replacement, no-match behavior, wrong-type rejection, and certificate replay.
The isolated V4-A build and complete test set passed **12/12**.

A7.2 is complete. The next task is `A7.3`.

## A7.3 result

Similarity recognition now flattens only the associative composition spine,
removes typed identity factors, and accepts an arbitrary product of the form
`S · X · S⁻¹`, where `X` may itself be a nested composition. Polynomial
transport closes directed similarity maps transitively with an explicit state
bound, so a proved identity can move through independently proved conjugation
steps without a case-specific path.

The A7.3 test covers a degree-eight polynomial, deliberately different
parenthesization and identity factors, two independently witnessed
invertible similarities, a two-step transport chain, and certificate replay.
The isolated V4-A build and complete test set passed **13/13**.

A7.3 is complete. The next task is `A7.4`.

## A7.4 result

The proof kernel now recognizes inverse commutation from recursive component
commutation and an explicit invertibility fact. The rule works through nested
finite sums and products without materializing a separate rule for each
arity. It remains conservative: a component without a commutation premise or
an inverse without an invertibility fact does not produce a proof.

The A7.4 tests cover a four-component nested sum, an inverse of that sum,
pairwise commutation premises, a four-factor product of normal operators,
wrong/missing premises through the existing negative controls, and certificate
replay. The isolated V4-A build and complete test set passed **14/14**.

A7.4 is complete. The next task is `A7.5`.

## A7.5 result

Nilpotence power reasoning now exposes `PowerZeroDerivation` evidence rather
than returning only an internal boolean. A derivation records the requested
value, its base and exponent, the premise exponent, and the exact zero
premise. Replay recomputes the divisibility relation and rejects tampered or
stale derivations.

The A7.5 tests cover direct nilpotence, divisible derived powers, normal
operator-to-zero proof use, certificate replay/tampering, and a non-divisible
negative control. The isolated V4-A build and complete test set passed
**15/15**.

A7.5 is complete. The next task is `A7.6`.

## A7.6 result

The proof context now carries explicit `SideCondition` records with separate
`Satisfied`, `Missing`, and `Incompatible` states. The kernel queries these
records through `check_side_condition` for finite-dimensional,
Hilbert-space, Banach-algebra, and term-level invertibility requirements.
Legacy boolean inputs remain accepted only as a compatibility input path; new
V4-A proof code no longer reads those flags directly. Explicit incompatible
records take precedence and fail closed.

The A7.6 tests cover missing, satisfied, and incompatible states, explicit
regime-driven finite-dimensional proof, explicit term invertibility,
missing-invertibility behavior, and proof certificate replay. The isolated
V4-A build and complete test set passed **16/16**.

A7.6 is complete. The next task is `A7.7`.

## A7.7 result

The negative-control family confirms fail-closed behavior for missing premises,
explicit incompatible regimes, legacy-flag conflicts, and theorem families
that require a Hilbert or Banach assumption. The tests verify that a missing
finite-dimensional premise does not reverse a one-sided inverse, that an
explicit incompatible condition overrides a legacy `true` flag, and that
wrong-regime property/contradiction claims are not promoted.

The isolated V4-A build and complete test set passed **17/17**.

A7.7 is complete. The next task is `A7.8`.

## A7.8 result

A fresh post-A7 blind batch was added outside production reasoning code. Its
input specification is recorded in
`external/opforge_v4a/a7_fresh_inputs.md`, with digest
`c7566bf8509445cc981d82352606aa24591056a7c4e216e6ac662b7dc905ef7b`.
Evaluator-only classifications remain in a separate TSV and are not read by
the runner or the production library.

The generic runner exercised five-factor normal-product closure, degree-ten
polynomial transport through a two-step similarity chain, recursive
commutation through a four-component inverse, divisible and non-divisible
nilpotence, missing and incompatible side conditions, a composite similarity
core, and exact finite falsification. Observed results were **5 PROVED, 1
FALSIFIED, and 4 OPEN_UNKNOWN**. The accepted proof and counterexample
certificates replayed successfully; the four controls remained unresolved as
intended.

The production-source leakage scan found no challenge ID or evaluator-answer
dependency in `v4a/src` or `v4a/include`. The complete isolated V4-A test set
passed **18/18**. This closes A7: the fresh structures are handled by the
general typed/replayable mechanisms, while unsupported or under-specified
claims remain fail-closed.

A7.8 is complete. The next task is `A8.1`.
