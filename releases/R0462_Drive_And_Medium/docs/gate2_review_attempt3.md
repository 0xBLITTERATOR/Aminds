> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-15, reviewing ADR-0061 draft revision 4 at `42b36d5f`. Every finding and citation is kept.

# R0462: Gate 2 Architecture Review, attempt 3 (blind), of ADR-0061 draft revision 4

**Reviewed:** `docs/adr/0061-drive-and-medium.md` at `42b36d5f`, together with ADR-0031 Amendment A1 revision 4 in the same commit. Read-only; nothing in the repository was changed.

**Model and effort, read from the settings files:**
- This subagent ran on **Opus 5** (`claude-opus-5`).
- `/home/francesco/projects/Aminds/.claude/settings.json` holds only `permissions` and `additionalDirectories`: no `model`, no `effortLevel`.
- `~/.claude/settings.json` holds `"model": "claude-fable-5-1[1m]"` and no `effortLevel`. That setting applies to main sessions, not to this subagent.
- **Effort is not configured anywhere, so it is recorded as unknown.**
- The Machine Timing design-phase override is closed and does not apply.

**Pinned emulator copies, re-hashed.** Each hash matches the value recorded in `docs/sources/emulator_disk_format_g1_g2a_g3_g4.txt:16,32` and `paula_disk_data_path_g5.txt:174-187`:
- WinUAE `disk.cpp`: `9fa67318…`
- vAmiga `DiskController.cpp`: `a7007ec2…`
- vAmiga `DiskControllerEvents.cpp`: `ab99e9a0…`
- vAmiga `DiskControllerRegs.cpp`: `e2d869e8…`

---

## Verdict: **FAIL** (a recommendation for Francesco)

Revision 4 repairs attempt 2's blocker in substance:
- the controller clocks its own write serializer;
- the drive only stores the word presented;
- the placement, the reset table and the Future implications are sound.

Three defects remain that §6.4 does not allow to pass as conditions:

1. **The WinUAE "write stalls with every drive deselected" dissent is false.** The lines right after the cited range run the write with no drive selected. The claim is in ADR-0061 and was copied into A1.
2. **Two ADR-0031 line anchors point at text that does not carry the claim.** They were already there in revision 3, and attempt 2 missed them.
3. **The answer to m-8 states hardware behaviour as fact without a source.** Both admitted cross-check emulators contradict it, and the ADR names only one of them.

All three fixes are local and small. They still change evidence text that Francesco ratifies, and B-1 changes A1 as well, so the ADR should be re-reviewed rather than passed with conditions.

---

## BLOCKING

### A3-B1: WinUAE's claimed dissent is contradicted by the pinned source (§6.4)

**The claim.** ADR-0061 `:345-348`: *"WinUAE runs the write serializer when no drive is active, provided at least one drive is selected (`disk.cpp:4656-4662`, `(selected | disabled) != 15`); with every drive deselected its write stalls."* The same claim appears at:
- Register `:661`;
- Decision for Francesco 3, `:697-700`.

**What the pinned `disk.cpp` actually says.**
- **`:4657-4663`** (some drive selected): `disk_doupdate_write(cycles, get_floppy_speed())`.
- **`:4665-4671`** (no drive selected), under the comment `/* no floppy selected and no DMA */`:
  ```
  if ((selected | disabled) == 15) {
      if (dskdmaen < DSKDMA_WRITE) { disk_doupdate_read_reallynothing(cycles, false); }
      else if (dskdmaen == DSKDMA_WRITE) { disk_doupdate_write(cycles, get_floppy_speed()); }
  ```
- So the write serializer runs **in both branches**, and WinUAE agrees with the decision.
- The error was introduced by the session's own verification in `gate2_attempt2_disposition.md:11`, which declared the attempt-2 reviewer's quote "narrower than the review quotes".

