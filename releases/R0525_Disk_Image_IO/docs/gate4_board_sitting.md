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

## Part B — `logs/r0525_B.log` (41,562 B, sha256 33162c9828ba7574…): NOT completed; a disk was corrupted

Francesco: *"il sistema è andato in errore dopo che fatto la combinazione di
cambio disco per la terza volta, si è riavviato e adesso mi dice unable to
load Monkey_Island"*.

What the capture shows:
- `wbtest.adf` loaded at boot (sha256 `921ccb7e…`, the host's `Wb13_1.adf`).
  Entry A written at t≈130 s: `wt_commits` 0→4, `wt_sectors` 0→4,
  `wt_failures=0`, `gen` 0→4.
- Step 3 (entry C, then the swap at once): swaps to `MonkIsla.adf` (sha256
  `6069fb51…`, the hash the board printed for it in R0472's sitting 2) and,
  about 2 s later, to `Pang.adf`. Between the t=175 and t=180 status lines
  `gen` 4→8 and `wt_commits` 4→7, `wt_sectors` 4→8, `wt_max_stop_us=320963`.
- The catalogue walked on to `wbtest.adf`, reloaded with sha256 `381ae0d8…`
  (changed from `921ccb7e…`: the writes reached it).
- At t≈222 s one more swap → `MonkIsla.adf`, now loaded with sha256
  **`4dce5bf2…`, not `6069fb51…`: the card's copy of Monkey Island was
  modified** between its first insert (t≈176 s) and its second.
- From frame 11,863 the power LED blinks (a guest alert), the machine reboots
  (frame 12,174, Kickstart's screen), boots Monkey Island from df0, and the
  game reports that it cannot load.

Hypothesis (not yet evidenced — the card's files will decide): **the swap is
instantaneous in Amiga time.** Step 3 asked for the swap right after
`makedir C`, while the guest still had C's blocks to write (AmigaDOS's buffers
or trackdisk's track buffer, drive motor on). With no Amiga time between
eject and insert, the guest cannot see the diskette leave, and its pending
write for `wbtest.adf` lands on `MonkIsla.adf` — four sectors, around track
40 where both diskettes hold their root block — and the next eject decodes it
and the write-through persists it to `MonkIsla.adf` exactly as the guest
wrote it. A real user cannot swap a diskette in zero Amiga time; AmigaDOS
would see the change and ask for the volume back. If confirmed, the defect is
**pre-existing since R0479's swap gesture** (R0525's T-DIFF shows the same
device writes as HEAD), and **the sitting's step 3, written by the
orchestrator to reach the eject-decode path, provoked it**.

To decide: the card's `MonkIsla.adf` and `wbtest.adf` against the originals,
sector by sector (hashes only, no content in evidence).

### Part B — the hypothesis CONFIRMED by the card's files (2026-10-04)

Francesco copied the card's `MonkIsla.adf` and `wbtest.adf` to the host
(`~/Amiga_Floppy/card_MonkIsla.adf` `4dce5bf2…`, `card_wbtest.adf`
`f1f4f6ad…`) with his original `MonkIsla_orig.adf` (`6069fb51…`, the hash of
the first load). He added: the directory `C` already existed; he was creating
one named `C…something`. Compared sector by sector (hashes and AmigaDOS
structure counts only; no content in evidence):

- **Exactly two sectors of Monkey Island changed: blocks 1195 and 1196**,
  sectors 7 and 8 of track 54 head 0 — the cylinder the status line shows the
  guest on (`c54`) at the swap. **Each is byte-identical to `wbtest.adf`'s
  block at the same LBA**; the other nine sectors of that track are Monkey
  Island's own. So part of a write the guest was making to `wbtest.adf`'s track
  54 landed on `MonkIsla.adf`: the DMA write was in flight when the swap's eject
  happened, and with no Amiga time between eject and insert it continued onto
  the incoming diskette. The next eject decoded it into `MonkIsla.adf`'s bytes
  and the write-through persisted it there — faithfully, to the diskette in the
  drive.
- `wbtest.adf` on the card: 5 blocks changed against `Wb13_1.adf` (880, 1195,
  1573, 1584, 1585); its root directory holds 25 entries against the
  original's 23 — **`A` and the new `C…` directory are there**.

**Conclusion.** R0525's host half wrote what the guest wrote, to the file of
the diskette that was in the drive; no sector went to a wrong file by our
code, and no write failed. **The defect is the swap's zero Amiga time**,
present since R0479's gesture (T-DIFF: R0525's device writes are HEAD's): a
real hand cannot exchange a diskette in microseconds, so a real Amiga never
sees an in-flight write cross onto the next diskette. The sitting's step 3
(the orchestrator's instruction, to reach the eject-decode path) provoked it,
and it cost Francesco his card copy of Monkey Island (to be restored from his
original). Owner of the fix: a new release (§28.3), register row
**R-IC-SWAPTIME**. Part B's power cycle (step 7) was not reached: register row
**R-IC-DISKPC**, carried to that release's sitting.
