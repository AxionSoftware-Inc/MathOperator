# OpForge V4 project freeze and AI handoff

**Status:** temporarily frozen for handoff

**Freeze branch:** `development/math-core-v4a-hardening`

**Freeze base:** `math-core-v4.0.0-a1` (immutable V4-A measured-scope tag)

**V3 references:** `math-core-v3.9.0` and `math-core-v3.9.0-hardened` (immutable)

**Handoff date:** 2026-08-27

This is the primary handoff document for a future AI or maintainer. It records
what is actually implemented, what was tested, what is frozen, what is not
implemented, and how the project must be reopened. It deliberately separates
measured capability from the long-term research vision.

## 1. Read this first

Read these documents in this order:

1. this file;
2. [`V4_LONG_HORIZON_ROADMAP.md`](V4_LONG_HORIZON_ROADMAP.md);
3. [`V4_EXECUTION_LEDGER.md`](V4_EXECUTION_LEDGER.md);
4. [`V4A_HARDENING_RESULTS.md`](V4A_HARDENING_RESULTS.md);
5. [`V4A_A11_CAPABILITY_LIMITATIONS.md`](V4A_A11_CAPABILITY_LIMITATIONS.md);
6. [`V4A_ARCHITECTURE_DESIGN.md`](V4A_ARCHITECTURE_DESIGN.md);
7. [`V4A_EXECUTION_CHECKLIST.md`](V4A_EXECUTION_CHECKLIST.md).

The root [`CURRENT_STATE.md`](../CURRENT_STATE.md) and [`README.md`](../README.md)
link back here. Older root-layer documents remain valuable historical records,
but this document is the current V4 handoff authority.

## 2. What is frozen

The project is temporarily frozen at the current hardened V4-A state. Freeze
means that no further production implementation is authorized until a new
development phase is explicitly opened. The following are protected:

- the original V3.9 source and evaluator semantics;
- the frozen V3.9 release evidence and tags;
- the measured V4-A tag `math-core-v4.0.0-a1`;
- all external blind input files and their recorded digests;
- evaluator-only expected classifications;
- the acceptance semantics for `PROVED`, `FALSIFIED`, `OPEN_UNKNOWN`, and
  unsupported outcomes.

The current branch contains one post-tag generic hardening cycle. It is not a
replacement for the V4-A measured tag. The hardening branch and its final
freeze tag are the handoff artifact; the older measured tag remains the
reference baseline.

Do not rewrite, amend, force-push, or retag any protected tag. Do not alter
V3.9 files to make V4 tests pass. Generated build directories are local
artifacts and are not release evidence.

## 3. Exact repository state

At the time of this handoff:

| Item | Value |
|---|---|
| Working branch | `development/math-core-v4a-hardening` |
| Last completed implementation commit before this handoff record | `aec25bd4fa44d2cf4464474d76f308ddc987ce23` |
| Frozen measured V4-A tag | `math-core-v4.0.0-a1` |
| Frozen V4-A tag commit | `292328cb8f09f86758dab59c3c2291574c0ee223` |
| Original V3.9 tag | `math-core-v3.9.0` |
| Hardened V3.9 tag | `math-core-v3.9.0-hardened` |
| Remote | `origin` → `https://github.com/AxionSoftware-Inc/MathOperator.git` |
| Intended final handoff tag | `math-core-v4.0.0-a1-hardening-freeze` |

After the final freeze commit is pushed, verify the exact commit with:

```bash
git rev-parse math-core-v4.0.0-a1-hardening-freeze^{commit}
git show --stat --oneline math-core-v4.0.0-a1-hardening-freeze
git status --short --branch
```

The freeze tag is an immutable pointer to the completed documentation and
hardening state. Its commit ID is intentionally obtained from Git rather than
duplicated inside a self-referential document.

## 4. Repository boundaries

### Production V4-A

The measured V4-A implementation lives under `v4a/`. It contains the typed
algebra layer, normalization, proof kernel, exact model layer, semantic
properties, verification/evidence, and scheduler components.

### External evaluation

External challenge inputs live under `external/opforge_v4a/`. Evaluator-only
expected classifications are separate files. Production code under `v4a/src`
must never read expected classifications, challenge IDs, or gold answers.

