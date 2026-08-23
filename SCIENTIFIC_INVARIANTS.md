# OpForge scientific invariants

These are non-negotiable repository invariants. A feature that violates one of
them is not an improvement until the violation is explicitly resolved and the
baseline is re-audited.

## 1. Epistemic invariants

The engine must distinguish these states:

1. `OBSERVATION` — a pattern or measurement was seen in supplied data;
2. `CANDIDATE` — a structurally valid construction was generated;
3. `CONJECTURE` — a closed proposition with explicit variables and validity
   regime was formed;
4. `STRUCTURAL_DERIVATION` — a rule-based derivation exists, but is not a
   symbolic/formal proof;
5. `NUMERICAL_SUPPORT` — a fixed proposition passed a declared numerical test
   suite;
6. `SYMBOLIC_VERIFIED` — a replayable symbolic derivation discharged the
   configured obligations;
7. `FORMAL_VERIFIED` — a trusted formal checker accepted a certificate;
8. `FALSIFIED` — a valid counterexample or failed trusted proof obligation
   refuted the declared proposition;
9. `UNRESOLVED` — evidence is insufficient or a required decision is unknown.

The system must never silently upgrade one state into a stronger state. In
particular:

- a structural pattern is not a conjecture or theorem;
- numerical support is not symbolic or formal verification;
- absence from the Atlas is not novelty;
- a passing test is not proof; and
- an unresolved obligation is not discharged by a confidence score.

## 2. Discovery invariants

- Numerical computation does not generate, rank, select, or promote open-
  discovery candidates.
- Unrestricted arbitrary linear combinations are disabled in open discovery.
  Goal-directed linear combinations require a typed goal and explicit
  justification.
- Benchmark targets, expected operators/compositions, family names, benchmark
  IDs, and scorer state are not visible to blind discovery.
- A deterministic rerun proves reproducibility only. It does not count as an
  independent mathematical derivation.
- Discovery uses a frozen theory/Atlas snapshot. It may not mutate the Atlas
  during a search run.
- A MISS is an acceptable scientific result and must not be converted into a
  pass by a target-specific heuristic.

## 3. Semantic invariants

- Heterogeneous relation kinds do not collapse into equality.
- Analogy, correspondence, implication, approximation, metadata similarity,
  and endpoint-family similarity do not become equality rewrites automatically.
- Equality closure accepts only correctly typed equality judgments with
  compatible context/regime and permitted provenance.
- Contradiction requires compatible types and proven overlapping contexts/
  validity regimes, plus an actual incompatible proposition or trusted
  inequality. Different conclusions alone are not a contradiction.
- `unsupported != false`.
- `not_run != failed`.
- `unresolved != rejected`.
- A missing proof obligation remains visible in every derived result.
- Assumptions may be strengthened in a child context, but they may not be
  silently dropped or weakened without an entailment/conversion proof.

## 4. Search invariants

Search reports must distinguish:

```text
EXHAUSTED_RELATIVE_SPACE
BUDGET_ENDED
TRUNCATED_BY_POLICY
INCOMPLETE_UNKNOWN
UNSUPPORTED_FRAGMENT
FAILED
```

Completeness may be claimed only relative to an explicitly recorded contract:

- grammar `G`;
- search depth and cost bounds `D`;
- resources `R`;
- equivalence theory `E`;
- Theory/Atlas version `Σ`;
- context and validity regime `Γ,R`; and
- allowed rule set `T`.

Lossless reductions and heuristic reductions must be separately counted and
provenance-recorded. A heuristic top-N frontier cannot be reported as an
exhausted search space.

## 5. Provenance and independence invariants

- Every result records source facts, rules, theory version, representation
  version, checker/backend version, and relevant seeds.
- Candidate IDs and canonical forms are reproducible under a frozen contract.
- Provenance overlap is measured before using the word “independent.”
- Different paths through the same premises and rule family are not independent
  evidence.
- Repeated deterministic benchmark outputs are labeled deterministic, not
  independently rediscovered.

## 6. Numerical invariants

Numerics may be used only after the proposition, regime, test generator,
executor version, tolerance, precision, and boundary policy are fixed.

Permitted labels include:

- `NUMERICALLY_FALSIFIED_ON_CASE`;
- `NOT_FALSIFIED_ON_TEST_SUITE`;
- `NUMERICALLY_CONSISTENT_ON_TEST_SUITE`;
- `SPECIAL_CASE_NUMERIC_SUPPORT`; and
- `VALIDATED_NUMERIC_RESULT` for a bounded validated numerical argument.

None of these is silently promoted to a general formal theorem.

