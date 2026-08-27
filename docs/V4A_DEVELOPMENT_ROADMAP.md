# OpForge V4-A development roadmap

**Status:** V4-A measured scope frozen
**Branch:** `development/math-core-v4-remediation`  
**Reference:** hardened V3.9 freeze tag `math-core-v3.9.0-hardened`, with the
original `math-core-v3.9.0` baseline and frozen V3 release evidence preserved
**Scope:** reusable mathematical reasoning; no challenge-specific production rules

This document is the current execution roadmap. The detailed architecture
contract remains in [`V4A_ARCHITECTURE_DESIGN.md`](V4A_ARCHITECTURE_DESIGN.md).
The original `development/math-core-v4` branch and the V3.9 baseline remain
unchanged references; this remediation branch is the only branch changed by
the current work.

## Current capability and evidence

The first V4-A layers are implemented under `v4a/`:

1. One recursive typed term language for scalars, operators, sums, scalar
   multiples, composition, adjoint, inverse candidates, and commutators.
2. Exact rational/formal scalar normalization with field preservation.
3. Premise-directed equality rewriting with replayable proof certificates.
4. Generic substitution, associativity, inverse, adjoint, commutator,
   resolvent, and inverse-intertwining reasoning.
5. Explicit semantic context for finite-dimensional, Hilbert-space, and
   unital Banach-algebra assumptions.
6. Exact finite rational counterexample construction and an exact infinite
   unilateral-shift counterexample route.
7. Evidence-sensitive verification and suppression of identical unresolved
   work when its evidence state has not changed.
8. Structured range/kernel/invariance relations and a typed restriction
   constructor whose domain inclusion remains an explicit obligation.
9. Generic semantic-property composition with contradiction and stale-cache
   invalidation.
10. Status-aware semantic-property lookup distinguishing affirmed, unknown,
    conflicted, and invalid queries; missing evidence never becomes a proof.
11. A measured A8 capability matrix that records supported routes and
    deliberate unknown boundaries.
12. Separated exact-model declarations, assignments, evaluation traces, and
    replay checks, with a compatibility adapter for the prior model API.
13. A field-sensitive exact prime-field backend with modular matrix
    evaluation and replayable traces.
14. An exact Gaussian-rational complex backend with conjugate-transpose
    evaluation and replayable traces.
15. A deterministic sparse finite-matrix family with explicit candidate and
    global model bounds recorded in counterexample certificates.
16. Exact projection, nilpotent, and weighted-shift finite families, while
    retaining the independent unilateral-shift route.
17. Explicit model-search coverage states and certificate provenance for the
    entry domain, family policy, global bound, and checked-assignment count.
18. Fail-closed replay controls for wrong targets, stale traces, incomplete
    assignments, policy/domain tampering, and non-exact rational values.
19. A fresh post-A9.7 blind batch covering structured families, complete
    finite enumeration, and deliberate bound-limited search provenance.
20. A bounded research-state contract carrying typed target/context/regime,
    evidence state, strategy contract, and step/model/frontier/lemma budgets.
21. A bounded bidirectional proof executor that joins only type-compatible
    equality frontiers and requires an independently replayable proof
    certificate before accepting a result.
22. A replayable derivation DAG that synthesizes a shared typed lemma once and
    lets multiple consumers reuse it only in its original context and regime.
23. A dependency-aware cache key and selective invalidation primitive that
    reopens only obligations affected by changed evidence dependencies.
24. A scheduler coordinator that coalesces identical in-flight work and
    suppresses identical completed states without global try-once behavior.
25. Explicit proof-search terminal states and bounded usage accounting that
    keep `Found`, `Exhausted`, `BudgetEnded`, `Unknown`, and `Invalid`
    epistemically separate.
26. General scheduler-state regression coverage for repeated unresolved work,
    changed evidence, and alternative proof strategies.
27. A separate frozen V3.9 compatibility harness that builds and runs the
    exact tagged baseline without linking V4 production reasoning.
28. A boundary-level outcome and replay-flag comparator with 27/27 parity
    across the preserved X01-X12 and H01-H15 cases.
