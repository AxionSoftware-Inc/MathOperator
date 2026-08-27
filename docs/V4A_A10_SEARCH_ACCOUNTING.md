# V4-A A10.6 search budget, exhaustion, and unknown-state accounting

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A bounded bidirectional search must not collapse different reasons for not
returning a proof into one status. A10.6 gives the result envelope five
distinct terminal states:

- `Found` means a proof certificate exists and is replayable;
- `Exhausted` means the finite typed frontier was drained without a meeting;
- `BudgetEnded` means a declared step or frontier bound stopped the run;
- `Unknown` means a frontier meeting was found but the proof kernel could not
  replay a certificate;
- `Invalid` means the input state or strategy contract failed validation.

The legacy `Unresolved` enum spelling aliases `Unknown` for source
compatibility. It is not a second epistemic outcome. None of the non-`Found`
states can be promoted to proof.

## Accounting contract

`BidirectionalSearchResult` carries the declared `SearchBudget` together with
the final `SearchUsage`. `accounting_valid()` rejects invalid budgets,
out-of-budget usage, invalid results, and certificate/status mismatches:

- `Found` requires a certificate;
- every other terminal state requires no certificate;
- remaining step and frontier-node counters saturate at zero and cannot
  underflow.

The executor checks the budget before each expansion. A fully drained typed
frontier is `Exhausted`; a bound reached before that is `BudgetEnded`.
Neither state is proof, and neither is interchangeable with `Unknown`.

## Trust boundary

Typed reachability remains only a search-planning signal. A frontier meeting
is accepted as `Found` only after the ordinary proof kernel creates and
replays a certificate against the original target and context. A meeting that
cannot cross that replay boundary is explicitly `Unknown`, not a proof.

## Verification

The A10.6 regression family covers exhaustion versus budget termination,
unknown-state non-promotion, and invalid-state accounting. The full Release
CTest gate is **39/39**; the isolated ASan/UBSan accounting test is **1/1**.

This record covers bidirectional proof-search result accounting only. Broader
repeated-state, changed-evidence, and alternative-strategy scheduler tests
were added and closed in A10.7.
