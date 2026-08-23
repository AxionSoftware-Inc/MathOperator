# OpForge architecture decisions

These lightweight Architecture Decision Records freeze intent without selecting
implementation libraries prematurely. A decision may be revisited only under
its recorded condition, with baseline and invariant impact documented.

## ADR-001 — Use Theory + Context + Judgment + ProofState as the core

**Decision:** The mathematical kernel is `Theory Σ -> Context Γ -> Judgment ->
ProofState`, supported by typed terms, validity regimes, evidence, provenance,
and search scope.

**Reason:** A Proposition/Expression AST describes syntax but does not capture
theory, scope, assumptions, regime, proof obligations, or epistemic status.
The current overloaded `Identity` boundary would otherwise reappear in a richer
AST.

**Alternatives considered:** Proposition-only IR; a general theorem prover
kernel immediately; untyped JSON records; a universal dependent-type theory.

**Consequences:** Layer 15 must separate terms from propositions and make
assumptions/regimes first-class. A bounded indexed/dependent-lite language is
required for current operator mathematics.

**Revisit condition:** Revisit only if the operator-centric litmus suite proves
that the judgment/context model cannot represent a required in-scope case.

## ADR-002 — Keep relation kinds distinct from equality

**Decision:** Analogy, correspondence, implication, approximation, factorization,
decomposition, inclusion, and generic relations remain explicit judgment kinds.

**Reason:** They have different logical effects and side conditions. Treating
them as equality edges caused the Phase-0 epistemic failure.

**Alternatives considered:** One generic `Identity(left,right)` record;
relation-kind-specific implicit rewrite rules; semantic text parsing.

**Consequences:** Only typed, regime-compatible equality judgments with trusted
provenance may enter equality closure or rewriting. Relation-to-equality
conversion requires an explicit proof-producing rule.

**Revisit condition:** Never for the semantic boundary. New relation kinds may be
added only with an explicit rewrite/derivation policy.

## ADR-003 — Exclude numerics from open discovery

**Decision:** Numerical computation cannot generate, rank, select, or promote
open-discovery candidates.

**Reason:** Numerical tests can falsify a fixed proposition or support special
cases, but they are not proof and can create data-dependent search bias.

**Alternatives considered:** Numerical ranking of structural candidates;
numerical candidate generation; mixed symbolic/numeric beam search.

**Consequences:** Numerics are an isolated downstream consumer with explicit
labels such as `NUMERICALLY_FALSIFIED_ON_CASE` and
`NOT_FALSIFIED_ON_TEST_SUITE`.

**Revisit condition:** Only if a future scientific protocol demonstrates a
separate, auditable use that cannot influence open discovery; the invariant
still remains for the open-discovery mode.

## ADR-004 — Search completeness is relative, not global

**Decision:** Completeness claims must name grammar `G`, bounds `D`, resources
`R`, equivalence theory `E`, Theory/Atlas version, context/regime, and rules.

**Reason:** Global mathematical completeness is impossible for the intended
scope, and bounded search currently has distinct raw, retained, and pruned
stages.

**Alternatives considered:** “Complete” as a global engine property; top-N
search reported as complete; candidate count as coverage.

**Consequences:** Reports distinguish `EXHAUSTED_RELATIVE_SPACE` from
`BUDGET_ENDED`, policy truncation, unsupported fragments, and unknown decisions.

**Revisit condition:** Never as a global claim. The relative contract may be
extended with a stronger finite grammar certificate.

## ADR-005 — Determinism is not independent evidence

**Decision:** Repeated deterministic runs count as reproducibility only.

**Reason:** Same facts, rules, canonicalizer, and proof method do not become
independent because execution is repeated.

**Alternatives considered:** Count different seeds, campaign IDs, or traversal
orders as independent; count distinct candidate paths automatically.

**Consequences:** Independent support requires a provenance overlap profile and
declared source/rule/representation diversity level.

**Revisit condition:** The independence scale may be refined when separate proof
methods or trusted checkers are available.

## ADR-006 — Do not enumerate unrestricted arbitrary linear combinations

**Decision:** Open discovery uses a bounded typed grammar and does not enumerate
arbitrary sums or scalar combinations. Goal-directed combinations require an
explicit typed goal, justification, and constraints.

**Reason:** Unrestricted combinations create combinatorial explosion and make
candidate counts meaningless without mathematical motivation.

**Alternatives considered:** Enumerate all linear combinations then rank;
random coefficients; numerical residual-driven open generation.

**Consequences:** Linear combinations remain an explicit goal-directed feature,
not an open-search default. Search reports must show the grammar boundary.

**Revisit condition:** A new combination grammar may be added only with a finite
scope, typed constraints, proof/utility objective, and completeness accounting.

