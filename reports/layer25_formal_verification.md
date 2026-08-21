# OpForge Layer 25 — Real Formal Verification v1

## Verdict

`REAL_FORMAL_VERIFICATION_DEMONSTRATED`

This result means that an independently executed Lean 4 kernel accepted the
declared bounded formal fragment and rejected the false-control proof attempt.
It does not mean that the current Atlas, Layer-24 search, or all OpForge
mathematics has been formalized.

Layer 25 does not implement Layer 26, physics, a larger search grammar, or
unrestricted linear-combination search. Existing Layer-20–24 baselines remain
historical/frozen measurements.

## Backend and invocation

The first environment probe found no usable `lean`, `lake`, or `elan` on the
ordinary PATH. An isolated official elan installation was used under
`/tmp/opforge-lean-toolchain.lmK7eJ`; no global shell/profile configuration was
changed. The project records:

```text
toolchain: leanprover/lean4:v4.33.0
Lean: Lean (version 4.33.0, x86_64-apple-darwin24.6.0,
      commit d8b18978322de05a8f3dba51ef03cf5461676c17, Release)
executable used by CMake:
  /tmp/opforge-lean-toolchain.lmK7eJ/toolchains/leanprover--lean4---v4.33.0/bin/lean
```

The actual toolchain binary is used rather than the elan wrapper, because the
wrapper requires a process-local `ELAN_HOME`. The C++ process supplies the
formal project root through `LEAN_PATH`, compiles the permanent
`OpForge.Core` module, and then invokes Lean directly on generated source.
There is no shell command construction and no mock backend.
The reproducible Lean project also builds successfully with `lake -R build`
against the recorded toolchain; the C++ checker uses a direct kernel invocation
so backend availability does not depend on shell state.

## Bounded formal fragment

The committed permanent Lean library is
[`formal/lean/OpForge/Core.lean`](../formal/lean/OpForge/Core.lean).
The Lean-specific translation is isolated in `src/formal/layer25.cpp`; the
backend-facing API is in `include/opforge/formal/layer25.hpp`.

Supported fragments are:

| Fragment | Formal kernel proposition | Evidence boundary |
|---|---|---|
| composition definedness | `∃ h : α → γ, h = b ∘ a` | foundational Lean theorem |
| associativity | `c ∘ (b ∘ a) = (c ∘ b) ∘ a` | foundational Lean theorem |
| identity composition | `idFn ∘ f = f` | foundational Lean theorem |
| commutation consequence | `a ∘ b = b ∘ a ⟹ b ∘ a = a ∘ b` | explicit Theory or Context premise |
| two-sided inverse | left and right inverse equalities imply `Bijective f` | two explicit premises |
| false control | `(1 : Nat) = 2` | kernel rejects proof attempt |
| refutation | `¬ ((1 : Nat) = 2)` | kernel accepts negation |

Tensor properties, relation-as-equality, analogy/approximation/correspondence,
partial semantic facts, numerical evidence, reverse-type-only “inverses”, and
the target proposition as an axiom are outside the translation boundary.

## Case-by-case result

Every case was run through the same `LeanFormalBackend::verify` path. The
expected status is an external benchmark assertion; it is not supplied to the
backend. Generated theorem source is deterministic and identified by the
source digest below.

| Case | Declared premises | Formal status | Source digest | Result |
|---|---|---|---|---|
| `composition-definedness` | none | `FORMALLY_VERIFIED_NO_EXTRA_AXIOMS` | `layer25-source.afa747c296ff811a` | pass |
| `composition-associativity` | none | `FORMALLY_VERIFIED_NO_EXTRA_AXIOMS` | `layer25-source.7f59bc64c13211b5` | pass |
| `identity-composition` | none | `FORMALLY_VERIFIED_NO_EXTRA_AXIOMS` | `layer25-source.517de085b3f4a150` | pass |
| `commutation-theory-premise` | `layer25-premise.94f0768e2eaf8f3d` (`THEORY_TRUSTED_FACT`) | `FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES` | `layer25-source.8bd1f25ca8a38471` | pass |
| `commutation-context-premise` | `layer25-premise.3844857e4edd6aa2` (`CONTEXT_ASSUMPTION`) | `FORMALLY_VERIFIED_FROM_CONTEXT_ASSUMPTIONS` | `layer25-source.8bd1f25ca8a38471` | pass |
| `commutation-premise-removed` | none | `REQUIRES_MISSING_PREMISE` | none | pass |
| `inverse-two-sided` | `layer25-premise.7dc9d14aa6b64ee4`, `layer25-premise.e180c20aaf857ab1` | `FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES` | `layer25-source.681498ad7c290a1b` | pass |
| `inverse-one-side-removed` | one inverse premise only | `REQUIRES_MISSING_PREMISE` | none | pass |
| `inverse-reverse-type-only` | `layer25-premise.0df9f25c0455b686` (`REVERSE_TYPE_ONLY`) | `REQUIRES_MISSING_PREMISE` | none | pass |
| `false-statement` | none | `FORMAL_PROOF_REJECTED` | `layer25-source.f3b22ae6a881a926` | pass |
| `formal-refutation` | none | `FORMALLY_REFUTED` | `layer25-source.16aa574a54a27615` | pass |
| `unsupported-tensor` | none | `FORMAL_TRANSLATION_UNSUPPORTED` | none | pass |
| `partial-fact-firewall` | `layer25-premise.e60161986318803b` (`PARTIAL_SEMANTIC_FACT`) | `FORMAL_TRANSLATION_UNSUPPORTED` | none | pass |
| `numerical-evidence-firewall` | `layer25-premise.9947fc711fb4a9bb` (`NUMERICAL_EVIDENCE`) | `FORMAL_TRANSLATION_UNSUPPORTED` | none | pass |
| `relation-equality-firewall` | `layer25-premise.b797af732886844a` (`ANALOGY_RELATION`) | `FORMAL_TRANSLATION_UNSUPPORTED` | none | pass |
| `target-as-axiom-firewall` | `layer25-premise.2453cf3e07d1f22f` equivalent to target | `TARGET_AS_AXIOM_REJECTED` | none | pass |
| `backend-unavailable` | none | `FORMAL_BACKEND_UNAVAILABLE` with an intentionally missing executable | `layer25-source.7f59bc64c13211b5` | pass |

