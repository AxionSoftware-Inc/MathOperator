# OpForge V3.2 — Structural Conjecture and Lemma Generation

## Final status

`V3_2_LIMITED_STRUCTURAL_CONJECTURE_GENERATION_DEMONSTRATED`

This is a bounded structural generation capability. It produces mathematical
statements from the visible `ResearchState`, Theory, Context, trusted facts,
and explicit generation policy. It does not claim autonomous research,
globally novel mathematics, literature novelty, strategy ranking, long-horizon
execution, backtracking, proof repair, numerics-guided discovery, runtime LLM,
physics, new axioms, self-modifying trusted rules, arbitrary linear
combinations, or V3.3 capability.

The accepted base is V3.1 commit
`7bfa9f1f9f29383f117b3d598fff585242715919`, tree
`e06a4a9bc047cdb0a7a61d0f84bb1af7f680ff1d`, on
`development/math-core-v3`. V1 and V2 remain frozen.

## Production architecture

```text
ResearchState / ResearchProblem
          ↓
GenerationRelevanceAnalyzer
          ↓
ConjectureGenerationPolicy
          ↓
bounded schema expansion + semantic type checks
          ↓
canonical identity / novelty / utility / obligation creation
          ↓
ConjectureGenerationResult
          ↓ (explicit)
ResearchState + ResearchTrace materialization
```

The implementation is intentionally split into focused modules:

| File | Responsibility |
|---|---|
| `generation.hpp` | V3.2 policy, schema, attempt, slice, metrics, result models |
| `generation_relevance.hpp/.cpp` | deterministic active-goal/focus relevance slice |
| `generator.hpp` | stable public `ConjectureGenerator` API |
| `generator.cpp` | bounded expansion, safe classification, obligations, materialization |
| `generation_models.cpp` | canonical forms and enum serialization |
| `conjecture.hpp` / `model.cpp` | provenance fields and statement/context/regime-only IDs |
| `serialization.cpp` | opaque space/symbol/operator IDs preserved in problem round-trip |
| `v3_2_conjecture_generation_tests.cpp` | fresh capability, negative, replay, and contract suite |

The generator has no dependency on scorer, gold, benchmark family, numerical
executor, runtime LLM, or formal backend process. The verifier is not called by
generation.

## First-class API and policy

The production API is:

```cpp
ConjectureGenerationResult ConjectureGenerator::generate(
    const ResearchState&, const ConjectureGenerationPolicy&) const;

GenerationMaterialization ConjectureGenerator::materialize(
    const ResearchState&, const ConjectureGenerationResult&) const;
```

Materialization is explicit. It records generated/open conjectures, proof
obligations, failure records, and trace nodes into a copied state. It never
adds anything to `accepted_derived_lemmas`.

The deterministic policy bounds maximum generated statements, expression
depth, dependency count, proof obligations, constructor attempts, semantic
checks, allowed schemas, active-goal relevance, retention of open/unknown
candidates, and a compatibility seed. The seed is not used to order or select
mathematical output.

## Implemented schemas

All eight requested bounded schemas are represented and exercised:

1. `COMPOSITION_CONSEQUENCE` — typed `B ∘ A` constructibility/definedness;
2. `PROPERTY_PROPAGATION` — linearity propagation only with both visible
   linearity premises;
3. `INVERSE_CONSEQUENCE` — inverse candidate only with an explicit
   invertibility premise;
4. `ADJOINT_CONSEQUENCE` — adjoint candidate with explicit inner-product
   structure, otherwise OPEN;
5. `COMMUTATION_EQUALITY_CONSEQUENCE` — equality-shaped consequence only from
   trusted commutation, never analogy/approximation/correspondence;
6. `INDEXED_GRADED_CONSEQUENCE` — explicit indexed type compatibility;
7. `DECOMPOSITION_LEMMA` — smaller intermediate composition from a deeper
   visible goal; and
8. `BRIDGE_LEMMA` — shared typed intermediate between active/unresolved goals.

No schema invents a new operator, space, axiom, or trusted rule.

## Relevance slice and pruning

