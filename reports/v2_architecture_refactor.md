# OpForge Math Core v2 Architecture Refactor

## Final verdict

`V2_REFACTOR_COMPLETE_BEHAVIOR_PRESERVED`

This change is a structural refactor on `development/math-core-v2`. It does
not add mathematical rules, constructors, Atlas facts, search heuristics,
formal capabilities, or numerical discovery. The frozen release remains at:

- commit: `349fed889b738396767e1e205d3b2a43a74c8263`
- branch: `release/math-core-v1.0`
- tag: `math-core-v1.0.0`

Both the release branch and annotated tag still resolve to the frozen commit.

## Baseline captured before refactoring

The complete baseline is recorded in
[`v2_architecture_refactor_baseline.md`](v2_architecture_refactor_baseline.md).

- Debug CTest: 14/14 passed, 164.49 s.
- Layer26b: 73 fresh cases; 37 `EXACT`, 4 `PARTIAL`, 22 `MISS`;
  10/10 negative controls; 0 false positives.
- Layer26b opaque-ID variants: 12; robustness, dependency ablation, and
  deterministic replay passed.
- Layer26b manifest digest:
  `layer26b-digest.ccb01a2b49cf9036`.
- Layer24 benchmark digest: `layer24-benchmark.aa669813af7dfc67`.
- Layer24 full-Atlas replay digest:
  `layer24-full-atlas-replay.08821fff5b3fd1ee`.
- Layer25 deterministic report digest: `layer25-report.f56d06ff957817e2`.
- Layer25 coverage: 17 total, 7 translatable, 6 verified, 1 refuted,
  1 rejected, 5 unsupported, 3 missing-premise, 1 unavailable.
- Production discovery consumed numerics: 0.
- Runtime LLM calls: 0.

Production Atlas baseline:

- 98 operators, 47 spaces, 119 relations, 67 statements;
- 6 executable equalities and 61 semantic statements;
- 0 verified, 98 partially verified, 0 unverified operators;
- 27 disconnected and 62 numerically unsupported operators;
- Layer23 migration: 6 previously fully structured, 321 newly structured,
  327 fully structured, 220 partial, 0 unsupported;
- Layer23 theory: 47 spaces, 47 space-property facts, 0 space relations,
  274 operator-property facts, 4 trusted rules.

## Files before and after

The following counts are production implementation line counts. The new
`.inc` files are private implementation modules included into the original
translation unit; this keeps linkage, initialization order, and public API
behavior unchanged.

| Area | Before | After facade | Largest private module | Public API |
|---|---:|---:|---:|---:|
| Layer21 `src/generation/layer21.cpp` | 1,539 | 22 | 480 | header 337, unchanged |
| Layer22 `src/constraints/layer22.cpp` | 1,629 | 23 | 520 | header 378, unchanged |
| Layer23 `src/semantic/layer23.cpp` | 1,416 | 329 | 250 | header 471, unchanged |
| Layer24 `src/search/layer24.cpp` | 2,064 | 26 | 614 | header 466, unchanged |
| Layer25 `src/formal/layer25.cpp` | 1,145 | 33 | 387 | header 287, unchanged |
| Layer26 `src/evaluation/layer26.cpp` | 912 | 19 | 497 | header 241, unchanged |
| Layer26b `src/evaluation/layer26b.cpp` | 991 | 40 | 437 | header unchanged |
| Research campaign `src/research/campaign.cpp` | 1,029 | 20 | 402 | header unchanged |
| Rediscovery benchmark `src/benchmarks/rediscovery.cpp` | 869 | 24 | 437 | header unchanged |

The Layer24 report translation unit remains 321 lines. Layer26b remains 991
lines because it is an evaluation harness rather than production reasoning.

### Layer23 decomposition

`src/semantic/layer23.cpp` is now a thin compatibility facade over:

