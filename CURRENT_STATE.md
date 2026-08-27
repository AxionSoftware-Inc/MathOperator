# OpForge current state

> **Current V4 handoff authority:**
> [`docs/V4_PROJECT_FREEZE_HANDOFF.md`](docs/V4_PROJECT_FREEZE_HANDOFF.md).
> The repository is temporarily frozen at the hardened V4-A handoff state;
> V4-B onward is planned, not implemented.

This is the first document a maintainer or future AI should read.

## Status

- Current phase: Phase 0 baseline freeze plus completed Layers 15–25 and the Layer-26 Mathematics Core v1 grand evaluation/freeze.
- Latest completed scope: Phase 0, Scientific Regression Benchmark v1, the
  representation-only Layer 15 core, a parallel Layer 16 quotient-search path,
  and separate Layer 17 goal-directed/bidirectional, Layer 18 proof-planning,
  and Layer 19 verification/evidence paths, followed by the Layer-20 evaluation
  harness, Layer-21 constructor-synthesis harness, and Layer-22
  constraint-guided synthesis harness, Layer-23 rich mathematical semantics
  harness, Layer-24 search-scalability harness, and Layer-26 evaluation/freeze
  harness. The
  reconstructed Layers 1–14 remain the existing discovery baseline; none of
  this is a claim of formal mathematical completion.

## Frozen release: OpForge Mathematics Core v1.0

The current Mathematics Core release is frozen at **v1.0**. Its accepted
independent-blind status is:

- verdict: `LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED`;
- 73 fresh blind primary cases;
- positive scorecard: 37 exact, 4 partial, 22 misses;
- negative controls: 10/10 passed, 0 false positives;
- production code unchanged during the blind evaluation, verified against
  `reports/layer26b_production_freeze.json`;
- major weaknesses: never-named synthesis, depth-3 multi-step search, rich
  semantic breadth, and limited formal coverage; and
- physics readiness: `PHYSICS_PACK_EXPERIMENT_ONLY`.

The frozen v1.0 evaluation artifacts are the Layer26b manifest, report,
machine-readable result, reproducibility bundle, and production-freeze hash
record in `reports/layer26b_*`. This bounded result is not a claim of general
mathematical completion. Future Mathematics Core v2 work must use a separate
development branch and must not modify `release/math-core-v1.0`.
- Layer 15: **implemented; software, semantic, scientific, and search gates
  passed**.
- Layer 16: **implemented; finite relative-completeness, soundness,
  streaming, ledger-accounting, partial-fact isolation, and baseline gates
  passed**.
- Layer 17: **implemented; typed goal model, explicit safe backward rules,
  AND/OR branches, conservative matcher, frontier meetings, finite exhaustion
  versus budget distinction, negative controls, deterministic replay, and
  Layer-16 integration gates passed**.
- Layer 18: **implemented; deterministic backend-neutral ProofPlan, explicit
  proof-obligation DAGs, AND/OR alternatives, conservative evidence gates,
  cycle detection, replay/invalidation, indexed obligations, negative controls,
  and accounting gates passed**.
- Layer 19: **implemented; capability-gated exact verification, falsification,
  numerical-support isolation, certificates, replay/invalidation, ResultBundle,
  negative controls, and numerics firewall passed**.
- Layer 20: **evaluated; structural utility is limited but demonstrated,
  leakage/determinism/negative-control gates passed, and honest unsupported,
  budget-ended, open-proof, and real-Atlas transfer limitations remain**.
- Layer 21: **evaluated; limited generative synthesis demonstrated** through
  target-blind typed composition, adjoint, inverse-candidate, commutator,
  conjugation, and indexed-family cases. Opaque IDs, negative controls,
  Layer-16 quotient integration, proof-obligation propagation, determinism,
  Release CTest, and ASan/UBSan passed. Formal proof remains unavailable.
- Layer 22: **evaluated; constraint-guided synthesis demonstrated** through
  structured-form, inverse-law, indexed, UNKNOWN, negative, opaque-ID,
  scaling, scorer-isolation, deterministic, and real-Atlas ceiling controls.
  The exact property/proof boundary remains intentionally narrow.
- Layer 23: **evaluated; rich operator semantics demonstrated** through
  explicit space/operator properties, typed rule schemas, restriction/tensor/
  dual/adjoint distinctions, conservative propagation, cross-space
  preservation, partial-fact and numerical firewalls, opaque IDs, and real
  Atlas migration controls. Extension, pullback/pushforward, arbitrary
  coefficient search, formal proof, and physics remain deferred.
- Layer 24: **evaluated; constraint-directed lazy search demonstrated** with a
  deterministic SearchPlan, typed theory indexes, bounded backward/forward
  demand slicing, lazy construction, cache isolation, quotient-at-insertion,
  indexed frontier meetings, explicit UNKNOWN/resource controls, reference
  equivalence, opaque IDs, and million-scale streaming. A true full production
  Atlas integration now runs through `AtlasLoader::load("atlas")`; this remains
  relative to the declared grammar and bounds, not a universal speedup claim.

The complete measured Layer-24 disclosure is in
[layer24_search_scalability_v2.md](reports/layer24_search_scalability_v2.md),
with machine-readable metrics in
[layer24_search_scalability_v2.json](reports/layer24_search_scalability_v2.json).

