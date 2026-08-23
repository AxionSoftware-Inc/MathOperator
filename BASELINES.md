# OpForge frozen baselines

These are scientific and engineering baselines, not performance targets. A
future change may improve them, but unexplained regressions block layer
advancement. Baselines must be interpreted with the architecture and invariants
documents, not as claims of general mathematical capability.

## Phase 0 semantic baseline

Current loaded Atlas:

- operators: 98;
- mathematical spaces: 47;
- typed relations: 119;
- semantic mathematical statements: 67;
- machine-executable equality statements: 6;
- non-executable semantic statements: 61.

Phase-0 equality closure:

- generated: 20;
- accepted: 10;
- duplicates: 10;
- contradictions: 0.

The six executable equalities are the only identity records allowed into the
current equality closure/rewrite boundary. Semantic relation statements remain
Atlas evidence until a typed proposition/proof model can represent them safely.

Numerical discovery invariant:

- open structural discovery performs zero numerical discovery experiments;
- numerical execution is an explicit downstream proof/diagnostic path; and
- incomplete candidates cannot enter that path.

## Scientific Regression Benchmark v1

The current target-blind positive suite reports:

- genuine structural recovery: 1/6;
- partial structural signal: 4/6;
- miss: 1/6;
- false positives: 0;
- negative controls passed: 3/3;
- benchmark leakage events: 0;
- numerical discovery experiments: 0;
- opaque-ID robustness: passed; and
- deterministic reruns: passed.

The strongest opaque-ID discovery is represented externally as a composition of
opaque operators. Partial results are not counted as full recall. Relation cases
currently test endpoint/family signal rather than complete relation-kind
recovery.

The complete case-by-case disclosure, masking audit, ablations, metric
definitions, and final verdicts are in
[scientific_regression_baseline_v1.md](reports/scientific_regression_baseline_v1.md).

## Scaling baseline

The direct structural scaling run reports:

| Operators | Compatible structural candidates |
|---:|---:|
| 12 | 25 |
| 50 | 150 |
| 98 | 391 |

These are raw/direct structural-stage quantities. They are not the same as the
multi-cycle open-search retained candidate count. In the current open campaign:

- generated candidate IDs retained after bounded multi-stage processing: 62;
- cumulative frontier candidates pruned across two cycles: 650;
- serious candidates: 0; and
- numerical experiments: 0.

The counts measure different stages and must not be cosmetically normalized.
Definitions and the `391` versus `62`/`650` explanation are frozen in the
scientific regression report.

## Layer-24 search scalability baseline

Layer 24 is a separate goal-directed path; the historical open-discovery
baseline above is unchanged. Verified result:

- verdict: `SCALABLE_CONSTRAINT_DIRECTED_SEARCH_DEMONSTRATED`;
- 8/8 finite reference/optimized cases have identical canonical exact and
  fully explored UNKNOWN sets;
- shallow constrained materialization reductions include commutator 10→8,
  conjugation 10→8, restriction 12→6, tensor 42→3, indexed 9→7, and UNKNOWN
  explosion 124→22; multi-step is 95→93 with conservative internal retention;
- finite exhaustive control: raw 12, one retained constructor representative,
  three primitive terminals, eight type-invalid, zero resource-pruned,
  `EXHAUSTED_RELATIVE_SPACE`, accounting pass;
- finite budget control: same raw 12, nine resource-pruned,
  `BUDGET_ENDED`, `relative_complete=false`;
- UNKNOWN budget control: 10 UNKNOWN states, 8 deferred,
  `INCOMPLETE_UNKNOWN`;
- distractor scaling (synthetic fixture): full theory 16→1006 operators,
  relevant slice fixed at 4, optimized materialization fixed at 8;
- million-scale stress: 1,000,000 raw, 999,999 avoided, 1 materialized, 1
  retained, 0 UNKNOWN, `EXHAUSTED_RELATIVE_SPACE` for the declared synthetic
  relative space; and
- controlled vector-calculus seed probe: 12 operators, 39 full facts,
  11-operator/33-fact slice, 19 materialized, 8 retained, 0 UNKNOWN;
- full production Atlas integration through `AtlasLoader::load("atlas")`: 98
  operators, 47 spaces, 119 relations, 67 statements (6 executable equalities,
  61 semantic statements), Atlas digest
  `layer24-atlas-snapshot.267014ce981723bb`;
- full Layer-23 migration: 6 previous fully structured, 321 newly structured,
  327 cumulative fully structured, 220 partial, 0 unsupported; 47 space
  properties, 0 structured space relations, 274 operator properties, and 4
  trusted rules;
