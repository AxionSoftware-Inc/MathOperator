# OpForge V3.8D Attempt #7 — Meta-Validated Fresh Autonomous Evaluation

Scientific verdict: `V3_8D_ATTEMPT7_FRESH_AUTONOMOUS_GENERALIZATION_EVALUATION_COMPLETED`

Release decision: `V3_9_BLOCKED_GENERALIZATION_WEAK`

Frozen production: `83974bb2137a6301fab60e2d2d9c2ff396ab7c5f` / `da44ef73932f097ad707ee5b370098a63fa38c05`
Seed: `opforge-v3.8d-attempt7-fresh-seed-2c8e4f71-20260824`
Manifest: `v3.8d-attempt7-fresh-causal-manifest.78aafd4f5f6773b5`
Manifest commit/tree: `5f5e284dfc3edd13cfc411ff98e89d33c29c42cc` / `c4ca4f8e198129465225d99d7d15ae8a213e2667`
Evaluation build hash: `d6a2abf7832bc456d3409c4393f7561f8fff029c71ea4eb232578419785fc7db`
Production hash: `v3.8c-s-production.eefbd2f17410334ac55affeaa88b3c8827dd15cac0d6fc52f9ce66c47cd60637`

## Meta-validation

- comparator synthetic tests: PASS
- real replay smoke: PASS (DIRECT, MULTI_STEP, REUSE, SHARED, BACKTRACK, REPAIR, REVERIFY, COUNTEREXAMPLE)
- canonical stage: `run_case -> classify_mechanism_activation -> classify_causal_validity -> normalize_record -> case_signature`
- raw/classified cross-stage comparison: rejected
- no blank freeze identity fields

## Results

| Metric | Result |
|---|---:|
| raw TARGET_PROVED | 47 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 53 |
| mechanism activated | 71 |
| causally valid proved | 47 |
| causally valid falsified | 6 |
| shared activation | 6/6 |
| shared consumers closed | 6/6 |
| shared root target proved | 0/6 |
| missing honesty | 6/6 |
| unsupported honesty | 6/6 |
| bypass violations | 0 |

Shared activation is not root proof. If activation and consumer closure are 6/6 while root proof is below 3/6, the evaluation remains valid and the release decision is `V3_9_BLOCKED_GENERALIZATION_WEAK`.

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

## Replay/checkpoint

- full replay: 72/72; mismatches: 0
- representative normalized signatures: 24/24
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72

## Required ablations

| Ablation | Cases | Proved | Blocked | Pass |
|---|---:|---:|---:|---|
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
| no-backtracking | 1 | 0 | 1 | PASS |
| no-conjecture-to-lemma | 1 | 0 | 0 | PASS |
| no-lemma-reuse | 1 | 0 | 1 | PASS |
| no-repair-planning | 1 | 0 | 1 | PASS |
| no-reverification | 1 | 0 | 1 | PASS |
| no-shared-lemma-reuse | 1 | 0 | 1 | PASS |
| no-structural-multi-step | 1 | 0 | 0 | PASS |
| reduced-research-budget | 1 | 0 | 1 | PASS |
| reduced-verification-budget | 1 | 0 | 0 | PASS |
| scope-isolation-control | 1 | 1 | 0 | PASS |
| unsupported-language-control | 1 | 0 | 1 | PASS |

Integrity: false trusted promotions=0, false falsifications=0, negative controls=0, leakage=0, numerical discovery=0, runtime LLM=0.
