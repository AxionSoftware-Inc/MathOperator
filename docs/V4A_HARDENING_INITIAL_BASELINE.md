# V4-A hardening batch — initial blind baseline

**Purpose:** record the first run before changing the V4-A proof kernel.

**Engine reference:** frozen tag `math-core-v4.0.0-a1`

**Fresh input:** `external/opforge_v4a/hardening_v4a_inputs.md`

**Input SHA-256:** `6a42541cd4e32198ac65670b3881c2d8f9422a3f6154caadd091308415c69bb0`

## Initial observed result

The production-linked runner was executed without opening the evaluator-only
classification file. The initial result was:

| Cases | Initial result |
| --- | --- |
| K01-K05 | `PROVED`, replay-valid |
| K06-K08 | `OPEN_UNKNOWN` — unexpected for the declared equality-congruence capability |
| K09-K14 | `PROVED`, replay-valid |
| K15-K16 | `OPEN_UNKNOWN` — intentional missing/incompatible controls |
| K17 | runner-side verifier context mismatch; not an engine classification |
| K18 | `FALSIFIED`, replay-valid |

## Root-cause boundary

K06-K08 all use the same reusable pattern: a trusted equality between two
operator terms must be transported through `adjoint` and/or `inverse`. The
normalizer correctly treats these constructors as opaque algebra atoms, while
the proof rewrite closure only rewrites polynomial words. As a result, a
premise `A = B` cannot reach `A* = B*`, `A⁻¹ = B⁻¹`, or
`(A⁻¹)* = (B⁻¹)*`. This is a proof-kernel congruence gap, not a missing rule
for one challenge expression.

K17 exposed a separate test-harness issue: with no premises, the runner did
not call `ProofContext::refresh_id()` before sending the model certificate to
the verifier. The runner was corrected before the engine fix; this does not
change production semantics.

The planned remediation is a bounded, premise-directed term-congruence
closure over the complete V4-A term grammar, with type preservation and the
existing replay boundary. No case ID, expected classification, or fixture
expression will enter production reasoning.
