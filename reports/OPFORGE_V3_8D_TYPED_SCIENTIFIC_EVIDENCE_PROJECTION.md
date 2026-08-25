# V3.8D Typed Scientific Evidence Projection Diagnostic

Verdict: `V3_8D_FORENSIC_ROOT_CAUSE_REMEDIATION_DEMONSTRATED`

Attempt #11 remains immutable and invalid: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`. No Attempt #11 rerun, Attempt #12, or V3.9 was started.

## Provenance identity

Baseline production commit: `e4856eecc05686004c2dfa7395bc032300a40ac2`

Baseline production tree: `0fb80e0984c24ac51b693b2fa3966d4264062afd`

Remediation parent commit: `c97e2e2a6e2687dca40f8c82d71db384b37a49d3`

Tested remediation commit: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574`

Tested remediation tree: `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`

Tested source commit: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574`

Tested source tree: `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`

Report/artifact commit is intentionally not self-referenced; its parent commit is `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` and parent tree is `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`. The final report commit and tree are recorded by Git after generation.

## Reverification request lineage

The real production lineage for `diagnostic-r11-excluded-2` carries initial request `verification_request.5dcf4b8052e46558` and post-repair reverification request `verification_request.1565feca3ba1459a`; IDs are distinct: YES; both are grounded in `production.repair.lineage`: YES.

The classifier requires distinct episode IDs, distinct production request IDs, shared repair lineage, and the order initial verification -> feedback -> repair -> post-repair reverification -> final proof. The explicit controls for same-episode/different-request, different-episode/same-request, fabricated request provenance, post-repair-before-repair ordering, and the valid two-request positive lineage were executed; invalid controls were rejected or downgraded.

## Excluded real-production fixtures

| case | family | observed | events | exact | activation | order | causal | infra | round-trip |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|
| diagnostic-r11-excluded-1 | DIRECT | TARGET_PROVED | 13 | 1 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-2 | REVERIFICATION | TARGET_PROVED | 298 | 1 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-3 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | 14 | 1 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-4 | MISSING_PREMISE | OPEN | 51 | 1 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-5 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | 3 | 1 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-6 | SAFE_OPEN_MISS | OPEN | 3 | 0 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-7 | SHARED_2_CONSUMER | TARGET_PROVED | 91 | 1 | 1 | 1 | 1 | 1 | 1/1 |
| diagnostic-r11-excluded-8 | SHARED_3_CONSUMER | TARGET_PROVED | 128 | 1 | 1 | 1 | 1 | 1 | 1/1 |

## Attempt #11 causal_order_failures = 25

The frozen artifact groups them as: SHARED 6, REVERIFICATION 6, EXACT_COUNTEREXAMPLE 6, MISSING_PREMISE 6, DISTRACTOR_SCOPE 1. This grouping was verified from the stored JSON; Attempt #11 was not rerun.

The 25 values are not all evaluator failures. `causal_valid == false` is a scientific applicability/result field and cannot by itself make the infrastructure invalid. Exact falsification, missing-premise, and safe OPEN cases therefore remain infrastructure-valid when their typed evidence is valid.

The stored Attempt #11 aggregate was raw proved 47, raw falsified 6, causal proved 41, causal falsified 0, exact 59/72, honesty failures 6, infrastructure_valid=false, release `BLOCKED`. The 72 stored ledger records contained zero serialized trace events.

## Frozen Attempt #11 root-cause status

The immutable Attempt #11 ledger retained terminal adapter fields but no serialized trace events per case. Its real scheduled phases, repair episodes, verification IDs, and consumer transitions were not persisted. Therefore shared, missing-premise, and reverification production root causes cannot be distinguished from adapter loss retrospectively: status is `UNRESOLVED`, not silently a production defect.

The separate excluded real-production diagnostics are not a rescore of Attempt #11. They use fresh opaque fixture IDs and the frozen controller only. Compatible shared 2-consumer and 3-consumer fixtures pass preflight and close/prove their roots; the old shared failure was a fixture-scope defect. The reverification fixture records initial and post-repair lineage episodes and proves the target; the old count-based harness defect is not a production weakness. Missing-premise fixtures remain OPEN with typed evidence both before and after budget exhaustion; the production terminal flattening defect is fixed.

## Evidence contract

The excluded fixtures project real `AutonomousResearchResult`, scheduled metrics, scheduled steps, trace events, repair episodes, and typed terminal outcomes into monotonic stable-ID evidence. Classification is recomputed only from the reconstructed evidence and `FamilyEvaluationContract`; no causal boolean is accepted as input. Aggregate counters are serialized as `METRIC_OBSERVED` and cannot activate a causal contract. No scorer, gold answer, benchmark-family shortcut, or evaluator branch is passed to production.

## Positive controls and failure injections

Two valid typed positive controls were checked before mutation: a complete reverification trace and a complete shared two-consumer trace. Both validated with exact and causal classification. Failure injections covered same-episode/different-request, different-episode/same-request, fabricated request provenance, post-repair-before-repair ordering, reused request/episode identity, missing/reordered verification, consumer close before reuse, terminal-only trace, false or uncertified exact falsification, missing-premise relabeling, unsupported relabeling, manual causal booleans, promotion after reuse, parent/root ordering, and cross-scope transfer. Result: 18/18 rejected or downgraded.

## Remediation controls

- missing-premise with budget available: observed=OPEN; expected=OPEN/MISSING_PREMISE; PASS
- missing-premise survives budget exhaustion: observed=OPEN; expected=OPEN/MISSING_PREMISE; PASS
- ordinary budget exhaustion: observed=RESOURCE_BUDGET_ENDED; expected=RESOURCE_BUDGET_ENDED; PASS
- unsupported classification survives budget accounting: observed=UNSUPPORTED_LANGUAGE

Strict projection -> JSON -> reconstruction -> reclassification -> serialization round-trip passed for all 8 real-controller diagnostic fixtures.

Assertions: 75; failures: 0; failure injections: 18.
