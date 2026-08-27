# V4-A A10.3 reusable lemmas and derivation DAGs

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A10.3 adds a reusable intermediate-result layer above the proof kernel. A
lemma is not an unverified cache entry: it is a typed equality together with
its replayable proof certificate, source context, regime, theory version, and
explicit dependency IDs.

## DAG contract

`research::DerivationDag` stores immutable-by-API `LemmaNode` records keyed by
the canonical target, base-context digest, regime, theory ID, and normalized
dependency list. The same logical target and dependency set therefore maps to
one node. Re-synthesizing it returns `LemmaStatus::Reused` instead of creating
a duplicate.

`DerivationDag::synthesize` first materializes dependencies recursively, then
asks the ordinary proof kernel to prove the requested equality in that
materialized context. The certificate is independently replayed before the
node is inserted. `prove_for` materializes the selected lemma subgraph and
lets a consumer prove a new target using those replay-validated lemma facts.
Two consumers may therefore share one intermediate without copying an
untrusted derivation.

Dependencies are canonicalized and replayed in a deterministic order. Missing
nodes, cycles, invalid certificates, source-context mismatches, and
cross-regime reuse fail closed. The DAG does not permit a proof to escape the
context in which its premises were supplied.

## Trust boundary

The node layer does not assert mathematical truth on its own. Synthesis and
consumer results are accepted only after the existing proof certificate replay
against the exact materialized `ProofContext`. An unresolved target is not
inserted. A changed source context is not silently treated as equivalent, and
mixed-regime DAG content cannot replay against one base context.

No external challenge IDs, expected classifications, evaluator data, or
target-specific rules are used by the production implementation.

## Tests and result

`v4a/tests/a10_lemma_dag_tests.cpp` covers:

- one shared intermediate synthesized once and returned as `Reused` on repeat;
- two different composition consumers reusing that intermediate;
- a dependent lemma node and recursive DAG replay;
- deterministic duplicate-dependency normalization;
- unresolved and ill-typed lemma rejection without DAG insertion;
- missing dependency, changed-regime, and mixed-context fail-closed controls.

The isolated Release test and full V4-A Release suite passed **36/36**.
The isolated AddressSanitizer/UndefinedBehaviorSanitizer test passed **1/1**.

## Deliberate scope boundary

This milestone stores and replays explicitly requested lemmas; it does not yet
invent a broad lemma library, infer all useful dependency edges from arbitrary
proof traces, invalidate only affected consumers after evidence changes, or
coalesce scheduler work. Those are A10.4 and later responsibilities.
