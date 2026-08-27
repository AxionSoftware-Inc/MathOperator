# V4-A external challenge boundary

This directory stores the External Blind Challenge X01-X12 as test material,
not as production reasoning data.

## Files

- `x01_x12_inputs.md` is the immutable case/input specification. It contains
  no expected answers.
- `x01_x12_inputs.sha256` records the deterministic SHA-256 digest of the
  input specification. The input file is append-only by release: changing it
  requires a new versioned file and a new digest, never an in-place edit.
- `evaluator_only_expected_classifications.md` contains evaluator-only
  acceptance classifications. It must never be read by `v4a/src` or copied
  into a production `ResearchProblem`, term, proof state, model, or scheduler
  key.
- `type_only_results.md` records the A1 encoding/type-only pass. It contains no
  theorem-proving score and no mathematical correctness result.
- `full_suite_results.md` records the current end-to-end V4-A proof/model/
  verifier run. It is an external report, not a production reasoning input.
- `batch2_b01_b20_inputs.md` preserves the input-only External Blind Challenge
  Batch 2 cases B01-B20. It contains no expected classifications.
- `batch2_b01_b20_inputs.sha256` records the deterministic digest for the
  Batch 2 input fixture.
- `batch2_record.md` records the Batch 2 freeze/base metadata and confirms
  that no solver execution or production change occurred during preservation.
- `batch2_pass.cpp` is the generic external Batch-2 runner. It does not read
  evaluator-only classifications.
- `batch2_baseline_results.md` preserves the pre-remediation raw baseline.
- `batch2_final_results.md` records the post-remediation Batch-2 results.
- `batch3_c01_c30_inputs.md` preserves the input-only Batch-3 cases C01-C30.
- `batch3_c01_c30_inputs.sha256` records the Batch-3 input digest.
- `batch3_record.md` records the frozen Batch-3 baseline metadata.
- `batch3_pass.cpp` is the frozen external Batch-3 runner.
- `batch3_results.md` records the single raw Batch-3 run and its scientific
  boundary observations. It is not an evaluator answer file.
- `a7_fresh_inputs.md` is the post-A7 fresh blind input-only batch. Its digest
  is recorded in `a7_fresh_inputs.sha256`.
- `a7_fresh_expected.tsv` is evaluator-only data and must never be read by
  `v4a/src` or the fresh-batch runner.
- `a7_fresh_batch_pass.cpp` is the generic post-A7 runner; its raw result is
  recorded in `a7_fresh_results.md`.
- `batch5_fresh_inputs.md` is the input-only post-A9.7 exact-model batch;
  `batch5_fresh_inputs.sha256` records its immutable digest.
- `batch5_fresh_expected.tsv` is evaluator-only data and must never be read by
  `v4a/src` or the fresh-batch runner.
- `batch5_fresh_pass.cpp` is the generic post-A9.7 runner; its raw result is
  recorded in `batch5_fresh_results.md`.
- `batch5_fresh_results.md` records the first and byte-identical repeated raw
  run, including exact replay status and search coverage.
- `hardening_v4a_inputs.md` is the post-freeze hardening input-only batch;
  `hardening_v4a_inputs.sha256` records its immutable digest.
- `hardening_v4a_expected.tsv` is evaluator-only data and must never be read
  by `v4a/src` or the hardening runner.
- `hardening_v4a_pass.cpp` is the generic hardening runner; its blind result
  is recorded in `../docs/V4A_HARDENING_RESULTS.md`.

## Leakage boundary

The external input and evaluator expectation files are deliberately outside
`v4a/src`. The A1 library has no filesystem access and accepts only typed
terms supplied by its caller. The type-only harness imports the input concepts
as generic operator terms and does not open the evaluator-only file. Expected
classifications are available only to a separately named future evaluator
boundary.

The hardening batch follows the same boundary. Its expected classifications
are compared only by a compatibility gate after the production-linked runner
has completed; they are never part of the runner’s proof, model, verifier, or
scheduler inputs.

Batch 2 is preserved under the same boundary. Its B01-B20 identifiers and
input statements are external fixture metadata only; production modules must
not branch on them.

The external area may mention X01-X12 because it is the acceptance fixture
boundary. Production modules must not branch on those IDs, target strings, or
expected classifications. The A1 tests below the `v4a/` build are generic
operator-algebra tests and contain no challenge IDs.

## A1 pass meaning

`ENCODED` means that the case’s operator/scalar expressions can be represented
by the A1 term grammar and every expression checked by the harness has a valid
or intentionally unresolved A1 type. This pass does not prove premises,
prove targets, score correctness, normalize expressions, construct models, or
invoke counterexample logic. `TYPE_UNSUPPORTED` is reserved for a case whose
expression vocabulary cannot be represented by A1.
