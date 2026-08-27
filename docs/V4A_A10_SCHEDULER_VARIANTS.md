# V4-A A10.7 scheduler state-variant regression

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Purpose

A scheduler must suppress only genuinely identical research work. A10.7 adds
general, case-independent coverage for the three state transitions that
matter at the research boundary:

1. an identical unresolved state is coalesced while in flight and suppressed
   after completion;
2. changed evidence creates a new work identity and reopens execution;
3. an alternative strategy creates a distinct route with its own work key.

These tests exercise the coordinator through ordinary typed research states.
They do not mention external challenge cases or expected classifications, and
they do not add a target-specific production rule.

## Results

`v4a/tests/a10_scheduler_variants_tests.cpp` verifies that:

- repeated unresolved work is not duplicated or retried without new state;
- changed top-level evidence is not coalesced with the old in-flight group;
- the old and new evidence groups complete and suppress independently;
- forward and backward proof strategies remain separate executable routes;
- alternative-strategy completion does not alter the original route’s key.

The full V4-A Release CTest gate is **40/40**. The isolated
ASan/UBSan scheduler-variant test is **1/1**.

## Boundary

This closes the in-memory scheduler-state coverage planned for A10. It does
not claim persistent worker recovery, distributed scheduling, or proof of the
mathematical target. A11.1 now starts the separate V3.9 compatibility
adapter/harness work.
