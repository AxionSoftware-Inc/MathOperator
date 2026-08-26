# V4 Handoff from the V3.9 Freeze

Future V4 architecture work must branch from the annotated V3.9 release
reference `math-core-v3.9.0`. That reference freezes the semantic V3 baseline
at `d5aa629e30f89fa607a6c69dae5724da9849b29b` and preserves the accepted
source-bound V3.8D evidence recorded in
[opforge_v3_9_production_freeze.json](opforge_v3_9_production_freeze.json).

V4 may investigate invention of concepts, operators, categories, invariants,
and representations. This handoff does not design or implement V4.

V4 must not weaken any V3 epistemic or evidence invariant. In particular:

- unsupported must remain distinct from false;
- UNKNOWN must remain distinct from rejection and impossibility;
- proof rejection must remain distinct from falsification;
- candidates, generated lemmas, and structural progress must not acquire
  theorem or trusted status without compatible accepted evidence;
- the exact-counterexample firewall must remain replay-valid and scope-aware;
- trust and falsification must remain conditioned on compatible Context,
  ValidityRegime, and scope; and
- release provenance must continue to bind source, evaluator, fixture, A1,
  A2, and executable identity rather than trust reported metadata.

V4 evaluation must be independently frozen and evidence-bound; it may not
retroactively redefine or inflate the V3 capability claim.