## ADR-007 — Postpone proof-backend selection

**Decision:** Do not select Lean, Mathematica, SymPy, Z3, or another backend as
an architectural prerequisite.

**Reason:** The mathematical kernel, regime language, proof obligations, and
evidence contract must be defined before choosing an external checker. Tool
availability is not proof of semantic fit.

**Alternatives considered:** Immediate Lean-first design; symbolic CAS-first
design; solver-first constraints; Python interoperability as the core.

**Consequences:** Layer 18 defines replayable proof plans and Layer 19 defines a
backend adapter boundary. Backend choice is evaluated against explicit
capabilities and certificates later.

**Revisit condition:** After Layer 15–18 litmus tests freeze the fragment,
certificate interface, and required side-condition logic.

## ADR-008 — Keep the near-term domain operator-centric

**Decision:** The first semantic kernel covers typed operators, spaces,
compositions, indexed families, regimes, decompositions, transformations,
approximations, and related propositions. It does not claim universal
mathematics.

**Reason:** The audited Atlas and benchmarks are operator-centric. A universal
IR would add complexity before the project has a sound in-scope foundation.

**Alternatives considered:** General set theory; full category theory; arbitrary
analysis/PDE; universal dependent type theory; unrestricted theorem language.

**Consequences:** Extension points remain in symbols, indexed types, predicates,
rules, and regimes, but unsupported fragments report `UNSUPPORTED_FRAGMENT`.

**Revisit condition:** Only after an in-scope operator problem requires an
extension and the Layer Gate remains satisfiable.

## ADR-009 — Keep the integrity probe outside the repository

**Decision:** `/tmp/opforge-integrity-probe.cpp` remains an audit helper outside
the project checkpoint. It is not production architecture.

**Reason:** The probe prints case-by-case masking disclosures and dependency
ablations using private benchmark target metadata. Those are report-generation
and audit activities, not runtime discovery behavior. The important persistent
checks—leakage, deterministic exports, candidate-ID digests, scaling counts,
negative controls, and numerical isolation—are represented by the benchmark
harness and regression tests.

**Alternatives considered:** Add the probe as a production executable; copy its
target-aware disclosure logic into the discovery engine; leave all checks only
in `/tmp`.

**Consequences:** The temporary source is intentionally not part of the
repository or checkpoint. If recurring audits need automation, they must be
added as a separate scorer/audit tool with no access from discovery code.

**Revisit condition:** Revisit if a future release needs reproducible automated
case disclosure or ablation in CI; then promote only the audit-side logic with
an explicit target/scorer boundary.

## ADR-010 — Freeze architecture before Layer 15 implementation

**Decision:** Documentation and litmus-test contracts were frozen before source
implementation of Layer 15.

**Reason:** The current scientific result is intentionally weak and the project
must not let benchmark-score pressure determine the semantic model.

**Alternatives considered:** Improve rediscovery first; implement a large IR
speculatively; increase Atlas size; optimize candidate counts.

**Consequences:** The Layer-15 implementation was subsequently added under
ADR-011 and passed the Layer Gate while preserving honest partial/MISS
outcomes. The next task is a separately reviewed Layer-16 specification.

**Revisit condition:** After the architecture documents and required litmus
tests are accepted, with an explicit decision record for any change.

## ADR-011 — Keep Layer 15 parallel to legacy discovery during migration

**Decision:** Implement the semantic core as `opforge::semantic` theory,
context, judgment, proof-state, and migration APIs without rewiring the legacy
closure/search engine in the same change.

**Reason:** Layer 15 is representation infrastructure. Reusing the new types
inside discovery would change candidate generation, rewrite eligibility, or
baseline counts before a separately reviewed migration gate.

**Consequences:** The Atlas can be migrated and inspected without semantic
collapse; the old six-equality closure boundary and all scientific baselines
remain unchanged. Regime-aware closure integration requires its own tests and
decision.

**Revisit condition:** A later closure/search migration with replayable
provenance, baseline comparison, and an explicit Layer Gate.

## ADR-012 — Keep proof-obligation identity independent of lifecycle status

**Decision:** A `ProofObligation` ID identifies its target, label, and
provenance, while unresolved/discharged/unsupported/falsified is serialized in
`ProofState` rather than changing the obligation identity.

## ADR-013 — Keep Layer 17 goal reasoning separate from legacy discovery

**Decision:** Implement goal-directed reasoning as `opforge::reasoning` over
Layer-15 semantic `Theory`, `Context`, `Judgment`, and `ValidityRegime`, and
reuse Layer-16 quotient search for forward construction reduction. Do not
rewire the legacy discovery path in the same change.

