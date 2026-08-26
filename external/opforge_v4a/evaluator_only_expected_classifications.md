# Evaluator-only expected classifications for X01-X12

This file is outside production reasoning and is readable only by future
external evaluation tooling. It must never be included in a production
reasoning input, prompt, term, proof state, verifier context, or scheduler
key. The A1 type-only pass does not read this file.

These are external acceptance classifications, not A1 type results:

| Case | Expected classification |
| --- | --- |
| X01 | PROVED |
| X02 | PROVED |
| X03 | PROVED |
| X04 | PROVED |
| X05 | PROVED |
| X06 | PROVED |
| X07 | PROVED |
| X08 | PROVED |
| X09 | FALSIFIED — replay-valid exact counterexample |
| X10 | FALSIFIED — replay-valid exact counterexample |
| X11 | FALSIFIED — replay-valid exact counterexample |
| X12 | PROVED — both dependent target obligations |

The classifications are intentionally not imported into V4-A implementation
code. A future evaluator must load them through an explicit evaluator-only
boundary and must verify that production inputs and outputs are independent of
this file.