- full-Atlas probe: 8 operators / 24 facts / 1 space / 4 rules in the slice;
  optimized 64 attempted, 72 materialized, 64 exact retained, 0 UNKNOWN;
  full reference 58016 attempted, 20579 materialized, 64/64 canonical
  equivalence, `EXHAUSTED_RELATIVE_SPACE`; and
- full-Atlas three-run replay, Theory-mutation cache invalidation, Context
  isolation, and Regime isolation: passed.

Full case outputs, scorer isolation, ledger controls, and machine metrics are
in `reports/layer24_search_scalability_v2.md` and
`reports/layer24_search_scalability_v2.json`.

## Layer 15 regression verification

Layer 15 was added as a separate semantic-core library surface. The frozen
discovery path was rerun after the change and retained the exact blind,
scaling, open-search, opaque-ID, deterministic, leakage, and numerical-isolation
results above. Verification used:

- clean configure/build in `/tmp/opforge-layer15-clean-v1`;
- CTest: 2/2 passed in the clean build;
- AddressSanitizer/UndefinedBehaviorSanitizer configure/build in
  `/tmp/opforge-layer15-asan-v1`; and
- sanitizer CTest: 2/2 passed.

The pre-existing compiler warnings are aggregate-initializer warnings in older
Atlas/discovery/axiomatic sources; Layer-15 sources introduced no warning in
the clean or sanitizer build. Full migration counts and the exact baseline
comparison are in [layer15_semantic_core.md](reports/layer15_semantic_core.md).

## Layer 16 quotient-search baseline

The Layer-16 path is measured separately from the legacy scaling/open-search
path. It uses an ordered-pair construction grammar over the migrated typed
operator declarations:

| Operators | Legacy compatible/raw reference | Layer-16 raw | Type-valid | Type-invalid | Classes | Runtime ms |
|---:|---:|---:|---:|---:|---:|---:|
| 12 | 25 | 144 | 58 | 86 | 58 | 14.178 |
| 50 | 150 | 2,500 | 217 | 2,283 | 217 | 187.060 |
| 98 | 391 | 9,604 | 488 | 9,116 | 488 | 699.433 |

The stages are intentionally not conflated: the legacy counts include Atlas
structure/regularity checks, while Layer 16 currently uses the Layer-15
typed domain/codomain fragment. The deterministic finite benchmark reports
`EXHAUSTED_RELATIVE_SPACE`; its budgeted rerun reports `BUDGET_ENDED`.

The streamed synthetic benchmark processed 1,000,000 raw constructions with
5 retained classes, 999,995 lossless reductions, 0 lossy reductions, and
`INCOMPLETE_UNKNOWN` because unknown candidates were retained rather than
rejected. It retained no per-candidate ledger records in stress mode.

The implementation and full ledger counts are in
[layer16_quotient_search.md](reports/layer16_quotient_search.md).

## Layer 17 goal-directed baseline

Layer 17 is measured by the separate command:

```bash
./build/opforge benchmark goal_search atlas
```

The controlled positive suite reports four single structural solutions and one
multiple-solution case:

| Case | Result | Relative complete |
|---|---|---|
| composition | `SOLVED_STRUCTURALLY` | yes |
| trusted identity | `SOLVED_STRUCTURALLY` | yes |
| indexed family | `SOLVED_STRUCTURALLY` | yes |
| multistep | `SOLVED_STRUCTURALLY` | yes |
| multiple solution | `MULTIPLE_STRUCTURAL_SOLUTIONS` | yes |

Negative controls remain explicit: impossible type and incompatible regime are
`INVALID_PROBLEM`; missing prerequisite and approximation-vs-equality are
`NO_SOLUTION_IN_RELATIVE_SPACE` with relative completeness; the unknown-type
case is `UNDER_SPECIFIED`. A separate unknown-side-condition regression ends
`INCOMPLETE_UNKNOWN` without a solution.

The finite three-atom goal grammar reports three constructions, three retained
classes, three solutions, and `EXHAUSTED_RELATIVE_SPACE`. The same grammar with
budget one reports one construction, two budget-pruned items,
`BUDGET_ENDED`, and `relative_complete=false`. Forward construction counts,
quotient classes, meetings, decompositions, and goal ledger counts are exported
separately; they are not relabelled as one recall number.

The controlled performance comparison reports 21 retained forward states from
42 forward-only constructions versus 6 retained states from 6 constructions on
the bidirectional path, with 3 backward states and fewer meetings in the latter
run. This is a bounded target-oriented comparison, not a universal complexity
claim.

