# OpForge V3.4 — Bounded Research Frontier, Failure Memory and Backtracking

## Verdict

`V3_4_LIMITED_BOUNDED_RESEARCH_BACKTRACKING_DEMONSTRATED`

This is a limited, deterministic, bounded research-process capability. It is
not autonomous long-horizon research, a global mathematical-completeness
claim, proof repair, verifier-guided search, numerical discovery, physics, or
runtime-LLM research.

The implementation is on `development/math-core-v3`, directly from V3.3:

- V3.3 commit: `6d6e03e4716b78fd911a5e8a6841cede08a47e26`;
- V3.3 tree: `f9aef4c97c6ebca333ff1afe8c99044466ffe37c`;
- V3.2 production ancestor: `a5c0ebd84277b300fd9ced385bf930fe6fd5857f`;
- V1/V2 release refs remain unchanged; and
- no V3 release tag was created.

## Production architecture

```text
ResearchProblem / ResearchState / visible Theory and Context
                         |
                         v
        ResearchControlPolicy + deterministic bounds
                         |
                         v
        ResearchFrontier + ResearchCheckpoint snapshots
                         |
                         v
 StrategyPlanner -> StrategySelector -> StrategyExecutor
        |                 |                    |
        |                 |                    +--> ResearchLifecycle
        |                 +--> retained ties         FailureMemory
        +--> visible preconditions                    V3.2 generator bridge
                         |
                         v
       branch-local states -> progress/failure classification
                         |
                         v
       bounded continuation, duplicate/cycle suppression, backtracking
```

The controller orchestrates existing planner, selector, executor, lifecycle,
FailureMemory, and V3.2 generator APIs. It does not duplicate mathematical
construction rules. Evaluation code is not a production dependency.

| Module | Responsibility | Lines |
|---|---|---:|
| `include/opforge/research/v3/research_control_models.hpp` | policy, progress, checkpoint, frontier, trace, episode result models | 210 |
| `src/research/v3/research_control_models.cpp` | canonical forms and deterministic IDs/digests | 232 |
| `include/opforge/research/v3/research_frontier.hpp` | deterministic frontier API | 41 |
| `src/research/v3/research_frontier.cpp` | depth-first structural ordering and duplicate ledger | 94 |
| `include/opforge/research/v3/research_controller.hpp` | controller facade | 19 |
| `src/research/v3/research_controller.cpp` | bounded episode orchestration and control classification | 634 |
| `include/opforge/research/v3/research_control_codec.hpp` | evaluation-contract snapshot facade | 45 |
| `src/research/v3/research_control_codec.cpp` | length-delimited contract snapshot codec | 107 |
| `tests/v3_4_research_backtracking_tests.cpp` | fresh capability/control suite | 556 |

The controller is the largest new unit because it owns episode orchestration,
not mathematical semantics. The data model, frontier, codec, and test remain
separate. No benchmark/report helper is linked into production reasoning.

## Control policy and ordering

`ResearchControlPolicy` makes all finite limits explicit:

```text
steps=8, frontier_states=32, backtracks=8, strategy_attempts=32,
conjectures=64, active_goals=32, proof_obligations=64,
structural_budget=256, alternatives_per_state=2, state_depth=8
```

The suite also exercises three retained alternatives. The policy separately
records step, frontier, strategy, structural, conjecture, goal, obligation,
depth, and backtrack limits. `BUDGET_ENDED` is never relabeled as relative
exhaustion.

Frontier priority is deterministic and contains no floating-point score:

1. greater branch depth (continue the deeper branch first);
2. canonical priority key;
3. canonical state ID; and
4. canonical frontier-entry ID.

Entries carry state ID, parent state ID, depth, generating attempt, active
goals, unresolved obligations, branch-local failure IDs, accumulated resource
cost, alternatives, ancestors, provenance, and priority key. Checkpoints keep
the state, parent checkpoint, depth, transition-log position, remaining
alternatives, resource snapshot, and provenance digest. Backtracking resumes a
copy of a checkpoint; it never destructively undoes the attempted path.

## State, failure, and progress contracts

Each strategy branch receives a copied `ResearchState`. Sibling alternatives
are created from the parent entry, so failed-branch conjectures, obligations,
termination, and failure-local assumptions are not injected into siblings.
FailureMemory keeps the existing exact identity contract: state/context,
strategy, assumptions, and scope. Exact repeated failures are blocked; a
changed mathematical state remains eligible.

The controller classifies execution into explicit control categories:

```text
SUCCESS_PROGRESS             SUCCESS_TARGET_PROVED
SUCCESS_TARGET_FALSIFIED     RECOVERABLE_DEAD_END
RECOVERABLE_MISSING_PREMISE  RECOVERABLE_NO_PROGRESS
RECOVERABLE_RELATIVE_EXHAUSTION
TERMINAL_UNSUPPORTED         TERMINAL_INVALID_PROBLEM
TERMINAL_RESOURCE_END        OPEN_CONTINUE
DUPLICATE_STATE              CYCLE_DETECTED
```

Progress is not one opaque score. The trace records unresolved goals before
and after, open obligations before and after, dependency reduction, newly
reachable components, new conjectures, structural intermediates, trusted
reformulations, exact counterexamples, canonical-state change, and a final
`made_progress` flag. A branch-level `SEARCH_EXHAUSTED_RELATIVE` outcome only
causes bounded backtracking; it does not prove global exhaustion.

An exact counterexample is promoted to `TARGET_FALSIFIED` only when the
executor produced a non-empty explicit exact witness artifact and the
controller records the typed lifecycle feedback. No verifier is called and no
generated conjecture is promoted. An absent witness remains open/relative.

## Fresh V3.4 capability suite

