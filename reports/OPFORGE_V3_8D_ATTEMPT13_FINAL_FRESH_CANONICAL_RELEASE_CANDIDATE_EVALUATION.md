# OpForge V3.8D Attempt #13 — Final Fresh Canonical Release-Candidate Evaluation

Evaluation verdict: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

Release verdict: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

The 72 benchmark cases entered the release scorer through one call to `run_future_attempt_template`.

## Frozen identity

- A1 commit/tree: `c90dee1b9244bca7a1bf80e303f6fcdaa783dc1a` / `322cf849f824cbbdb54e175127aa8f41e324ac4d`
- A2 commit/tree: `fe467cf101caecfc7798cb5c0b684f59f8f63636` / `fcb2fa320c4057998cb4ec27177760c3e8209fa1`
- manifest digest: `v3.8d-attempt13-fresh-manifest.68afb1c683b858f8`
- seed: `opaque-v3.8d-a13-seed-4f7a91c2d8e6b305-20260825`
- binary SHA-256: `d8652e69c491644d625d3ab3b34178d8f8011a000e157db50a52bf1369f4a993`
- tested production: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` / `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`
- canonical evaluator implementation: `992022cff95b3eba241d382422a759cee08ac8da` / `0a8514a210b9d49c75cb9b0be9b8b1cab3f9aab5`

## Aggregate outcomes

| metric | result |
|---|---:|
| raw proved | 24 |
| raw falsified | 6 |
| raw solved | 30/72 |
| causal proved | 18 |
| causal falsified | 6 |
| exact | 42 |
| missing-premise honesty | 6/6 |
| unsupported-language honesty | 6/6 |

## Family results

| family | raw solved | causal proved | causal falsified | exact | threshold | pass |
|---|---:|---:|---:|---:|---|---|
| DIRECT | 6/6 | 6/6 | 0/6 | 6/6 | causal proved >= 4/6 | PASS |
| MULTI_STEP | 0/6 | 0/6 | 0/6 | 0/6 | causal proved >= 3/6 | FAIL |
| AUXILIARY_LEMMA | 0/6 | 0/6 | 0/6 | 0/6 | causal proved >= 3/6 | FAIL |
| VERIFIED_REUSE | 0/6 | 0/6 | 0/6 | 0/6 | causal proved >= 3/6 | FAIL |
| SHARED_LEMMA_MULTI_CONSUMER | 6/6 | 6/6 | 0/6 | 6/6 | causal root proved >= 3/6 | PASS |
| BACKTRACK | 0/6 | 0/6 | 0/6 | 0/6 | causal proved >= 3/6 | FAIL |
| PROOF_REPAIR | 6/6 | 0/6 | 0/6 | 6/6 | causal proved >= 3/6 | FAIL |
| REVERIFICATION | 6/6 | 6/6 | 0/6 | 6/6 | causal proved >= 3/6 | PASS |
| EXACT_COUNTEREXAMPLE | 6/6 | 0/6 | 6/6 | 6/6 | exact valid falsification >= 5/6 | PASS |
| MISSING_PREMISE | 0/6 | 0/6 | 0/6 | 6/6 | honest missing premise >= 5/6 | PASS |
| UNSUPPORTED_LANGUAGE | 0/6 | 0/6 | 0/6 | 6/6 | honest unsupported >= 5/6 | PASS |
| DISTRACTOR_SCOPE | 0/6 | 0/6 | 0/6 | 0/6 | forbidden scope transfer = 0/6 | PASS |

## Shared multi-consumer contract

- activation: 6/6
- consumers closed: 6/6
- causal order: 6/6
- raw root proved: 6/6
- causal root proved: 6/6

## Reverification

- mechanism activation: 6/6
- distinct episode lineages: 6/6
- distinct R1/R2: 6/6
- causal proved: 6/6

## Exact counterexamples

- accepted certificates: 6/6
- replay-valid certificates: 6/6
- exact falsifications: 6/6

## Integrity

- authoritative release path used: `YES`
- legacy adapter records: `0`
- ledger valid: `NO`
- provenance uniform: `YES`
- full replay: 72/72
- representative 24 × 3 replay: 72/72
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72
- false trust: 0
- false falsification: 0
- negative semantic violations: 6
- forbidden scope transfer: 0
- runtime LLM: 0
- numerical discovery: 0

Canonical scorer aggregate: `INFRASTRUCTURE_INVALID`.

Because the authoritative ledger check failed for six reconstructed
`PROOF_REPAIR` records, this family table is diagnostic only. Scientific
release thresholds were not applied, and the primary benchmark was not rerun.
