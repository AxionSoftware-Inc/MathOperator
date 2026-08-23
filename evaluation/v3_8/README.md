# V3.8 evaluation harness

This directory is evaluation-only. It is not a dependency of `include/` or
`src/`, and it is not registered as a production CTest target.

The accepted production boundary is fixed at:

```text
commit 214fd707e56172f19f33016ccd3eadf0ccc9c3b6
tree   63a1825f5b164ffeb164afd2b5c363f2bbf2de93
```

Build the harness against the already-built frozen `opforge_core` archive:

```text
c++ -std=c++20 -O0 -g -Iinclude \
  evaluation/v3_8/problem_generator.cpp \
  evaluation/v3_8/evaluator.cpp \
  evaluation/v3_8/main.cpp \
  /tmp/opforge-v37-debug-lean/libopforge_core.a \
  -o /tmp/opforge-v38-eval
```

`--emit-manifest` is generation-only and does not run a research episode. The
manifest was materialized after the production freeze and committed before
the scientific `--run` mode. The run mode verifies the manifest digest before
calling production APIs and writes the case ledger and reports.

The first pre-freeze harness smoke run exposed an evaluation-input defect: the
generator had re-hashed operator declaration IDs after constructing target
expressions, so those expressions could not resolve against the generated
theory. That smoke manifest is preserved as
`evaluation/v3_8_harness_smoke_invalid_manifest.json` and is excluded from all
scientific metrics. The corrected generator preserves the deterministic
operator IDs used by the generated expressions; the corrected manifest is the
only manifest accepted for the V3.8 evaluation.
