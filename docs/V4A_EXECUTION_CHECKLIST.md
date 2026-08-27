# OpForge V4-A execution checklist

**Status:** complete

**Active branch:** `development/math-core-v4-remediation`

**Reference:** `math-core-v3.9.0-hardened` (the original
`math-core-v3.9.0` baseline remains immutable)

**Purpose:** durable task register for the V4-A implementation. This file is
the operational companion to the architecture contract and roadmap. A task
may be marked `DONE` only after its implementation, tests, evidence, and
documentation are complete. A task that cannot be soundly completed is
marked `BLOCKED` with the reason; it is never silently treated as complete.

## Status protocol

- `TODO` — not started;
- `IN_PROGRESS` — active implementation or investigation;
- `DONE` — implementation and declared gates passed;
- `BLOCKED` — an external or mathematical boundary prevents completion;
- `DEFERRED` — intentionally outside the current V4-A release scope.

For every completed task, the commit must contain the code or document
change, the relevant deterministic tests, and a short result record. Production
reasoning must not read expected classifications, challenge IDs, or evaluator
data. V3.9 source, evaluator semantics, release evidence, and freeze tags are
reference-only and must not be modified by V4-A.

## Overall execution order

| Phase | Objective | Status | Completion gate |
| --- | --- | --- | --- |
| A0 | Branch, trust boundary, and architecture record | DONE | Separate V4 boundary and reviewable design |
| A1 | Unified typed term/type core | DONE | Positive and negative typing closure |
| A2 | Typed canonical normalization | DONE | Replayable noncommutative normalization |
| A3 | Rewrite and proof kernel | DONE | Generic law and certificate replay tests |
| A4 | Exact model construction | DONE | Exact counterexample replay |
| A5 | Evidence-sensitive verifier bridge | DONE | Target/context/regime and stale-evidence rejection |
| A6 | Evidence-state scheduler suppression | DONE | Unchanged evidence suppressed; changed evidence reopened |
| A7 | General proof-kernel closure | DONE | Degree/arity-independent derivation and replay |
| A8 | Typed semantic property judgments | DONE | Property propagation and missing-side-condition controls |
| A9 | Broader exact model backends | DONE | Exact backends, provenance, trust controls, and fresh blind Batch 5 completed |
| A10 | Research planning and scheduler integration | DONE | Bounded search, lemma DAGs, and evidence-aware reopening |
| A11 | Compatibility and blind release gate | DONE | V3.9 parity, preserved reruns, fresh blind improvement, zero leakage |
| R | V4-A measured release/freeze decision | DONE | [`V4A_R4_MEASURED_SCOPE_FREEZE.md`](V4A_R4_MEASURED_SCOPE_FREEZE.md); all release gates pass and measured scope is disclosed |

## A7 — General proof-kernel closure

**Goal:** remove degree-, arity-, and surface-shape-dependent reasoning while
keeping every inference typed, premise-directed, and replayable.

| ID | Task | Status | Required result |
| --- | --- | --- | --- |
| A7.1 | Inventory current proof/normalization shortcuts and define generic closure invariants | DONE | [`V4A_A7_KERNEL_AUDIT.md`](V4A_A7_KERNEL_AUDIT.md) records the boundaries and invariants |
| A7.2 | Implement recursive structural substitution for every term constructor | DONE | Public typed substitution/replay API; isolated V4-A CTest 12/12 |
| A7.3 | Generalize polynomial and similarity transport | DONE | Degree-8 nested similarity-chain proof and replay; isolated CTest 13/13 |
| A7.4 | Add recursive finite-sum/product closure from pairwise commutation | DONE | Four-component sum/product closure; isolated CTest 14/14 |
| A7.5 | Add power/divisibility reasoning for nilpotence | DONE | `PowerZeroDerivation` certificate/replay; isolated CTest 15/15 |
| A7.6 | Replace hidden booleans with explicit side-condition objects in the kernel | DONE | Explicit condition states and compatibility path; isolated CTest 16/16 |
| A7.7 | Add positive, negative, missing-premise, and wrong-regime tests | DONE | Fail-closed controls; isolated CTest 17/17 |
| A7.8 | Run a fresh A7 blind batch and leakage/ablation checks | DONE | Improvement transfers to unseen structures, not recorded examples; 5 proved, 1 falsified, 4 open; 18/18 tests |

