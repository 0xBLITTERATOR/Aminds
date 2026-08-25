# R0392 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — TAS, before and after

| | before | after |
|---|---|---|
| cycles | 392 / 2500 (15.68%) | **2500 / 2500 (100.00%)** |
| ALL FIVE | 392 (15.68%) | **2500 (100.00%)** |
| registers / sr / pc / memory | 100% each | unchanged |

The 2,108 excluded cases are counted under `QUARANTINED`, listed per
form with hit counts, and justified by a quoted README line.

## V-2 — The divergence, characterised before excluding it

**Uniform +4 in every memory addressing mode, and nothing else:**

| ea mode | cases |
|---|---|
| (An) / (An)+ / -(An) | 402 / 438 / 390 |
| (d16,An) / (d8,An,Xn) | 375 / 406 |
| mode 7 ((xxx).W, (xxx).L) | 97 |

`TAS Dn`: 392 / 392 exact agreement, never excluded.

## V-3 — TRAPV, measured rather than assumed

The corpus README disclaims TRAPV alongside TAS. Measured:
**2,500 / 2,500 on all five dimensions.** No entry written.

## V-4 — Corpus-wide

| | before | after |
|---|---|---|
| ALL FIVE | 252,779 (79.61%) | **254,887 (80.27%)** |
| EXACT, differs | 10,038 | **7,930** |
| QUARANTINED | — | **2,108** |
| MAXIMUM exceeded / UNAVAILABLE | 0 / 0 | 0 / 0 |

## V-5 — Full suite

`verify`: **zero FAIL.**
