# OpForge V4-A Architecture and Design Record

**Status:** measured V4-A scope frozen; A0-A11.8 and R.1-R.4 completed

**Branch:** `development/math-core-v4-remediation`

**Reference:** frozen tag `math-core-v3.9.0-hardened` (ancestry preserved from `math-core-v3.9.0`)

**Record version:** V4-A/3.1

## 1. Decision and scope

V3.9 is frozen. V4-A is being developed on the separate remediation branch
with the hardened V3.9 freeze as its reference point and the original V3.9
tag as preserved ancestry. The V4-A build is isolated under `v4a/`; the root
V3 build graph, V3 source paths, evaluator paths, release evidence, and
evaluator semantics remain outside the V4 development boundary.

The goal of V4-A is a reusable mathematical reasoning foundation. The
External Blind Challenge X01-X12 is an acceptance suite, not a source of
production answers. X01-X12 must remain unchanged and their expected outcomes
must not be represented in production as case identifiers, target rules,
answer tables, or evaluator-derived facts.

This record is the architecture gate for the V4-A capability program. The
completed A0-A11.8 foundation and R.1 review are recorded below; the next
authorized work is now frozen by the measured-scope tag in R.4. No phase claims universal mathematics
or unbounded theorem-solving capability.

## 2. Current failure boundaries

The failures are architectural, not a collection of missing examples.

| Boundary | Observed limitation | Consequence |
| --- | --- | --- |
| Expression typing | V3 has a separate `operator_type` path for a narrow operator subset, while general `type_check` handles addition and scalar multiplication independently. The two paths do not form one closed algebra. | Operator-valued sums and scalar multiples cannot reliably flow through composition, adjoint, inverse, or commutator reasoning. |
| Algebraic normalization | There is no general canonical algebraic normalizer with explicit theory declarations. | Associativity, identity elimination, substitution, and premise-directed rewriting stop at surface or exact-literal matches. |
| Equality reasoning | V3 equality rewriting is conservative and evidence-aware, but it can only use already supplied typed/evidence-backed equalities. | It cannot derive the reusable intermediate identities required by X01-X08 and X12. |
| Law availability | Inverse, adjoint, commutator, and substitution laws are not represented as a compositional inference kernel with side conditions. | A valid chain of elementary laws is not generated or replayed as a proof. |
| Counterexample construction | The existing counterexample route is centered on explicit `counterexample_for` evidence and a small set of recognized exact artifacts. | X09-X11 require a general exact finite model search and replay certificate, not a label-triggered branch. |
| Evidence integration | Verification has strong trust controls, but the future algebra/model artifacts do not yet have a common evidence interface. | New capabilities could otherwise produce results that are mathematically plausible but not replay-valid. |
| Scheduling | Repeated unresolved requests can be regenerated when the knowledge/evidence state is unchanged. | The engine spends budget repeating identical work instead of changing representation, premises, or search regime. |

The challenge grouping is diagnostic only. The external suite remains outside
the production reasoning implementation:

- X01-X04, X06, X08, and X12 expose missing algebraic derivation and equality
  closure.
- X05 and X07 expose the missing unified operator-valued type closure.
- X09-X11 expose the missing exact finite-model/counterexample capability.
- The repeated unresolved attempts visible in the blind feedback expose a
  scheduler/evidence-state problem that amplifies, but does not cause, the
  mathematical failures.

The direct V3 evidence for these boundaries is retained as reference in the
following modules. They are not modified by V4-A:

- `src/semantic/core/private_type_and_migration.inc` contains the narrow
  operator typing path.
- `src/semantic/core/type_system.inc` contains separate cases for addition and
  scalar multiplication.
- `src/verification/layer19/private_verifier.inc` contains exact equality and
  existing certificate handling.
- `src/research/v3/strategy_executor.cpp` contains the existing explicit
  counterexample strategy boundary.
- `src/research/v3/scheduler.cpp` and
  `src/research/v3/verification_dispatch.cpp` contain the existing agenda and
  request-identity behavior.

## 3. V4-A module boundaries

