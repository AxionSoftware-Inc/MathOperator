# V4-A end-to-end external suite run

This is an engine-output report from the generic V4-A proof/model/verifier
pipeline. The runner does not read
`evaluator_only_expected_classifications.md`. No case-specific production rule
or expected-answer comparison is used.

| Case | Engine result | Evidence replay |
| --- | --- | --- |
| X01 | PROVED | valid |
| X02 | PROVED | valid |
| X03 | PROVED | valid |
| X04 | PROVED | valid |
| X05 | PROVED | valid |
| X06 | PROVED | valid |
| X07 | PROVED | valid |
| X08 | PROVED | valid |
| X09 | FALSIFIED | valid exact finite model |
| X10 | FALSIFIED | valid exact finite model |
| X11 | FALSIFIED | valid exact finite model |
| X12 | PROVED | valid; both dependent target obligations |

The run attempted no approximate numerical proof, and the engine did not read
the evaluator-only expected-classification file. This report is not itself a
production reasoning input.