Layer 17 does not add any quotient using the 180 partially structured Layer-15
facts. The Layer-16 partial-fact-removal test remains a required dependency and
passes. The open discovery baseline remains unchanged: structural 1/6, partial
4/6, miss 1/6, false positives 0, negative controls 3/3, leakage 0, and
numerical discovery 0.

The full design, per-case metrics, finite/budget details, target-blind boundary,
and limitations are in
[layer17_bidirectional_reasoning.md](reports/layer17_bidirectional_reasoning.md).

## Layer 18 proof-planning baseline

Layer 18 is measured separately with:

```bash
./build/opforge benchmark proof_plan atlas
```

It does not alter discovery counts. The real Layer-17 composition candidate
produces a proof plan with 13 generated obligation attempts, 7 unique
obligations, 6 lossless duplicate joins, 7 structural discharges, 11 DAG
nodes, and 14 edges. The plan status is
`COMPLETE_AT_REQUIRED_LEVEL` at `STRUCTURAL`; it is not `PROVED`.

Controlled proof-plan status baseline:

| Case | Status | Generated / unique / duplicate |
|---|---|---:|
| trusted fact | `COMPLETE_AT_REQUIRED_LEVEL` | 3 / 3 / 0 |
| missing premise | `INCOMPLETE_OPEN_OBLIGATIONS` | 6 / 5 / 1 |
| unknown regime | `BLOCKED_UNKNOWN` | 3 / 3 / 0 |
| falsified target | `FALSIFIED` | 1 / 1 / 0 |
| contradicted regime | `CONTRADICTED` | 3 / 3 / 0 |
| shared DAG | `COMPLETE_AT_REQUIRED_LEVEL` | 7 / 5 / 2 |
| cyclic dependency | `CYCLIC` | 7 / 5 / 2 |
| indexed nilpotence | symbolic-level complete | 4 / 4 / 0 |

Every Layer-18 plan satisfies `generated = unique + duplicate` and the
lossless terminal-category accounting invariant. Replay after removing a
trusted fact keeps the plan ID but reopens the dependent obligation. The three
Layer-17 multiple-solution candidates retain three separate proof-plan IDs.

The proof-planning report is
[layer18_proof_planning.md](reports/layer18_proof_planning.md). These are
audit/status baselines, not theorem or performance claims.

## Layer 19 verification baseline

Layer 19 is measured separately with:

```bash
./build/opforge benchmark verification atlas
./build/opforge benchmark synthesis_utility atlas
```

The capability baseline is:

- internal exact backend: structured type/definedness, exact literals, and
  bounded trusted rewrite replay;
- numerical backend: explicit post-search support and suspicious-counterexample
  candidates only;
- formal proof/refutation capabilities: unavailable;
- formal status: `FORMAL VERIFICATION BACKEND: NOT YET IMPLEMENTED`.

Controlled results include exact trusted rewrite and exact typing certificates,
`UNSUPPORTED` for an unsupported exact fragment, exact literal falsification,
`NUMERICALLY_SUPPORTED` with a formal requirement deliberately left open, and a
numerical suspicious counterexample that is not marked as exact refutation.
Certificate replay succeeds on unchanged Theory and invalidates after removal
of the trusted rewrite dependency. Multiple certificates remain attached to a
single obligation. ResultBundle IDs and Layer-19 semantic digests are
deterministic with wall-clock timing excluded.

The Layer-19 numerics firewall compares Layer-16 finite quotient classes,
Layer-17 exported candidate results, and the bounded open-discovery report
before and after a numerical verification request. It passes. This does not
change the frozen discovery numerical experiment count, which remains zero:
`discovery_numerical_experiments=0`. Verification requests are counted
separately as `verification_numerical_experiments`.

## Layer 20 practical utility baseline

Layer 20 is measured separately with:

    ./build/opforge benchmark utility_gate atlas

The frozen Layer-20 result is:

- 15 cases;
- structural exact/valid-alternative/partial/miss/false-positive:
  1/6/0/8/0;
- proof complete/partial/open/unsupported/falsified: 0/0/11/1/3;
- search exhausted/budget-ended/incomplete-or-invalid/unsupported-language:
  9/1/3/2;
- negative controls: 5/5;
- target-blind leakage audit: PASS;
- opaque-ID synthesis: PASS;
- deterministic replay: 3/3;
- legacy open discovery generated/pruned/serious: 62/650/0;
- target-free hidden forward fixture: raw 6, retained classes 4, lossless
  reductions 2, unresolved 0, status EXHAUSTED_RELATIVE_SPACE;
- discovery numerical experiments: 0; and
- formal backend: NOT YET IMPLEMENTED.