Layer-24 result:

- verdict: SCALABLE_CONSTRAINT_DIRECTED_SEARCH_DEMONSTRATED;
- all 8 reference/optimized finite cases equivalent;
- finite control: EXHAUSTED_RELATIVE_SPACE with accounting pass;
- budget control: BUDGET_ENDED with relative_complete=false;
- UNKNOWN budget control: 10 UNKNOWN, 8 deferred, INCOMPLETE_UNKNOWN;
- million-scale stress: 1,000,000 raw, 999,999 avoided, 1 materialized, 1
  retained;
- opaque-ID replay and three-run determinism: passed; and
- discovery numerics, runtime LLM calls, and unrestricted linear combinations:
  zero/disabled.
- previous “real Atlas” probe was seed-based and is now labeled as the
  controlled vector-calculus seed: 12 operators, 39 full facts, 11/33 slice,
  19 materialized, 8 retained;
- full production Atlas: 98 operators, 47 spaces, 119 relations, 67 statements
  (6 executable equalities, 61 semantic statements), digest
  `layer24-atlas-snapshot.267014ce981723bb`;
- full Layer-23 migration: 6 previous fully structured, 321 newly structured,
  327 cumulative fully structured, 220 partial, 0 unsupported; and
- full-Atlas depth-1 probe: 8/24/1/4 slice (operators/facts/spaces/rules),
  optimized 64 attempts and 72 materialized, 64 exact retained, full reference
  58016 attempted and 20579 materialized, canonical equivalence 64/64,
  `EXHAUSTED_RELATIVE_SPACE`, full replay 3/3.
- Layer 25: **implemented; real Lean 4 kernel verification demonstrated for a
  bounded formal fragment**. The backend is independent of OpForge belief,
  target-as-axiom and partial-fact firewalls pass, certificates replay and
  invalidate on semantic/toolchain changes, and the actual
  Layer-24 → Layer-18 → Layer-19 ResultBundle path is exercised. The
  production Atlas probe remains intentionally partial: 1 of 3 proof-plan
  obligations is translated/formally discharged and 2 remain open.

Layer-25 measured result:

- verdict: `REAL_FORMAL_VERIFICATION_DEMONSTRATED`;
- Lean `4.33.0`, toolchain `leanprover/lean4:v4.33.0`, independent kernel
  invocation available;
- 17 formal cases: 6 verified, 1 formally refuted, 1 false proof rejected,
  5 translation/firewall controls, 3 missing-premise controls, and 1 backend
  unavailable control;
- deterministic three-run replay, certificate tamper, Context, Regime,
  Theory, and backend-version invalidation: PASS;
- actual production Atlas probe: 98 operators, 47 spaces, 325 eligible
  fully structured rich facts, 1/3 ProofPlan obligations formally discharged,
  final `ResultBundle` status `FORMAL_PIPELINE_INCOMPLETE_OPEN`;
- no formal target/Atlas prose was imported as an axiom; Lean's standard
  `Quot.sound` is recorded by `#print axioms`; and
- discovery numerics, runtime LLM calls, unrestricted linear combinations,
  Layer 26, and physics: zero/not implemented.

The complete Layer-25 disclosure is in
[layer25_formal_verification.md](reports/layer25_formal_verification.md), with
machine-readable metrics in
[layer25_formal_verification.json](reports/layer25_formal_verification.json).

## Historical Layer 26 grand evaluation

The earlier Layer-26 integration run is retained as a historical,
evaluation-only boundary. It freezes the measured contract,
aggregates the existing Layer-20–25 suites, audits target/scorer/numerical/LLM
firewalls, and records reproducible metrics without changing production
discovery behavior. It is not the final unseen v1.0 exam; the accepted final
release status is recorded in the Frozen release section above. Its manifest
was frozen before measured runs:

- historical verdict: `MATHEMATICS_CORE_V1_DEMONSTRATED`;
- historical physics readiness label: `PHYSICS_PACK_SAFE_TO_BEGIN` (not the
  current v1.0 decision);
- 60 primary target-blind cases plus 17 formal-subset records;
- primary scorecard: Tier A `1/1` exact, Tier B `1/1` valid alternative, Tier C
  `2/13` exact + `9/13` valid alternatives + `2/13` partial, Tier D `2/2`
  valid alternatives, Tier E `1/3` exact + `1/3` valid alternative + `1/3`
  miss, Tier F `16/23` exact + `6/23` partial + `1/23` miss, Tier G
  `5/16` partial + `11/16` miss, and Tier H `1/1` valid alternative;
- no primary false positives, leakage firewall failures, numerical discovery,
  runtime LLM calls, or unrestricted linear-combination search;
- deterministic three-run replay: PASS; manifest/measured case match: PASS;
- production Atlas: 98 operators, 47 spaces, 72 materialized and 64 retained
  optimized states, `EXHAUSTED_RELATIVE_SPACE`, reference equivalence PASS;
- formal subset: 6 verified, 1 refuted, 1 false-proof rejection, 5
  unsupported translations, 3 missing-premise controls, 1 backend-unavailable
  control; and
- open discovery retained 62 candidates but produced 0 serious candidates.

