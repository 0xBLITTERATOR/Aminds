> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-15, reviewing ADR-0031 Amendment A1 revision 4 at `42b36d5f`. Every finding and citation is kept.

# R0464 Gate 2 Architecture Review, attempt 4 (blind): ADR-0031 Amendment A1, revision 4

- **Reviewed:** commit `42b36d5f`, read-only. My scratch files are in `…/scratchpad/g2a4/`: `model2.c` and its result file, `bench.c`.
- **Model and effort:** this review ran on Opus 5 (`claude-opus-5`), the subagent's frontmatter default.
  - The repository's `.claude/settings.json` holds only `permissions`: no model and no `effortLevel`.
  - `~/.claude/settings.json` sets `"model": "claude-fable-5-1[1m]"`, which governs the main session, and no `effortLevel`. **Effort is therefore not configured and is recorded as unknown.**
  - The Machine Timing override is closed and does not apply.
- **Pins:** every emulator copy was re-hashed and matches the evidence file: WinUAE `disk.cpp` `9fa67318…` and `custom.cpp` `9385a46b…`; vAmiga `Memory.cpp` `46ca9ca8…`, `DiskControllerRegs.cpp` `e2d869e8…`, `DiskController.cpp` `a7007ec2…` and `DiskControllerEvents.cpp` `ab99e9a0…`.

## Verdict: FAIL (a recommendation for Francesco)

- **The rule set survives.** My own event model reproduces the sweep's result: lossless, in order, one DSKBLK, and the last word stored before DSKBLK.
- **One blocking finding under §6.4.** A1's WinUAE "stalls with every drive deselected" dissent is contradicted by the lines right after the cited range.
- **Two conditions.**
  - A rule sentence about the clock's phase has a literal reading that loses a presented word.
  - A1.5's `verify` matrix is about 5 times its own 60 s budget.
- **The fix is text only.** The re-attempt can be narrow: the changed sentences, the budget arithmetic and the citation's blast radius.

## Claimed repair vs actual text

| id | claimed | actual at `42b36d5f` |
|---|---|---|
| A3 C-1 | Applied: numbered steps, the take and the underrun count under the four conditions | **Verified.** `0031:573-588` |
| A3 C-2 | Applied: a budget, a dedicated target, a PAL oracle moved to `tests/host/` | **Partial.** The PAL oracle and `tests/host/` are present (`:766-769`), and the rev 4 sweep builds PAL. **The matrix is not runnable in its budget** (C-2 below) |
| A3 C-3 | Applied: a Register row for the inferences | **Verified.** `:885` |
| A3 C-4 | Applied: alternatives (a) and (b) | **Verified.** `:968-975` |
| m-1 | Pins, quote and custom anchors added | **Verified.** Evidence §6 `:103-139`. `Memory.cpp:2417-2418` and `DiskControllerRegs.cpp:20-24` are exact. See m-7 for a qualifier |
| m-2 | WinUAE length-0/1 exits; vAmiga `:66-67` before `clearFifo` | **Verified.** `:494-500` against `disk.cpp:4699-4747` and `Regs.cpp:52-91` |
| m-3 | Discard bound 3 at 100–111, 2 at 112–120 | **Verified.** `:506-507` |
| m-4 | One length set; LENGTH 0 in both directions | **Verified.** `:776-787` |
| m-5 | A1.8 item 5 names what is uncounted | **Verified.** `:938-941` |
| m-6 | Supersession notes in the Gate 0 record | **Verified.** `research_gate0.md:66`, `:104`, `:147`, `:159`, `:184` |
| m-7 | Withdrawn: output becomes a query | **Accurate.** The drive call now mutates nothing (see Architecture) |
| m-8 | Release document scoped | **Verified.** `R0464_…md:118-125` |
| m-9 | Carried to Gate 5 | Accepted |
| m-10 | "Memoryless" dropped | **Verified.** `:708-715` |
| **ADR-0061 A2 B-1** | The controller clocks its own serializer; completion inside the tick; the drive only stores | **Rule repaired.** By construction `am_chipset_disk_output` is a const query (`:592-595`), and completion needs no drive call (`:573-579`). ADR-0061 D4.2 and D7.1 add the deselected, motor-off, no-medium and eject-mid-write cases (`0061:502-503`). **But the WinUAE dissent the repair added is false** (B-1 below) |

## BLOCKING

### B-1: WinUAE does not stall a write with every drive deselected (§6.4, misattributed citation)

**The claim.**
- A1.3 (`0031:677-680`): *"with every drive deselected, the write stalls"*.
- The same claim recurs at `:750` (H-F5), `:847-848` (the rejected alternative), `:879` (Register) and `:916-917` (A1.8 item 2).
- Evidence file `fifo_rules_emulators.txt:117-118`: *"with every drive deselected, (selected | disabled) == 15 and nothing runs"*.

