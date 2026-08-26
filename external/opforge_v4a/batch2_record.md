# Batch 2 preservation record

- Input fixture: `batch2_b01_b20_inputs.md`
- Case range: B01-B20
- Input SHA-256: `72eeb65b4a521afb447a7015fb870fe86216825ac3fbf25755d6ca6f4335f6b3`
- Base branch: `development/math-core-v4`
- Base commit: `53f47372e171cd47e4b829a2b074ed6e3fc3e45f`
- Base tree: `f25568a8a603d7d05e7ab455e68ea58d84262e07`
- Production paths checked: `v4a/src`, `v4a/include`
- Production changed after base freeze: `NO`
- Solver executed while preserving this fixture: `NO`
- Expected classifications stored with input fixture: `NO`
- Production expected-answer/case-ID dependency added: `NO`

The fixture is input-only and must be treated as immutable. Any later
encoding or evaluation artifact belongs in a separately named external file;
the input fixture and its digest must not be edited in place.

Post-preservation remediation and evaluation are recorded separately in
`batch2_baseline_results.md` and `batch2_final_results.md`; the preservation
status above refers only to the freeze event.

The post-baseline remediation changed generic V4-A proof semantics, not the
input fixture. This is why the final report records
`PRODUCTION_CHANGED_AFTER_FREEZE: YES` while the baseline report records `NO`.
