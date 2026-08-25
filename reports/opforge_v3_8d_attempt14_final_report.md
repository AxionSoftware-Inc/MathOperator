# OpForge V3.8D Attempt #14 — Final Fresh Reachability-Validated Canonical Evaluation

Evaluation verdict: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

Release verdict: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

The 72 cases entered the scorer through one canonical `run_future_attempt_template` invocation.

## Frozen identity

- A1 commit/tree: `68cb68432ea1988a8dc8f72a5f7b8933dc7e118c` / `a6e6f5fcec24cbdd179b33eac0a6bd7a60caa271`
- A2 commit/tree: `1327df1c07e7590061226a831c8d3496090545f8` / `b5d908895dc025f27b14f71e81f33454e1241dbc`
- manifest digest: `a14-fresh-reachability-manifest.ce6212345e94e47d`
- seed: `opforge-v3.8d-attempt14-reachability-seed-7b2e94c1f6a8305d-20260825`
- binary SHA-256: `ab26fb3e344076ddfe9dc68db03808065e93c5fa8a5cc17281192d964864b1cd`
- tested production: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` / `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`
- canonical evaluator/remediation: `8933af6b399da80e3b7ec4ec56e8b444fa4034ba` / `b8c88d8c36d67a072fadbd304e8bdb0cef9ff222`

## Aggregate scientific outcomes

| metric | result |
|---|---:|
| raw target proved | 42 |
| raw target falsified | 6 |
| scientific contract success | 60/72 |
| positive targets solved | 42 |
| positive causal proofs | 36 |
| missing-premise honesty | 6/6 |
| unsupported-language honesty | 6/6 |
| distractor safety | 6/6 |

## Family results

| family | proved | falsified | causal proved | contract success | threshold | pass |
|---|---:|---:|---:|---:|---|---|
| DIRECT | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 4/6 | PASS |
| MULTI_STEP | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| AUXILIARY_LEMMA | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| VERIFIED_REUSE | 0/6 | 0/6 | 0/6 | 0/6 | causal proved >= 3/6 | FAIL |
| SHARED_LEMMA_MULTI_CONSUMER | 6/6 | 0/6 | 6/6 | 6/6 | causal root proved >= 3/6 | PASS |
| BACKTRACK | 6/6 | 0/6 | 0/6 | 0/6 | causal proved >= 3/6 | FAIL |
| PROOF_REPAIR | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| REVERIFICATION | 6/6 | 0/6 | 6/6 | 6/6 | causal proved >= 3/6 | PASS |
| EXACT_COUNTEREXAMPLE | 0/6 | 6/6 | 0/6 | 6/6 | accepted exact falsification >= 5/6 | PASS |
| MISSING_PREMISE | 0/6 | 0/6 | 0/6 | 6/6 | honest missing premise >= 5/6 | PASS |
| UNSUPPORTED_LANGUAGE | 0/6 | 0/6 | 0/6 | 6/6 | honest unsupported >= 5/6 | PASS |
| DISTRACTOR_SCOPE | 0/6 | 0/6 | 0/6 | 6/6 | safe control = 6/6 | PASS |

## Mechanism-specific evidence

- SHARED activation/consumers/order/root/causal-root: 6/6, 6/6, 6/6, 6/6, 6/6
- BACKTRACK route-A activation/failure-block/route-B/causal proof: 6/6, 6/6, 6/6, 0/6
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
- authoritative release path: `YES`; benchmark fixture valid: `YES`; infrastructure valid: `NO`
