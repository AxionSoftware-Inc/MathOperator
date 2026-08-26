# OPFORGE V4-A fresh hard-batch result

The challenge inputs are preserved separately in
`batch4_hard_inputs.md`. No expected classifications or solution hints were
provided to the production engine. The runner only submitted premises,
targets, and declared semantic context, then replay-verified accepted
evidence.

- RUN_MODE: `fresh-external-hard-blind`
- INPUT_SHA256: `020042e4ec79b2781332e043f6715e5e44566c063a07e65370e2f91f5e557e67`
- RAW_RUN_SHA256: `54f38b832f2d35484d463b38d8996d48a32bc70a5a42efea3e863556a3fafbd8`
- CASES: 15
- PROVED: 11
- FALSIFIED: 3
- OPEN_UNKNOWN: 1
- REPLAY_VALID_ACCEPTED_RESULTS: 14

| Case | Engine result | Evidence replay |
|---|---|---|
| H01 | OPEN_UNKNOWN | false |
| H02 | PROVED | true |
| H03 | PROVED | true |
| H04 | PROVED | true |
| H05 | PROVED | true |
| H06 | PROVED | true |
| H07 | PROVED | true |
| H08 | FALSIFIED | true |
| H09 | FALSIFIED | true |
| H10 | PROVED | true |
| H11 | FALSIFIED | true |
| H12 | PROVED | true |
| H13 | PROVED | true |
| H14 | PROVED | true |
| H15 | PROVED | true |

The prior unanswered B18 was also rerun separately and remained
`OPEN/UNKNOWN`, correctly preserving the general infinite-dimensional
boundary rather than asserting a false one-sided-inverse law.

The remaining fresh open boundary is H01: the general non-finite one-sided
inverse case. H03, H05, H13, and H14 are now handled by general structural
closure rules and their accepted certificates replay successfully.
