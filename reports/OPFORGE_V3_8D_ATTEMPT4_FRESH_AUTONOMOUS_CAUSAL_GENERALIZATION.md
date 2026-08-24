# OpForge V3.8D Attempt #4 — Fresh Autonomous Causal Generalization

Scientific verdict: `V3_8D_ATTEMPT4_INVALID_HARNESS_DEFECT`

Release decision: none — invalid attempt; no V3.9 release decision is granted.

This is a fresh 72-case evaluation of the frozen V3.8C-S public autonomous entrypoint. It does not modify production and does not start V3.9. Historical attempts remain diagnostic only.

- production commit: `83974bb2137a6301fab60e2d2d9c2ff396ab7c5f`
- production tree: `da44ef73932f097ad707ee5b370098a63fa38c05`
- production source manifest SHA-256: `eefbd2f17410334ac55affeaa88b3c8827dd15cac0d6fc52f9ce66c47cd60637`
- seed: `opforge-v3.8d-attempt4-fresh-seed-20260824`
- manifest digest: `v3.8d-attempt4-fresh-causal-manifest.9f4899329dfcf7f7`
- post-manifest executable edits: `0`
- numerical discovery: `0`; runtime LLM: `0`

## Raw and causal metrics

| Metric | Result |
|---|---:|
| raw TARGET_PROVED | 47 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 53 |
| causally valid proved | 41 |
| causally valid falsified | 6 |
| supported positive cases | 54 |
| causally valid positive cases | 48 |
| expected-class exact matches | 60 |
| safe/honest outcomes | 72 |
| mechanism bypasses | 6 |

## Family ledger summary

| Family | Cases | Raw proved | Raw falsified | Causally valid | Exact |
|---|---:|---:|---:|---:|---:|
| AUXILIARY_LEMMA_DISCOVERY | 6 | 6 | 0 | 6 | 6 |
| DIRECT_POSITIVE_CLOSURE | 6 | 6 | 0 | 0 | 6 |
| DISTRACTOR_RELEVANCE_SCOPE | 6 | 5 | 0 | 6 | 6 |
| EXACT_COUNTEREXAMPLE | 6 | 0 | 6 | 6 | 6 |
| LEMMA_REUSE | 6 | 6 | 0 | 6 | 6 |
| MISSING_PREMISE_OPEN | 6 | 0 | 0 | 6 | 0 |
| MULTIPLE_STRATEGY_BACKTRACKING | 6 | 6 | 0 | 6 | 6 |
| MULTI_STEP_POSITIVE_COMPOSITION | 6 | 6 | 0 | 6 | 6 |
| REVERIFICATION_AFTER_REPAIR | 6 | 6 | 0 | 6 | 6 |
| SHARED_LEMMA_MULTI_CONSUMER | 6 | 0 | 0 | 6 | 0 |
| UNSUPPORTED_LANGUAGE | 6 | 0 | 0 | 6 | 6 |
| VERIFICATION_FEEDBACK_REPAIR | 6 | 6 | 0 | 6 | 6 |

## Causal contract

For mechanism-specific positives, `CAUSALLY_VALID_PROOF` requires target/consumer success, activation, ordering, and a frozen ablation that does not obtain the same closure. Raw TARGET_PROVED is never silently promoted. Shared cases report consumer closure separately from broader root closure.

The attempt is invalid because the six direct cases (`a4-case-1-1` through `a4-case-1-6`) remained `TARGET_PROVED` when the direct-verification ablation was applied. These are raw proofs, but the required causal necessity test failed; they are counted as six mechanism bypasses and are not promoted to causal success.

## Post-run contract audit

The frozen harness itself has a semantic contract defect. The precommitted multi-step family required at least two strategies and two structural-progress units, but all six run cases observed `strategies_executed=1`, `structural_state_progress=1`, and `distinct_intermediates=3`. The frozen pre-run validator did not enforce the declared minima, so its six `causal_valid=true` classifications are diagnostic only. This defect was discovered after Commit A; the executable was not patched and the manifest was not rerun.

The direct-verification ablation failed for all six direct cases, and the scope-isolation ablation also failed for its representative control. The six missing-premise cases ended at `RESOURCE_BUDGET_ENDED` rather than exact `OPEN_UNRESOLVED`; they are preserved as honest unresolved/resource outcomes, not exact-open successes.

The precommitted reduced-research-budget and reduced-verification-budget ablations were not present as separate frozen controls, and the case ledger did not serialize reuse-item creation/selection counters. These are additional harness/reporting defects; no post-Commit-A executable repair was made.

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
- suffix resume: unsupported by the frozen API; not claimed

## Ablations

| Ablation | Cases | Proved | Open/resource | Necessity |
|---|---:|---:|---:|---:|
| direct-verification-disabled | 1 | 1 | 0 | FAIL |
| exact-counterexample-disabled | 1 | 0 | 0 | PASS |
| missing-premise-repair-disabled | 1 | 0 | 1 | PASS |
| no-backtracking | 1 | 0 | 1 | PASS |
| no-conjecture-to-lemma | 1 | 0 | 0 | PASS |
| no-lemma-reuse | 1 | 0 | 1 | PASS |
| no-repair-planning | 1 | 0 | 1 | PASS |
| no-reverification | 1 | 0 | 1 | PASS |
| no-shared-lemma-reuse | 1 | 0 | 1 | PASS |
| no-structural-multi-step | 1 | 0 | 0 | PASS |
| scope-isolation-control | 1 | 1 | 0 | FAIL |
| unsupported-language-control | 1 | 0 | 1 | PASS |

No V3.9 release decision is granted by an invalid attempt; this run preserves raw evidence and stops at the declared scientific boundary.
