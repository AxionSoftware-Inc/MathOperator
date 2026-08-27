# V4-A A11.3 preserved external rerun

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Boundary

The rerun gate is implemented outside production reasoning in
`compatibility/v4a_v3_9/run_preserved_v4a.sh`. It reads only the immutable V4-A
input files and their recorded SHA-256 digests, then executes the already-built
external runners. It does not read evaluator-only expected classifications.

The preserved input files are:

- `external/opforge_v4a/x01_x12_inputs.md`
- `external/opforge_v4a/batch2_b01_b20_inputs.md`
- `external/opforge_v4a/batch3_c01_c30_inputs.md`
- `external/opforge_v4a/a7_fresh_inputs.md`
- `external/opforge_v4a/batch5_fresh_inputs.md`

The five recorded digests matched exactly:

| Input | SHA-256 |
| --- | --- |
| `x01_x12_inputs.md` | `98e80d103890f453234f8810eca6461ad0b80efd57c9a33e12574fbaf11c24b7` |
| `batch2_b01_b20_inputs.md` | `72eeb65b4a521afb447a7015fb870fe86216825ac3fbf25755d6ca6f4335f6b3` |
| `batch3_c01_c30_inputs.md` | `56bc13515feb84075f7c6aaf6c4bf54832ffe16405d40f60c781e5e3bd25414c` |
| `a7_fresh_inputs.md` | `c7566bf8509445cc981d82352606aa24591056a7c4e216e6ac662b7dc905ef7b` |
| `batch5_fresh_inputs.md` | `624e46e34952586f06c9c870f1191e95f9a88c6c105a6a4d607505b3c801c50f` |

The six rerun executables were the X01-X12, Batch 2, Batch 3 remediation,
hard Batch 4, A7 fresh, and Batch 5 fresh runners. They emitted respectively
12, 20, 30, 15, 10, and 12 cases. For every runner, the gate required a
non-empty case set, one result record per case, one replay flag per case, and
replay-valid evidence for every `PROVED` or `FALSIFIED` result.

## Answer-blindness check

The gate scans `v4a/src` and `v4a/include` for explicit preserved case IDs,
external input filenames, evaluator-only expected artifacts, and known batch
labels. The scan passed. Generic semantic names such as an internal
`expected_regime` are not evaluator data and are not treated as a match.

## Result

- input digest verification: **5/5 matched**;
- preserved runner execution: **6/6 passed**;
- preserved runner output/replay validation: **PASS**;
- production answer-blindness scan: **PASS**;
- standalone A11.3 CTest: **1/1 passed**;
- full compatibility CTest: **3/3 passed** (frozen suite, parity, preserved rerun);
- full V4-A Release CTest: **40/40 passed**.
- fresh V4-A ASan/UBSan CTest: **40/40 passed**.

The generated manifest is
`build-v4a-v3-9-compat/preserved_external_rerun.tsv`. This closes the
preserved-rerun gate only; the post-freeze unseen blind batch and later
leakage, trust, determinism, and measured-release gates remain required.