**Blast radius (sweep every site):**
- ADR-0061 `:345-348`, `:661`, `:697-700`;
- ADR-0031 A1: `:677-680` (A1.3), `:750` (H-F5's grade), `:847-848` (A1.6 alternative), `:879` (A1.7), `:915-917` (A1.8 item 2);
- `releases/R0462_Drive_And_Medium/docs/gate2_attempt2_disposition.md:11`;
- `PLATFORM_INPUT_MILESTONE_STATE.md:52` (the R0462 row).

**Fix.**
- Record that WinUAE, vAmiga and the primary floor all agree: the write completes whatever the drive does.
- Delete the dissent everywhere. Re-word A1.6's "WinUAE's clock only while a drive is selected" as an unsourced alternative, not an emulator behaviour.
- Tell R0464's parallel review, because A1 carries the same false statement.

### A3-B2: ADR-0031 anchors that do not carry their claims

**The citations.** ADR-0061 `:36-37`: *"its step/side/motor deferral (`0031:309`) … Decision 2's boundary (`:117`)"*.

**What the lines hold.**
- `0031:309` is inside decision **8**, *"The rate, bounded not modeled (m-8)"*.
- Decision 9 starts at `:314`. The step/side/motor deferral is at `:318-320`.
- Decision 2, *"THE DRIVE BOUNDARY, named once"*, starts at `:122`. Line `:117` is M-8 WORDEQUAL text.
- Both anchors are unchanged since revision 3 (`git show 240180fd`, `:30-31`).

**Classification.** Blocking under Francesco's §6.4 ruling. This matches attempt 1's B-5 on off-by-one anchors.

**Fix.** Use `0031:314-320` and `0031:122`.

### A3-B3: D4.3 states unsourced hardware behaviour as fact, and omits a second emulator dissent

**The claim.** D4.3 `:356-366`:
- *"a read armed with DF0 deselected, stopped or empty never completes; software times out, as trackdisk does on hardware"*;
- *"WinUAE dissents … Not taken: random input is non-deterministic (§4.4) and no source describes it."*

**The question it answers.** ADR-0055 handed over m-8 as a **non-sync** read question that *"is not in the corpus"* (`0055:94-96`, `:243-244`).

**Evidence found.**
- **No source is cited for "as trackdisk does on hardware".** Neither `research_gate0.md` nor `docs/sources/*` contains "time out" or "timeout" (grep: no hits).
- **vAmiga dissents as well, deterministically:**
  - `readByte`: `incoming = drive ? drive->read8AndRotate() : 0;` (`DiskController.cpp:283-286`);
  - the disk event is scheduled at reset regardless of drives (`Agnus.cpp:138`);
  - a non-sync arm goes straight to `READ` (`DiskControllerRegs.cpp:85-90`);
  - `performDMARead` moves those zero words and raises DSKBLK (`DiskController.cpp:383-406`).
  - So in vAmiga a non-sync read with no drive **completes**.
- **The only ground for rejection does not cover vAmiga.** "Random input is non-deterministic" says nothing against vAmiga's zero bits. The real alternative, Paula's serializer assembling words from no transitions at its own cell rate, was never considered (§7.5).

**Fix.**
1. Reclassify D4.3 as an **interpretation** (for example I-DM5) with a hardware trigger.
2. Record **both** dissents: WinUAE's random bits and vAmiga's deterministic zero words.
3. Delete the trackdisk timeout claim, or source it.
4. Add the zero-word alternative to Alternatives, and argue why it is not taken. One available argument: Kickstart's reads use WORDSYNC, so the boot outcome does not depend on the choice, if Gate 0 evidence supports that.
5. Carry the same correction into A1 item 4's *"a controller armed for a read with no drive delivering waits"* (`0031:525-526`).

---

## CONDITIONS

**A3-C1: a write re-armed while active never reports "not writing", and the equal-period argument depends on an A1 ambiguity.**
- **The trigger cannot fire.** D5.2 `:414-416` lists *"`am_chipset_disk_write_state` reporting 'not writing' … (every arming and disarm, including A1's re-arm while active…)"*. But A1 defines `writing = (dsk_active and write) or dsk_wout_valid` (`0031:608`). The ratified arming code sets `dsk_active = 1` again on a re-arm (`am_chipset.c:2038-2041`). A write-to-write re-arm therefore never reports "not writing".
- **The run can carry straight on.** If the three fetches finish before the presented word's period ends, the next boundary takes a new word with no gap. No "none" is ever seen, so no end of run is observed. D7.1(d)'s *"a re-arm mid-write … decodes its run"* then expects an event that does not happen.
- **A1 itself is ambiguous.** Item 3 says a presented word *"finishes its period"* (`:490-492`). Item 6 puts the first boundary *"at the start instant itself"* (`:568-570`). A restart inside a presentation either shortens the word or does not.
- **The sweep does not settle it.** It arms once per case (`fifo_rule_sweep_rev4.c:91`), re-phases at start (`:100`) and never re-arms. Yet D4.2's *"presents each word for exactly one serializer period"* rests on it.
- **Fix.**
  - Correct D5.2: a write-to-write re-arm continues the run, which is physically a continuous write.
  - Change D7.1(d)'s expectation to match.
  - Settle with R0464 whether the clock re-phases on a re-arm, and add a re-arm case to the sweep or to A1.5's oracle.

**A3-C2: decoding across the end of the track, and the seam of a saturated run.**
- **Nothing says the decoder wraps.** D5.1 and D5.3 never state that the `$4489` scan and the "wholly inside the run" test work modulo the profile's track length (6,334 or 6,392). The ADR does not exclude a write armed at any rotational position, so a run crossing word 0 is reachable. A sector spanning word 6,333 to word 0 is then inside the run.
- **Why that loses data.** A linear scan never finds that sector and never counts it. Writes-quiet would still report 1 with that guest write missing, which breaks D5.4's contract.
- **The seam is misplaced.** Once `wspan_len` saturates, the seam between the latest and earlier words is at the current write position, not at `wspan_first`. A sector straddling it is mixed and would be counted in `bad_sectors`.
- **Fix.**
  - State the cyclic scan and the cyclic run test.
  - Define the seam of a saturated run, and either exclude sectors straddling it or state that they are counted.
  - Add D7.1(d) cases: a run crossing word 0, and a run longer than one revolution whose seam falls inside a sector.

**A3-C3: `am_drive.c` becomes a per-CCK participant and must join `check_bus_discipline.sh`'s participant lists.**
- Checks (2) and (3) iterate an explicit list, `src/machine/am_chipset.c src/machine/am_cia.c` (`:92`, `:131`). The script says *"a new participant file must be ADDED here deliberately"* (`:89-91`, `:127-129`).
- Consequences `:610-612` speaks only of "counted call sets gain the bus → drive call".
- **Fix:** state that `am_drive.c` is added to checks (2) and (3), which enforce ADR-0013 D5 and ADR-0026's terminating chain.

**A3-C4: wiring and data flow break the attach pattern and couple the drive and chipset both ways.**
- **Wiring.** D3.1 has `am_machine_init` assign `bus.drive = &machine->drive` directly. The established pattern wires components through the owning module:
  - `am_bus_init`'s parameters (`am_machine.c:81`);
  - `am_memory_attach_*` (`:85`, `:97`, `:112`);
  - `am_bus_display_attach`, *"because the sink field is the bus's"* (`:524-540`).
- **Memory reaching into the bus.** D3.6 has memory read `memory->bus->drive`. No `memory->bus->` dereference exists in `am_memory.c` today.
- **Chipset reading drive fields.** D3.6 also has `am_chipset_disk_sense` read `am_drive_t` fields. Meanwhile D4.4 and D7.1(f) forbid the reverse (the drive reading chipset fields). The result is a two-way dependency between the modules (§16.2, §16.3).
- **Fix.**
  - Add an attach entry, for example `am_bus_drive_attach`.
  - Add a drive entry that returns the four sense bits, for example `am_drive_sense_bits(const am_drive_t *)`, and pass that **value** to the chipset.
  - Add the symmetric check: the chipset reads no `am_drive_t` field.

**A3-C5: "RTF-3 per-step worst case" is not a defined criterion.**
- D4.6 `:390-394` requires ≥ 1.15× *"on the mean and on the per-step worst case"*.
- ADR-0052 states that 1.15× *"is an AVERAGE-headroom necessary condition; it does NOT prove every field fits its ~20 ms budget"* (`0052:184-190`). "Per-step" is not defined anywhere, nor is its instrument.
- A synthesis or decode spike (about 6,334 words in one CCK) is exactly what the average hides.
- **Fix:** keep the mean at ≥ 1.15×, and define the worst case as a measurable figure. For example: the longest single field with a synthesis plus decode, against the governor's field budget, with its instrument named.

**A3-C6: the writes-quiet predicate and its outputs.**
- **Read words keep it false.** D5.4 takes A1's `pending`, which includes `dsk_fifo_n > 0` **in either direction** (`0031:609`). Quiet is therefore 0 whenever read words are queued, and indefinitely during a suspended read.
  - Guest writes stay safe (false negatives only).
  - But ADR-0059 D5 guard 4 gates write-back on it holding over an interval (`0059` D5, *"once guards 3 and 4 hold for an interval Gate 1 derives"*).
- **Outputs with no medium are undefined.** `*generation` and `*last_write_cck` are not specified when `medium == NULL`, which is exactly the state right after an eject.
- **Fix:** either restrict the predicate to the write direction or state the read-side false negatives, and specify both outputs with no medium.

**A3-C7: the fallback's shape.**
- **The notification's direction is unspecified.** D4.6's "the chipset can notify the drive" leaves open whether the chipset calls the drive (a chipset-to-drive edge) or sets a flag the drive polls.
- **Lazy rotation has constraints the ADR does not list.** It must still deliver the index, the 112-CCK read cadence, and the equal-period storing invariant.
- **Fix:** add these constraints, and state that engaging the fallback is an amendment to this ADR with its own Gate 2.

**A3-C8: DRESB's write-protect flip-flop has no disposition.**
- The sources: node0110, *"set their write-protect flip-flops"* (`ahrm_disk_nodes.txt:486-488`), and *"write protecting themselves"* (`:588-589`).
- I-DM2 only says this is not WPRO\*. The model stores writes after DRESB, and no Register row says so.
- `:588-589` also speaks of *"External disk drives"*. The motor-off row for DF0 is carried by `:321-322` in any case; say so.
- **Fix:** add a convention row with its trigger.

---

## MINOR

- **m-1.** D5.2 bullet 1 `:412-413` attributes "the controller's completion, or its disarm" to the write branch returning none. Under A1 `:608`, both reach bullet 2 ("not writing"). Only C-F2 gaps, a DMACON-shut gate and re-arm gaps reach bullet 1.
- **m-2.** D4.1 `:303-305` puts the drive call "inside the same CHIP profiler bucket". The bucket ends at `am_bus.c:98`, and the failure return is at `:99-107`. State that the drive tick runs only after a successful chipset tick.
- **m-3.** Register `:666`: "Encoder vector generator | owed | R0462 Gate 3 | Gate 3". The trigger is a schedule, the same class as attempt 2's m-5.
- **m-4.** D4.1 `:324-325`: `paula_disk_data_path_g5.txt:289` is a post-pin commit title, *"WORDSYNC interrupt is inhibited if DSKLEN write bit is set"*. Say "WinUAE master (after the pin) inhibits the WORDSYNC **interrupt**".
- **m-5.** I-DM2 `:75` says node0110 "reset[s]" the write-protect flip-flops; the source says **"set"** (`:487`).
- **m-6.** Model line `:17-20` says revisions 3–4 ran on Opus 5 in the main session. The user settings configure `claude-fable-5-1[1m]`. The commit trailers do say Opus 5, so this is consistent, but state how the model was established (rule 14 (a)).

---

## Attempt-2 findings: claimed repair vs actual text

| id | claimed | actual in revision 4 | status |
|---|---|---|---|
| B-1 | Controller clock (A1 rev 4); D4.2; Consequences; D7.1(d); m-8 answered | Clock and store split correct (`:329-355`, A1 `:568-614`); Consequences `:615-616` corrected; D7.1(d) `:502-506` present. **But** the WinUAE dissent is false (A3-B1) and the m-8 answer is unsourced with a vAmiga dissent omitted (A3-B3) | repaired in substance; new blockers |
| C-1 | Parallel review; re-check before ratification | Status `:8-13` | applied |
| C-2 | Alternative (I) adopted | D3.1 `:166-188`; B2 `:569-571` | applied; wiring mechanism A3-C4 |
| C-3 | Field-by-entry table, call sites, SEL0\* edge, DRESB row, shutdown | `:206-240`, Register `:657-658`; citations verified | applied; A3-C8 gap |
| C-4 | Pointer as state; compare `medium != NULL` | D1.6 `:111-122`; D7.1(e) `:514-518` | applied |
| C-5 | No read while writing | D4.1 `:320-325`; `disk.cpp:4646-4650` verified | applied |
| C-6 | Every run end; run defined; saturation; tests | `:407-426`. Write-to-write re-arm cannot trigger (A3-C1); wrap and seam undefined (A3-C2) | partial |
| C-7 | S-1 row | `:664` | applied |
| C-8 | Named chipset entries; structure checks | D4.4 `:367-375`; D7.1(f). Participant lists (A3-C3) and the reverse coupling (A3-C4) missing | partial |
| C-9 | Criterion and fallback | `:386-403`. Per-step half undefined (A3-C5); fallback shape (A3-C7) | partial |
| C-10 | Independent vectors; pinned ADF read-back; mid-write cases | `:481-487`, `:539-544`, `:508-511`; owed rows `:665-666` | applied (m-3) |
| C-11 | Both readings; swap test at cylinder 0 and above | `:279-285`, `:74`; `:490-493` verified | applied |
| C-12 | Future implications | `:620-631` | applied |
| C-13 | Insert refused; no synthesis at insert; `generation` ownership | `:464-472`, `:136-137` | applied; no-medium outputs A3-C6 |
| m-1 | Both halves of B1 | `:94-105` | applied |
| m-2 | "Extended" | `:290-294`, `:644`, `:701-704` | applied |
| m-3 | Selection in I-DM4 | `:77`, `:642` | applied |
| m-4 | Full path; stale row removed | `:381-383` | applied |
| m-5 | Gate 4 trigger | `:663` | applied |
| m-6 | Other change paths; C-DM13 | `:252-257`, `:268-270`, `:654` | applied |
| m-7 | Predicate in controller terms | `:446-449` | applied; read-FIFO semantics A3-C6 |
| m-8 | Effort unconfigured recorded | `:17-20` | applied (see m-6 above) |

---

## Revision 4's new decisions

| decision | finding |
|---|---|
| `am_drive_t` in `am_machine_t`, bus wiring pointer | Right choice. ADR-0023 D6 stays whole and `am_bus_reset` stays bookkeeping. The mechanism breaks the attach pattern (A3-C4) and misses the participant lists (A3-C3). |
| Medium pointer as drive state | Consistent. D1.6's ordering after `am_machine_init` matches `main.c:930` (ks_on_start runs after init and reset). |
| Field-by-entry reset mapping and call sites | Complete and sourced. `am_machine.c:462`, `:509-519` and `am_bus.c:371` verified. Missing the write-protect flip-flop (A3-C8). |
| A write completes whatever the drive does; equal periods | Correct, and all sources agree (A3-B1 corrects the record). The equal-period argument holds for a single arming (sweep result 0 bad) but not yet for re-arms (A3-C1). |
| No read call while writing | Sound. A1's `writing` covers the pre-start window and the presented tail. |
| Run ends, decoding, span saturation | Wrap and seam undefined (A3-C2); re-arm trigger wrong (A3-C1); parenthetical (m-1). |
| Writes-quiet predicate | Safe direction; read-side false negatives and no-medium outputs (A3-C6). |
| Named chipset entries | Right. The FLAG path goes through `icr_raise` (`am_cia.c:77-83`) to `irq_line`, then to the EXTER edge at `am_chipset.c:9565-9569`, one CCK later as disclosed. `am_chipset_disk_input` is already a ratified caller of the second IPL derivation point (`am_chipset.c` comment at the DSKSYN set). |
| RTF-3 criterion and fallback | A3-C5, A3-C7. |
| m-8 answer | A3-B3. |
| Insert/eject rules; `generation` ownership | Coherent with ADR-0059 D5 guards 3 and 4. No-medium outputs (A3-C6). |
| Acceptance independence | Adequate: a Python generator from the RKRM text, and a pinned independent ADF tool. |
| Future implications | Adequate. Add the fallback amendment note (A3-C7). |

**Citations checked and correct:**
- AHRM: `ahrm_disk_nodes.txt:300-301, 305-306, 308-310, 314-315, 321-322, 330-331, 334-336, 472-474, 486-488, 490-493, 537-539, 541-542, 550-554, 561-562, 584-589`.
- ADRs: `0015:340-344`, `0016:55-56`, `0016:67-68`, `0023:283-285`, `0024:86-92`, `0055:119`, `0055:157`, `0055:347-348`, `0059:550`, `0059:553-563`, `0060:347`, `0060:355-362`.
- Code: `am_bus.c:96-98, 355-362, 371`; `am_chipset.c:5568-5600, 9565-9569`; `am_memory.c:591`; `am_memory.h:218`; `am_machine.c:462, 509-519`; `am_kbd_model.c:421`; `main.c:150` (1,320,176); `mmu.h:22`; `test_agnus_skeleton.c:342`.
- Counts and arithmetic: 18 test files with an equality helper; 12,784 bytes = 6,392 × 2.
- Emulators: vAmiga `DiskControllerEvents.cpp:18-26, 46-47` and `DiskController.cpp:343-346`; WinUAE `disk.cpp:4646-4650` and `:4660`, `:4245-4277` (`disk_doupdate_read_nothing`, `uaerand()`).

---

## What is right and should survive

- **The drive as a machine component.** It keeps ADR-0023 D6 whole and the bus bookkeeping-only; the DRESB partition is sourced verbatim.
- **The controller/drive split.** The controller owns the clock and completion; the drive stores or reads only when selected, spinning and loaded; no read call while writing. With A3-B1 corrected, it has the primary floor, the ratified R0416 controller and both emulators behind it.
- **The reset table.** Including `last_write_cck`'s asymmetry (a machine reset rewinds the clock) and the harmless second decode at the RESET instruction's SEL0\* edge.
- **D1.** A caller-owned medium, one writer while inserted, and snapshot scope stated as machine + medium.
- **D2 and D5.3's structure.** Track identity, decode only on the buffer's identity, sectors applied only when wholly inside the run, C-DM7 and C-DM8.
- **D3.3's step argument and C-DM11/C-DM13.** The ESYNC edges are at least 5 CCK apart.
- **The I-DM1 weighing and the extended C-DK2.**
- **The D8 mapping** onto all six ADR-0059 D10 items.
- **The independent-vector and independent read-back plan.**

---

## Gate 3 model

**Opus**, per rule 13: a new machine component, a reset mapping and an MFM codec. Use `gate-deep-investigation` (Fable) only for a named question, for example the no-transition behaviour of Paula's serializer on a non-sync read (A3-B3), if hardware-adjacent evidence is sought.

---

**Final approval rests with Francesco.** This FAIL is a recommendation. For attempt 4:
- fix A3-B1 in both ADR-0061 and A1, with R0464's review told;
- fix A3-B2 and A3-B3;
- apply A3-C1 to C8 and the minors.

A3-C1 (the re-arm clock) also needs a decision in A1.

**Relevant paths:**
- `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md`
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (A1 at `:391-982`)
- `/home/francesco/projects/Aminds/releases/R0462_Drive_And_Medium/docs/gate2_attempt2_disposition.md`
- `/home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev4.c`
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c` (`:2038-2046`, `:5568-5600`)
- `/home/francesco/projects/Aminds/src/machine/am_machine.c` (`:81-112`, `:524-540`)
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0462_g0/src/winuae_975a167c/disk.cpp` (`:4656-4672`)
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0462_g0/arch/vAmiga_db1d4e5a4898cf9ec220d4c4620c87ae20a1384c/Core/Components/Paula/DiskController/DiskController.cpp` (`:281-293`, `:383-406`)
