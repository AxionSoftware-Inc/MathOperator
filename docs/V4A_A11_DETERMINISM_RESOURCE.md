# V4-A A11.7 deterministic, sanitizer, and resource-bound gates

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Coverage

The dedicated regression is
`v4a/tests/a11_determinism_resource_tests.cpp`. It contains only reusable
proof/model requests, not external case IDs or evaluator classifications.
It checks that:

- repeated typed bidirectional proof searches produce the same terminal
  status, reason, usage, frontier meeting, and certificate fingerprint;
- proof step/frontier usage never exceeds the declared budget;
- repeated exact finite-model searches produce the same witness certificate;
- exact model search never checks more assignments than `max_models`;
- a bound-limited model search fails closed and remains distinct from a
  complete enumeration.

The compatibility gate
`compatibility/v4a_v3_9/run_deterministic_resource_gate.sh` runs the same
external runner twice and compares the complete stdout/stderr logs with
`cmp`. The gate is outside production reasoning and does not load evaluator
expected answers.

## Results

- dedicated A11.7 Release CTest: **1/1 passed**;
- full V4-A Release CTest: **43/43 passed**;
- full V4-A fresh ASan/UBSan CTest: **43/43 passed**;
- full V3.9 compatibility CTest: **6/6 passed**;
- external deterministic gate: **12/12 cases**, byte-identical repeated
  output;
- repeated external output SHA-256:
  `030cb9451c46b32b8a8fc54c80107f24c70165c01dd2d65184afdd53b69d79a7`.

The fresh sanitizer build also exposed four pre-existing AppleClang test
portability failures where `std::initializer_list` was queried with
`.empty()`. The helpers were changed to `size() > 0`; no production behavior
or test assertion semantics changed.

These gates establish reproducible bounded execution for the measured V4-A
scope. They do not claim unbounded theorem search or universal mathematical
completeness. A11.8 has now published the measured capability and limitation
report; the next task is R.1, the release-record review.
