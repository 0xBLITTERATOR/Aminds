# R0391 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Page images against the stored matrices

`216 printed cells verified — PASS, every cell matches the page images.`

192 matrix cells (two `[12][8]` tables) plus 24 MOVEA constants holding
the `An` column. Before the fix the check reported **191/192 on the
matrix, the single difference being the withheld `{0,0,0}` cell against
the page's `32(5/2)`** — that is, the images confirmed everything
already stored and supplied only the missing value.

## V-2 — Full suite

`verify`: **25,460 PASS, zero FAIL**, including the new check.
MCL68: `ALL_DONE`.

## V-3 — Corpus-wide

| | before | after |
|---|---|---|
| **UNAVAILABLE** | 1 | **0** |
| cases | 317,500 | 317,500 |
| EXACT equal / differs | 251,694 / 10,038 | unchanged |
| MAXIMUM within / **exceeded** | 4,276 / **0** | unchanged |

MOVE.l alone: cycles **100.00% not contradicted**, zero EXACT
differences, zero UNAVAILABLE.

## V-4 — The evidence has a limit, stated

The corpus's only `23FA` case takes an Address Error and moved from the
`UNAVAILABLE` bucket to `CONVENTION`, not to an agreement. **It never
exercises the cell.** The page image is the sole evidence for
`32(5/2)`; the corpus neither confirms nor contradicts it.
