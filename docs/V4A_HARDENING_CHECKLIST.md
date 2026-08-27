# V4-A post-freeze hardening checklist

**Status:** cycle 1 complete; measured V4-A tag remains immutable

**Base:** `math-core-v4.0.0-a1`

**Branch:** `development/math-core-v4a-hardening`

This is a new hardening cycle after the frozen V4-A measured-scope tag. It
does not rewrite the tag or change V3.9. Each task is closed only after code,
blind evidence, replay checks, and regression tests are recorded.

| ID | Task | Status | Evidence |
| --- | --- | --- | --- |
| H1 | Author fresh documented problems and separate evaluator classifications | DONE | 18 input-only cases; evaluator file is outside production reasoning |
| H2 | Record immutable input digest | DONE | SHA-256 `6a42541cd4e32198ac65670b3881c2d8f9422a3f6154caadd091308415c69bb0` |
| H3 | Run the frozen engine blind and isolate failures | DONE | [`V4A_HARDENING_INITIAL_BASELINE.md`](V4A_HARDENING_INITIAL_BASELINE.md) |
| H4 | Fix the reusable proof-kernel congruence boundary | DONE | Typed term-congruence closure through the complete term grammar |
| H5 | Add general replay regression tests | DONE | `opforge_v4a_congruence_tests`; Release and sanitizer coverage |
| H6 | Rerun the fresh batch with evaluator comparison only after execution | DONE | [`V4A_HARDENING_RESULTS.md`](V4A_HARDENING_RESULTS.md); 18/18 |
| H7 | Run full release, sanitizer, compatibility, and leakage gates | DONE | Release 45/45, ASan/UBSan 45/45, compatibility 9/9 |

No case-specific production rule was added. The next hardening cycle, if
authorized, must target a new documented boundary such as broader symbolic
scalar semantics, deeper model-family coverage, or currently unsupported
restriction/Atlas/indexed-family reasoning; those are scope extensions, not
hidden failures of this cycle.
