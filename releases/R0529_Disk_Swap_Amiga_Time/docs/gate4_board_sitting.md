# R0529 — Gate 4 on the board: Francesco's sitting, 2026-10-05

Bare-Metal Target Validation by Francesco; analysis by the orchestrator.
Kernel `r0529-bench` (`423e3167e501d417…`, `disk=wbtest.adf`), from the clean
commit `b0e17550`. Card: `/aminds/disks/` held two copies only, `wbtest.adf`
and `swapb.adf` (Bubble Bobble, sha256 `782971fe…`); his own diskettes parked
in a subdirectory (ignored by the catalogue).

## Capture 1 — `logs/r0529_B.log` (sha256 33f0dbd828375f8e…): the power cycle (R-IC-DISKPC), then a hang

- First boot loaded `wbtest.adf` with sha256 `563de926…` — **not** the fresh
  copy of `Wb13_1.adf` (`921ccb7e…`) the sheet asked for (an earlier copy was
  on the card). `makedir df0:A`, `makedir df0:B`: `gen` 0→11, `wt_commits`
  10, `wt_sectors` 11, `wt_failures=0`.
- **Power cycle:** the second boot loaded `wbtest.adf` as written
  (`cd013e91…`). Francesco copied it to the host
  (`~/Amiga_Floppy/card_wbtest_hang.adf`, `cd013e91…`): its root directory holds
  **A and B** (25 entries against the original's 23) — **R-IC-DISKPC: the
  write-through persisted the guest's writes across a power cycle on the board.**
- **The second boot hung** at Workbench's AmigaDOS window ("[CLI 2]"): from
  about t=50 s the drive sits at cylinder 47 with the motor on and nothing
  moves for 250 s. **Reproduced on the host, identically on the new machine
  and on the Frozen Reference** (`refexport` and `refexport_new` on a copy of
  the card's file: F lines identical, the frame constant from field 1,808 to
  6,000; a fresh `Wb13_1.adf` reaches the golden's quiescent frame) — so the
  cause is the diskette's content, not R0529 nor the new machine. The guest's
  first session rewrote twelve blocks; among them `Expansion/.info`'s header
  now gives a size of 16 bytes where the original's is 1,405 — the prime
  suspect. This is **R-WB1** (September: Workbench stuck after a
  write-then-reboot, never reproduced until now), now reproducible on the host
  with a known diskette.

## Capture 2 — `logs/r0529_C.log` (sha256 0845912f17be1101…): the swap (R-IC-SWAPTIME)

- Fresh copy at boot (`wbtest.adf` `921ccb7e…`). `makedir df0:Cbis`: `gen`
  0→5, `wt_commits` 5, `wt_failures=0`.
- **Gesture 1:** `[R0529] eject at field 8887` → `loaded swapb.adf … 782971fe…`
  → `insert at field 8987: swapb.adf (100 fields empty) insert_us=3878`. The
  status line inside the interval shows `chng=1`. Francesco: the Shell window
  flashes and a new diskette icon appears on the Workbench screen (the
  incoming volume) — the guest saw the change, as on a real Amiga.
- **Gesture 2:** eject at 11097 → `wbtest.adf` loaded with `5056324d…` (the
  written copy) → insert at 11197 (100 fields). `dir df0:` showed `Cbis`.
- **Two gestures, two swaps** (no burst; R-SW-BURST not reproduced).
- The card's files afterwards: **`swapb.adf` = `782971fe…`, unchanged — no
  crossing**; `wbtest.adf` = `5056324d…`, its root holding the new `Cbis`.
- Step 6 (the optional immediate swap) was not run: R-SW-LOSS stays tested on
  the host only.

## Register

- **R-IC-SWAPTIME: CLOSED** (capture 2: the drive empty for exactly 100
  fields at each swap, the guest saw the change, the incoming copy unchanged).
- **R-IC-DISKPC: CLOSED** (capture 1: A and B on the card after the power
  cycle).
- **R-SW-BURST:** not reproduced (two gestures, two swaps); stays open with its
  trigger.
- **R-WB1:** reproduced on the host with `card_wbtest_hang.adf` on both
  machines — reopened for investigation (owner: the milestone; a release of
  its own, §28.3).
