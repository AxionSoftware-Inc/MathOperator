# V4-A A9.4 sparse finite matrix model families

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Scope

A9.4 adds a deterministic `SparseBoundedEntries` matrix family beside the
existing dense entry family. Sparse generation always considers the exact
zero matrix first, then the caller’s distinct nonzero entry values, and
rejects candidates with more than the configured nonzero-entry bound.

The request policy contains:

- matrix family (`Dense` or `SparseBoundedEntries`);
- maximum nonzero entries per generated matrix;
- maximum candidates per symbol.

The candidate cap is applied independently and deterministically for each
symbol. The existing `max_models` bound remains the global model-evaluation
bound.

## Audit and trust boundary

Finite counterexample certificates now record the search policy, global bound,
and models checked, in addition to the separated declaration, assignment,
evaluation traces, and exact target values. Replay validates the policy record
and bound accounting before checking the exact witness. Repeating an
unchanged sparse request produces the same canonical certificate.

The dense policy remains the default, so existing rational model callers and
external acceptance fixtures retain their behavior. Sparse generation is a
general model family; it contains no challenge-specific symbols or answers.

## Tests and gate

`v4a/tests/a9_sparse_model_tests.cpp` covers sparse witness construction and
replay, deterministic repeated search, certificate policy accounting,
candidate-cap behavior, and dense-default compatibility.

- A9.4 isolated target: 1/1;
- complete V4-A Release CTest after registration: 29/29;
- sanitizer target: 1/1.

The next step is A9.5: exact shift, projection, nilpotent, and weighted model
families.

