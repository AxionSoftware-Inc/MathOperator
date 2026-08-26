# OpForge V3.8D Attempt #14 — Final Fresh Reachability-Validated Canonical Evaluation

Evaluation verdict: `V3_8D_ATTEMPT14_FINAL_FRESH_REACHABILITY_VALIDATED_CANONICAL_EVALUATION_COMPLETED`

Release verdict: `V3_READY_FOR_V3_9_PRODUCTION_FREEZE`

The 72 cases entered the scorer through one canonical `run_future_attempt_template` invocation.

## Frozen identity

- A1 commit/tree: `7835b97e317933191db41e07f55257b93c42a886` / `069d9978569e47695fbc7d1026698ac3261788bf`
- A2 commit/tree: `e8a358193d451c7f0f0989f68347dc603c1109b7` / `ad7249189d1958f4ac97c1cd19400a7b554fd427`
- manifest digest: `a14-fresh-reachability-manifest.6f562743c6b45e37`
- seed: `opforge-v3.8d-final-fresh-evaluation-seed-c4f7a9216d3e805b-20260826`
- binary SHA-256: `26dbdf04d41271a85b30832895f1e5264b084deaade188ad817284b2ce735549`
- tested production: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` / `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`
- canonical evaluator/remediation: `8933af6b399da80e3b7ec4ec56e8b444fa4034ba` / `b8c88d8c36d67a072fadbd304e8bdb0cef9ff222`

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