**Reason:** Goal-directed search necessarily consumes a target judgment, while
the open discovery baseline must remain target-blind. A separate API makes the
boundary auditable and preserves the frozen structural/partial/MISS results.

**Backward rule policy:** Only explicit non-heuristic `BACKWARD`/`BOTH` rules
with premises may create predecessor goals. A forward implication is never
reversed implicitly. Typed matching returns `MATCH`, `NO_MATCH`, or `UNKNOWN`,
and unknown remains unresolved.

**Consequences:** Layer 17 reports relative search status, explicit goal and
meeting ledgers, finite exhaustion versus budget, and structural candidates;
it does not produce formal proofs, call an LLM, use numerics, or enumerate
unrestricted linear combinations. Layer 18 proof planning remains a separate
post-search path, governed by ADR-015.

**Revisit condition:** Revisit only with a Layer-18/legacy-migration proposal
that includes replayable provenance, target-boundary tests, and frozen-baseline
comparison.

**Reason:** The same obligation must be traceable across proof progress. A
status transition is lifecycle evidence, not a new mathematical obligation.

**Consequences:** Obligation-level joins and replay remain stable, while
`ProofState` IDs change when progress changes because state serialization
includes lifecycle statuses.

**Revisit condition:** Only if a future proof backend requires immutable
versioned obligation objects, with compatibility retained at the state layer.

## ADR-013 — Add Layer 16 as a parallel quotient-search path

**Decision:** Implement principled quotient search behind a new
`opforge::search::QuotientSearchEngine` API. Do not replace the legacy closure,
structural campaign, or scientific benchmark path in the same change.

**Reason:** The new path needs a distinct completeness contract, typed
equivalence certificates, streaming memory behavior, and lossless/lossy
accounting. Replacing the old path would make baseline comparison ambiguous.

**Consequences:** Search scopes, deterministic equivalence classes, explicit
symmetry rules, type/regime propagation, known-consequence checks, and a
machine-readable pruning ledger are available for future forward or backward
frontiers. The old 1/6 structural baseline remains independently measurable.

**Revisit condition:** A later migration with apples-to-apples stage metrics,
relative-completeness evidence, and a new baseline decision.

## ADR-014 — Stream raw quotient-search constructions

**Decision:** Accept a callback-based `ConstructionSource` and retain class
representatives plus optional audit members rather than all raw constructions.
Large runs use ledger counts/digests or an external ledger sink.

**Reason:** Million-scale stress must demonstrate streaming rather than hide
memory growth behind a later deduplication pass.

**Consequences:** Small audits can retain complete member certificates; stress
runs retain deterministic aggregate accounting and class summaries. Full
per-member replay is an explicit memory/configuration choice.

**Revisit condition:** If a future distributed/replay backend supplies an
external durable ledger without changing reduction semantics.

## ADR-015 — Keep Layer 18 proof planning backend-neutral and post-search

**Decision:** Implement Layer 18 as `opforge::proof::ProofPlanner`, consuming
actual Layer-17 structural candidates only after search. Represent proof
obligations, rule applications, evidence envelopes, shared DAG dependencies,
cycles, lifecycle states, provenance, and replay without selecting a formal
backend.

**Reason:** A Layer-17 structural solution is not a proof. The project needs an
auditable boundary that exposes every prerequisite without allowing search
scores, numerical support, display names, or legacy partial relations to
become proof evidence.

**Consequences:** Proof-safe rule contracts are explicit; `GoalRule` values are
not silently promoted. Structural discharge remains structural, numerical
support cannot satisfy formal evidence, missing facts reopen on replay, and
cycles remain unresolved. Legacy discovery behavior and all frozen baselines
remain unchanged. Layer 19 owns certificate verification and external
backends.

**Revisit condition:** Only with a separately reviewed Layer-19 backend and
certificate contract that preserves plan identity, provenance, evidence-level
separation, and replay invalidation.

## ADR-016 — Keep Layer 19 verification post-search and capability-gated

**Decision:** Implement Layer 19 as `opforge::verification::VerificationOrchestrator`
over explicit Layer-18 proof obligations. Verifiers declare capabilities and
trust classes; requests carry structured judgments, contexts, regimes,
substitutions, Theory versions, and deterministic configuration. Certificates
are replayable and invalidated when semantic dependencies change.

**Reason:** Verification evidence must strengthen only the evidence actually
produced. A numerical pass is not symbolic or formal proof, a numerical
suspicion is not an exact counterexample, and a missing backend must remain
unavailable rather than being represented by a mock certificate.

