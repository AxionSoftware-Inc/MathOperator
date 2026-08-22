# OpForge V3.1 — Production ResearchProblem/ResearchState Lifecycle

## Final status

`V3_1_RESEARCH_LIFECYCLE_DEMONSTRATED`

This milestone demonstrates a deterministic, production-bound lifecycle for a
declared `ResearchProblem` and its `ResearchState`. It does not demonstrate
autonomous research, conjecture generation, strategy ranking or execution,
backtracking, multi-stage lemma discovery, numerical discovery, runtime LLM
use, physics, or V3.2 capability.

V3.1 is implemented only on `development/math-core-v3`. The V2 release remains
frozen at commit `5b692af55b6f192f33c941510efea1bc202dec6a`, tree
`52bc368cc8c811c0ac476aa794408acf71df4ac9`, branch
`release/math-core-v2.0`, tag `math-core-v2.0.0`. The V1 release target remains
`349fed889b738396767e1e205d3b2a43a74c8263`.

## Scope and module boundaries

The V3.0 model-only scaffold is extended with narrow V3.1 modules:

| Module | Responsibility |
|---|---|
| `goal.hpp` | Explicit goal statuses and deterministic goal records |
| `artifact.hpp` | Trusted derived lemmas and proof-plan records |
| `transition.hpp` | Typed transition commands, statuses, and audit records |
| `validation.hpp/.cpp` | Problem validation: `VALID`, `INVALID`, `UNSUPPORTED`, `UNKNOWN` |
| `lifecycle.hpp/.cpp` | Initialization, guarded transitions, invalidation, replay |
| `result.hpp/.cpp` | Deterministic public `ResultBundle` projection |
| `serialization.hpp/.cpp` | Versioned, length-delimited `ResearchProblem` codec |
| `lifecycle_models.cpp` | Canonical forms and string conversion for V3.1 models |
| `state.hpp/.cpp` | State composition, canonical identity, replay identity |

The dependency direction is:

```text
semantic Theory / Context / Judgment
              ↓
ResearchProblem + validation + codec
              ↓
ResearchState + goals/artifacts
              ↓
typed lifecycle transitions + provenance log
              ↓
ResultBundle
```

No benchmark, scorer, evaluation, numerical executor, formal backend process,
or runtime LLM is imported by the lifecycle implementation.

## Validation contract

`ResearchProblemValidator` returns exactly four epistemic outcomes:

- `VALID`: deterministic IDs, policy, question shape, knowledge categories,
  theory/context compatibility, and a declared bounded resource contract pass;
- `INVALID`: malformed identity, conflicting theory/context metadata, invalid
  policy, invalid target type, or contradictory knowledge categories;
- `UNSUPPORTED`: a target judgment is outside the trusted equality fragment;
- `UNKNOWN`: a required identity, theory version, type decision, or bounded
  resource declaration is unavailable.

Validation is deterministic and has no access to an expected answer, benchmark
case ID, scorer, or hidden target.

## Deterministic initialization

`ResearchLifecycle::initialize` validates the problem and materializes a root
state containing:

- the canonical problem and its stable identity;
- the root active goal from the declared question;
- trusted knowledge references and forbidden assumptions;
- declared open proof obligations;
- a provenance graph rooted at the problem;
- zeroed resource usage plus the initial generated-state count; and
- a deterministic `ResearchState` identity.

Collection order does not affect semantic problem identity for unordered
contract collections. Different Theory or Context content produces a different
problem identity.

## Goal and transition lifecycle

Goal statuses are explicit:

`ACTIVE`, `SOLVED_STRUCTURALLY`, `PROOF_PENDING`, `PROVED`, `FALSIFIED`,
`UNSUPPORTED`, `UNRESOLVED`, and `INVALIDATED`.

The production transition API is typed and guarded:

```text
add_subgoal
record_structural_solution
record_open_obligation
attach_proof_plan
record_verification_feedback
record_failure
accept_verified_lemma
invalidate_dependency
consume_resources
```

Structural recovery moves a goal to `SOLVED_STRUCTURALLY`; it never auto-proves
the goal. A proof rejection is recorded as feedback and does not falsify a
claim. Only an explicit counterexample feedback can move a goal to `FALSIFIED`.
Unsupported formal fragments remain `UNSUPPORTED`, not false and not proved.

## Trusted-lemma firewall

`accept_verified_lemma` requires non-empty evidence references and rejects
invalidated dependencies. The allowed routes are explicitly named:

