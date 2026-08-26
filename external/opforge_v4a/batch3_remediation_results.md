# OPFORGE V4-A Batch 3 post-remediation evaluation

This is a post-remediation run on the separate V4 development branch. The
original blind Batch-3 input and frozen baseline report are preserved
unchanged. This report records only the later remediation result.

- BRANCH: `development/math-core-v4-remediation`
- BASELINE_COMMIT: `a1d1afaab7e3616bf2512a3d97ae1e907fb06d45`
- INPUT_FILE: `external/opforge_v4a/batch3_c01_c30_inputs.md`
- INPUT_SHA256: `56bc13515feb84075f7c6aaf6c4bf54832ffe16405d40f60c781e5e3bd25414c`
- RAW_RUN_SHA256: `968809ff6be58969a29a26060d6d9ad350ab1a5934742dabd14b652a145c4172`
- EVALUATION_MODE: `POST_REMEDIATION_BATCH3`

## Result

| Cases | Encoded | Proved | Falsified | Open | Replay-valid |
|---:|---:|---:|---:|---:|---:|
| 30 | 30 | 23 | 7 | 0 | 30 |

Proved: C01-C13, C19, C21-C28, C30.

Falsified with replay-valid exact evidence: C14-C18 and C20 by finite rational
matrices; C29 by an exact infinite unilateral-shift model. No finite model was
substituted for C29.

C02 is now represented as two typed dependent goals: invertibility of `I-BA`
and the inverse-intertwining equality. Both completed successfully without
preloading the target inverse.

## Integrity checks

- `INPUT_UNSUPPORTED`: 0
- `OPEN_UNKNOWN`: 0
- `CASE_ID_DEPENDENCY_FOUND`: NO
- `EXPECTED_ANSWER_DEPENDENCY_FOUND`: NO
- `TARGET_PRELOAD_FOUND`: NO
- `PRODUCTION_CHANGED_AFTER_EVALUATION_START`: NO

The frozen V3 baseline, frozen V3 release evidence, and original V4 blind
Batch-3 report are not modified by this remediation branch.
