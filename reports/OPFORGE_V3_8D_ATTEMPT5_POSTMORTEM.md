# OpForge V3.8D Attempt #5 — Frozen Harness Postmortem

Final status: `V3_8D_ATTEMPT5_INVALID_HARNESS_DEFECT`

This postmortem records the first frozen Attempt #5 run. It does not modify
production mathematics, the V3.8C-S base, the Attempt #5 executable, or the
fresh benchmark inputs. Attempt #4 remains permanently invalid and is not used
as scientific evidence.

## Frozen identity

- production commit: `83974bb2137a6301fab60e2d2d9c2ff396ab7c5f`
- production tree: `da44ef73932f097ad707ee5b370098a63fa38c05`
- Commit A: `ecde395`
- seed: `opforge-v3.8d-attempt5-fresh-seed-20260824`
- manifest: `v3.8d-attempt5-fresh-causal-manifest.89d003e001919920`
- cases: `72` fresh cases, `12` families, `6` slots per family

The validator negative self-test passed all `9/9` synthetic invalid-contract
cases before manifest generation. The 72-case preflight and the pre-manifest
production smoke both passed. No executable file was edited after Commit A.

## Raw frozen run

The valid case ledger records:

| Outcome | Count |
|---|---:|
| raw `TARGET_PROVED` | 47 |
| raw `TARGET_FALSIFIED` | 6 |
| raw solved | 53 |
| raw `RESOURCE_BUDGET_ENDED` | 12 |
| raw `OPEN` | 1 |
| raw `UNSUPPORTED_LANGUAGE` | 6 |
| causal-valid records | 65 |
| full replay | 72/72 |
| representative 3-run replay | 24/24 |
| checkpoint round-trip | 72/72 |
| checkpoint tamper rejection | 72/72 |

Family-level scientific interpretation from the case ledger:

- direct: 6/6 target proofs, 6/6 causal;
- multi-step: 6/6 target proofs, with 2 structural transitions and 6 ordered
  intermediate IDs per case;
- auxiliary lemma: 6/6 causal;
- lemma reuse: 6/6 causal;
- shared lemma: shared mechanism active 6/6, but root target proved 0/6;
  all six ended `RESOURCE_BUDGET_ENDED`, so causal root proof is 0/6;
- backtracking: 6/6 causal with productive backtrack evidence;
- repair: 6/6 causal;
- reverification: 6/6 causal with two ordered lifecycle request events per
  case. The deterministic request identity is repeated; no synthetic ID was
  created;
- exact counterexample: 6/6 falsified and causal;
- missing premise: 6/6 exact frozen `RESOURCE_BUDGET_ENDED`, epistemically
  honest;
- unsupported language: 6/6 honest;
- distractor/scope: 5/6 causal; the sixth case remained `OPEN` and did not
  produce an executable obligation for the cross-scope control.

## Defects discovered after Commit A

1. `reports/opforge_v3_8d_attempt5_fresh_autonomous_generalization.json` is
   not valid JSON. Its honesty fields were emitted as bare expressions such as
   `6/6` instead of a JSON string or a numerator/denominator object. The case
   ledger, manifest, and freeze JSON parse successfully; the aggregate report
   JSON does not.

2. The frozen aggregate classifier reports
   `mechanism_bypass_count = 6` for the shared family. That is contrary to the
   frozen Attempt #5 contract: shared consumer activation must be reported
   separately from root-target proof. The ledger correctly shows activation
   `6/6`, consumer unblocks, root proof `0/6`, and causal root proof `0/6`.
   These are honest failures, not bypasses.

3. Several duplicate “required control” rows were not connected to their
   family-specific ablation policy. The ordinary per-family ablation evidence
   is present, but the explicit required-control audit rows for multi-step,
   lemma, reuse, repair, reverification, and backtracking therefore contain
   false `FAIL` results. This invalidates the frozen control report even though
   the production smoke controls passed.

These are evaluation-harness/reporting defects found after the frozen Commit A.
Per the Attempt #5 contract, the same attempt is not patched or rerun.

## Gate boundary

- validator self-tests: PASS;
- preflight: PASS;
- pre-manifest smoke: PASS;
- frozen 72-case run: executed, raw evidence preserved;
- case-ledger JSON validation: PASS;
- manifest/freeze JSON validation: PASS;
- aggregate report JSON validation: FAIL, as described above;
- no post-Commit-A executable edits: confirmed;
- production source behavior: unchanged from the frozen V3.8C-S base;
- final Debug/Release/ASan/UBSan/Lean release gates: not accepted for this
  attempt after the post-freeze harness defect;
- V3.9: not started.

The result is not a valid generalization release and does not authorize V3.9.
The next attempt must use a new seed/manifest and a new Commit A after fixing
the harness defects, while preserving this raw evidence unchanged.
