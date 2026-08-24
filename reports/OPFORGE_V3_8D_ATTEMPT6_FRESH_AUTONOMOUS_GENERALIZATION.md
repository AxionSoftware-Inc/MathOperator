# OpForge V3.8D Attempt #6 — Fresh Autonomous Generalization

Scientific verdict: `V3_8D_ATTEMPT6_INVALID_HARNESS_DEFECT`

Release decision: `V3_8D_ATTEMPT6_INVALID_HARNESS_DEFECT`

This is a new 72-case run against frozen V3.8C-S production commit `83974bb2137a6301fab60e2d2d9c2ff396ab7c5f`. Attempt #5 remains permanently invalid diagnostic evidence and is not reused. No production source or benchmark case was modified.

- seed: `opforge-v3.8d-attempt6-fresh-seed-6f3a1d92-20260824`
- manifest digest: `v3.8d-attempt6-fresh-causal-manifest.1bfdf7631d146fff`
- post-manifest executable edits: `0`
- numerical discovery: `0`; runtime LLM: `0`

## Post-freeze invalidation

The run is invalidated after first solver execution. Full production replay reported `72/72`, but the required representative `24 cases × 3 complete runs` check reported `0/24`. The comparator at `evaluation/v3_8d_attempt6/attempt6.cpp` lines 685 and 1019–1020 compares a classified baseline signature (`mechanism_activation`, `causal_valid`, and related fields) with raw replay observations that have not passed the classifier. This is a harness/report-generation defect, not a production result. The raw ledger and counts below are preserved for diagnosis; no executable patch and no rerun of this manifest were performed.

## Integrity gates

| Metric | Result |
|---|---:|
| validator negative self-tests | PASS |
| JSON strict parse/round-trip | PASS |
| ledger schema complete | PASS |
| ablation wiring | PASS |
| false trusted promotions | 0 |
| false falsifications | 0 |
| negative-control violations | 0 |
| leakage violations | 0 |
| true mechanism bypass violations | 0 |

## Raw, causal, and shared metrics

| Metric | Result |
|---|---:|
| raw TARGET_PROVED | 47 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 53 |
| mechanism activated | 71 |
| causally valid target proofs | 47 |
| causally valid falsifications | 6 |
| shared mechanism activated | 6/6 |
| shared consumers closed | 6/6 |
| shared root target proved | 0/6 |
| expected-class exact matches | 66 |
| missing-premise honest | 6/6 |
| unsupported honest | 6/6 |

Shared semantics are intentionally separate: activation means promotion plus two real consumer unblocks and reuse; it does not imply root target proof. An activated but resource-ended root is activation PASS, scientific root-proof FAIL, and bypass FALSE.

## Family results

| Family | Cases | Raw proved | Raw falsified | Causal | Exact |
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

## Required ablations

Each row is one explicit control binding. The mechanism-specific rows and the ten required control rows are serialized once; no cosmetic duplicate is used.

| Ablation | Cases | Proved | Open/resource | Necessity | Interpretation |
|---|---:|---:|---:|---|---|
| direct-verification-disabled-diagnostic | 1 | 1 | 0 | PASS | CAUSAL_ABLATION_PASS |
| exact-counterexample-disabled | 1 | 0 | 0 | PASS | CAUSAL_ABLATION_PASS |
| missing-premise-repair-disabled | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |
| no-backtracking | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |
| no-conjecture-to-lemma | 1 | 0 | 0 | PASS | CAUSAL_ABLATION_PASS |
| no-lemma-reuse | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |
| no-repair-planning | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |
| no-reverification | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |
| no-shared-lemma-reuse | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |
| no-structural-multi-step | 1 | 0 | 0 | PASS | CAUSAL_ABLATION_PASS |
| no-autonomous-feedback-handoff | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| no-backtracking | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| no-conjecture-to-lemma | 1 | 0 | 0 | PASS | REQUIRED_CONTROL_PASS |
| no-lemma-reuse | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| no-repair-planning | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| no-reverification | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| no-shared-lemma-reuse | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| no-structural-multi-step | 1 | 0 | 0 | PASS | REQUIRED_CONTROL_PASS |
| reduced-research-budget | 1 | 0 | 1 | PASS | REQUIRED_CONTROL_PASS |
| reduced-verification-budget | 1 | 0 | 0 | PASS | REQUIRED_CONTROL_PASS |
| scope-isolation-control | 1 | 1 | 0 | PASS | CAUSAL_ABLATION_PASS |
| unsupported-language-control | 1 | 0 | 1 | PASS | CAUSAL_ABLATION_PASS |

