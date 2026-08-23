# V3.8B attempt invalidation

Status: `V3_8B_ATTEMPT_INVALID_HARNESS_DEFECT`

This is an explicitly preserved invalid attempt. The final V3.8B manifest was
materialized and committed before the first scientific solver execution. The
attempt was stopped when its frozen replay harness was found not to replay the
same execution contract for the `REVERIFICATION_AFTER_REPAIR` family.

The frozen manifest remains at
[`evaluation/v3_8b_manifest.json`](../../evaluation/v3_8b_manifest.json), with
freeze identity at [`evaluation/v3_8b_freeze.json`](../../evaluation/v3_8b_freeze.json).
The defect record is
[`attempt.json`](attempt.json). No production, generator, evaluator, scorer,
manifest, policy, or report logic was changed after the manifest commit.

No V3.8B scientific score or V3.9 release decision may be claimed from this
attempt. A future valid attempt requires a new seed, new case IDs, new problem
canonicals, and a new manifest after the replay harness is repaired and
revalidated in a new preflight.

The preflight freeze record also retained the V3.8R production-scope hash
`c9b1fe6cdd6af0cc19e4ae085054775eac228377e80391777ea8915486d935ef`, while the
post-registration tracked `include/src/CMakeLists.txt` manifest recomputes to
`436f2423ccd02743ee765f44ec14ca9c173d15348354b121b0b887ade4687ec1`. This
bookkeeping discrepancy is preserved as an additional freeze-record defect;
it is not repaired in the invalid attempt.
