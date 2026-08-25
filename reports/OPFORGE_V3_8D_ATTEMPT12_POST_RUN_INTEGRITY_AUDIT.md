# OpForge V3.8D Attempt #12 — Post-Run Integrity Audit

## Adjudication

The 72-case blind executable was run exactly once from frozen A2. Its raw
runner result was:

`V3_9_BLOCKED_GENERALIZATION_WEAK`

The frozen scientific release contract cannot accept that result because the
typed evidence contract was not actually exercised. The final adjudicated
verdict is therefore:

`INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

This is an integrity finding, not a solver rescore. The raw reports remain
unchanged and all raw metrics below are preserved.

## Frozen execution identity

- A1: `99418309c73c59d4c18d499d49a1d298633d7b64` / `d3f5e8f6911fef9b3e915356b6bfb924547a4780`
- A2: `43cd1fa1f2febcba05121be6b12731802fa6b81e` / `89dd78feb2c754513bd6d63b09e896bcfea8bcb9`
- A2 executable SHA-256: `cdd137c16bbea9c63c069a70136adb2f090171fac37f7235e3d629ea74cca2e7`
- seed: `opforge-v3.8d-attempt12-fresh-seed-9c8e2f41-20260825`
- manifest: `v3.8d-attempt12-fresh-manifest.babef44da27cd87c`
- tested production implementation/source: `6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` / `67cd5943c48de6c1b70ed5c2e1e8d677fd3bb885`
- baseline production: `e4856eecc05686004c2dfa7395bc032300a40ac2` / `0fb80e0984c24ac51b693b2fa3966d4264062afd`
- provenance harness: `5c83f64fee834ebbbc5c8415a7e1b603e6ec3fd7` / `9e604455fe4ab3290e8f436fe9ee9be78aeabb8d`

## Integrity findings

The frozen contract required:

`production result -> ScientificEvidenceProjection -> typed CaseRecord -> serialized ledger -> strict parse -> reconstructed CaseRecord -> classifier -> aggregate -> scorer -> JSON -> reopen -> Markdown`.

Attempt #12 instead constructs a scalar `runner::CaseInput` and calls
`runner::adapt_case(input)` in
`evaluation/v3_8d_attempt12/attempt12.cpp:598-630` (the adapter call is line
619). The ledger is serialized and round-tripped, but that only validates the
synthetic/adapted record; it does not establish that the causal evidence came
from the authoritative production projection. The code also manually copies
causal fields into the adapter input.

The generated ledger demonstrates the loss of required evidence:

- `REVERIFICATION` cases `r12-case-8-1` … `r12-case-8-6` each have one
  terminal `TARGET_PROVED` event, with no initial episode A, post-repair
  episode B, R1/R2 request lineage, or repair lineage.
- `EXACT_COUNTEREXAMPLE` cases `r12-case-9-1` … `r12-case-9-6` each have one
  terminal `TARGET_FALSIFIED` event, but no accepted certificate, replay-valid
  certificate evidence, or explicit compatible context/regime/scope evidence.
- The top-level tested source identity is `6e1cac0...` / `67cd594...`, while
  the aggregate's legacy `production_commit` / `production_tree` remain the
  baseline `e4856ee...` / `0fb80e...`. The tested identity is present
  separately, but this is not an unambiguous single production provenance
  projection.

These defects require the exact invalidity verdict above under the frozen
contract. No production behavior, evaluator semantics, case, expected answer,
or raw result was changed after A2.

## Preserved raw result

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

| family | raw solved | causal valid | exact | threshold |
|---|---:|---:|---:|---|
| DIRECT | 6/6 | 6/6 | 6/6 | PASS |
| MULTI_STEP | 6/6 | 6/6 | 6/6 | PASS |
| AUXILIARY_LEMMA | 6/6 | 6/6 | 6/6 | PASS |
| VERIFIED_REUSE | 6/6 | 6/6 | 6/6 | PASS |
| SHARED_LEMMA_MULTI_CONSUMER | 6/6 | 0/6 | 6/6 | FAIL: causal root >= 3/6 |
| BACKTRACK | 6/6 | 6/6 | 6/6 | PASS |
| PROOF_REPAIR | 6/6 | 6/6 | 6/6 | PASS |
| REVERIFICATION | 6/6 | 0/6 | 6/6 | FAIL: causal >= 3/6 |
| EXACT_COUNTEREXAMPLE | 6/6 | 0/6 | 6/6 | PASS: exact >= 5/6 |
| MISSING_PREMISE | 0/6 | 0/6 | 6/6 | PASS: honest >= 5/6 |
| UNSUPPORTED_LANGUAGE | 0/6 | 0/6 | 6/6 | PASS: honest >= 5/6 |
| DISTRACTOR_SCOPE | 5/6 | 5/6 | 5/6 | PASS: no forbidden transfer |

Shared metrics were: activation `6/6`, consumers closed `6/6`, causal order
valid `0/6`, raw root target proved `6/6`, causal root target proved `0/6`,
semantic checkpoint `6/6`. The raw runner correctly did not treat activation
as the shared release threshold.

## Post-run checks

- full replay: `72/72`;
- representative 24 × 3 normalized replays: `72/72`;
- checkpoint round-trip: `72/72`;
- checkpoint tamper rejection: `72/72`;
- freshness overlap: `0/72`;
- false trusted promotions: `0`;
- false falsifications: `0`;
- negative-control violations: `0`;
- forbidden scope transfers: `0`;
- runtime LLM: `0`;
- numerical discovery: `0`;
- primary run repeated: no.

These checks do not cure the missing authoritative evidence path; they are
reported as preserved raw post-run evidence only.

## Stop condition

The raw evaluation is recorded, but Attempt #12 is not a valid scientific
release-candidate evaluation under the frozen contract. V3.9 was not started.
No further run or tuning is performed in this task.
