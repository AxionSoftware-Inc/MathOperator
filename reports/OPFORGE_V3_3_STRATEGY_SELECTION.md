# OpForge V3.3 — Deterministic Research Strategy Selection and Bounded Execution

## Verdict

`V3_3_LIMITED_RESEARCH_STRATEGY_SELECTION_DEMONSTRATED`

This verdict is limited to the declared V3.3 research-state contract, the
visible typed theory/context/fact model, the listed strategy families, and the
bounded single-step execution policy. It is not a claim of autonomous research,
general strategy discovery, theorem proving, proof repair, long-horizon
backtracking, mathematical completeness, physics, numerics-guided discovery,
or runtime LLM use. V3.4 was not started.

The implementation was evaluated on `development/math-core-v3`, with the V3.2
base commit `a5c0ebd84277b300fd9ced385bf930fe6fd5857f` and base tree
`588718dbdf95be7e92a965eb911c992c1612fb57`. V1 and V2 release refs were not
modified.

## Production architecture

```text
ResearchProblem / ResearchState / visible Theory and Context
                         |
                         v
              StrategyPlanner::enumerate
                         |
                         v
     StrategyCandidateSet (VALID / OPEN / UNSUPPORTED / INVALID)
                         |
                         v
                StrategySelector::select
                         |
                         v
              selected candidate(s) + decision record
                         |
                         v
             StrategyExecutor::execute_step
                 |                    |
                 v                    v
       ResearchLifecycle        V3.2 ConjectureGenerator
       typed state transitions  (explicit, never auto-trusted)
```

The dependency direction is one-way: state and semantic models feed planning;
planning feeds selection; selection feeds bounded execution; execution uses
the lifecycle and, for the already-supported direct/auxiliary/invariant
families, the existing V3.2 generator. Evaluation/report code is not a
dependency of any of these production modules.

| Module | Responsibility | Lines |
|---|---|---:|
| `include/opforge/research/v3/strategy_models.hpp` | policies, candidates, decision records, execution result, metrics | 189 |
| `src/research/v3/strategy_models.cpp` | canonical forms and deterministic IDs | 188 |
| `include/.../strategy_planner.hpp` | planner facade | 14 |
| `src/research/v3/strategy_planner.cpp` | visible-fact collection, typed preconditions, candidate enumeration | 479 |
| `include/.../strategy_selector.hpp` | selector facade | 14 |
| `src/research/v3/strategy_selector.cpp` | explicit lexicographic ordering and tie retention | 133 |
| `include/.../strategy_executor.hpp` | executor facade | 14 |
| `src/research/v3/strategy_executor.cpp` | one bounded step, lifecycle materialization and failure handling | 298 |
| `tests/v3_3_strategy_selection_tests.cpp` | fresh capability/control contract suite | 387 |

The largest new production unit is the planner at 479 lines. It contains the
family-specific structural predicates but does not contain selection,
lifecycle mutation, benchmark scoring, or report generation. The executor is
298 lines and is similarly bounded to one step. These are separate units rather
than another monolithic controller.

## Strategy families and conservative support

| Family | Planner condition | Execution result |
|---|---|---|
| `DirectSynthesis` | typed visible target and declared constructor scope | bounded V3.2 composition generation; generated claims remain open |
| `DecomposeTarget` | visible nested composition | typed subgoals through lifecycle |
| `BackwardReduction` | explicit trusted implication/rewrite rule in matching context/regime | premise subgoal |
| `AuxiliaryLemma` | visible composition and V3.2 generator constructor | bounded auxiliary lemma request; no auto-trust |
| `ContradictionAttempt` | no trusted contradiction inference in V3.3 | explicit `UNSUPPORTED` / failed execution |
| `Specialization` | explicit side conditions satisfied by the current context | bounded specialization artifact/subgoal |
| `Generalization` | explicit trusted `generalizes` relation | bounded generalization request |
| `InvariantSearch` | trusted visible property vocabulary only | bounded V3.2 property/inverse generation |
| `EquivalentReformulation` | matching trusted exact equality in context/regime | reformulation artifact plus lifecycle subgoal |
| `ConstructCounterexample` | exact structural witness fragment | artifact if explicit witness exists; otherwise relative exhaustion |
| `IntroduceIntermediateObject` | typed composition, adjoint, or inverse form | bounded intermediate-object subgoal |