## 7. Layer-gate invariant

A layer cannot advance if it silently breaks a demonstrated older capability.
Every gate must preserve:

- target-blind benchmark behavior;
- negative-control behavior;
- semantic equality boundary;
- unsupported/not-run status semantics;
- deterministic counts and candidate identifiers under the frozen contract;
- no numerical discovery; and
- no unrestricted open-search linear combinations.

## 8. V3 research-process invariants

V3 preserves the V1/V2 invariants and adds explicit research-state rules:

- a generated conjecture is never a theorem by construction;
- structural usefulness, novelty, utility, truth, and formal proof remain
  separate statuses;
- a failed strategy records scoped negative knowledge and never proves a whole
  strategy family impossible;
- exact repeated state + strategy + assumptions may be suppressed, but
  unrelated attempts remain admissible;
- verification feedback may expose only safe diagnostics and never target,
  gold, scorer, expected-proof, or answer data;
- proposed definitions/rules/operators cannot silently enter the trusted core;
- research traces and state identities are deterministic and replayable; and
- capability, regression, and evaluation-contract gates are all required for
  every future V3 layer.

## 9. V3.1 lifecycle invariants

- validation distinguishes `VALID`, `INVALID`, `UNSUPPORTED`, and `UNKNOWN`;
- initialization is deterministic and materializes the root problem, goal,
  trusted references, forbidden assumptions, open obligations, provenance, and
  resource view;
- `SOLVED_STRUCTURALLY` is not `PROVED`;
- proof rejection is not falsification, while an exact counterexample may
  falsify;
- only evidence-bearing, non-invalidated trusted routes may accept a derived
  lemma;
- dependency invalidation preserves history and does not affect unrelated
  goals;
- replay re-executes typed commands and rejects tampered sequence or state
  identities;
- `ResourceBudgetEnded` is distinct from relative search exhaustion; and
- `ResultBundle` contains no target, gold, scorer, numeric, or runtime-LLM
  channel.

The V3.1 implementation and 20-check evidence are in
[reports/OPFORGE_V3_1_RESEARCH_LIFECYCLE.md](reports/OPFORGE_V3_1_RESEARCH_LIFECYCLE.md).

## 10. V3.2 generation invariants

- a generated conjecture is never a theorem by construction;
- direct target/active-goal copies are rejected as non-novel;
- conjecture identity depends on statement, Context, and Regime, not order,
  labels, scorer, or scheduling;
- novelty is bounded structural novelty, never literature novelty;
- utility is independent from truth and uses only visible structural signals;
- missing premises yield OPEN/UNKNOWN/no-candidate outcomes, never fabricated
  trusted facts;
- analogy, approximation, correspondence, partial facts, and numeric evidence
  cannot enter equality closure or trusted generation premises;
- every retained nontrivial candidate exposes dependencies and a proof
  obligation;
- generation materialization never enters `accepted_derived_lemmas`; and
- pre-verification candidate identity is captured before any optional verifier.

The V3.2 report and machine output are:
[reports/OPFORGE_V3_2_CONJECTURE_GENERATION.md](reports/OPFORGE_V3_2_CONJECTURE_GENERATION.md)
and [reports/opforge_v3_2_conjecture_generation.json](reports/opforge_v3_2_conjecture_generation.json).

## 11. V3.3 strategy-selection invariants

- planner, selector, and executor are separate deterministic stages;
- preconditions are explicit `VALID`, `OPEN`, `UNSUPPORTED`, or `INVALID`;
- normal selection admits only `VALID` candidates and records the full
  lexicographic decision key;
- canonical strategy ID is only the final deterministic tie-break, and tied
  top candidates may be retained as `TOP_EQUIVALENT_STRATEGIES`;
- strategy choice receives visible state/policy/candidate data only, never
  target, gold, scorer, expected strategy, or benchmark-family data;
- exact FailureMemory suppression is scoped to strategy, assumptions, and
  mathematical state context; a changed state does not suppress the family;
- `BUDGET_ENDED` is never relabeled as `SEARCH_EXHAUSTED_RELATIVE`;
- generated conjectures and construction artifacts never auto-enter trusted
  knowledge;
- strategy-attempt resource accounting has one lifecycle owner and cannot be
  double-counted through failure recording; and
- V3.3 invokes neither numerical discovery, runtime LLM, nor a formal verifier.

The V3.3 evidence is in
[reports/OPFORGE_V3_3_STRATEGY_SELECTION.md](reports/OPFORGE_V3_3_STRATEGY_SELECTION.md)
and [reports/opforge_v3_3_strategy_selection.json](reports/opforge_v3_3_strategy_selection.json).

