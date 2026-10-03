# RESET instructions and machine resets in the three golden runs (2026-10-03)

Instrument `resetcount.c` (scratch, kept as evidence): the Reference
machine stepped over the full golden runs, counting rising edges of
`cpu.reset_line` (the `RESET` instruction) and timing rewinds (machine
resets). No input script, as the golden runs.

| title | fields | steps | `RESET` instructions | timing rewinds |
|---|---|---|---|---|
| State of the Art | 12,800 | 77,488,736 | **0** | 0 |
| Capricorn One | 12,000 | 94,570,418 | **0** | 0 |
| Workbench 1.3 | 6,000 | 358,973,771 | **0** | 0 |

ADR-0066 D3's disclosure (the Reference stamps a `RESET` instruction's row
`vpos` 0) therefore has no instance in the acceptance set; the hypothesis
from the ROM bytes is confirmed on the trace. The exporter's
Reference-stamp rule stays specified for titles outside the set.
