# R0525 (+ R0524) — Gate 4 on the board: Francesco's sitting, 2026-10-04

Bare-Metal Target Validation by Francesco; analysis by the orchestrator.
Images from the clean commit `1a040dfa`: `r0525-hash` (`bea1f92ef74e65b6…`)
and `r0525-bench` (`373789beeb397845…`, disk `wbtest.adf`). Comparison
exporter and oracle: `build-r0525-cmp/`.

## Part A, first capture — `logs/r0525_A.log` (844,876 B, sha256 b546e18cd18e2301…)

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
  or the Pico. Francesco is repeating Part A.
