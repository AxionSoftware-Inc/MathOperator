# V4-A V3.9 compatibility boundary

This directory is the A11.1 compatibility harness. It does not copy V3.9
source into the V4 production tree and does not link `v4a/` into the frozen
baseline. Instead, the harness creates a temporary detached git worktree at
the exact `math-core-v3.9.0-hardened` commit, builds the frozen V3.9 targets,
runs them, and removes the temporary worktree.

The durable suite manifest is `suite_manifest.tsv`. It contains target names
and the frozen reference identity, but no V4 production reasoning data. The
two external evaluator targets are part of the frozen V3.9 boundary; their
evaluator-only expected data remains inside the temporary frozen worktree and
is never read by `v4a/src`.

Configure and run the boundary from the repository root:

```sh
cmake -S compatibility/v4a_v3_9 -B build-v4a-v3-9-compat
ctest --test-dir build-v4a-v3-9-compat --output-on-failure
```

The generated `v3_9_results.tsv` records the reference, commit, and PASS/FAIL
status for each target. The companion parity test captures the frozen
observed classifications and replay flags, then compares them with the V4-A
X01-X12 and hard-batch runners. A11.1 establishes the frozen baseline run;
the classification comparison is A11.2.

The `opforge_v4a_preserved_external_rerun` test independently reruns the
preserved V4-A X01-X12, Batch 2, Batch 3, hard Batch 4, A7 fresh, and Batch 5
executables. It verifies the recorded input digests, checks that each emitted
case has a result and replay flag, and scans `v4a/src` and `v4a/include` for
explicit external case/evaluator artifacts. The generated
`preserved_external_rerun.tsv` is an A11.3 result record; expected
classifications remain outside the production tree.

The `opforge_v4a_post_freeze_unseen_batch` test is the A11.4 gate. It runs the
new post-freeze batch through the V4-A executable, verifies its input digest,
and performs the evaluator-only classification comparison only after the
engine exits. The expected table is never linked into the production library.

The `opforge_v4a_leakage_isolation_scan` test is the A11.5 gate. It scans the
production source/include surface and compiled production archive for explicit
fixture IDs, evaluator artifacts, target-preload tokens, filesystem ingress,
and an external source dependency in the production library target. Generic
typed provenance APIs remain allowed because they do not load evaluator data.

The `opforge_v4a_v3_9_reference_integrity` test is the R.2 gate. It verifies
the exact original and hardened V3.9 references, their expected commits, the
V4/frozen common ancestor, required files in the frozen tree, and absence of
drift in protected V3 paths from the V4 branch base.
