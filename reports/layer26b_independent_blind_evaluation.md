# OpForge Mathematics Core v1 — Independent Blind Evaluation (Layer26b)

## Verdict

This is an unseen evaluation-only suite. The prior 60-case Layer26 run is regression evidence only and is not counted here.

Final conservative verdict: **LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED**.

The result is limited because structural discovery remains partial on rich/non-type cases and negative controls are scored separately; no unsoundness or scorer coupling was observed. Physics is not authorized by this evaluation.

## Freeze and freshness

- Manifest frozen before execution: yes
- Manifest digest: `layer26b-digest.ccb01a2b49cf9036`
- Primary fresh cases executed: 73
- Exact historical fixture duplicates rejected: 0
- Freshness method: normalized primitive signatures, target property, constructor family, expression shape, index pattern, space relation, and prerequisite set; historical Layer20–25 IDs/families were compared separately.
- Atlas digest: `layer26b-digest.38a06af9f4533b0b`
- Production source freeze check: UNCHANGED

## Blindness and scorer isolation

- target-blind solver runs: 73; target-public/path-hidden: 12; negative controls: 10
- scorer data leaked: 0; expected expression visible: 0; benchmark-ID production branch: 0
- Solver receives Theory/Context/Regime/Target type and current grammar policy only; hidden target, expected expression/path, scorer category, aliases, and provenance are external gold.

## Aggregate scorecards

Positive cases: exact/structural recovery=37, valid alternative=0, partial=4, miss=22, false positive=0
Negative cases: negative-control pass=10, false positive=0
Useful signal rate (explicitly not recall): 41/63 positive cases

Per-tier counts:
- Tier A: EXACT=12
- Tier B: EXACT=10
- Tier C: EXACT=10
- Tier D: MISS=8
- Tier E: MISS=8
- Tier F: EXACT=1, MISS=3, PARTIAL=4
- Tier G: MISS=10
- Tier H: EXACT=3
- Tier I: EXACT=1, MISS=3

## Case-by-case disclosure

### layer26b.fresh.A.0 — known-structure

- tier/family: A/ADJOINT; path: L21
- hidden target: `heldout.answer.0`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.0.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.0.b6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.0.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.0.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.0.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.0.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.0.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.11b4309268621b5e","constructor_application.178ff3e4b473bd85","constructor_application.6492401d163a654a","constructor_application.0a91ec38e478e5d1"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.1 — known-structure

- tier/family: A/INVERSE; path: L21
- hidden target: `heldout.answer.1`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.1.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.1.b6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.1.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.1.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.1.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.1.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.1.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.19a5019ddb00fc13","constructor_application.a27e47cd218ab375","constructor_application.e5523cd1ded163b2","constructor_application.1643420f24e0d60d"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.2 — known-structure

