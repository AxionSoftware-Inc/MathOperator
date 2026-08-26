# V3.9 operator-algebra hardening suite

This directory is an external acceptance boundary for the V3.9 hardening
branch. cases_v1.txt contains only problem inputs: symbols, typed spaces,
premises, targets, and declared model/context constraints. It intentionally
contains no expected terminal classifications.

expected_v1.tsv is evaluator-only data. It is read only by the external
acceptance evaluator and is never included by src/, the V3.9 algebra library,
or the production CLI. A production result must be generated from the typed
input and evidence replay; it must not branch on a case ID.

The source case set is immutable after recording. Its SHA-256 digest is
recorded in MANIFEST.sha256. Any change requires a new suite version and new
evaluator record.

The suite has two layers:

* X01-X12: the original external transfer failures;
* H01-H15: fresh, structurally varied hardening cases covering nested
  normalization, similarity transport, adjoint/inverse closure, finite-model
  separation, and exact evidence replay.

The evaluator reports raw engine outcomes and accepted replay outcomes
separately. An unresolved result is never counted as a proof or falsification.