## 12. V3.4 bounded research-control invariants

- research steps, frontier states, alternatives, backtracks, depth, structural
  work, goals, obligations, and conjectures have explicit finite bounds;
- frontier ordering is deterministic and uses canonical structural IDs, never
  floating-point opaque scores or display names;
- a checkpoint is resumed by copying state, never by destructive undo;
- failed branches cannot inject conjectures, obligations, termination, or
  failure-local assumptions into sibling branches;
- exact FailureMemory identity blocks only the exact scoped state/strategy/
  assumption repeat; a materially changed state remains eligible;
- `SEARCH_EXHAUSTED_RELATIVE` on one branch is a recoverable control outcome,
  not global mathematical exhaustion;
- `DUPLICATE_STATE` and `CYCLE_DETECTED` retain evidence and prevent repeated
  branch work;
- explicit progress dimensions are recorded; no hidden scalar progress score
  determines epistemic status;
- structural counterexample artifacts are candidates only; falsification
  requires a replay-valid Layer-19 exact certificate linked to the same
  target, context, and validity regime;
- generated conjectures remain generated/open and never auto-enter trusted
  lemmas; and
- V3.4 performs no numerical discovery, runtime LLM call, verifier-guided
  switching, proof repair, physics, or scorer/target access.

The fresh 40-logical-scenario/67-assertion suite and aggregate metrics are recorded in
[reports/OPFORGE_V3_4_RESEARCH_BACKTRACKING.md](reports/OPFORGE_V3_4_RESEARCH_BACKTRACKING.md)
and [reports/opforge_v3_4_research_backtracking.json](reports/opforge_v3_4_research_backtracking.json).

## 13. V3.5 bounded lemma lifecycle and reuse invariants

- generated, open, structurally supported, verified, trusted-derived,
  invalidated, falsified, and unsupported lemma states remain distinct;
- lemma identity is mathematical content plus Context, ValidityRegime,
  assumption scope, and branch scope, never benchmark/scorer/provenance data;
- only replay-valid Layer-19 exact certificates, replay-valid Layer-25 formal
  certificates, or the existing explicit trusted structural route can promote;
- numerical support, approximation, correspondence, analogy, unresolved/open
  structural facts, rejected proof evidence, branch success, and rediscovery
  never create trusted knowledge;
- trusted visibility is scope-aware and is exposed to later planner/generator
  steps only through the normal `available_trusted` boundary;
- required dependencies must be trusted before promotion; invalidation walks the
  dependency graph transitively and preserves stale consumer history;
- branch-local lemmas do not leak to sibling scopes, while independent trusted
  lemmas may remain branch-independent;
- structural counterexample artifacts cannot falsify; exact falsification still
  requires a matching replay-valid certificate;
- V3.5 is finite and deterministic, with explicit budget and relative
  exhaustion outcomes, no runtime LLM, no numeric discovery, no proof repair,
  and no verifier-feedback strategy selection.

The 30-label/82-assertion fresh suite and final gates are recorded in
[reports/OPFORGE_V3_5_MULTI_STAGE_LEMMA_REUSE.md](reports/OPFORGE_V3_5_MULTI_STAGE_LEMMA_REUSE.md)
and [reports/opforge_v3_5_multi_stage_lemma_reuse.json](reports/opforge_v3_5_multi_stage_lemma_reuse.json).

## 14. V3.6 bounded scheduling invariants

- agenda readiness distinguishes READY, blocked, open, unsupported, suspended,
  completed, and invalidated; blocked work is never silently treated as false;
- scheduling uses an exposed structured deterministic key, never a learned,
  probabilistic, numerical, scorer, gold, or runtime-LLM signal;
- readiness is rebuilt from production `ResearchState`, `ResearchFrontier`, and
  `LemmaRepository`, so trusted knowledge can causally unblock suspended work;
- fairness only promotes already-READY work and cannot bypass safety or trust
  preconditions;
- branch-local lemmas do not cross incompatible Context/Regime/assumption/
  branch scopes, while compatible branch-independent trusted lemmas may be
  reused by multiple goals;
- verification output affects only later scheduler iterations;
- local branch exhaustion, global resource end, stall, and open/relative
  exhaustion remain distinct outcomes;
- checkpoint tampering is rejected, and replay reproduces agenda IDs,
  decisions, transitions, state, resource counts, and episode digest;
- structural candidates are not theorems, verifier rejection is not
  falsification, numerical suspicion is not an exact counterexample, and
  generated/open lemmas never auto-promote to trusted knowledge;
