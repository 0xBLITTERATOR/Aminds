# R0528 (+ R0530's repeat) — Gate 4 on the board: Francesco's sitting, 2026-10-07

Bare-Metal Target Validation by Francesco; analysis by the orchestrator.

## Part 1 — `r0530-bench` (`9467c787014fd9ab…`), `logs/r0528_P1.log` (sha256 4f17838dffdecbe3…; Francesco saved it as `logs/r0529_C.log`, overwriting R0529's capture C, which had been analysed and recorded in R0529's sitting record; the orchestrator copied it under the planned name)

- Fresh `wbtest.adf` (`921ccb7e…`); `makedir df0:A`, `makedir df0:B`: `gen` 0→10, `wt_commits` 9, `wt_sectors` 10, `wt_failures=0`.
- **Power cycle: Workbench booted to the end** on the written diskette (loaded as `1d62d09e…`) — **R-WB1-BOARD: CLOSED**, the R0530 fix confirmed on the board.
- Swap to *State of the Art* (eject at field 4027, insert at 4127, 100 fields empty) and Ctrl-Amiga-Amiga: the control run.
- **Found afterwards** (Francesco rebooted on `wbtest.adf` without a capture and the Shell icon was gone): the card's diskette (`~/Amiga_Floppy/card_wbtest_p1.adf`, `d433aa93…`) has the root's hash slot pointing to block 1584 while 1584 still holds the original content — the header of `A` never reached the card. Opened as **R0531** (investigation).

## Part 2 — `r0528-bench` (`e67a2ebcb9220751…`), `logs/r0528_P2.log` (sha256 daeb1c88d0f0fb15…; saved as `0528_P2.log`, renamed)

- *State of the Art* from power-on, then a swap and Ctrl-Amiga-Amiga to Workbench.
- **Francesco: no new artefact** — the usual artefacts and tearing, present on the previous kernel too. **R0528's visual acceptance (Form H, "nothing new to see or hear") is met.**
- `pres_inline=0` throughout (R-PRES-FULL not triggered); `pres_peak` up to 199 rows / 706 samples of 512 / 4,096.
- **Cost:** `ratio` against Part 1's control at the same `t=` (24 status lines, t = 5–120 s): mean **−2.6 points**, steady state (t ≥ 65 s) **−2.2 points**. Caveat (attempt 3's note 4): Part 1's run started after a warm Ctrl-Amiga-Amiga reset, Part 2's from power-on, so "the same `t=`" is approximate. **R-PRES-COPY's trigger (one point or more below the control) fires**: the remedy, the window-only copy, is a release of its own (§28.3), opened as **R0532**.

## Register

- **R-WB1-BOARD: CLOSED** (Part 1).
- **R-PRES-COPY:** figure recorded (−2.2 to −2.6 points); trigger fired → R0532.
- **R-PRES-FULL:** not triggered (`pres_inline=0`).