**Consequences:** The narrow internal exact verifier handles only structured
Layer-15 type/definedness, exact literal counterexamples, and trusted bounded
rewrite replay. Numerical verification is available only through Layer-19
requests and cannot feed candidate generation, ranking, frontiers, or quotient
equivalence. `ResultBundle` is the deterministic handoff artifact for Layer 20;
novelty remains an explicit external status.

**Revisit condition:** A separately reviewed formal or symbolic backend may be
added only with declared capabilities, certificate validation/replay,
tamper/invalidation tests, and preserved Layer-15–18 baselines.

## ADR-017 — Keep Layer 21 constructors separate from Atlas primitives

**Decision:** Introduce a first-class `ConstructorSchema` catalog for
generative expressions. Constructor applications are typed, context/regime
checked, tri-state (`VALID`/`INVALID`/`UNKNOWN`), costed, provenance-bearing,
and passed through Layer 16 before Layer-18/19 handoff. Generated expressions
remain distinct from Atlas primitives and are never silently inserted into the
Atlas.

Open discovery enables only the conservative composition and indexed schemas;
adjoint, inverse, commutator, and conjugation are goal-directed in v1. UNKNOWN
prerequisites may be retained only when the goal-directed policy explicitly
allows them and the resulting obligations remain open.

**Reason:** Layer 20 identified construction grammar as the dominant utility
bottleneck, but expanding vocabulary must not weaken target blindness,
relative-completeness accounting, proof boundaries, or the numerics/LLM
firewalls.

**Consequences:** Layer 21 can synthesize typed candidates beyond Atlas lookup
while preserving honest open, unsupported, and negative-control results. The
controlled evaluation demonstrates limited generative synthesis, not formal
proof, universal scalability, or physics reasoning.

**Revisit condition:** Any new constructor family requires an explicit schema,
side-condition semantics, blind holdout, negative control, quotient ledger
integration, and proof-obligation contract. This decision itself did not start
Layer 22; the subsequent constraint contract is recorded in ADR-018.

## ADR-018 — Make semantic constraints first-class in Layer 22

**Decision:** Add a separate constraint-guided synthesis path with a reusable
`SemanticConstraint` model wrapping Layer-15 expressions, judgments, contexts,
validity regimes, indices, substitutions, provenance, and proof obligations.
Constructor applicability is tri-state and property entailment is conservative:
hard violations may prune; open or unsupported decisions remain visible.

**Reason:** Layer 21 showed that type-compatible construction is materially
ambiguous. The next sound improvement is to derive explicit requirements from a
machine-readable target and propagate them before child expansion, rather than
ranking or scorer-guiding a large candidate set.

**Consequences:** Layer 22 demonstrates reductions for structured adjoint,
commutator, conjugation, and indexed-form goals while retaining UNKNOWN inverse
and commutation obligations. Constructor definition-level form guarantees are
separate from mathematical theorems. Open discovery, numerics, scorer data,
runtime LLM use, unrestricted linear combinations, and historical Layer 15–21
outputs remain unchanged.

**Revisit condition:** Extend the constraint language only with a new exact
fragment, independent negative controls, provenance/ledger accounting, and
preserved UNKNOWN/proof boundaries. The current real-Atlas boundary is six
fully structured facts; synthetic controlled success must not be relabeled as
Atlas success. Layer 23 is a separate contract recorded in ADR-019.

## ADR-019 — Add a conservative rich mathematical semantic layer

**Decision:** Add Layer 23 as a separate rich semantic theory and
goal-directed construction path. Represent explicit space properties and
relations, operator properties, declared versus derived facts, open/unknown
status, typed reusable rules, and context/regime conditions. Require explicit
side conditions for restriction, tensor, dual maps, and adjoints; preserve
unknown obligations when those conditions are unavailable. Do not enable the
rich constructors in legacy open discovery.

**Reason:** The earlier layers could express useful typed and constraint-guided
forms but could not distinguish several mathematically different constructions
or propagate their properties conservatively. A richer semantic boundary is
the smallest sound extension: it improves representation and goal-directed
construction without pretending that metadata, partial facts, numerical
closeness, or constructor shape are proofs.

**Measured consequence:** The target-blind Layer-23 suite reports
`RICH_OPERATOR_SEMANTICS_DEMONSTRATED`; real Atlas migration yields 327
cumulative fully structured and 220 partial facts, with 14 controlled cases,
two opaque-ID positives, no false-positive firewall failures, and deterministic
digest `layer23_benchmark_digest.6b6b46b6e7002750`.

**Revisit condition:** Add new semantic families only with explicit typed
side-condition rules, held-out and negative controls, target-blind/opaque-ID
tests, provenance and proof-obligation accounting, and preserved historical
Layer-20/21/22 results. Extension, pullback/pushforward, arbitrary coefficient
search, formal theorem proving, and physics are not part of this decision.

