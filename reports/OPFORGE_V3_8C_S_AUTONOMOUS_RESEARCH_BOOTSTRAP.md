# OpForge V3.8C-S — Autonomous Research Bootstrap

## Verdict and scope

`V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP_DEMONSTRATED`

This is DEVELOPMENT remediation evidence over V3.8C-R commit
`93db2c409f1aa6e663304256e48c8214ad627a7d`, tree
`495e7b945681bef333f20fefd913482154c2bd98`. It is not a fresh blind
generalization result, does not create a blind manifest, and does not start
V3.8D or V3.9.

Historical V3.8D records remain unchanged:

- Attempt #1: `V3_8D_ATTEMPT_INVALID_HARNESS_DEFECT`;
- Attempt #2: `NOT_RUN — PRE_MANIFEST_PRODUCTION_CONTRACT_BLOCKER`;
- Attempt #3: `V3_8D_ATTEMPT3_NOT_STARTED — PRE_MANIFEST_PRODUCTION_INTEGRATION_BLOCKER`.

## Production boundary

The public evaluator-independent entrypoint is:

```cpp
ResearchController::run_autonomous_research(
    const ResearchProblem&,
    const AutonomousResearchPolicy& = {})
```

The caller supplies one typed `ResearchProblem` and ordinary bounded policies.
Production performs initialization, goal classification, agenda/frontier
materialization, existing strategy planning/execution, lifecycle transitions,
verification, lemma promotion/reuse, bounded backtracking, recorded-feedback
repair handoff, checkpointing, and trace construction. Primary scenarios do
not call lifecycle mutation or verification-dispatch setup APIs.

The dependency direction is:

```text
typed ResearchProblem dependency declarations
  -> ResearchLifecycle initialization
  -> GoalAgendaBootstrapper
  -> existing ResearchFrontier / ResearchScheduler / StrategyPlanner
  -> existing StrategyExecutor / ConjectureGenerator / lemma lifecycle
  -> existing proof-obligation dispatch
  -> existing V3.8C-R verification-to-repair handoff
```

The new units are intentionally cohesive: dependency declarations,
goal/bootstrap classification, and autonomous orchestration are separate
modules. Evaluation/report code is not a production dependency.

## Bootstrap contract

Every initialized active or unresolved goal receives one typed decision:

| class | production meaning |
|---|---|
| `IMMEDIATELY_VERIFICATION_READY` | bounded exact verification route exists; lifecycle opens an obligation |
| `STRUCTURAL_RESEARCH_REQUIRED` | existing planner provides bounded structural alternatives |
| `DECOMPOSITION_REQUIRED` | typed nested composition and existing decomposition strategy are available |
| `LEMMA_DEPENDENCY_WORK_REQUIRED` | declared shared lemma must be verified and explicitly reused |
| `BLOCKED_BY_EXPLICIT_DEPENDENCY` | a declared typed prerequisite must be discharged first |
| `UNSUPPORTED` | declared language/policy provides no supported route |
| `INVALID` | problem/dependency/context/regime validation failed |

Dependency edges are explicit `GoalDependencyDeclaration` values. They retain
consumer and prerequisite `Judgment`s, `Context`, `ValidityRegime`, branch
scope, stable identities, and kind. Co-visible facts are never inferred to be
dependencies.

The autonomous behavior is opt-in at the controller boundary so historical
V3.1–V3.8C-R canonical identities and scheduling behavior remain unchanged.

## Development results

The fresh production-API executable reports:

```text
V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP_DEMONSTRATED
SCENARIOS=117 ASSERTIONS=117
DIRECT=TARGET_PROVED
STRUCTURAL=TARGET_PROVED
LEMMA=TARGET_PROVED
INTEGRATED=TARGET_PROVED
REPAIR=TARGET_PROVED
DEPENDENCY=TARGET_PROVED
NO_STRATEGY_STALL=NO_SUPPORTED_STRATEGY
NO_NEW_WORK_STALL=NO_NEW_CANONICAL_WORK
IMPOSSIBLE_STALL=RESOURCE_LIMIT
SHARED_ROOT=RESOURCE_BUDGET_ENDED
SHARED_REUSE=6 BACKTRACKS=2
FALSE_TRUST=0 FALSE_FALSIFICATION=0 NEGATIVE_VIOLATIONS=0
DIGEST=v3.8c-s-autonomous-research.d422cda7cc48c3cb
```

Observed causal routes:

