# OpForge V3.8C-R — Autonomous Verification-to-Repair Handoff

## Verdict

`V3_8C_R_AUTONOMOUS_VERIFICATION_REPAIR_HANDOFF_DEMONSTRATED`

This is fresh DEVELOPMENT remediation evidence. It is not blind evidence, it
does not revise V3.8D Attempt #1, and it is not a V3.9 capability claim.

Accepted base:

- V3.8C production commit: `d42bebae59f0913ecb3592112501d852bea8e989`
- V3.8C production tree: `51774aac12e992e67bd93743bc75015b15c755e6`
- V3.8D Attempt #1 remains: `V3_8D_ATTEMPT_INVALID_HARNESS_DEFECT`
- V3.8D Attempt #2 remains: `NOT_RUN — PRE_MANIFEST_PRODUCTION_CONTRACT_BLOCKER`
- no new V3.8D manifest was created

## Production handoff

The opt-in controller path now performs:

`VerificationFeedback -> RepairEligibility -> VerificationRepairInput -> ProofRepairPlanner`

using only feedback already recorded in `ResearchState::evidence`. The public
autonomous entry point is
`ResearchController::run_autonomous_verification_feedback_repair_bounded`;
it has no `VerificationRepairInput` argument.

The production verifier boundary accepts an optional typed
`ProofObligation::missing_premise`. If that premise is not already established,
the ordinary proof-obligation request produces typed `MissingPremise` feedback.
The premise is never trusted by declaration. It must receive its own accepted,
replay-valid certificate or a proved lifecycle goal before the original target
is retried.

Repair work remains a first-class legacy `SuspendedTask` agenda item so the
historical agenda identity remains stable. Its scheduler permission is now
separate as `ResearchSchedulingPolicy::allow_repair_tasks`; it is not coupled
to frontier work. The item carries deterministic action, feedback, target,
scope, dependency, readiness, resource, and provenance identities.

## Natural MissingPremise loop

The fresh integrated case starts with a normal target proof obligation and an
untrusted typed premise. The test supplies no feedback and no
`VerificationRepairInput` to the controller.

| stage | observed result |
|---|---|
| ordinary target verification | typed `MissingPremise` recorded after the selected decision |
| handoff | one eligible repair action created by the controller |
| repair selection | scheduler selects the visible repair agenda item |
| premise | a separate premise goal/obligation is opened and exactly verified |
| agenda rebuild | target becomes ready only after the premise state changes |
| later verification | a new Layer-19 verification request is created |
| final result | replay-valid discharge transitions the target to `TARGET_PROVED` |

Observed deterministic result:

```text
V3_8C_R_SCENARIOS 71 ASSERTIONS 78
AUTO_DIGEST v3.7-verification-repair-episode.b4c7208d02b51a1b
FEEDBACK 3
REPAIRS 1
ATTEMPTS 1
PREMISES 1
REVERIFY 1
DISCHARGED_AFTER_REPAIR 1
TARGETS_PROVED_AFTER_REPAIR 1
STEPS 4
AUTO_TERM TARGET_PROVED
```

The episode records the complete typed lineage:

`initial_verification_request_id`, `feedback_id`, `target_obligation_id`,
`repair_plan_id`, `repair_action_id`, `premise_obligation_id`,
`premise_evidence_id`, `reverification_request_id`, and `final_discharge_id`.

Repair success is not theorem proof: premise establishment, repair actions,
reverification requests, obligation discharge after repair, and target proof
are counted separately.

## Open control

The same controller path is run with a typed premise whose operand is an
unknown operator. It creates the repair item but cannot establish the premise:

- termination: `REPAIR_BUDGET_ENDED`;
- premise establishments: `0`;
- successful repair actions: `1` (opening the bounded repair work only);
- at least one proof obligation remains open;
- no automatic proof, falsification, or unsupported verdict is produced.

This preserves `UNKNOWN/OPEN` semantics rather than turning a failed repair
into a theorem or a counterexample.

## Eligibility and firewall controls

The explicit eligibility predicate rejects wrong target, context, validity
regime, assumption scope, repair branch/scope, stale/removed obligations, and
already discharged goals. It classifies:

- valid typed `MissingPremise` as repairable;
- `TypeMismatch` only when the declared structural type-repair policy allows it;
- unsupported capability as nonrepairable isolation;
- backend unavailable/timeout as suspended;
- proof rejection as nonrepairable rejection;
- positive discharge as terminal only with a valid typed certificate;
- counterexample as terminal only with an exact replay-valid certificate.

Repeated repair identity suppression and distinct causal cycle suppression are
separate. The test verifies both `SuppressionKind::Repeat` and
`SuppressionKind::Cycle`. Multiple feedback events for one obligation are
ordered by verifier iteration; only the newest eligible event is projected
into the autonomous repair input, while older events remain provenance.

Checkpoint round-trip and tamper rejection pass. Empty-input autonomous replay
reproduces the episode digest. The causal trace includes feedback recording,
repair creation/selection/action, premise goal creation and verification,
reverification, final discharge, and target transition. It contains no gold,
scorer, expected-answer, case-ID, or evaluator field.

## Epistemic boundaries

- false trusted promotions: `0`;
- false falsifications: `0`;
- negative-control violations: `0`;
- numerical discovery/guidance: `0`;
- runtime LLM: `0`;
- automatic theorem trust: `0`;
- V3.8D production harnesses and historical reports: unchanged.

The primary positive scenario reaches proof only through ordinary production
verification, typed lifecycle feedback, bounded repair scheduling, a separate
premise certificate, and later target verification. No scorer, gold answer,
benchmark family, case ID, or evaluator-side feedback injection is consumed.

## Fresh test coverage

`tests/v3_8c_r_autonomous_verification_repair_handoff_tests.cpp` contains 71
executable DEVELOPMENT scenarios and 78 assertions covering the 40 required
contract groups, including natural handoff, visible repair work, premise
establishment, later verification, impossible repair, temporal ordering,
scope/stale controls, unsupported/backend/rejection routes, exact and cyclic
suppression, resource accounting, fairness/selection, checkpoint/tamper,
deterministic replay, and epistemic firewalls.

## Gates

| gate | result |
|---|---|
| Debug full CTest | PASS, 28/28 |
| Release full CTest | PASS, 28/28 |
| ASan/UBSan full CTest including formal test | PASS, 28/28 |
| Lean backend | PASS, Lean 4.33.0 |
| `git diff --check` | PASS |

The Release and sanitizer builds emit only pre-existing aggregate-initializer
warnings in unrelated repository code; the handoff implementation has no
compiler errors or sanitizer findings.

## Historical boundary

This report documents only the V3.8C-R production integration remediation.
It does not rename, rerun, or reinterpret V3.8D Attempt #1, and it does not
start V3.8D Attempt #2 or V3.9. A future fresh V3.8D attempt must use a new
seed, case IDs, problem/target canonicals, and manifest digest.
