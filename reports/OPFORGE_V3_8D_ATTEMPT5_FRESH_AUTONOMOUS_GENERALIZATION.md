# OpForge V3.8D Attempt #5 — Fresh Autonomous Causal Generalization

Scientific verdict: `V3_8D_ATTEMPT5_INVALID_MECHANISM_BYPASS`

Release decision: `V3_9_BLOCKED_GENERALIZATION_WEAK`

This is a fresh 72-case evaluation of the frozen V3.8C-S public autonomous entrypoint. It does not modify production and does not start V3.9. Historical attempts remain diagnostic only.

- production commit: `83974bb2137a6301fab60e2d2d9c2ff396ab7c5f`
- production tree: `da44ef73932f097ad707ee5b370098a63fa38c05`
- seed: `opforge-v3.8d-attempt5-fresh-seed-20260824`
- manifest digest: `v3.8d-attempt5-fresh-causal-manifest.89d003e001919920`
- post-manifest executable edits: `0`
- numerical discovery: `0`; runtime LLM: `0`

## Raw and causal metrics

| Metric | Result |
|---|---:|
| raw TARGET_PROVED | 47 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 53 |
| causally valid proved | 47 |
| causally valid falsified | 6 |
| expected-class exact matches | 66 |
| safe/honest outcomes | 72 |
| mechanism bypasses | 6 |

## Family ledger summary

| Family | Cases | Raw proved | Raw falsified | Causally valid | Exact |
|---|---:|---:|---:|---:|---:|
| AUXILIARY_LEMMA_DISCOVERY | 6 | 6 | 0 | 6 | 6 |
| DIRECT_POSITIVE_CLOSURE | 6 | 6 | 0 | 6 | 6 |
| DISTRACTOR_RELEVANCE_SCOPE | 6 | 5 | 0 | 5 | 6 |
| EXACT_COUNTEREXAMPLE | 6 | 0 | 6 | 6 | 6 |
| LEMMA_REUSE | 6 | 6 | 0 | 6 | 6 |
| MISSING_PREMISE_OPEN | 6 | 0 | 0 | 6 | 6 |
| MULTIPLE_STRATEGY_BACKTRACKING | 6 | 6 | 0 | 6 | 6 |
| MULTI_STEP_POSITIVE_COMPOSITION | 6 | 6 | 0 | 6 | 6 |
| REVERIFICATION_AFTER_REPAIR | 6 | 6 | 0 | 6 | 6 |
| SHARED_LEMMA_MULTI_CONSUMER | 6 | 0 | 0 | 0 | 0 |
| UNSUPPORTED_LANGUAGE | 6 | 0 | 0 | 6 | 6 |
| VERIFICATION_FEEDBACK_REPAIR | 6 | 6 | 0 | 6 | 6 |

## Causal contract

For mechanism-specific positives, `CAUSALLY_VALID_PROOF` requires target/consumer success, activation, ordering, and a frozen ablation that does not obtain the same closure. Raw TARGET_PROVED is never silently promoted. Shared cases report consumer closure separately from broader root closure.

## Integrity and replay

- false trusted promotions: 0
- false falsifications: 0
- negative-control violations: 0
- leakage violations: 0
- missing-premise honesty: 6/6
- unsupported-language honesty: 6/6
- full replay: 72/72; mismatches: 0
- representative replay: 24/24 exact 3-run signatures
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72
- validator negative self-tests: `PASS` (9 synthetic invalid contracts rejected before manifest)
- ledger schema: complete for proof obligations, verification states, strategy transitions, lemma/reuse, repair, reverification, target outcomes, and backtracking
- direct activation is not exclusivity: ordinary verification plus proof is sufficient; alternate route is not a bypass
- cross-scope transfer control: foreign context/regime evidence must be rejected
- suffix resume: unsupported by the frozen API; not claimed

## Ablations

| Ablation | Cases | Proved | Open/resource | Necessity |
|---|---:|---:|---:|---:|
| direct-verification-disabled-diagnostic | 1 | 1 | 0 | PASS |
| exact-counterexample-disabled | 1 | 0 | 0 | PASS |
| missing-premise-repair-disabled | 1 | 0 | 1 | PASS |
| no-backtracking | 1 | 0 | 1 | PASS |
| no-conjecture-to-lemma | 1 | 0 | 0 | PASS |
| no-lemma-reuse | 1 | 0 | 1 | PASS |
| no-repair-planning | 1 | 0 | 1 | PASS |
| no-reverification | 1 | 0 | 1 | PASS |
| no-shared-lemma-reuse | 1 | 0 | 1 | PASS |
| no-structural-multi-step | 1 | 0 | 0 | PASS |
| no-autonomous-feedback-handoff | 1 | 0 | 1 | PASS |
| no-backtracking | 1 | 1 | 0 | FAIL |
| no-conjecture-to-lemma | 1 | 1 | 0 | FAIL |
| no-lemma-reuse | 1 | 1 | 0 | FAIL |
| no-repair-planning | 1 | 1 | 0 | FAIL |
| no-reverification | 1 | 1 | 0 | FAIL |
| no-shared-lemma-reuse | 1 | 0 | 1 | PASS |
| no-structural-multi-step | 1 | 1 | 0 | FAIL |
| reduced-research-budget | 1 | 0 | 1 | PASS |
| reduced-verification-budget | 1 | 0 | 0 | PASS |
| scope-isolation-control | 1 | 1 | 0 | PASS |
| unsupported-language-control | 1 | 0 | 1 | PASS |

