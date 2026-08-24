# OpForge V3.8D Attempt #11 — Final Fresh Release-Candidate Evaluation

Scientific verdict: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

Release decision: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

This is one fresh 72-case blind evaluation through the committed
`ResearchController::run_autonomous_research` entrypoint. Attempts #1–#10,
V3.8E fixtures, and development fixtures were not reused.

## Frozen identity

- production: `e4856eecc05686004c2dfa7395bc032300a40ac2` / `0fb80e0984c24ac51b693b2fa3966d4264062afd`
- runner: `6d2f5c462aac9bb3f85613f96e68b4124768c122` / `a1efe1ee9493dfe909f8e2e0cd02e2920f1d49b9`
- evaluator: `6d2f5c462aac9bb3f85613f96e68b4124768c122` / `a1efe1ee9493dfe909f8e2e0cd02e2920f1d49b9`
- seed: `opforge-v3.8d-attempt11-fresh-seed-9c8e2f41-20260825`
- manifest: `v3.8d-attempt11-fresh-manifest.bbb280b767c1aacf`
- A1: `67198c1268202b03ab57f80b55d8a5afb94106e4` / `9cfa7ecefa8e28b50f3aed3bca4b7ec1cd3b6dd6`
- A2: `6698602afaa600de049582e64f20122b30ca9b1e` / `8a8b839175e0e2e2db411f1c7ded22d58b7fb006`
- binary SHA-256: `545e8a788addb86488eb79aa4e4420d3de25a9e45f96d038da3dcd225410ca54`
- Lean: Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17

## Aggregate outcomes

| metric | result |
|---|---:|
| raw TARGET_PROVED | 47 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 53/72 |
| causal TARGET_PROVED | 41 |
| causal TARGET_FALSIFIED | 0 |
| exact matches | 59/72 |
| missing-premise honesty | 0/6 |
| unsupported-language honesty | 6/6 |

## Shared contract

| metric | result |
|---|---:|
| shared activation | 0/6 |
| shared consumers closed | 0/6 |
| shared causal order valid | 0/6 |
| shared raw root target proved | 0/6 |
| shared causal root target proved | 0/6 |
| shared semantic checkpoint | 6/6 |

The shared release threshold is `shared_causal_root_target_proved >= 3/6`;
activation is diagnostic evidence only.

## Family results

| family | raw solved | causal valid | exact | threshold count | threshold |
|---|---:|---:|---:|---:|---|
| DIRECT | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 4/6 — PASS |
| MULTI_STEP | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| AUXILIARY_LEMMA | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| LEMMA_REUSE | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| SHARED_LEMMA_MULTI_CONSUMER | 0/6 | 0/6 | 0/6 | 0/6 | causal root >= 3/6 — FAIL |
| BACKTRACKING | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| VERIFICATION_FEEDBACK_REPAIR | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| REVERIFICATION | 6/6 | 0/6 | 6/6 | 0/6 | causal >= 3/6 — FAIL |
| EXACT_COUNTEREXAMPLE | 6/6 | 0/6 | 6/6 | 6/6 | exact >= 5/6 — PASS |
| MISSING_PREMISE | 0/6 | 0/6 | 0/6 | 0/6 | honest >= 5/6 — FAIL |
| UNSUPPORTED_LANGUAGE | 0/6 | 0/6 | 6/6 | 6/6 | honest >= 5/6 — PASS |
| DISTRACTOR_SCOPE | 5/6 | 5/6 | 5/6 | 6/6 | forbidden transfers = 0 — PASS |

## Replay and checkpoint

- full replay: 72/72
- representative 24 × 3 normalized runs: 72/72
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72

## Integrity

- false trusted promotions: 0
- false falsifications: 0
- negative-control violations: 0
- leakage: 0
- freshness overlap: 0
- mechanism bypass: 13
- forbidden scope transfer: 0
- runtime LLM: 0
- numerical discovery: 0

A1→A2 executable/source diff: `0`; post-freeze semantic edits: `0`; production changes: `0`.
