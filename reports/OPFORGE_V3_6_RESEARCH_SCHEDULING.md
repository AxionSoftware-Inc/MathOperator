# OpForge V3.6 — Relevance-Directed Long-Horizon Bounded Research Scheduling

## Verdict

`V3_6_LIMITED_RELEVANCE_DIRECTED_RESEARCH_SCHEDULING_DEMONSTRATED`

This is a limited, deterministic, bounded research-scheduling demonstration.
It is not autonomous general research, general theorem proving, or a claim of
mathematical novelty.

The accepted base was V3.5 commit `a32eb5aabc62d69c53e748b82ec26120879f7e2f`
(tree `a4c2bc854b897463cac381babb4789c2cb781810`) on
`development/math-core-v3`. V1 and V2 release refs were not modified.

## Production architecture

V3.6 adds four cohesive production modules:

| Module | Responsibility |
|---|---|
| `agenda.hpp/.cpp` | `ResearchAgenda`, `AgendaItem`, item kinds, readiness, structural relevance, canonical identity, and relevance metrics |
| `scheduler.hpp/.cpp` | `ResearchSchedulingPolicy`, structured decision keys, deterministic selection, agenda rebuilds, and readiness transitions |
| `scheduling_episode.hpp/.cpp` | bounded controller integration, scheduled step trace, resource accounting, suspend/resume, verification/reuse task execution, and replay |
| `scheduling_codec.hpp/.cpp` | length-delimited checkpoint projection with integrity digest and tamper rejection |

Dependency direction remains:

```text
ResearchProblem / ResearchState / LemmaRepository / ResearchFrontier
                         |
                         v
                    ResearchAgenda
                         |
                         v
                  ResearchScheduler
                         |
                         v
                 scheduled controller
                         |
                         v
       existing planner -> selector -> executor / lifecycle
```

The scheduler does not own mathematical constructors, strategy semantics,
lemma trust, or evaluation. Existing `StrategyPlanner`, `StrategySelector`,
`StrategyExecutor`, `ResearchLifecycle`, `LemmaRepository`, and Layer-19/25
verification routes remain the production boundaries.

## Agenda and readiness contract

The first-class agenda supports `ACTIVE_GOAL`, `SUBGOAL`,
`LEMMA_CANDIDATE`, `LEMMA_VERIFICATION`, `LEMMA_REUSE`, `FRONTIER_BRANCH`,
`COUNTEREXAMPLE_CANDIDATE`, `OPEN_PREMISE`, `PROOF_OBLIGATION`, and
`SUSPENDED_TASK`. Each item carries related goal/lemma/state IDs, Context,
ValidityRegime, assumptions, dependencies, readiness, structural relevance,
resource estimate, blocked-by IDs, consumers, provenance, age, deferral count,
and a canonical identity. No target answer, gold value, scorer, benchmark
family, or case ID is present in agenda state.

Readiness is explicit: `READY`, `BLOCKED_DEPENDENCY`,
`BLOCKED_VERIFICATION`, `BLOCKED_ASSUMPTION`, `OPEN_UNKNOWN`, `UNSUPPORTED`,
`SUSPENDED`, `COMPLETED`, and `INVALIDATED`. Blocked/open items remain in the
agenda; they are not interpreted as false.

The selection key is structured and machine-readable:

1. runnable `READY` before blocked/open;
2. deterministic fairness promotion for sufficiently aged READY work;
3. target-critical structural relevance;
4. newly-unblocked status;
5. downstream impact and blocked-consumer fanout;
6. trusted-premise coverage;
7. lower bounded structural cost;
8. age and canonical agenda-item ID.

There is no opaque floating-point score and no learned/probabilistic ranker.
Every `ScheduleDecision` records the key, rationale, and causal changes.

## Causal behavior demonstrated

- L2 is initially `BLOCKED_DEPENDENCY` on open L1.
- Explicit trusted L1 promotion rebuilds the production agenda and moves L2 to
  `READY`; the transition records that the dependency became trusted.
- A suspended L2 task resumes after that same visible dependency change.
- A trusted lemma with two active consumers exposes two reuse tasks. Removing
  or invalidating the shared lemma leaves consumers blocked/invalidated.
- A branch-local trusted lemma is not visible across an incompatible branch
  scope; branch-independent visibility continues to use V3.5's
  `available_trusted` compatibility boundary.
- Invalidation marks stale consumers instead of allowing stale reuse.
- A verification task may be scheduled without changing the decision that
  scheduled it. Its evidence is applied only in a later agenda rebuild.
- FailureMemory and existing canonical strategy checks remain in the planner;
  exact state/strategy/assumption/scope repeats remain suppressed.

