# OpForge Math Core V3.0 — Research Architecture

## Status

`V3_0_RESEARCH_ARCHITECTURE_CONTRACT_ESTABLISHED`

This is an architecture and scientific-contract milestone only. It does not
demonstrate autonomous research, conjecture generation, strategy search,
physics, arbitrary theorem proving, numerical discovery, or runtime LLM use.

V2 remains frozen at commit
`5b692af55b6f192f33c941510efea1bc202dec6a`, tree
`52bc368cc8c811c0ac476aa794408acf71df4ac9`, branch
`release/math-core-v2.0`, and tag `math-core-v2.0.0`.

V3.0 is developed on `development/math-core-v3`, from that exact commit, in a
separate clean worktree.

The final implementation commit is recorded in the Git handoff below; the
report intentionally does not embed a self-referential commit hash.

## Scientific purpose

V2 is a bounded structural mathematics core. V3 defines the contracts needed
for a future deterministic research process: an open problem, explicit known
and unknown knowledge, goals, conjectures, strategies, failure memory,
verification feedback, and a replayable provenance trace.

The contract keeps these distinctions explicit:

```text
generated conjecture != theorem
structurally useful != proved
proof failed != counterexample
unknown != false
unsupported != false
search failed != mathematical impossibility
```

## Module layout and dependency direction

```text
semantic::Theory / Context / Judgment
                 ↓
research/v3/model.hpp
       ┌─────────┼──────────┬───────────┐
       ↓         ↓          ↓           ↓
   problem   conjecture  strategy   feedback
       │         │          │           │
       └─────────┴──────┬───┴───────────┘
                        ↓
                    failure
                        ↓
                      trace
                        ↓
                      state
```

`model.hpp` contains shared deterministic identity, resource, question and
failure enums. `problem.hpp` owns the problem contract. `conjecture`,
`strategy`, `failure`, `feedback`, and `trace` are separate model boundaries.
`state.hpp` composes them but contains no search executor. The small
`research/v3.hpp` header is only a compatibility facade.

No evaluation, benchmark, scorer, numeric executor, formal backend process, or
LLM adapter is a dependency of the V3 models.

## Model contracts

### ResearchProblem

`ResearchProblem` contains the existing semantic `Theory` and `Context`, a
typed `ResearchQuestion`, `ResearchScope`, `ResearchPolicy`, explicit
`ResearchKnowledge`, and provenance/resource metadata.

The question model supports target judgment, existence, equivalence,
implication, construction, obstruction, classification, and open-ended
research goals. Knowledge separates axioms, trusted facts, derived trusted
facts, open obligations, unresolved propositions, and forbidden assumptions.

The policy validator rejects runtime LLM, numerical guidance, nondeterminism,
and automatic trust promotion. These are contract violations, not fallbacks.

### ResearchState

`ResearchState` records active/solved/unresolved goals, conjectures, accepted
derived lemmas, rejected and falsified claims, strategy attempts, failure
memory, open proof obligations, safe verification feedback, provenance, and
resource use. Its canonical identity is insertion-order independent for
collection fields and has a deterministic replay identity.

No expensive search or controller loop is implemented in V3.0.

### Conjecture

Lifecycle, novelty, evidence, and utility are separate axes. The conjecture
model keeps all required non-collapsed states:

`GENERATED`, `STRUCTURALLY_SUPPORTED`, `OPEN`, `PROOF_PLAN_GENERATED`,
`FORMALLY_VERIFIED`, `EXACTLY_VERIFIED`, `FALSIFIED`, `REJECTED`,
`UNSUPPORTED`, and `INVALIDATED_BY_DEPENDENCY`.

Changing epistemic status does not change the conjecture's stable identity.

### Strategy and failure memory

The strategy model names future families without executing them. An attempt
records prerequisites, consumed facts, generated subgoals, outputs,
termination, failure, replay information, and resource use.

`FailureMemory` blocks only the exact tuple `state + strategy + assumptions +
scope`. It does not blacklist an entire strategy family; a failed route is
scoped negative knowledge, not an impossibility theorem.

### Verification feedback firewall

`VerificationFeedback` exposes only safe categories: discharged obligation,
counterexample, missing premise, unsupported formal fragment, type mismatch,
backend timeout/unavailability, or proof rejection. It has no target, gold,
scorer, case, expected-proof, or answer field.

The future controller may react to safe diagnostics but may not receive hidden
benchmark answers or scorer-derived search hints.

### Research trace

The trace supports nodes for problems, goals, conjectures, lemmas, strategy
attempts, constructions, proof plans, verification requests/certificates, and
failures. Edges capture generation, dependency, attempts, reductions, proof,
refutation, invalidation, reuse, and alternatives. Nodes and edges are
canonicalized for deterministic replay.

## Future loop contract (not implemented)

```text
ResearchProblem
  → initialize ResearchState
  → analyze goals
  → enumerate admissible strategy records
  → deterministic structural selection
  → execute one bounded strategy step
  → record artifacts/failures/proof obligations
  → canonicalize and deduplicate
  → optionally request safe verification feedback
  → update state
  → proved / falsified / relative exhaustion / budget end / unsupported / open
```

V3.0 only defines data and boundary contracts. V3.1+ must implement each step
under separate capability, regression, and evaluation-contract gates.

## Evaluation-contract gate

Every future V3 layer must validate serialized input round-trip semantic
equivalence, constructor-demand vocabulary and operand ordering, target
`Judgment` compatibility, policy compatibility, production entrypoint
identity, absence of hidden gold/scorer fields, exact route materialization,
and fresh clean-checkout execution.

No capability layer may be accepted if the evaluator exercises a different
semantic vocabulary or production API than the feature under test.

## V3 roadmap

1. V3.0 — research architecture and scientific contract (established)
2. V3.1 — production `ResearchProblem` and `ResearchState` lifecycle
3. V3.2 — conjecture and lemma generation
4. V3.3 — strategy selection and bounded execution
5. V3.4 — failure memory and backtracking
6. V3.5 — multi-stage lemma discovery and reuse
7. V3.6 — relevance-directed long-horizon research controller
8. V3.7 — verification feedback and proof repair
9. V3.8 — fresh untouched research evaluation
10. V3.9 — production freeze and release

V3.1 may begin only after this scaffold and its gates are accepted. This
milestone does not claim V3 research capability.

## Verification record

- Debug build: PASS.
- V3 architecture test: PASS.
- The test covers deterministic problem/state identity, epistemic-state
  separation, failure scope, feedback firewall shape, trace replay, and no
  automatic trust promotion.
- No strategy executor, search heuristic, numerical oracle, formal backend
  process, runtime LLM, or V2 blind benchmark was run.
- Release CTest: 15/15 PASS.
- ASan/UBSan CTest: 15/15 PASS.
- Lean formal regression: PASS with Lean 4.33.0 from the pinned historical
  toolchain.
- `git diff --check`: PASS before commit.