## A8 — Typed semantic property system

**Goal:** represent semantic assumptions and derived properties as typed,
replayable judgments rather than implicit flags.

| ID | Task | Status | Required result |
| --- | --- | --- | --- |
| A8.1 | Define property judgment and provenance schema | DONE | [`V4A_A8_PROPERTY_SCHEMA.md`](V4A_A8_PROPERTY_SCHEMA.md); malformed/evaluator-only records fail closed; isolated CTest 19/19 |
| A8.2 | Implement normal/self-adjoint/positive/adjoint judgments | DONE | [`V4A_A8_SEMANTIC_PROPERTIES.md`](V4A_A8_SEMANTIC_PROPERTIES.md); typed closure, proof integration, fail-closed controls; isolated CTest 20/20 |
| A8.3 | Implement isometric/unitary/injective/surjective/invertible judgments | DONE | [`V4A_A8_BIJECTION_PROPERTIES.md`](V4A_A8_BIJECTION_PROPERTIES.md); finite/infinite controls, inverse integration, replay; isolated CTest 21/21 |
| A8.4 | Implement boundedness and Banach/Hilbert regime propagation | DONE | [`V4A_A8_REGIME_BOUNDEDNESS.md`](V4A_A8_REGIME_BOUNDEDNESS.md); constructor-aware closure, explicit regime dependencies, missing/incompatible controls; isolated CTest 22/22 |
| A8.5 | Add range/kernel and restriction-relevant judgments | DONE | [`V4A_A8_RANGE_KERNEL_RESTRICTION.md`](V4A_A8_RANGE_KERNEL_RESTRICTION.md); structured space relations, typed restriction, missing/incompatible controls; isolated CTest 23/23 |
| A8.6 | Add property composition and invalidation rules | DONE | [`V4A_A8_COMPOSITION_INVALIDATION.md`](V4A_A8_COMPOSITION_INVALIDATION.md); generic property composition, contradiction invalidation, stale-cache rejection; isolated CTest 24/24 |
| A8.7 | Add negative and missing-side-condition regression families | DONE | [`V4A_A8_NEGATIVE_MISSING_REGRESSIONS.md`](V4A_A8_NEGATIVE_MISSING_REGRESSIONS.md); status-aware lookup and fail-closed regression family; isolated V4-A CTest 25/25 |
| A8.8 | Record A8 evidence and update the capability matrix | DONE | [`V4A_A8_CAPABILITY_MATRIX.md`](V4A_A8_CAPABILITY_MATRIX.md); measured property coverage and explicit unsupported boundaries; full Release CTest 25/25 |

## A9 — Exact model backends

**Goal:** broaden falsification while preserving exactness, deterministic
bounds, and independent replay.

| ID | Task | Status | Required result |
| --- | --- | --- | --- |
| A9.1 | Separate model declarations, assignments, evaluation, and replay APIs | DONE | [`V4A_A9_MODEL_BOUNDARY.md`](V4A_A9_MODEL_BOUNDARY.md); split model evidence and exact trace replay; isolated CTest 26/26 |
| A9.2 | Add finite-field exact scalar backend | DONE | [`V4A_A9_FINITE_FIELD.md`](V4A_A9_FINITE_FIELD.md); field-sensitive exact evaluation and replay; isolated CTest 27/27 |
| A9.3 | Add algebraic-complex scalar support where required | DONE | [`V4A_A9_COMPLEX_SCALAR.md`](V4A_A9_COMPLEX_SCALAR.md); exact conjugate-transpose and replay without floating point; isolated CTest 28/28 |
| A9.4 | Add sparse finite matrix model families | DONE | [`V4A_A9_SPARSE_MODELS.md`](V4A_A9_SPARSE_MODELS.md); deterministic sparse family and certificate search accounting; isolated CTest 29/29 |
| A9.5 | Add exact shift, projection, nilpotent, and weighted families | DONE | [`V4A_A9_STRUCTURED_FAMILIES.md`](V4A_A9_STRUCTURED_FAMILIES.md); exact structured generators and bounded replay; isolated CTest 30/30 |
| A9.6 | Add model-bound and provenance accounting | DONE | [`V4A_A9_SEARCH_PROVENANCE.md`](V4A_A9_SEARCH_PROVENANCE.md); witness, complete-enumeration, and bound-limited states are distinct; full Release CTest 31/31 |
| A9.7 | Add tamper, wrong-target, incomplete-assignment, and approximate-value controls | DONE | [`V4A_A9_TRUST_BOUNDARY.md`](V4A_A9_TRUST_BOUNDARY.md); invalid evidence is rejected; full Release CTest 32/32 |
| A9.8 | Run fresh blind falsification batch | DONE | [`../external/opforge_v4a/batch5_fresh_results.md`](../external/opforge_v4a/batch5_fresh_results.md); 7 exact falsifications, 1 proof, 4 honest open; 8 accepted results replay-valid; byte-identical repeat |