Unsupported, open, and invalid prerequisites are retained as structured
outcomes. They are not silently converted to a valid candidate.

## Precondition and selection contract

The planner emits one of `VALID`, `OPEN`, `UNSUPPORTED`, or `INVALID`. The
selector admits only `VALID` candidates in the normal policy. An explicit
selection policy may opt in to an `OPEN` or `UNSUPPORTED` candidate for
diagnostic execution; that candidate still fails conservatively in the
executor and cannot become trusted. Its ordering is
an explicit lexicographic tuple, with no floating-point score or hidden
weighting:

1. valid precondition first;
2. active-goal relevance;
3. fewer unsupported prerequisites;
4. greater dependency reduction;
5. greater proof-obligation impact;
6. trusted semantic applicability;
7. lower bounded structural cost;
8. canonical strategy ID as the deterministic final tie-break.

The selector records the complete decision key and human-readable signals for
every candidate, including unavailable candidates. If all non-ID key fields
are equal, it reports `TOP_EQUIVALENT_STRATEGIES` and retains the bounded
alternative set. A deterministic ID chooses one only when the policy requests
a single result.

## Bounded execution and lifecycle integration

`StrategyExecutor::execute_step` performs one candidate step. It can create
typed subgoals, open proof obligations, generated conjectures, construction
artifacts, failure records, and a `StrategyAttempt`; every state mutation goes
through `ResearchLifecycle` transitions. The executor never calls a formal
verifier in this layer (`verification_was_invoked=false`) and never promotes a
generated conjecture or artifact into trusted knowledge.

`RecordStrategyAttempt` is the single lifecycle owner of the strategy-attempt
resource counter. A `RecordFailure` no longer increments that counter as a
second implicit attempt. This keeps budget accounting exact and makes
`max_strategy_attempts` enforceable at the typed transition boundary.

FailureMemory matching is scoped by strategy ID, assumptions, and scope ID.
The replay context identity includes the mathematical state projection but
excludes failure memory, attempt history, transition audit records, resource
counters, and termination bookkeeping. Therefore an exact failed replay is
blocked, while the same family remains eligible after a genuine mathematical
state change.

## Fresh 20-check capability and control suite

The test uses the production `ResearchProblem`, `ResearchState`,
`StrategyPolicy`, `StrategyPlanner`, `StrategySelector`, `StrategyExecutor`,
`ConjectureGenerator`, `ResearchLifecycle`, and `ResearchProblemCodec` APIs.
The fixture uses opaque structural IDs such as `op_017` and does not use
English mathematical operator names for selection.

| # | Fresh check | Expected/observed result |
|---:|---|---|
| 1 | simple target | `DirectSynthesis` selected |
| 2 | nested composition | `DecomposeTarget` outranks direct synthesis |
| 3 | decomposition-disabled deep target | `AuxiliaryLemma` selected; V3.2 generator invoked |
| 4 | explicit trusted backward implication | one backward premise subgoal |
| 5 | missing backward rule | `UNSUPPORTED`, no candidate |
| 6 | trusted exact equality | equivalent reformulation candidate |
| 7 | analogy-only equality | rejected; analogy is not equality evidence |
| 8 | trusted linear invariant facts | invariant candidate |
| 9 | typed adjoint/intermediate form | intermediate-object candidate |
| 10 | explicit counterexample witness | construction artifact, no theorem falsification |
| 11 | absent counterexample witness | `SEARCH_EXHAUSTED_RELATIVE`, no falsified goal |
| 12 | invariant with missing premise | `OPEN` |
| 13 | unsupported addition grammar | `UNSUPPORTED` |
| 14 | decomposition/intermediate tie | `TOP_EQUIVALENT_STRATEGIES`, two alternatives retained |
| 15 | exact failed strategy replay | FailureMemory blocks the candidate |
| 16 | same family after added subgoal | candidate is allowed again |
| 17 | restrictive execution budget | `BUDGET_ENDED`, distinct from relative exhaustion |
| 18 | operator display-name mutation | candidate ID is unchanged |
| 19 | production problem codec round-trip | semantic equivalence passes |
| 20 | deterministic replay and trust firewall | repeated candidate/selection/execution canonical forms match; no auto-trust |