### Compatibility

`compatibility/v4a_v3_9/` runs V4 against the frozen V3.9 reference and checks
ancestry, protected paths, parity, leakage, determinism, and replay behavior.

### Historical root implementation

The root `src/`, `include/`, and historical layer reports contain the older
OpForge development line. They are not a license to merge V4-A behavior into
V3.9 or to treat historical numerical experiments as current proof evidence.

## 5. What V4-A actually does

V4-A is a bounded, evidence-sensitive mathematical reasoning kernel for a
typed operator language. Its demonstrated capabilities include:

- unified typed scalar/operator terms, including composition operands,
  adjoints, inverses, sums, scalar multiples, commutators, and restrictions;
- algebraic canonicalization and normalization;
- premise-directed equality rewriting;
- generic typed term congruence through nested term constructors;
- associativity, substitution, inverse, adjoint, commutator, similarity, and
  related operator laws within the supported language;
- typed proof planning, bounded bidirectional search, lemma DAGs, and
  dependency-aware scheduler state;
- exact finite-field, complex, sparse, structured-family, and selected infinite
  model construction;
- exact counterexample replay with target/context/bound/provenance checks;
- explicit distinction between proof evidence, falsification evidence, and
  unresolved or unsupported states;
- suppression of identical unresolved work when the complete evidence state is
  unchanged, with reopening after relevant evidence changes;
- blind external runners, evaluator isolation, deterministic repeat checks,
  and V3 compatibility controls.

This is a fixed-theory engine. It can combine and reason about objects that are
already expressible in its term/type language. It does not yet autonomously
invent a new field, space, operator calculus, representation, or mathematical
theory and then validate it as useful mathematics.

## 6. Recorded test and evaluation results

### V4-A measured release

The frozen measured V4-A record reports 111 observed cases: 72 proved, 28
falsified, and 11 open/unknown. All 100 accepted proof/counterexample
outcomes had replay-valid evidence. The exact details are in
`V4A_A11_CAPABILITY_LIMITATIONS.md` and `V4A_R4_MEASURED_SCOPE_FREEZE.md`.

### Post-freeze generic hardening corpus

The fresh hardening corpus is stored in:

- `external/opforge_v4a/hardening_v4a_inputs.md`;
- `external/opforge_v4a/hardening_v4a_expected.tsv` (evaluator-only);
- `external/opforge_v4a/hardening_v4a_inputs.sha256`.

Input digest:

```text
6a42541cd4e32198ac65670b3881c2d8f9422a3f6154caadd091308415c69bb0
```

The 18 fresh cases produced:

| Cases | Result |
|---|---|
| K01–K14 | `PROVED`, 14/14 replay-valid |
| K15–K16 | `OPEN_UNKNOWN`, intentional missing/incompatible controls |
| K17–K18 | `FALSIFIED`, 2/2 exact replays valid |
| Total | 14 proved, 2 falsified, 2 open; 16/16 accepted evidence replay-valid |

The evaluator comparison passed 18/18. Repeated runner output was byte
identical. The original K06–K08 failure was diagnosed as opaque-wrapper
rewriting, not patched with case-specific rules: the proof kernel gained a
bounded generic typed term-congruence closure. K17 exposed a runner context-ID
initialization bug and was fixed in the harness.

### Safety and compatibility gates

- Release V4-A CTest: **45/45 PASS**;
- fresh ASan/UBSan V4-A CTest: **45/45 PASS**;
- hardened V3.9 compatibility CTest: **9/9 PASS**;
- frozen V3.9 internal targets: **8/8 PASS**;
- V3.9 outcome parity: **27/27 PASS**;
- hardening dedicated gate: **PASS**;
- leakage/evaluator-isolation scan: **PASS**;
- repeated-run determinism: **PASS**.

These measurements establish the current tested boundary. They do not prove
general mathematical completeness.

## 7. Honest limitations and known failure boundaries

The following are known limitations, not hidden work items:

1. **Bounded search.** Proof and model search are finite and resource-limited.
   Search exhaustion is not a mathematical disproof.
2. **Missing premises.** The engine must return `OPEN_UNKNOWN` or a missing
   premise state when a theorem needs an assumption that was not supplied.