The budget-ended synthesis control has relative_complete=false and is never
counted as relative exhaustion. The real-Atlas transfer case is explicitly
NOT_RUN_REAL_ATLAS_LIMITATION; the controlled typed bridge probe is not called
a transfer theorem. The full case-by-case result and audit fields are in
reports/layer20_practical_utility.md and reports/layer20_practical_utility.json.

## Layer 21 generative synthesis baseline

Layer 21 is measured separately with:

```bash
./build/opforge benchmark synthesis_utility atlas
```

The historical Layer-20 section above is frozen. Layer 21 adds a generic
constructor grammar and does not alter the earlier counts.

Measured Layer-21 result:

- verdict: `LIMITED_GENERATIVE_SYNTHESIS_DEMONSTRATED`;
- 12 target-blind controlled cases;
- implemented families: composition, adjoint, left/right/two-sided inverse
  candidates, commutator, conjugation, and indexed instantiation;
- opaque-ID positives: 2;
- open policy enables composition and indexed instantiation only;
- open raw/valid/invalid/unknown: 144/50/94/0;
- open quotient merges/retained/serious/budget-pruned: 0/62/0/0;
- two UNKNOWN-precondition controls remain open and are not counted as valid
  theorems;
- tensor/product missing-constructor control remains `UNSUPPORTED_LANGUAGE`;
- target-blind leakage PASS, false positives 0, discovery numerics 0, runtime
  LLM calls 0, and unrestricted linear combinations disabled;
- deterministic replay: 3/3, digest
  `layer21_benchmark_digest.4c26807e3ed03a83`;
- Release CTest 8/8; ASan/UBSan CTest 8/8; and
- formal backend: `NOT YET IMPLEMENTED`.

The detailed case disclosure and exact canonical candidates are in
[reports/layer21_generative_operator_synthesis.md](reports/layer21_generative_operator_synthesis.md)
and [reports/layer21_synthesis_utility.json](reports/layer21_synthesis_utility.json).

## Layer 22 constraint-guided synthesis baseline

Layer 22 is measured separately with:

```bash
./build/opforge benchmark constraint_synthesis atlas
```

The historical Layer-20 and Layer-21 sections above remain frozen. The
Layer-22 result is:

- verdict: `CONSTRAINT_GUIDED_SYNTHESIS_DEMONSTRATED`;
- 11 target-blind controlled cases and 2 opaque-ID positives;
- type-only ambiguity retained 4 candidates;
- constrained adjoint, commutator, conjugation, and indexed cases retained 1
  exact structural-form candidate each;
- left-inverse retained 2 open candidates, while two-sided inverse retained 1
  open candidate; neither inverse law was claimed proven;
- false-property negative: 0 retained candidates; UNKNOWN property: 22 open
  candidates and 48 proof obligations;
- scaling Layer-21 type-only compatible / Layer-22 retained classes:
  `39/1`, `132/1`, `279/1` for 3/6/9 operators;
- leakage/scorer isolation PASS; opaque-ID PASS; numerics 0; runtime LLM 0;
- real Atlas probe: 6 fully structured facts,
  `UNSUPPORTED_CONSTRAINT_LANGUAGE`; and
- deterministic replay 3/3, digest
  `layer22_benchmark_digest.d148a171b146b533`.

Layer-22 raw attempt counts include pre-expansion applicability checks and
post-expansion type checks, so they are not required to equal Layer-21
generated-candidate counts. The detailed definitions and per-case outputs are
in [reports/layer22_constraint_guided_synthesis.md](reports/layer22_constraint_guided_synthesis.md)
and [reports/layer22_constraint_guided_synthesis.json](reports/layer22_constraint_guided_synthesis.json).

## Layer 23 rich mathematical semantics baseline

Layer 23 is measured separately with:

```bash
./build/opforge benchmark rich_semantics atlas
```

The verified result is `RICH_OPERATOR_SEMANTICS_DEMONSTRATED`. The migration
ledger reports 6 previously fully structured facts, 321 newly structured facts,
327 cumulative fully structured facts, 220 partial facts, and 0 unsupported
facts. The rich theory contains 47 spaces, 47 space-property facts, 274
operator-property facts, 0 explicit space relations, and 4 trusted rule
schemas. Real Atlas probes report 88 linear, 47 space, 0 indexed, and 10
inverse/commutation facts.

The target-blind suite has 14 cases and 2 opaque-ID positive reruns. Its
controls keep missing inclusion, dual-versus-adjoint, partial facts, numerical
closeness, and unknown regimes from becoming false positives. Scaling records
Layer-21 attempts / Layer-23 attempts `7/21`, `7/78`, and `7/171` for 3/6/9
operators; each retains 2 classes with peak retained frontier 2 and 0 unknown
type decisions. Leakage and opaque-ID checks pass; discovery numerics and
runtime LLM calls are 0; deterministic digest is
`layer23_benchmark_digest.6b6b46b6e7002750`.

