# V4-A hardening batch — final result record

**Status:** complete

**Branch:** `development/math-core-v4a-hardening`

**Base tag:** `math-core-v4.0.0-a1` (unchanged)

**Input:** [`hardening_v4a_inputs.md`](../external/opforge_v4a/hardening_v4a_inputs.md)

**Input SHA-256:** `6a42541cd4e32198ac65670b3881c2d8f9422a3f6154caadd091308415c69bb0`

## Blind baseline and diagnosis

The initial run against the frozen engine found K06-K08 unresolved. All
three cases had the same structural failure: equality rewriting operated on
normalized polynomial words, but `Adjoint` and `InverseCandidate` were kept
as opaque atoms. A premise `A = B` therefore could not be transported to
`A* = B*`, `A⁻¹ = B⁻¹`, or `(A⁻¹)* = (B⁻¹)*`.

K17 also exposed a runner-only context-ID initialization error. The runner
was corrected separately; no production semantics were changed by that
correction.

## Engine-level remediation

The proof kernel now builds a bounded term-congruence closure from typed,
premise-directed equality facts. Each rule uses the existing recursive typed
substitution API, so equality can flow through every current term constructor,
including nested adjoints, inverse candidates, compositions, sums, scalar
multiples, commutators, and restrictions. The closure is capped at 1024 term
states and its accepted result still requires the normal proof-certificate
replay boundary.

This is a reusable congruence mechanism, not a K06/K07/K08 rule. No case ID,
expected classification, or evaluator artifact is read by `v4a/src`.

## Final blind results

| Cases | Result | Evidence |
| --- | --- | --- |
| K01-K14 | `PROVED` | 14/14 replay-valid |
| K15-K16 | `OPEN_UNKNOWN` | intentional missing/incompatible controls |
| K17-K18 | `FALSIFIED` | 2/2 exact counterexample replays valid |
| **Total** | **14 proved, 2 falsified, 2 open** | **16/16 accepted evidence replay-valid** |

The evaluator-only comparison was run after the production-linked process
completed and passed **18/18**. The repeated runner output was byte-identical.

## Regression and safety gates

- dedicated hardening gate: **1/1 PASS**;
- new generic congruence unit test: **1/1 PASS**;
- full Release V4-A CTest: **45/45 PASS**;
- full ASan/UBSan V4-A CTest: **45/45 PASS**;
- compatibility with the frozen V3.9 reference using the hardened build:
  **9/9 PASS**;
- V3.9 outcome parity: **27/27**;
- production leakage/evaluator isolation: **PASS**.

## Remaining honest boundaries

This cycle closes the discovered proof-kernel congruence gap. It does not
remove the documented V4-A limits: bounded proof search, finite-model scope,
limited infinite counterexample families, explicit side-condition
requirements, and unsupported automatic restriction/Atlas/indexed-family
construction. Those remain explicit `OPEN`/unsupported states rather than
being guessed into proofs.