Layer-26 search-status stress control is intentionally separate from the
historical Layer-24 million-scale fixture. It reports 1,000,000 raw
constructions, 999,995 lossless reductions, 5 retained classes, 5 UNKNOWN
candidates and 5 UNKNOWN equivalence/reduction decisions, ending
`INCOMPLETE_UNKNOWN`. Accounting passes; the UNKNOWN classes were neither
rejected nor proven equivalent. The older Layer-24 fixture remains
`999,999` avoided, 1 retained, `EXHAUSTED_RELATIVE_SPACE`.

This is a bounded, evidence-backed demonstration, not a claim of universal
mathematical discovery or completion of the production formal pipeline. The
full case records, scaling definitions, firewalls, termination statuses,
limitations, and reproducibility bundle are in:

- [layer26_mathematics_core_v1_grand_evaluation.md](reports/layer26_mathematics_core_v1_grand_evaluation.md);
- [layer26_mathematics_core_v1_grand_evaluation.json](reports/layer26_mathematics_core_v1_grand_evaluation.json);
- [layer26_evaluation_manifest.json](reports/layer26_evaluation_manifest.json); and
- [layer26_reproducibility_bundle.json](reports/layer26_reproducibility_bundle.json).

## What the system can currently demonstrate

The current target-blind benchmark records:

- genuine structural recovery: 1/6;
- partial structural signal: 4/6;
- miss: 1/6;
- false positives: 0;
- negative controls: 3/3;
- leakage events: 0;
- numerical discovery experiments: 0;
- opaque-ID rediscovery: passed; and
- deterministic reruns: passed.

This is evidence of a bounded structural search capability, not a strong
general mathematical discovery system.

Layer-20 utility result:

- verdict: LIMITED_STRUCTURAL_UTILITY_DEMONSTRATED;
- cases: 15;
- structural exact: 1;
- structural valid alternatives: 6;
- structural partial: 0;
- structural misses: 8;
- false positives: 0;
- negative controls: 5/5;
- target-blind leakage audit: PASS;
- opaque-ID synthesis: PASS;
- deterministic reruns: 3/3;
- open-discovery generated/pruned/serious: 62/650/0;
- discovery numerical experiments: 0; and
- formal verification is available only for Layer 25's bounded Lean fragment;
  the production pipeline remains `FORMAL_PIPELINE_INCOMPLETE_OPEN`.

Layer-21 synthesis result:

- verdict: LIMITED_GENERATIVE_SYNTHESIS_DEMONSTRATED;
- cases: 12 target-blind controlled cases;
- opaque-ID positive cases: 2;
- open discovery: raw 144, valid 50, invalid 94, unknown 0, retained classes
  62, serious candidates 0;
- discovery numerical experiments: 0; runtime LLM calls: 0; and
- deterministic digest: `layer21_benchmark_digest.4c26807e3ed03a83`.

The full case disclosure is in
[layer21_generative_operator_synthesis.md](reports/layer21_generative_operator_synthesis.md)
and the machine summary is in
[layer21_synthesis_utility.json](reports/layer21_synthesis_utility.json).

## Major known weaknesses

- The current Atlas `Identity` model remains a compatibility representation;
  the new Layer-15 theory adapter preserves that boundary and only explicitly
  executable equality ASTs enter the legacy equality closure.
- The new semantic core provides a bounded typed judgment, indexed-space,
  context, and validity-regime kernel, but it is not yet the implementation
  behind the legacy closure/search path.
- Relation-oriented cases currently show endpoint/family signal, not complete
  relation recovery.
- The quotient path is bounded and relative-complete only for an explicitly
  finite scope; global mathematical completeness is not implemented.
- The quotient path is parallel to legacy closure/search and does not yet
  replace it.
- Structural candidates are not theorems; formal proof and external novelty
  checking are not provided.

## Project-intent documents

Read these together, in this order:

1. [VISION.md](VISION.md)
2. [ARCHITECTURE.md](ARCHITECTURE.md)
3. [SCIENTIFIC_INVARIANTS.md](SCIENTIFIC_INVARIANTS.md)
4. [ROADMAP.md](ROADMAP.md)
5. [DECISIONS.md](DECISIONS.md)
6. [BASELINES.md](BASELINES.md)
7. [OPFORGE_ARCHITECTURE_V1_REVIEW.md](reports/OPFORGE_ARCHITECTURE_V1_REVIEW.md)
8. [layer15_semantic_core.md](reports/layer15_semantic_core.md)
9. [layer16_quotient_search.md](reports/layer16_quotient_search.md)
10. [layer17_bidirectional_reasoning.md](reports/layer17_bidirectional_reasoning.md)
11. [layer18_proof_planning.md](reports/layer18_proof_planning.md)
12. [layer19_verification.md](reports/layer19_verification.md)
13. [layer20_practical_utility.md](reports/layer20_practical_utility.md)
14. [layer21_generative_operator_synthesis.md](reports/layer21_generative_operator_synthesis.md)
15. [layer21_synthesis_utility.json](reports/layer21_synthesis_utility.json)

## Required checks before further work

From the repository root:

```bash
git diff --check
cmake -S . -B build -DOPFORGE_BUILD_TESTS=ON
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/opforge benchmark blind_rediscovery atlas
./build/opforge benchmark scaling atlas --medium-operators 50
./build/opforge benchmark open_search atlas
./build/opforge benchmark quotient_search atlas
./build/opforge benchmark goal_search atlas
./build/opforge benchmark proof_plan atlas
./build/opforge benchmark verification atlas
./build/opforge benchmark utility_gate atlas
./build/opforge benchmark synthesis_utility atlas
```