`EXACT_VERIFICATION_CERTIFICATE`, `FORMAL_VERIFICATION_CERTIFICATE`, and
`TRUSTED_STRUCTURAL_DERIVATION`.

Generated conjectures remain generated; they are never promoted by lifecycle
construction. Numeric evidence, analogy, target metadata, scorer data, and
mere structural usefulness are not trusted-lemma inputs.

## Dependency invalidation

`invalidate_dependency` requires a known trusted dependency. It preserves the
original lemma, conjecture, proof-plan, goal, and transition history, while
marking dependent artifacts invalidated. Dependent goals move to
`INVALIDATED`/unresolved. Unrelated goals and artifacts remain unchanged. The
invalidation is represented in the provenance graph and in the state’s
invalidated-dependency set.

## Replay and tamper detection

Every accepted transition records:

- sequence number;
- before-state identity;
- typed command;
- after-state identity.

`ResearchLifecycle::replay` starts from the same initialized problem and
re-executes commands through the production transition path. It rejects
sequence, before-state, after-state, or command-integrity mismatches. A replay
that succeeds reproduces the final state identity, canonical state, and replay
digest. The test suite includes a tampered sequence rejection.

## Resources and termination

The resource contract separates maxima and usage for transitions, generated
states, active goals, proof obligations, verification requests, strategy
attempts, structural budget, verification budget, and runtime.

The lifecycle distinguishes:

- `SearchExhaustedRelative`: the caller explicitly records exhaustion of the
  declared relative scope;
- `ResourceBudgetEnded`: a guarded transition exceeds a declared budget;
- `UnresolvedOpen`: no active goal remains but no proof/falsification exists;
- `UnsupportedLanguage`, `InvalidProblem`, `Proved`, and `Falsified`.

Budget termination is never reported as relative search exhaustion.

## ResultBundle and codec

`ResultBundle::from_state` exposes deterministic problem/state identities,
termination, goal counts, proof-obligation count, resource usage, and canonical
provenance. It contains no target-specific scorer or gold fields.

`ResearchProblemCodec` uses a versioned length-delimited wire representation
(`OPFORGE_V3_1_PROBLEM|1|`). It round-trips Theory, Context, questions, scope,
policy, knowledge, metadata, and budgets. The test requires both codec semantic
equivalence and canonical equality after deserialization.

## Fresh V3.1 lifecycle checks

The dedicated `opforge_v3_1_research_lifecycle_tests` executable covers these
20 checks:

1. deterministic validation result;
2. deterministic initialization identity;
3. insertion-order-independent problem identity;
4. Context identity separation;
5. Theory identity separation;
6. production problem codec round-trip;
7. invalid forbidden/trusted overlap;
8. unknown missing Theory identity;
9. unsupported analogy judgment;
10. explicit subgoal creation;
11. structural solution remains not proved;
12. open obligation and proof-plan attachment;
13. proof rejection does not falsify;
14. discharged obligation with a plan proves;
15. exact counterexample falsifies;
16. unsupported formal feedback remains unsupported;
17. generated conjecture is not auto-trusted and exact-evidence lemma is
    accepted;
18. dependency invalidation affects dependents but not unrelated goals;
19. exact replay succeeds and tampered sequence fails; and
20. budget-ended, relative-exhaustion, ResultBundle, and numeric/LLM firewall
    semantics remain distinct.

## Release gates

All gates were run from the V3.1 worktree with the pinned Lean executable:

`/tmp/opforge-lean-toolchain.lmK7eJ/toolchains/leanprover--lean4---v4.33.0/bin/lean`

which reports Lean `4.33.0`.

| Gate | Result |
|---|---|
| Debug build + CTest | `16/16 PASS` |
| Release build + CTest | `16/16 PASS` |
| ASan/UBSan build + CTest | `16/16 PASS` |
| V3.1 lifecycle executable | `PASS` |
| V3 architecture executable | `PASS` |
| Lean formal verification regression | `PASS`, Lean 4.33.0 |
| `git diff --check` | `PASS` |

The full historical test set remains in CTest; V3.1 adds one lifecycle target
without changing V1/V2 mathematical behavior. No V2 benchmark, scorer, blind
evaluation, V3.2 capability, autonomous conjecture generation, or physics was
started in this milestone.

## Acceptance boundary

The result is a demonstrated lifecycle contract, not a claim that OpForge can
autonomously solve open mathematics. V3.2 may be considered only as a future,
separately gated milestone after this commit; it was not started here.

## Git handoff

The final V3.1 commit and tree are recorded by the commit that contains this
report. The report intentionally avoids a self-referential commit hash.
