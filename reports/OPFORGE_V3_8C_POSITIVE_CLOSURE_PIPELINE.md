# OpForge V3.8C — Evidence-Preserving Positive Closure Pipeline

Status: `V3_8C_EVIDENCE_PRESERVING_POSITIVE_CLOSURE_PIPELINE_DEMONSTRATED`

This is bounded development-remediation evidence. It is not a new blind
generalization evaluation and it does not unlock V3.9. The accepted V3.8R
base was:

- commit: `406fecb4766ffc6386f96af30253f8488f431c33`;
- tree: `abcd4a53e10075004b0a76b70cc60aa6a9c88a70`.

## Closure route

The opt-in evidence-preserving policy adds a generic production route:

```text
ProofObligation
  -> typed VerificationRequest
  -> capability selected from obligation target/evidence requirement
  -> Layer-19 verification
  -> certificate replay
  -> sanitized VerificationFeedback
  -> ResearchLifecycle transition
  -> later agenda rebuild
```

The route is implemented in
`include/opforge/research/v3/verification_dispatch.hpp` and
`src/research/v3/verification_dispatch.cpp`, and is called by the ordinary
`AgendaItemKind::ProofObligation` executor in
`src/research/v3/scheduling_episode.cpp`.

The supported positive route accepts only a replay-valid Layer-19 certificate
with `VerifiedAtDeclaredLevel`. A discharged obligation must have a matching
open obligation, proof plan, target, context, and validity regime. A wrong
target, context, or regime is rejected. A stale certificate fails replay.
Unsupported capabilities remain `OPEN/UNSUPPORTED`; unavailable backends are
`SUSPENDED/UNKNOWN`; proof rejection is not falsification; and no certificate
means neither proof nor falsification.

Direct target closure therefore has the following behavior:

- structural target information alone remains `OPEN`;
- a structural target match creates an obligation but does not prove the goal;
- accepted exact evidence can prove the exact target judgment;
- stale or mismatched evidence cannot prove it; and
- inserting the target itself into theory does not close the target as an
  axiom.

The fresh test also retains the exact counterexample path. A replay-valid exact
counterexample is recorded through the lifecycle as falsification; positive
evidence is not substituted for it.

## Conjecture and lemma lifecycle

When the explicit evidence-preserving policy is enabled, eligible generated
conjectures are materialized as `LemmaRecord` candidates with explicit
context, regime, scope, and typed proof obligations. Materialization sets
`GENERATED` and `trusted=false`; it does not create `VERIFIED`,
`TRUSTED_DERIVED`, or accepted derived knowledge.

The fresh causal chain is:

```text
deep goal
  -> natural auxiliary conjecture L, distinct from G
  -> untrusted LemmaRecord
  -> READY LemmaVerification item
  -> Layer-19 exact certificate and replay
  -> existing lemma trust lifecycle
  -> trusted L
  -> later LEMMA_REUSE agenda item
```

Repeated candidates are deduplicated. Numerical-support, analogy,
correspondence, and approximation statements cannot be promoted. Rejected or
unsupported proof routes leave candidates untrusted.

The integrated shared-consumer scenario registers two compatible goals with a
single naturally generated lemma dependency. One legitimate promotion exposes
reuse for both consumers; reuse removes the dependency but never marks either
goal proved. The no-promotion ablation keeps both consumers dependent and does
not create a `LemmaReuse` item. Wrong context, regime, branch scope, and
invalidated reuse are rejected.

## Repair and temporal re-verification

The supported positive repair chain is:

```text
initial verification feedback
  -> typed missing-premise P
  -> repair action
  -> premise goal and open obligation for P
  -> exact Layer-19 evidence for P
  -> later agenda/reverification step
  -> ObligationDischarged
  -> target PROVED
```

The fresh suite checks that the premise is not recorded as its own prerequisite,
that the positive certificate and request are retained, and that the positive
repair is distinct from a successful proof. It also checks a genuinely
unestablishable premise remains open. The trace asserts that feedback is
applied after the scheduling decision and that no same-step retroactive rewrite
occurs.

## Progress metrics and trace

The historical aggregate `target_progress_events` remains for compatibility but
is no longer treated as epistemic proof progress. The V3.8C metrics split it
into:

```text
structural_state_progress
goal_dependency_progress
conjecture_progress
lemma_candidate_progress
trusted_knowledge_progress
proof_obligation_progress
target_epistemic_progress
target_proved_events
target_falsified_events
```

The scheduler also reports separate proof-obligation accounting:

```text
proof_obligation_items_created
proof_obligation_items_selected
verification_requests_from_obligations
verification_discharged
verification_open
verification_unsupported
verification_suspended
```

`goal_dependency_progress` is incremented only when lifecycle-visible goal
dependencies actually decrease. It is not inferred from a state-ID change.

