# V4 execution ledger

**Status:** V4-A complete; project temporarily frozen; V4-B onward pending

This ledger is the operational checklist for the next AI. A task may be marked
`DONE` only when its implementation, tests, evidence, documentation, and
compatibility requirements are all recorded in the same change. If a task is
not complete, leave it `PENDING` or `BLOCKED` and explain why.

## Ledger rules

- Never edit frozen V3.9 or V4-A tags.
- Work on one named development branch per phase.
- Mark one task `IN_PROGRESS` at a time unless a design record explicitly
  permits parallel work.
- Record exact commands and results, not only a qualitative claim.
- Add general tests before adding broader production behavior.
- Keep evaluator-only inputs outside production reasoning code.
- Treat `OPEN`, `UNKNOWN`, `UNSUPPORTED`, and bound-limited outcomes as valid
  epistemic states when evidence is insufficient.
- Update this file at every milestone close.

## Completed V4-A and hardening record

| ID | Task | Status | Evidence |
|---|---|---|---|
| A0 | Separate V4 boundary and architecture record | DONE | `V4A_ARCHITECTURE_DESIGN.md` |
| A1 | Unified typed term/type layer | DONE | V4-A unit and type-only gates |
| A2 | Algebraic normalization | DONE | normalization tests and V4-A gates |
| A3 | Premise-directed equality rewriting | DONE | proof tests and external suites |
| A4 | Associativity and substitution reasoning | DONE | proof/substitution tests |
| A5 | Inverse laws | DONE | proof and negative-control tests |
| A6 | Adjoint laws | DONE | proof and negative-control tests |
| A7 | Commutator and generic proof-kernel closure | DONE | `V4A_A7_KERNEL_AUDIT.md`; hardening K01–K14 |
| A8 | Semantic property system | DONE | A8 property/regime/negative tests |
| A9 | Exact finite/infinite model backends | DONE | A9 model and trust-boundary tests |
| A10 | Proof planning, lemma DAG, cache, scheduler | DONE | A10 state/search/scheduler tests |
| A11 | Compatibility, blind, leakage, determinism, resource gates | DONE | V4-A 45/45; compatibility 9/9 |
| H1 | Fresh hardening corpus and digest | DONE | 18 cases; SHA-256 recorded |
| H2 | Diagnose generic wrapper-rewrite boundary | DONE | `V4A_HARDENING_INITIAL_BASELINE.md` |
| H3 | Implement generic typed term congruence | DONE | `v4a/src/proof.cpp`; congruence tests |
| H4 | Fix runner context-ID initialization | DONE | hardening runner |
| H5 | Run fresh hardening corpus twice | DONE | byte-identical output; 18/18 evaluator comparison |
| H6 | Run release, sanitizer, compatibility gates | DONE | 45/45, 45/45, 9/9; parity 27/27 |
| H7 | Record limitations and freeze handoff | DONE | this ledger and handoff docs |

## Pending V4-B: theory-extension language

| ID | Task | Status | Required close condition |
|---|---|---|---|
| B1 | Write theory-extension architecture record | PENDING | proposal language, trust boundary, semantics, tests defined |
| B2 | Define serializable extension schema | PENDING | round-trip and digest tests |
| B3 | Implement new sort/space/operator/invariant proposal records | PENDING | typed construction only; no trusted promotion |
| B4 | Implement well-formedness/type checker | PENDING | malformed, cyclic, wrong-domain negative tests |
| B5 | Define assumptions vs definitions vs conjectures | PENDING | lifecycle and verifier semantics documented |
| B6 | Compile safe proposals to V4-A terms/obligations | PENDING | generic consequence compilation tests |
| B7 | Add residual-driven generic proposal templates | PENDING | no case IDs; unseen residual fixtures |
| B8 | Add proposal lifecycle and retirement records | PENDING | replayable state transitions |
| B9 | Add evaluator-only missing-vocabulary blind corpus | PENDING | immutable input digest; no expected-answer access |
| B10 | Pass V3/V4-A compatibility and leakage gates | PENDING | all global gates pass |

## Pending V4-C: semantics and consistency