The fresh fixture uses opaque structural IDs (`sym_017`, `sym_044`, etc.) and
new spaces/targets; it is not a byte-for-byte copy of the V3.3 fixture. The
executable contains 40 fresh case records and 49 assertions. The required
case coverage is:

| Case | Observed result |
|---:|---|
| first selected route makes progress | `SUCCESS_PROGRESS`, no backtrack |
| first tied route cycles; sibling route is tried | `CYCLE_DETECTED`, then progress |
| two successive recoverable routes precede a later success | duplicate/relative failure, then `SUCCESS_PROGRESS` |
| exact repeated strategy | FailureMemory blocks it; repeat counter increments |
| same family after state change | candidate is admitted again |
| canonical cycle | cycle ledger increments; branch is not repeated |
| canonical duplicate | duplicate ledger increments; state is not re-expanded |
| failed-branch conjecture isolation | sibling root retains no conjecture |
| subgoal branch backtracking | checkpoint/backtrack records remain visible |
| parent/child dependency | parent remains `OPEN` with unresolved child work |
| three tied alternatives | all three retained under an explicit bound |
| missing premise | `OPEN_UNRESOLVED` |
| unsupported constructor | `UNSUPPORTED_LANGUAGE` |
| branch relative exhaustion | recorded without global truth claim |
| all bounded alternatives exhausted | `FRONTIER_EXHAUSTED_RELATIVE` |
| one research step | `RESOURCE_BUDGET_ENDED` |
| exact counterexample | `TARGET_FALSIFIED` only with witness |
| absent counterexample | open; not falsified |
| opaque display IDs | strategy IDs and behavior preserved |
| deterministic replay | same canonical result and episode digest |
| tampered trace | replay rejected |
| generated conjecture trust control | zero false trusted promotions |
| depth-first frontier ordering | deeper entry is popped first |
| exact frontier duplicate | second push rejected |
| explicit cycle evidence | duplicate/cycle counters recorded |
| evaluation-contract snapshot | production codec round-trip passes |
| ResearchProblem wire round-trip | semantic equivalence passes |
| zero backtrack budget | recovery stops at resource boundary |
| one retained alternative | exploration is causally reduced |
| necessary-family ablation | multi-step route is blocked |
| numeric/LLM firewall | all disabled in the fixture policy |
| negative controls | zero violations |
| explicit positive bounds | policy validation passes |
| V3.3 planner use | production planner enumerates candidates |
| V3.3 selector use | production selector retains ties |
| V3.3 executor use | production executor performs steps |
| lifecycle use | branch mutations are typed transitions |
| FailureMemory use | scoped exact-repeat suppression passes |
| V3.2 bridge behavior | conjectures remain generated/open |
| resource/termination ledger | bounded resource counters and termination counters remain explicit |

## Aggregate metrics

These are aggregate metrics over 14 executed episode runs used by the fresh
suite, not a claim that each of the 40 case records is one independent episode:

```text
fresh case records              40
suite assertions                49
episode runs                    14
states created / unique         26 / 26
strategies enumerated           127
strategies selected / executed  27 / 27
successful progress steps       19
recoverable dead ends           7
terminal failures               0
backtracks                      10
exact repeats avoided           1
duplicates avoided              7
cycles avoided                  5
frontier entries / checkpoints  39 / 39
conjectures / subgoals          10 / 8
proof obligations / abandoned   18 / 16
frontier-exhausted episodes     6
budget-ended episodes           3
open-unresolved episodes        2
target proved / falsified        0 / 1
structural / verification cost  57 / 0
false trusted promotions        0
negative-control violations     0
```

The episode object also carries enumerated candidates, checkpoints, failure
records, frontier entries, resource usage, and the complete provenance trace.
Per-input `episode_digest` and `provenance_trace_digest` are deterministic;
there is intentionally no single misleading aggregate digest for cases with
different initial problems and policies.

## Evaluation-contract and firewall audit

The suite uses production `ResearchProblem`, `ResearchState`,
`ResearchControlPolicy`, `ResearchController`, `ResearchFrontier`,
`StrategyPlanner`, `StrategySelector`, `StrategyExecutor`, `FailureMemory`,
`ResearchLifecycle`, `ConjectureGenerator` bridge behavior, and the production
problem/episode contract codecs. The contract contains theory, context,
question, goals, conjectures, failure memory, frontier/checkpoints, policies,
bounds, forbidden assumptions, operand ordering, and target Judgment through
canonical production projections. No evaluator-side research vocabulary is
passed to discovery.

Production audit:

- target/gold/scorer/benchmark IDs: not present;
- target-specific branches: none;
- numerical discovery: zero;
- runtime LLM: zero;
- unrestricted linear-combination search: disabled;
- verifier invocation during V3.4 controller execution: zero;
- automatic trust promotion: zero; and
- V1/V2 refs: unchanged.

## Gates

| Gate | Result |
|---|---|
| Debug full CTest | `19/19 PASS` |
| Release full CTest | `19/19 PASS` |
| ASan/UBSan full CTest | `19/19 PASS` |
| Lean | `4.33.0 PASS` using `leanprover/lean4:v4.33.0` |
| V3.4 fresh suite | `40 cases / 49 assertions PASS` |
| `git diff --check` | `PASS` |

The three CTest configurations included the historical V3.0–V3.3 tests and
the new V3.4 executable. No historical V2 final blind benchmark was rerun as a
V3.4 capability source.

## Limitations and next boundary

V3.4 is still finite and policy-bounded. It does not learn strategy families,
run in the background, repair proofs, use verifier feedback to revise a
choice, perform unrestricted long-horizon research, or claim general
mathematical discovery. Honest `OPEN_UNRESOLVED`, relative exhaustion,
unsupported, and budget outcomes remain part of the result. V3.5 must add a
separate contract and evaluation; it was not started here.
