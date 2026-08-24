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
substituted for a family count. The scorer matrix is:

| matrix | condition | result |
|---|---|---|
| A | valid ready aggregate | READY |
| B | shared activation weak | GENERALIZATION_WEAK |
| C | direct result below threshold | BLOCKED |
| D | integrity nonzero | BLOCKED |
| E | replay mismatch | BLOCKED |
| F | false trust > 0 | BLOCKED |
| G | honesty below threshold | BLOCKED |
| H | infrastructure invalid | BLOCKED |

Ledger JSON, aggregate JSON, and Markdown metrics are emitted from the same
typed result and are cross-checked after reconstruction.

## Historical Attempt #9

Attempt #9 remains diagnostic-only and permanently invalid with status
`INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`. Its A1/A2 manifest and raw
scorer result are not reused. The hardening parser rejects an incomplete typed
reconstruction of the historical artifact.

## Test count and closure

The hardening executable passes 130 assertions, including the 17/17 negative
causal mutations. Final gates on this tree are:

| gate | result |
|---|---|
| Debug CTest | PASS 33/33 |
| Release CTest | PASS 33/33 |
| ASan/UBSan CTest | PASS 33/33; `ASAN_OPTIONS=detect_leaks=0` |
| Lean | PASS, exact Lean 4.33.0 / `leanprover/lean4:v4.33.0` |
| `git diff --check` | PASS |

No V3.8D Attempt #10 or V3.9 work is included.