3. **Finite-model relativity.** A finite counterexample is relative to its
   declared dimension, field, family, and search bound. It is exact for that
   model, not a universal random claim.
4. **Limited infinite models.** Only selected infinite counterexample families
   are currently implemented.
5. **Fixed expression language.** Unsupported restrictions, range/kernel
   constructions, Atlas lookup composition, some indexed-family instantiations,
   and some scalar-symbol assignments remain outside automatic proof scope.
6. **No autonomous theory invention.** New mathematical vocabulary is not yet
   generated, semantically interpreted, checked, scored, retained, and retired
   as a complete lifecycle.
7. **No novelty guarantee.** Interestingness and structural difference cannot
   by themselves establish mathematical novelty or importance.
8. **No universal solver claim.** Gödel incompleteness, undecidability,
   combinatorial explosion, and finite resources rule out a promise to solve
   every mathematical problem.
9. **No empirical physics.** Numerical execution and mathematical proof are
   separate. The repository does not yet provide a validated physics engine,
   experimental data interface, or physical-law discovery guarantee.
10. **No self-certification.** A generator must never certify its own proposal;
    future theory extensions require an independent verifier and replayable
    evidence.

A future AI must preserve these limitations in reports. It must not convert an
`OPEN`, `UNKNOWN`, `UNSUPPORTED`, or bound-limited result into `PROVED` merely
because a candidate looks plausible.

## 8. Long-term objective

The intended destination is an auditable mathematical research engine that can
notice when the current vocabulary is insufficient, propose a new formal
structure, derive consequences, search for models and countermodels, test
usefulness, retain successful extensions, and retire inconsistent or useless
ones. The desired lifecycle is:

```text
hard problem
  → residual / missing-structure diagnosis
  → candidate definition or representation
  → type and well-formedness check
  → interpretation/model construction
  → consistency and conservative-extension checks
  → consequence generation
  → proof/counterexample/utility evaluation
  → retain, revise, or retire
```

The full plan is in [`V4_LONG_HORIZON_ROADMAP.md`](V4_LONG_HORIZON_ROADMAP.md).
It is a research program, not a guarantee of solving Millennium Prize
problems. A successful intermediate outcome is a system that produces
auditable, reusable, independently verified extensions and honestly reports
when it cannot proceed.

## 9. Reopening protocol

When the user reopens the project, the next AI must:

1. clone or fetch the repository and verify the freeze tag and protected tags;
2. read this handoff, the roadmap, and the execution ledger;
3. run a clean V4-A build/test and the compatibility checks before changing
   code;
4. create a new branch from
   `math-core-v4.0.0-a1-hardening-freeze`, for example
   `development/math-core-v4b-theory-extension`;
5. leave all V3.9 and V4-A freeze tags untouched;
6. select exactly one roadmap milestone and mark it `IN_PROGRESS` in the
   ledger before implementation;
7. add general tests and fresh blind cases before claiming generalization;
8. update the ledger with code commit, test commands, results, limitations,
   and any new open questions;
9. run compatibility, leakage, determinism, and replay gates before declaring
   the milestone complete.

Do not begin by adding challenge-specific rules, reading evaluator answers,
loosening verifier semantics, or widening the scope without a new design
record.

## 10. Definition of a trustworthy future extension

A new theory-extension milestone is complete only when all of the following
are true:

- the proposal has a typed formal schema;
- its semantics and interpretation boundary are explicit;
- the generator and verifier are separate components;
- at least one independent model or proof consequence is replayable;
- inconsistent candidates are rejected or retained only as rejected records;
- old V3.9 and frozen V4-A behavior is unchanged;
- fresh unseen cases demonstrate general behavior;
- expected answers are evaluator-only and no leakage scan fails;
- resource limits and unknown outcomes are visible;
- the roadmap and execution ledger record the exact result.

## 11. Freeze declaration

This repository is intentionally paused at a documented, tested, bounded
milestone. The pause is a transfer-of-context measure, not a claim that the
long-term objective is complete. The next implementation must start with the
V4-B design milestone and preserve the distinction between:

- what the engine can currently prove;
- what it can currently falsify;
- what it can currently leave open; and
- what remains a future research capability.
