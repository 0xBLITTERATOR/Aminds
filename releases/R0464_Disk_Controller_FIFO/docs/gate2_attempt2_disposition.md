# R0464 — Gate 2 attempt 2 on ADR-0031 Amendment A1: disposition of every finding

**Verdict.** Attempt 2 (`gate2_review_attempt2.md`, blind, Opus) returned
**FAIL on one narrow blocker**. The rules themselves were confirmed sound
by the reviewer's independent, wider model.

**Revision.** Amendment A1 revision 3 carries every repair. The rules are
unchanged, so they are not re-swept.

**Verified by the session before acceptance:**

- **B-1**, WinUAE `disk.cpp`, traced line by line:
  1. The `:4700` early return requires `DSKDMA_READ`.
  2. `:4705-4706` sets READ and calls `DISK_start`.
  3. `:4742`'s test then fails.
  4. `:4746-4747` calls `DISK_start` again.
- **C-1:** `am_chipset.c:5598-5600` clears `dsk_active` and `dsk_synced`
  together at completion.
- **C-5(a):** `:3164-3166` sets `dsk_datpend` for any accepted word,
  whether or not the controller is armed.
- **C-5(b):** `:3214-3218` has no `dsk_active` test.
- **m-1:** vAmiga `Memory.cpp:2417-2418`, fetched at the pin, sha256
  `46ca9ca8…`, routes the read to `peekDSKDATR()`, which returns 0
  (`DiskControllerRegs.cpp:20-24`).
- **m-3:** the `:5506-5513` ordering.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired.** WinUAE dissents **only on a read re-arm while active**. On a write re-arm while active both emulators clear. Corrected in A1.2 item 3, H-F3's grade, the Register row and A1.8. Also corrected: evidence §5's parenthetical and the Gate 0 §2 clear-points row. The attempt-1 disposition carries a note that its B-4.2 write half was itself wrong. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** Write completion clears `dsk_active` and `dsk_synced`, as ratified (`:5598-5600`). |
| C-2 | **Applied.** C-F1 and C-F2 are *"reachable only after a DMACON suspend that covers at least one disk slot while the transfer is active, at drive cadences of 76 CCK per word or slower"*. A1.5 uses the rule model as the oracle for each case. |
| C-3 | **Applied.** A1.3 states the sweep's real coverage: NTSC line model, suspend section a sample, lengths 1–3 at 112 CCK only. It cites the attempt-2 reviewer's independent model for PAL, NTSC, lengths 1–7/12/40/13,000/65,536 and 1.5 million irregular runs. It also states why a short length stands for a full track: the state is memoryless at each slot window. |
| C-4 | **Applied.** A1.2 item 2: same sites and same rule; in the write direction the values follow the new fetch cadence and lead the word being taken by up to two. A1.5 asserts the rule, and a Register row is added. |
| C-5 | **Applied.** Three changes are declared in the ADR, the Register and A1.8. (a) A word accepted while disarmed is no longer moved after arming (item 4). (b) A pending write word is no longer presented after a disarm (item 6). (c) A re-arm or disarm discards up to 3 queued words (item 3). |
| C-6 | **Applied.** Every A1.8 item has its why, its alternatives and its cost. The LENGTH 0 cost is 65,536 words (131,072 bytes) of DMA from DSKPT. |
| C-7 | **Applied.** A1.5 is cut down using the memoryless argument, and adds: write re-arm while active, direction change, disarm discarding, arming during a suspend, IPL presented after a `disk_output` DSKBLK, reset of every new field plus a two-machine `memcmp`, counter saturation, PAL and NTSC, C-5(a)(b), and `dsk_synced` after a write. |
| C-8 | **Applied.** The Gate 0 record carries "superseded by A1 revision 3" notes at H-F5 and §4, with its §2 and H-F3 rows corrected. The release document's Status, Scope (D2 and M-11 added) and WinUAE clear-point conditional are corrected. |
| C-9 | **Applied.** "No padding" is replaced: Gate 3 fixes the whole new disk block's order and asserts it with `offsetof` and `_Static_assert` beside `sizeof(am_machine_t)` (`src/hal/rpi4/main.c:150`). |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** The vAmiga citation is added, and vAmiga's CPU read of 0 is recorded as a dissent against CC-27. |
| m-2 | **Applied.** WinUAE starts its serializer at the first push, and never meets an empty FIFO because the line's requests are granted within 4 CCK. |
| m-3 | **Applied.** "Before any transfer (`:5506-5513`)". |
| m-4 | **Applied.** A Register row records the hybrid's grade. |
| m-5 | **Applied.** Item 5 notes that the ratified 16-bit wrap on a 14-bit field is itself unsourced, and is kept under §6.5. |

## Scope flags

| id | disposition |
|---|---|
| S-1 | **Registered on R0462** in the milestone ledger. Owner: R0462. Trigger: a Kickstart read failure through R0462 traced to a WORDSYNC read starting on an idle-set `dsk_synced`. If the fix changes validated behaviour, it is its own release under §28.3. |
| S-2 | **Applied to ADR-0061 revision 3.** The write abort on reset is credited to ADR-0023 D6 and ADR-0031's ratified reset lines. |
