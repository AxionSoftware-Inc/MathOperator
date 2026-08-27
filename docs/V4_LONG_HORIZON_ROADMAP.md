# OpForge V4/V5 long-horizon roadmap

**Status:** planned; V4-A is complete and frozen, V4-B onward is not started

**Planning rule:** every milestone requires implementation, general tests,
fresh blind evaluation where applicable, evidence/replay checks, documentation,
and a compatibility gate before it is marked complete.

This roadmap turns the long-term goal—an engine that can extend its own formal
mathematical vocabulary—into a sequence of bounded, auditable research phases.
It does not promise a universal theorem prover or automatic Millennium Prize
solver. It defines a realistic path toward a self-extending research system.

## 1. Target capability levels

| Phase | Target | Status |
|---|---|---|
| V4-A | Fixed typed operator algebra with proof, model, evidence, and scheduler kernel | **COMPLETE / FROZEN** |
| V4-B | Formal proposals for new definitions and theory extensions | Planned |
| V4-C | Independent semantics, models, consistency, and conservative-extension checks | Planned |
| V4-D | Invariant, representation, abstraction, and refinement discovery | Planned |
| V4-E | Cross-domain translation and reusable mathematical research memory | Planned |
| V4-F | Long-horizon conjecture/proof campaigns with proposal retirement | Planned |
| V5 | Physics mathematics and validated simulation/data integration | Planned |

The phases are intentionally separated. A candidate generator is not allowed to
promote its own output into mathematics. V4-B creates proposals; V4-C decides
whether proposals have a defensible formal interpretation; V4-D–F improve
discovery and research strategy; V5 adds physical semantics and empirical
validation.

## 2. V4-A completed foundation

### Delivered modules

- typed scalar/operator term system;
- algebraic normalization and canonical forms;
- premise-directed equality rewriting and generic term congruence;
- operator laws: composition, associativity, substitution, inverse, adjoint,
  commutator, similarity, and supported property rules;
- exact finite and selected infinite model backends;
- proof/model evidence objects and replay verifier;
- bounded proof planning, lemma DAGs, dependency-aware caching, and evidence-
  sensitive scheduling;
- external blind corpus, evaluator isolation, deterministic runs, and V3.9
  compatibility.

### V4-A exit condition

The exit condition was a measured scope freeze, not universal mathematical
coverage. The current hardening branch adds a generic wrapper-congruence fix and
passes its fresh 18-case corpus plus all recorded safety gates. See
`V4A_HARDENING_RESULTS.md`.

## 3. V4-B — theory-extension language

**Purpose:** let the engine propose a new formal object without pretending that
the object is already valid or useful.

**Estimated effort:** roughly 8–15 substantial work cycles, depending on how
much of the existing term/type API can be reused. This is an estimate, not a
deadline.

### B1 — Extension data model

Define serializable records such as:

- `TheoryExtension`;
- `DefinitionProposal`;
- `NewSpaceProposal`;
- `NewFieldProposal`;
- `OperatorConstructorProposal`;
- `InvariantProposal`;
- `RepresentationProposal`;
- `AxiomSet`;
- `ConsequenceGoal`;
- `RetirementRecord`.

Every record must include provenance, parent theory digest, author/generator,
budget, assumptions, and lifecycle state.

### B2 — Definition language

Specify a grammar for terms, sorts, operations, relations, axioms, and typing
rules. The grammar must prohibit arbitrary executable code and must distinguish
definitions from assumptions and conjectures.

### B3 — Well-formedness/type gate

Reject malformed extensions before they reach proof or model search. Check sort
closure, symbol arity, scalar field compatibility, domain/codomain alignment,
variable binding, and dependency cycles.

### B4 — Candidate generation from residuals

Connect V4-A residuals and unsupported-language results to generic proposal
templates. Generation may use structural analogies, abstraction, and bounded
search, but may not inspect expected evaluator classifications.

### B5 — Consequence compiler

Compile accepted definitions and assumptions into the existing term, proof,
property, and model layers. Every generated consequence must retain a trace to
the extension that produced it.

### B6 — Proposal lifecycle

Implement states such as `DRAFT`, `WELL_FORMED`, `INTERPRETED`, `TESTED`,
`SUPPORTED`, `REJECTED`, `REVISED`, `RETIRED`, and `OPEN`. State transitions
must require evidence and be replayable.

### B7 — Bounded generic benchmark

Create a new evaluator-only corpus of unseen missing-vocabulary problems. The
production runner must receive only inputs. Acceptance requires useful
proposals, rejected bad proposals, and honest open states—not merely a higher
number of generated objects.

### V4-B exit gate

V4-B is complete only if the engine can create and type-check a general new
definition, derive at least one consequence, reject malformed proposals, keep
unverified proposals out of the trusted Atlas, replay the lifecycle, and pass
all V3/V4-A compatibility and leakage checks.

