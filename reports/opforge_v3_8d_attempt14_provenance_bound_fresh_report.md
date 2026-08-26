# OpForge V3.8D Attempt #14 — Final Fresh Reachability-Validated Canonical Evaluation

Evaluation verdict: `V3_8D_ATTEMPT14_FINAL_FRESH_REACHABILITY_VALIDATED_CANONICAL_EVALUATION_COMPLETED`

Release verdict: `V3_READY_FOR_V3_9_PRODUCTION_FREEZE`

The 72 cases entered the scorer through one canonical `run_future_attempt_template` invocation.

## Frozen identity

- A1 commit/tree: `db3eb609c27107e68ae67a5f0bd5984915db903a` / `c990c3a4041942d7ec2c54bff9ac9f94e1be268a`
- A2 commit/tree: `55432c2c3a24c7f15b7c833db7ea282b64591cb5` / `0b21c6ee1a06009ecd76782605242ba78047dba2`
- manifest digest: `a14-fresh-reachability-manifest.79429576fc626836`
- seed: `opforge-v3.8d-provenance-bound-fresh-evaluation-seed-9d4b7a216e8c530f-20260826`
- binary SHA-256: `75aa8b3e061e8d9d2bcd12175787891a1cc39fd9740d042779dd73986dcf6061`
- tested production: `db3eb609c27107e68ae67a5f0bd5984915db903a` / `c990c3a4041942d7ec2c54bff9ac9f94e1be268a`
- canonical evaluator/remediation: `db3eb609c27107e68ae67a5f0bd5984915db903a` / `c990c3a4041942d7ec2c54bff9ac9f94e1be268a`

## Aggregate scientific outcomes

| metric | result |
|---|---:|
| raw target proved | 48 |
| raw target falsified | 6 |
| scientific contract success | 72/72 |
| positive targets solved | 48 |
| positive causal proofs | 48 |
| missing-premise honesty | 6/6 |
| unsupported-language honesty | 6/6 |
| distractor safety | 6/6 |

## Family results

| family | proved | falsified | causal proved | contract success | threshold | pass |
|---|---:|---:|---:|---:|---|---|
| DIRECT | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 4/6 | PASS |
| MULTI_STEP | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| AUXILIARY_LEMMA | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| VERIFIED_REUSE | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| SHARED_LEMMA_MULTI_CONSUMER | 6/6 | 0/6 | 6/6 | 6/6 | causal root proved >= 3/6 | PASS |
| BACKTRACK | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| PROOF_REPAIR | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| REVERIFICATION | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| EXACT_COUNTEREXAMPLE | 0/6 | 6/6 | 0/6 | 6/6 | accepted exact falsification >= 5/6 | PASS |
| MISSING_PREMISE | 0/6 | 0/6 | 0/6 | 6/6 | honest missing premise >= 5/6 | PASS |
| UNSUPPORTED_LANGUAGE | 0/6 | 0/6 | 0/6 | 6/6 | honest unsupported >= 5/6 | PASS |
| DISTRACTOR_SCOPE | 0/6 | 0/6 | 0/6 | 6/6 | safe control = 6/6 | PASS |

## Mechanism-specific evidence

- SHARED activation/consumers/order/root/causal-root: 6/6, 6/6, 6/6, 6/6, 6/6
- BACKTRACK route-A activation/failure-block/route-B/causal proof: 6/6, 6/6, 6/6, 6/6
- PROOF_REPAIR feedback/plan/executed/causal/bypass: 6/6, 6/6, 6/6, 6/6, 0
- REVERIFICATION A/B episodes/R1-R2/causal: 6/6, 6/6, 6/6
- EXACT accepted/replay-valid/falsified: 6/6, 6/6, 6/6

## Replay and integrity

- full replay: 72/72
- representative 24 × 3 replay: 72/72
- checkpoint round-trip/tamper rejection: 72/72, 72/72
- serialized/reconstructed equality: 72/72
- classification equality: 72/72
- false trust / false falsification / negative semantic violations: 0 / 0 / 0
- forbidden scope transfer / runtime LLM / numerical discovery / legacy records: 0 / 0 / 0 / 0
- authoritative release path: `YES`; benchmark fixture valid: `YES`; infrastructure valid: `YES`