The V4-A architecture is layered so each result has a clear trust boundary.

### A. Algebra term/type core

Owns immutable expressions, typed operator signatures, scalar fields, spaces,
and a single recursive type-inference entry point. It answers only “is this
term well-typed, and what type does it have?” It does not assert equality.

Planned public concepts:

- `Type`: scalar, space, operator, or unknown; operator types carry domain,
  codomain, and scalar field.
- `Term`: symbol/literal, zero, identity, addition, scalar multiplication,
  composition, adjoint, inverse candidate, commutator, and typed restriction.
- `TypeCheckResult`: valid, invalid, or unknown with a deterministic reason.
- `TypingContext`: later extension point for declarations, indexed families,
  and side-condition facts.

Space-bearing semantic obligations are represented separately by structured
`SpaceRelation` records: subspace inclusion, invariant subspace, range
containment, and kernel equality. A restriction term is structurally typed as
`M -> codomain(T)` only after its subspace witness is well-formed; the proof
context must still supply `M ⊆ domain(T)` before the restriction judgment is
admitted.

### B. Algebraic normalization

Consumes typed terms and returns a canonical typed term plus a normalization
certificate. It will implement only declared laws. Addition may be associative
and commutative when the declared algebra permits it; composition is
associative but remains non-commutative unless a theory explicitly supplies a
commutation rule. Identity and zero elimination must preserve type.

Normalization is a term transformation, not proof of a proposition. Its
certificate records each accepted rule and the source term digest.

### C. Rewrite and inference kernel

Represents premises, conclusions, side conditions, rule direction, and
certificate steps. Rewriting is premise-directed: a rule can fire only if its
premises are typed, applicable in the current context/regime, and backed by
acceptable evidence. The kernel must distinguish:

- definitional/canonical normalization;
- theory law application;
- substitution through a proved equality;
- unresolved applicability due to missing premises;
- rejection due to ill-typed or incompatible premises.

### D. Proof/evidence integration

The proof layer translates a derivation into a replayable certificate. Every
discharged equality must identify the typed source/target terms, context and
regime digest, rule IDs, premises, and evidence. Unsupported or unresolved
steps remain unresolved; they cannot be promoted to proof merely because the
expression looks algebraically familiar.

### E. Exact finite-model construction

The model layer will search finite-dimensional spaces and exact scalar domains
(initially rationals/integers where sufficient), assign symbols to exact
matrices or vectors, evaluate terms, and emit a replay certificate. A
counterexample is accepted only when the model declaration, assignment,
evaluation trace, and unequal exact results all replay successfully. Floating
point or discretized error is discovery evidence only, never an exact
falsification certificate.

### F. Verifier bridge

The V4 verifier bridge will consume only typed derivations and exact model
certificates. It will map them into V3-compatible epistemic outcomes through a
small adapter while preserving V3’s rejection of untrusted proof,
non-exact counterexample, stale certificate, wrong-target, wrong-context, and
wrong-regime evidence. The bridge is not allowed to weaken V3 firewalls.

The semantic-property boundary exposes a diagnostic lookup result. A typed
query can be `AFFIRMED`, `UNKNOWN`, `CONFLICTED`, or `INVALID`; only
`AFFIRMED` carries a positive judgment. Missing or incompatible premises do
not become negative theorems, trusted refutations block positive reuse, and
ill-typed queries are rejected before property rules run.

### G. Evidence-sensitive scheduler

The scheduler will key an unresolved obligation by target digest, context and
regime digests, strategy family, and a dependency/evidence-state digest. If an
identical unresolved obligation is requested while that evidence-state digest
is unchanged, it is suppressed or coalesced. A new premise, normalization
result, model bound, verifier feedback, or changed regime creates a new work
state and is eligible for execution.

### H. External acceptance adapter

The adapter loads X01-X12 as opaque external cases. It provides no expected
answers to production modules. Expected classifications are checked only at
the external evaluator boundary, with provenance and leakage checks.

## 4. Expression and type semantics