Layer-23 metrics do not rewrite frozen Layer-20/21/22 baselines. Extension,
pullback/pushforward, arbitrary coefficient search, formal theorem proving,
and physics remain deferred.

## Layer 25 real formal verification baseline

Layer 19's historical baseline above remains a frozen snapshot taken before a
formal backend existed. Layer 25 now adds a separate real Lean path; it does
not rewrite the earlier Layer-19 metrics.

Measured command:

```bash
./build/opforge benchmark formal_verification atlas
```

Measured result:

- verdict: `REAL_FORMAL_VERIFICATION_DEMONSTRATED`;
- Lean `4.33.0`, `leanprover/lean4:v4.33.0`, independent kernel invocation;
- controlled formal cases: 17;
- formal verified / formal refuted / false-proof rejected: `6/1/1`;
- unsupported translation / missing premise / backend unavailable: `5/3/1`;
- production Atlas: 98 operators, 47 spaces, 325 eligible fully structured
  rich facts, 1/3 pipeline obligations formally discharged, 2 open;
- deterministic, tamper, Context, Regime, Theory, and backend-version replay
  controls: PASS;
- target-as-axiom, partial-fact, relation, sorry/admit/unsafe/axiom-source
  firewalls: PASS; and
- discovery numerics, runtime LLM calls, unrestricted linear combinations,
  physics, and Layer 26 implementation: zero/not present.

The complete case disclosure and limitation statement are in
`reports/layer25_formal_verification.md`; machine-readable output is in
`reports/layer25_formal_verification.json`.

## Layer 26 Mathematics Core v1 grand-evaluation baseline

Measured command:

```bash
./build/opforge benchmark grand_evaluation atlas \
  --report reports/layer26_mathematics_core_v1_grand_evaluation.md \
  --json reports/layer26_mathematics_core_v1_grand_evaluation.json \
  --manifest reports/layer26_evaluation_manifest.json \
  --bundle reports/layer26_reproducibility_bundle.json
```

Frozen result:

- verdict: `MATHEMATICS_CORE_V1_DEMONSTRATED`;
- physics readiness: `PHYSICS_PACK_SAFE_TO_BEGIN` for a separate future pack;
- manifest digest: `layer26-evaluation-manifest.3c3673e72514ee19`;
- 60 primary cases, 17 formal-subset records, 0 primary false positives;
- primary exact/valid-alternative/partial/miss totals: `20/14/13/13`;
- leakage, scorer isolation, opaque-ID, partial/formal, negative-control,
  determinism, reference-equivalence, and replay firewalls: PASS;
- actual production Atlas: 98 operators, 47 spaces, 58016 reference attempts,
  20579 materialized, 64 optimized retained classes, 0 unknown, and
  `EXHAUSTED_RELATIVE_SPACE`;
- formal subset: 6 verified, 1 refuted, 1 false-proof rejected, 5 unsupported,
  3 missing-premise, and 1 backend-unavailable controls;
- open discovery: 144 generated, 62 retained, 0 serious, 0 numerical; and
- evaluation-only million-scale UNKNOWN control: 1,000,000 raw, 999,995
  lossless reductions, 5 retained classes, 5 UNKNOWN candidates, 5 UNKNOWN
  equivalence/reduction decisions, accounting PASS,
  `INCOMPLETE_UNKNOWN`; UNKNOWN was neither rejected nor proven equivalent; and
- historical Layer-15–25 regressions: PASS.

The aggregate is not called recall: exact/structural recovery, valid
alternatives, partial recovery, misses, and false positives remain separate.
The report also explains why open-search `generated=62` and `pruned=650` are
multi-stage counts, while scaling `391` is a compatible-edge count.

Artifacts:

- `reports/layer26_mathematics_core_v1_grand_evaluation.md`;
- `reports/layer26_mathematics_core_v1_grand_evaluation.json`;
- `reports/layer26_evaluation_manifest.json`; and
- `reports/layer26_reproducibility_bundle.json`.

## Required baseline commands

```bash
./build/opforge benchmark blind_rediscovery atlas
./build/opforge benchmark scaling atlas --medium-operators 50
./build/opforge benchmark open_search atlas
./build/opforge benchmark quotient_search atlas
./build/opforge benchmark goal_search atlas
./build/opforge benchmark proof_plan atlas
./build/opforge benchmark verification atlas
./build/opforge benchmark search_scalability atlas
./build/opforge benchmark formal_verification atlas
./build/opforge benchmark grand_evaluation atlas
```