- V3.6 remains bounded, deterministic, and free of runtime LLM, numerical
  discovery, proof repair, verifier-feedback rewriting, physics, and V3.7.

The 32-label/44-assertion fresh suite and full gates are recorded in
[reports/OPFORGE_V3_6_RESEARCH_SCHEDULING.md](reports/OPFORGE_V3_6_RESEARCH_SCHEDULING.md)
and [reports/opforge_v3_6_research_scheduling.json](reports/opforge_v3_6_research_scheduling.json).

## 15. V3.7 safe verification feedback invariants

- verifier output is projected into typed, intentionally lossy feedback; free-
  form evaluator/scorer/expected-answer fields cannot enter production feedback;
- feedback is recorded after the scheduling decision that produced the work;
  only a later agenda rebuild may plan or select repair;
- missing premises and generated repair obligations remain untrusted;
- proof rejection, type mismatch, unsupported fragment, timeout, and backend
  unavailability are not exact falsification;
- exact falsification requires the existing context/regime/request/certificate
  replay compatibility route;
- finite repair budgets, repeat suppression, explicit suspension, visible
  dependency resume, and checkpoint integrity are mandatory;
- unrelated READY work remains schedulable while repair work is blocked or
  suspended; and
- V3.7 repair state remains deterministic, target-blind, numerical-free, and
  runtime-LLM-free.

The 35-scenario/39-assertion V3.7 suite and gates are recorded in
[reports/OPFORGE_V3_7_VERIFICATION_FEEDBACK_PROOF_REPAIR.md](reports/OPFORGE_V3_7_VERIFICATION_FEEDBACK_PROOF_REPAIR.md)
and [reports/opforge_v3_7_verification_feedback_proof_repair.json](reports/opforge_v3_7_verification_feedback_proof_repair.json).

## 16. V3.8 fresh-evaluation invariants

- production include/src bytes remain identical to the accepted V3.7 closure
  boundary before and after case execution;
- the final manifest is generated after the freeze, deterministic, contains 48
  unique problems across 12 families, and every manifest case appears in the
  ledger;
- evaluator case IDs, family labels, expected classes, and scorer/gold data do
  not enter `ResearchProblem`, `ResearchState`, agenda, scheduler, planner,
  executor, lemma repository, feedback, repair state, or checkpoint;
- `TARGET_PROVED`, `TARGET_FALSIFIED`, `OPEN_UNRESOLVED`, relative exhaustion,
  budget end, unsupported, and invalid outcomes remain distinct;
- structural counterexample candidates, proof rejection, numerical suspicion,
  open lemmas, stale/mismatched certificates, and branch-local knowledge do
  not cross the accepted trust boundary;
- numerical discovery and runtime LLM remain zero, and no post-manifest
  production tuning occurs;
- per-case replay, canonical episode digests, major resource metrics,
  checkpoint integrity, and tamper rejection are recorded independently from
  outcome scoring; and
- V3.8 remains an evaluation-completion result, not a claim of high solve rate,
  complete mathematics, or autonomous long-horizon research.

The 48-case V3.8 manifest and complete ledger are recorded in
[evaluation/v3_8_manifest.json](evaluation/v3_8_manifest.json),
[reports/opforge_v3_8_case_ledger.json](reports/opforge_v3_8_case_ledger.json),
and [reports/OPFORGE_V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION.md](reports/OPFORGE_V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION.md).

## 17. V3.8R remediation invariants

- relation support is exact and typed; undeclared opaque relations remain open
  or unsupported;
- structural progress never proves a target without the matching open
  obligation, proof plan, target, context, and regime;
- completed lemma verification remains distinct from trusted lemma reuse for
  compatible unresolved consumers;
- repair scope projection is explicit, deterministic, provenance-preserving,
  and rejects incompatible branch/scope inputs;
- verification fairness is bounded and lexicographic rather than a global
  priority or opaque score;
- repair no-ops, repeat/cycle suppression, and agenda/state duplicates retain
  separate metric provenance;
- production trace identifiers contain no evaluator, gold, scorer, or target
  answer data; and
- V3.8R is remediation evidence only. The original 48-case V3.8 blind result
  is preserved, while V3.8B requires a new untouched manifest.

The 48-scenario/77-assertion development suite and gates are recorded in
[reports/OPFORGE_V3_8R_INTEGRATION_REMEDIATION.md](reports/OPFORGE_V3_8R_INTEGRATION_REMEDIATION.md)
and [reports/opforge_v3_8r_integration_remediation.json](reports/opforge_v3_8r_integration_remediation.json).