**What the source says.** At WinUAE `disk.cpp` (pin `9fa67318…`), immediately after the cited `:4656-4662`:
```
4665  /* no floppy selected and no DMA */
4666  if ((selected | disabled) == 15) {
4667      if (dskdmaen < DSKDMA_WRITE) { ... }
4669      } else if (dskdmaen == DSKDMA_WRITE) {
4670          disk_doupdate_write(cycles, get_floppy_speed());
```
- `selected` is active-low (`:107`, initial value 15), so 15 means no drive is selected.
- `disk_doupdate_write` (`:3936`) marks only selected drives with the motor on as stores (`:3941-3949`). It still takes words and calls `disk_dmafinished()` (`:3962-4005`).
- **WinUAE therefore runs the write serializer whenever no drive is accessing, in both branches.** On this point it agrees with A1; it does not dissent.

**Blast radius (repository sweep):**
- R0464: `0031:677-680`, `:750`, `:847-848`, `:879`, `:916-917`; `fifo_rules_emulators.txt:117-118`; `gate2_attempt3_disposition.md:19-23`.
- Beyond R0464, for R0462's own record: ADR-0061 `:345-348`, `:661`, `:697`; `R0462…/gate2_attempt2_disposition.md:11`; `PLATFORM_INPUT_MILESTONE_STATE.md:52`. The state file says *"WinUAE's no-drive write is narrower than the review quoted"*; in fact the review was right.

**Fix.**
- Correct the evidence file to quote `:4656-4672`.
- State that WinUAE supports the controller clock, with or without selection, whenever no drive is accessing.
- Delete the "WinUAE's clock only while some drive is selected" alternative (A1.6, A1.8 item 2).
- Change H-F5's grade to "vAmiga, WinUAE and the primary floor".
- Drop the dissent from the Register row.
- Carry the same correction into ADR-0061 and R0462's records.
- The rules do not change.

## CONDITIONS

### C-1: Define the clock's phase and run condition when a start finds the clock already running (A1.2 item 6, `:568-572`)

**The text.**
- *"From the start, a boundary falls every 112 CCK, the first one at the start instant itself. The clock runs while `dsk_active` holds or a word is presented."*
- Item 3 (`:490-492`): at a re-arm or disarm the presented word and the clock are not cleared, and the word *"finishes its period"*.
- A1.5 (`:814-816`) tests exactly that.

**The conflict.** A write re-arm while active, or a disarm followed by an arm within a period, can reach the new start while the old word is still presented. The literal sentence puts a boundary at the start instant, and that boundary's step 1 truncates the old word. I modelled both readings, PAL, 112 CCK, both drive orders:

| scenario | reading A: reset the clock at start | reading B: keep the running phase |
|---|---|---|
| T2, write re-arm while active (2,553,828 cases) | **presented word never stored: 40,770** | 0 |
| T3, disarm then arm write k CCK later (12,318,720 cases) | **presented word never stored: 4,992** | 0 |

In both readings: zero underruns, zero duplicates, exactly one DSKBLK, and the new transfer stored contiguously and in order.

**A second defect in the run condition.** "Runs while `dsk_active`" keeps the write clock ticking through an entire read after a write is re-armed as a read. In T4 it was still running 20,000 CCK into a read, as state with no purpose.

**Fix:**
- *"If the clock is not running at the start, it starts with a boundary at that instant; if it is already running, it keeps its phase."*
- *"The clock runs while a write is active (`dsk_active` and the write direction) or a word is presented."*
- Add both to A1.5's oracle.

### C-2: A1.5's `verify` matrix cannot run in 60 s (`:771-787`, Register `:899`)

**The arithmetic, as written.** The grid:
- 3 line models × 455 arming CCK × every phase at 100, 112 and 120 CCK;
- × 2 orders × 2 directions, for lengths 1–3 and 12;
- plus lengths 4–7 sampled every seventh arming CCK and phase.

That is about 7.4×10⁶ cases. With a reused machine, each case needs about 227 CCK to reach its arming CCK plus the transfer, so about **8.7×10⁹ CCK** in total.

**The measurement.** `am_bus_elapse` measured **34.5 ns/CCK** on this host (`bench.c`, linked against `build/libaminds_machine.a` of 2026-09-10, idle machine). That gives **about 300 s**, 5× the budget, before the oracle's own cost.

**Why this is a condition.** Attempt 3's C-2 asked A1.5 to show it can run. The heading *"sized to run"* is not true.

**Fix.** Pre-declare the cut in the ADR, not at Gate 3. For example:
- every arming CCK and phase only at 112 CCK on PAL;
- every seventh arming CCK and phase at 100 and 120 CCK and on NTSC;
- everything else in `test_disk_fifo_full`.

Also name what gets cut first if the Gate 3 measurement is still over budget.

## MINOR