For a baseline rerun, record:

- command and configuration;
- Atlas/theory snapshot hash;
- classification and leakage results;
- candidate IDs/digests;
- raw/generated/canonical/pruned counts;
- numerical experiment count;
- deterministic comparison result; and
- termination/completeness status.

## Regression policy

A new layer must not advance if it silently changes a demonstrated baseline.
Any change in the following requires an explanation and updated audit:

- executable equality count or semantic/equality boundary;
- blind classification, leakage, or negative controls;
- opaque-ID behavior;
- deterministic candidate IDs or counts;
- scaling-stage definitions;
- numerical discovery count; or
- honest partial/MISS/unsupported/not-run statuses.

An improvement is not automatically valid if it converts an honest failure into
a pass through target coupling or a new heuristic.

## Temporary integrity probe disposition

`/tmp/opforge-integrity-probe.cpp` was an audit-only helper used to print
case-by-case masking details, run three blind repetitions, and perform
dependency ablations. It is intentionally outside the repository and must not
be added to the project checkpoint.

Persistent checks already live in the blind benchmark/test boundary: leakage,
negative controls, deterministic exports, opaque candidate-ID digests, scaling
counts, and numerical isolation. The probe's target-aware disclosure and
ablation printing remain report-generation tooling rather than production
discovery logic.

## V3.1 lifecycle baseline

The V3.1 baseline is a production lifecycle, not a mathematical capability
benchmark. The fresh suite has 20 checks covering deterministic validation and
initialization, problem codec round-trip, goal transitions, epistemic
separation, trusted-lemma acceptance, dependency invalidation, replay tamper
detection, resource termination distinction, and ResultBundle firewalls.

Measured gates on the V3.1 worktree:

- Debug CTest: 16/16 PASS;
- Release CTest: 16/16 PASS;
- ASan/UBSan CTest: 16/16 PASS; and
- Lean 4.33.0 formal regression: PASS.

The baseline records no new Atlas facts, search rules, ranking behavior,
numeric discovery, runtime LLM, scorer access, or V3.2 capability. The full
contract and machine-readable evidence are in
[reports/OPFORGE_V3_1_RESEARCH_LIFECYCLE.md](reports/OPFORGE_V3_1_RESEARCH_LIFECYCLE.md)
and [reports/opforge_v3_1_research_lifecycle.json](reports/opforge_v3_1_research_lifecycle.json).

## V3.2 structural generation baseline

The V3.2 baseline is a bounded generation contract, not a general
mathematical-completion claim. The fresh suite has 20 required checks and
additional target-copy/budget controls. Aggregate control-run metrics are:

- 28 generated/unique conjectures;
- 1 known duplicate and 1 known equivalent;
- 4 OPEN candidates and 28 explicit proof obligations;
- 124 raw constructor attempts;
- 534 safe relevance-slice branches avoided;
- 2 quotient/dedup reductions;
- 1 budget-ended run, 16 relative-exhaustion runs, 4 incomplete-unknown runs,
  and 1 invalid-problem run;
- exact/formal verification invoked: 0;
- false trusted promotions: 0; and
- negative-control violations: 0.

The V3.2 generator has no scorer/gold access, numeric guidance, or runtime LLM;
the V3.3 controller is a separate downstream module and is not a dependency of
this generator. Its report is
[reports/OPFORGE_V3_2_CONJECTURE_GENERATION.md](reports/OPFORGE_V3_2_CONJECTURE_GENERATION.md).

## V3.3 strategy selection and bounded execution baseline

The V3.3 baseline is a bounded research-process capability, not a general
mathematical-completion claim. Its fresh suite contains 20 checks over the
production planner, selector, executor, lifecycle, V3.2 generator bridge, and
problem codec. The representative emitted metric digest is
`v3.3-strategy-metrics.3b47fc674395e97f`; it reports 1 selected strategy, 2
retained tied alternatives, 5 executed steps, 2 failures, 1 exact repeat
avoided, 1 budget-ended run, 1 relative-exhaustion run, 0 false trusted
promotions, and 0 negative-control violations.

The selector uses an explicit lexicographic key and canonical ID tie-break;
there is no floating score. Candidate and execution inputs are visible
ResearchState/Problem data only. The suite verifies opaque IDs, deterministic
replay, scoped FailureMemory, changed-state re-admission, no auto-trust, and
the budget versus relative-exhaustion distinction. Debug, Release, and
ASan/UBSan full CTest pass 18/18; Lean 4.33.0 passes; and `git diff --check`
passes. No numeric discovery, runtime LLM, scorer/gold access, unrestricted
linear combinations, or formal verifier invocation was added.

