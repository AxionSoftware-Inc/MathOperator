# V4-A A11.4 post-freeze unseen blind batch

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Blind boundary

Batch 6 was authored after the A11.3 preserved-rerun gate. Its input-only
specification is
`external/opforge_v4a/batch6_post_freeze_inputs.md`; the SHA-256 digest is
`858dd7c81bf91b4a9b5ce0e0c784dda390aa9f7ae863977b56b3dcffe9a03c64`.

The production-linked runner is
`external/opforge_v4a/batch6_post_freeze_pass.cpp`. It submits typed terms,
premises, regimes, and bounded model policies to the V4-A proof, verifier,
and exact-model APIs. It does not read
`batch6_post_freeze_expected.tsv`. That file is evaluator-only and is read
only by the external comparison wrapper after the engine process completes.
No expected classification or target-specific rule was added under
`v4a/src`.

## Measured result

The engine returned:

- **8 PROVED**, all with replay-valid proof evidence;
- **3 FALSIFIED**, all with exact replay-valid counterexample evidence;
- **1 OPEN_UNKNOWN**, with no unsupported falsification claim.

Thus, **11/11 accepted results replayed successfully**, and all 12 output
records were well-formed. The evaluator-only comparison matched all 12
classifications. The one OPEN_UNKNOWN is the deliberate missing-invertibility
control; it was not promoted to proof.

## Gates

- post-freeze batch comparison CTest: **1/1 passed**;
- full compatibility CTest: **4/4 passed** (frozen suite, parity, preserved
  rerun, and post-freeze batch);
- full V4-A Release CTest: **41/41 passed**;
- fresh V4-A ASan/UBSan CTest: **41/41 passed**;
- input digest verification: **PASS**;
- production expected-answer/case-ID dependency check: **PASS**.

The raw engine record is preserved in
`external/opforge_v4a/batch6_post_freeze_results.md`. This demonstrates
transfer to a newly authored batch, but does not imply universal theorem
solving. A11.5 must still run broader leakage and evaluator-isolation scans.