## A10 — Research planning and scheduler integration

**Goal:** make the engine perform bounded research search rather than grow a
list of direct rules.

| ID | Task | Status | Required result |
| --- | --- | --- | --- |
| A10.1 | Define bounded proof-search state and strategy contracts | DONE | [`V4A_A10_SEARCH_STATE.md`](V4A_A10_SEARCH_STATE.md); typed target/context/regime/evidence state with bounded strategy contracts; full Release CTest 34/34 |
| A10.2 | Implement bidirectional proof search with typed frontier meetings | DONE | [`V4A_A10_BIDIRECTIONAL_SEARCH.md`](V4A_A10_BIDIRECTIONAL_SEARCH.md); compatible typed frontiers meet, then require replayable proof; full Release CTest 35/35 and sanitizer 1/1 |
| A10.3 | Implement reusable lemma synthesis and derivation DAGs | DONE | [`V4A_A10_LEMMA_DAG.md`](V4A_A10_LEMMA_DAG.md); shared replayable intermediates are generated once and consumed by multiple targets; full Release CTest 36/36 and sanitizer 1/1 |
| A10.4 | Add dependency-aware cache keys and invalidation | DONE | [`V4A_A10_CACHE_INVALIDATION.md`](V4A_A10_CACHE_INVALIDATION.md); only obligations using changed dependencies reopen; full Release CTest 37/37 and sanitizer 1/1 |
| A10.5 | Integrate scheduler suppression/coalescing | DONE | [`V4A_A10_SCHEDULER_COORDINATOR.md`](V4A_A10_SCHEDULER_COORDINATOR.md); in-flight duplicates coalesce and completed identical work suppresses; full Release CTest 38/38 and sanitizer 1/1 |
| A10.6 | Add budget, exhaustion, and unknown-state accounting | DONE | [`V4A_A10_SEARCH_ACCOUNTING.md`](V4A_A10_SEARCH_ACCOUNTING.md); full Release CTest 39/39 and sanitizer 1/1 |
| A10.7 | Add repeated-state, changed-evidence, and alternative-strategy tests | DONE | [`V4A_A10_SCHEDULER_VARIANTS.md`](V4A_A10_SCHEDULER_VARIANTS.md); full Release CTest 40/40 and sanitizer 1/1 |

## A11 — Compatibility and blind release gate

**Goal:** demonstrate that V4 improves reusable capability without weakening
V3.9 epistemic guarantees or learning evaluator answers.

