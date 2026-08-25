# OPFORGE V3.8D release-evaluation path singularity closure

## Scope

This closure follows the permanent Attempt #12 disposition
`INVALID_POST_FREEZE_EVALUATOR_SEMANTIC_DEFECT`.  It does not execute,
rescore, or modify Attempt #12.  Its frozen artifacts remain historical
negative controls only.

No production source or public production include file changed.  The work is
limited to the V3.8D evidence/evaluation boundary, its future-attempt helper,
and tests.

## Canonical release path

`run_future_attempt_template` is the sole prospective runner API:

```
FutureAttemptCase
  -> evaluate_release_case
  -> ResearchController::run_autonomous_research
  -> ScientificEvidenceProjection from AutonomousResearchResult
  -> release evidence envelope serialization
  -> strict envelope and projection parse
  -> reconstructed evidence classification
  -> ReleaseScientificCaseRecord
  -> ReleaseScorer
```

`ReleaseScientificCaseRecord` has no public constructor and exposes no
mutable scientific or causal fields.  `ReleaseScorer` accepts only that type;
a `DevelopmentCaseRecord`, legacy runner input, hardening `CaseRecord`, or
pre-serialization projection cannot be supplied to it.

The envelope contains the split provenance identity on every case:
baseline production, remediation parent, tested implementation, tested source,
evaluation harness, and manifest.  It rejects an empty component, an
implementation/source mismatch, or a baseline identity substituted for the
tested source.

## Evidence completeness contracts

The canonical family contracts cover: DIRECT, MULTI_STEP, AUXILIARY_LEMMA,
VERIFIED_REUSE, shared 2-consumer, shared 3-consumer, BACKTRACK, PROOF_REPAIR,
REVERIFICATION, EXACT_COUNTEREXAMPLE, MISSING_PREMISE,
UNSUPPORTED_LANGUAGE, and safe distractor OPEN.

Positive causal proofs require evidence-derived activation and order.  Shared
proof requires compatible reuse, every consumer closure, parent readiness and
reenqueue, root obligation, verification, discharge, and proof.  Reverification
requires two distinct production lineage requests and episodes.  Exact
falsification requires an accepted replay-valid certificate.  Missing premise,
unsupported language, and safe scope OPEN have typed semantic terminal rules.

The development matrix runs all 13 fixtures through the same public future
template.  Causal successes carry multiple production-derived events; the
tests explicitly exercise shared root lifecycle, repair lineage, and exact
certificate evidence.

## Source guard and negative controls

The prospective template source guard rejects direct use of legacy runner
inputs/adaptation, manually assigned causal/order/root fields, hand-built
terminal evidence, and legacy hardening aggregation/scoring.  It deliberately
scans only the replacement canonical template, so immutable Attempt #11/#12
source is not rewritten.

Adversarial tests reject terminal-only causal evidence, inconsistent manual
classification, missing compatible reuse, missing root obligation/discharge,
same re-verification request/episode identity, uncertified exact falsification,
missing-premise budget relabeling, unsupported-to-OPEN relabeling, and
provenance substitution.  The terminal-only Attempt #12 ledger shape is used
only as a read-only negative control.

## Release-capable path audit

| Path | Classification | Release status |
|---|---|---|
| `evaluation/v3_8d_release_evaluation/future_attempt_template.cpp` -> `evaluate_release_case` -> `ReleaseScorer` | Canonical | KEEP: sole release-grade path |
| `evaluation/v3_8d_typed_evidence_projection` diagnostics | Development evidence tests | DEV ONLY: cannot construct a release record or call `ReleaseScorer` |
| `evaluation/v3_8d_runner_integration` | Legacy terminal adapter | LEGACY ONLY: incompatible type with `ReleaseScorer` |
| `evaluation/v3_8d_evaluator_hardening` | Legacy aggregation/hardening tests | LEGACY ONLY: incompatible type with `ReleaseScorer` |
| `evaluation/v3_8d_attempt4` through `evaluation/v3_8d_attempt12` | Historical attempts | HISTORICAL/DEPRECATED: cannot satisfy the prospective source guard or release record type |
| `evaluation/v3_8d` smoke harness | Historical development harness | DEV ONLY |

Thus there is exactly one release-grade production-result-to-release-score
path after closure.

## Verification

- Debug build: PASS.
- Debug CTest, excluding the forbidden Attempt #12 preflight: 38/38 PASS when
  configured with Lean 4.33.0.
- Release build: PASS.
- Release CTest, excluding the forbidden Attempt #12 preflight: 38/38 PASS.
- ASan/UBSan build: PASS.
- ASan/UBSan CTest, excluding the forbidden Attempt #12 preflight: 38/38 PASS
  with `ASAN_OPTIONS=halt_on_error=1` and `UBSAN_OPTIONS=halt_on_error=1`.
  macOS ASan rejects `detect_leaks=1`; no test logic was run in that rejected
  preliminary invocation, so leak detection was omitted from the valid run.
- Lean: `Lean 4.33.0`, commit `d8b18978322de05a8f3dba51ef03cf5461676c17`: PASS.
- `git diff --check`: PASS.

## Verdict

`V3_8D_RELEASE_EVALUATION_PATH_SINGULARITY_DEMONSTRATED`

May Attempt #13 be proposed? **YES.**

This report does not start Attempt #13 or V3.9.
