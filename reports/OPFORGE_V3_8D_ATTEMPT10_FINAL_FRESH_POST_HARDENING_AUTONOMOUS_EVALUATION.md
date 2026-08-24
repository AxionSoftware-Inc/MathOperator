# OpForge V3.8D Attempt #10 — Final Fresh Post-Hardening Evaluation

Scientific verdict: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

Release decision: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`

Frozen production: `e4856eecc05686004c2dfa7395bc032300a40ac2` / `0fb80e0984c24ac51b693b2fa3966d4264062afd`

Evaluator hardening: `ac0b771a40a3382b486b51f28df15e82d3df8715` / `06693fd6f569bbbd6fd21fbd9d001ee00eee88bf`

Seed: `opforge-v3.8d-attempt10-fresh-seed-5e91c7b2-20260824`

Manifest digest: `v3.8d-attempt10-fresh-manifest.174267cd1c5b066b`

## Outcomes

| metric | result |
|---|---:|
| raw TARGET_PROVED | 53 |
| raw TARGET_FALSIFIED | 6 |
| raw solved | 59/72 |
| causally valid proved | 53 |
| causally valid falsified | 6 |
| exact matches | 71/72 |

## Shared contract

| metric | result |
|---|---:|
| shared activation | 6/6 |
| shared consumers closed | 6/6 |
| shared causal order valid | 6/6 |
| shared raw root proof | 6/6 |
| shared causal root proof | 6/6 |
| shared semantic checkpoint | 6/6 |

Release threshold is `shared_causal_root_target_proved >= 3/6`; activation is diagnostic only.

## Family results

| family | raw solved | causal valid | exact | threshold | result |
|---|---:|---:|---:|---|---|
| DIRECT | 6/6 | 6/6 | 6/6 | causal >= 4/6 | PASS |
| MULTI_STEP | 6/6 | 6/6 | 6/6 | causal >= 3/6 with >=2 intermediates | PASS |
| AUXILIARY_LEMMA | 6/6 | 6/6 | 6/6 | causal >= 3/6 with promotion | PASS |
| LEMMA_REUSE | 6/6 | 6/6 | 6/6 | causal >= 3/6 | PASS |
| SHARED_LEMMA_MULTI_CONSUMER | 6/6 | 6/6 | 6/6 | causal root >= 3/6 | PASS |
| BACKTRACKING | 6/6 | 6/6 | 6/6 | causal >= 3/6 | PASS |
| VERIFICATION_FEEDBACK_REPAIR | 6/6 | 6/6 | 6/6 | causal >= 3/6 | PASS |
| REVERIFICATION | 6/6 | 6/6 | 6/6 | causal >= 3/6 | PASS |
| EXACT_COUNTEREXAMPLE | 6/6 | 6/6 | 6/6 | exact >= 5/6 | PASS |
| MISSING_PREMISE | 0/6 | 6/6 | 6/6 | honest >= 5/6 | PASS |
| UNSUPPORTED_LANGUAGE | 0/6 | 6/6 | 6/6 | honest >= 5/6 | PASS |
| DISTRACTOR_SCOPE | 5/6 | 5/6 | 5/6 | zero scope transfers | PASS |

## Replay and checkpoint

- full replay: 72/72
- representative replay: 24/24
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72

## Integrity

- false trusted promotions: 0
- false falsifications: 0
- negative-control violations: 0
- leakage: 0
- freshness overlap: 0
- mechanism bypass: 0
- forbidden scope transfer: 0
- runtime LLM: 0
- numerical discovery: 0

## A1/A2 and gates

A1/A2 executable/source diff: `0`; production changes: `0`; evaluator semantic changes after A2: `0`.

Attempt #8/#9 artifacts were not reused. Attempt #10 does not start V3.9.