- **m-1.** *"take, drive store and `disk_dmafinished()` are one instant (`disk.cpp:3997-4005`)"* (`:726`; evidence `:120`). The store is at `:3979-3991` and the take at `:3974-3978`. Cite `:3974-4005`.
- **m-2.** A1.8 item 2 lists the cost as *"three new fields"* (`:918`). Revision 4 adds four: `dsk_wser_cck`, its running flag, `dsk_wout` and `dsk_wout_valid`.
- **m-3.** *"DMACON windows of 1–700 CCK"* (`:705-706`). The sweep uses nine durations (`fifo_rule_sweep_rev4.c:201`), with arming at CCK 0 and length 20. Say so.
- **m-4.** `pending` counts `dsk_fifo_n > 0` in either direction (`:609`). A read held by DMACON, or a bench read with NULL storage, keeps ADR-0061's writes-quiet false. Restrict it to the write direction, or state it with an owner and trigger.
- **m-5.** `am_chipset_disk_output` goes from `am_status_t` with NULL and `initialized` checks to `int` (`:593-595`). Nothing in the rule needs the change of return type (§6.5). Keep `am_status_t` and make the chipset pointer `const`, or justify the change.
- **m-6.** `ahrm_disk_nodes.txt` is cited without its directory (`:434`, `:620`, `:671`). It lives at `releases/R0462_Drive_And_Medium/docs/sources/`.
- **m-7.** The "granted within 4 CCK" citation, `custom.cpp:12540-12542`, allocates only under `cpu_memory_cycle_exact` (`:12539`). Add the qualifier.
- **m-8 (for R0462's parallel review).**
  - ADR-0061 D5.2 (`0061:414-416`) says every arming ends a run.
  - Under C-1's reading B, a write re-arm keeps `writing` = 1, so the new take can follow the old word with no gap.
  - The run then continues. That is physically right, but the wording is wrong.

## Architecture

- **Genuinely new in revision 4:**
  - a controller-owned 112-CCK serializer clock;
  - a presented-word register;
  - completion one period after the last take;
  - `am_chipset_disk_output` as a const query;
  - `am_chipset_disk_write_state`.
- **ADR-0023 D3.** Write DSKBLK is raised inside `am_chipset_tick` (the first derivation point). Both drive-facing entries on the write side are const, and `am_chipset_disk_input` keeps its existing DSKSYN call of the second point. No third derivation point is added.
- **§16.3.** No drive call mutates `intreq`, `dsk_active` or `dsk_synced`. This is better than revision 3.
- **§15.6.** All new state is in `am_chipset_t`.
- **ADR-0036 D11.7** (`0036:915-916`, check `check_blitter_structure.sh:139-155`). The single `dma_slot_taken` site holds.
  - Gate 3 must restructure `dsk_tick`'s early returns (`am_chipset.c:5503-5513`), so the clock and the undated completion run outside the gate and slot tests without adding a writer.
- **Consistency with ADR-0061 revision 4.**
  - D4.1 queries the write state, stores only while selected, spinning and loaded, and makes no read call while writing. That matches A1.
  - The equal-period invariant is load-bearing. In T5, a drive at 110–111 CCK duplicates words and one at 113–114 CCK drops them. Both Registers carry the invariant (`0031:882`, `0061:662`).
- **§28.3 and §6.5.**
  - The validated-behaviour change is correctly in its own release.
  - The new query and the output contract are within R0464's stated scope (`R0464_…md:88-91`).
  - Only m-5 is incidental.
- **Form.** Amending ADR-0031 (D1–D4, D8, CC-26, M-11) remains right; no new ADR is needed, as attempt 3 found.
- **Residuals.** Every Register row has an owner and a trigger. The false WinUAE dissent row (`:879`) goes with B-1.

## What is right and should survive

- **The rules, independently confirmed.** T1: every arming CCK (455) × phase × length 1–12 × both drive orders gives 1,223,040 cases and 0 bad.
  - LENGTH 0 runs 65,536 words cleanly (T6).
  - Suspends (66,000 windows, T7) give no duplicate, no reorder and exactly one DSKBLK. Every underrun case covered a disk slot, which confirms C-F2's reachability statement.
- **Completion ungated by DMACON**, and DSKBLK after the last word's full period.
- **vAmiga's clock and `if (drive)` citations**, and every other new or changed anchor: `am_chipset.c` `:2015-2058`, `:3147-3218`, `:5506-5600`; `am_chipset.h:1975-1979`; `main.c:150`; `test_disk_dma.c:381-393`, `:1341-1344`; `ahrm:433-435`, `:552-554`; `disk.cpp:3962`, `:5015`, `:4699-4747`; `Events.cpp:18-26`, `:46-47`; `DiskController.cpp:343-346`, `:463-466`.
- **The arithmetic.** ≈ 113.5 CCK per 2 µs word, 7 CCK per cell and 112 CCK per word check out.

## Gate 3 model

**Opus**, per rule 13: new controller state and a new clock inside a ratified mechanism. Fable is not needed unless a specific finding calls for primary-source investigation.

Final approval rests with Francesco. Re-attempt after B-1's correction across its blast radius, C-1's two sentences, and C-2's pre-declared cut.

**Relevant paths:**
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (A1 at `:391-983`)
- `/home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/sources/fifo_rules_emulators.txt`
- `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0462_g0/src/winuae_975a167c/disk.cpp` (`:4656-4672`)
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2a4/model2.c` and `model2_result.txt`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2a4/bench.c`
