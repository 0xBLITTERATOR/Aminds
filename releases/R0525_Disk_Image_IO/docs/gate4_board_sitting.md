# R0525 (+ R0524) — Gate 4 on the board: Francesco's sitting, 2026-10-04

Bare-Metal Target Validation by Francesco; analysis by the orchestrator.
Images from the clean commit `1a040dfa`: `r0525-hash` (`bea1f92ef74e65b6…`)
and `r0525-bench` (`373789beeb397845…`, disk `wbtest.adf`). Comparison
exporter and oracle: `build-r0525-cmp/`.

## Part A, first capture — `logs/r0525_A_first.log` (restored from the orchestrator's scratch copy after the repeat overwrote `logs/r0525_A.log`; 844,876 B, sha256 b546e18cd18e2301…)

- `[BM] medium_id=19ccdbd06cf7339f insert_us=4809` (the seeding copy now
  included, A2; R0522 read 3605).
- 9,593 valid `[BH]` lines, 0 `[BK]`; 273 events: 198 `joy sw`, 29 `key
  make`, 29 `key break`, 6 `key status`, 11 `pad status`; `in_refused` 0,
  no link errors.
- **`tools/board_compare.sh`: `PASS over 9593 fields (script 273 events, host
  9595 fields)`**, exit 0 (`logs/r0525_gate4_compare_A.log`) — the split input
  port (R0524) equal to the host on the board: **R-0524-BOARD's comparison
  passes**.
- **The Ctrl-Amiga-Amiga did not happen.** Francesco: no reset on the
  combination, also in a second try without unplugging the keyboard. The
  capture: `key make 63` (Ctrl) arrives many times, `01`, `4c`, `4e` arrive,
  but **no `66` or `67` (the Amiga keys) ever reaches the port** — in R0522's
  sitting the same firmware delivered `63`, `66`, `key reset`, `67`. The
  board's input path (`am_input_bridge.c`, `kbd_input.c`, `am_kbd_model.c`,
  the firmware) is byte-identical to R0522's (`git diff 3e73e4c6 HEAD`
  empty), and R0524's port dispatches whatever the bridge pushes (test_input_halves).
  The keys are lost upstream of the port: the keyboard (a Windows-key lock?)
  or the Pico. Francesco repeated Part A after "ho risolto" (the keyboard side; he did not say what it was).

## Part A, repeated — `logs/r0525_A.log` (1,140,242 B, sha256 a152adcc1d1b16d2…)

- 12,974 `[BH]` lines, 0 `[BK]`; 175 events: 154 `joy sw`, 5 `key make`, 5
  `key break`, 3 `key status`, 7 `pad status`, **1 `key reset`** — the
  Ctrl-Amiga-Amiga delivered as in R0522: `key make 66`, `key reset` at
  7385:84, `key make 67`.
- **`tools/board_compare.sh`: `PASS over 12339 fields (script 169 events, host
  12341 fields)`**, then `DAMAGED at field 12339`: about nine lines lost by the
  receiver at the end of the capture (`[BH] 12339` runs into `…H] 12348`), just
  before picocom terminated — transport damage, never a divergence (ADR-0070
  D6); exit 3 (`logs/r0525_gate4_compare_A2.log`).
- **R-0524-BOARD: CLOSED** — the split input port (R0524) equals the host run on
  the board over 12,339 fields with keyboard, joystick and one /KBRST.
- As the spec says, Part A is not evidence for the disk path (`gen=0`).