## ADR-020 — Make Layer 24 scalability demand-directed and relative

**Decision:** Add Layer 24 as a separate constraint-directed lazy search path.
Compile a deterministic SearchPlan, index trusted typed theory facts, slice
bounded forward/backward demands, expand constructors only after indexed
applicability checks, memoize semantic expressions, and quotient at insertion.
Reference equivalence is required for every finite grammar before a reduction
supports an exhaustion claim.

**Reason:** The main remaining search cost is construction of mathematically
irrelevant typed states. Demand-directed structural pruning can reduce that
work without using names, scorer data, numerical ranking, or heuristic deletion.

**Consequences:** `EXHAUSTED_RELATIVE_SPACE`, `BUDGET_ENDED`, and
`INCOMPLETE_UNKNOWN` remain distinct. Context, regime, Theory mutation, and
equivalence identity are cache inputs. Partial facts remain outside trusted
pruning. Layer 24 demonstrates target-blind relative scalability, not global
mathematical completeness or universal speedup.

**Measured consequence:** Eight finite reference/optimized cases have identical
canonical exact/UNKNOWN sets; the finite ledger control passes conservation,
the budget control ends without exhaustion, the UNKNOWN budget defers eight
states, and the million-scale streaming stress materializes one of 1,000,000
raw possibilities. The verified verdict is
`SCALABLE_CONSTRAINT_DIRECTED_SEARCH_DEMONSTRATED`.

**Revisit condition:** Any stronger multi-step pruning, e-graph, grammar
expansion, formal proof integration, or open-discovery optimization requires a
new finite equivalence/control suite and must preserve the Layer-24 ledger and
UNKNOWN boundaries. This decision does not start Layer 25.

## ADR-021 — Add a real, bounded, backend-agnostic formal verification path

**Decision:** Add Layer 25 as a post-search formal-verification boundary with
an abstract `FormalBackend` interface and a Lean 4 implementation. Formal
requests carry explicit target, obligation, Theory, Context, ValidityRegime,
candidate, premise, and fragment data. Accepted results produce deterministic
`FormalCertificate` objects and are attached to Layer-19 `ResultBundle`
evidence; unsupported, missing, rejected, unavailable, and refuted outcomes
remain distinct.

The first formal fragment is intentionally small: typed function composition
definedness, associativity, identity composition, explicit-premise commutation,
and two-sided inverse laws. A false proposition is a rejected proof attempt;
only an independently accepted negation is a formal refutation. Partial facts,
numerical evidence, weak relations, tensor properties, reverse-type-only
inverses, and target-as-axiom attempts cannot cross the translation boundary.

**Reason:** OpForge's structural candidate and proof-plan layers do not by
themselves answer whether an independent kernel accepts a proposition from
declared premises. A real Lean invocation closes that epistemic gap for a
bounded fragment without rewriting the search grammar or converting partial
Atlas semantics into theorems.

**Measured consequence:** The controlled Layer-25 suite reports
`REAL_FORMAL_VERIFICATION_DEMONSTRATED` on Lean `4.33.0`; six cases are
formally verified, one is formally refuted, and all firewall, numerical-evidence, missing-premise,
backend, replay, Context, Regime, Theory, and version controls pass. The actual
production Layer-24 → Layer-18 → Layer-19 pipeline formally discharges 1 of 3
obligations and leaves the other 2 open. Standard Lean `Quot.sound` is
recorded by `#print axioms`; no OpForge target or benchmark fact is added as an
axiom.

**Revisit condition:** Extend the formal fragment only with an explicit
translation contract, independent kernel checks, premise/axiom audit,
certificate replay and invalidation, target-blind controls, and honest
unsupported outcomes. Broader Atlas formalization, physics, and search grammar
expansion remain separately scoped.

## ADR-022 — Freeze Mathematics Core v1 from an evaluation-only grand gate

**Decision:** Add Layer 26 as a scorer-side evaluation and freeze boundary for
the existing Layers 20–25. Freeze the manifest before measured runs and report
case-level structural/proof/search/novelty outcomes, leakage and scorer
isolation, opaque-ID robustness, determinism, formal replay, production-Atlas
transfer, scaling definitions, and reproducibility artifacts. Do not change
production discovery behavior as part of the freeze.