The analyzer starts from active/unresolved goal operands, open proof
obligations, target operands, trusted visible facts, and explicit open-ended
scope. It reports both full visible Theory size and the selected slice. In the
fresh suite, representative slices include `2/9`, `3/9`, `4/10`, and `9/9`
where the denominator is the visible operator/fact/rewrite inventory defined
by the test fixture.

Safe pre-generation pruning uses typed operator references, constructor
applicability, relevance slicing, known-statement lookup, and candidate ID
deduplication. The aggregate control runs avoided 534 composition-pair
branches before expansion. No expected answer, scorer, numeric closeness,
analogy, or partial-fact heuristic is used for pruning.

## Conjecture identity and novelty

`Conjecture::stable_id` depends only on:

```text
mathematical statement + required Context + validity Regime
```

Generation order, English display labels, schema scheduling, provenance,
benchmark IDs, and machine thread order are excluded. The novelty classifier
is conservative:

- `KNOWN_DUPLICATE` — exact visible known/generated statement;
- `KNOWN_EQUIVALENT` — safe reversed equality under matching context/regime
  and trusted equality evidence;
- `SYNTACTIC_VARIANT` — same conservative unordered statement shape;
- `STRUCTURAL_NOVELTY_CANDIDATE` — not found in the bounded supplied theory;
- `NOVELTY_UNKNOWN` — insufficient equivalence information.

`STRUCTURAL_NOVELTY_CANDIDATE` is not a literature or global novelty claim.

Direct target or active-goal restatements are rejected as non-novel and are
counted separately. They cannot count as generation success.

## Structural utility

Utility is independent from truth and novelty. The generator uses only typed
endpoint overlap, active-goal operator overlap, proof-obligation reduction,
shared intermediate structure, and explicit goal bridging:

`DIRECTLY_ADVANCES_TARGET`, `REDUCES_PROOF_OBLIGATIONS`,
`BRIDGES_SUBPROBLEMS`, `SIMPLIFIES_STRUCTURE`, `POTENTIALLY_RELEVANT`,
`IRRELEVANT`, and `UNKNOWN`.

No scorer similarity, hidden expected solution, benchmark family, numeric
closeness, or LLM judgment enters utility.

## Truth and evidence firewall

Generated status is separate from theorem status:

```text
GENERATED / STRUCTURALLY_SUPPORTED / OPEN != TRUSTED THEOREM
```

Every retained nontrivial candidate receives an explicit unresolved proof
obligation with dependency IDs, Context, Regime, provenance, origin candidate,
and required evidence level. Missing linearity or inner-product structure
produces OPEN candidates. Missing invertibility produces no inverse candidate.
Numeric evidence, analogy, approximation, correspondence, unresolved
propositions, and partial facts never become trusted premises. Exact/formal
verification was not invoked in this generation suite; the pre-verification
candidate digest is captured before any optional verifier and the candidate
set is not mutable through the result API.

## Negative controls and multi-candidate behavior

The fresh suite includes incompatible typing, wrong indexed successor, absent
invertibility, absent inner-product structure, analogy-only relations,
partial/unresolved facts, target copying, and irrelevant disconnected
operators. Outcomes remain explicit: `INVALID_PROBLEM`, `INCOMPLETE_UNKNOWN`,
`OPEN`, no conjecture, or safe exhaustion as appropriate.

The open-ended focus case retained 12 candidates, demonstrating that the
generator does not pretend there is one uniquely correct conjecture. The
target-copy control retained zero candidates and recorded a target-restatement
rejection.

## Fresh capability and evaluation-contract suite

The dedicated executable contains 20 required capability checks plus explicit
target-copy and budget controls. It uses the production
`ResearchProblemCodec`, `ResearchLifecycle::initialize`,
`ConjectureGenerationPolicy`, `ConjectureGenerator::generate`, and explicit
`materialize` API. The codec preserves opaque space/symbol/operator IDs, so
visible operands and operand order survive round-trip. No evaluator-side
mathematical vocabulary is used.

