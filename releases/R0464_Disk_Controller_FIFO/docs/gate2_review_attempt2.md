# R0464 — Gate 2 Architecture Review, attempt 2 (blind), ADR-0031 Amendment A1 revision 2

- **Recorded as received.** This review came from the `gate-architecture-review`
  subagent (Opus 5) on 2026-09-15, and is reproduced faithfully with every
  finding and citation kept.
- **Effort** was not configured and is unknown.
- **Reviewed at commit `83195ea8`.**
- **Emulator sources** were re-fetched at the pins, and all hashes match.
  vAmiga `Memory.cpp` was also fetched.
- **The authoring sweep** was built and run, and reproduced exactly.
- **An independent event-driven model** of A1.2 as written was also run. It
  tracks word sequence numbers and covers:
  - PAL and both NTSC parities;
  - lengths 1–7, 12, 40, 13,000 and 65,536;
  - suspend windows classified by slot coverage;
  - re-arm while active (same direction, opposite direction, disarm then
    re-arm);
  - 60–99 CCK per word;
  - 1.5 million irregular-cadence runs.

  Its scratch files are in `scratchpad/m/`.

## Verdict: FAIL (one narrow blocker)

**The rules are sound.** They are lossless and keep order, with exactly one
DSKBLK at the right instant, everywhere checked. That includes PAL and NTSC,
100–120 CCK, every arming CCK and word phase, both orders, every length,
LENGTH 0 (65,536 words), 13,000 words, re-arms, and irregular cadence.
- C-F1 and C-F2 never fire without a suspend covering a disk slot, at 76 CCK
  per word or slower.

**What fails is one evidence claim, carried over from attempt 1's B-4.2.**
The fix is a few lines. The rules need no second sweep.

## Attempt-1 findings, claimed repair vs actual text