The complete contract is in
[reports/OPFORGE_V3_3_STRATEGY_SELECTION.md](reports/OPFORGE_V3_3_STRATEGY_SELECTION.md)
and [reports/opforge_v3_3_strategy_selection.json](reports/opforge_v3_3_strategy_selection.json).

## V3.4 bounded frontier and backtracking baseline

V3.4 is a bounded research-process baseline, not a general mathematical
completion claim. The fresh suite contains 40 logical scenario labels and 67
custom assertions, not 40 independent case records. It materializes 13
distinct problem values, makes 22 direct `run_bounded` calls, performs 2
replay-internal controller runs, and retains 20 aggregate episode records.
Aggregate metrics are:

- 32 states created and 32 unique states;
- 33 selected and 33 executed strategies;
- 10 backtracks, 14 duplicate states avoided, and 12 cycles avoided;
- 10 conjectures generated and 8 subgoals generated;
- 13 frontier-exhausted-relative, 3 budget-ended, and 2 open-unresolved
  episodes;
- 0 controller target falsifications, 0 false trusted promotions, and 0
  negative-control violations;
- deterministic replay and tampered-trace rejection: PASS; and
- opaque structural-ID robustness: PASS.

The production contract uses explicit finite steps/frontier/strategy/
backtrack/structural/goal/obligation/conjecture/depth bounds. Structural
counterexample candidates remain open; only a replay-valid Layer-19 exact
certificate linked to the same target/context/regime can falsify. Relative
branch exhaustion cannot falsify or prove the target. Debug, Release,
and ASan/UBSan full CTest pass 19/19; Lean 4.33.0 passes. Numerical discovery,
runtime LLM, verifier-guided switching, proof repair, and V3.5 are not part of
this baseline. See
[reports/OPFORGE_V3_4_RESEARCH_BACKTRACKING.md](reports/OPFORGE_V3_4_RESEARCH_BACKTRACKING.md)
and [reports/opforge_v3_4_research_backtracking.json](reports/opforge_v3_4_research_backtracking.json).

## V3.5 multi-stage lemma reuse baseline

V3.5 is a bounded research-process baseline, not a general theorem-proving or
autonomous-research claim. The fresh suite contains 30 logical scenario labels
and 82 custom assertions. Its final metrics are:

- 21 generated and 21 unique lemma candidates, with 1 duplicate/equivalent
  candidate rejected;
- 1 exact and 1 formal trusted lemma, plus 1 unsupported formal candidate left
  open;
- 5 trusted promotions and 9 rejected promotion controls;
- 2 reuse events, 1 unique reused lemma, and 1 multi-consumer lemma;
- 4 dependency edges, 3 transitive invalidations, 2 stale consumers, and 1
  causal ablation failure;
- 1 budget-ended and 1 relative-exhaustion control;
- 0 false trusted promotions, 0 false falsifications, and 0 negative-control
  violations;
- 21 full-theory items, a 5-item relevance slice, and 352 avoided branches;
- three identical metric runs with digest
  `v3.5-lemma-metrics.d3f71c7cfd671fb7`.

Only replay-valid Layer-19 exact, replay-valid Layer-25 formal, and the
existing explicit structural trust routes promote. Numerical, partial/open,
analogy, approximation, correspondence, rejected-proof, structural
counterexample, branch-local leakage, and mismatched-certificate controls do
not promote or falsify. Debug, Release, and ASan/UBSan full CTest pass 20/20;
Lean 4.33.0 and V3.1-V3.4 regressions pass. See
[reports/OPFORGE_V3_5_MULTI_STAGE_LEMMA_REUSE.md](reports/OPFORGE_V3_5_MULTI_STAGE_LEMMA_REUSE.md)
and [reports/opforge_v3_5_multi_stage_lemma_reuse.json](reports/opforge_v3_5_multi_stage_lemma_reuse.json).

## V3.6 relevance-directed scheduling baseline

V3.6 is a bounded process baseline with 32 logical scenario labels and 44
assertions. The long scheduled episode records 12 deterministic decisions, 2
readiness transitions, 2 suspensions, 1 resumption, 4 strategy executions,
8 trusted-lemma reuse events, and 9 fairness promotions. Checkpoint tampering,
branch-scope leakage, invalidation, open-lemma auto-trust, and trust/falsification
negative controls pass with zero violations. One low-iteration control ends as
`RESOURCE_BUDGET_ENDED`; it is not reported as relative exhaustion.

