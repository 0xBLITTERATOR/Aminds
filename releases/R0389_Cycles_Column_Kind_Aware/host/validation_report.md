# R0389 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,460 PASS, zero FAIL.** MCL68: `ALL_DONE`.

## V-2 — Re-baselining warning

The cycles and ALL FIVE columns changed meaning in this release.
**Pre-R0389 figures are not comparable with post-R0389 figures.** The
old ones counted every disclosed maximum and every faulting case as a
cycle divergence.

## V-3 — Corpus-wide, after

| | |
|---|---|
| cases / refused / unparsed | 317,500 / 0 / 0 |
| ALL FIVE | 252,779 (79.61%) |
| EXACT, equal | 251,694 |
| EXACT, differs | 10,038 |
| MAXIMUM, corpus within | 4,276 |
| **MAXIMUM, corpus above** | **0** |
| CONVENTION | 51,491 |
| **UNAVAILABLE** | **1** |

## V-4 — The three families the brief named

BCHG, BCLR, BSET: **100.00% on all five dimensions**, each. 6,288 of
7,500 exact agreements; the other 1,212 are starred maxima the corpus
stays within. No defect existed.

## V-5 — DIVS

| | before | after |
|---|---|---|
| kind NONE after a successful execution | 1,162 / 2,500 | **0** |
| cycles not contradicted | 1,338 (53.52%) | **2,500 (100.00%)** |

## V-6 — Deliberately unchanged

`ADDQ.W #imm,An` (118 cases) and `ANDI.L #imm,Dn` (19) keep the
manual's figures. Both are flagged cells awaiting a page image this
environment cannot produce; neither was moved toward the oracle
(R0367 S-6).