The blind benchmark must retain its honest MISS and partial outcomes. Any
future Layer 20 work must pass the Layer Gate in `ROADMAP.md` and preserve the
Layer-16 lossless/lossy, Layer-17 goal-status, and Layer-18 proof-boundary
contracts.

Layer 16 acceptance audit result: **LAYER 16 DoD SATISFIED — LAYER 17 SAFE TO
BEGIN**.

Layer 17 acceptance result: **LAYER 17 DoD SATISFIED — LAYER 18 SAFE TO
BEGIN**.

Layer-17 final verification: repository CTest 4/4, clean Release CTest 4/4,
clean ASan/UBSan CTest 4/4, frozen blind/scaling/open/quotient baselines
unchanged, three-run goal and blind deterministic exports identical, and
git diff --check passed. The detailed metrics and limitations are in
[reports/layer17_bidirectional_reasoning.md](reports/layer17_bidirectional_reasoning.md).

Layer-18 acceptance result: **LAYER 18 DoD SATISFIED — LAYER 19 SAFE TO
BEGIN**. This authorizes a separately scoped Layer-19 verification-backend
task only; it does not claim that any structural candidate is formally proved.
The proof-planning suite covers trusted facts, open/unknown/falsified/
contradicted obligations, shared DAGs, cycles, replay/invalidation, indexed
families, evidence-level safety, negative controls, accounting, and deterministic
real Layer-17 candidate conversion. Detailed per-case results are in
[reports/layer18_proof_planning.md](reports/layer18_proof_planning.md).

Layer-19 acceptance result: **LAYER 19 DoD SATISFIED — LAYER 20 SAFE TO BEGIN
AS A SEPARATE TASK**. The exact internal verifier is deliberately narrow and
the production formal backend remains unavailable. Numerical verification is
post-search only and remains separate from discovery numerical experiments.
Detailed certificate, replay, counterexample, ResultBundle, and firewall
results are in [reports/layer19_verification.md](reports/layer19_verification.md).

Layer-19 final verification: repository Debug CTest 6/6, clean Release CTest
6/6, clean ASan/UBSan CTest 6/6, Layer-19 JSON determinism across three runs,
numerics firewall PASS, frozen blind/scaling/open/quotient/goal/proof results
preserved, and `git diff --check` passed.

Layer-20 evaluation result:
LIMITED_STRUCTURAL_UTILITY_DEMONSTRATED. The complete case-by-case
evaluation, target-blind masking audit, opaque-ID rerun, proof/evidence
scorecards, construction-grammar ceiling, forward-discovery comparison, and
deterministic machine output are in
[reports/layer20_practical_utility.md](reports/layer20_practical_utility.md)
and [reports/layer20_practical_utility.json](reports/layer20_practical_utility.json).

## Layer 22 constraint-guided synthesis

Layer 22 is implemented as a separate target-directed constraint layer. Its
verified verdict is **CONSTRAINT_GUIDED_SYNTHESIS_DEMONSTRATED**. The controlled
suite demonstrates type-only ambiguity, adjoint/commutator/conjugation/index
property reduction, left versus two-sided inverse obligations, a false-property
negative, UNKNOWN preservation, and two opaque-ID positive reruns. Leakage,
scorer isolation, numerics/LLM firewalls, deterministic replay, and the real
Atlas semantic-ceiling probe passed.

Measured command result:

- 11 target-blind controlled cases;
- 2 opaque-ID positive cases;
- deterministic replay 3/3, digest
  `layer22_benchmark_digest.d148a171b146b533`;
- scaling type-compatible Layer-21 view / Layer-22 retained classes:
  `39/1`, `132/1`, `279/1` for 3/6/9 operators;
- discovery/synthesis numerics `0`, runtime LLM calls `0`, unrestricted linear
  combinations disabled;
- real Atlas fully structured facts: `6`; self-adjoint probe:
  `UNSUPPORTED_CONSTRAINT_LANGUAGE`; and
- Layer 23 is implemented as a separate rich-semantic path; its measured
  result is recorded below.

The full constraint ceiling and per-case output are in
[reports/layer22_constraint_guided_synthesis.md](reports/layer22_constraint_guided_synthesis.md)
and [reports/layer22_constraint_guided_synthesis.json](reports/layer22_constraint_guided_synthesis.json).

## Layer 23 rich mathematical semantics

Layer 23 adds explicit mathematical-space properties and relations, operator
property facts, typed reusable rule schemas, conservative propagation, and
goal-directed constructors for restriction, tensor, dual-map, adjoint,
composition, product, and controlled scalar combination descriptors. It keeps
Restriction distinct from Extension, dual maps distinct from adjoints, and
tensor/product/direct-sum forms distinct. Extension, pullback/pushforward,
arbitrary coefficient search, and formal theorem proving remain deferred.

