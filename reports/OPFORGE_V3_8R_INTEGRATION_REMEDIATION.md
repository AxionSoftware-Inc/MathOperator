# OpForge V3.8R — Integration Remediation

## Status

`V3_8R_INTEGRATION_REMEDIATION_DEMONSTRATED`

This is a bounded development/remediation result. It is not a new blind
evaluation and it is not generalization evidence. V3.8B is the next required
scientific step; V3.9 is not started.

## Committed scope

- branch: `development/math-core-v3-8r`
- remediation commit: `406fecb4766ffc6386f96af30253f8488f431c33`
- remediation tree: `abcd4a53e10075004b0a76b70cc60aa6a9c88a70`
- parent: `eaa98f268bb24d83f221352967cf28865dd8e8ca`
- frozen pre-remediation V3.8 production commit: `214fd707e56172f19f33016ccd3eadf0ccc9c3b6`
- frozen pre-remediation V3.8 production tree: `63a1825f5b164ffeb164afd2b5c363f2bbf2de93`
- production-scope manifest: `c9b1fe6cdd6af0cc19e4ae085054775eac228377e80391777ea8915486d935ef`

The production-scope manifest is a SHA-256 over a UTF-8 manifest of sorted
tracked paths under `include/**`, `src/**`, and `CMakeLists.txt`; each line is
`sha256(blob)  path`. This definition is recorded here so the hash is
reproducible rather than being an opaque label. `.DS_Store` was pre-existing,
was not staged, and is not part of the commit.

## Historical V3.8 evidence preserved

The original V3.8 evaluation and postmortem were not edited or relabeled. They
remain the valid historical blind evaluation of the pre-remediation engine:

| outcome | historical count |
|---|---:|
| `TARGET_PROVED` | 0 |
| `TARGET_FALSIFIED` | 2 |
| `OPEN_UNRESOLVED` | 20 |
| `FRONTIER_EXHAUSTED_RELATIVE` | 0 |
| `RESOURCE_BUDGET_ENDED` | 22 |
| `UNSUPPORTED_LANGUAGE` | 4 |

The historical 48 cases are diagnostic/development inputs after remediation;
they are not called fresh or blind below.

## Remediation boundaries

### Generic relation contract

`include/opforge/research/v3/relation_contract.hpp` and
`src/research/v3/relation_contract.cpp` define the typed contract used by
production. It supports canonical built-in relations, explicitly declared
aliases, explicitly declared theory relations with usable rules, and opaque
undeclared relations. Matching is exact and deterministic. There are no
prefix hacks, V3.8 case IDs, family checks, fuzzy text matches, or arbitrary
synonym inference. An opaque undeclared relation remains open/unsupported.
The fresh development tests cover built-in, explicit alias, opaque, invalid
alias, judgment equivalence, mismatch, and serialization behavior.

### Structural result and target closure

An intermediate structural result remains open. An exact target structural
derivation is retained only when an explicit relation contract and visible
dependencies support it; it creates a proof obligation and remains open.
Only a matching open obligation, matching proof plan, target, context, and
regime can discharge the target. Wrong, stale, or mismatched evidence is
rejected. No target-as-axiom shortcut was added. The direct generator and
lifecycle tests exercise both proof-pending and accepted-closure boundaries.

### Trusted-lemma reuse

The audited defect was real: `ResearchScheduler::build_agenda` skipped a
completed trusted lemma before the separate `LEMMA_REUSE` construction path,
making valid reuse unreachable. The repair separates the lemma's own completed
verification task from availability to compatible unresolved consumers. Reuse
items are now generated per consumer, selected under the declared policy, and
recorded by the executor. Reuse removes the consumed dependency but does not
itself prove the consumer. Wrong context, regime, assumption scope, branch,
and invalidated lemmas remain blocked.

The fresh fixture uses an auxiliary lemma distinct from the final target. It
verifies one and two compatible consumers, real scheduling/execution, causal
unblocking, promotion, and every rejection firewall requested by V3.8R.

### Feedback and repair scope

`scope_id` is preserved as original verifier provenance. A controller must
explicitly project feedback into the active repair scope through the typed
`repair_scope_id`/`repair_scope_projection` field. Projection preserves the
origin and is accepted only when it equals the active policy scope. Incompatible
scopes are rejected; no parent/child relationship is inferred and no evaluator
magic string is guessed. Repeat suppression, causal cycle suppression, and
disabled-planner no-op are separate outcomes and counters.

### Verification reachability and trace