| id | status at `83195ea8` |
|---|---|
| B-1 | **Repaired, verified.** 0 underruns on PAL and both NTSC parities, lengths 1–40, 100–120 CCK. |
| B-2 | **Partly repaired.** Gating is correct; the reachability wording is imprecise and A1.5's assertion is not executable (C-2). |
| B-3 | **Repaired, verified.** 65,536 words and one DSKBLK, both directions, PAL and NTSC. |
| B-4.1 | **Repaired.** |
| B-4.2 | **Not repaired: new blocker.** The read half is right; the write half is wrong (attempt 1's own error, adopted). |
| B-4.3 | **Repaired.** The vAmiga half is uncited (m-1). |
| C-1 | **Applied.** There is no test of the IPL presented after a `disk_output` DSKBLK (C-7). |
| C-2 | **Applied.** |
| C-3 | **Applied, but it overclaims** (C-4). |
| C-4 | **Applied** (`:2015-2016`, `:2038-2042` correct). |
| C-5 | **Applied** (check (3) at `:139-155` is compatible). |
| C-6 | **Applied, but not executable** (C-7). |
| C-7 | **Applied in the ADR only.** The Gate 0 record's H-F5 is stale (C-8). |
| C-8 | **Applied, with one gap** (C-9). |
| C-9 | **Mostly applied.** The hybrid-grade row is missing (m-4), and A1.8's explanations are incomplete (C-6). |
| m-1…m-6 | **Applied.** m-5's ≈ 113.5 CCK is the PAL figure. |

## BLOCKING

### B-1 — WinUAE does not "return" on a write re-arm while active; the cited return is unreachable (§6.4)

**What the text claims.**
- **A1.2 item 3:** *"a write returns (`:4742-4745`)"*.
- **The same claim reappears** in H-F3's WinUAE dissent, its Register row,
  A1.8 item 6, the parenthetical in evidence §5 (*"the clears … at
  4705-4706 and 4746-4747 do not run on a re-arm while active"*), and the
  Gate 0 §2 clear-points row.

**What WinUAE `975a167c` `disk.cpp` actually does on a write re-arm while
active:**
1. `:4699` holds. The only early return inside that block is at `:4700`,
   and it requires `dskdmaen == DSKDMA_READ`. A running write has
   `DSKDMA_WRITE`, so the return is not taken.
2. Control reaches `:4705-4706`: `dskdmaen = DSKDMA_READ; DISK_start ();`.
   `DISK_start` clears `fifo_inuse[]` and `fifo_filled` (`:4454-4457`).
3. At `:4735` the test holds, but `:4742`'s `dskdmaen == DSKDMA_WRITE` is
   now false.
4. Control falls to `:4746-4747`: `dskdmaen = DSKDMA_WRITE; DISK_start ();`,
   which clears again.
5. `:4742-4745` would need a write with the `:4699` block skipped, which
   means `prevlen` bit 15 clear. A bit-15-clear write sets `DSKDMA_OFF` at
   `:4723`, so that path is unreachable.

**So:** on a write re-arm WinUAE clears and restarts. Only a read re-arm to
a read keeps its FIFO and updates only the length (`:4697`, `:4700-4704`).

**Fix:**
- Correct item 3, H-F3's grade (vAmiga, and WinUAE for writes; WinUAE
  dissents on a read re-arm), the Register row, A1.8 item 6, evidence §5,
  and the Gate 0 §2 row.
- Add a note to the attempt-1 disposition.

## CONDITIONS

**C-1 — Write completion must also clear `dsk_synced`.**
- **The conflict in the text:** item 6 says completion "clears
  `dsk_active`"; item 3 says `dsk_synced` is "unchanged, as ratified".
- **What is ratified:** completion clears both, in both directions, in one
  block (`am_chipset.c:5591-5593`).
- **Why it matters:** the literal reading keeps `dsk_synced` after a write,
  so a following WORDSYNC read would start unsynced.
- **Fix:** add "and `dsk_synced`, as ratified".

**C-2 — State C-F1/C-F2 reachability exactly.**
- **Partial windows also fire the counters.** On PAL, a suspend covering
  only one or two slots of a window gives positives:

  | cadence and path | positive cases |
  |---|---|
  | read, 112 CCK | 77 |
  | read, 100 CCK | 9,042 |
  | write, 100 CCK | 8,164 |

- **Two null results:**
  - **no slot covered:** 0 positives;
  - **suspend begun before arming:** 0 positives.
- **Full-window suspends usually fire nothing.** At PAL 112 CCK for a read:
  83,400 positive against 3,070,080 negative.
- **Without a suspend,** the counters fire at 75 CCK per word and faster
  (PAL read: 3,300 at 75, 10,804 at 74), and not at 76–120.
- **Fix:**
  - reword C-F1/C-F2 as "reachable only after a DMACON suspend that covers
    at least one disk slot while the transfer is active, at 76 CCK per word
    or slower";
  - use the rule model as A1.5's oracle, since the sweep computes no
    classification.

**C-3 — The sweep's coverage claims are overstated.** The results hold,
but:
- `fifo_rule_sweep.c` models only NTSC 227/228-CCK lines, while the reference
  machine is PAL, all 227 CCK (`am_machine.c:37`, `am_timing.h:18-20`);
- the suspend section is a sample (arming at CCK 0, one parity, phase step 4,
  starts 300–759);
- lengths 1–3 were run at 112 CCK only.

The reviewer confirmed all of it on PAL, NTSC, 100–120 CCK, and lengths
1–7/12/40.

**Fix:**
- add PAL, or cite this review's re-run;
- call the suspend numbers a sample;
- state why length 12 stands for a full track: the state is memoryless at
  each slot window, a write holds 3 after a window and a read at most 1, and
  a 13,000-word run confirmed it.

**C-4 — `dsk_dat` is not "unchanged in both directions".**
- **What stays the same:** the three set sites.
- **What changes during a write:** fetches now skip when the FIFO is full or
  the length is spent (ratified code fetches at every slot, `:5524-5526`).
  So DSKDATR and WORDEQUAL follow a different time series, and `dsk_dat`
  leads the word being taken by up to two words.
- **Fix:**
  - restate the claim;
  - make A1.5 assert the rule, not identity;
  - add a Register row.

**C-5 — Name three undeclared behaviour changes** (§28.3; each is
Francesco's).
- **(a)** Ratified `am_chipset_disk_input` sets `dsk_datpend` for any accepted
  word even while disarmed (`:3164-3166`), so a stale word moves to RAM at the
  first slot after arming. Under A1 it is not admitted.
- **(b)** Ratified `am_chipset_disk_output` presents a pending word even after
  a disarm (`:3214-3218`). A1 gates on `dsk_active`.
- **(c)** H-F3's cost: a re-arm or disarm discards queued words. At most 3 on
  a write; 3 on a read at 100 CCK, 2 at 112 CCK and slower. About 70–90 % of
  mid-transfer re-arms discard at least one.

**C-6 — Complete A1.8.** Give every item its why, its alternatives and its
cost.
- **Item 5's cost:** software expecting an immediate finish gets 65,536 words
  (131,072 bytes) of DMA from DSKPT.
- **Item 6's cost:** C-5(c).

**C-7 — Make A1.5 executable and complete.**
- **Cut the matrix** using C-3's memoryless argument: the full matrix is
  about 4×10⁶ cases × 7×10⁶ CCK.
- **Add these cases:**
  - write re-arm while active, direction change, a disarm that discards
    queued words;
  - arming during a suspend;
  - the IPL presented immediately after a `disk_output` DSKBLK;
  - reset of every new field, and a two-machine `memcmp`;
  - counter saturation;
  - PAL and NTSC;
  - C-5(a) and (b);
  - `dsk_synced` after a write.

**C-8 — Bring the Gate 0 record and the release document into line.**
- **`research_gate0.md` H-F5** still has a separate counter counted at the
  take, and the "minimum occupancy 1" derivation.
- **Its §4** still says C-F1 is "unreachable … stop together".
- **The release document** still says WinUAE clears at `DISK_start`
  unconditionally, lists only D1/3/4/8/CC-26 (missing D2 and M-11), and has
  a stale Status.

**C-9 — "No padding".** The ratified block already has a padding byte
(`dsk_datpend` at offset 380, `ser_per` at 382), and widening `dsk_lencnt`
at 374 in place adds two more.
- **Fix:** Gate 3 fixes the order of the whole new disk block and asserts it
  with `offsetof`/`_Static_assert` beside the `sizeof(am_machine_t)`
  assertion (`src/hal/rpi4/main.c:150`).

## MINOR

- **m-1.** vAmiga routes a CPU read of `$008` (`Memory.cpp:2417-2418`) to
  `peekDSKDATR()`, which returns 0 (`DiskControllerRegs.cpp:20-24`). Cite it;
  it is also an unrecorded vAmiga dissent against CC-27.
- **m-2.** WinUAE's serializer starts at the first push (`:5015`), not at a
  full FIFO. It never meets an empty FIFO only because the line's requests
  (`custom.cpp:12526-12531`) are granted within 4 CCK. Say so.
- **m-3.** The NULL-storage return comes after the slot test (`:5506-5513`).
  Write "before any transfer".
- **m-4.** Add a Register row for the hybrid's grade.
- **m-5.** LENGTH is a 14-bit field, and vAmiga counts with `& 0x3FFF`; the
  ratified 16-bit wrap is itself an unsourced choice. Note it.

## Scope flags for R0462

- **S-1 — `dsk_synced` at arming.**
  - **The model:** it sets `dsk_synced` at every idle sync match (`:3188`)
    and does not clear it at arming (`:2029-2036`).
  - **Both emulators:** wait for a sync *after* arming (WinUAE
    `disk.cpp:4511`, `:4150`; vAmiga `DiskControllerRegs.cpp:81-85`,
    `DiskController.cpp:318-322`).
  - **The risk:** with R0462 feeding words continuously, a WORDSYNC read
    armed after any idle match starts at once. That can confound the
    Kickstart confirmation.
  - **Action:** give it an owner, with the trigger "a Kickstart read failure
    through R0462".
- **S-2 — `0061-drive-and-medium.md:192`.** It credits *"The controller's
  reset aborts any write"* to ADR-0031 A1. That behaviour comes from ADR-0023
  D6 and the ratified reset lines.

## What is right and should survive

- **The rule set.** Gated admission, per-slot sampling, the full-FIFO start
  rule, the DMACON-gated take, the DSKBLK instants, and the LENGTH 0 latch
  are all lossless, keep order, and fire exactly one DSKBLK.
- **The evidence.** The A1.1 loss figures are exactly PAL's (48.90 % and
  65.48 %), and every other cited line checked is accurate.
- **The design.** One `dma_slot_taken` site; IPL re-derived from
  `disk_output` per the house precedent; the bench posture disclosed.
  Emulator devices were not imported, and DSKLEN = 1 was declined.
- **The form.** No new ADR is needed; the amendment form is right.

## Gate 3 model

**Opus**, per rule 13. Apply B-1 and C-1…C-9 before re-attempting Gate 2. The
re-attempt need not re-sweep the rules unless they change.