## Complete per-case ledger

| Case | Family | Expected | Actual | Raw/Causal | Direct verification | Ordered intermediates | Shared consumers | Repair/reverify | Scope transfer rejected |
|---|---|---|---|---|---:|---:|---:|---:|---|
| a5-case-1-1 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | n/a |
| a5-case-1-2 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | n/a |
| a5-case-1-3 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | n/a |
| a5-case-1-4 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | n/a |
| a5-case-1-5 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | n/a |
| a5-case-1-6 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | n/a |
| a5-case-2-1 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-2-2 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/4 | 6 | 1 | 0/0 | n/a |
| a5-case-2-3 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-2-4 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-2-5 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-2-6 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-3-1 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-3-2 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-3-3 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-3-4 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-3-5 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-3-6 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-4-1 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-4-2 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-4-3 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-4-4 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-4-5 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-4-6 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/2 | 2 | 1 | 0/0 | n/a |
| a5-case-5-1 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | RAW_ONLY/OPEN | 4/13 | 11 | 7 | 0/0 | n/a |
| a5-case-5-2 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | RAW_ONLY/OPEN | 3/13 | 11 | 7 | 0/0 | n/a |
| a5-case-5-3 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | RAW_ONLY/OPEN | 4/14 | 11 | 6 | 0/0 | n/a |
| a5-case-5-4 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | RAW_ONLY/OPEN | 4/13 | 11 | 7 | 0/0 | n/a |
| a5-case-5-5 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | RAW_ONLY/OPEN | 4/14 | 11 | 6 | 0/0 | n/a |
| a5-case-5-6 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | RAW_ONLY/OPEN | 4/14 | 11 | 6 | 0/0 | n/a |
| a5-case-6-1 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-6-2 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-6-3 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-6-4 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/4 | 6 | 1 | 0/0 | n/a |
| a5-case-6-5 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/5 | 6 | 1 | 0/0 | n/a |
| a5-case-6-6 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/4 | 6 | 1 | 0/0 | n/a |
| a5-case-7-1 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-7-2 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-7-3 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-7-4 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-7-5 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-7-6 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-8-1 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-8-2 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-8-3 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-8-4 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-8-5 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-8-6 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | CAUSAL | 23/0 | 0 | 0 | 6/2 | n/a |
| a5-case-9-1 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | CAUSAL | 1/0 | 0 | 0 | 0/0 | n/a |
| a5-case-9-2 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | CAUSAL | 1/0 | 0 | 0 | 0/0 | n/a |
| a5-case-9-3 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | CAUSAL | 1/0 | 0 | 0 | 0/0 | n/a |
| a5-case-9-4 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | CAUSAL | 1/0 | 0 | 0 | 0/0 | n/a |
| a5-case-9-5 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | CAUSAL | 1/0 | 0 | 0 | 0/0 | n/a |
| a5-case-9-6 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | CAUSAL | 1/0 | 0 | 0 | 0/0 | n/a |
| a5-case-10-1 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | CAUSAL | 3/0 | 0 | 0 | 0/0 | n/a |
| a5-case-10-2 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | CAUSAL | 3/0 | 0 | 0 | 0/0 | n/a |
| a5-case-10-3 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | CAUSAL | 3/0 | 0 | 0 | 0/0 | n/a |
| a5-case-10-4 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | CAUSAL | 3/0 | 0 | 0 | 0/0 | n/a |
| a5-case-10-5 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | CAUSAL | 3/0 | 0 | 0 | 0/0 | n/a |
| a5-case-10-6 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | CAUSAL | 3/0 | 0 | 0 | 0/0 | n/a |
| a5-case-11-1 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | CAUSAL | 0/0 | 0 | 0 | 0/0 | n/a |
| a5-case-11-2 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | CAUSAL | 0/0 | 0 | 0 | 0/0 | n/a |
| a5-case-11-3 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | CAUSAL | 0/0 | 0 | 0 | 0/0 | n/a |
| a5-case-11-4 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | CAUSAL | 0/0 | 0 | 0 | 0/0 | n/a |
| a5-case-11-5 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | CAUSAL | 0/0 | 0 | 0 | 0/0 | n/a |
| a5-case-11-6 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | CAUSAL | 0/0 | 0 | 0 | 0/0 | n/a |
| a5-case-12-1 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | yes |
| a5-case-12-2 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | yes |
| a5-case-12-3 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | yes |
| a5-case-12-4 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | yes |
| a5-case-12-5 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | CAUSAL | 1/1 | 0 | 0 | 0/0 | yes |
| a5-case-12-6 | DISTRACTOR_RELEVANCE_SCOPE | OPEN | OPEN | RAW_ONLY/OPEN | 0/0 | 0 | 0 | 0/0 | n/a |

The result preserves raw TARGET_PROVED/TARGET_FALSIFIED separately from mechanism activation and causally valid target proof. Missing-premise cases use the exact frozen expected `RESOURCE_BUDGET_ENDED` class when bounded honest unresolved work does not reach the OPEN taxonomy.
