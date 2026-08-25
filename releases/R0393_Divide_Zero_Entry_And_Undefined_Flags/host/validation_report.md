# R0393 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Full suite

`verify`: **25,470 PASS, zero FAIL.** MCL68: `ALL_DONE`.

## V-2 — The six new entry-cost assertions

| form | expected | result |
|---|---|---|
| `DIVU.W Dn` by zero | EXACT 38(4/3) | PASS |
| `DIVU.W (An)` by zero | EXACT 42(5/3) | PASS |
| `DIVS.W Dn` by zero | EXACT 38(4/3) | PASS |
| `DIVS.W (xxx).L` by zero | EXACT 50(7/3) | PASS |

Each also asserts `pc == 0x400`, proving the vector-5 handler was
actually entered.

## V-3 — No oracle covers this

Every DIVU and DIVS case in the corpus was inspected for the vector
address it reads. **The only address read is 12 (Address Error).**
There is no divide-by-zero case in either family, so the corpus figures
are unchanged by this release and could not have detected the defect.

## V-4 — The `sr` investigation

| | DIVU | DIVS |
|---|---|---|
| divergences on a **defined** bit | **0** | **0** |
| X affected | **0** | **0** |
| non-overflow cases | 755, all agree | 356, all agree |
| divergences (all overflow, N/Z only) | 585 | 874 |

Breakdown of the divergences by bit — nothing outside N and Z:

| | DIVU | DIVS |
|---|---|---|
| N only | 202 | 286 |
| Z only | 182 | 307 |
| N and Z | 201 | 281 |

## V-5 — Figures deliberately unchanged

DIVU `sr` 76.60%, DIVS `sr` 65.04%. These are the fraction of overflow
cases in which two legal realisations of "undefined" coincide, not a
defect measurement. Moving them would violate R0367 S-6.