| ID | Task | Status | Required close condition |
|---|---|---|---|
| C1 | Define independent interpretation interface | PENDING | generator and verifier are separate |
| C2 | Compile proposed axioms into model obligations | PENDING | exact obligation/replay tests |
| C3 | Add relative consistency-in-regime result | PENDING | partial model cannot become proof |
| C4 | Add conservative-extension checks | PENDING | old-language consequence regression |
| C5 | Bridge exact countermodels to proposal rejection | PENDING | wrong proposal replay test |
| C6 | Version theory/context digests | PENDING | stale and wrong-target rejection |
| C7 | Compare competing theories with evidence-sensitive scores | PENDING | score cannot change epistemic status |
| C8 | Run unseen extension benchmark and close phase gate | PENDING | documented pass/fail and limitations |

## Pending V4-D: invariant and representation discovery

| ID | Task | Status | Required close condition |
|---|---|---|---|
| D1 | Define representation proposal space | PENDING | typed, bounded, serializable |
| D2 | Generate invariant candidates from independent realizations | PENDING | no lexical/ID matching |
| D3 | Add abstraction/refinement loop | PENDING | counterexample-guided refinement |
| D4 | Add compression/explanatory-value measurement | PENDING | prioritization only; no novelty claim |
| D5 | Add adversarial near-miss and isomorphism tests | PENDING | spurious invariant controls |
| D6 | Persist accepted, failed, and retired research objects | PENDING | provenance and regime records |
| D7 | Close unseen invariant-discovery gate | PENDING | replay-valid generalization |

## Pending V4-E: cross-domain research memory

| ID | Task | Status | Required close condition |
|---|---|---|---|
| E1 | Define domain-neutral intermediate representation | PENDING | round-trip and type preservation |
| E2 | Define translation contracts and assumption transport | PENDING | lost-hypothesis negative tests |
| E3 | Add provenance-aware theorem/library ingestion | PENDING | untrusted import boundary |
| E4 | Add semantic retrieval for lemmas and failures | PENDING | no answer/ID retrieval |
| E5 | Build multi-domain blind benchmark | PENDING | fresh digest and evaluator isolation |
| E6 | Close cross-domain transfer gate | PENDING | verified reusable transfer |

## Pending V4-F: long-horizon research campaigns

| ID | Task | Status | Required close condition |
|---|---|---|---|
| F1 | Persist multi-cycle campaign state | PENDING | deterministic resume |
| F2 | Select proof/model/extension/retirement strategies | PENDING | evidence-sensitive policy |
| F3 | Maintain competing theory portfolio | PENDING | one failure does not poison all theories |
| F4 | Add counterexample-guided proposal repair | PENDING | shrink, revise, replay |
| F5 | Add human review checkpoints | PENDING | inspectable definitions and evidence |
| F6 | Export reproducible research-result package | PENDING | complete provenance bundle |
| F7 | Close long-horizon campaign gate | PENDING | unseen multi-cycle campaign |

## Pending V5: physics layer

| ID | Task | Status | Required close condition |
|---|---|---|---|
| P1 | Units and dimensional analysis | PENDING | dimensional negative tests |
| P2 | Tensor/differential geometry semantics | PENDING | coordinate-change checks |
| P3 | ODE/PDE and variational semantics | PENDING | exact obligations plus bounded numerics |
| P4 | Symmetry and conservation laws | PENDING | independent derivation/evidence |
| P5 | Validated numerical simulation | PENDING | error bounds and provenance |
| P6 | Experimental data and uncertainty boundary | PENDING | empirical evidence separated from proof |
| P7 | Close physics readiness gate | PENDING | reproducible model/data evaluation |

## Milestone record template

Copy this template into the ledger when starting and closing a milestone:

```text
Milestone: <ID and name>
Branch: <branch>
Base: <tag or commit>
Start status: IN_PROGRESS

Design record:
- <path>

Implementation:
- <paths and API boundary>

General tests:
- <command>: <result>

Fresh/blind tests:
- input path and digest: <value>
- evaluator comparison: <result or not applicable>

Safety gates:
- compatibility: <result>
- leakage: <result>
- determinism: <result>
- replay/trust boundary: <result>

Known limitations:
- <explicit limitation>

Final status: DONE | BLOCKED | PENDING
Commit: <hash>
```

## Current next action after unfreeze

The next AI should execute only `B1`, then stop for design review or proceed to
`B2` if the design gate is explicitly satisfied. It should not implement the
entire V4 vision in one pass. The purpose of this ledger is to prevent scope
drift, undocumented assumptions, and patch-only progress.
