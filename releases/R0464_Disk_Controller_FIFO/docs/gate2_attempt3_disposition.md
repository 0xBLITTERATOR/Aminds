# R0464 — Gate 2 attempt 3 on ADR-0031 Amendment A1: disposition of every finding

**Verdict.** Attempt 3 (`gate2_review_attempt3.md`, blind, Opus) returned
**PASS WITH CONDITIONS** on revision 3: no blocker, four conditions, ten
minors.

**Why A1 goes back to Gate 2 anyway.** ADR-0061's Gate 2 attempt 2
(`releases/R0462_Drive_And_Medium/docs/gate2_review_attempt2.md`, B-1) found
a defect that attempt 3 did not: revision 3's A1.2 item 6 made the drive's
word boundary the serializer's take, and item 7 made *"the drive layer's
cadence"* the write rate. A write armed with DF0 deselected, stopped, empty
or ejected therefore never completed. **Revision 4** gives the controller its
own serializer clock. That changes a rule, so the rules were re-swept and A1
returns for attempt 4.

**Verified by the session before acceptance:**
- **ADR-0061 B-1:** A1 revision 3 items 6–7 read as stated. The ratified
  controller completes a write with no drive (`am_chipset.c:5568-5600`).
- **WinUAE `disk.cpp:4656-4662`** at pin `9fa67318…`. The reviewer's reading
  is **narrower than quoted**: the no-active-drive write runs only while
  `(selected | disabled) != 15`, i.e. while some drive is selected. With
  every drive deselected WinUAE's write stalls. Recorded as a dissent, not
  as support.
- **vAmiga:** `DiskControllerEvents.cpp:18-26`, `:46-47` (sha256
  `ab99e9a0…`) schedule the byte event with or without a selected drive;
  `DiskController.cpp:343-346` writes only `if (drive)`.
- **WinUAE's write DSKBLK instant:** take, drive store and
  `disk_dmafinished()` are one instant (`disk.cpp:3997-4005`).
- **The primary write rate:** ADKCON FAST, *"two microseconds per bit
  cell"* (`ahrm_disk_nodes.txt:433-435`).
- **C-1:** revision 3's item 6 bullets are siblings of the gate bullet, as
  stated.
- **C-2:** `fifo_rule_sweep.c:6` builds alternating 228/227 lines only.
- **m-1:** vAmiga `Memory.cpp` at the pin is sha256 `46ca9ca8…` (a local
  empty copy with the empty-file hash `e3b0c442…` was found and discarded);
  `custom.cpp:73` and `:12540-12542` carry the 4-CCK span.

**The revision 4 sweep** (`docs/analysis/fifo_rule_sweep_rev4.c`, result
`fifo_rule_sweep_rev4_result.txt`): PAL and both NTSC parities, 100–120 CCK,
every arming CCK and drive phase, four same-CCK orders, lengths 1–7 and 12.
Zero underruns, every word stored exactly once, contiguous, in order, before
DSKBLK, with exactly one DSKBLK; with no drive at all DSKBLK still fires.

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** A1.2 item 6 now numbers the boundary's steps; the take and the underrun count sit under the four conditions, and "when any fails, the boundary presents nothing and counts nothing". |
| C-2 | **Applied.** A1.5 states where each part runs: a `verify` matrix (lengths 1–3 and 12 at every phase, 4–7 sampled, 100/112/120 CCK, both line models, machines reused by disarm and re-arm) within a 60 s budget measured at Gate 3, and a dedicated full-matrix target for Gate 4. The oracle now models PAL and moves into `tests/host/` as test code. A Register row owes the budget. |
| C-3 | **Applied.** A Register row: no handshake on the internal drive and Paula as DMAL's driver, owner Platform Input, trigger evidence of either. |
| C-4 | **Applied.** A1.8 item 9 gives both alternatives, (a) `dsk_dat` at the take and (b) marking an armed write slot taken, each with its reason for rejection and its cost. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** Evidence section 6 adds vAmiga `Memory.cpp`'s and `DiskControllerEvents.cpp`'s pins, the `DiskControllerRegs.cpp:20-24` quote, and `custom.cpp:73`, `:12526-12531`, `:12540-12542`. A1.3 cites them. |
| m-2 | **Applied.** Item 3 gives WinUAE's length-0/1 exits after the clear and vAmiga's zero-length return before `clearFifo()`. |
| m-3 | **Applied.** "At most 3 at 100–111 CCK per word and 2 at 112–120 CCK". |
| m-4 | **Applied.** A1.5 gives one length set for both directions; LENGTH 0 runs in both directions. |
| m-5 | **Applied.** A1.8 item 5's cost names what is counted and what is not. |
| m-6 | **Applied.** The Gate 0 record carries supersession notes at H-F1, H-F5 (now revision 4), H-F7, §4 and §5. |
| m-7 | **Withdrawn by revision 4.** `am_chipset_disk_output` is now a query and completion is inside the tick, so a drive call mutates nothing; §16.3 is unchanged. The header-contract rewrite stays a Gate 3 item in A1.5. |
| m-8 | **Applied.** The release document's objective is scoped to unsuspended, not re-armed transfers, and its rates read 100–120 CCK. |
| m-9 | **Carried to Gate 5.** The review history in A1's Status moves to `docs/adr_history.md` with the clean-ADR-text ruling. Revision 4's Status already keeps it to one bullet. |
| m-10 | **Applied.** A1.3 no longer claims the state is memoryless; it rests the long-transfer claim on the runs and on attempt 2's 13,000- and 65,536-word model. |

## Changes beyond the findings (revision 4)

- **The serializer clock** (A1.2 items 1, 6, 7): `dsk_wser_cck`, `dsk_wout`,
  `dsk_wout_valid`; a boundary every 112 CCK from the start; a presented word
  lasts one period.
- **`am_chipset_disk_output` becomes a query**, and a new query
  `am_chipset_disk_write_state` serves ADR-0061's DKWEB- inference and
  writes-quiet predicate.
- **Write DSKBLK moves one period later**, to the boundary after the last
  take, so the drive stores the last word before DSKBLK (H-F6; WinUAE and
  vAmiga dissents recorded).
- **C-F3:** ADKCON FAST = 0 not modelled.

## Gate 3 model

**Opus**, per rule 13.

**Note after Gate 2 attempt 4 (B-1):** the "verified" bullet above on WinUAE `disk.cpp:4656-4662` was wrong. The session stopped reading at `:4664`; lines `:4665-4671` run the write serializer with no drive selected as well. WinUAE agrees with the controller clock and does not dissent. Corrected in A1 revision 5 and the evidence file.
