# R0387 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,447 PASS, zero FAIL.** MCL68: `ALL_DONE`.

## V-2 — The two new families

| | ILLEGAL_LINEA | ILLEGAL_LINEF |
|---|---|---|
| refused | 0 | 0 |
| registers / sr / pc / memory / cycles | **2500/2500 each** | **2500/2500 each** |
| ALL FIVE | **100.00%** | **100.00%** |

First measurement, no iteration.

## V-3 — Gate 0 evidence, measured across all 5,000 cases

| | Line A | Line F |
|---|---|---|
| entry cost `length` | 34 in 2500/2500 | 34 in 2500/2500 |
| (reads, writes) | (4,3) in 2500/2500 | (4,3) in 2500/2500 |
| vector address read | $028 in 2500/2500 | $02C in 2500/2500 |
| pushed PC = faulting address | 2500/2500 | 2500/2500 |

Unanimous, and equal to Illegal Instruction's tabulated 34 (4/3) — the
corroboration described in the release document §1. The manual remains
the authority; this is agreement, not derivation from the oracle.

## V-4 — Corpus-wide

| | before | after |
|---|---|---|
| cases read | 317,495 | **317,500** |
| silently dropped | 5 | **0** |
| refusals | 5,000 | **0** |

All 127 families decoded.

## V-5 — Dispatch arithmetic

Predicted 1,514 / 54,024 / 11,512 from the two `0xF000` masks before
running; measured exactly those.

## V-6 — What this release does NOT establish

- Whether Kickstart 1.3 installs handlers for these vectors. Open, by
  decision; see docs/README.md.
- The two tests' recovered MOVEM.l cases fall in the address-error
  convention territory (X-C2) that MOVEM.l's memory and cycles columns
  already occupy. This release did not touch MOVEM and does not claim
  to have improved it — it only stopped hiding five of its cases.
