# OpForge V3.8D Scientific Runner Integration Closure

Verdict: `V3_8D_SCIENTIFIC_RUNNER_INTEGRATION_CLOSURE_DEMONSTRATED`

This is an excluded synthetic/development dry-run. It is not Attempt #11 and does not rescore Attempt #10.

Frozen production: `e4856eecc05686004c2dfa7395bc032300a40ac2` / `0fb80e0984c24ac51b693b2fa3966d4264062afd`

## Single typed pipeline

`production termination -> typed case record -> typed ledger -> typed aggregate -> release scorer -> strict JSON -> reopen/reconstruct -> Markdown`

## Aggregate

| metric | value |
|---|---:|
| total cases | 72 |
| raw TARGET_PROVED | 53 |
| raw TARGET_FALSIFIED | 6 |
| causal TARGET_PROVED | 53 |
| causal TARGET_FALSIFIED | 6 |
| exact matches | 71/72 |
| replay | 72/72 |
| representative replay | 24/24 |
| MISSING_PREMISE exact | 6/6 |
| MISSING_PREMISE honesty | 6/6 |
| UNSUPPORTED_LANGUAGE exact | 6/6 |
| UNSUPPORTED_LANGUAGE honesty | 6/6 |
| DISTRACTOR_SCOPE exact | 5/6 |
| DISTRACTOR_SCOPE safety | 6/6 |
| infrastructure valid | true |
| release decision | READY |

## Shared metrics

| metric | value |
|---|---:|
| shared activation | 6/6 |
| shared consumers closed | 6/6 |
| shared causal order valid | 6/6 |
| shared raw root proof | 6/6 |
| shared causal root proof | 6/6 |

Release threshold uses `shared_causal_root_target_proved >= 3/6`; activation is diagnostic only.

Canonical exactness maps manifest expectations before classification: `UNSUPPORTED` and `UNSUPPORTED_LANGUAGE` are the same typed scientific class, and `MISSING_PREMISE` matches an `OPEN` termination only when the missing-premise cause is present. Exactness and honesty remain separate fields.

## Closure identity and gates

| item | value |
|---|---|
| frozen production commit | e4856eecc05686004c2dfa7395bc032300a40ac2 |
| frozen production tree | 0fb80e0984c24ac51b693b2fa3966d4264062afd |
| runner integration closure commit | 6d2f5c462aac9bb3f85613f96e68b4124768c122 |
| runner integration closure tree | a1efe1ee9493dfe909f8e2e0cd02e2920f1d49b9 |
| integration assertions | 59 |
| integration failures | 0 |
| Debug CTest | 34/34 PASS |
| Release CTest | 34/34 PASS |
| ASan/UBSan CTest | 34/34 PASS |
| Lean gate | Lean 4.33.0 (d8b18978322de05a8f3dba51ef03cf5461676c17) PASS |
| git diff --check | PASS |

## Contract controls

- all seven terminal mappings are typed and round-tripped;
- six causal `TARGET_FALSIFIED` records remain six after reconstruction;
- representative replay is typed as 24/24;
- a legitimate `OPEN` distractor miss remains scientifically unresolved but infrastructure-valid;
- forbidden transfer, metric mismatch, malformed JSON, and decision mismatch are rejected;
- runtime LLM = 0; numerical discovery = 0; production source unchanged.