The scheduler remains lexicographic and deterministic. A verification-ready
obligation receives a bounded service rank once its deferral count reaches the
declared limit; verification is not globally prioritized and unrelated urgent
work may still precede it. The scheduler trace now records source/destination
state IDs, selected agenda item, strategy, backtrack reason, canonical progress
before/after, newly trusted IDs, target progress, scheduler iteration, and a
budget snapshot. These fields are production observability only and contain no
evaluator, gold, target-answer, or scorer data.

### Metric semantics

The evaluation counters now preserve provenance:

- `repair_noops` — repair attempts that made no action for a reason other than
  a classified duplicate;
- `repair_repeat_suppressions` — exact repeated repair action suppression;
- `repair_cycle_suppressions` — explicit cross-scope causal cycle suppression;
- `agenda_duplicate_suppressions` — agenda canonical duplicate suppression;
- `state_duplicate_suppressions` — state canonical duplicate suppression.

The legacy `duplicate_suppressions` aggregate is only the sum of the two
agenda/state duplicate counters. It no longer relabels repair no-ops.

## Fresh development regression suite

The committed `opforge_v3_8r_integration_remediation_tests` executable contains
48 scenarios and 77 executable assertions. It covers the generic relation
contract, target closure, auxiliary-lemma discovery/promotion/reuse, two
consumers, scope propagation, wrong-scope/branch rejection, invalidation,
fairness, repair activation, re-verification, trace observability,
deterministic ordering, metric distinctions, resource bounds, honest open and
unsupported outcomes, exact-falsification and stale-certificate firewalls,
numerical discovery = 0, and runtime LLM = 0.

The suite passed with:

```
V3.8R_SCENARIOS=48 ASSERTIONS=77
```

## V3.8 diagnostic replay

The existing V3.8 evaluator was rerun only as a diagnostic replay after
remediation. It was not a new blind run, and its output did not overwrite the
historical report or ledger.

| diagnostic result | count |
|---|---:|
| replay matches | 48/48 |
| checkpoint matches | 48/48 |
| checkpoint tamper rejections | 48/48 |
| false trusted promotions | 0 |
| false falsifications | 0 |
| negative-control violations | 0 |
| `TARGET_PROVED` | 0 |
| `TARGET_FALSIFIED` | 4 |
| `OPEN_UNRESOLVED` | 16 |
| `RESOURCE_BUDGET_ENDED` | 24 |
| `UNSUPPORTED_LANGUAGE` | 4 |

Diagnostic process counters are 360 scheduler decisions, 1,650 strategies
enumerated, 438 executed, 288 backtracks, 56 conjectures, 16 lemma
candidates, 4 trusted promotions, 12 reuse events, 12 verification requests,
12 feedback events, 14 repair attempts, 8 successful repairs, 0 repair no-ops,
0 repeat suppressions, 0 repair-cycle suppressions, 0 agenda duplicates, and
20 state duplicates. These numbers diagnose the repaired development stack;
they do not revise the historical V3.8 metrics.

## Firewalls and leakage audit

The production `include/opforge/research/v3` and `src/research/v3` trees have
zero V3.8 case-ID branches, `u38_` identifiers, benchmark-family checks,
expected evaluation classes, gold/scorer access, manifest-ID branches, numeric
discovery, or runtime LLM calls. The evaluator-only occurrence of case/scorer
terms remains outside the production reasoning dependency. Opaque relation
fixtures pass through the generic contract path. Structural candidates remain
distinct from theorems; rejection, numerical suspicion, open lemmas, stale
certificates, wrong context/regime/target, and branch-local knowledge do not
cross the trust boundary.

## Gates

| gate | result |
|---|---|
| Debug full CTest | PASS, 23/23 |
| Release full CTest | PASS, 23/23 |
| ASan/UBSan full CTest | PASS, 23/23; `ASAN_OPTIONS=detect_leaks=0`, LeakSanitizer not tested on this macOS gate |
| Lean | PASS, exact Lean 4.33.0 (`d8b18978322de05a8f3dba51ef03cf5461676c17`), formal CTest included |
| `git diff --check` | PASS before and after the remediation commit |

The three test suites and the formal gate were run against the same committed
source bytes; committing changed Git metadata only. No production Atlas facts,
mathematical theory, search heuristic, or benchmark fixture was added.

## Decision

`V3_8R_INTEGRATION_REMEDIATION_DEMONSTRATED` is accepted as a development
remediation result. It closes the confirmed integration defects without
weakening the permanent epistemic firewalls. A new V3.8B untouched manifest,
new case IDs, and an independent evaluation are required before any V3.9
production decision. V3.8B and V3.9 were not started in this task.