The checks cover composition, deep decomposition, typing negatives, property
premises, inverse, adjoint, indexed/graded structure, commutation, analogy and
partial-fact firewalls, duplicate/equivalent novelty, relevance slicing,
open-ended focus, materialization/trust separation, codec round-trip, opaque
display-ID robustness, and deterministic replay.

## Measured metrics

The following totals are sums over 22 deterministic generation invocations:
20 required capability checks plus target-copy, budget, and bridge controls. They are
not a recall score and do not represent unique cases across repeated control
runs.

| Metric | Value |
|---|---:|
| generated candidates | 28 |
| unique conjectures | 28 |
| known duplicates | 1 |
| known equivalent | 1 |
| structural novelty candidates | 28 |
| OPEN candidates | 4 |
| unsupported candidates | 0 |
| proof obligations | 28 |
| raw constructor attempts | 124 |
| pre-generation branches avoided | 534 |
| quotient/dedup reductions | 2 |
| exact/formally verified subset | 0 (not invoked) |
| falsified candidates | 0 (not invoked) |
| false trusted promotions | 0 |
| negative-control violations | 0 |
| budget-ended runs | 1 |
| relative-exhaustion runs | 16 |
| incomplete-unknown runs | 4 |
| invalid-problem runs | 1 |

Representative deterministic records:

| Run | Generated | Open | Raw | Slice | Termination |
|---|---:|---:|---:|---:|---|
| typed composition | 1 | 0 | 4 | 2/9 | `EXHAUSTED_RELATIVE_SCOPE` |
| target-copy control | 0 | 0 | 4 | 2/9 | `EXHAUSTED_RELATIVE_SCOPE` |
| budget control | 0 | 0 | 1 | 2/9 | `BUDGET_ENDED` |
| linearity with premises | 1 | 0 | 1 | 4/11 | `EXHAUSTED_RELATIVE_SCOPE` |
| linearity missing premise | 1 | 1 | 2 | 2/9 | `INCOMPLETE_UNKNOWN` |
| inverse with premise | 1 | 0 | 1 | 2/10 | `EXHAUSTED_RELATIVE_SCOPE` |
| adjoint missing structure | 2 | 2 | 2 | 2/9 | `INCOMPLETE_UNKNOWN` |
| indexed successor | 1 | 0 | 1 | 2/9 | `EXHAUSTED_RELATIVE_SCOPE` |
| trusted commutation | 1 | 0 | 1 | 3/10 | `EXHAUSTED_RELATIVE_SCOPE` |
| known duplicate | 1 | 0 | 9 | 4/10 | `EXHAUSTED_RELATIVE_SCOPE` |
| known equivalent | 0 | 0 | 1 | 4/11 | `EXHAUSTED_RELATIVE_SCOPE` |
| open-ended focus | 12 | 0 | 81 | 9/9 | `EXHAUSTED_RELATIVE_SCOPE` |
| bridge lemma | 1 | 0 | 1 | 2/9 | `EXHAUSTED_RELATIVE_SCOPE` |

Representative generation digests are emitted by the capability executable;
the deterministic replay case reproduced
`v3.2-generation.ffe5f432606e3fe6` and identical candidate IDs. Opaque
display-name mutation preserved the candidate ID set.

## Regression and build gates

The final gates were run with the pinned Lean executable reporting Lean
`4.33.0`:

| Gate | Result |
|---|---|
| Debug build + full CTest | `17/17 PASS` |
| Release build + full CTest | `17/17 PASS` |
| ASan/UBSan + full CTest | `17/17 PASS` |
| V3.2 capability executable | `PASS` |
| V3.1 lifecycle regression | `PASS` |
| V3.0 architecture regression | `PASS` |
| Lean 4.33.0 formal regression | `PASS` |
| `git diff --check` | `PASS` |

V1 and V2 refs are unchanged. Historical final blind benchmarks were not
rerun for this layer; the normal CTest regression suite was run. No V3.3
controller was started.

## Acceptance boundary

This evidence demonstrates bounded structural conjecture/lemma generation from
visible trusted structure. It does not establish theorem truth, autonomous
research, or global mathematical novelty. Any future verification integration
must consume the immutable pre-verification candidate snapshot and report
post-verification evidence separately.
