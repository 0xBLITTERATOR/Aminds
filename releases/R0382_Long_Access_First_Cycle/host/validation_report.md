# R0382 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,446 PASS, zero FAIL.** MCL68: `ALL_DONE` at 1,611,724.

## V-2 — Access address, before and after, all 127 families

| | before | after |
|---|---|---|
| agree | 45,695 (96.4%) | **47,389 (100.0%)** |
| differ | **1,694** | **0** |

Per family: ADDX.l 797/797, SUBX.l 791/791, MOVE.l 1468/1468,
CLR.l 971/971.

## V-3 — The rule was measured on non-faulting cases

Access **order** at `-(An)` for a long, from the corpus's transaction
logs where the sequence completes: ordinary read first at `An−4`
(MOVEA.l 160/160, CLR.l's read 234/234); ordinary write first at `An−2`
(CLR.l's write 234/234); ADDX/SUBX first at `An−2` for both reads and
the write (344/344 each).

## V-4 — Unchanged, as they must be

SSW defined bits 1,022 differ; status register 1,047 differ; the
different-SSP count **135**, identical before and after — which is how
§7 establishes those 135 do not share this cause.

## V-5 — What this validates

That the access address now agrees with the reference corpus in every
comparable frame, on a rule measured from completed access sequences
rather than inferred from fault addresses.
