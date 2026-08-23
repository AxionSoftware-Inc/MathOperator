# OpForge V3.5 — Multi-Stage Lemma Discovery, Verification and Reuse

Status: `V3_5_LIMITED_MULTI_STAGE_LEMMA_REUSE_DEMONSTRATED`

This is a bounded, deterministic research-process demonstration. It is not a
claim of autonomous mathematical research, general theorem proving, or
unbounded lemma discovery.

## Scope and accepted base

V3.5 was implemented on `development/math-core-v3` from the V3.4 repaired
lineage. The documentation-only V3.4 closure base was:

`a08d8a64aa82ef93ab33773051b150cffb8f540b`

The V3.4 production repair remains the scientific parent capability:
`ae142b09936e79fc53f54e6748eea08f7ff60186`.

V3.5 adds a first-class bounded lemma repository and lifecycle. It does not
start V3.6, alter V1/V2 frozen references, add axioms, or add mathematical
rules outside the existing V3.2 generator and V3.1 trust routes.

## Production architecture

The implementation keeps the existing dependency direction:

```text
ResearchProblem / ResearchState
        |
        v
LemmaRecord + LemmaRepository + lifecycle transitions
        |
        +--> existing V3.2 ConjectureGenerator
        +--> existing V3.3 StrategyPlanner / Selector / Executor
        +--> existing V3.4 bounded ResearchController / frontier
        |
        v
Layer-19 exact replay or Layer-25 formal replay
        |
        v
trusted lemma visibility -> later generation/planning/reuse
```

The principal production units are:

- `include/opforge/research/v3/lemma.hpp` — lifecycle states, mathematical
  identity, dependency/consumer records, promotion evidence, and repository
  API;
- `src/research/v3/lemma.cpp` — canonical identity, deduplication, scope-aware
  trusted view, promotion firewall, reuse accounting, and transitive
  invalidation;
- `state.hpp/state.cpp` — repository ownership and deterministic state
  canonicalization; an empty repository is omitted from the legacy projection;
- `transition.hpp/lifecycle.hpp/lifecycle.cpp/lifecycle_models.cpp` — typed
  candidate, promotion, reuse, and invalidation transitions with replay data;
- `generator.cpp/generation_relevance.cpp` — trusted lemma visibility through
  the normal visible-fact/relevance boundary and the existing property
  propagation constructor;
- `strategy_planner.cpp/strategy_executor.cpp` — later-step planner visibility,
  reuse execution, and explicit consumer recording;
- `CMakeLists.txt` and `tests/v3_5_multi_stage_lemma_reuse_tests.cpp` — test
  registration only. Evaluation/reporting is not a production dependency.

No V3.5 code receives a target answer, scorer, benchmark case identifier,
expected strategy, or future successful route.

## Lifecycle and trust contract

The repository distinguishes:

`GENERATED`, `OPEN`, `STRUCTURALLY_SUPPORTED`, `VERIFICATION_PENDING`,
`VERIFIED_EXACT`, `VERIFIED_FORMAL`, `TRUSTED_DERIVED`, `INVALIDATED`,
`FALSIFIED`, and `UNSUPPORTED`.

Recording a candidate always leaves it untrusted. A successful exact/formal
promotion records the verification state and route references, then exposes it
as `TRUSTED_DERIVED`; the historical `VERIFIED_EXACT`/`VERIFIED_FORMAL` values
remain explicit lifecycle states rather than being confused with generation.

Lemma identity is derived from:

`statement.canonical + Context.canonical + ValidityRegime.canonical +
assumption scope + branch scope`.

It excludes research-step number, strategy order, display name, benchmark ID,
scorer, and provenance text. Candidate deduplication therefore survives
changed origins and generation provenance without treating an open candidate as
trusted.

Required dependencies form an AND relation; alternative dependencies form an
OR relation. Promotion checks all trust-critical dependencies. Invalidation
walks repository dependency edges transitively and removes invalidated records
from `available_trusted(...)`. Consumer references are retained so stale later
goals can be audited.

Only these promotion routes are accepted:

1. replay-valid Layer-19 exact verification certificate;
2. replay-valid Layer-25 formal certificate with accepted formal status and
   `replay_status=PASS`;
3. the existing explicit trusted structural derivation route with non-empty
   evidence references.

Numerical support, unresolved/partial structural facts, approximation,
correspondence, analogy, rejected proof, generated status, branch progress,
and repeated rediscovery cannot promote a lemma. The V3.4 exact falsification
firewall remains in force: a structural counterexample artifact cannot falsify
anything; only a matching replay-valid exact certificate can do so.

## Required multi-stage demonstration

The fresh fixture uses visible operators `A`, `B`, and `C` and a nested target
`((A composition B) composition C)`. `D` is a trusted structural premise.
The production path is:

```text
D: trusted linear(A)
  -> generate candidate L1: linear(A composition B)
  -> promote L1 through explicit structural derivation
  -> existing generator sees trusted L1 and linear(C)
  -> generate candidate L2: linear((A composition B) composition C)
  -> promote L2 after its required L1 dependency is trusted
  -> later planner/executor consumes L2
  -> later goal is structurally solved and a second consumer is recorded
```

