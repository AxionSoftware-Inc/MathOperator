# V4-A A11.5 leakage and evaluator-isolation scan

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Scan boundary

The gate is implemented outside production reasoning in
`compatibility/v4a_v3_9/run_leakage_isolation_scan.sh`. It scans the complete
`v4a/src` and `v4a/include` production surface, the production library source
declaration in `v4a/CMakeLists.txt`, and the compiled
`libopforge_v4a_algebra.a` archive.

The scan rejects:

- preserved and post-freeze external case IDs;
- evaluator-only expected-file names and input-fixture paths;
- scorer, gold, answer-table, target-preload, and challenge-specific tokens;
- filesystem/evaluator ingress patterns such as `fstream`, `filesystem`,
  `ifstream`, `ofstream`, and `fopen`;
- external/test/evaluation sources appearing in the production library target;
- external fixture or scorer strings embedded in the compiled production
  archive.

Generic semantic API names such as `EvaluatorDeclaration` and internal
mathematical names such as `expected_regime` are intentionally allowed. They
describe typed provenance or verifier context; they do not load evaluator
data or encode a challenge answer.

## Result

The scan passed all checks:

- explicit case-ID scan: **PASS**;
- evaluator-artifact scan: **PASS**;
- filesystem-ingress scan: **PASS**;
- production library source boundary: **PASS**;
- compiled production-library strings scan: **PASS**;
- target-preload scan: **PASS**;
- evaluator isolation: **PASS**.

The standalone A11.5 CTest passed **1/1** against the Release production
archive. The same scan also passed against the fresh ASan/UBSan production
archive. The full compatibility CTest is **5/5** after adding this gate, and
the full V4-A Release and ASan/UBSan suites remain **41/41**.

This is a static/dependency isolation result, not a proof that all possible
future leakage mechanisms are impossible. A11.6 must still exercise the
certificate trust boundary with stale-context, wrong-target, replay, and
regime controls.
