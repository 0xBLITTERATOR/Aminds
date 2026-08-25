# R0397 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

Documentation-only release; the figures below are the campaign's closing
state, re-measured for this record rather than copied forward.

## V-1 — Host suite

`verify`: **25,518 PASS, zero FAIL.** MCL68: `ALL_DONE`.

## V-2 — Reference corpus, all 127 families

| | |
|---|---|
| cases read / refused / unparsed | **317,500 / 0 / 0** |
| ALL FIVE | **254,887** |
| EXACT, equal | 251,694 |
| EXACT, differs | 7,930 |
| MAXIMUM, corpus within | 4,276 |
| **MAXIMUM, corpus above** | **0** |
| CONVENTION (entry costs) | 51,492 |
| **UNAVAILABLE** | **0** |
| QUARANTINED (oracle disclosed) | 2,108 |

## V-3 — The three that are zero, and why each matters

- **refused 0** — every family in the corpus decodes (R0387).
- **UNAVAILABLE 0** — every execution publishes a figure (R0391).
- **MAXIMUM exceeded 0** — no tabulated maximum is falsified anywhere
  in 317,500 cases (visible only since R0389).
