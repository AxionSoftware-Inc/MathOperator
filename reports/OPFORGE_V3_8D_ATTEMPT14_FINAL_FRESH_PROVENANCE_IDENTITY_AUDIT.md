# OPFORGE V3.8D Attempt #14 Final Fresh Provenance Identity Audit

Status: `INVALID_RELEASE_PROVENANCE_IDENTITY`

The preserved Attempt #14 final-fresh artifacts record `72/72` scientific
contract success.  That is a useful diagnostic outcome, but it is not an
accepted release measurement and must not be promoted retroactively.

The frozen binary was built from the accepted V3.8D lineage beginning at
`52237b7294674b68fb95a07ad3c0d8e7192bec3a`, while the preserved manifest,
A1, A2, report, and serialized envelopes declare the stale production identity
`6e1cac0d9d1b05d3f95ed3b7ce2f932360787574` and stale evaluator identity
`8933af6b399da80e3b7ec4ec56e8b444fa4034ba`.

The former validator checked only non-empty, syntactically hexadecimal
identity strings.  The former release path checked only that records repeated
the same provenance.  Consequently, uniform stale provenance passed without
being compared to the source that produced the binary.

This audit does not rewrite any historical artifact or invoke the 72-case
evaluation.  The provenance-identity closure introduces source-bound A1/A2
and release-envelope validation for a future fresh run.
