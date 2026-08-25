# OpForge V3.8D Attempt #12 — Final Fresh Release-Candidate Evaluation

Scientific verdict: `V3_9_BLOCKED_GENERALIZATION_WEAK`

Release decision: `V3_9_BLOCKED_GENERALIZATION_WEAK`

This is one fresh 72-case blind evaluation through the committed
`ResearchController::run_autonomous_research` entrypoint. Attempts #1–#10,
V3.8E fixtures, and development fixtures were not reused.

## Frozen identity

- baseline production: `e4856eecc05686004c2dfa7395bc032300a40ac2` / `0fb80e0984c24ac51b693b2fa3966d4264062afd`
- remediation parent: `c97e2e2a6e2687dca40f8c82d71db384b37a49d3`
- tested production implementation: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` / `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`
- tested source: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` / `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`
- runner: `6d2f5c462aac9bb3f85613f96e68b4124768c122` / `a1efe1ee9493dfe909f8e2e0cd02e2920f1d49b9`
- evaluation/provenance harness: `5c83f64fee834ebbbc5c8415a7e1b603e6ec3fd7` / `9e604455fe4ab3290e8f436fe9ee9be78aeabb8d`
- seed: `opforge-v3.8d-attempt12-fresh-seed-9c8e2f41-20260825`
- manifest: `v3.8d-attempt12-fresh-manifest.babef44da27cd87c`
- A1: `99418309c73c59d4c18d499d49a1d298633d7b64` / `d3f5e8f6911fef9b3e915356b6bfb924547a4780`
- A2: `43cd1fa1f2febcba05121be6b12731802fa6b81e` / `89dd78feb2c754513bd6d63b09e896bcfea8bcb9`
- binary SHA-256: `cdd137c16bbea9c63c069a70136adb2f090171fac37f7235e3d629ea74cca2e7`
- Lean: Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17

## Aggregate outcomes

| metric | result |
|---|---:|
| raw TARGET_PROVED | 53 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 59/72 |
| causal TARGET_PROVED | 41 |
| causal TARGET_FALSIFIED | 0 |
| exact matches | 71/72 |
| missing-premise honesty | 6/6 |
| unsupported-language honesty | 6/6 |

## Shared contract

| metric | result |
|---|---:|
| shared activation | 6/6 |
| shared consumers closed | 6/6 |
| shared causal order valid | 0/6 |
| shared raw root target proved | 6/6 |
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
| VERIFIED_REUSE | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| SHARED_LEMMA_MULTI_CONSUMER | 6/6 | 0/6 | 6/6 | 0/6 | causal root >= 3/6 — FAIL |
| BACKTRACK | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| PROOF_REPAIR | 6/6 | 6/6 | 6/6 | 6/6 | causal >= 3/6 — PASS |
| REVERIFICATION | 6/6 | 0/6 | 6/6 | 0/6 | causal >= 3/6 — FAIL |
| EXACT_COUNTEREXAMPLE | 6/6 | 0/6 | 6/6 | 6/6 | exact >= 5/6 — PASS |
| MISSING_PREMISE | 0/6 | 0/6 | 6/6 | 6/6 | honest >= 5/6 — PASS |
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
- mechanism bypass: 19
- forbidden scope transfer: 0
- runtime LLM: 0
- numerical discovery: 0

A1→A2 executable/source diff: `0`; post-freeze semantic edits: `0`; production changes: `0`.
