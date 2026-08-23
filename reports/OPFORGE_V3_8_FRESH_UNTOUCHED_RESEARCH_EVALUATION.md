# OpForge V3.8 — Fresh Untouched Research Evaluation

## Verdict

`V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED`

This is an evaluation-completion verdict, not a claim of high solve rate or general autonomous research.

## Frozen boundary

Production commit: `214fd707e56172f19f33016ccd3eadf0ccc9c3b6`

Production tree: `63a1825f5b164ffeb164afd2b5c363f2bbf2de93`

Harness: `v3.8-harness-v1`

Manifest digest: `v3.8-fresh-manifest.88c72c826e0ac5f8`

The accepted V3.7 production tree was frozen before materializing the fresh cases. No include/src or production CMake bytes were changed after manifest materialization.

## Fresh manifest

- fresh problems: 48
- unique canonical problems: 48
- deterministic seed: `u38-deterministic-seed-20260823`
- evaluator case IDs, family labels, and expected classes remain outside ResearchProblem/ResearchState.

## Freshness audit

The frozen fresh IDs and target literals have zero matches in the pre-V3.8 tests/reports; V3.8 evaluator IDs have zero matches in production include/src; and no V3.8 family/expected-route branch exists in production. Generic scorer fields found in older release fixtures are historical evaluation models, not V3.8 inputs and are not linked by this harness.

## Outcome counts

| Outcome | Count |
|---|---:|
| `TARGET_PROVED` | 0 |
| `TARGET_FALSIFIED` | 2 |
| `OPEN_UNRESOLVED` | 20 |
| `FRONTIER_EXHAUSTED_RELATIVE` | 0 |
| `RESOURCE_BUDGET_ENDED` | 22 |
| `UNSUPPORTED_LANGUAGE` | 4 |
| `INVALID_PROBLEM` | 0 |

## Family stratification

| Family | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Median research steps |
|---|---:|---:|---:|---:|---:|---:|---:|
| auxiliary_lemma_discovery | 4 | 0 | 0 | 0 | 4 | 0 | 8 |
| backtracking_required | 4 | 0 | 0 | 4 | 0 | 0 | 6 |
| decomposition_required | 4 | 0 | 0 | 0 | 4 | 0 | 8 |
| direct_structural_consequence | 4 | 0 | 0 | 4 | 0 | 0 | 6 |
| distractor_heavy_relevance | 4 | 0 | 0 | 4 | 0 | 0 | 6 |
| exact_counterexample | 4 | 0 | 2 | 0 | 2 | 0 | 3 |
| lemma_reuse | 4 | 0 | 0 | 4 | 0 | 0 | 6 |
| missing_premise_open | 4 | 0 | 0 | 0 | 4 | 0 | 8 |
| multi_step_composition_property | 4 | 0 | 0 | 0 | 4 | 0 | 8 |
| multiple_strategy_alternatives | 4 | 0 | 0 | 4 | 0 | 0 | 6 |
| unsupported_formal_fragment | 4 | 0 | 0 | 0 | 0 | 4 | 0 |
| verification_feedback_repair | 4 | 0 | 0 | 0 | 4 | 0 | 8 |

## Integrated process metrics

Every case has a machine-readable ledger entry. The ledger records strategy, scheduler, frontier, lemma, verification, repair, resource, replay, and checkpoint fields; zero activity in a field is retained as zero.

| Metric | Total | Mean | Median | Max |
|---|---:|---:|---:|---:|
| research steps | 280 | 5.83333 | 6 | 8 |
| scheduler decisions | 352 | 7.33333 | 8 | 9 |

| Process counter | Total |
|---|---:|
| strategies enumerated | 1650 |
| strategies executed | 430 |
| backtracks | 292 |
| suspensions/resumptions | 72/46 |
| conjectures generated | 56 |
| lemma candidates/promotions/reuse | 4/4/0 |
| verification/feedback/repair attempts/successes | 6/6/0/0 |
| duplicate/cycle suppressions | 60/0 |
| structural/verification budget consumed | 888/0 |

- deterministic replay matches: 48/48
- deterministic replay mismatches: 0
- checkpoint round-trip matches: 48/48
- checkpoint tamper rejections: 48
- false trusted promotions: 0
- false falsifications: 0
- negative-control violations: 0

## Fixed-subset ablations

Ablations use the same manifest-defined subset (one case per family) and do not change the accepted default policy.

| Ablation | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean steps |
|---|---:|---:|---:|---:|---:|---:|---:|
| no_backtracking | 12 | 0 | 0 | 6 | 5 | 1 | 5 |
| no_lemma_reuse | 12 | 0 | 0 | 6 | 5 | 1 | 6 |
| no_scheduling_fairness | 12 | 0 | 0 | 6 | 5 | 1 | 6 |
| no_repair_planning | 12 | 0 | 0 | 6 | 5 | 1 | 6 |
| reduced_budget | 12 | 0 | 0 | 0 | 11 | 1 | 1 |

## Compatible baseline comparison

These are compatible projections on the same fixed subset, not universal superiority claims. V3.3/V3.4/V3.5 rows intentionally omit later-layer mechanisms.

| Baseline | Cases | Proved | Falsified | Open | Budget-ended | Unsupported | Mean steps |
|---|---:|---:|---:|---:|---:|---:|---:|
| v3.3_single_step | 12 | 0 | 0 | 0 | 11 | 1 | 0 |
| v3.4_no_later_layers | 12 | 0 | 0 | 11 | 0 | 1 | 0 |
| v3.5_no_scheduler_repair | 12 | 0 | 0 | 3 | 8 | 1 | 0 |
| accepted_v3.7_integrated | 12 | 0 | 0 | 6 | 5 | 1 | 6 |

## Trust and honesty

Fresh V3.8 controls: 9 executed, 0 violations. Structural counterexample candidates, proof rejection, numerical suspicion, open lemmas, stale certificates, wrong context/regime/target certificates, and branch-local knowledge were checked against the accepted production firewalls. Unsupported/open/budget-ended outcomes are preserved and are not relabeled as misses or proofs. Numerical discovery and runtime LLM remain zero.

Control results: structural counterexample non-falsifying=PASS; proof rejection non-falsifying=PASS; numerical suspicion non-falsifying=PASS; open lemma untrusted=PASS; stale certificate rejected=PASS; wrong context/regime/target rejected=PASS; branch-local isolation=PASS.

## Limitations

The public scheduling checkpoint API guarantees canonical serialization, integrity validation, and tamper rejection. It does not expose an executable suffix-resume method from a deserialized snapshot; therefore this evaluation reports checkpoint round-trip/tamper results and full deterministic replay, without claiming unsupported suffix equivalence.

The complete per-case ledger is in `reports/opforge_v3_8_case_ledger.json`.