The verified result is **RICH_OPERATOR_SEMANTICS_DEMONSTRATED**. The real Atlas
migration measured 6 previously fully structured facts, 321 newly structured
facts, 327 cumulative fully structured facts, 220 partial facts, and 0
unsupported facts. The migrated theory contains 47 spaces, 47 explicit space
property facts, 274 operator property facts, 0 explicit space relations, and 4
trusted rule schemas. Real Atlas probes found 88 linear, 47 space, 0 indexed,
and 10 inverse/commutation facts; partial facts were not promoted.

The target-blind suite has 14 cases, including restriction/tensor/dual-map
positives, missing-prerequisite and dual-versus-adjoint negative controls,
cross-space preservation, partial-fact and numerical firewalls, and 2 opaque-ID
reruns. Scaling records Layer-21 attempts / Layer-23 attempts of `7/21`,
`7/78`, and `7/171` for 3/6/9 operators, with 2 retained classes and no
unknown type decisions in those finite probes. The deterministic digest is
`layer23_benchmark_digest.6b6b46b6e7002750`.

The complete case disclosure, semantic firewall, metrics, limitations, and
machine-readable output are in
[reports/layer23_rich_mathematical_semantics.md](reports/layer23_rich_mathematical_semantics.md)
and [reports/layer23_rich_mathematical_semantics.json](reports/layer23_rich_mathematical_semantics.json).

## V3.0 research architecture contract

V2 remains the frozen bounded mathematics core at
`5b692af55b6f192f33c941510efea1bc202dec6a` with verdict
`V2_LIMITED_MATHEMATICS_CORE_DEMONSTRATED`. V3 development is isolated on
`development/math-core-v3` and does not modify the V2 production refs or V2
blind benchmarks.

V3.0 establishes model-only scaffolding for `ResearchProblem`, `ResearchState`,
`Conjecture`, `Strategy`, scoped `FailureMemory`, safe
`VerificationFeedback`, and deterministic `ResearchTrace`. It does not claim
research capability and does not implement V3.1+ search, conjecture generation,
strategy execution, physics, numerics-guided discovery, or runtime LLM use.

The architecture report and machine-readable contract are in
[reports/OPFORGE_V3_ARCHITECTURE.md](reports/OPFORGE_V3_ARCHITECTURE.md) and
[reports/opforge_v3_architecture.json](reports/opforge_v3_architecture.json).

## V3.2 structural conjecture generation

V3.2 is implemented on `development/math-core-v3` as
`V3_2_LIMITED_STRUCTURAL_CONJECTURE_GENERATION_DEMONSTRATED`. The production
generator consumes visible `ResearchState` structure and an explicit
deterministic policy, then emits bounded conjectures/auxiliary lemmas,
provenance, novelty and utility classifications, proof obligations, failure
records, relevance metrics, and a pre-verification digest. Materialization is
explicit and never promotes generated claims into trusted lemmas.

The fresh suite covers 20 required capability checks plus target-copy and
budget controls. It preserves V3.1 lifecycle semantics, uses opaque structural
IDs, and keeps V1/V2 refs unchanged. V3.3 strategy/controller work is now
implemented as a bounded, deterministic capability with its own fresh suite.
Details are in
[reports/OPFORGE_V3_2_CONJECTURE_GENERATION.md](reports/OPFORGE_V3_2_CONJECTURE_GENERATION.md)
and [reports/opforge_v3_2_conjecture_generation.json](reports/opforge_v3_2_conjecture_generation.json).

## V3.3 deterministic strategy selection and bounded execution

V3.3 is accepted as `V3_3_LIMITED_RESEARCH_STRATEGY_SELECTION_DEMONSTRATED`.
The production path is split into `StrategyPlanner`, `StrategySelector`, and
`StrategyExecutor`, with explicit `VALID`/`OPEN`/`UNSUPPORTED`/`INVALID`
preconditions, lexicographic decision records, deterministic tie retention,
scoped FailureMemory, typed lifecycle transitions, and one-step resource
bounded execution. The fresh suite has 20 checks, including opaque structural
IDs, exact-repeat suppression, changed-state re-admission, budget versus
relative-exhaustion distinction, codec replay, and no auto-trust.

Debug, Release, and ASan/UBSan CTest each pass 18/18; Lean 4.33.0 formal
verification passes; three identical runs produce digest
`v3.3-strategy-metrics.3b47fc674395e97f`; and `git diff --check` passes. No
numeric discovery, runtime LLM, scorer/gold access, unrestricted linear
combinations, or verifier invocation was added. V3.4 has not started. Full
details are in
[reports/OPFORGE_V3_3_STRATEGY_SELECTION.md](reports/OPFORGE_V3_3_STRATEGY_SELECTION.md)
and [reports/opforge_v3_3_strategy_selection.json](reports/opforge_v3_3_strategy_selection.json).

## V3.1 production research lifecycle

V3.1 is accepted as `V3_1_RESEARCH_LIFECYCLE_DEMONSTRATED` on
`development/math-core-v3`. It adds deterministic validation and initialization
of `ResearchProblem`/`ResearchState`, typed guarded transitions, explicit goal
epistemic states, trusted-lemma and dependency-invalidation firewalls,
tamper-detecting transition replay, resource accounting, deterministic
`ResultBundle`, and a versioned production problem codec.