The scheduled episode uses a real `ResearchFrontier`. Consuming a pending
branch is local: if that branch has no continuation, other READY agenda work
is still eligible. Frontier entries, strategy steps, lemma tasks, verification
requests, and scheduler iterations have separate resource counters.

## Fresh V3.6 suite

The fresh executable is `opforge_v3_6_research_scheduling_tests`. It covers the
32 required scenario labels, including priority, blocked work, dynamic
unblocking, suspension/resumption, multi-consumer leverage, trust and branch
scope, verification timing, failure-memory suppression, duplicate/cycle
controls, invalidation, fairness, local exhaustion, resource termination,
checkpoint round-trip, tamper rejection, opaque IDs, no scorer/gold/LLM/numeric
guidance, the V3.4 falsification firewall, and the V3.5 no-auto-trust rule.

Observed final run metrics:

| Metric | Result |
|---|---:|
| logical scenario labels | 32 |
| assertions | 44 |
| distinct problems / scheduled episode runs | 1 / 1 |
| scheduled decisions in long episode | 12 |
| agenda items created / unique agenda items | 188 / 24 |
| readiness transitions in dynamic fixture | 2 |
| blocked / suspended readiness transitions | 0 / 0 |
| suspensions / resumptions | 2 / 1 |
| goals / lemma / verification / frontier tasks | 3 / 8 / 0 / 1 |
| strategy executions | 4 |
| backtracks | 3 |
| trusted lemma reuse events | 8 |
| shared-lemma consumer unblocks | 0 |
| stalls detected | 0 |
| fairness promotions | 9 |
| exact repeats / agenda duplicates / cycles suppressed | 0 / 0 / 0 |
| invalidated items | 0 |
| full visible / relevant agenda / pruned items | 10 / 12 / 0 |
| trusted lemmas consumed | 2 |
| target progress events | 4 |
| scheduler / research / strategy attempts | 12 / 4 / 4 |
| frontier entries / lemma generation / verification requests | 2 / 8 / 0 |
| consumed structural / verification budget | 4 / 0 |
| long-episode termination | `RESOURCE_BUDGET_ENDED` at the explicit 12-iteration bound |
| low-budget resource-ended controls | 1 |
| relative-exhausted/open episodes in long run | 0 |
| false trusted promotions | 0 |
| false falsifications | 0 |
| negative-control violations | 0 |

The executable was replayed with identical input/configuration and its
production controller replay API accepted the identical episode. Checkpoint
serialization preserves the problem, state, frontier projection, agenda,
lemma repository, failure memory, resources, scheduler iteration, and both
policies. A tampered payload is rejected by the checkpoint integrity digest.
Three identical release runs produced episode digest
`v3.6-scheduled-research-episode.6961eea169993511`.

## Relevance/scaling control

Agenda construction starts from active/unresolved goals, open obligations,
frontier entries, lemma dependencies/consumers, and trusted reusable premises.
It reports full visible items, relevant agenda items, pruned items, and trusted
lemmas consumed. This is a bounded relevance slice, not a universal speedup
claim. The long episode's cumulative trace reports 24 unique agenda entries
created across rebuilds; per-build visible/relevant/pruned values remain in
the machine-readable result and are not conflated with decision count.

## Trust and falsification firewall

V3.6 preserves the V3.4/V3.5 epistemic boundaries:

- a structural candidate is not a theorem;
- verifier rejection is not falsification;
- numerical suspicion cannot guide discovery or falsify;
- only matching replay-valid exact certificates can falsify;
- generated/open lemmas never become trusted automatically;
- formal/exact promotion continues through accepted certificate replay;
- branch-local/open knowledge cannot cross scope boundaries.

The fresh suite reports zero false promotions, zero false falsifications, and
zero negative-control violations. The existing V3.4 and V3.5 regression
executables also pass.

## Gates

| Gate | Result |
|---|---|
| Debug full CTest | 21/21 PASS |
| Release full CTest | 21/21 PASS |
| ASan/UBSan full CTest | 21/21 PASS |
| Lean backend | Lean 4.33.0 PASS |
| V3.1 lifecycle regression | PASS |
| V3.2 generation regression | PASS |
| V3.3 strategy regression | PASS |
| V3.4 repaired firewall/backtracking regression | PASS |
| V3.5 lemma-reuse regression | PASS |
| numerical discovery | 0 |
| runtime LLM | 0 |
| proof repair / verifier-feedback rewrite | 0 |

## Explicit limitations

V3.6 remains bounded and deterministic. It does not implement learned ranking,
probabilistic scheduling, async/background work, proof repair, verifier-driven
same-step strategy rewriting, new mathematical foundations, new axioms,
arbitrary linear combinations, literature novelty, or V3.7. The scheduler
demonstrates explainable prioritization and bounded state transitions, not
optimal scheduling or autonomous long-horizon mathematics.