V4-A uses one algebraic term language for scalar-valued and operator-valued
terms. There is no separate “operator-only” expression channel that can be
lost when an operator participates in addition or scalar multiplication.

The core type rules are:

1. A scalar has a scalar-field type, such as `Q`.
2. A space has a space type, such as `H`.
3. An operator has type `D -> C` over a scalar field. Its domain and codomain
   are first-class types, not display strings.
4. Addition requires two valid terms with exactly equal types. This applies to
   scalars and operators alike.
5. Scalar multiplication requires a scalar term and a value term. It preserves
   the value type and requires the scalar field to match the value’s field.
6. Composition `outer ∘ inner` requires `outer.domain == inner.codomain` and
   has type `inner.domain -> outer.codomain`.
7. Adjoint and inverse candidates reverse domain and codomain. An inverse
   candidate is a typed term only; existence and inverse laws are later proof
   obligations.
8. Zero has the explicitly declared value type. Identity on `H` has type
   `H -> H` and its scalar field is explicit.
9. A commutator requires two endomorphisms on the same space. No commutation
   is inferred from syntactic similarity.
10. A restriction `T|_M` carries a typed subspace witness, but inclusion and
    invariance are separate context-level obligations.
11. Unknown declarations produce `Unknown`, not `Valid`; malformed structures
    produce `Invalid`.

The type checker is intentionally total over the term grammar: every
constructor is handled recursively by one entry point. This is the first
architectural repair and prevents the V3 split-brain where an expression can
be acceptable to one type path but unusable to another.

## 5. Rewrite/inference contract

The future rule schema will contain a rule ID, typed pattern variables,
premises, side conditions, conclusion, direction, theory version, and
certificate recipe. Matching is structural and type-aware. A rule cannot
silently widen a type, commute a noncommutative composition, or discharge a
side condition by textual similarity.

The first law families are planned in this order:

1. structural associativity and typed substitution;
2. neutral/absorbing element laws;
3. inverse laws with explicit invertibility premises;
4. adjoint involution and composition reversal;
5. commutator expansion and bilinearity under declared algebra assumptions.

Each family must have positive, negative, missing-premise, wrong-regime, and
certificate-replay tests. A law is not exposed to production reasoning until
its certificate can be independently replayed.

## 6. Model-construction contract

The exact model search will be a bounded, deterministic constructor rather
than a challenge-specific answer generator. Its search dimensions include
space dimension, exact scalar domain, sparse/dense assignment policy, and
bounded symbol values. It must emit:

- a complete model declaration;
- assignments for every free symbol used by the target;
- exact term-evaluation values;
- the target/context/regime digests;
- a replay trace and final inequality witness.

The verifier independently checks all of these. Incomplete assignments,
approximate inequalities, target mismatch, and stale model digests remain
unresolved or rejected.

The search result also carries an explicit coverage state. `WitnessFound`
means a separating exact model was found. `CompleteFiniteEnumeration` means
the declared finite candidate space was exhausted. `BoundLimited` means the
global model budget ended the search first. The latter two states are not
theorem truth and are never promoted to proof or falsification. Generated
counterexample certificates record the entry-value domain, family policy,
global bound, and checked-assignment count so the search claim is auditable.
This is complete only relative to the declared finite policy, not to all
operators or scalar fields. See [`V4A_A9_SEARCH_PROVENANCE.md`](V4A_A9_SEARCH_PROVENANCE.md).

Replay additionally binds the target and search-space provenance, recomputes
the declaration from typed roots, requires complete split evidence, and
checks exact matrix entries against the recorded family/domain policy. Wrong
targets, stale or missing traces, incomplete assignments, policy tampering,
and non-exact rational values fail closed. See
[`V4A_A9_TRUST_BOUNDARY.md`](V4A_A9_TRUST_BOUNDARY.md).

## 7. Scheduler interaction

Scheduler deduplication is evidence-sensitive, not a global “try once” rule.
The canonical work key is conceptually:

`(target, context, regime, strategy, dependency-evidence-state)`