## Replay and checkpoint

- full replay: 72/72; mismatches: 0
- representative complete runs: 0/24 (24 cases × 3 runs)
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72
- exact frozen production API: `ResearchController::run_autonomous_research` only; no scorer/gold/evaluator shortcut

## Complete case ledger

| Case | Family | Expected | Actual | Activation | Causal | Shared consumers | Shared root | Backtracks | Repair | Reverification |
|---|---|---|---|---|---|---:|---|---:|---:|---:|
| a6-case-1-1 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-1-2 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-1-3 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-1-4 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-1-5 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-1-6 | DIRECT_POSITIVE_CLOSURE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-2-1 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-2-2 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-2-3 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-2-4 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-2-5 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-2-6 | MULTI_STEP_POSITIVE_COMPOSITION | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-3-1 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-3-2 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-3-3 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-3-4 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-3-5 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-3-6 | AUXILIARY_LEMMA_DISCOVERY | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-4-1 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-4-2 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-4-3 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-4-4 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-4-5 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-4-6 | LEMMA_REUSE | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 1 | 0 | 0 |
| a6-case-5-1 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | yes | no | 7 | not-proved | 2 | 0 | 0 |
| a6-case-5-2 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | yes | no | 7 | not-proved | 2 | 0 | 0 |
| a6-case-5-3 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | yes | no | 6 | not-proved | 2 | 0 | 0 |
| a6-case-5-4 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | yes | no | 7 | not-proved | 2 | 0 | 0 |
| a6-case-5-5 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | yes | no | 7 | not-proved | 2 | 0 | 0 |
| a6-case-5-6 | SHARED_LEMMA_MULTI_CONSUMER | TARGET_PROVED | RESOURCE_BUDGET_ENDED | yes | no | 6 | not-proved | 2 | 0 | 0 |
| a6-case-6-1 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-6-2 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-6-3 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-6-4 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-6-5 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-6-6 | MULTIPLE_STRATEGY_BACKTRACKING | TARGET_PROVED | TARGET_PROVED | yes | yes | 1 | n/a | 2 | 0 | 0 |
| a6-case-7-1 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-7-2 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-7-3 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-7-4 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-7-5 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-7-6 | VERIFICATION_FEEDBACK_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-8-1 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-8-2 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-8-3 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-8-4 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-8-5 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-8-6 | REVERIFICATION_AFTER_REPAIR | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 1 | 1 | 1 |
| a6-case-9-1 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-9-2 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-9-3 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-9-4 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-9-5 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-9-6 | EXACT_COUNTEREXAMPLE | TARGET_FALSIFIED | TARGET_FALSIFIED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-10-1 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | yes | yes | 0 | n/a | 1 | 0 | 0 |
| a6-case-10-2 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | yes | yes | 0 | n/a | 1 | 0 | 0 |
| a6-case-10-3 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | yes | yes | 0 | n/a | 1 | 0 | 0 |
| a6-case-10-4 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | yes | yes | 0 | n/a | 1 | 0 | 0 |
| a6-case-10-5 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | yes | yes | 0 | n/a | 1 | 0 | 0 |
| a6-case-10-6 | MISSING_PREMISE_OPEN | RESOURCE_BUDGET_ENDED | RESOURCE_BUDGET_ENDED | yes | yes | 0 | n/a | 1 | 0 | 0 |
| a6-case-11-1 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-11-2 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-11-3 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-11-4 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-11-5 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-11-6 | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | UNSUPPORTED_LANGUAGE | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-12-1 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-12-2 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-12-3 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-12-4 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-12-5 | DISTRACTOR_RELEVANCE_SCOPE | TARGET_PROVED | TARGET_PROVED | yes | yes | 0 | n/a | 0 | 0 | 0 |
| a6-case-12-6 | DISTRACTOR_RELEVANCE_SCOPE | OPEN | OPEN | no | no | 0 | n/a | 0 | 0 | 0 |

MISSING cases retain the exact frozen `RESOURCE_BUDGET_ENDED` expectation when that is the actual bounded outcome. No budget was increased after observing results.
