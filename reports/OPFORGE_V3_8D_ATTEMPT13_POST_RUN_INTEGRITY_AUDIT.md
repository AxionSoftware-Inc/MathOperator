# Attempt #13 post-run integrity audit

- primary run count: `1`
- authoritative release path used: `YES`
- legacy adapter records: `0`
- ledger valid: `NO`
- provenance uniform: `YES`
- full replay: 72/72
- representative replay: 72/72
- checkpoint round-trip: 72/72
- checkpoint tamper rejection: 72/72
- serialized/reconstructed equality: 72/72
- classification equality: 72/72

Final infrastructure adjudication: `INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`.

The authoritative ledger contained 66 valid reconstructed release records and
6 invalid records. The six invalid records are the `PROOF_REPAIR` cases; each
reconstructed projection is a production `TARGET_PROVED` result with exact
evidence present, but the causal contract classification is `causal_valid=false`
and `bypass_detected=true`. The release-path validator therefore rejected those
records instead of admitting them as scientific misses. Per the Attempt #13
contract, scientific release gates were not applied and no failed case was
rerun or tuned.