The scheduler consumes only structural production state and existing V3.4/V3.5
trust boundaries. It has no runtime LLM, numerical discovery, proof repair,
learned ranking, or V3.7 capability. Debug, Release, and ASan/UBSan full CTest
pass 21/21; Lean 4.33.0 and V3.1-V3.5 regressions pass. See
[reports/OPFORGE_V3_6_RESEARCH_SCHEDULING.md](reports/OPFORGE_V3_6_RESEARCH_SCHEDULING.md)
and [reports/opforge_v3_6_research_scheduling.json](reports/opforge_v3_6_research_scheduling.json).

## V3.7 safe verification feedback baseline

V3.7 is a bounded process baseline with 40 logical scenarios and 89
assertions. Its deterministic missing-premise episode records 1 feedback, 1
repair plan, 1 repair attempt, and 1 successful repair, ending
`RESOURCE_BUDGET_ENDED` with the generated premise still untrusted. The fresh
closure controls record 1 exact repeat suppression separately from 2 causal
repair-cycle attempts with 1 canonical duplicate suppression; 1 initial and 1
later re-verification; 1 shared missing premise with 2 consumers blocked and
2 READY after legitimate promotion; a 2-consumer no-promotion ablation; and 1
typed invalidation with 2 stale consumers and 1 unrelated consumer preserved.
Projection and repair ablations, exact-counterexample certificate rejection,
timeout suspension, visible-dependency resume, unrelated READY fairness,
temporal no-same-step rewrite, checkpoint tamper rejection, and opaque-ID
controls pass. False trusted promotions, false falsifications, and negative
control violations are all zero; numerics and runtime LLM are zero. See
[reports/OPFORGE_V3_7_VERIFICATION_FEEDBACK_PROOF_REPAIR.md](reports/OPFORGE_V3_7_VERIFICATION_FEEDBACK_PROOF_REPAIR.md)
and [reports/opforge_v3_7_verification_feedback_proof_repair.json](reports/opforge_v3_7_verification_feedback_proof_repair.json).

## V3.8 fresh untouched research baseline

V3.8 is a fresh evaluation baseline, not a capability or solve-rate claim. It
uses 48 unique ResearchProblem instances, four per family across 12 fresh
structural families. The frozen production boundary is the accepted V3.7
closure commit `214fd707e56172f19f33016ccd3eadf0ccc9c3b6`; production
include/src hash before and after is
`66f0b9e7cd7141bafc48c70cc54d7e38a387f840be58626a8759dedde20ef04a`.

The final outcome vector is:

- 0 `TARGET_PROVED`;
- 2 `TARGET_FALSIFIED`;
- 20 `OPEN_UNRESOLVED`;
- 0 `FRONTIER_EXHAUSTED_RELATIVE`;
- 22 `RESOURCE_BUDGET_ENDED`;
- 4 `UNSUPPORTED_LANGUAGE`; and
- 0 `INVALID_PROBLEM`.

The integrated trace records 352 scheduler decisions, 1,650 strategies
enumerated, 430 executed, 292 backtracks, 72 suspensions, 46 resumptions, 56
conjectures, 4 lemma candidates, 4 trusted structural promotions, 0 lemma
reuse events, 6 verification requests, 6 feedback events, 0 repair attempts,
60 duplicate suppressions, and 0 cycle suppressions. Research-step cost is
280 total (mean 5.83333, median 6, max 8). Fresh trust controls are 9/9 with
zero violations; replay, checkpoint integrity, unsupported honesty, and
negative controls remain separate from solve outcomes.

The frozen manifest digest is
`v3.8-fresh-manifest.88c72c826e0ac5f8`. Details are in
[reports/OPFORGE_V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION.md](reports/OPFORGE_V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION.md),
[reports/opforge_v3_8_fresh_untouched_research_evaluation.json](reports/opforge_v3_8_fresh_untouched_research_evaluation.json),
and [reports/opforge_v3_8_case_ledger.json](reports/opforge_v3_8_case_ledger.json).

## V3.8R integration remediation baseline

The remediation baseline is commit `406fecb4766ffc6386f96af30253f8488f431c33`
with tree `abcd4a53e10075004b0a76b70cc60aa6a9c88a70` and production-scope
manifest `c9b1fe6cdd6af0cc19e4ae085054775eac228377e80391777ea8915486d935ef`.
It records 48 fresh development scenarios and 77 assertions, not blind
cases. Debug/Release/ASan/UBSan CTest each pass 23/23 and Lean 4.33.0 passes.
The historical V3.8 baseline remains 0 proved, 2 falsified, 20 open, 22
budget-ended, and 4 unsupported; its report and ledger are not rewritten.
Post-remediation replay is diagnostic only. V3.8B must establish a new blind
baseline before V3.9 is considered.