- `model.inc` — rich semantic data model, canonicalization, and serialization;
- `atlas_adapter.inc` — Atlas loading, migration, and adapter/index concerns;
- `constructors.inc` — construction schemas and constructor materialization;
- `engine.inc` — entailment, propagation, trusted rules, and synthesis engine;
- `benchmark_fixtures.inc` — benchmark-only fixture construction;
- `benchmark_report.inc` — benchmark/report serialization and digest output.

The public `include/opforge/semantic/layer23.hpp` remains source-compatible.
No production API was removed or renamed.

### Later layer decomposition

- Layer21: private helpers, model, rule/catalog definitions, synthesis, and
  benchmark fixtures/reporting.
- Layer22: private helpers, constraint model, search helpers/engine, and
  benchmark model, suite, fixtures, and reporting.
- Layer24: private helpers, model/index, search engine, result model, and
  benchmark fixtures/reporting.
- Layer25: backend helpers, formal model, Lean backend process adapter, and
  benchmark fixtures/reporting.
- Layer26: scoring helpers, evaluation model, grand-evaluation orchestration,
  and report serialization.
- Layer26b: private fixture/model helpers, fresh-suite construction, scoring,
  report/manifest serialization, and independent-evaluation orchestration.
- Research campaign: model/checkpoint persistence, private orchestration
  helpers, campaign execution, and report serialization.
- Rediscovery: historical rediscovery, blind masking/scoring, and scaling plus
  default benchmark fixtures.

Benchmark/report-only code was moved out of the main implementation body but
remains in the same layer-specific private translation-unit fragments. It is
not included by semantic core headers and is not a dependency of production
reasoning.

## Dependency direction

The intended logical direction remains:

```mermaid
flowchart TD
  core["semantic core and Atlas"] --> rich["Layer23 rich semantics"]
  rich --> constraints["Layer22 constraints"]
  constraints --> generation["Layer21 generation"]
  generation --> search["Layer24 quotient/search"]
  search --> planning["Layer18 proof planning"]
  planning --> verification["Layer19 verification"]
  verification --> formal["Layer25 formal backend"]
  formal --> evaluation["Layer26 evaluation"]
  evaluation -. "evaluates; never feeds production reasoning" .-> blind["Layer26b evaluation harness"]
```

The refactor did not reorder public layer dependencies. It only separated
data models, algorithms, adapters, and evaluation/report code inside each
existing implementation unit. No circular dependency was introduced, and no
evaluation header became a dependency of semantic/search/proof code.

## API and behavior preservation

- Existing Layer21–26 public headers were preserved.
- `include/opforge/semantic/layer23.hpp` remains the compatibility facade.
- No new constructor, rule, Atlas fact, search heuristic, ranking rule, or
  formal proof capability was added.
- `UNKNOWN` handling, canonicalization, candidate ordering, and serialization
  semantics were not changed.
- CMake production target composition was not changed.
- The new Layer26b `--freeze`/RunOptions manifest selection is evaluator
  plumbing only. Its default remains the v1 manifest; the v2 blind run uses a
  branch-local integrity manifest so a deliberate v2 source refactor is not
  misreported as a blind-run mutation.

## Equivalence evidence

### Test gates

| Gate | Result |
|---|---|
| Debug CTest | 14/14 passed, 179.67 s |
| Release CTest | 14/14 passed, 102.19 s |
| ASan/UBSan CTest | 14/14 passed, 506.33 s |
| Layer26b independent blind CLI | 73 fresh cases, accepted v1 verdict |
| Layer25 Lean backend | Lean 4.33.0, deterministic report digest preserved |
| `git diff --check` | passed |

The final blind CLI result was:

`LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED`, 73 fresh cases, 37 exact, 4
partial, 22 positive misses, 10/10 negative controls, 0 false positives.
Opaque-ID results, ablations, classifications, candidate IDs, proof-plan IDs,
verification statuses, and all 73 case semantic projections matched the
baseline 73/73. Runtime-only `runtime_ms` fields were excluded from that
identity comparison.