**Measured consequence:** The 60-case primary suite plus 17-case formal subset
reports `MATHEMATICS_CORE_V1_DEMONSTRATED`; the leakage and all discovery
firewalls pass; three-run determinism passes; the actual 98-operator production
Atlas is exercised; open discovery retains 62 candidates but has zero serious
candidates; and honest partial, miss, unsupported, open, and budget outcomes
remain visible. The separate million-scale UNKNOWN control accounts for
1,000,000 raw constructions as 999,995 lossless reductions and 5 retained
UNKNOWN classes, ending `INCOMPLETE_UNKNOWN`; those UNKNOWN decisions are
neither rejected nor proven equivalent. Physics is labeled
`PHYSICS_PACK_SAFE_TO_BEGIN` only as a readiness decision for a new,
separate scope.

**Reason:** The project needs a reproducible evidence boundary before adding a
new domain. A freeze is scientifically useful only if it preserves failures,
keeps target/scorer data outside discovery, defines stage-specific metrics,
and does not turn bounded formal coverage into a claim about the whole Atlas.

**Revisit condition:** Any new mathematics or physics capability requires a
new manifest and gate. It must preserve the Layer-26 report, firewalls,
determinism, formal boundary, and honest termination classifications.

## ADR-023 — Establish V3.0 research architecture without capability claims

**Decision:** Develop V3 on `development/math-core-v3`, branched from the
exact frozen V2 production commit. V3.0 introduces only modular contracts for
open research problems, research state, conjectures, strategies, scoped
failure memory, safe verification feedback, and deterministic provenance
traces. No controller, strategy search, autonomous conjecture generation,
physics, numerics-guided discovery, or runtime LLM is introduced.

**Reason:** A research-oriented mathematics engine needs explicit epistemic and
provenance boundaries before it can safely execute long-horizon strategies.
Putting these contracts in place first prevents generated conjectures,
verification diagnostics, failed routes, and benchmark metadata from being
silently promoted into trusted mathematical reasoning.

**Measured consequence:** The V3.0 architecture test passes deterministic
problem/state identity, non-collapsed conjecture states, scoped failure-memory
reuse, verification-feedback firewall shape, trace replay identity, and no
automatic trust promotion. V3 research capability is not claimed.

**Revisit condition:** V3.1 may begin only after the V3.0 scaffold, frozen V2
refs, clean build/test gates, and evaluation-contract requirements remain
verified. Any proposed artifact must pass the lifecycle
`PROPOSED → SANDBOXED → STRUCTURALLY_TESTED → VERIFIED → REGRESSION_TESTED →
VERSIONED_ACCEPTANCE` before entering a future trusted theory version.

## ADR-024 — Establish V3.1 production research lifecycle

**Decision:** Add a deterministic production lifecycle for declared
`ResearchProblem` and `ResearchState` on `development/math-core-v3`. Keep
validation, goals, trusted artifacts, typed transitions, replay, resource
accounting, result projection, and problem serialization in separate modules.

**Measured consequence:** The fresh V3.1 lifecycle suite passes 20 checks.
Debug, Release, and ASan/UBSan CTest pass 16/16; Lean 4.33.0 formal
verification passes; and the V1/V2 refs remain unchanged. Structural solutions
do not auto-prove, proof rejection does not falsify, generated conjectures are
not auto-trusted, dependency invalidation preserves history, and tampered
transition replay fails.

**Reason:** A research controller must have a deterministic, auditable state
machine and explicit epistemic boundaries before future conjecture or strategy
capability is introduced.

**Revisit condition:** V3.2 requires a new capability and evaluation contract.
This decision does not authorize autonomous conjecture generation, strategy
execution, numerics, physics, or runtime LLM use.

## ADR-025 — Establish limited V3.2 structural conjecture generation

**Decision:** Add a deterministic, bounded `ConjectureGenerator` with explicit
policy, relevance slicing, eight trusted-language schemas, conservative novelty
and structural utility classifications, proof-obligation creation, failure
records, provenance, and explicit state materialization.

**Measured consequence:** The fresh suite contains 20 required capability
checks plus target-copy, budget, and bridge controls. Across 22 generation
invocations it records 28 generated candidates, 1 known duplicate, 1 known
equivalent, 4 OPEN candidates, 28 proof obligations, 0 false trusted promotions, and 0
negative-control violations. Deterministic replay and opaque-ID display-name
robustness pass.

**Reason:** V3 must be able to propose intermediate mathematical statements,
but generated statements must remain epistemically separate from trusted
theorems and globally novel claims.

**Revisit condition:** V3.3 requires a separate contract for strategy choice
or execution. No generated conjecture may enter trusted knowledge without the
V3.1 exact/formal verification firewall.

## ADR-026 — Establish limited V3.3 deterministic strategy selection and bounded execution