An unresolved result is retained with its reason and the evidence state that
caused it. Replaying the exact key without changed evidence is coalesced. A
new algebraic lemma, premise, model bound, verifier response, or context
change invalidates the suppression key and permits useful work. This avoids
the blind-run amplification while preserving exploration after genuine state
change.

### 7.1 Bounded research state and strategy contract

The A10.1 `research` module defines a bounded state before any executor runs.
It contains the typed target, canonical proof context, regime, evidence-state
digest, versioned strategy contract, resource budget, and current usage. The
initial contracts are forward proof, backward proof, exact finite model, and
exact infinite model. A10.2 adds the exact-evidence-only
`proof-bidirectional-v1` contract. Each contract declares its output boundary;
finite model search additionally requires a positive model budget. Invalid
targets, missing evidence, empty regimes, and over-budget usage fail closed.
The state projects to the scheduler key using target, canonical context,
regime, full strategy contract, and evidence digest. The bidirectional
executor expands type-valid equality frontiers from both target roots and
requires the ordinary proof kernel to emit and replay a certificate after a
meeting. It returns budget termination and non-replayable meetings as
non-proof states. A10.3 adds replayable lemma nodes and derivation DAGs: a
consumer can materialize only explicitly named dependencies in the original
base context and regime, then must pass the ordinary proof replay boundary.
Missing dependencies, cycles, stale contexts, and mixed regimes fail closed.
A10.4 adds dependency-aware cache keys and selective invalidation: a changed
dependency digest reopens entries that mention that dependency, while
unrelated cached obligations remain suppressed. Scheduler coalescing remains
A10.5 integrates the cache with the scheduler through an in-memory
coordinator: identical in-flight dependency-aware work is coalesced, while
completed identical work is suppressed. Dependency invalidation clears the
matching scheduler identity and leaves unrelated groups suppressed. A10.6 adds
explicit proof-search terminal states and bounded usage accounting: budget-
ended, exhausted, unknown, and invalid outcomes cannot be promoted to proof.
A10.7 adds regression coverage that repeated unresolved state is coalesced and
then suppressed, while changed evidence and alternative strategy reopen
distinct work identities. A11.2 through A11.8 have now closed the measured
parity, preserved-rerun, answer-blindness, post-freeze unseen-batch,
evaluator-isolation, certificate trust-boundary, and deterministic/resource
gates, and published the measured capability/limitation report. R.1 then
reviewed all phase records and explicit open boundaries. R.2 confirmed the
V3.9 reference/ancestry guard and compatibility boundary. R.3 then confirmed
four fresh blind input digests, byte-identical repeats, replay-valid accepted
evidence, and production leakage isolation; its result record is in
[`V4A_R3_FRESH_BLIND_GENERALIZATION.md`](V4A_R3_FRESH_BLIND_GENERALIZATION.md).
R.4 completed the measured-scope tag as `math-core-v4.0.0-a1`. Any broader
capability is a new phase with a new architecture and release review. See
[`V4A_A10_SEARCH_STATE.md`](V4A_A10_SEARCH_STATE.md).

### 7.3 Scheduler coordinator

The A10.5 `ResearchSchedulerCoordinator` validates a bounded state, projects
its dependency set into a scheduler work identity, consults the dependency
cache, and tracks in-flight groups. It returns `Execute`, `Coalesced`,
`Suppressed`, or `Rejected` explicitly. Completion records either unresolved
or accepted state, and dependency invalidation clears only matching scheduler
keys. It is an in-memory execution boundary, not a proof boundary. See
[`V4A_A10_SCHEDULER_COORDINATOR.md`](V4A_A10_SCHEDULER_COORDINATOR.md).

### 7.2 Dependency-aware research cache

The A10.4 cache extends a canonical work identity with explicit evidence
dependency pairs. It distinguishes an unchanged dependency digest from a
changed one and invalidates only matching entries. Invalid state, malformed
dependencies, duplicate IDs, and empty identity fields fail closed. This is a
local invalidation primitive below the scheduler; it does not make scheduler
admission global or infer mathematical truth. See
[`V4A_A10_CACHE_INVALIDATION.md`](V4A_A10_CACHE_INVALIDATION.md).