The following layer verdicts and deterministic artifacts were unchanged:

| Layer | Verdict | Digest |
|---|---|---|
| 20 | `LIMITED_STRUCTURAL_UTILITY_DEMONSTRATED` | `layer20_benchmark_digest.2700ae2a3b3d24c4` |
| 21 | `LIMITED_GENERATIVE_SYNTHESIS_DEMONSTRATED` | `layer21_benchmark_digest.4c26807e3ed03a83` |
| 22 | `CONSTRAINT_GUIDED_SYNTHESIS_DEMONSTRATED` | `layer22_benchmark_digest.d148a171b146b533` |
| 23 | `RICH_OPERATOR_SEMANTICS_DEMONSTRATED` | `layer23_benchmark_digest.6b6b46b6e7002750` |
| 24 | `SCALABLE_CONSTRAINT_DIRECTED_SEARCH_DEMONSTRATED` | `layer24-benchmark.aa669813af7dfc67` |
| 25 | `REAL_FORMAL_VERIFICATION_DEMONSTRATED` | `layer25-report.f56d06ff957817e2` |
| 26 | `MATHEMATICS_CORE_V1_DEMONSTRATED` | `layer26-grand-evaluation.cccae4eea8b6af35` |

Layer24 reference/optimized canonical candidate sets and the full-Atlas replay
digest remained identical. Layer25 formal statuses, certificate IDs, and
coverage remained identical. Production Atlas metrics remained identical,
including 98 operators, 47 spaces, 119 relations, 67 statements, and 325
fully structured Layer23 facts.

The semantic comparisons also confirmed:

- `numerics_zero=true`;
- `runtime_llm_zero=true`;
- unrestricted linear combinations remain disabled;
- Layer24 open discovery remains unchanged;
- Layer26b historical regression remains passed.

### Digest drift explanation

The v1 `layer26b_production_freeze.json` is intentionally immutable. It hashes
the pre-refactor monolithic source files. On the v2 branch, exactly six of its
23 hashes differ: the six refactored `.cpp` facades for Layers 21–26. The
other 17 hashes match. This is expected source drift, not silently accepted
semantic drift. The release branch/tag and the v1 manifest still match the
frozen commit byte-for-byte.

For the v2 branch, `reports/v2_architecture_refactor_freeze.json` records the
post-refactor implementation baseline and all 23/23 hashes match during the
blind run. The Layer26b report therefore records `production_unchanged=true`
relative to the v2 run baseline. The Layer26b report digest may change between
runs because the existing report includes runtime/build-path metadata; the
canonical manifest, candidate IDs, classifications, and deterministic layer
digests did not change.

## Remaining oversized files and technical debt

- The largest remaining private modules are cohesive units rather than mixed
  layer monoliths: `planner_engine.inc` (807 lines), Layer24's
  `benchmark_fixtures.inc` (614) and `engine.inc` (603), and the Atlas loader
  (611). They each have one dominant responsibility. Splitting them further
  would require introducing private contracts or independent translation units,
  and is not needed for the current behavior-preserving refactor.
- `src/search/layer24_report.cpp` (321 lines) is report-only and can be split
  further if report formats grow.
- `include/opforge/semantic/layer23.hpp` (471 lines) is intentionally retained
  as a compatibility facade. Public subheaders can be introduced later with
  forwarding includes and compile-time API tests.
- The `.inc` files are cohesive but not independent translation units. A later
  maintenance pass can introduce private headers/contracts and explicit CMake
  file sets to improve incremental compilation.
- The v2 integrity manifest must be refreshed deliberately after each future
  source refactor; it must never be used to conceal semantic changes.

No V2 mathematical improvement was implemented. V2.1 deep compositional
synthesis is not part of this commit. Layer26b, research, and rediscovery
facades are evaluation/coordination boundaries; they do not add a constructor,
rule, fact, heuristic, ranking change, or formal capability.
