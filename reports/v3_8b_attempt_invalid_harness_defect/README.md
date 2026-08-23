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
