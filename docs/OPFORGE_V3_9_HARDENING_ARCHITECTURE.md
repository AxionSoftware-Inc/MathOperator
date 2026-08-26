# OPFORGE V3.9 operator-algebra hardening architecture

## Scope

This record describes the V3.9 hardening branch created from the frozen
math-core-v3.9.0 tag. The original tag and its release evidence remain
immutable. The branch adds a reusable exact operator-algebra capability path;
it does not add challenge-ID dispatch or expected-answer access to production.

## Failure boundary found by the external transfer run

The frozen V3.9 control/evidence architecture passed its release gates but
did not provide a general algebraic inference kernel. The external X01-X12
run therefore exposed four concrete limits:

* compound operator expressions were not closed as operands of all operator
  constructors;
* equality facts were replayed as local rewrites, without polynomial
  normalization, associativity-aware closure, or premise-directed
  substitution;
* inverse, adjoint, commutator, and similarity consequences were not
  generated from reusable algebraic laws;
* exact finite counterexample search was not available for arbitrary typed
  matrix-valued claims.

The old scheduler and verifier correctly preserved OPEN/UNKNOWN rather than
inventing mathematical answers. That epistemic behavior remains mandatory.

## V3.9 hardening modules

The new production library under include/opforge/v3_9 and src/v3_9 is
organized into independent layers:

1. algebra: immutable typed terms and scalar-field-aware operator types;
2. normalization: exact rational noncommutative polynomial normalization
   with identity/zero elimination, distributivity, adjoint reversal, and
   commutator expansion;
3. proof: premise-directed equality closure, substitution, associativity,
   inverse and adjoint laws, commutator reasoning, similarity transport,
   nilpotence and Hilbert/Banach property consequences;
4. model: exact rational finite matrices, deterministic bounded model
   enumeration, evaluation, and replayable counterexample certificates;
5. verification: proof/counterexample evidence replay with context and
   regime identity checks;
6. scheduler: evidence-sensitive suppression of identical unresolved work.

The capability is linked into opforge_core, so the path is part of the V3.9
production library. The existing V3 control/evidence pipeline remains
available and unchanged in its historical semantics; the new algebra path
does not weaken old status mappings or numeric firewalls.

## Trust boundaries

Production sources receive typed terms, premises, facts, and explicit context
flags only. Expected classifications and external case IDs exist only in
external/opforge_v3_9_hardening. The external evaluator supplies evidence to
the replay verifier; it does not inject an answer into a proof context.

Exact model search is bounded and its result is accepted only after replay.
Failure to find a model is not treated as proof. A one-sided inverse in an
unbounded/infinite setting is not silently promoted to a two-sided inverse.

## Acceptance gates

The hardening freeze requires:

* all historical V3.9 CTest coverage to pass;
* generic algebra, normalization, proof, model, verification, and scheduler
  unit tests to pass;
* X01-X12 to produce 9 replay-valid proofs and 3 replay-valid exact
  falsifications;
* the fresh H01-H15 suite to match its evaluator-only classifications;
* the independent 73-case blind regression to remain passing;
* no expected-answer or challenge-ID dependency in src/ or include/.

H01 is deliberately an OPEN control: an isolated one-sided inverse premise
does not determine the reverse product without a finite-dimensional or other
appropriate hypothesis. Its OPEN result is a success of epistemic safety,
not a missed proof.

## Freeze and next V4 step

Only a new V3.9 hardening tag may be created from this branch. The historical
math-core-v3.9.0 tag is not moved. V4 remains a separate project and is not
used as a runtime dependency of this branch.