29. A preserved external rerun gate that verifies five immutable input digests,
    six runner output boundaries, replay-valid accepted outcomes, and an
    explicit production answer-blindness scan.
30. A post-freeze unseen blind batch boundary with a separate evaluator-only
    comparison, exact replay validation, and a deliberate missing-premise
    OPEN_UNKNOWN control.
31. A source, dependency, compiled-library, target-preload, and evaluator-
    isolation gate that keeps generic typed provenance separate from evaluator
    answers.
32. Certificate replay and verifier controls that bind accepted evidence to
    exact target, context, regime, and theory identities and fail closed on
    incompatible side conditions.
33. Deterministic proof/model fingerprints, hard resource-bound accounting,
    fresh ASan/UBSan coverage, and a byte-identical external rerun gate.

The current external evidence is:

| Suite | Result |
| --- | --- |
| X01-X12 | 9 proved, 3 exact falsifications, 12/12 replay-valid accepted results |
| Batch 2 | 15 proved, 4 exact falsifications, 1 mathematically open case, 19/19 accepted results replay-valid |
| Batch 3 remediation | 23 proved, 7 exact falsifications, 0 open, 30/30 replay-valid |
| Fresh hard Batch 4 | 11 proved, 3 exact falsifications, 1 open, 14/14 accepted results replay-valid |
| Fresh exact-model Batch 5 | 1 proved, 7 exact falsifications, 4 open; 8 accepted results replay-valid; byte-identical repeat |
| V4-A CTest | 43/43 tests passed |
| V3.9 compatibility harness | Frozen suite 8/8 passed; Release and ASan/UBSan harness CTest 1/1 each |
| V3.9/V4-A outcome parity | 27/27 classification and replay-flag rows matched; standalone CTest 1/1 |
| Preserved V4-A external rerun | Five input digests matched; six runners passed; answer-blindness scan PASS; standalone CTest 1/1 |
| Post-freeze unseen Batch 6 | 8 proved, 3 exact falsifications, 1 honest open; 12/12 evaluator comparison; Release and ASan/UBSan CTest 41/41 |
| Leakage/evaluator isolation | Source, dependency, compiled-library, target-preload, and evaluator-isolation scans PASS; standalone CTest 1/1 |
| Certificate trust boundary | Dedicated replay/stale/wrong-target/regime test 1/1; Release and ASan/UBSan CTest 42/42 |
| Determinism/resource gate | Dedicated test 1/1; Release and fresh ASan/UBSan CTest 43/43; compatibility 6/6; 12-case external output byte-identical |
| Measured capability/limitations | 111 observed cases: 72 proved, 28 falsified, 11 open; 100/100 accepted evidence replay-valid; scope and boundaries documented |
| R.1 release-record review | All A0-A11.8 records present; unresolved boundaries explicit; protected V3 paths show no drift from the V4 branch base |
| R.2 reference/ancestry confirmation | Hardened/original references, common ancestor, frozen tree paths, and protected-path drift guard PASS; full compatibility 7/7 |
| R.3 fresh-blind generalization/leakage | Four fresh input digests matched; four fresh runners byte-identical on repeat; accepted evidence and leakage isolation PASS |
| R.4 measured-scope freeze | Annotated tag `math-core-v4.0.0-a1`; all release gates passed and scope limitations disclosed |

The remaining Batch 4 open case is the general claim that `AB = I` implies
`BA = I` without a finite-dimensional assumption. It remains open because
the claim is not valid in general infinite-dimensional operator settings;
silently proving it would be a soundness failure.

## V3.9-level assessment

V4-A now handles the tested operator-algebraic reasoning level represented by
the frozen V3.9 work: typed expressions, premise-directed algebraic chains,
inverse/adjoint/commutator laws, exact refutation, and replayable evidence.
It is not yet justified to claim that every V3.9 production problem is solved
until the frozen V3.9 suite is run through an explicit compatibility harness
and compared outcome-for-outcome. The acceptance criterion is parity without
weakening V3 epistemic invariants, not merely a higher pass count on the
external examples.

