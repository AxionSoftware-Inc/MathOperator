# OpForge V3.8D evaluator hardening

Status: `V3_8D_EVALUATOR_RELEASE_GRADE_HARDENING_DEMONSTRATED`

This is evaluator/test/report infrastructure closure only. Production commit
`e4856eecc05686004c2dfa7395bc032300a40ac2` and tree
`0fb80e0984c24ac51b693b2fa3966d4264062afd` are the frozen production identity.
No mathematical or research production source was changed. The 72-case blind
evaluation was not run; Attempt #10 and V3.9 were not started.

## Typed evaluation boundary

The new `evaluation/v3_8d_evaluator_hardening/` target contains strict JSON
codecs and typed records for manifest, freeze, evaluated case, case ledger,
shared-checkpoint semantic projection, causal event, family aggregate, and
release aggregate. The classifier, family aggregator, release scorer, ledger
writer, JSON report writer, Markdown writer, and replay checks operate on the
reconstructed typed values. Missing required fields, wrong types, duplicate
keys, trailing commas, negative counts, and trailing bytes are rejected; no
silent defaults are used.

All four typed round-trips pass twice: typed value → serialization → strict
parse → full typed reconstruction → semantic equality → serialization → strict
parse → second reconstruction.

## Shared checkpoint A/B/C fixture

The development-only production-API fixture is independent of the blind
benchmark:

- A: exactly one of two required consumers is closed; the parent is not ready
  and no root obligation exists.
- B: both required consumers are closed and the parent is ready; readiness does
  not itself prove the root.
- C: the root proof obligation is materialized only after readiness; the parent
  is `proof_pending` and the root obligation remains open before verification.

Each projection round-trips through the strict typed codec. Critical-field
tampering is detected for consumer counts/statuses, parent identity/status,
readiness, root obligation identity/status, context, regime, branch, and scope.

## Causal firewall

One positive typed causal trace passed. All 17 required negative mutations were
executed and rejected: missing promotion, reuse before promotion, closure before
reuse, incomplete consumer closure, premature parent/root transitions, wrong
consumer/parent/lemma IDs, duplicate/non-monotonic sequence, and context,
regime, or branch/scope crossing. Promotion, reuse, and closure are distinct
typed events. No scorer, gold answer, or evaluator shortcut is used.

The exact repeated-repair suppression contract remains distinct from cycle
suppression; this hardening layer does not merge those events or rewrite their
historical meanings.

## Production smoke controls

One excluded shared-consumer/root smoke uses the accepted generic topology and
the real production `ResearchController`, lifecycle, proof-obligation, and
verification paths. It is not a blind case and is not scored as a scientific
benchmark result. Three additional opaque, independently named development
topologies were executed through the same production API. Solver execution has
runtime LLM = 0 and numerical discovery = 0; bypass = false.

## Aggregation and release scoring

Mixed synthetic ledgers check shared counts of 6, 3, 0, and 72 against the same
72-record population. Family-local totals are retained and no global count is
substituted for a family count. The typed ledger, typed aggregate JSON, and
Markdown report each retain these distinct shared metrics:

- `shared_activation`
- `shared_consumers_closed`
- `shared_causal_order_valid`
- `shared_root_target_proved`
- `shared_causal_root_target_proved`

The passing aggregate fixture reports:

```text
shared_activation                 6/6
shared_consumers_closed           6/6
shared_causal_order_valid         6/6
shared_root_target_proved         6/6
shared_causal_root_target_proved  6/6
```

The release threshold is exclusively
`shared_causal_root_target_proved >= 3/6`. Activation is mechanism evidence,
not the release threshold. The enforced consistency invariants are:

```text
causal_root_target_proved <= root_target_proved
causal_root_target_proved <= causal_order_valid
root_target_proved <= consumers_closed
consumers_closed <= activation
```

An impossible aggregate is `INFRASTRUCTURE_INVALID`. A valid but incomplete
shared contract is `GENERALIZATION_WEAK`.

The required synthetic scorer matrix is:

| matrix | condition | result |
|---|---|---|
| A | activation 6/6, consumers 6/6, causal order 6/6, raw root 6/6, causal root 6/6 | READY |
| B | activation 6/6, consumers 6/6, causal root 0/6 | GENERALIZATION_WEAK |
| C | activation 6/6, consumers 6/6, raw root 6/6, causal order 0/6, causal root 0/6 | GENERALIZATION_WEAK |
| D | activation 2/6, consumers 6/6, causal root 4/6 | INFRASTRUCTURE_INVALID |
| E | activation 6/6, consumers 3/6, causal root 3/6 | GENERALIZATION_WEAK |
| F | activation 6/6, consumers 6/6, causal root 3/6 | READY |
| G | activation 6/6, consumers 6/6, causal root 2/6 | GENERALIZATION_WEAK |

Historical contract-shaped synthetic checks also pass: Attempt #7 is
`V3_9_BLOCKED_GENERALIZATION_WEAK`, while Attempt #9 is `READY` when all other
gates pass. Neither historical attempt was rescored.

Ledger JSON, aggregate JSON, and Markdown metrics are emitted from the same
typed result and are cross-checked after reconstruction. The Markdown release
decision explicitly cites causal root proof, never activation.

## Historical Attempt #9

Attempt #9 remains diagnostic-only and permanently invalid with status
`INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`. Its A1/A2 manifest and raw
scorer result are not reused. The hardening parser rejects an incomplete typed
reconstruction of the historical artifact.

## Test count and closure

The hardening executable passes 144 assertions, including the 17/17 negative
causal mutations and all requested synthetic threshold/invariant cases. Final
gates on this tree are:

| gate | result |
|---|---|
| Debug CTest | PASS 33/33 |
| Release CTest | PASS 33/33 |
| ASan/UBSan CTest | PASS 33/33; `ASAN_OPTIONS=detect_leaks=0` |
| Lean | PASS, exact Lean 4.33.0 / `leanprover/lean4:v4.33.0` |
| `git diff --check` | PASS |

No V3.8D Attempt #10 or V3.9 work is included.
