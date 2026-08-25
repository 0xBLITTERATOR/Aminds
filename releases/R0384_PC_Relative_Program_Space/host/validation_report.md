# R0384 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,446 PASS, zero FAIL.** Release configuration clean, zero
warnings. MCL68: `ALL_DONE` at 1,611,724.

## V-2 — SSW defined bits, before and after, all 127 families

| | before | after |
|---|---|---|
| agree | 46,367 (97.8%) | **47,389 (100.0%)** |
| differ | **1,022** | **0** |

## V-3 — The two-stage finding

The first pass reached **73**, not zero. The residue was MOVEM's
PC-relative forms, which read through a shared helper and so fell
outside a search for the wrappers. Threaded through that helper, MOVEM.w
and MOVEM.l both went to zero.

Recorded because a release working from the brief's figures rather than
from the instrument would have declared the job done at 73.

## V-4 — The campaign's frame state, complete

| field | divergences |
|---|---|
| SSW defined bits | **0** |
| access address | **0** |
| status register | 1,047 — R0381, no statable rule |
| IR, PC, 11 undefined SSW bits | 100%, out of scope on documentary grounds |

Frames agreeing on all three defined fields: **46,342 of 47,389, 97.8%**.
