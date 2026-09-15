# R0462 — Gate 2 attempt 2 on ADR-0061: disposition of every finding

**The verdict.** Attempt 2 (`gate2_review_attempt2.md`, blind, Opus) returned
**FAIL** on ADR-0061 draft revision 3, with one blocker and thirteen
conditions. Revision 4 carries the repairs.

**What the session verified before accepting the findings:**

| finding | verified against |
|---|---|
| B-1 | ADR-0061 rev 3 D4.1 and ADR-0031 A1 rev 3 items 6–7; the ratified completion in `dsk_tick` (`am_chipset.c:5568-5600`); vAmiga `DiskControllerEvents.cpp:18-26`, `:46-47` and `DiskController.cpp:343-346`. **WinUAE `disk.cpp:4656-4662` is narrower than the review quotes:** its no-active-drive write runs only while some drive is selected (`!= 15`). Recorded as a dissent |
| C-2 | `am_bus.c:355-362` (wiring set at init), `:371` (*"Bookkeeping only"*); `0015:340-344` |
| C-3 | `am_machine.c:509-519` (shutdown decodes nothing); `:462-463` (the RESET clause calls only `am_chipset_reset` and the overlay) |
| C-5 | WinUAE `disk.cpp:4646-4650` (read only when not writing) |
| C-9 | `0055:345-349` (E1's and E2's grounds) |
| C-11 | `ahrm_disk_nodes.txt:490-493` (*"the head stepped"*) |
| C-12 | the Manifest's ADR contents list includes *"future implications"*; ADR-0061 rev 3 had none |

**Sequencing.** No R0462 file was edited while attempt 2 ran. B-1 was fixed
in R0464 first (ADR-0031 A1 revision 4, re-swept), and ADR-0061 revision 4
uses A1 revision 4's boundary.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired, with R0464.** A1 revision 4 gives the controller its own write serializer clock: a boundary every 112 CCK, DSKBLK inside the tick one period after the last take, `am_chipset_disk_output` a query. ADR-0061 D4.2 states that a write completes whatever the drive does; the drive stores only when selected, spinning and loaded. Consequences corrected. D7.1(d) adds writes completing with DF0 deselected, motor off, no medium, and eject mid-write. **ADR-0055 D4's m-8 is answered** (D4.3): no read words from a deselected, stopped or empty drive, with WinUAE's random bits recorded as a dissent. The sweep confirms every word is stored once, contiguous, before DSKBLK, at every phase (`releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev4_result.txt`). |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** Status: attempt 3 runs in parallel with A1's attempt 4 (the parallel pair found A1's defect last time), and ADR-0061 is re-checked against A1's ratified text before its own ratification. |
| C-2 | **Applied by adopting alternative (I).** `am_drive_t` is a member of `am_machine_t`, reached through a `bus.drive` wiring pointer set by `am_machine_init`; `am_bus_reset`'s contract is unchanged. Revision 3's by-value placement is alternative (B2). Decision for Francesco 2 is rewritten. |
| C-3 | **Applied.** D3.2 is a field-by-entry table (including `prev_pins`, `rot_cck`, `word`, the run, `bad_sectors`, `last_write_cck`). Call sites are named, including `am_machine_shutdown`, which now decodes. The RESET instruction's SEL0\* edge is explained as harmless. DRESB's pulse timing is a Register row. |
| C-4 | **Applied.** D1.6: the pointer is state, survives resets on physical grounds, and D7.1(e) compares `medium != NULL`. The pointer now lives in `am_drive_t`. |
| C-5 | **Applied.** D4.1 makes no read call while `am_chipset_disk_write_state` reports writing; the drive infers DKWEB- from it. A D7.1(d) case asserts it. |
| C-6 | **Applied.** D5.2 lists every run end, including every arming and disarm, A1's re-arm while active and a write re-armed as a read; D5.1 defines a run, saturates the span at one track and decodes at each run end. D7.1(d) adds a gap and a write longer than one revolution. |
| C-7 | **Applied.** The S-1 Register row, with its trigger and §28.3 routing. |
| C-8 | **Applied.** D4.4 names the chipset entries (`am_chipset_disk_drive_pins`, `am_chipset_disk_index`, and A1's three); D7.1(f) checks `am_drive.c` calls no `am_cia_*` function and reads no chipset field. Consequences list the entries, the RESET clause, the machine entry points and both structure checks. |
| C-9 | **Applied.** D4.6 pre-declares RTF-3 ≥ 1.15× on the mean and per-step worst case, and names event-sampled pins with lazy rotation as the fallback, with the E1 objection answered for the drive's pins. |
| C-10 | **Applied.** (a) D7.1(a)'s vectors come from an independent Python generator written from the RKRM text, committed with hashes (Register: owed at Gate 3). (b) D7.3 adds an independent pinned ADF tool's read-back of the saved medium (Register: owed at Gate 1). (c) D7.1(d) adds re-arm, RESET, machine reset, shutdown and eject mid-write. |
| C-11 | **Applied.** I-DM1 records both readings, says why Table 8-5 is followed, stays an interpretation, and the swap test runs at cylinder 0 and above. |
| C-12 | **Applied.** A Future implications section. |
| C-13 | **Applied.** Insert over a present medium is refused; D2.2 no longer synthesises at insert; `generation` is the caller's and R0463 owns the mark (D6). |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** D1.4 answers both halves of B1. |
| m-2 | **Applied.** "C-DK2, extended" in D3.5, the Register and Decision 4. |
| m-3 | **Applied.** I-DM4 and its Register row include selection. |
| m-4 | **Applied.** The full path to `ahrm_node0132.txt`; the stale "pinned — Gate 3" row is removed. |
| m-5 | **Applied.** The cost row's trigger is a Gate 4 reading below the criterion. |
| m-6 | **Applied.** D3.3 covers DDRB writes, CIA reset and PBON; C-DM13 covers SEL0\* and PB0 in one write. |
| m-7 | **Applied.** D5.4's predicate is in controller terms, through `am_chipset_disk_write_state`. |
| m-8 | **Applied.** The Model line records that every Gate 2 run had effort unconfigured. |

## Gate 3 model

**Opus**, for both R0462 and R0464.

**Note after Gate 2 attempt 3 (A3-B1):** the B-1 verification row above called the attempt-2 review's WinUAE quote "narrower" than it is. That was the session's error: `disk.cpp:4665-4671` runs the write with no drive selected, so the review was right and WinUAE agrees with D4.2. Corrected in ADR-0061 revision 5, A1 revision 5, the evidence file and the state file.
