# OPFORGE V4-A post-freeze unseen blind batch 6 results

The input file and its digest were created after the A11.3 preserved-rerun
gate. The production-linked runner did not read the evaluator-only expected
classification file. The separate evaluator wrapper compared classifications
only after the engine process completed.

## Engine output

```text
CASE_ID: PF01
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: premise-directed typed rewrite closures intersect

CASE_ID: PF02
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: recursive commutation closure transported through an invertible inverse

CASE_ID: PF03
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: polynomial equality transported through a proved similarity relation

CASE_ID: PF04
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: premise-directed typed rewrite closures intersect

CASE_ID: PF05
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: recursive commutation closure transported through an invertible inverse

CASE_ID: PF06
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: typed property judgment applied: normal-idempotent-self-adjoint

CASE_ID: PF07
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: typed property judgment applied: commuting-normal-composition

CASE_ID: PF08
ENGINE_RESULT: PROVED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: typed Hilbert-space property rule applied: normal-nilpotent-zero

CASE_ID: PF09
ENGINE_RESULT: FALSIFIED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: witness-found
MODELS_CHECKED: 2
DETAIL: exact finite rational model satisfies premises and separates target

CASE_ID: PF10
ENGINE_RESULT: FALSIFIED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: witness-found
MODELS_CHECKED: 11
DETAIL: exact finite rational model satisfies premises and separates target

CASE_ID: PF11
ENGINE_RESULT: FALSIFIED
EVIDENCE_REPLAY_VALID: true
SEARCH_COVERAGE: witness-found
MODELS_CHECKED: 9
DETAIL: exact finite rational model satisfies premises and separates target

CASE_ID: PF12
ENGINE_RESULT: OPEN_UNKNOWN
EVIDENCE_REPLAY_VALID: false
SEARCH_COVERAGE: not-run
MODELS_CHECKED: 0
DETAIL: no replayable typed derivation was found within the rewrite bound
```

## Evaluator summary

- classification: **8 PROVED, 3 FALSIFIED, 1 OPEN_UNKNOWN**;
- accepted proof/counterexample evidence: **11/11 replay-valid**;
- output records: **12/12 well-formed**;
- input digest: **matched**;
- evaluator-only classification comparison: **PASS**.
