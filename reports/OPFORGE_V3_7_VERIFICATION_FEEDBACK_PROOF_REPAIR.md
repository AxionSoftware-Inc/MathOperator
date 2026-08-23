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
40 logical scenario labels and 89 assertions. It covers typed projection,
opaque IDs, evaluator-field absence, all required feedback outcomes, missing
premise/rejected/type repair, unsupported and backend suspension, exact
counterexample firewall through a valid Layer-19 certificate route, stale
candidate rejection, branch-scope/context isolation, discharged lifecycle,
temporal ordering, unrelated READY work, visible-dependency resume, repeat
suppression, causal repair-cycle bounding, later re-verification, shared
missing-premise fan-out and ablation, V3.7 invalidation propagation,
unrelated-consumer preservation, ablations, bounded resource termination,
checkpoint round-trip/tamper rejection, deterministic replay, and the
`ResearchController` API boundary. V3.4, V3.5, and V3.6 regression scenarios
are also executed by the full CTest suite.

The four acceptance-coverage cases are fresh V3.7 cases, not inherited
regression labels. The assertion message is the executable test name; source
line references below are from the committed closure test file.

| Required case | Production API path and executable assertions | Observed result |
|---|---|---|
| Repair-cycle suppression | `ProofRepairPlanner::plan`; `run_verification_feedback_repair_bounded`; `ResearchLifecycle::record_repair_action`/duplicate obligation guard. Assertions: `distinct feedback events drive a real later repair cycle attempt`, `repair cycle is bounded by the declared repair/scheduler budget`, `canonical duplicate repair obligation suppresses the cyclic re-open attempt`, and `repair-cycle suppression does not become proof, falsification, or unsupported` (test lines 317–342). | 2 causal repair attempts, 1 suppressed duplicate/no-op, finite termination `RESOURCE_BUDGET_ENDED`; no proved, falsified, or unsupported result. |
| Successful repair → later re-verification | `ResearchLifecycle::add_subgoal`, `record_verification_feedback`, `record_repair_action`, `record_open_obligation`, `attach_proof_plan`; `ResearchScheduler::build_agenda`/`select_next`; Layer-19 `VerificationOrchestrator::verify`/`replay_certificate`; `VerificationFeedbackProjector::from_layer19`. Assertions cover decision N, post-decision feedback, distinct repaired obligation, replay-valid second verifier request, decision N+1, and final lifecycle result (test lines 348–487). | 1 initial request, 1 later request, 1 successful re-verification. Decision N remains frozen; the distinct repaired obligation is selected only after state/agenda rebuild and is recorded as `Proved` through the existing route. |
| Shared missing premise → multiple consumers | `ResearchLifecycle::record_lemma_candidate`, `add_subgoal`, `record_open_obligation`, `record_repair_action`, `promote_lemma`; `ProofRepairPlanner::plan`; `ResearchScheduler::build_agenda`. Assertions cover P as open/untrusted, C1/C2 blocked, repair dependency exposure, legitimate promotion, both consumers READY, and the no-promotion ablation (test lines 642–738). | 1 shared premise; 2 consumers blocked before promotion, 2 unblocked after promotion; ablation leaves 2 blocked. |
| V3.7 invalidation → stale consumers | `ResearchLifecycle::record_lemma_candidate`, `promote_lemma`, `add_subgoal`, `record_lemma_reuse`, `invalidate_dependency`; `LemmaRepository::stale_consumers`/`available_trusted`; `ResearchScheduler::build_agenda`. Assertions cover D → repaired R → C1/C2, transitive invalidation, stale trusted-visibility removal, and unrelated consumer survival (test lines 740–822). | 1 invalidation event; R is invalidated, 2 downstream consumers are stale, R is absent from admissible trusted visibility, and 1 unrelated consumer remains valid. |

The cycle test is deliberately distinct from exact repeat suppression. The
existing exact-repeat control reuses the same feedback and repair identity and
records `repair_repeat_suppressions=1`. The fresh cycle case uses two distinct
feedback identities/iterations and a later canonical-duplicate generated
obligation; its bounded episode records `repair_cycle_attempts=2` and
`repair_cycles_suppressed=1`. Thus the latter is a causal re-open attempt
bounded by the existing lifecycle duplicate guard and finite controller
resources, not merely a second call to the exact-repeat API.

The re-verification test does not fake a counter: it invokes the Layer-19
orchestrator and replay path for the new obligation, then projects the result
back through the V3.7 feedback type and records it through lifecycle. The
shared-premise test uses a V3.7 `MissingPremise` repair action before trust
promotion; the ablation rebuilds the agenda from the pre-promotion state. The
invalidation test uses the existing typed V3.5 lifecycle machinery and checks
that stale repaired output cannot remain in trusted visibility.

Observed deterministic episode metrics from the bounded missing-premise case:

```text
feedback_events       1
repair_plans          1
repair_attempts       1
successful_repairs    1
repair_repeat_suppressions             1
repair_cycle_attempts                  2
repair_cycles_suppressed               1
repair_cycles_bounded                  1
initial_verification_requests          1
reverification_requests                1
successful_reverification_events       1
shared_missing_premises                1
consumers_blocked_before_promotion     2
consumers_unblocked_after_promotion    2
shared_premise_ablation_blocked        2
invalidation_events                    1
stale_consumers                        2
unrelated_consumers_preserved          1
false_trusted_promotions               0
false_falsifications                   0
negative_control_violations            0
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

The new fan-out and invalidation controls add no scorer, gold, evaluator, or
target-answer input. All counts above are derived from production state and
production API return values; no counter is used as a substitute for a causal
assertion. The four new cases have 0 false trusted promotions, 0 false
falsifications, and 0 negative-control violations.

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
the gate is reported exactly as: **ASan/UBSan PASS with detect_leaks=0;
LeakSanitizer unsupported / not tested**. The dedicated V3.7 executable
passed three identical replay runs, including the new coverage metrics, and
`git diff --check` passed.
Historical V3.1–V3.6 behavior is preserved: legacy feedback/state/transition
canonical projections remain unchanged when the V3.7-only fields are absent.

The exact capability commit/tree above are recorded after commit in a
documentation-only closure update. This avoids a self-referential commit hash
inside the bytes whose hash it would define; the final handoff separately
reports the documentation-only closure SHA/tree.

Known boundary: V3.7 repairs research state and scheduling tasks; it does not
invent mathematical rules, run a new theorem prover, repair arbitrary formal
proofs, or provide a verifier feedback loop beyond the bounded typed route.