Neither L1 nor L2 is preloaded into `Theory`. The ablation removes D, which
transitively invalidates L1 and L2; the same later generation no longer emits
the L2 route. This is a causal dependency control, not a score conversion.

## Fresh capability suite

The suite contains 30 logical scenario labels and 82 custom assertions. The
labels cover candidate/open separation; exact and formal promotion; unsupported
formal fragments; numeric, partial, analogy, and rejected-proof negative
controls; structural versus exact counterexample behavior; L1 reuse; L1-to-L2
generation; L2 target progress; open/invalidated visibility; branch-local and
branch-independent scope; assumption scope; mathematical deduplication;
transitive invalidation; unrelated-lemma survival; multi-consumer recording;
deterministic replay; tampered transitions; wrong Context/Regime/target
certificates; relevance scaling; and budget/exhaustion separation.

The committed executable output is:

```text
V3_5_LOGICAL_SCENARIO_LABELS=30 CUSTOM_ASSERTIONS=82 LEMMA_CANDIDATES_GENERATED=21 UNIQUE_LEMMA_CANDIDATES=21 DUPLICATES_EQUIVALENTS_REJECTED=1 VERIFICATION_REQUESTS=7 EXACT_VERIFIED_LEMMAS=1 FORMAL_VERIFIED_LEMMAS=1 UNSUPPORTED_OPEN_LEMMAS=1 TRUSTED_PROMOTIONS=5 REJECTED_PROMOTIONS=9 REUSE_EVENTS=2 UNIQUE_REUSED_LEMMAS=1 MULTI_CONSUMER_LEMMAS=1 DEPENDENCY_EDGES=4 INVALIDATIONS=3 STALE_CONSUMERS=2 ABLATION_FAILURES=1 TARGET_PROGRESS_FROM_REUSE=1 FALSE_TRUSTED_PROMOTIONS=0 FALSE_FALSIFICATIONS=0 NEGATIVE_CONTROL_VIOLATIONS=0 BUDGET_ENDED=1 RELATIVE_EXHAUSTED=1 SCALING_FULL_THEORY_ITEMS=21 SCALING_RELEVANCE_SLICE_ITEMS=5 SCALING_BRANCHES_AVOIDED=352 FAILURES=0
```

The deterministic metrics digest is
`v3.5-lemma-metrics.d3f71c7cfd671fb7`.

The V3.5 executable was run three times with identical source, input, policy,
and Lean configuration. All candidate identities, classification assertions,
and counts were identical.

## Scaling and relevance control

The scaling control adds 16 irrelevant operators to the fresh target theory.
The full theory contains 21 measured operator/fact items; the target-connected
relevance slice contains 5 items, including 3 operators. The generator reports
352 avoided out-of-slice composition branches. The control demonstrates
bounded relevance filtering; it is not an unrestricted scalability claim.

## Verification and falsification controls

- exact Layer-19 certificate replay: PASS for the exact lemma;
- formal Layer-25 route: PASS for one supported composition case under Lean
  4.33.0;
- unsupported formal fragment: remains OPEN/untrusted;
- wrong Context, wrong Regime, and wrong target certificates: rejected;
- numerical support, partial/open structural evidence, analogy, and invalidated
  proof evidence: rejected;
- structural counterexample candidate: cannot falsify;
- matching exact counterexample certificate: falsifies the separate false
  control target through the existing lifecycle path;
- verifier output affects later trusted visibility only; it is not used to
  retroactively alter a strategy selection in the same step.

## Gates and historical regressions

All gates were run from the final source bytes:

| Gate | Result |
|---|---|
| Debug CTest | 20/20 PASS |
| Release CTest | 20/20 PASS |
| ASan/UBSan CTest | 20/20 PASS |
| Lean backend | Lean 4.33.0 PASS |
| V3.1 lifecycle regression | PASS |
| V3.2 generation regression | PASS; historical digest output unchanged |
| V3.3 strategy regression | PASS; `v3.3-strategy-metrics.3b47fc674395e97f` |
| V3.4 repaired backtracking regression | PASS; `FAILURES=0`, firewall preserved |
| V3.5 deterministic replay | PASS; three identical runs |
| `git diff --check` | PASS |

The V3.1–V3.4 checks were explicit regressions, not historical V2 final blind
benchmarks. No V3.5 test invokes numeric discovery or a runtime LLM. Those
counts remain zero. No V3.6 work was started.

## Scientific limitations

This result demonstrates one small, fresh, bounded multi-stage reuse path. It
does not demonstrate never-named synthesis at general scale, long-horizon
autonomous research, learned strategy ranking, proof repair, verifier-feedback
control, broad formal coverage, physics readiness, literature novelty, or
general mathematical completion. Unsupported and unresolved results remain
open; the suite contains negative controls rather than converting them to
passes.

Final verdict: `V3_5_LIMITED_MULTI_STAGE_LEMMA_REUSE_DEMONSTRATED`.