The negative controls remain honest: missing premises are not filled in,
unsupported families are not promoted, counterexample search does not infer a
theorem, and generated conjectures do not enter `accepted_derived_lemmas`.

## Observed deterministic metrics

The dedicated executable emits the following representative fixture metrics.
The `enumerated`, `admissible`, and related candidate fields are the explicit
deep-target metric row used by the test, not a claim that every one of the 20
assertions is one aggregate open-search row.

```text
V3.3_STRATEGY_METRICS cases=20 enumerated=2 admissible=2 invalid=0 open=0
unsupported=0 selected=1 ties=2 executed=5 subgoals=1 conjectures=1
obligations=2 failures=2 repeats_avoided=1 budget_ended=1
relative_exhaustion=1 false_trusted=0 negative_violations=0
digest=v3.3-strategy-metrics.3b47fc674395e97f
```

Three identical executions produced the same candidate IDs, classifications,
termination statuses, counts, and digest. The exact candidate IDs are produced
from canonical structural content with the `v3.3-strategy-candidate` namespace;
the test also verifies that changing an operator display name leaves the ID
unchanged.

## Leakage and epistemic firewall audit

- New production strategy files contain no scorer, gold, expected-answer,
  benchmark-case, benchmark-family, or target-specific branch.
- Planner input is only `ResearchState`, visible `ResearchProblem`, and the
  explicit strategy policy. The selector receives candidates and state, not a
  hidden target or expected strategy.
- Operator names are not used for the decision key; structural IDs, typed
  expressions, visible facts, context, regime, and canonical forms are used.
- Numeric-support and falsified facts, analogy, approximation, and
  correspondence facts are excluded from trusted structural premises.
- No runtime LLM or numerical discovery path is called.
- The V3.2 generator is called only through its public bounded API, and its
  generated results remain generated/open with proof obligations.
- No verifier is invoked by V3.3 execution, and no result is auto-trusted.
- The test fixture contains expected assertions, as every unit test does, but
  those assertions are outside the production discovery path and are not
  passed to planner, selector, or executor.

## Gates

| Gate | Result |
|---|---|
| Debug build | PASS |
| Debug full CTest | 18/18 PASS |
| Release build | PASS (existing aggregate-initializer warnings only) |
| Release full CTest | 18/18 PASS |
| ASan/UBSan build | PASS |
| ASan/UBSan full CTest | 18/18 PASS |
| Lean formal regression | PASS; Lean 4.33.0 |
| Three-run deterministic V3.3 suite | PASS; identical digest and outputs |
| `git diff --check` | PASS |
| V1/V2 release refs | unchanged |
| V3.4 | not started |

## Limitations and next boundary

V3.3 executes one bounded selected strategy at a time. It does not implement
backtracking, strategy-family learning, long-horizon scheduling, proof repair,
formal feedback loops, or a fresh independent V3 evaluation. `OPEN`,
`UNSUPPORTED`, `BUDGET_ENDED`, and `SEARCH_EXHAUSTED_RELATIVE` are deliberate
outcomes, not failures to be hidden by heuristics. A future V3.4 contract must
preserve these distinctions and add a separate capability/evaluation gate.