### 7.4 Search terminal-state accounting

The A10.6 bidirectional result carries its declared budget and updated usage.
`Found` requires a replayable certificate; `Exhausted` means the finite typed
frontier was fully drained; `BudgetEnded` means a declared bound stopped the
run; `Unknown` means a candidate was not replayable; and `Invalid` means the
input contract failed. Accounting rejects out-of-budget usage and mismatched
certificate presence. See
[`V4A_A10_SEARCH_ACCOUNTING.md`](V4A_A10_SEARCH_ACCOUNTING.md).

The A10.7 scheduler-variant record is in
[`V4A_A10_SCHEDULER_VARIANTS.md`](V4A_A10_SCHEDULER_VARIANTS.md).

### 7.5 Deterministic and resource-bound execution

The A11.7 regression freezes the execution boundary around the measured
search APIs. Typed proof frontier traversal and exact model enumeration use
canonical ordered inputs; repeated requests must produce identical terminal
states, usage, reasons, meetings, and replayable certificate fingerprints.
Proof step/frontier usage and model assignment counts are checked against
their declared hard limits. A bound-limited search remains a non-proof,
non-falsification state. The external compatibility gate runs a runner twice
and requires byte-identical output, while a fresh ASan/UBSan full suite checks
the same code path for memory and undefined-behavior failures. The result
record is in [`V4A_A11_DETERMINISM_RESOURCE.md`](V4A_A11_DETERMINISM_RESOURCE.md).

## 8. Trust boundaries and epistemic invariants

V4-A must preserve the V3 epistemic invariants:

- syntactic candidates are not proofs;
- numerical support is not exact symbolic verification;
- structural counterexample candidates are not falsifications;
- exact certificates must be target/context/regime-bound and replay-valid;
- stale or tampered evidence is rejected;
- unresolved and unsupported outcomes remain visible and are not relabeled;
- external expected answers never enter production reasoning;
- evaluator-only knowledge is not available to the generator, planner, or
  verifier.

The term core itself is below the proof trust boundary: it can establish
well-typedness, but not truth. Normalization certificates establish only the
declared transformation. Proof and model certificates establish the stronger
claims.

## 9. V3 compatibility and freeze protection

V3.9’s source and evaluator semantics remain reference-only. V4-A’s first
milestone is physically isolated under `v4a/` and has its own CMake project;
the root `CMakeLists.txt` and existing `src/`, `include/`, and `evaluation/`
paths are not changed. This prevents V4 files from altering the V3 provenance
path set or default V3 test graph.