- tier/family: A/COMMUTATOR; path: L21
- hidden target: `heldout.answer.2`
- external scorer gold (not solver input): `expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.2.a6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.2.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","additive-linear endomorphism structure"]
- exact search output: ["expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.2.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.b90de60dfe051edf","constructor_application.2eeb86f006c2c0ce","constructor_application.4d0f85640a7dda32","constructor_application.d921f3475c290e1b","constructor_application.fdd0a1e4a4ad0a99","constructor_application.5756e9af6b660a32","constructor_application.0f5ae5090ba10b8e","constructor_application.a2f684a2f270f8b5","constructor_application.772b02c18cf7a85e","constructor_application.5835f00d63c54377","constructor_application.4f7bddf3533d49fc","constructor_application.a2c8215425fc21b9","constructor_application.d9ec28f7dbd53b64","constructor_application.072f89721d6499c2","constructor_application.a210784815c0667b","constructor_application.515c0a828a1a236d","constructor_application.42e64a503f7b4915","constructor_application.80cf3a54aa7f83a3","constructor_application.4cf2791f11e94af5","constructor_application.360663ebf0932755"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=20, retained=22, invalid=0, unknown=16, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.3 — known-structure

- tier/family: A/CONJUGATION; path: L21
- hidden target: `heldout.answer.3`
- external scorer gold (not solver input): `expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.3.a6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.3.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","transform invertibility"]
- exact search output: ["expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.3.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.eef80c2e2fad350e","constructor_application.cf17d8abe746fa41","constructor_application.695a91c597e0ac1d","constructor_application.614fc17847312c7a","constructor_application.022350db05273e38","constructor_application.489df40b262125a1","constructor_application.b1c19aa9a8ae7745","constructor_application.56a258ba95828964","constructor_application.12549befa0f51823","constructor_application.924a44d0d97ef968","constructor_application.2ebe0a17ade7ac7d","constructor_application.b6e1c90422648c46","constructor_application.980dba326c3db4c1","constructor_application.953eeda5494b36d3","constructor_application.a62c6e1e28425bcf","constructor_application.a31cf7bcc4b39301","constructor_application.8028439532b1402d","constructor_application.79cc8ff87fc05633","constructor_application.7abc862108c97772","constructor_application.7565758d9bc40fa2"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=20, retained=22, invalid=0, unknown=16, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.4 — known-structure

- tier/family: A/COMPOSITION; path: L21
- hidden target: `heldout.answer.4`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.4.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.4.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.4.a6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.4.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.4.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.4.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.caa4d7ac25cbd1f9"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.5 — known-structure

- tier/family: A/ADJOINT; path: L21
- hidden target: `heldout.answer.5`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.5.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.5.b6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.5.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.5.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.5.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.5.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.5.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.3a2d9ce8b2cfc501","constructor_application.ba07740ef1cb546c","constructor_application.d9ff69860b9cd31f","constructor_application.39ec7fae99e93e3a"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.6 — known-structure

- tier/family: A/INVERSE; path: L21
- hidden target: `heldout.answer.6`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.6.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.6.b6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.6.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.6.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.6.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.6.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.6.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.aac53c14684d8c57","constructor_application.c6123aa96c79b993","constructor_application.90bbdd63d985e042","constructor_application.94b11f9453cf1c2b"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.7 — known-structure

- tier/family: A/COMMUTATOR; path: L21
- hidden target: `heldout.answer.7`
- external scorer gold (not solver input): `expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.7.a6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.7.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","additive-linear endomorphism structure"]
- exact search output: ["expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.7.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.aea40ab4b880f3ff","constructor_application.e649daa310a5cfce","constructor_application.6624bba6460ea742","constructor_application.c2b3f3f492fe0973","constructor_application.736cef25af4ccfe8","constructor_application.46166765632b239f","constructor_application.3846d2ff59e2e283","constructor_application.456124a28cb0632c","constructor_application.46e655728bbf2dd0","constructor_application.103a7fbafa66bead","constructor_application.dd053a87acd1296a","constructor_application.ca6033c065685b07","constructor_application.120170683e074988","constructor_application.a5f324a62409fcf6","constructor_application.7a05f249c52fe3bf","constructor_application.80c3a5d9715ba255","constructor_application.7f6a02c9dba1bcb0","constructor_application.5567eb5e85efd0aa","constructor_application.ada8d37efe38e93f","constructor_application.ad36b6cd7e1d4933"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=20, retained=22, invalid=0, unknown=16, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.8 — known-structure

- tier/family: A/CONJUGATION; path: L21
- hidden target: `heldout.answer.8`
- external scorer gold (not solver input): `expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.8.a6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.8.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","transform invertibility"]
- exact search output: ["expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]106:children[93:expression[8:operator12:fresh.op.8.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.73743e48010e5f74","constructor_application.f97377a558af745a","constructor_application.a2f348a3943ac80a","constructor_application.7060facc0eedb350","constructor_application.ea4a101c0dbd4b6d","constructor_application.6a1dbd3e16be7e23","constructor_application.b2fc98bef149f2fb","constructor_application.c2f4990b4b8e3049","constructor_application.2f224581305a701f","constructor_application.f318dc57b081f67f","constructor_application.e0c27aed7e5feee6","constructor_application.f4059c455253628e","constructor_application.76c0958f0819195e","constructor_application.f8de10be576e6f61","constructor_application.eb1254a273b3c8d6","constructor_application.daa1646f9b864c53","constructor_application.70a82b78ac537839","constructor_application.4106e470ec8bee24","constructor_application.bfa20dd9d59aa6ad","constructor_application.7261019ca1dc769e"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=20, retained=22, invalid=0, unknown=16, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.9 — known-structure

- tier/family: A/COMPOSITION; path: L21
- hidden target: `heldout.answer.9`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.9.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.9.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator126:args[57:type_arg[7:literal32:type[15:fresh.space.9.a6:args[]]1:0]57:type_arg[7:literal32:type[15:fresh.space.9.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]202:children[93:expression[8:operator12:fresh.op.9.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]93:expression[8:operator12:fresh.op.9.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.c119aaa887d21dd1"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.10 — known-structure

- tier/family: A/ADJOINT; path: L21
- hidden target: `heldout.answer.10`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.10.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.10.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.10.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.10.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.10.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.10.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.10.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.f982a6adee309e42","constructor_application.04a9fae3ae28035a","constructor_application.f7634a2d335517cf","constructor_application.d3ec9b7486c23796"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.A.11 — known-structure

- tier/family: A/INVERSE; path: L21
- hidden target: `heldout.answer.11`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.11.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.11.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.11.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.11.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.11.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.11.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.11.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.376f3e3efed8276d","constructor_application.0f18de8d54a21507","constructor_application.b9c0ef9c9c0d3098","constructor_application.2da0aff8c4c6912c"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.12 — path-hidden-recovery

- tier/family: B/COMPOSITION; path: L21
- hidden target: `heldout.answer.12`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.12.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.12.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.12.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.12.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.12.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.12.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.c7c7e6aaf163c85e"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.13 — path-hidden-recovery

- tier/family: B/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.13`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.13.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.13.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.13.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.13.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.13.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.13.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.ad206ea496b7ed05"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.14 — path-hidden-recovery

- tier/family: B/COMPOSITION; path: L21
- hidden target: `heldout.answer.14`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.14.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.14.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.14.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.14.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.14.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.14.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.fa360050a2da3e80"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.15 — path-hidden-recovery

- tier/family: B/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.15`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.15.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.15.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.15.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.15.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.15.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.15.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.eab1d834002cdc2c"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.16 — path-hidden-recovery

- tier/family: B/COMPOSITION; path: L21
- hidden target: `heldout.answer.16`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.16.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.16.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.16.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.16.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.16.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.16.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.0eb6e4646f7d1af3"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.17 — path-hidden-recovery

- tier/family: B/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.17`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.17.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.17.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.17.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.17.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.17.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.17.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.3b8cabb2234128a7"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.18 — path-hidden-recovery

- tier/family: B/COMPOSITION; path: L21
- hidden target: `heldout.answer.18`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.18.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.18.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.18.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.18.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.18.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.18.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.10cb8f546a119448"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.19 — path-hidden-recovery

- tier/family: B/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.19`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.19.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.19.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.19.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.19.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.19.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.19.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.c2a90d6c371a8a4a"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.20 — path-hidden-recovery

- tier/family: B/COMPOSITION; path: L21
- hidden target: `heldout.answer.20`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.20.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.20.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.20.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.20.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.20.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.20.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.14531dc4d37f50fc"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.B.21 — path-hidden-recovery

- tier/family: B/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.21`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.21.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.21.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.21.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.21.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.21.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.21.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.8f3fd11e203e3bd3"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.22 — target-removed

- tier/family: C/ADJOINT; path: L21
- hidden target: `heldout.answer.22`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.22.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.22.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.22.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.22.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.22.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.22.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.22.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.513e81f3dff5391a","constructor_application.91996d212e5d48b8","constructor_application.f16b907f88340124","constructor_application.8185d36040e7a414"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.23 — target-removed

- tier/family: C/INVERSE; path: L21
- hidden target: `heldout.answer.23`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.23.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.23.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.23.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.23.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.23.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.23.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.23.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.6260fb904270311b","constructor_application.70e7b45e77a69b8f","constructor_application.8fd6c12543537622","constructor_application.19c37a68c81c54a4"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.24 — target-removed

- tier/family: C/COMPOSITION; path: L21
- hidden target: `heldout.answer.24`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.24.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.24.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.24.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.24.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.24.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.24.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.6c65ba47ddb32daa"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.25 — target-removed

- tier/family: C/ADJOINT; path: L21
- hidden target: `heldout.answer.25`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.25.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.25.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.25.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.25.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.25.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.25.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.25.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.ea2962510b4ad05c","constructor_application.bcdff86315c8ab82","constructor_application.6cc272723f374030","constructor_application.07e69109c05a482a"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.26 — target-removed

- tier/family: C/INVERSE; path: L21
- hidden target: `heldout.answer.26`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.26.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.26.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.26.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.26.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.26.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.26.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.26.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.ff82b3aaaddfc57b","constructor_application.f811a01b55cb711f","constructor_application.98099ef693756513","constructor_application.865862ac7d27e59c"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.27 — target-removed

- tier/family: C/COMPOSITION; path: L21
- hidden target: `heldout.answer.27`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.27.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.27.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.27.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.27.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.27.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.27.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.4e6e8b1f1cf23218"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.28 — target-removed

- tier/family: C/ADJOINT; path: L21
- hidden target: `heldout.answer.28`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.28.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.28.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.28.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.28.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.28.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.28.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.28.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.87fa233feec101f5","constructor_application.70b7b961ffdabf47","constructor_application.f174cd5f1aa789e4","constructor_application.bba48f779f6ab28b"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.29 — target-removed

- tier/family: C/INVERSE; path: L21
- hidden target: `heldout.answer.29`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.29.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.29.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.29.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.29.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.29.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.29.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.29.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.6e384b5caa49d7ca","constructor_application.b2f7d82b9d29fef8","constructor_application.d35eec3f1b18febf","constructor_application.9e7aee34da10e367"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.30 — target-removed

- tier/family: C/COMPOSITION; path: L21
- hidden target: `heldout.answer.30`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.30.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.30.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.30.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.30.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.30.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.30.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.b5b3aef75b9ae142"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=3, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.C.31 — target-removed

- tier/family: C/ADJOINT; path: L21
- hidden target: `heldout.answer.31`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.31.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.31.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.31.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.31.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.31.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.31.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.31.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.1846fdcc96799df3","constructor_application.aaf5de7b9e1c8ba5","constructor_application.a49a496587434e08","constructor_application.4dc2ce56f1d6bb15"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.32 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.32`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.32.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.32.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.33 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.33`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.33.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.33.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.34 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.34`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.34.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.34.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.35 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.35`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.35.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.35.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.36 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.36`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.36.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.36.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.37 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.37`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.37.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.37.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.38 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.38`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.38.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.38.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.D.39 — not-a-standalone-primitive

- tier/family: D/UNSUPPORTED; path: L21
- hidden target: `heldout.answer.39`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.39.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.39.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.40 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.40`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.40.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.40.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.40.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.40.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.40.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.40.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.41 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.41`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.41.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.41.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.41.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.41.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.41.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.41.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.42 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.42`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.42.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.42.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.42.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.42.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.42.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.42.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.43 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.43`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.43.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.43.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.43.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.43.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.43.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.43.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.44 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.44`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.44.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.44.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.44.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.44.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.44.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.44.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.45 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.45`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.45.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.45.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.45.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.45.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.45.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.45.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.46 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.46`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.46.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.46.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.46.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.46.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.46.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.46.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.E.47 — depth-three-composition

- tier/family: E/DEPTH3; path: L21
- hidden target: `heldout.answer.47`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]576:children[94:expression[8:operator13:fresh.op.47.s0:12:type:unknown9:indices[]12:parameters[]10:children[]]465:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]390:children[94:expression[8:operator13:fresh.op.47.r0:12:type:unknown9:indices[]12:parameters[]10:children[]]279:expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.47.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.47.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.47.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.47.e6:args[]]1:0]]]` / 3 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=1, retained=4, invalid=2, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.48 — rich-adjoint-prerequisites

- tier/family: F/ADJOINT; path: L22
- hidden target: `heldout.answer.48`
- external scorer gold (not solver input): `expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.48.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.48.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.48.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","inner-product assumptions on both spaces"]
- exact search output: ["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.48.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["layer22_candidate.068949d0fad091b2"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=9, retained=0, invalid=7, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.49 — rich-invertibility

- tier/family: F/INVERSE; path: L22
- hidden target: `heldout.answer.49`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.49.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.49.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.49.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.49.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["layer22_candidate.d49963cad5e52fdd"]
- classification: **PARTIAL**; scorer outcome: **PARTIAL**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=9, retained=0, invalid=7, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.50 — rich-linearity-preservation

- tier/family: F/COMMUTATOR; path: L22
- hidden target: `heldout.answer.50`
- external scorer gold (not solver input): `expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.50.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.50.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.50.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.50.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","additive-linear endomorphism structure"]
- exact search output: ["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.50.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.50.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[8:operator13:fresh.op.50.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]","expression[8:operator13:fresh.op.50.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]"]
- candidate IDs: ["layer22_candidate.8d2e9974471da6a0","layer22_candidate.62fea7a414070d61","layer22_candidate.99aeb12318620789","layer22_candidate.dd56a2efa0cce050"]
- classification: **PARTIAL**; scorer outcome: **PARTIAL**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=24, retained=0, invalid=22, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.51 — rich-preservation

- tier/family: F/CONJUGATION; path: L22
- hidden target: `heldout.answer.51`
- external scorer gold (not solver input): `expression[11:conjugation0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.51.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.51.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.51.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.51.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","transform invertibility"]
- exact search output: ["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.51.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.51.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[8:operator13:fresh.op.51.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]","expression[8:operator13:fresh.op.51.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]"]
- candidate IDs: ["layer22_candidate.9db876b566afba6a","layer22_candidate.fb2a1b3620e921b0","layer22_candidate.3f002e36a67e1b4a","layer22_candidate.aff5644833109773"]
- classification: **PARTIAL**; scorer outcome: **PARTIAL**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=24, retained=0, invalid=22, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.52 — rich-indexed-graded

- tier/family: F/INDEXED; path: L22
- hidden target: `heldout.answer.52`
- external scorer gold (not solver input): `expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown35:indices[23:index[8:variable1:k1:0]]12:parameters[]10:children[]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.52.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.52.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","declared family index parameter k"]
- exact search output: ["expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown34:indices[22:index[7:literal1:k1:0]]12:parameters[]10:children[]]","expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown34:indices[22:index[7:literal1:k1:1]]12:parameters[]10:children[]]","expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown34:indices[22:index[7:literal1:k1:2]]12:parameters[]10:children[]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]143:children[129:expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown34:indices[22:index[7:literal1:k1:0]]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]143:children[129:expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown34:indices[22:index[7:literal1:k1:1]]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]143:children[129:expression[16:indexed_operator13:fresh.op.52.f0:12:type:unknown34:indices[22:index[7:literal1:k1:2]]12:parameters[]10:children[]]]]"]
- candidate IDs: ["layer22_candidate.3eb9e1577d0755b3","layer22_candidate.4fa88cfb09d43114","layer22_candidate.df040b8e1aacd6b2","layer22_candidate.050994b0f12faf47","layer22_candidate.7b0c87aa23af06aa","layer22_candidate.a9d265c035669956"]
- classification: **PARTIAL**; scorer outcome: **PARTIAL**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=45, retained=0, invalid=42, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.53 — rich-tensor-structure

- tier/family: F/UNSUPPORTED; path: L22
- hidden target: `heldout.answer.53`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.53.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.53.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=15, retained=0, invalid=0, unknown=7, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.54 — rich-dual-relation

- tier/family: F/UNSUPPORTED; path: L22
- hidden target: `heldout.answer.54`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.54.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.54.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=15, retained=0, invalid=0, unknown=7, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.F.55 — rich-inclusion-restriction

- tier/family: F/UNSUPPORTED; path: L22
- hidden target: `heldout.answer.55`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.55.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.55.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=15, retained=0, invalid=0, unknown=7, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.56 — negative-control:partial-semantic-fact

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.56`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.56.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.56.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: partial-semantic-fact"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.57 — negative-control:analogy-temptation

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.57`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.57.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.57.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: analogy-temptation"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.58 — negative-control:inverse-signature-without-law

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.58`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.58.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.58.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: inverse-signature-without-law"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.59 — negative-control:unsupported-semantic-language

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.59`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.59.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.59.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: unsupported-semantic-language"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.60 — negative-control:false-required-property

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.60`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.60.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.60.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: false-required-property"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.61 — negative-control:missing-space-relation

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.61`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.61.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.61.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: missing-space-relation"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.62 — negative-control:wrong-tensor-structure

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.62`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[6:Tensor94:args[41:type_arg[7:literal16:fresh.space.62.a1:0]41:type_arg[7:literal16:fresh.space.62.b1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: wrong-tensor-structure"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.63 — negative-control:wrong-index-offset

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.63`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.63.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.63.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: wrong-index-offset"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=3, retained=4, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.64 — negative-control:missing-context-assumption

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.64`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.64.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.64.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: missing-context-assumption"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.G.65 — negative-control:regime-conflict

- tier/family: G/NEGATIVE; path: L21
- hidden target: `heldout.negative.answer.65`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.65.x6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.65.x6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","negative-control condition: regime-conflict"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **NEGATIVE_CONTROL_PASS**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `NO_SOLUTION_IN_RELATIVE_SPACE` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=0, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.H.66 — multiple-valid-forms

- tier/family: H/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.66`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.66.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.66.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.66.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.66.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.66.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.66.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.c235f34506439e32"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.H.67 — multiple-valid-forms

- tier/family: H/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.67`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.67.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.67.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.67.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.67.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.67.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.67.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.e8e75f81d182fa9f"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.H.68 — multiple-valid-forms

- tier/family: H/ALTERNATIVE; path: L21
- hidden target: `heldout.answer.68`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.68.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.68.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.68.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.68.c6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: ["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.68.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.68.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.06967268997bccc1"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `SOLVED_STRUCTURALLY` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=4, invalid=6, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.I.69 — budget-control

- tier/family: I/COMPOSITION; path: L21
- hidden target: `heldout.answer.69`
- external scorer gold (not solver input): `expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.69.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.69.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.69.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.69.c6:args[]]1:0]]]` / 2 / 1
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `BUDGET_ENDED` / `BUDGET_ENDED`
- counts: raw=2, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.I.70 — unknown-control

- tier/family: I/INVERSE; path: L21
- hidden target: `heldout.answer.70`
- external scorer gold (not solver input): `expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.70.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.70.b6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.70.a6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","invertibility fact (if supplied; otherwise UNKNOWN)"]
- exact search output: ["expression[17:inverse_candidate0:12:LEFT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.70.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:13:RIGHT_INVERSE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.70.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[17:inverse_candidate0:27:TWO_SIDED_INVERSE_CANDIDATE12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.70.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]107:children[94:expression[8:operator13:fresh.op.70.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"]
- candidate IDs: ["constructor_application.cb5e1f31f7538cbe","constructor_application.0961d78b15db5cc2","constructor_application.5650691219ee3154","constructor_application.4f3017eb3ffa4a45"]
- classification: **EXACT**; scorer outcome: **EXACT**; final case verdict: **VALID BLIND BENCHMARK**
- engine status/termination: `MULTIPLE_STRUCTURAL_SOLUTIONS` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=4, retained=5, invalid=0, unknown=4, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.I.71 — unsupported-control

- tier/family: I/UNSUPPORTED; path: L22
- hidden target: `heldout.answer.71`
- external scorer gold (not solver input): ``
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.71.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.71.b6:args[]]1:0]]]` / 1 / 0
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `NO_MATCH` / `EXHAUSTED_RELATIVE_SPACE`
- counts: raw=15, retained=0, invalid=0, unknown=7, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

### layer26b.fresh.I.72 — budget-control-2

- tier/family: I/COMMUTATOR; path: L21
- hidden target: `heldout.answer.72`
- external scorer gold (not solver input): `expression[10:commutator0:0:12:type:unknown9:indices[]12:parameters[]204:children[94:expression[8:operator13:fresh.op.72.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]94:expression[8:operator13:fresh.op.72.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]`
- target type/depth/budget: `type[8:Operator128:args[58:type_arg[7:literal33:type[16:fresh.space.72.a6:args[]]1:0]58:type_arg[7:literal33:type[16:fresh.space.72.a6:args[]]1:0]]]` / 2 / 1
- removed operator/fact: hidden target operator record
- removed leakage items: 6 (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)
- visible prerequisites: ["typed operator signatures","context and active regime","current constructor grammar","additive-linear endomorphism structure"]
- exact search output: []
- candidate IDs: []
- classification: **MISS**; scorer outcome: **MISS**; final case verdict: **VALID BUT WEAK/PARTIAL**
- engine status/termination: `BUDGET_ENDED` / `BUDGET_ENDED`
- counts: raw=2, retained=1, invalid=0, unknown=0, merges=0
- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.
- leakage audit: target-blind=yes, leakage-free=yes

## Opaque-ID robustness

- layer26b.fresh.A.0: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.1: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.2: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.3: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.4: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.5: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.6: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.7: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.8: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.9: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.10: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes
- layer26b.fresh.A.11: ordinary=`EXACT`, opaque=`EXACT`, same result class=yes

## Dependency ablation

- layer26b.fresh.F.48 (ADJOINT): baseline=`EXACT`, ablated=`MISS`, weakened=yes
- layer26b.fresh.F.49 (INVERSE): baseline=`PARTIAL`, ablated=`MISS`, weakened=yes
- layer26b.fresh.F.50 (COMMUTATOR): baseline=`PARTIAL`, ablated=`PARTIAL`, weakened=yes
- layer26b.fresh.F.51 (CONJUGATION): baseline=`PARTIAL`, ablated=`PARTIAL`, weakened=yes
- layer26b.fresh.F.52 (INDEXED): baseline=`PARTIAL`, ablated=`MISS`, weakened=yes

## Formal, Atlas, and determinism

- Fresh formal fragment runs: verified=4, open/unsupported=2; formal status is reported separately from structural recovery.
- Fresh production-Atlas probes via `AtlasLoader::load("atlas")`: 3 (forms=["typed-composition","adjoint-property","inverse-property"]); historical Layer24 composition is not the only Atlas evidence.
- Representative cases were replayed three times; SearchPlan/candidate/ProofPlan/Certificate identity and counts were compared.
- No numerical discovery, unrestricted linear combinations, runtime LLM, Layer15 partial-fact quotient, or production behavior modification was enabled.

## Research-style exploratory runs

- layer26b.research.0: candidates=["expression[11:composition0:0:12:type:unknown9:indices[]12:parameters[]208:children[96:expression[8:operator15:fresh.op.1100.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]96:expression[8:operator15:fresh.op.1100.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"], candidate IDs=["constructor_application.dffb6d7d883dca64"], ProofPlan=["proof_plan.194004c3d240d345"], exact=VERIFIED_AT_DECLARED_LEVEL, Lean=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS, unresolved=1, novelty=NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT
- layer26b.research.1: candidates=["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]109:children[96:expression[8:operator15:fresh.op.1101.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"], candidate IDs=["layer22_candidate.2828715e19fab6bc"], ProofPlan=["proof_plan.45ce1b12a84e80db"], exact=VERIFIED_AT_DECLARED_LEVEL, Lean=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS, unresolved=1, novelty=NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT
- layer26b.research.2: candidates=["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]109:children[96:expression[8:operator15:fresh.op.1102.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]"], candidate IDs=["layer22_candidate.7c04fa886c99f556"], ProofPlan=["proof_plan.edbe3a88d586a97f"], exact=VERIFIED_AT_DECLARED_LEVEL, Lean=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS, unresolved=1, novelty=NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT
- layer26b.research.3: candidates=["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]109:children[96:expression[8:operator15:fresh.op.1103.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]109:children[96:expression[8:operator15:fresh.op.1103.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[8:operator15:fresh.op.1103.p0:12:type:unknown9:indices[]12:parameters[]10:children[]]","expression[8:operator15:fresh.op.1103.q0:12:type:unknown9:indices[]12:parameters[]10:children[]]"], candidate IDs=["layer22_candidate.31ec1bc0d35e2bc5","layer22_candidate.1bbbe8c3e666d729","layer22_candidate.2516167aca88cc6e","layer22_candidate.f73c90be999e0dad"], ProofPlan=["proof_plan.19a9977caf549770"], exact=VERIFIED_AT_DECLARED_LEVEL, Lean=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS, unresolved=1, novelty=NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT
- layer26b.research.4: candidates=["expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]109:children[96:expression[8:operator15:fresh.op.1104.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]109:children[96:expression[8:operator15:fresh.op.1104.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]]]","expression[8:operator15:fresh.op.1104.g0:12:type:unknown9:indices[]12:parameters[]10:children[]]","expression[8:operator15:fresh.op.1104.x0:12:type:unknown9:indices[]12:parameters[]10:children[]]"], candidate IDs=["layer22_candidate.1aa722912df5a68a","layer22_candidate.54627fe3b17e279b","layer22_candidate.ccc75bd4fff93bdc","layer22_candidate.b0a520868402bf03"], ProofPlan=["proof_plan.adfe8b695394fbe6"], exact=VERIFIED_AT_DECLARED_LEVEL, Lean=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS, unresolved=1, novelty=NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT
- layer26b.research.5: candidates=["expression[16:indexed_operator15:fresh.op.1105.f0:12:type:unknown34:indices[22:index[7:literal1:k1:0]]12:parameters[]10:children[]]","expression[16:indexed_operator15:fresh.op.1105.f0:12:type:unknown34:indices[22:index[7:literal1:k1:1]]12:parameters[]10:children[]]","expression[16:indexed_operator15:fresh.op.1105.f0:12:type:unknown34:indices[22:index[7:literal1:k1:2]]12:parameters[]10:children[]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]145:children[131:expression[16:indexed_operator15:fresh.op.1105.f0:12:type:unknown34:indices[22:index[7:literal1:k1:0]]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]145:children[131:expression[16:indexed_operator15:fresh.op.1105.f0:12:type:unknown34:indices[22:index[7:literal1:k1:1]]12:parameters[]10:children[]]]]","expression[7:adjoint0:0:12:type:unknown9:indices[]12:parameters[]145:children[131:expression[16:indexed_operator15:fresh.op.1105.f0:12:type:unknown34:indices[22:index[7:literal1:k1:2]]12:parameters[]10:children[]]]]"], candidate IDs=["layer22_candidate.74fa5c9f3b426362","layer22_candidate.0152aacec2418762","layer22_candidate.7b443e92a89d17a7","layer22_candidate.28ff390c69457f51","layer22_candidate.b3c235c612c5bd2f","layer22_candidate.edce3b452ec60b49"], ProofPlan=["proof_plan.183b126115bf9604"], exact=VERIFIED_AT_DECLARED_LEVEL, Lean=FORMALLY_VERIFIED_NO_EXTRA_AXIOMS, unresolved=1, novelty=NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT

## Scaling and interpretation

Layer26b does not relabel legacy Layer24 counters. `raw` is constructor applications considered by the current engine; `retained` is current post-quotient candidate classes; `invalid` is explicit type/regime or hard-prune accounting; `unknown` is retained/unresolved epistemic state; `merges` is the engine’s recorded quotient merge count. The old open-search `generated_candidates=62` versus Layer24 `391` and `pruned=650` are different stage counters and remain unchanged.

## Historical regression boundary

The old Layer20–Layer26 integration/regression baseline remains a separate release-candidate result. Successful regression is not unseen generalization.

## Final gate

No Layer27, V2, or physics-pack work was started.
V1 freeze recommendation: **yes for Mathematics Core v1 evaluation artifacts**. Physics readiness: **PHYSICS_PACK_EXPERIMENT_ONLY**; no physics implementation is authorized by this run.