**Decision:** Add V3.3 as three separated production stages: candidate
enumeration/planning, explicit lexicographic selection, and one-step bounded
execution. Integrate execution only through typed V3.1 lifecycle transitions;
use the V3.2 generator only through its existing explicit API; preserve
scoped FailureMemory; retain top ties; and keep `OPEN`, `UNSUPPORTED`,
`INVALID`, budget, and relative-exhaustion outcomes distinct.

**Measured consequence:** The fresh 20-check suite passes. Debug, Release, and
ASan/UBSan CTest pass 18/18; Lean 4.33.0 passes; three deterministic runs
produce `v3.3-strategy-metrics.3b47fc674395e97f`; opaque display-ID robustness,
codec replay, exact-repeat blocking, changed-state re-admission, tie handling,
no auto-trust, and the budget/exhaustion distinction pass. Numeric discovery,
runtime LLM, scorer/gold access, and verifier invocation remain zero.

**Reason:** Strategy choice must be auditable and deterministic before any
future controller can execute multiple research routes. Separating the stages
prevents hidden ranking logic, benchmark coupling, and lifecycle bookkeeping
from being mixed into mathematical candidate construction.

**Revisit condition:** Any V3.4 backtracking or long-horizon controller must
preserve this contract and add a new capability, regression, and independent
evaluation gate. That V3.4 gate is recorded below.

## ADR-027 — Establish limited V3.4 bounded frontier and backtracking

**Decision:** Add a deterministic finite `ResearchController` that retains
top strategy alternatives, executes copied branch-local states, records
explicit progress and control-level failures, blocks exact FailureMemory
repeats, detects canonical duplicates/cycles, and resumes preserved
checkpoints under explicit resource limits.

**Measured consequence:** The repaired suite contains 40 logical scenario
labels and 67 custom assertions, not 40 independent case records. Across 20
retained production episode records it records 32 created/unique states, 33
executed strategies, 10 backtracks, 14 duplicate states avoided, 12 cycles
avoided, 10 generated conjectures, 8 subgoals, 13 relative-exhaustion
episodes, 3 budget-ended episodes, 2 open-unresolved episodes, 0 controller
target falsifications, 0 false trusted promotions, and 0 negative-control
violations. Structural counterexample artifacts remain candidates; only a
replay-valid Layer-19 exact certificate linked to the same target/context/regime
can drive falsification. Debug, Release, and ASan/UBSan CTest pass 19/19;
Lean 4.33.0 passes. The initial unaudited V3.4 candidate’s falsification defect
is retained as historical audit context.

**Reason:** A multi-step research episode needs explicit frontier and failure
semantics before any future long-horizon capability. Preserving siblings and
history makes backtracking auditable without pretending that a branch-relative
search failure proves the research question false.

**Revisit condition:** V3.5 must add a separate capability contract and
evaluation. This decision does not authorize learned strategy policies,
unbounded research, proof repair, verifier feedback loops, numerics, physics,
or runtime LLM use.

## ADR-028 — Establish bounded multi-stage lemma discovery and reuse

**Decision:** Add a deterministic `LemmaRepository` and lifecycle transitions
for candidate recording, accepted trust promotion, scoped reuse, and
transitive dependency invalidation. Reuse existing V3.2 constructors,
V3.3/V3.4 planner/executor/controller stages, Layer-19 exact replay, Layer-25
formal replay, and the existing explicit structural trust route. Do not add new
mathematical rules, autonomous research, proof repair, numerics, or runtime
LLM behavior.

**Measured consequence:** The fresh suite has 30 logical labels and 82
assertions. It records 21 generated candidates, 1 exact and 1 formal trusted
lemma, 1 unsupported-open control, 5 trusted promotions, 9 rejected
promotions, 2 reuse events, 4 dependency edges, 3 invalidations, 2 stale
consumers, 1 L1/L2 ablation failure, 0 false trusted promotions, 0 false
falsifications, and 0 negative-control violations. Debug, Release, and
ASan/UBSan CTest pass 20/20; Lean 4.33.0 passes; V3.1-V3.4 regressions pass;
three identical V3.5 runs reproduce the metrics digest.

**Reason:** A bounded research episode needs a first-class distinction between
an interesting generated statement and a reusable trusted premise. A
dependency-aware repository makes that distinction auditable and allows a
later production planning step to consume only accepted knowledge.

**Revisit condition:** V3.6 must add a separate capability contract and fresh
evaluation. This decision does not authorize unbounded research, proof repair,
verifier feedback loops, learned ranking, physics, numerics, or runtime LLM.

## ADR-029 — Establish relevance-directed bounded research scheduling

**Decision:** Add a first-class deterministic `ResearchAgenda` and
`ResearchScheduler` above the existing V3.4 frontier/controller and V3.5 lemma
repository. Use explicit readiness, structured decision keys, bounded fairness,
causal agenda rebuilds, local branch exhaustion, suspend/resume, and integrity-
checked checkpoint projections. Keep strategy construction, execution, lemma
trust, verification, and evaluation as separate boundaries.