| ID | Task | Status | Required result |
| --- | --- | --- | --- |
| A11.1 | Build an explicit V3.9 compatibility adapter/harness | DONE | [`V4A_A11_COMPATIBILITY_HARNESS.md`](V4A_A11_COMPATIBILITY_HARNESS.md); frozen suite 8/8, Release and ASan/UBSan harness CTest 1/1 |
| A11.2 | Compare V3.9 classifications and epistemic states | DONE | [`V4A_A11_OUTCOME_PARITY.md`](V4A_A11_OUTCOME_PARITY.md); 27/27 outcome and replay-flag parity, standalone CTest 1/1 |
| A11.3 | Re-run preserved X01-X12 and prior external batches | DONE | [`V4A_A11_PRESERVED_RERUN.md`](V4A_A11_PRESERVED_RERUN.md); five input digests matched, six runners passed, answer-blind scan PASS, standalone CTest 1/1 |
| A11.4 | Author and run at least one post-freeze unseen blind batch | DONE | [`V4A_A11_POST_FREEZE_BLIND_BATCH.md`](V4A_A11_POST_FREEZE_BLIND_BATCH.md); 8 proved, 3 exact falsifications, 1 honest open; 12/12 evaluator comparison; Release and ASan/UBSan 41/41 |
| A11.5 | Run leakage, target-preload, and evaluator-isolation scans | DONE | [`V4A_A11_LEAKAGE_ISOLATION.md`](V4A_A11_LEAKAGE_ISOLATION.md); source, dependency, compiled-library, target-preload, and evaluator-isolation scans PASS; standalone CTest 1/1 |
| A11.6 | Run certificate replay, stale-context, wrong-target, and regime controls | DONE | [`V4A_A11_TRUST_BOUNDARY.md`](V4A_A11_TRUST_BOUNDARY.md); dedicated test 1/1, Release and ASan/UBSan full suites 42/42 |
| A11.7 | Run deterministic, sanitizer, and resource-bound gates | DONE | [`V4A_A11_DETERMINISM_RESOURCE.md`](V4A_A11_DETERMINISM_RESOURCE.md); dedicated 1/1, full Release and fresh ASan/UBSan 43/43, compatibility 6/6, external output byte-identical |
| A11.8 | Publish measured capability and limitation report | DONE | [`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md); 111 observed cases, 72 proved, 28 falsified, 11 open, 100/100 accepted evidence replay-valid |

## R — Release/freeze decision

| ID | Task | Status | Required result |
| --- | --- | --- | --- |
| R.1 | Review all phase records and unresolved boundaries | DONE | [`V4A_R1_RELEASE_REVIEW.md`](V4A_R1_RELEASE_REVIEW.md); all A0-A11.8 records present, unresolved boundaries explicit, no protected V3-path drift |
| R.2 | Confirm V3.9 reference and V4 branch ancestry | DONE | [`V4A_R2_REFERENCE_ANCESTRY.md`](V4A_R2_REFERENCE_ANCESTRY.md); exact references, common ancestor, frozen tree paths, and protected-path drift guard PASS; compatibility 7/7 |
| R.3 | Confirm fresh blind improvement and no leakage | DONE | [`V4A_R3_FRESH_BLIND_GENERALIZATION.md`](V4A_R3_FRESH_BLIND_GENERALIZATION.md); four fresh batches, four digest checks, byte-identical repeats, and leakage isolation PASS |
| R.4 | Tag only the measured V4-A scope | DONE | [`V4A_R4_MEASURED_SCOPE_FREEZE.md`](V4A_R4_MEASURED_SCOPE_FREEZE.md); `math-core-v4.0.0-a1` |

## Current working item

No V4-A checklist item remains. R.4 closed with the measured-scope freeze
record in [`V4A_R4_MEASURED_SCOPE_FREEZE.md`](V4A_R4_MEASURED_SCOPE_FREEZE.md)
and annotated tag `math-core-v4.0.0-a1`. R.3 closed with the fresh-blind
generalization and leakage record in
[`V4A_R3_FRESH_BLIND_GENERALIZATION.md`](V4A_R3_FRESH_BLIND_GENERALIZATION.md):
four immutable input digests matched, four fresh runners repeated
byte-identically, accepted evidence remained replay-valid, and the production
leakage/isolation scan passed. R.2 closed with exact V3.9 reference and
ancestry confirmation in [`V4A_R2_REFERENCE_ANCESTRY.md`](V4A_R2_REFERENCE_ANCESTRY.md):
the hardened commit, original peeled commit, common ancestor, frozen tree
paths, and protected-path drift guard all passed; full compatibility is **7/7**.
R.1 closed with the release-record review
in [`V4A_R1_RELEASE_REVIEW.md`](V4A_R1_RELEASE_REVIEW.md): all A0-A11.8
records are present, unresolved boundaries are explicit, and protected V3
paths have no drift from the V4 branch base. A11.8 closed with the measured capability
and limitation report in
[`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md): 111
observed cases, 72 proved, 28 falsified, 11 open, and 100/100 accepted
evidence replay-valid. A11.7 closed with deterministic proof and
model fingerprints, hard resource bounds, fresh sanitizer coverage, and a
12-case byte-identical external rerun; its result record is in
[`V4A_A11_DETERMINISM_RESOURCE.md`](V4A_A11_DETERMINISM_RESOURCE.md). The full
Release and fresh ASan/UBSan V4-A suites are **43/43**, and the compatibility
harness is **6/6**. A11.6 closed with certificate replay,
stale-context, wrong-target, incompatible-regime, and evidence-combination
controls; its result record is in [`V4A_A11_TRUST_BOUNDARY.md`](V4A_A11_TRUST_BOUNDARY.md).
A11.5 closed with source, dependency,
compiled-library, target-preload, and evaluator-isolation scans all PASS; its
result record is in [`V4A_A11_LEAKAGE_ISOLATION.md`](V4A_A11_LEAKAGE_ISOLATION.md).
A11.4 closed with a post-freeze unseen
batch: 8 proved, 3 exact falsifications, 1 honest open, 12/12 evaluator
comparison, and Release/ASan/UBSan CTest **41/41**; its result record is in
[`V4A_A11_POST_FREEZE_BLIND_BATCH.md`](V4A_A11_POST_FREEZE_BLIND_BATCH.md).
A11.3 closed with five preserved input digests matched, six runners passed, a
production answer-blindness scan PASS, and standalone CTest **1/1**; its result record is in
[`V4A_A11_PRESERVED_RERUN.md`](V4A_A11_PRESERVED_RERUN.md). A11.2 closed with
V3.9/V4-A outcome and epistemic-state parity for 27/27 cases; its result record is in
[`V4A_A11_OUTCOME_PARITY.md`](V4A_A11_OUTCOME_PARITY.md). The standalone parity
CTest passed **1/1**. A11.1 closed with a separate frozen V3.9
compatibility harness; its result record is in
[`V4A_A11_COMPATIBILITY_HARNESS.md`](V4A_A11_COMPATIBILITY_HARNESS.md). The
frozen Release and ASan/UBSan harness suites each passed **8/8**. A10.7 closed
with repeated-state,
changed-evidence, and alternative-strategy scheduler coverage; its result
record is in
[`V4A_A10_SCHEDULER_VARIANTS.md`](V4A_A10_SCHEDULER_VARIANTS.md). The full
Release CTest is **40/40** and the isolated ASan/UBSan test is **1/1**.
A10.6 closed with explicit search terminal states and bounded usage accounting;
its result record is in
[`V4A_A10_SEARCH_ACCOUNTING.md`](V4A_A10_SEARCH_ACCOUNTING.md). The full
Release CTest was **39/39** and the isolated ASan/UBSan test was **1/1**.
A10.5 closed with scheduler/cache coalescing integration; its result record is
in [`V4A_A10_SCHEDULER_COORDINATOR.md`](V4A_A10_SCHEDULER_COORDINATOR.md). The
full Release CTest is **38/38** and the isolated ASan/UBSan test is **1/1**.
A10.4 closed with dependency-aware cache
keys and selective invalidation; its result record is in
[`V4A_A10_CACHE_INVALIDATION.md`](V4A_A10_CACHE_INVALIDATION.md). The full
Release CTest is **37/37** and the isolated ASan/UBSan test is **1/1**.
A10.3 closed with replayable reusable
lemma nodes and dependency-aware derivation DAGs; its result record is in
[`V4A_A10_LEMMA_DAG.md`](V4A_A10_LEMMA_DAG.md). The full Release CTest is
**36/36** and the isolated ASan/UBSan test is **1/1**. A10.2 closed with the bounded typed
bidirectional frontier executor and result record in
[`V4A_A10_BIDIRECTIONAL_SEARCH.md`](V4A_A10_BIDIRECTIONAL_SEARCH.md):
compatible equality frontiers meet deterministically, but only a proof-kernel
certificate that independently replays is accepted. The full Release CTest is
**35/35** and the isolated ASan/UBSan test is **1/1**. A10.1 closed with the
bounded research state and strategy contract record in
[`V4A_A10_SEARCH_STATE.md`](V4A_A10_SEARCH_STATE.md), typed state validation,
scheduler identity projection, and full Release CTest **34/34**. A9.8 closed with the fresh blind Batch 5
record in [`../external/opforge_v4a/batch5_fresh_results.md`](../external/opforge_v4a/batch5_fresh_results.md),
input digest `624e46e34952586f06c9c870f1191e95f9a88c6c105a6a4d607505b3c801c50f`,
byte-identical repeat, 7 exact falsifications, 1 proof, 4 honest open, and 8
accepted results replay-valid. The full Release CTest gate is **33/33** and
the isolated Batch-5 sanitizer gate is **1/1**. A9.7 closed with the model-evidence trust
boundary record in [`V4A_A9_TRUST_BOUNDARY.md`](V4A_A9_TRUST_BOUNDARY.md),
negative controls for wrong target, stale trace, incomplete assignment,
missing evidence, entry-domain, and non-exact values, and full V4-A Release
CTest **32/32**. A9.6 closed with the search-bound and
provenance record in [`V4A_A9_SEARCH_PROVENANCE.md`](V4A_A9_SEARCH_PROVENANCE.md),
distinct witness/complete/bound-limited search states, and full V4-A Release
CTest **31/31**. A9.5 closed with the structured model
family record in [`V4A_A9_STRUCTURED_FAMILIES.md`](V4A_A9_STRUCTURED_FAMILIES.md),
exact shift/projection/nilpotent/weighted coverage, and isolated V4-A CTest **30/30**. A9.4 closed with the sparse model family
record in [`V4A_A9_SPARSE_MODELS.md`](V4A_A9_SPARSE_MODELS.md), deterministic
search accounting, and isolated V4-A CTest **29/29**. A9.3 closed with the exact complex scalar
record in [`V4A_A9_COMPLEX_SCALAR.md`](V4A_A9_COMPLEX_SCALAR.md), exact
conjugate-transpose evaluation, and isolated V4-A CTest **28/28**. A9.2 closed with the finite-field record
in [`V4A_A9_FINITE_FIELD.md`](V4A_A9_FINITE_FIELD.md), field-sensitive exact
evaluation, and isolated V4-A CTest **27/27**. A9.1 closed with the model boundary
record in [`V4A_A9_MODEL_BOUNDARY.md`](V4A_A9_MODEL_BOUNDARY.md), separated
model evidence, and isolated V4-A CTest **26/26**. A8.8 closed with the capability matrix
in [`V4A_A8_CAPABILITY_MATRIX.md`](V4A_A8_CAPABILITY_MATRIX.md) and full V4-A
Release CTest **25/25**. A8.7 closed with the negative/missing
regression record in [`V4A_A8_NEGATIVE_MISSING_REGRESSIONS.md`](V4A_A8_NEGATIVE_MISSING_REGRESSIONS.md),
the status-aware property lookup API, and isolated V4-A CTest **25/25**. A8.6 closed with the composition and
invalidation record in [`V4A_A8_COMPOSITION_INVALIDATION.md`](V4A_A8_COMPOSITION_INVALIDATION.md)
and isolated V4-A CTest **24/24**. A8.5 closed with the range/kernel and
restriction record in [`V4A_A8_RANGE_KERNEL_RESTRICTION.md`](V4A_A8_RANGE_KERNEL_RESTRICTION.md)
and isolated V4-A CTest **23/23**. A8.4 closed with the boundedness and
regime-propagation record in [`V4A_A8_REGIME_BOUNDEDNESS.md`](V4A_A8_REGIME_BOUNDEDNESS.md)
and isolated V4-A CTest **22/22**. A8.3 closed with the bijection-property
record in [`V4A_A8_BIJECTION_PROPERTIES.md`](V4A_A8_BIJECTION_PROPERTIES.md)
and isolated V4-A CTest **21/21**. A8.2 closed with the semantic-property
record in [`V4A_A8_SEMANTIC_PROPERTIES.md`](V4A_A8_SEMANTIC_PROPERTIES.md)
and isolated V4-A CTest **20/20**. A8.1 closed with the schema record in
[`V4A_A8_PROPERTY_SCHEMA.md`](V4A_A8_PROPERTY_SCHEMA.md) and isolated V4-A
CTest **19/19**. A7.8 closed with the fresh-batch result
record in `external/opforge_v4a/a7_fresh_results.md`, input digest
`c7566bf8509445cc981d82352606aa24591056a7c4e216e6ac662b7dc905ef7b`, and
isolated V4-A CTest **18/18**. The
same rule applies to every later task. A user message containing only
“keyingisi” means continue with the first remaining `TODO` after the current
task, provided its predecessor is `DONE` and no gate has failed.