## 4. V4-C — semantics, models, and consistency

**Purpose:** determine whether a proposed extension has a meaningful
interpretation and whether its claims survive independent checks.

**Estimated effort:** roughly 10–20 substantial work cycles.

### C1 — Interpretation interface

Define mappings from abstract proposed objects to concrete structures: finite
vector spaces, matrices, functions, graphs, modules, relations, and selected
infinite models. Interpretations must be separate from the proposal generator.

### C2 — Model obligations

Compile axioms into exact obligations. Track whether a model satisfies all
axioms, only a declared fragment, or none. Never treat a partial model as a
consistency proof.

### C3 — Relative consistency checks

Check whether the extension has a model under declared regimes and whether it
contradicts trusted base facts. Reports must say “consistent in the tested
regime” rather than claiming absolute consistency.

### C4 — Conservative-extension checks

For selected old-language statements, verify whether adding the extension
changes existing consequences. Any change must be explicit and attributed to
new assumptions.

### C5 — Countermodel/refutation bridge

Reuse exact model construction and replay to reject false proposed laws. Add
minimal countermodel extraction and shrinkage where possible.

### C6 — Independent verifier boundary

Ensure proposal generation cannot directly mark a proposal trusted. Add
certificate schemas, stale-context rejection, wrong-target rejection, and
versioned theory digests.

### C7 — Theory comparison

Compare competing definitions by coverage, consequences, model support,
assumption cost, compression, and failure profile. These are prioritization
signals, not proof of mathematical importance.

### V4-C exit gate

At least one generic extension must be interpreted in multiple regimes, have
replayable consequences, be rejected by an independent countermodel when
false, and preserve all existing trust boundaries.

## 5. V4-D — invariant and representation discovery

**Purpose:** move from proposing isolated symbols to discovering useful
structure that explains multiple problems.

**Estimated effort:** roughly 15–30 substantial work cycles.

### D1 — Representation search

Generate equivalent or approximately useful representations: basis changes,
quotients, duals, factorizations, category-like diagrams, graph encodings, and
coordinate-free forms where the semantics are available.

### D2 — Invariant candidates

Generate properties preserved by permitted transformations, compositions,
restrictions, or model morphisms. An invariant candidate remains a conjecture
until checked across independent examples and counterexamples.

### D3 — Abstraction/refinement loop

Generalize repeated successful structures, then refine them when a fresh
counterexample violates an over-broad abstraction.

### D4 — Compression and explanatory value

Score whether a proposed concept explains multiple independent constructions
with fewer assumptions or shorter derivations. Do not equate compression with
novelty or truth.

### D5 — Adversarial discovery tests

Use distractors, isomorphic renamings, degenerate structures, near-miss
families, and deliberately misleading patterns. Require the engine to reject
spurious invariants.

### D6 — Research-object memory

Persist successful and failed abstractions as typed research objects with
provenance, regimes, counterexamples, and retirement reasons.

### V4-D exit gate

The engine must rediscover a general invariant from multiple unseen realizations,
produce a formal statement, find or survive adversarial counterexamples, and
reuse the invariant on a new problem without target-specific logic.

## 6. V4-E — cross-domain mathematics and research memory

**Purpose:** make the engine useful beyond one operator vocabulary by connecting
algebra, analysis, geometry, topology, combinatorics, probability, and discrete
structures through typed translations.

**Estimated effort:** roughly 15–30 substantial work cycles, plus sustained
library curation.

### E1 — Domain-neutral intermediate representation

Define a representation for objects, morphisms, properties, assumptions, and
proof obligations that can carry information across domain modules.

### E2 — Translation contracts

Every cross-domain translation must declare what is preserved, what is lost,
which hypotheses are required, and how evidence is transported.

### E3 — Library ingestion boundary

Add curated theorems and definitions through provenance-aware import. Imported
facts remain untrusted until they pass the same formal/evidence gates.

### E4 — Retrieval and research memory

Retrieve prior lemmas, failed attempts, counterexamples, and useful definitions
by semantic structure and regime—not by challenge ID or answer text.

### E5 — Multi-domain blind suite

Build unseen problems that require translation and reject superficial lexical
matching. Acceptance measures proof validity, falsification validity, open-state
honesty, and evidence reuse.

### V4-E exit gate

The engine must transfer a verified abstraction between at least two domains,
preserve its assumptions, and show replay-valid benefit on unseen tasks without
leakage.

## 7. V4-F — long-horizon research campaigns

**Purpose:** manage multi-step mathematical investigations rather than one
bounded proof attempt.

**Estimated effort:** roughly 20–40 substantial work cycles.

### F1 — Campaign state