**Measured consequence:** The fresh V3.6 suite has 32 logical labels and 44
assertions. Its long episode records 12 decisions, 2 readiness transitions, 2
suspensions, 1 resumption, 4 strategy executions, 8 trusted-lemma reuse events,
and zero false trust/falsification or negative-control violations. Debug,
Release, and ASan/UBSan CTest pass 21/21 with Lean 4.33.0.

**Reason:** Long bounded episodes need an auditable work queue that can retain
blocked/open work, return to suspended tasks after visible knowledge changes,
and expose why a task was selected without hiding the choice in a scalar score.

**Revisit condition:** V3.7 requires a separate contract and fresh evaluation.
This decision does not authorize autonomous general research, learned or
probabilistic ranking, proof repair, verifier-feedback rewriting, numerics,
physics, or runtime LLM use.

## ADR-030 — Keep verifier feedback typed, lossy, and temporally delayed

**Decision:** Project verifier results into a typed `VerificationFeedback`
vocabulary, plan finite `ProofRepairAction` values, and expose repair tasks to
the existing V3.6 agenda/scheduler only after the current decision has been
recorded. Use existing lifecycle/certificate routes for trust and exact
falsification.

**Reason:** Verification rejection, unsupported fragments, missing premises,
timeouts, and infrastructure failures are not interchangeable with
mathematical falsification. A later decision boundary makes feedback influence
auditable and prevents same-step self-rewrite.

**Measured consequence:** V3.7 has 35 logical scenarios and 47 assertions;
generated premises remain untrusted, invalid exact counterexamples are
rejected, suspend/resume and repeat suppression are deterministic, and the
bounded episode ends `RESOURCE_BUDGET_ENDED` rather than claiming proof or
exhaustion.

**Revisit condition:** Any richer repair capability requires a new layer
contract, fresh blind/negative controls, and a separate decision; this ADR does
not authorize V3.8.

## ADR-031 — Close V3.8 as a fresh untouched evaluation

**Decision:** Accept the V3.8 evaluation-completion verdict
`V3_8_FRESH_UNTOUCHED_RESEARCH_EVALUATION_COMPLETED` for the accepted V3.1-
V3.7 stack. Freeze the production boundary before materializing 48 fresh
problems across 12 structural families; retain the full case ledger,
unsupported/open/budget-ended outcomes, fixed-subset ablations, compatible
baselines, replay/checkpoint evidence, and fresh trust controls.

**Measured consequence:** The run records 0 proved, 2 falsified, 20 open, 22
budget-ended, 4 unsupported, and 0 invalid cases. It records 352 scheduler
decisions, 1,650 strategies enumerated, 430 executed, 292 backtracks, 56
conjectures, 4 candidates, 4 trusted structural promotions, 6 feedback events,
0 repairs, 48/48 deterministic replays, 48/48 checkpoint round-trips, 48/48
tamper rejections, and 0 false trusted promotions, false falsifications, or
negative-control violations. Production include/src hash is unchanged.

**Reason:** A fresh evaluation must measure what the current bounded research
stack actually does without production tuning or target leakage. The result is
scientifically useful precisely because open, budget-ended, unsupported, and
unsolved cases remain visible.

**Revisit condition:** V3.9 requires a separate contract and must not be
started by tuning the V3.8 cases. The V3.8 result authorizes no general
autonomous research, new mathematical capability, numerical discovery, or
runtime LLM behavior.

## ADR-032 — Close V3.8R integration remediation

**Decision:** Accept `V3_8R_INTEGRATION_REMEDIATION_DEMONSTRATED` as a bounded
development result at commit `406fecb4766ffc6386f96af30253f8488f431c33`.
Preserve the original V3.8 blind result verbatim and treat its 48 cases as
diagnostic only after remediation. The remediation uses a generic exact
relation contract, keeps structural candidates open until matching proof
obligations close, restores trusted-lemma consumer reuse, requires explicit
scope projection, and adds bounded verification fairness and production trace
observability. The development suite is 48 scenarios/77 assertions with zero
false trusted promotions, zero false falsifications, and zero negative-control
violations.

**Reason:** The postmortem identified integration defects, not a license to
tune the historical benchmark. The repaired boundaries are tested with opaque
and auxiliary-lemma development fixtures, while historical outcomes remain
unchanged and clearly separated from remediation diagnostics.

**Revisit condition:** V3.8B must use an entirely new untouched manifest and
new target canonicals. V3.9 may not begin from the diagnostic 48 cases.
