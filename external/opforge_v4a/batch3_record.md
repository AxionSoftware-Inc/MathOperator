# Batch 3 blind-evaluation preservation record

- Input fixture: `batch3_c01_c30_inputs.md`
- Case range: C01-C30
- Input SHA-256: `56bc13515feb84075f7c6aaf6c4bf54832ffe16405d40f60c781e5e3bd25414c`
- Base branch: `development/math-core-v4`
- Base commit: `a1d1afaab7e3616bf2512a3d97ae1e907fb06d45`
- Base tree: `527e9bae4321fb6401c6f129ca49be92c9f0fda1`
- V4 production source digest: `88aa4fa464da4dab7385d852c1131da48295c9b03c9ab3d62f750c9b79eb9df5`
- V4 test source digest: `9963fc4ed60cc9727e3b30bdcd9b1db3856188ee34c48fc4d4b425763a06f666`
- Binary SHA-256: `3f0b2e73765a9cada2bef716a287cd56b5d1a38ecaf60c89419bf2c906863584` (`/tmp/opforge_v4a_batch3`)
- Expected-answer artifact readable by production: `NO`
- Production changes before first Batch-3 solver invocation: `NO`

The input fixture is immutable. The binary digest is filled after compiling
the external runner and before the first solver invocation. No production
remediation is permitted after that invocation for this blind evaluation.

The first solver invocation completed with no post-run production change.
The raw per-case result is recorded in `batch3_results.md`.
