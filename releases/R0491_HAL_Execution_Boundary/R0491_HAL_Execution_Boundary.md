# R0491 — DTP Research Release E: the HAL and the execution boundary

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter E), after
R0490 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §8, §17 E)

Does the HAL and the ARM64 execution architecture preserve, enable, limit
or obscure the temporal ownership A–D found in the machine model? Every
constraint classified historical / Aminds-architectural / execution (§8 G).

## Gate 0

The boundaries are R0485 E3's coarse exits; what this release adds is the
code-level enumeration of every HAL contact with its cadence, the board
cost of each from the committed R-PO ladder (R0467's capture), the
classification, and the execution facts that bound Class C/D (one core in
use; the join latency unmeasurable until an SMP Bring-Up release). No
instrument of its own: the figures are earlier captures cited by file and
line, and counts derivable from the code's constants and R0490's step
counts. Sources consulted at the line: `guest.c`, `main.c`, `am_fb_rpi4.c`,
`am_audio_rpi4.h`, `uart0.c`, `boot.S`, `am_bus.h`; ADR-0044 D5, ADR-0046,
ADR-0052 D1/D2/D3/A1, ADR-0056 C-AD1/D4, ADR-0059 D3/A2, ADR-0034 D3; the
execution document Sec. 5, 6, 10, 11, 13, 14, 21.1 and `:1819–1823`; R0485
E3/§5/§6/7.15–7.17; R0486 §2/B1; R0490 §2.1/§2.3/§3.5/§3.6/F-D7. Model in
force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/hal_execution_boundary.md`, revision 1. Citation pass (DTP-3, DTP-6):
every line cited was re-read at HEAD on 2026-09-23 — `boot.S:24–31`;
`guest.c:345`, `:737`, `:826`, `:850–854`, `:915`, `:930`; `main.c:1003`,
`:2181`; `am_fb_rpi4.c:566`; `am_audio_rpi4.h:55`, `:78`; `uart0.c:83–100`;
`am_bus.h:269`, `:558`; the execution document `:1819–1823`;
`releases/R0467_Drive_Tick_Cost/docs/evidence/uart_rtf3_after.txt:188–230`;
R0485 `temporal_model_inventory.md` §5's loop row and `:294`; R0486 §2;
R0490 §2.1 and §2.3.

## Gate 2 — blind review

`docs/gate2_blind_review.md`, attempt 1 pending on revision 1.

## Status

Revision 1 written 2026-09-23; blind review pending.