The fresh lifecycle suite contains 20 checks. Debug, Release, and ASan/UBSan
CTest each pass 16/16; the pinned Lean 4.33.0 formal regression passes; and
`git diff --check` passes. V1/V2 refs and mathematical behavior remain
unchanged. V3.2 conjecture generation and all later research capabilities have
not started. Full details are in
[reports/OPFORGE_V3_1_RESEARCH_LIFECYCLE.md](reports/OPFORGE_V3_1_RESEARCH_LIFECYCLE.md)
and [reports/opforge_v3_1_research_lifecycle.json](reports/opforge_v3_1_research_lifecycle.json).

## V3.4 bounded research frontier and backtracking

V3.4 is accepted as
`V3_4_LIMITED_BOUNDED_RESEARCH_BACKTRACKING_DEMONSTRATED`, with
`V3_4_EPISTEMIC_FALSIFICATION_FIREWALL_REPAIRED`. The initial V3.4 candidate
was rejected during acceptance audit because a structural `counterexample_for`
relation could be promoted without an exact certificate; that history is
preserved in the V3.4 report. The repair adds a
deterministic `ResearchController`, explicit `ResearchControlPolicy`, finite
`ResearchFrontier`, copy-resumed `ResearchCheckpoint` branches, control-level
failure classifications, explicit progress dimensions, canonical
cycle/duplicate suppression, scoped FailureMemory integration, and bounded
sibling backtracking. Structural counterexample artifacts remain candidates;
the controller does not invoke a verifier or synthesize falsifying feedback.
Only a replay-valid Layer-19 exact certificate linked to the same
target/context/regime may drive a falsifying lifecycle transition. Generated
conjectures never auto-trust.

The fresh suite contains 40 logical scenario labels and 67 custom assertions,
with 13 distinct problem values, 22 direct `run_bounded` calls, 2 replay-
internal controller runs, 24 total controller executions, and 20 aggregate
episode records. Aggregate metrics are 32 states created/unique, 33 strategy
executions, 10 backtracks, 14 duplicate states avoided, 12 cycles avoided, 10
conjectures, 8 subgoals, 13 relative-exhaustion episodes, 3 budget-ended
episodes, 2 open-unresolved episodes, 0 controller target falsifications, 0
false trusted promotions, and 0 negative-control violations. Debug, Release,
and ASan/UBSan CTest pass 19/19; Lean 4.33.0 passes. Full details are in
[reports/OPFORGE_V3_4_RESEARCH_BACKTRACKING.md](reports/OPFORGE_V3_4_RESEARCH_BACKTRACKING.md)
and [reports/opforge_v3_4_research_backtracking.json](reports/opforge_v3_4_research_backtracking.json).

V3.4 remains strictly bounded: no learned strategy policy, proof repair,
verifier-guided switching, numerical discovery, runtime LLM, physics, or
general autonomous-research claim. V3.5 is separately scoped below and does
not relax these boundaries.

## V3.5 bounded multi-stage lemma discovery and reuse

V3.5 is accepted as
`V3_5_LIMITED_MULTI_STAGE_LEMMA_REUSE_DEMONSTRATED`. It adds a deterministic
`LemmaRepository` owned by `ResearchState`, explicit candidate/promotion/reuse
transitions, mathematical lemma identity, dependency and consumer edges,
scope-aware trusted visibility, and transitive invalidation. Candidates remain
untrusted until the existing Layer-19 exact replay, Layer-25 formal replay, or
explicitly accepted structural-derivation route succeeds. Numerical,
approximation, correspondence, analogy, partial/open, rejected-proof, branch
success, and repeated-rediscovery evidence remain unable to promote a lemma.

The fresh V3.5 suite contains 30 logical labels and 82 assertions. It records
21 generated candidates, 1 exact trusted lemma, 1 formal trusted lemma, 1
unsupported-open control, a genuine L1 -> L2 dependency chain, 2 reuse events,
1 multi-consumer lemma, 3 transitive invalidations, 1 causal ablation failure,
1 relative-exhaustion control, and 1 separate budget-ended control. It reports
0 false trusted promotions, 0 false falsifications, and 0 negative-control
violations. The relevance control measures 21 full-theory items, a 5-item
target slice, and 352 avoided out-of-slice branches. Three identical runs
reproduce `v3.5-lemma-metrics.d3f71c7cfd671fb7`.

Final Debug, Release, and ASan/UBSan CTest each pass 20/20; Lean 4.33.0 and
V3.1-V3.4 regressions pass; and `git diff --check` passes. V3.5 still makes no
general autonomous-research claim, starts no V3.6 work, and leaves formal
coverage narrow. Full details are in
[reports/OPFORGE_V3_5_MULTI_STAGE_LEMMA_REUSE.md](reports/OPFORGE_V3_5_MULTI_STAGE_LEMMA_REUSE.md)
and [reports/opforge_v3_5_multi_stage_lemma_reuse.json](reports/opforge_v3_5_multi_stage_lemma_reuse.json).

## V3.6 relevance-directed bounded scheduling

V3.6 is accepted as
`V3_6_LIMITED_RELEVANCE_DIRECTED_RESEARCH_SCHEDULING_DEMONSTRATED`. It adds a
first-class deterministic `ResearchAgenda`, structured-key
`ResearchScheduler`, bounded scheduled-controller integration, explicit
readiness transitions, suspend/resume, fairness, local frontier exhaustion,
scope-aware lemma reuse, and tamper-detect checkpoint serialization. The fresh
suite has 32 logical labels and 44 assertions; its long episode records 12
decisions, 2 dynamic readiness transitions, 2 suspensions, 1 resumption, 4
strategy executions, and 8 trusted-lemma reuse events. It reports zero false
trusted promotions, zero false falsifications, and zero negative-control
violations.

