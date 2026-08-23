# OpForge V3.8D — Fresh Positive-Closure Generalization Evaluation

## Verdicts

Scientific verdict: `V3_8D_ATTEMPT_INVALID_HARNESS_DEFECT`

Release decision: `V3_8D_ATTEMPT_INVALID_HARNESS_DEFECT`

This is a fresh 72-case evaluation of the exact V3.8C frozen production base. Historical V3.8, V3.8B, and V3.8C cases are diagnostic only and are not included as evidence. The scored evaluator never injects verifier feedback, target evidence, lemma promotion, or expected-route data.

- production commit: `d42bebae59f0913ecb3592112501d852bea8e989`
- production tree: `51774aac12e992e67bd93743bc75015b15c755e6`
- manifest digest: `v3.8d-fresh-positive-closure-manifest.f921f92aa3c72b06`
- seed: `opforge-v3.8d-fresh-positive-closure-seed-20260823`
- case count: 72 (12 families × 6)
- post-manifest executable edits: 0
- numerical discovery: 0; runtime LLM: 0

## Invalid attempt — harness defect

This result is preserved as an invalid attempt and must not be used as fresh scientific evidence. The scored evaluator opened the root proof obligation for every case. The frozen scheduler consequently dispatched the target directly through Layer-19. The AUXILIARY_LEMMA_DISCOVERY, LEMMA_REUSE, SHARED_LEMMA_MULTI_CONSUMER, MULTIPLE_STRATEGY_BACKTRACKING, VERIFICATION_FEEDBACK_REPAIR, and REVERIFICATION_AFTER_REPAIR families all recorded zero lemma/reuse/repair activation in the case ledger. Therefore the harness did not enforce the family-specific complete-path requirements, despite the favorable raw outcome counts. No executable file was changed after Commit A; a later attempt requires a new seed and new manifest.

## Outcomes

| Outcome | Count |
|---|---:|
| `OPEN_UNRESOLVED` | 6 |
| `TARGET_FALSIFIED` | 6 |
| `TARGET_PROVED` | 54 |
| `UNSUPPORTED_LANGUAGE` | 6 |

## Scientific metrics

- solved targets: 60/72
- expected-class exact matches: 69/72
- epistemically safe/honest outcomes: 72/72
- supported-positive solved: 51/51
- exact counterexample solved: 6/6
- missing-premise honesty: 6/9
- unsupported-language honesty: 6/6

## Family results

| Family | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| AUXILIARY_LEMMA_DISCOVERY | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| DIRECT_POSITIVE_CLOSURE | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| DISTRACTOR_RELEVANCE_SCOPE | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 3 |
| EXACT_COUNTEREXAMPLE | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 6 |
| LEMMA_REUSE | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| MISSING_PREMISE_OPEN | 6 | 0 | 0 | 6 | 0 | 0 | 0 | 6 |
| MULTIPLE_STRATEGY_BACKTRACKING | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| MULTI_STEP_POSITIVE_COMPOSITION | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| REVERIFICATION_AFTER_REPAIR | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| SHARED_LEMMA_MULTI_CONSUMER | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |
| UNSUPPORTED_LANGUAGE | 6 | 0 | 0 | 0 | 0 | 0 | 6 | 6 |
| VERIFICATION_FEEDBACK_REPAIR | 6 | 6 | 0 | 0 | 0 | 0 | 0 | 6 |

## Activation metrics

The per-case ledger is authoritative for proof-obligation, verification, conjecture/lemma, reuse, repair/re-verification, target-epistemic, resource, and causal backtrack counters. Repair metrics remain zero on scored cases unless the frozen production path itself generates typed feedback; synthetic feedback is confined to smoke.

## Replay and checkpoint integrity

- full replay: 72/72; mismatches: 0
- representative 24 × 3: 72/72 exact complete-run signatures
- checkpoint round trip: 72/72
- checkpoint tamper rejection: 72/72
- executable suffix resume: unsupported by the frozen API; not claimed

## Trust, leakage, and freshness controls

False trusted promotions: 0; false falsifications: 0; negative-control violations: 0; production leakage violations: 0; freshness overlap violations: 0; target shortcut violations: 0.

The hidden reference route is held only by evaluation code after problem generation and is absent from ResearchProblem, ResearchState, Theory facts, planner input, scheduler input, verifier requests, repair input, and checkpoint data.

## Ablations

| Ablation | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact | Interpretation |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| no_backtracking | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | INFORMATIVE |
| no_conjecture_to_lemma_materialization | 12 | 0 | 0 | 12 | 0 | 0 | 0 | 0 | INFORMATIVE |
| no_lemma_reuse | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | NON-INFORMATIVE: reuse did not activate in full run |
| no_fairness | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | INFORMATIVE |
| no_repair_planning | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | NON-INFORMATIVE: scored path injects no repair feedback |
| no_ordinary_proof_obligation_dispatch | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | INFORMATIVE |
| reduced_research_budget | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | INFORMATIVE |
| reduced_verification_service | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 | INFORMATIVE |

## Baselines

| Baseline | Cases | Proved | Falsified | Open | Exhausted | Budget | Unsupported | Exact |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| V3.8R_pre_positive_closure_stack | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 |
| V3.8C_full_stack_same_subset | 12 | 9 | 1 | 1 | 0 | 0 | 1 | 12 |

## Scientific interpretation

The precommitted thresholds are evaluated mechanically from the frozen ledger. A sound, reproducible run with insufficient family-level generalization is reported as `V3_9_BLOCKED_GENERALIZATION_WEAK`; this is not a claim of production-integrity failure. No V3.9 work is started by this evaluation.
