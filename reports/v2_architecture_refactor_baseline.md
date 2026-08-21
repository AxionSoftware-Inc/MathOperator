# OpForge Math Core v2 Architecture Refactor Baseline

Captured before the first refactor change on `development/math-core-v2`.

## Source and release isolation

- baseline commit: `349fed889b738396767e1e205d3b2a43a74c8263`
- development branch: `development/math-core-v2`
- frozen release branch: `release/math-core-v1.0` (same commit)
- frozen tag: `math-core-v1.0.0` (annotated tag resolves to the same commit)
- production freeze manifest: `reports/layer26b_production_freeze.json`
- production freeze file SHA-256: `2155cf4c972669be7f888b64012845956a6fd94a820913ef38539f98a35a3a4b`
- Layer 15–25 production freeze verification: all 23 protected hashes match

## Baseline gates

- Debug CTest: `14/14 PASS`, total test time `164.49s`.
- Layer26b independent blind evaluation: 73 fresh cases, manifest digest
  `layer26b-digest.ccb01a2b49cf9036`.
- Layer26b positive scorecard: 37 `EXACT`, 4 `PARTIAL`, 22 `MISS`.
- Layer26b negative scorecard: 10/10 negative controls pass, 0 false positives.
- Layer26b: 12 opaque-ID variants, opaque-ID robustness PASS, dependency-ablation
  PASS, deterministic replay PASS, production unchanged PASS.
- Layer26b deterministic formal IDs: three identical
  `formal-certificate.8e922cad55e762f2` values.
- Layer24 deterministic benchmark digest:
  `layer24-benchmark.aa669813af7dfc67`.
- Layer24 full-Atlas replay digest: three identical
  `layer24-full-atlas-replay.08821fff5b3fd1ee` values.
- Layer25 deterministic report digest:
  `layer25-report.f56d06ff957817e2`.
- Layer25 formal coverage: 17 total, 7 translatable, 6 verified, 1 refuted,
  1 rejected, 5 unsupported, 3 missing-premise, 1 backend-unavailable.
- Numerics consumed by discovery: `0`.
- Runtime LLM calls: `0`.

The complete candidate IDs, candidate expressions, proof-plan IDs, classifications,
and output lists remain in the checked-in Layer24 and Layer26b JSON artifacts. The
equivalence gate compares those semantic fields directly; report runtime fields and
report digests that include runtime/build-path metadata are not treated as semantic
identity.

## Production Atlas baseline

`AtlasLoader::load(atlas)` reported:

- 98 operators, 47 spaces, 119 relations, 67 statements;
- 6 executable equalities and 61 semantic statements;
- 98 partially verified operators, 0 verified, 0 unverified;
- 27 disconnected operators and 62 numerically unsupported operators;
- Layer23 migration: 6 previously fully structured, 321 newly structured, 327
  fully structured, 220 partial, 0 unsupported;
- Layer23 theory: 47 spaces, 47 space-property facts, 0 space relations, 274
  operator-property facts, 4 trusted rules, 325 fully structured, 220 partial;
- Atlas snapshot digest: `layer24-atlas-snapshot.267014ce981723bb`;
- theory digest: `layer24-theory.04ba8700aedf039e`.

## Baseline artifacts

- `reports/layer26b_independent_blind_evaluation.json`
- `reports/layer26b_reproducibility_bundle.json`
- `reports/layer24_search_scalability_v2.json`
- `reports/layer25_formal_verification.json`
- `reports/layer26_reproducibility_bundle.json`
- `reports/layer26b_production_freeze.json`