Debug, Release, and ASan/UBSan full CTest pass 21/21 with Lean 4.33.0. V3.1,
V3.2, V3.3, V3.4, and V3.5 regressions pass. V3.6 remains bounded and
deterministic: it does not claim autonomous general research and does not
start V3.7. Full details are in
[reports/OPFORGE_V3_6_RESEARCH_SCHEDULING.md](reports/OPFORGE_V3_6_RESEARCH_SCHEDULING.md)
and [reports/opforge_v3_6_research_scheduling.json](reports/opforge_v3_6_research_scheduling.json).

## V3.7 safe verification feedback and bounded proof repair

V3.7 is demonstrated as
`V3_7_SAFE_BOUNDED_VERIFICATION_FEEDBACK_AND_PROOF_REPAIR_DEMONSTRATED`.
It adds a typed, intentionally lossy verifier-feedback projection, bounded
repair planning, lifecycle-recorded repair actions, later agenda consumption,
real suspend/resume, repeat suppression, and an integrity-checked checkpoint
extension. The fresh suite has 40 logical scenarios and 89 assertions. Its
bounded missing-premise episode records 1 feedback event, 1 repair plan, 1
repair attempt, and 1 successful untrusted repair, ending
`RESOURCE_BUDGET_ENDED`; it is not reported as proof or exhaustion. The
acceptance-coverage closure adds a bounded causal repair cycle (2 attempts,
1 canonical duplicate suppression), successful repair followed by 1 later
re-verification, one shared missing premise unblocking 2 consumers (with a
2-consumer no-promotion ablation), and 1 typed invalidation propagating to 2
stale downstream consumers while preserving 1 unrelated consumer.

The temporal firewall records feedback only after the scheduling decision that
produced the obligation, and later agenda rebuilds consume it. Timeout,
backend-unavailable, and unsupported feedback remain suspended/unknown; proof
rejection is not falsification; and only the existing exact certificate/replay
route can falsify. Generated premises never auto-trust. Scorer, gold, expected
route/proof, benchmark-case, evaluator fields, numerical discovery, and runtime
LLM are absent/zero. Full details are in
[reports/OPFORGE_V3_7_VERIFICATION_FEEDBACK_PROOF_REPAIR.md](reports/OPFORGE_V3_7_VERIFICATION_FEEDBACK_PROOF_REPAIR.md)
and [reports/opforge_v3_7_verification_feedback_proof_repair.json](reports/opforge_v3_7_verification_feedback_proof_repair.json).
The closure suite records 0 false trusted promotions, 0 false falsifications,
and 0 negative-control violations; exact repeat suppression remains distinct
from causal cycle suppression.

## V3.8 fresh untouched research evaluation

V3.8 is closed as
`V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED`. The accepted V3.7
production boundary remained frozen at commit
`214fd707e56172f19f33016ccd3eadf0ccc9c3b6`, tree
`63a1825f5b164ffeb164afd2b5c363f2bbf2de93`, with the include/src manifest
hash unchanged at
`66f0b9e7cd7141bafc48c70cc54d7e38a387f840be58626a8759dedde20ef04a`.

The final fresh manifest has 48 unique ResearchProblem values across 12
families, generated deterministically from
`u38-deterministic-seed-20260823`, with manifest digest
`v3.8-fresh-manifest.88c72c826e0ac5f8`. The pre-freeze harness smoke defect
was isolated to input identity construction, preserved as
`evaluation/v3_8_harness_smoke_invalid_manifest.json`, and excluded from all
metrics; no production code was changed to repair it.

Final outcomes are 0 proved, 2 falsified, 20 open-unresolved, 0 relative-
exhausted, 22 resource-budget-ended, 4 unsupported-language, and 0 invalid.
Freshness audit, 48/48 deterministic per-case replay, 48/48 checkpoint
round-trips, 48/48 tamper rejections, and 9/9 fresh trust controls pass with
zero false trusted promotions, false falsifications, and negative-control
violations. The report records the bounded process totals and honest
limitations, including the absence of a public executable suffix-resume API.
This evaluation does not claim high solve rate or autonomous general research,
and V3.9 has not started.

## V3.8R integration remediation

V3.8R is closed as the bounded development verdict
`V3_8R_INTEGRATION_REMEDIATION_DEMONSTRATED` at commit
`406fecb4766ffc6386f96af30253f8488f431c33`, tree
`abcd4a53e10075004b0a76b70cc60aa6a9c88a70`, parent
`eaa98f268bb24d83f221352967cf28865dd8e8ca`. It adds a generic exact relation
contract, separates structural progress from target proof closure, restores
trusted-lemma reuse agenda reachability, makes repair-scope projection
explicit, adds bounded verification fairness, and records auditable progress
trace fields. The fresh development suite is 48 scenarios/77 assertions.

