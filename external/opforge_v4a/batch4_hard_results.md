# OPFORGE V4-A fresh hard-batch result

The challenge inputs are preserved separately in
`batch4_hard_inputs.md`. No expected classifications or solution hints were
provided to the production engine. The runner only submitted premises,
targets, and declared semantic context, then replay-verified accepted
evidence.

- RUN_MODE: `fresh-external-hard-blind`
- INPUT_SHA256: `020042e4ec79b2781332e043f6715e5e44566c063a07e65370e2f91f5e557e67`
- RAW_RUN_SHA256: `d26614c3ea5c2f51e5805a677ff4c99684484544306e17d8bb4237ed5d2bf7b5`
- CASES: 15
- PROVED: 7
- FALSIFIED: 3
- OPEN_UNKNOWN: 5
- REPLAY_VALID_ACCEPTED_RESULTS: 10

| Case | Engine result | Evidence replay |
|---|---|---|
| H01 | OPEN_UNKNOWN | false |
| H02 | PROVED | true |
| H03 | OPEN_UNKNOWN | false |
| H04 | PROVED | true |
| H05 | OPEN_UNKNOWN | false |
| H06 | PROVED | true |
| H07 | PROVED | true |
| H08 | FALSIFIED | true |
| H09 | FALSIFIED | true |
| H10 | PROVED | true |
| H11 | FALSIFIED | true |
| H12 | PROVED | true |
| H13 | OPEN_UNKNOWN | false |
| H14 | OPEN_UNKNOWN | false |
| H15 | PROVED | true |

The prior unanswered B18 was also rerun separately and remained
`OPEN/UNKNOWN`, correctly preserving the general infinite-dimensional
boundary rather than asserting a false one-sided-inverse law.

Fresh open boundaries are H03 (higher-degree similarity closure), H05
(three-way normal-sum closure), H13 (normal nilpotent consequence at a
nontrivial target power), and H14 (three-factor normal-product closure), plus
H01’s intentionally non-finite one-sided inverse case.
