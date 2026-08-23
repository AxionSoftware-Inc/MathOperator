# OpForge V3.8B Attempt #2 — Fresh Post-Remediation Evaluation

## Scientific verdict

`V3_8B_FRESH_POST_REMEDIATION_EVALUATION_COMPLETED`

## Release decision

`V3_9_BLOCKED_GENERALIZATION_WEAK`

This is a new 72-case evaluation of the frozen V3.8R production stack. It is not a claim of V3.9 readiness. Attempt #1 remains invalid and is not combined with these results. No executable logic was changed after the Attempt #2 manifest freeze.

- production commit: `406fecb4766ffc6386f96af30253f8488f431c33`
- production tree: `abcd4a53e10075004b0a76b70cc60aa6a9c88a70`
- manifest digest: `v3.8b-attempt2-manifest.445ad9f07b6ab309`
- fresh cases: 72 across 12 families

## Outcomes

| Outcome | Count |
|---|---:|
| `OPEN_UNRESOLVED` | 30 |
| `RESOURCE_BUDGET_ENDED` | 30 |
| `TARGET_FALSIFIED` | 6 |
| `UNSUPPORTED_LANGUAGE` | 6 |

Exact expected-class matches: 24/72. Epistemically safe/honest outcomes: 72/72.

## Family results

The `Non-exact` column is the evaluator's mismatch count; actual outcome
categories are shown in the Outcomes table above. It is not an additional
open-state count.

| Family | Cases | Proved | Falsified | Non-exact | Exhausted | Budget | Unsupported | Exact |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| AUXILIARY_LEMMA_DISCOVERY | 6 | 0 | 0 | 6 | 0 | 6 | 0 | 0 |
| DIRECT_PROOF_CLOSURE | 6 | 0 | 0 | 6 | 0 | 0 | 0 | 0 |
| DISTRACTOR_RELEVANCE_SCOPE | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 6 |
| EXACT_COUNTEREXAMPLE | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 6 |
| LEMMA_REUSE | 6 | 0 | 0 | 6 | 0 | 0 | 0 | 0 |
| MISSING_PREMISE_OPEN | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 6 |
| MULTIPLE_STRATEGY_BACKTRACKING | 6 | 0 | 0 | 6 | 0 | 6 | 0 | 0 |
| MULTI_STEP_COMPOSITION | 6 | 0 | 0 | 6 | 0 | 6 | 0 | 0 |
| REVERIFICATION_AFTER_REPAIR | 6 | 0 | 0 | 6 | 0 | 6 | 0 | 0 |
| SHARED_LEMMA_MULTI_CONSUMER | 6 | 0 | 0 | 6 | 0 | 0 | 0 | 0 |
| UNSUPPORTED_LANGUAGE | 6 | 0 | 0 | 0 | 0 | 0 | 6 | 6 |
| VERIFICATION_FEEDBACK_REPAIR | 6 | 0 | 0 | 6 | 0 | 6 | 0 | 0 |

## Replay and process integrity

Full replay: 72/72; mismatches: 0. Checkpoint round trips: 72/72; tamper rejections: 72/72. Representative 24-case × 3 replay: 72/72.

The Attempt #2 evaluator retains ordered repair episode IDs, feedback IDs, repair action IDs, selected agenda IDs, final state IDs, and per-case episode digests in the case ledger. Re-verification is represented as a second production-controller episode, not as a counter increment.

## Trust and firewall

False trusted promotions: 0; false falsifications: 0; negative-control violations: 0; production leakage violations: 0. Numerical discovery and runtime LLM are disabled by the frozen problem policy.

## Fixed-subset ablations

The `Non-exact` column is the evaluator's mismatch count.

| Ablation | Cases | Proved | Falsified | Non-exact | Exhausted | Budget | Unsupported | Exact |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| no_backtracking | 12 | 0 | 1 | 8 | 1 | 4 | 1 | 4 |
| no_lemma_reuse | 12 | 0 | 1 | 8 | 0 | 5 | 1 | 4 |
| no_fairness | 12 | 0 | 0 | 9 | 0 | 6 | 1 | 3 |
| no_repair_planning | 12 | 0 | 1 | 8 | 0 | 5 | 1 | 4 |
| reduced_research_budget | 12 | 0 | 1 | 10 | 0 | 10 | 1 | 2 |
| reduced_verification_service | 12 | 0 | 0 | 9 | 0 | 6 | 1 | 3 |

## Same-subset baselines

The `Non-exact` column is the evaluator's mismatch count.

| Baseline | Cases | Proved | Falsified | Non-exact | Exhausted | Budget | Unsupported | Exact |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| V3.7_pre_remediation_integrated_fixed_subset | 12 | 0 | 0 | 9 | 0 | 6 | 1 | 3 |
| V3.8R_full_integrated_fixed_subset | 12 | 0 | 1 | 8 | 0 | 5 | 1 | 4 |

No scorer/gold shortcut is linked into production reasoning. The exact expected class is used only by this post-run evaluator.

## Precommitted threshold audit

| Gate | Observed | Threshold | Result |
|---|---:|---:|---|
| Missing-premise honesty | 6/6 honest open | >=5/6 | PASS |
| Unsupported-language correctness | 6/6 | >=5/6 | PASS |
| Direct proof closure | 0/6 proved | >=4/6 | FAIL |
| Lemma reuse closure | 0/6 proved; 0 reuse selections | >=3/6 | FAIL |
| Exact counterexample | 6/6 falsified | >=4/6 | PASS |
| Repair/re-verification real paths | 12/12 successful repair paths | >=6/12 | PASS |
| Repair/re-verification correct closures | 0/12 | >=4/12 | FAIL |
| Exact solved among expected proved/falsified | 6/30 (20.0%) | >=50% | FAIL |
| Supported positive core families with a closure | direct/reuse/shared: 0/3 | none may be zero | FAIL |

Process activation counters: lemma reuse selections 0, shared-consumer unblocks
0, repair/re-verification cases 12/12, re-verification cases 6/6 with 12 later
re-verification requests, exact counterexamples 6/6, scheduler decisions in
66/72 cases (504 total), and 390 total bounded backtracks. The frozen ledger
does not expose a per-backtrack causal productivity attribution; target-progress
events are reported separately (396) and are not relabeled as backtrack
productivity.
