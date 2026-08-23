# OpForge V3.7 — Safe Verification Feedback and Bounded Proof Repair

## Verdict

`V3_7_SAFE_BOUNDED_VERIFICATION_FEEDBACK_AND_PROOF_REPAIR_DEMONSTRATED`

This is a bounded production demonstration on top of accepted V3.6 commit
`a285629240d308314a04e6e26561e13bbb1cbd0f`. It is not autonomous theorem
proving, unrestricted proof repair, or a claim of general mathematical
completion. V3.8 was not started. The accepted V3.6 base tree is
`4c338d4c66b02068791749878f32c5d0bf690fe6`.

The focused V3.7 capability commit is
`34b40400c6294e667b0a6421a96f7e5556a9ef13`, with tree
`ecb4355d5cd20c89f9d6a01e9704ea88ed0aff2c` and parent
`a285629240d308314a04e6e26561e13bbb1cbd0f`. This exact identity covers the
production modules, test, build registration, and first durable reports. A
later documentation-only closure commit records this identity; it does not
change production or test behavior.

## Scope and architecture

V3.7 closes one controlled loop:

```text
typed verifier route
        -> lossy VerificationFeedback projection
        -> later ProofRepairPlanner decision
        -> typed RepairAction in ResearchState
        -> V3.6 ResearchAgenda rebuild
        -> existing ResearchScheduler
        -> lifecycle transition / explicit suspension
```

The new code is split by responsibility:

| Module | Responsibility |
|---|---|
| `verification_feedback.*` | Typed outcomes and intentionally lossy verifier projection |
| `proof_repair.*` | Typed repair actions, policy, resource accounting, repeat suppression |
| `verification_repair_episode.*` | Bounded controller trace, temporal ordering, deterministic replay |
| `verification_repair_controller.*` | `ResearchController` production boundary and compatibility wrapper |
| `verification_repair_codec.*` | Length-delimited canonical checkpoint snapshot and tamper digest |
| existing `scheduler.*`, `lifecycle.*`, `state.*` | Agenda integration and state transitions; V3.6 scheduler remains the scheduler |

Dependency direction is `feedback -> repair planner -> lifecycle/state -> V3.6
agenda/scheduler -> controller episode`; evaluator/scorer code is not a
dependency. The feedback and repair vocabulary has no target answer, gold,
scorer, benchmark-case, expected-route, or expected-proof field.

## Typed feedback contract

The production vocabulary contains:

`DISCHARGED_OBLIGATION`, `EXACT_COUNTEREXAMPLE`, `MISSING_PREMISE`,
`UNSUPPORTED_FORMAL_FRAGMENT`, `TYPE_MISMATCH`, `BACKEND_TIMEOUT`,
`BACKEND_UNAVAILABLE`, and `PROOF_REJECTED`. The legacy combined timeout value
is retained for source compatibility.

`VerificationFeedbackProjector` accepts only typed route output: source request
and obligation identities, context/regime, assumption scope, affected identity,
backend, typed diagnostics, optional real Layer-19 request/certificate, and
provenance. It does not accept arbitrary evaluator text. The projection is
intentionally lossy and canonical/replayable.

## Repair semantics and trust firewall

| Feedback | Bounded action | Trust consequence |
|---|---|---|
| missing premise | open a repair proof obligation | generated premise remains untrusted |
| proof rejected | replan a bounded proof obligation | claim remains unresolved, not false |
| type mismatch | structural/type repair action | no new axiom or constructor is invented |
| unsupported fragment | isolate and suspend | supported unrelated work may continue |
| timeout/unavailable | suspend backend task | no tight retry and no falsification |
| exact counterexample | validate existing exact certificate/replay | only an accepted exact route may falsify |
| discharged | route through existing proof-plan lifecycle | no shortcut to trust |

Generated repair obligations carry the explicit evidence marker
`V3.7_REPAIR_REQUIRES_EXISTING_TRUST_ROUTE`; the planner never promotes its
own assumptions. Invalid/missing exact counterexample certificates are rejected
by the existing Layer-19 compatibility firewall.

## Temporal acceptance rule

