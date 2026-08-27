# V4-A A11.8 measured capability and limitation report

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

**Reference:** frozen `math-core-v3.9.0-hardened`; V3.9 remains unchanged

## Reading this report

This is a measured scope report, not a claim of universal theorem-proving
accuracy. `PROVED` means a typed proof certificate was independently replayed.
`FALSIFIED` means an exact counterexample certificate was independently
replayed. `OPEN/UNKNOWN` means the engine did not have enough valid evidence;
it is not a negative theorem. A finite search result is complete only relative
to its declared dimensions, scalar domain, matrix family, candidate policy,
and model bound.

## External results

| Suite | Cases | Proved | Falsified | Open/unknown | Accepted evidence replay |
| --- | ---: | ---: | ---: | ---: | ---: |
| X01-X12 | 12 | 9 | 3 | 0 | 12/12 |
| Batch 2 | 20 | 15 | 4 | 1 | 19/19 |
| Batch 3 post-remediation | 30 | 23 | 7 | 0 | 30/30 |
| Fresh A7 batch | 10 | 5 | 1 | 4 | 6/6 |
| Fresh hard Batch 4 | 15 | 11 | 3 | 1 | 14/14 |
| Fresh exact-model Batch 5 | 12 | 1 | 7 | 4 | 8/8 |
| Post-freeze unseen Batch 6 | 12 | 8 | 3 | 1 | 11/11 |
| **Observed total** | **111** | **72** | **28** | **11** | **100/100** |

The total is a coverage inventory across different proof, falsification, and
control suites; it is not a single accuracy score.

## Capability demonstrated

| Area | Evidence | Measured scope |
| --- | --- | --- |
| Unified typed algebra | A1 type-only pass: X01-X12 **12/12 ENCODED** | Operator-valued sums and scalar multiples flow through composition, inverse candidates, adjoints, commutators, and negative type checks. X05/X07 no longer fail for the former operator-expression typing boundary. |
| Generic symbolic proof | X01-X08/X12, Batch 3, fresh A7/Batch 4/Batch 6 proofs | Premise-directed rewriting, recursive substitution, associativity, inverse/adjoint/commutator transport, similarity/polynomial transport, nilpotence divisibility, and typed semantic properties. |
| Exact finite falsification | X09-X11, Batch 2/3/4/5/6 witnesses | Rational matrix assignments, structured families, exact evaluation traces, search provenance, and independent replay. |
| Exact infinite witness | Batch 3 C29 and the Hilbert shift controls | The unilateral-shift witness is exact and replayable for the supported isometry/coisometry relation. It is not a general infinite-model synthesizer. |
| Evidence and verifier boundary | A11.6; 100/100 accepted external evidence replay-valid | Target, context, regime, theory, declaration, assignment, evaluation, and certificate tampering controls fail closed. |
| Research state/scheduler | A10.1-A10.7 and A11.7 | Typed bounded search state, bidirectional frontier search, reusable lemma DAG, dependency-aware invalidation, duplicate suppression/coalescing, deterministic fingerprints, and hard usage accounting. |
| Compatibility and isolation | V3.9 compatibility **6/6**; parity **27/27**; leakage scans PASS | Frozen V3.9 ancestry/evaluator path is preserved; production has no expected-answer or challenge-ID dependency according to the recorded scans. |

## Explicit limitations and honest open states

1. A one-sided inverse in an infinite-dimensional setting is not promoted to
   a two-sided inverse without a valid condition such as finite dimension,
   injectivity, or surjectivity. This remains open in the fresh hard control
   and in the earlier B18-style control; proving it silently would be a
   soundness failure.
2. `CompleteFiniteEnumeration` is complete only for the requested finite
   space. `BoundLimited` means the model budget ended first. Neither state is
   promoted to `FALSIFIED` or `PROVED`; Batch 5 includes both deliberate
   controls.
3. Infinite counterexample construction currently covers a small exact
   unilateral-shift family. Arbitrary infinite operators, general symbolic
   action evaluation, and broad witness synthesis remain unsupported.
4. The proof planner is still bounded and shallow. It can combine visible
   typed premises and reusable derived lemmas, but does not invent missing
   semantic assumptions or search an unrestricted theorem space.
5. Restriction reasoning still requires explicit subspace inclusion or
   invariance evidence. Automatic inclusion, restricted-action evaluation,
   extension theorems, arbitrary range/kernel computation, and Atlas/indexed
   family APIs are outside the measured V4-A scope.
6. Some model requests remain unsupported or unresolved when scalar-symbol
   assignments, incompatible regimes, missing premises, or an unimplemented
   construction is required. These states remain visible rather than being
   guessed into a result.

## Resource and reproducibility boundary

Proof research is bounded by explicit step, frontier-node, lemma, and model
budgets. Exact finite-model search additionally records its entry-value domain,
matrix-family policy, candidate cap, global model bound, and assignments
checked. Terminal states distinguish `Found`, `Exhausted`, `BudgetEnded`,
`Unknown`, and `Invalid`.

A11.7 repeated proof/model fingerprints and the post-freeze external runner
were byte-identical across repeated runs. Full V4-A Release and fresh
ASan/UBSan suites passed **43/43**; the compatibility harness passed **6/6**.

## Release interpretation

The evidence supports a stronger, reusable V4-A mathematical reasoning scope:
typed operator algebra, premise-directed proof chains, exact bounded
falsification, replayable evidence, and honest bounded research outcomes. It
does not justify the claims “all V3.9 problems are solved,” “all mathematical
claims are decidable,” or “finite enumeration proves a universal theorem.”

A11.8 is complete. The remaining release tasks are the review of all phase
records and unresolved boundaries, ancestry/freeze confirmation, fresh-blind
generalization confirmation, and a measured-scope tag decision (`R.1-R.4`).
