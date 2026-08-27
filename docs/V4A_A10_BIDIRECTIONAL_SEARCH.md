# V4-A A10.2 typed bidirectional proof search

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A10.2 adds the first executing research search on top of the A10.1 bounded
state contract. It searches explicit, typed equality facts from both sides of
an equality target and joins the two frontiers only at a common canonical term.
The meeting is only a candidate route: the existing proof kernel must still
produce a certificate and pass independent replay before the result is
reported as `Found`.

## Search contract

`StrategyKind::BidirectionalProof` is a versioned, exact-evidence-only
strategy with ID `proof-bidirectional-v1`. Its executor consumes a valid
`BoundedSearchState` and records updated step and frontier-node usage.

The executor builds an undirected adjacency view from equality facts whose two
terms are both valid and have exactly the same inferred type. Malformed or
ill-typed facts are ignored as proof edges. Neighbor order is canonicalized,
so repeated runs over the same state produce the same frontier and meeting
record.

The forward root is the target's left term and the backward root is the
target's right term. Each frontier node records its direction, depth, parent
term digest, and premise label. Expansion alternates between available
frontiers and is bounded by `max_steps` and `max_frontier_nodes`. A budget
termination is returned as `BudgetEnded`, never as a proof.

## Proof/evidence boundary

The search does not synthesize truth from a graph meeting. Once a compatible
meeting is found, it calls the ordinary proof kernel with the original target
and complete context. `Found` requires both a `ProofCertificate` and a
successful `proof::replay` against that context. A meeting without such a
certificate remains `Unknown` (the legacy `Unresolved` enum spelling aliases
this state). Invalid state or a non-bidirectional strategy is rejected as
`Invalid`.

This keeps the frontier planner below the proof trust boundary and prevents
typed reachability alone from being promoted to mathematical truth. The
implementation contains no external challenge IDs, expected classifications,
or evaluator data.

## Tests and result

`v4a/tests/a10_bidirectional_search_tests.cpp` covers:

- registration and deterministic serialization of the bidirectional strategy;
- a two-edge typed chain whose frontiers meet and whose proof certificate
  independently replays;
- rejection of an ill-typed edge and isolation of an unrelated typed
  component;
- explicit `BudgetEnded` behavior without proof promotion;
- rejection of a wrong strategy contract;
- deterministic repeated meeting and certificate output.

The isolated Release test and the full V4-A Release suite passed **35/35**.
The isolated AddressSanitizer/UndefinedBehaviorSanitizer test passed **1/1**.
LeakSanitizer was not requested because the macOS runtime in this environment
does not support `detect_leaks=1`; the ASan/UBSan run completed cleanly.

## Deliberate scope boundary

This is a generic typed equality-frontier executor, not yet a general theorem
planner. It does not synthesize intermediate lemmas, construct derivation
DAGs, rewrite inside arbitrary term contexts during frontier expansion, or
choose among alternative strategies. Those are A10.3 and later tasks. No
V4-A release or V3.9 compatibility claim is implied by this milestone.