Persist open problems, hypotheses, extensions, obligations, experiments,
counterexamples, dependencies, and resource budgets in a resumable state.

### F2 — Strategy selection

Choose between proof search, model search, abstraction, representation change,
new-definition proposal, literature/library retrieval, and retirement based on
evidence-sensitive utility.

### F3 — Hypothesis portfolio

Maintain multiple competing theories and prevent one failed theory from
poisoning all later search.

### F4 — Counterexample-guided repair

Shrink counterexamples, identify the violated assumption, revise the proposal,
and rerun only evidence-invalidated obligations.

### F5 — Human review checkpoints

Expose interpretable definitions, assumptions, proof traces, model traces, and
retirement reasons for human mathematical review. Human review is not hidden
inside a score.

### F6 — Research-result package

Export a reproducible package containing theory digests, source inputs,
generated objects, evidence, verifier versions, resource limits, and unresolved
obligations.

### V4-F exit gate

The engine must run a multi-cycle unseen research campaign, retain and retire
competing proposals based on evidence, resume deterministically, and never
promote a conjecture without an independent proof or exact falsification
boundary.

## 8. V5 — physics extension

Physics must be built as a separate layer over a trustworthy mathematical core.
It is not achieved merely by adding physical names to the Atlas.

### Required components

- dimensional analysis and unit algebra;
- tensors, manifolds, differential geometry, and coordinate transformations;
- ordinary and partial differential equation semantics;
- variational and Hamiltonian formulations;
- symmetry and conservation laws;
- probability, uncertainty, and statistical inference;
- validated numerical solvers and error bounds;
- simulation/model comparison;
- experimental-data provenance and calibration;
- explicit separation of mathematical consequence from empirical fit.

### V5 exit principle

The engine may propose a physical model and derive mathematical consequences,
but empirical truth requires data, uncertainty accounting, reproducible
simulation, and independent validation. It must not label a mathematically
consistent theory as physically true without evidence.

## 9. Global acceptance gates for every future phase

Every future phase must pass all applicable gates:

1. **Generalization:** fresh unseen problems, not only recorded examples.
2. **No leakage:** production cannot read expected answers, case IDs, or
   evaluator-only artifacts.
3. **Type safety:** malformed or wrong-domain constructions are rejected.
4. **Evidence safety:** accepted proof/counterexample evidence replays exactly.
5. **Epistemic honesty:** unknown, unsupported, and bound-limited states remain
   visible.
6. **Compatibility:** V3.9 and frozen V4-A behavior remains unchanged.
7. **Determinism:** repeated runs are byte-identical or differences are
   explicitly justified and bounded.
8. **Resource accounting:** time, memory, search bounds, and truncation are
   recorded.
9. **Independent verification:** generators cannot self-certify.
10. **Documentation:** code, tests, results, limitations, and next steps are
    recorded before the milestone is closed.

## 10. What “new mathematics” means in this project

The engine may eventually synthesize a formal object that is new relative to
its current knowledge. That is not automatically a new mathematical discovery.
The project should use these increasingly strong labels:

1. `FORMAL_PROPOSAL` — syntactically and type-wise defined;
2. `INTERPRETED` — has a declared model/meaning;
3. `CONSISTENT_IN_REGIME` — survives tested model obligations;
4. `CONSEQUENCE_SUPPORTED` — yields replayable formal consequences;
5. `GENERALIZED` — survives independent unseen regimes;
6. `RESEARCH_LEAD` — promising but not established;
7. `VERIFIED_THEOREM` — proof evidence passes the trusted verifier;
8. `REFUTED` — exact counterexample evidence passes replay.

No scoring function may silently skip these levels.

## 11. Approximate work-size expectations

One conversational continuation can implement a small milestone, but a full
phase normally needs multiple cycles of design, code, tests, blind evaluation,
failure diagnosis, and documentation. A rough planning estimate is:

| Phase | Approximate substantial cycles |
|---|---:|
| V4-B | 8–15 |
| V4-C | 10–20 |
| V4-D | 15–30 |
| V4-E | 15–30 |
| V4-F | 20–40 |
| V5 | 20–50+ |

These numbers measure engineering/research iterations, not model messages
required by policy. A phase may stop early if an acceptance gate fails and the
scope must be redesigned.

## 12. Immediate next phase after unfreezing

The first implementation task is **V4-B1: Extension data model and design
record**. It must begin on a new branch from the final handoff tag. Its first
deliverables are:

- `docs/V4B_THEORY_EXTENSION_ARCHITECTURE.md`;
- `docs/V4B_EXECUTION_CHECKLIST.md`;
- a minimal serializable `TheoryExtension` schema;
- general well-formedness tests;
- no Atlas promotion and no challenge-specific rules.

V4-B must not be started on the current freeze branch. The freeze branch is the
reference; the new branch is the experiment.