| scenario | observed production route/result |
|---|---|
| direct root | initialization -> verification-ready -> one lifecycle obligation -> scheduler -> accepted evidence -> `TARGET_PROVED`; zero strategy executions |
| structural root | structural bootstrap -> deterministic frontier -> planner candidates -> scheduler decision -> `DirectSynthesis` -> conjecture/obligation -> later verification -> `TARGET_PROVED` |
| auxiliary lemma | root -> `AuxiliaryLemma` -> untrusted conjecture and `LemmaRecord` -> verification -> promotion -> explicit reuse -> `TARGET_PROVED` |
| full integrated | structural research -> auxiliary lemma -> promotion/reuse -> target `MissingPremise` -> repair -> premise evidence -> reverification -> `TARGET_PROVED` |
| explicit prerequisite | blocked target plus prerequisite goal created at initialization -> prerequisite verification -> readiness transition -> target verification; two goals proved |
| shared consumers | decomposable root plus two declared consumer goals -> root decomposition -> one untrusted shared lemma -> one promotion -> at least two audited reuse events -> both consumers close; the broader root remains honestly resource-ended |
| backtracking | natural auxiliary-lemma dead end -> failure memory -> two backtracks -> existing direct-synthesis alternate -> `TARGET_PROVED` |
| impossible repair | essential premise unavailable; no proof and bounded honest termination |
| unsupported | typed `UNSUPPORTED_LANGUAGE`; no proof |
| exact negative | exact counterexample retained and target falsified; proof rejection remains nonfalsifying |

Generated candidates remain untrusted. A structural match is not proof, a
visible target is not an axiom, and a shared declaration creates an untrusted
lemma candidate rather than trusted knowledge. Promotion and each consumer
reuse remain distinct temporal lifecycle events.

## Stall, temporal, trace, and replay audit

Typed stall outcomes were observed for `NO_SUPPORTED_STRATEGY`,
`BLOCKED_DEPENDENCY`, `UNSUPPORTED_LANGUAGE`, `RESOURCE_LIMIT`, and
`NO_NEW_CANONICAL_WORK`. `WAITING_FOR_VERIFICATION` and `WAITING_FOR_REPAIR`
remain available typed states when the corresponding agenda work is suspended.
`STALLED` no longer means that an evaluator omitted setup.

The trace begins with the problem and initialized-state identities, then
records root/goal bootstrap decisions, scheduler-visible agenda IDs, selected
strategy IDs, conjecture/intermediate IDs, obligation IDs, lemma IDs, repair
action IDs, final state transition, and termination. Iterations are ordered;
future evidence is not injected into the same decision step. No benchmark,
gold, expected-answer, scorer, or evaluator field exists in the trace.

The final `ScheduledCheckpoint` preserves the problem, state (including typed
dependencies, feedback, repair history/resources and obligations), frontier,
agenda, lemma repository, failure memory, scheduling resources, policies, and
iteration. Checkpoint serialization round-trip passes, a byte-tampered payload
is rejected, and autonomous rerun reproduces the full canonical result and
digest. Three independent executable runs produced identical output SHA-256
`24824b168557791162dafcc01bf3cea6ee5be7c7e64f500b01811826b151d892`.

## Coverage and firewalls

The 117 non-vacuous assertion groups cover all 60 requested contract areas:
root visibility/direct verification; structural planning and natural
obligations; decomposition/subgoals; auxiliary lemma generation, promotion,
reuse, and dependency reduction; two shared consumers; natural backtracking;
root-originated repair and reverification; explicit prerequisites; all required
honest open/stall controls; duplicate, repeat, cycle, context, regime and branch
controls; proof rejection and exact-counterexample distinction; checkpoint,
tamper, replay, trace, and epistemic firewalls.

Primary causal cases construct only `ResearchProblem` plus production policies
and call the public autonomous entrypoint. A small secondary control section
uses component APIs only to verify duplicate/cycle accounting and proof-
rejection isolation; it does not establish any primary positive result.

Production firewall audit:

- V3.8D/attempt branches: `0`;
- benchmark case/family/gold/scorer/expected-class/hidden-route branches: `0`;
- numerical discovery/guidance: `0`;
- runtime LLM: `0`;
- false trusted promotions: `0`;
- false falsifications: `0`;
- negative-control violations: `0`.

## Historical regressions and gates

| gate | result |
|---|---|
| V3.4 backtracking | PASS; 40 labels, 67 assertions, 10 backtracks, 0 false trust/violations |
| V3.5 lemma reuse | PASS; 30 labels, 82 assertions, 0 false trust/falsification/violations |
| V3.6 scheduling | PASS; 32 labels, 44 assertions, historical episode digest preserved |
| V3.7 feedback/repair | PASS; 40 labels, 89 assertions, historical episode/checkpoint digests preserved |
| V3.8R | PASS; 48 scenarios, 77 assertions |
| V3.8C | PASS; 92 scenarios, 100 assertions |
| V3.8C-R | PASS; 71 scenarios, 78 assertions, `TARGET_PROVED` positive and honest open control |
| Debug full CTest | PASS, 29/29 |
| Release full CTest | PASS, 29/29 |
| ASan/UBSan full CTest | PASS, 29/29 |
| Lean backend | PASS, Lean 4.33.0 |
| `git diff --check` | PASS |

The final strongest justified status is
`V3_8C_S_AUTONOMOUS_RESEARCH_BOOTSTRAP_DEMONSTRATED`. Once this development
closure is accepted, a new V3.8D Attempt #4 may begin only with a new seed,
new case IDs, new problem/target canonicals, and a new manifest. V3.9 may not
begin from this result.