The A11.1 compatibility boundary materializes the exact frozen V3.9 tag in a
temporary detached worktree, builds the frozen V3.9 core and external
evaluator targets, and runs them independently of `v4a/`. A11.2 adds the
one-way outcome comparator and matched the V3 classifications and replay flags
against V4 for 27/27 preserved cases. A11.3 reran the preserved V4-A external
batches, matched all five input digests, passed all six runner boundaries, and
passed the production answer-blindness scan. A11.4 then transferred the
measured capability to a newly authored 12-case batch with 11/11 accepted
results replay-valid and one deliberate OPEN_UNKNOWN control. A11.5 scanned
the production source, dependency declaration, and compiled archive for
fixture/evaluator leakage and target preload; all checks passed. A11.6 then
verified valid evidence replay and fail-closed stale-context, wrong-target,
wrong-regime, tampered-evidence, and incompatible-side-condition controls.
A11.7 then closed the deterministic/resource-bound gate with Release and fresh
sanitizer suites at 43/43, compatibility at 6/6, and byte-identical external
rerun output. A11.8 consolidated the measured 111-case scope and its explicit
open/unsupported boundaries; its result record is in
[`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md). R.1
reviewed all phase records and carried-forward boundaries; its record is in
[`V4A_R1_RELEASE_REVIEW.md`](V4A_R1_RELEASE_REVIEW.md). No V4 rule may mutate
or reinterpret a V3 evaluator result. R.2’s reference/ancestry record is in
[`V4A_R2_REFERENCE_ANCESTRY.md`](V4A_R2_REFERENCE_ANCESTRY.md).

## 10. Phased implementation order

| Phase | Deliverable | Gate |
| --- | --- | --- |
| A0 | This architecture/design record and isolated branch/build boundary | Reviewable record; V3 tree and root build untouched |
| A1 | Immutable unified term/type core | Type closure, deterministic canonical form, negative typing, isolated tests |
| A2 | Typed canonical normalization | Replayable normalization certificates; noncommutative safety |
| A3 | Premise-directed rewrite and proof kernel | Substitution/associativity/inverse/adjoint/commutator law tests |
| A4 | Exact finite models | Independent replay-valid falsification certificates |
| A5 | Evidence-sensitive verifier bridge | V3 trust invariants and stale/wrong-target rejection |
| A6 | Evidence-state scheduler suppression | Identical unresolved work coalesces; changed evidence reopens work |
| A7 | General proof-kernel closure | Degree/arity-independent substitution, products, sums, similarity, powers, side conditions, and replay |
| A8 | Semantic property system | Typed replayable properties, regime propagation, and negative/missing-side-condition controls |
| A9 | Exact model backends | Broader exact finite/infinite model families with independent replay-valid falsification |
| A10 | Research planning and scheduler integration | Bounded proof search, lemma/DAG reuse, evidence-sensitive caching and reopening |
| A11 | Compatibility and blind release gate | V3.9 parity, fresh blind improvement, leakage/trust/replay gates, and measured scope disclosure |

## 11. Historical A1 implementation milestone

The first code milestone implemented only the algebra term/type core in
`v4a/`:

- typed scalar fields, spaces, and operators;
- immutable terms for symbols, scalar literals, zero, identity, addition,
  scalar multiplication, composition, adjoint, inverse candidates, and
  commutators;
- one recursive `infer_type` function for all constructors;
- deterministic canonical serialization for type and term identity;
- unit tests for operator-valued closure, domain/codomain flow, scalar-field
  mismatches, commutator restrictions, unknown declarations, and malformed
  terms.

It deliberately does **not** implement rewrite rules, theorem proving,
finite-model search, evaluator integration, scheduler changes, or any
challenge-specific behavior. Passing A1 demonstrates representation and
typing closure only; it is not evidence that X01-X12 are solved.

## 12. Acceptance and regression gates

Every phase must pass:

1. isolated V4 unit and replay tests;
2. deterministic repeatability checks;
3. negative and missing-evidence tests;
4. V3.9 regression tests without source/evaluator drift;
5. external leakage scans confirming no expected answer or case-ID logic in
   production modules;
6. blind acceptance only after the phase’s declared capability is complete.

The initial A1 gate was intentionally narrow. The same gate discipline now
applies to A7-A11: each phase must complete its declared generic capability
and replay/negative-control tests before the next phase is opened.

## 13. Implementation status after A6

The follow-up implementation has now completed the generic A2-A6 modules on
this branch:

- A2 typed polynomial normalization with identity/zero elimination,
  distributivity, adjoint reversal, commutator expansion, and replayable
  normalization steps;
- A3 premise-directed equality closure with substitution, associativity via
  canonical composition, inverse witnesses, adjoint/inverse laws, and
  commutation-derived inverse laws;
- A4 exact rational matrices, bounded finite assignment search, and
  replay-valid counterexample certificates;
- A5 target/context/regime-bound proof and counterexample verification with a
  conservative V3-compatible projection;
- A6 suppression of identical unresolved work until the evidence-state digest
  or another work-identity component changes.

The external end-to-end harness exercises these modules without reading the
evaluator-only classifications. Its recorded output is
`external/opforge_v4a/full_suite_results.md`. These results demonstrate the
current bounded suite behavior, not a claim of unbounded mathematical
completeness; future work still needs broader theory declarations, richer
scalar/model domains, independent certificate formats, and adversarial blind
evaluation.