The original V3.8 result remains unchanged and remains historical blind
evidence: 0 proved, 2 falsified, 20 open, 22 budget-ended, and 4 unsupported.
The 48-case post-remediation run is diagnostic replay only, not a new blind
evaluation. Debug, Release, and ASan/UBSan CTest are 23/23; exact Lean 4.33.0
passes; false trusted promotions, false falsifications, and negative-control
violations are all zero. V3.8B requires a new untouched manifest and new case
IDs. V3.9 has not started.

## V3.8C evidence-preserving positive closure pipeline

V3.8C is closed as bounded development-remediation evidence with verdict
`V3_8C_EVIDENCE_PRESERVING_POSITIVE_CLOSURE_PIPELINE_DEMONSTRATED`. It is not a
new blind generalization evaluation and does not start V3.9. The accepted base
is V3.8R commit `406fecb4766ffc6386f96af30253f8488f431c33`, tree
`abcd4a53e10075004b0a76b70cc60aa6a9c88a70`.

The generic opt-in route now dispatches ordinary proof obligations through
typed Layer-19 requests, certificate replay, sanitized feedback,
`ResearchLifecycle`, and a later agenda rebuild. Direct target proof requires
matching accepted evidence, target, context, regime, and proof-plan linkage;
target-as-axiom insertion, stale evidence, unsupported routes, unavailable
backends, and proof rejection remain non-proof outcomes. Generated conjectures
become `GENERATED` untrusted `LemmaRecord` candidates only. Natural exact
verification can promote a candidate, make reuse reachable, and unblock two
compatible consumers; no-promotion, numeric, analogy, wrong-scope, and
invalidation controls remain blocked or rejected. A supported repair chain
opens a missing premise, establishes it, performs later re-verification, and
discharges the dependent target without same-step rewriting.

The fresh development executable reports 92 scenarios and 100 assertions,
identically in 3 runs. Progress is split into structural state, goal
dependency, conjecture, lemma candidate, trusted knowledge, proof obligation,
target epistemic, proved-event, and falsified-event metrics, with separate
proof-obligation creation/selection/request/discharge/open/unsupported/
suspended counters and auditable state/agenda/strategy/budget trace fields.
Debug, Release, and ASan/UBSan CTest are each 26/26; Lean 4.33.0 passes;
false trusted promotions, false falsifications, and negative-control violations
are zero.

The 72 V3.8B Attempt #2 records remain diagnostic only under
`V3_8B_DIAGNOSTIC_REPLAY_AFTER_V3_8C`: 72/72 replay, checkpoint, and tamper
checks pass with 0 false trust, 0 false falsification, and 0 negative-control
violations. Historical V3.8/V3.8B reports and metrics were not rewritten.
Full details are in
[reports/OPFORGE_V3_8C_POSITIVE_CLOSURE_PIPELINE.md](reports/OPFORGE_V3_8C_POSITIVE_CLOSURE_PIPELINE.md)
and [reports/opforge_v3_8c_positive_closure_pipeline.json](reports/opforge_v3_8c_positive_closure_pipeline.json).
V3.9 has not started.

## V3.8C-R autonomous verification-to-repair handoff

V3.8C-R is closed as DEVELOPMENT remediation evidence with verdict
`V3_8C_R_AUTONOMOUS_VERIFICATION_REPAIR_HANDOFF_DEMONSTRATED`. It connects
ordinary recorded verification feedback to the existing bounded repair planner
without evaluator-supplied repair input. Its integrated positive route records
`MissingPremise`, schedules a typed premise repair, verifies the premise, and
re-verifies the target in a later step. The open control remains open/resource-
ended. This is not blind evidence and V3.9 has not started. Details are in
[reports/OPFORGE_V3_8C_R_AUTONOMOUS_VERIFICATION_REPAIR_HANDOFF.md](reports/OPFORGE_V3_8C_R_AUTONOMOUS_VERIFICATION_REPAIR_HANDOFF.md).

## V3.8C-S autonomous research bootstrap

V3.8C-S is closed as DEVELOPMENT remediation evidence with verdict
`V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP_DEMONSTRATED`. The public
`ResearchController::run_autonomous_research` entrypoint now accepts a
`ResearchProblem` plus bounded policies and autonomously performs lifecycle
initialization, typed root classification, agenda/frontier materialization,
existing strategy execution, lifecycle-generated obligations, verification,
lemma promotion/reuse, bounded backtracking, and V3.8C-R repair handoff.

The fresh suite has 117 non-vacuous production-API assertion groups. Direct,
structural, auxiliary-lemma, integrated repair, and explicit-dependency roots
reach `TARGET_PROVED`; a decomposed shared-consumer case promotes one lemma and
unblocks both declared consumers while its broader root ends honestly at its
resource bound. False trusted promotions, false falsifications, negative-
control violations, numerical discovery, and runtime LLM use are zero.
Checkpoint round-trip, tamper rejection, deterministic replay, Debug/Release/
ASan/UBSan 29/29, and Lean 4.33.0 pass.

This closes the pre-manifest production integration blocker only. Historical
V3.8D Attempt #1/#2/#3 records remain unchanged, no blind manifest was created,
and no fresh blind generalization claim is made. After acceptance, a new
V3.8D Attempt #4 may begin only with a new seed, case IDs, problem/target
canonicals, and manifest. V3.9 may not begin. Details are in
[reports/OPFORGE_V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP.md](reports/OPFORGE_V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP.md).
