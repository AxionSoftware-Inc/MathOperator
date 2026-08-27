# V4-A A10.1 bounded research-search state

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A10.1 defines the state contract that proof and model search executors
consume. It does not run a search or claim that a strategy is successful. It
makes the obligation, evidence boundary, strategy, and finite resource limits
explicit before A10.2's frontier executor.

## State contents

`research::BoundedSearchState` contains:

- a typed equality target;
- the complete `ProofContext` and its canonical context identity;
- an explicit regime ID;
- an evidence-state digest;
- a versioned `StrategyContract`;
- a `SearchBudget` for steps, models, frontier nodes, and lemmas;
- `SearchUsage` counters that must remain within that budget.

The state is valid only when the target is typed and type-consistent, the
regime and evidence digest are present, the strategy is exact-evidence-only,
and usage is within every declared bound. The state regime must also equal the
proof context regime so a certificate cannot be produced under a different
research regime. An exact finite-model strategy must declare a positive model
budget. Invalid states are rejected before an executor can spend search
budget.

## Strategy contracts

The A10.1 generic strategy registry initially exposed:

- `proof-forward-v1`;
- `proof-backward-v1`;
- `model-finite-exact-v1`;
- `model-infinite-exact-v1`.

A10.2 adds the proof-only `proof-bidirectional-v1` contract. The registry
still contains no challenge-specific strategy or expected classification.

Each contract states whether it emits a proof or counterexample and whether it
requires a model budget. No contract permits approximate evidence. The
contracts are descriptive and do not contain challenge IDs or expected
classifications.

## Scheduler boundary

`BoundedSearchState::work_identity()` maps the state to the existing
evidence-sensitive scheduler key using target, canonical context, regime,
full strategy contract, and evidence-state digest. Therefore the same
unresolved state can be suppressed, while a changed evidence digest or
strategy contract is eligible for a new attempt. Budget/usage is retained in
the research state canonical record for executor accounting.

## Test gate

`v4a/tests/a10_search_state_tests.cpp` covers deterministic strategy contracts,
typed state validation, missing evidence, over-budget usage, model-budget
requirements, scheduler identity projection, and reopening after evidence
change. The gate passed with full V4-A Release CTest **34/34** and an
AddressSanitizer/UndefinedBehaviorSanitizer isolated test **1/1**.

## Deliberate boundary

The state contract does not itself synthesize lemmas, construct derivation
DAGs, or choose alternative strategies. A10.2 performs only the bounded typed
frontier execution described in
[`V4A_A10_BIDIRECTIONAL_SEARCH.md`](V4A_A10_BIDIRECTIONAL_SEARCH.md). A valid
state is a bounded research input, not a proof or a counterexample.