For the supported cases the generated source has the following exact shapes:

```lean
∃ h : α → γ, h = b ∘ a
c ∘ (b ∘ a) = (c ∘ b) ∘ a
OpForge.idFn ∘ f = f
(a ∘ b = b ∘ a) → b ∘ a = a ∘ b
(g ∘ f = OpForge.idFn) → (f ∘ g = OpForge.idFn) → OpForge.Bijective f
```

The false control attempts `(1 : Nat) = 2` with `decide`; Lean rejects it.
The refutation proves `¬ ((1 : Nat) = 2)` with `decide`. Rejection of the false
proof is not reported as a counterexample; only the separate accepted negation
gets `FORMALLY_REFUTED`.

## Trust and axiom audit

The generated theorem source is audited before execution for `sorry`, `admit`,
`axiom`, and `unsafe`. The target proposition is never emitted as a Lean
axiom. Target-equivalent premises and premises whose origin is the obligation
are rejected before Lean runs. `#print axioms` is included in every generated
theorem. For the accepted associativity theorem Lean reports:

```text
'OpForge.Generated....' depends on axioms: [Quot.sound]
```

`Quot.sound` is a standard Lean foundational axiom reported by the kernel; no
OpForge target, Atlas fact, partial fact, numerical observation, or generated
benchmark expectation is added as an axiom. Accordingly
`FORMALLY_VERIFIED_NO_EXTRA_AXIOMS` means “no extra OpForge premises beyond the
Lean foundation”, not “the kernel uses literally zero foundational axioms”.

The certificate records backend identity/version/toolchain, executable
metadata digest, Theory/Context/Regime/target digests, obligation ID, theorem
name, formal source digest, premise IDs, trusted-rule IDs, command identity,
exit classification, checker-output digests, axiom audit, and replay status.

## Replay and invalidation

The associativity case was verified three times with identical input/config:
candidate/certificate IDs and counts were identical. The following controls
all passed:

| Control | Result |
|---|---|
| source/certificate tamper | invalidated |
| Context mutation | invalidated |
| ValidityRegime mutation | invalidated |
| Theory digest mutation | invalidated |
| backend-version mutation | replay required / invalid |

The generated source-file digest is source-content based, not modification-time
based, so normal repeated runs do not acquire nondeterministic certificate IDs.

## Layer-24 → Layer-18 → Layer-25 pipeline

The production probe loads the actual `AtlasLoader::load("atlas")` boundary,
migrates it through the Layer-23 rich adapter, runs Layer-24 optimized search,
selects a retained non-UNKNOWN composition candidate, creates a Layer-18
`ProofPlan`, invokes Layer 25, and attaches the resulting evidence to the
Layer-19 `ResultBundle`.

Measured probe:

```text
Atlas operators=98, spaces=47
eligible fully structured rich facts=325
Layer24 candidate=layer24-candidate.bac8b1414e68a268
ProofPlan obligations=3
formally discharged=1
unsupported/open obligations=2
ResultBundle status=FORMAL_PIPELINE_INCOMPLETE_OPEN
Atlas probe status=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS
translated Atlas prose premises=0
```

The formal fragment proves the generic typed composition-definedness obligation
at this boundary. It does not claim that all 325 Atlas facts have been
translated into Lean, and it does not promote the candidate’s remaining
adjoint/property obligations. This is why the final pipeline status remains
partial/open even though the Layer-25 backend verdict is positive.

## Coverage and firewalls

```text
total obligations: 17
translatable/accepted or refuted: 7
formally verified: 6
formally refuted: 1
kernel-rejected false proof: 1
unsupported/translation or target firewall: 5
missing premise: 3
backend unavailable control: 1
theory-relative verified: 2
foundational verified: 3
```

All formal firewalls passed: sorry/admit/unsafe/axiom audit, target-as-axiom,
partial-fact, numerical-evidence, relation-equality, deterministic replay,
tamper replay, Context invalidation, Regime invalidation, Theory invalidation,
and backend-version replay. The formal path performs no numerical discovery,
no runtime LLM call, and no unrestricted linear-combination search.

## Final limitation

Layer 25 is a real, independently executed Lean verification boundary for a
small, explicit fragment. The production Atlas probe demonstrates integration
and one generic formal obligation, not broad formalization. The honest next
step is Layer 26 Grand Evaluation only after this report is reviewed; no Layer
26 code was added here.

Machine-readable metrics are in
[`reports/layer25_formal_verification.json`](layer25_formal_verification.json).
