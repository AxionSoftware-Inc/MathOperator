# OpForge V3.8D Attempt #6 — Postmortem

Final status: `V3_8D_ATTEMPT6_INVALID_HARNESS_DEFECT`

The fresh run used the frozen V3.8C-S production commit `83974bb2137a6301fab60e2d2d9c2ff396ab7c5f`, tree `da44ef73932f097ad707ee5b370098a63fa38c05`, seed `opforge-v3.8d-attempt6-fresh-seed-6f3a1d92-20260824`, and manifest digest `v3.8d-attempt6-fresh-causal-manifest.1bfdf7631d146fff`.

Pre-manifest validation passed: validator negative self-tests 6/6, JSON round-trip 4/4, ablation wiring 10/10, 12-family smoke, and 72/72 causal preflight. The first committed run produced 47 raw target proofs, 6 raw falsifications, 53 raw solved cases, 6/6 shared activations, 6/6 consumer closures, 0/6 shared root target proofs, 72/72 full replay, 72/72 checkpoint round-trips, and 72/72 checkpoint tamper rejections. Missing-premise honesty was 6/6 and unsupported-language honesty was 6/6. There were zero false promotions, false falsifications, negative-control violations, leakage violations, and mechanism bypasses.

The acceptance blocker is the required representative replay: `0/24` for 24 cases × 3 complete runs. This is not interpreted as nondeterministic production behavior. The comparator in the committed Attempt #6 harness builds the baseline signature at `attempt6.cpp:685` after causal classification, but compares it at `attempt6.cpp:1019–1020` with replay observations returned directly from `run_case`, before causal fields are populated. Therefore the comparator is not comparing equivalent records. This is a post-freeze evaluation/report-generation defect.

Per the Attempt #6 contract, the harness was not patched and the same manifest was not rerun. The scientific result is invalid, not a weak generalization result. V3.9 must not begin from this Attempt #6.