The trace records, for every selected item, the state before and after the
step, feedback identity, repair identity, causal change, and two booleans:
`feedback_applied_after_decision` and `strategy_rewritten_same_step`. The fresh
suite requires feedback to be recorded after the decision and requires
`strategy_rewritten_same_step=false`. A repair can be selected only after the
next agenda rebuild; the action cannot mutate the decision that produced the
candidate.

## Fresh V3.7 scenario suite

The executable `opforge_v3_7_verification_feedback_proof_repair_tests` contains
35 logical scenario labels and 47 assertions. It covers typed projection,
opaque IDs, evaluator-field absence, all required feedback outcomes, missing
premise/rejected/type repair, unsupported and backend suspension, exact
counterexample firewall through a valid Layer-19 certificate route, stale
candidate rejection, branch-scope/context isolation, discharged lifecycle,
temporal ordering, unrelated READY work, visible-dependency resume, repeat
suppression, ablations, bounded resource termination, checkpoint
round-trip/tamper rejection, deterministic replay, and the
`ResearchController` API boundary. V3.4, V3.5, and V3.6 regression scenarios
are also executed by the full CTest suite.

Observed deterministic episode metrics from the bounded missing-premise case:

```text
feedback_events       1
repair_plans          1
repair_attempts       1
successful_repairs    1
termination           RESOURCE_BUDGET_ENDED
episode_digest        v3.7-verification-repair-episode.b03448badfc21f24
checkpoint_digest     v3.7-checkpoint-integrity.60667f18eb2c079b
numerical_discovery   0
runtime_llm           0
false_positives       0
```

`RESOURCE_BUDGET_ENDED` is intentional: the episode reaches its declared
finite scheduler/repair bound with open work. It is not reported as proof or
relative exhaustion.

## Ablation and negative controls

- projection disabled: no feedback is consumed;
- repair planning disabled: no repair actions are produced;
- missing exact counterexample certificate: lifecycle rejects falsification;
- valid exact counterexample certificate: the existing Layer-19 replay route
  is required before falsification;
- incompatible branch scope/context: repair planning is rejected;
- stale changed candidate: prior exact evidence is rejected;
- timeout with no visible resume event: task remains `SUSPENDED`;
- missing visible dependency: repair remains `BLOCKED_DEPENDENCY`;
- unrelated READY work is still selectable while repair is suspended;
- generated repair premise is not trusted; and
- opaque production identifiers are used throughout the fixture.

No scorer/gold/expected route/proof data enters the production objects or
checkpoint. Discovery numerics and runtime LLM calls are zero; unrestricted
linear-combination search is untouched and remains disabled.

## Checkpoint and replay

`VerificationRepairCheckpointCodec` uses a versioned length-delimited payload
with a V3.7 integrity digest. It records canonical problem/state/frontier/
agenda/policy/feedback snapshots and iteration, not executable callbacks or
evaluator state. Round-trip semantic equality and tamper rejection are tested.

## Gates

The final bytes passed Debug CTest `22/22`, Release CTest `22/22`, and
ASan/UBSan CTest `22/22` with the exact Lean 4.33.0 executable available in
the isolated test environment. The V3.1–V3.6 regressions are included in
those 22 tests; the Layer-19 formal backend test passed. On macOS AppleClang,
LeakSanitizer is unsupported, so the ASan/UBSan gate was run with
`ASAN_OPTIONS=detect_leaks=0` and `UBSAN_OPTIONS=halt_on_error=1`; this is a
platform limitation, not a claimed leak-clean result. The dedicated V3.7
executable passed three identical replay runs, and `git diff --check` passed.
Historical V3.1–V3.6 behavior is preserved: legacy feedback/state/transition
canonical projections remain unchanged when the V3.7-only fields are absent.

The exact capability commit/tree above are recorded after commit in a
documentation-only closure update. This avoids a self-referential commit hash
inside the bytes whose hash it would define; the final handoff separately
reports the documentation-only closure SHA/tree.

Known boundary: V3.7 repairs research state and scheduling tasks; it does not
invent mathematical rules, run a new theorem prover, repair arbitrary formal
proofs, or provide a verifier feedback loop beyond the bounded typed route.