The capability table is therefore treated as a compatibility gate,
not as an assumption that all items are already implemented. V3.9's frozen
bounded-research contracts are verified, but restriction/extension (#6) was
explicitly deferred in the V3 generative-synthesis record and remained a
`MISS` in the independent rich inclusion/restriction evaluation. V4-A now
exposes a typed restriction and structured space-relation boundary, but it
does not yet infer arbitrary range/kernel facts or provide Atlas/indexed-
family APIs. These items must be demonstrated through a fresh compatibility
harness before any V3.9 release identity is changed.

## Remaining capability gaps, in simple terms

- A general one-sided inverse theorem still needs an explicit assumption such
  as finite dimension, surjectivity, or injectivity. The engine correctly
  refuses to invent that assumption.
- The proof planner is still shallow: it can apply a strong generic rule when
  its premises are visible, but it does not yet search broadly for useful
  intermediate lemmas or invent missing semantic side conditions.
- Infinite-dimensional counterexamples currently cover a small exact family;
  broader operator families and symbolic action evaluation are still needed.
- Semantic properties are represented by replayable facts, structured space
  relations, composition closure, and contradiction invalidation for the
  current A8 scope. Broader negative/missing-side-condition regression
  families and exact range/kernel inference still need explicit rules and
  model support. A8.7 now makes the missing/conflicted/invalid boundary
  explicit, but does not claim that an unknown property is false.

## Phased implementation plan

### A7 — General proof-kernel closure

**Goal:** make the derivation kernel degree- and arity-independent.

Work:

- structural substitution through arbitrary term syntax;
- polynomial and similarity transport without degree-specific paths;
- recursive finite-sum/product closure from pairwise commutation;
- power/divisibility reasoning for nilpotence;
- explicit side-condition objects instead of hidden boolean checks.

Exit gates: fresh higher-degree similarity, three-or-more-factor normal
products/sums, derived nilpotent powers, and replay tests all pass without
case identifiers or expected classifications in production.

### A8 — Semantic property system

**Goal:** turn semantic assumptions into typed, replayable judgments.

Work:

- judgments for normal, self-adjoint, positive, isometric, unitary,
  injective, surjective, invertible, bounded, and Banach/Hilbert regimes;
- compositional side-condition propagation;
- clear separation between a premise, a derived property, and an evaluator
  declaration;
- sound handling of finite-versus-infinite-dimensional consequences.

Exit gates: positive/normal/adjoint, boundedness, range-kernel/restriction,
composition, and invalidation regression families, including negative
controls where a missing side condition leaves the result unresolved. The
status-aware negative/missing regression family is included in this gate.
A8.1-A8.8 are complete. The semantic-property phase is closed at this
measured scope; it does not imply automatic range/kernel calculation or
unbounded theorem discovery.

### A9 — Exact model backends

**Goal:** expand falsification beyond the current finite matrices and one
  unilateral shift family.

Work:

- separate model declarations, assignments, evaluation, and replay APIs;
- exact finite fields and algebraic complex scalars where required;
- symbolic sparse/infinite action models;
- more exact shift, projection, nilpotent, and weighted operator families;
- model-search bounds and replayable model provenance.

Exit gates: every accepted falsification replays from declarations, exact
assignments, evaluation trace, and unequal result; numerical discovery alone
cannot be accepted. Search results distinguish an exact witness, complete
enumeration of the requested finite space, and a budget-limited search.
Replay also rejects wrong-target, stale, incomplete, policy-inconsistent, and
non-exact evidence.

A9.1 through A9.8, A10.1 through A10.7, and A11.1 through A11.8 are complete;
R.1, R.2, R.3, and R.4 are complete. The measured V4-A scope is frozen at
annotated tag `math-core-v4.0.0-a1`; broader capability requires a new phase
and release review.

### A10 — Research proof planning and scheduler integration

**Goal:** make the engine research-like rather than a growing list of direct
  rules.

Work:

- bounded research state and versioned strategy contracts;
- bounded bidirectional proof search with typed frontier meetings;
- reusable lemma synthesis and derivation DAGs;
- dependency-aware caching;
- unresolved-obligation keys containing target, context, regime, strategy,
  and evidence-state digests;
- suppression/coalescing only when that complete evidence state is unchanged.

Exit gates: the bounded state validates before execution, repeated identical unresolved work is suppressed, while a new
premise, model bound, normalization result, or verifier fact reopens the
obligation and produces a distinct replayable attempt.

### A11 — Compatibility and blind release gate

**Goal:** prove that V4 improves capability without contaminating or weakening
  V3.

Required checks:

- run the frozen V3.9 suite through an adapter/harness;
- compare classifications and epistemic outcomes;
- run X01-X12, Batch 2, Batch 3, and fresh blind batches from immutable input
  files;
- scan `v4a/src` for case IDs, expected-answer data, and evaluator-only data;
- verify certificate replay, stale-context rejection, wrong-target rejection,
  and exact-model trust boundaries;
- preserve the frozen V3 source, evaluator semantics, and release evidence.

Release gate: no unexplained V3 regression, no false proof on negative
controls, all accepted evidence replay-valid, and fresh blind performance
improves for general capability rather than only for recorded examples.

## Immediate next milestone

There is no remaining V4-A implementation milestone. R.4 tagged only the
measured V4-A scope:
R.3’s fresh-blind and leakage record is in
[`V4A_R3_FRESH_BLIND_GENERALIZATION.md`](V4A_R3_FRESH_BLIND_GENERALIZATION.md); R.2’s reference/ancestry record is in
[`V4A_R2_REFERENCE_ANCESTRY.md`](V4A_R2_REFERENCE_ANCESTRY.md); R.1’s release-record review is in
[`V4A_R1_RELEASE_REVIEW.md`](V4A_R1_RELEASE_REVIEW.md); A11.8’s measured capability and limitation report is in
[`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md); A11.7’s deterministic/resource result record is in
[`V4A_A11_DETERMINISM_RESOURCE.md`](V4A_A11_DETERMINISM_RESOURCE.md); A11.6’s
certificate trust-boundary result
record is in [`V4A_A11_TRUST_BOUNDARY.md`](V4A_A11_TRUST_BOUNDARY.md); A11.5’s
leakage and evaluator-isolation result record is in
[`V4A_A11_LEAKAGE_ISOLATION.md`](V4A_A11_LEAKAGE_ISOLATION.md); A11.4’s
post-freeze blind-batch result record is in
[`V4A_A11_POST_FREEZE_BLIND_BATCH.md`](V4A_A11_POST_FREEZE_BLIND_BATCH.md);
A11.3’s preserved-rerun result record is in
[`V4A_A11_PRESERVED_RERUN.md`](V4A_A11_PRESERVED_RERUN.md); A11.2’s result record is in
[`V4A_A11_OUTCOME_PARITY.md`](V4A_A11_OUTCOME_PARITY.md), A11.1’s result record
is in
[`V4A_A11_COMPATIBILITY_HARNESS.md`](V4A_A11_COMPATIBILITY_HARNESS.md), A10.7’s
result record is in
[`V4A_A10_SCHEDULER_VARIANTS.md`](V4A_A10_SCHEDULER_VARIANTS.md), A10.6’s
result record is in
[`V4A_A10_SEARCH_ACCOUNTING.md`](V4A_A10_SEARCH_ACCOUNTING.md), and A10.5’s
result record is in
[`V4A_A10_SCHEDULER_COORDINATOR.md`](V4A_A10_SCHEDULER_COORDINATOR.md), A10.4’s
result record is in [`V4A_A10_CACHE_INVALIDATION.md`](V4A_A10_CACHE_INVALIDATION.md),
A10.3’s result record is in [`V4A_A10_LEMMA_DAG.md`](V4A_A10_LEMMA_DAG.md), A10.2’s result record is in
[`V4A_A10_BIDIRECTIONAL_SEARCH.md`](V4A_A10_BIDIRECTIONAL_SEARCH.md), A10.1’s
state record is in [`V4A_A10_SEARCH_STATE.md`](V4A_A10_SEARCH_STATE.md), and
A9.8’s fresh blind result is recorded in
[`../external/opforge_v4a/batch5_fresh_results.md`](../external/opforge_v4a/batch5_fresh_results.md).
The A8 evidence boundary remains mandatory. Before declaring V4
research-engine ready, run the frozen V3.9 compatibility harness and the
release blind/regression gates.