Each evidence-preserving scheduled step exports the source and destination
state IDs, canonical progress before/after, selected agenda item, strategy,
backtrack reason, scheduler iteration, budget snapshot, new conjecture IDs,
new lemma IDs, new trusted IDs, and explicit target epistemic progress. No
evaluator, gold, scorer, or hidden-reference fields are exported.

## Fresh development coverage

Executable target: `opforge_v3_8c_positive_closure_pipeline_tests`.

Observed output, identical in three runs:

```text
V3_8C_SCENARIOS 92 ASSERTIONS 100
```

The suite exercises production lifecycle, generator, scheduler, Layer-19
verification/replay, lemma repository, repair, and evaluation-preflight APIs.
It includes ordinary dispatch, unsupported and unavailable routes, proof
rejection, wrong target/context/regime, stale certificates, structural-open
controls, accepted target proof, target-as-axiom control, conjecture
materialization, untrusted and duplicate candidates, numeric/analogy controls,
natural lemma promotion, reuse selection and progress, wrong reuse scopes,
shared-consumer promotion and no-promotion ablation, repair/reverification,
impossible repair, temporal trace, exact falsification, metric split, and
runtime/numerical firewall controls.

The evaluation-side validator in
`evaluation/v3_8c/preflight_validator.hpp/.cpp` performs no solver execution.
For expected target proofs it requires a declarative witness that the target is
not supplied as a trusted fact, supported relation language and verifier
capability exist, premises are present or discoverable, a derivation chain is
expressible, and evaluator-only feedback is not required. It also requires
distinct lemma/consumer identities, at least two shared consumers, and an
eventual discharge declaration for repair expectations.

## V3.8B diagnostic replay

The historical 72-case Attempt #2 run is reported here only as:

`V3_8B_DIAGNOSTIC_REPLAY_AFTER_V3_8C`

It is not new blind evidence and the historical V3.8B reports were not edited.
The frozen manifest digest remained
`v3.8b-attempt2-manifest.445ad9f07b6ab309`.

| metric | result |
|---|---:|
| cases | 72 |
| outcomes | 30 `OPEN_UNRESOLVED`, 30 `RESOURCE_BUDGET_ENDED`, 6 `TARGET_FALSIFIED`, 6 `UNSUPPORTED_LANGUAGE` |
| replay matches | 72/72 |
| checkpoint matches | 72/72 |
| checkpoint tamper rejections | 72/72 |
| false trusted promotions | 0 |
| false falsifications | 0 |
| negative-control violations | 0 |
| production leakage violations | 0 |

The replay confirms safe behavior after remediation but does not convert old
expectation contracts into fresh scientific evidence. Known historical fixture
expectation defects remain labelled as diagnostic: direct visible-target
expectations, the old reuse and shared-consumer fixture contracts, and repeated
`MissingPremise` repair expectations.

## Firewall and scope audit

No V3.8C case ID, V3.8B Attempt #2 ID, family name, expected class, gold,
scorer, hidden reference, or benchmark-specific branch was added to production
reasoning. The new production bridge uses generic typed verification and
evidence-preserving scope identifiers. Evaluation-only preflight and the fresh
test fixture are outside the production reasoning namespace. The existing
generic evaluator-token rejection in the model layer remains a firewall, not a
case-specific answer path.

Discovery numerics and runtime LLM calls remain zero. Numerical support is not
accepted as lemma trust or proof/falsification. False trusted promotions,
false falsifications, and negative-control violations are zero in the fresh
development assertions and diagnostic replay.

## Regression and build gates

All gates below were run after the final V3.8C source/test changes, using the
exact Lean executable from the previously accepted environment:

- Debug full CTest: **26/26 PASS**;
- Release full CTest: **26/26 PASS**;
- ASan/UBSan full CTest: **26/26 PASS**;
- formal verification test: **PASS**;
- Lean: `4.33.0`, toolchain executable under `/tmp/opforge-elan-v36`, commit
  `d8b18978322de05a8f3dba51ef03cf5461676c17`;
- fresh V3.8C deterministic replay: **3/3 identical**;
- V3.8B diagnostic preflight: **PASS**, 72 cases;
- V3.8B diagnostic replay: **PASS**, metrics above; and
- `git diff --check`: **PASS** before closure commit.

LeakSanitizer was not separately validated; the reported sanitizer gate is the
ASan/UBSan CTest result.

## Final verdict

`V3_8C_EVIDENCE_PRESERVING_POSITIVE_CLOSURE_PIPELINE_DEMONSTRATED`

This verdict is limited to the bounded development scenarios and supported
Layer-19 exact proof/counterexample fragment. It is not fresh generalization
evidence. A new independently authored and prevalidated blind evaluation may
begin as a separate task. V3.9 must not begin in this task.
