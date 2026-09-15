> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-15, reviewing ADR-0061 draft revision 3 at `240180fd`. Every finding and citation is kept.

# R0462 — Gate 2 Architecture Review, attempt 2 (blind): ADR-0061 draft revision 3

**Reviewed:** `docs/adr/0061-drive-and-medium.md` at `240180fd`, extracted with `git show` to my scratchpad. I cited the code at that commit; my working copy is at the same HEAD. Nothing in the repository was edited.

**Model and effort in force:**
- This subagent ran on **Opus 5** (`claude-opus-5`), the `gate-architecture-review` frontmatter default.
- `.claude/settings.json` holds only a `permissions` block: no model, no `effortLevel`.
- `~/.claude/settings.json` holds `model: claude-fable-5-1[1m]` and no `effortLevel`. That setting governs the main session, not this subagent.
- **Effort is not configured, so it is recorded as unknown.**
- The Machine Timing design-phase override is closed and does not apply.

**Evidence re-read:**
- The AHRM and RKRM quotations in `releases/R0462_Drive_And_Medium/docs/sources/`.
- The emulator excerpts, plus WinUAE `975a167c` and vAmiga `db1d4e5a` read at their pins (local copies from Gate 0).
- ADR-0015, 0016, 0022, 0023, 0024, 0031 (with A1 revision 3), 0034, 0055, 0059 rev 7 and 0060.
- `PLATFORM_INPUT_MILESTONE_STATE.md`.

---

## Verdict: **FAIL** (recommendation for Francesco's decision)

Revision 3 repairs attempt 1's structural blockers:
- the drive leaves the chipset, so ADR-0023 D6 stands;
- the FIFO moves to R0464;
- the reset mapping is grounded in the AHRM's DRESB text.

One new blocking defect remains, and it comes from combining ADR-0061 with A1:
- **The write serializer is now clocked only by a selected, spinning, loaded DF0.**
- A write armed in any other state never completes.
- That contradicts the primary floor, both emulators, the ratified R0416 controller and the ADR's own Consequences.

The fix is local, but it changes the tick decision (D4.1), the eject rules (D6) and the acceptance tests (D7). So it needs re-review, not a condition.

**Genuinely new in this ADR:**
- a component outside the chipset holding device state, `am_drive_t` on `am_bus_t`;
- a removable medium the machine does not own, attached by a pointer that is guest-observable state;
- a four-entry reset mapping in which drive state survives the RESET instruction;
- a per-CCK drive tick in `enter_one_cck`;
- an MFM encoder and decoder inside `src/machine`;
- the first driver of a CIA FLAG input;
- the machine side of the persistence contract (writes-quiet and `generation`).

**An ADR is required** (§7.5, §30.7). It changes state ownership, adds public surfaces and amends ADR-0055 D2, ADR-0031 decision 9 and ADR-0022 D5.

---

## Attempt-1 findings: claimed repair vs actual text

| id | claimed | actual | status |
|---|---|---|---|
| B-1 | Moved to R0464 | A1.2 items 3–4 define admission, clearing and the length counter. ADR-0061 D4.1 calls `am_chipset_disk_input` ungated, which matches M-6. **But** D4.1 also calls it during a write (C-5 below) | moved; residue in C-5 |
| B-2 | Moved; ADR-0061 records nothing on "none" | D4.1: *"If it returns none (before the serializer starts, or C-F2), record nothing"* matches A1.2 item 6. **But** A1 moves write completion to the take, and D4.1 calls the take only under drive conditions. That produces the new B-1 | moved; new B-1 |
| B-3 | Repaired by relocation | `am_drive_t` is on `am_bus_t`; ADR-0023 D6 is not amended; the D3.2 table is grounded (`ahrm_disk_nodes.txt:580-589` verified verbatim) | **mostly repaired**. Still open: per-field mapping (C-3), a placement alternative not considered (C-2), and the pointer's category (C-4) |
| B-4 | R0464 opened | State file row R0464, A1 Status, alternative H | **repaired** |
| B-5 | Subject moved | The G5 rows are gone from ADR-0061 | **repaired** |
| C-1 | D1.4 engages B1 | Only B1's snapshot half is answered. Its *"allocation/ownership ambiguity"* half (`0016:55-56`) is answered in substance by D1.2 and D6's exclusive-writer rule, but D1.4 does not say so | applied; m-1 |
| C-2 | Helpers plus a media comparison; PAL tail zeroed | D2.1 and D7.1(e) are present. The helpers exclude the medium pointer as "wiring", so medium presence is never compared (C-4) | partial |
| C-3 | Decode at every end of a write | D5.2's list omits A1's re-arm while active (A1.2 item 3) | partial; C-6 |
| C-4 | Track identity; wholly-inside span rule | Present. A span split by a re-arm or a C-F2 gap is undefined (C-6) | partial |
| C-5 | Hypotheses stay open; I-DM3 recorded | D7.2 and the Register rows are present | **applied** |
| C-6 | Startup-sequence method | D7.3 cites ADR-0059 D8 | **applied** |
| C-7 | Moved to R0464 | A1.2 items 2 and 8 | **moved** |
| C-8 | E2, E3, ESYNC, C-DM11 | Present. The ESYNC argument is sound (m-6). E2's cost ground is only half answered (C-9) | applied; C-9 |
| C-9 | Synthesis gated; Gate 4 worst case | D2.2 and D4.3 are present; no pass criterion (C-9) | partial |
| C-10 | New Register rows | Present. The node0132 row is stale and its path wrong (m-4) | applied; m-4 |
| m-1 | "14 sites in 6 files" | Verified: 14 calls in 6 `.c` files (a 15th match is a comment in `check_denise_structure.sh:285`) | applied |
| m-2, m-3, m-5, m-6, m-7, m-8 | applied | Verified in D1.5, D3.1, D5.4, D7.1(b) and D4.1 | applied |
| m-4 | Moved | — | moved |
| m-9 | Reset mapping added to the decisions | Decision 2 is present | applied |

**Citations checked and correct:**
- `am_bus.c:96-98`, `:355`, `:362-402` (the POWER-ON POSTURE quote is at `:389-390`)
- `am_bus.h:543`, `:570`
- `am_memory.h:218`, `am_memory.c:591`
- `am_chipset.c:396-406`, `:3272-3273`, `:9565-9569`
- `am_machine.c:421-422`, `:462-463`
- `am_cia.c:77-83`, `am_cia.h:64`
- `am_kbd_model.c:421`
- `main.c:150` (1,320,176 bytes), `mmu.h:22`
- `test_agnus_skeleton.c:342`
- `0016:55-56`, `:67-68`
- `0024:86-92`
- `0060:347`, `:355-362`
- `0059:550`, `:553-563`
- every `ahrm_disk_nodes.txt` line cited
- `rkrm_…txt:59-60`, `:64-81`, `:135-140`, `:193-195`, `:304-307`, `:317-319`
- the emulator evidence at `:42-44`, `:153-159`, `:166`

---

## BLOCKING

### B-1: A write completes only while DF0 is selected, spinning and loaded

**The text.** D4.1: *"At a word boundary, with SEL0\* low and a medium present: … write: call `am_chipset_disk_output`"*. Word boundaries exist only *"With the motor on, advance `rot_cck`; every 112 CCK, advance `word`"*. Consequences: *"With no medium, behaviour is unchanged by construction"*.

**Why it hangs.**
- A1.2 item 6 moves write completion to the take: *"When a take empties the FIFO and `dsk_lencnt == 0`, the controller raises DSKBLK and clears `dsk_active`"*. The take happens only inside `am_chipset_disk_output`, which ADR-0061 calls only in that drive state.
- A write armed with DF0 deselected, the motor off, or no medium therefore never raises DSKBLK, and `dsk_active` stays set for ever.
- An eject during a write (D6 makes eject legal between any two steps) hangs the write the same way.
- R0463's writes-quiet guard then stays false for as long as the guest leaves that write armed.

**What the sources and the code say.**
- **Primary floor** (`research_gate0.md` addendum 2; A1.1): the drive has no handshake line, and flow control is Paula's. Paula's serializer runs on Paula's clock, and the drive only listens on DKWDB-, *"Data is written only to selected drives"* (`ahrm_disk_nodes.txt:552-554`). Nothing makes completion depend on the drive.
- **The ratified, validated R0416 controller** completes a write with no drive at all: `dsk_tick` decrements and raises DSKBLK at `am_chipset.c:5568-5600`, independently of any `am_chipset_disk_output` call.
- **WinUAE** runs the write serializer with no active drive: `disk.cpp:4656-4672`, `/* no active floppy (selected and motor active) found but DMA was active */ … disk_doupdate_write(cycles, get_floppy_speed())`.
- **vAmiga** takes FIFO bytes whether or not a drive exists: `DiskController.cpp:256-278` and `:346`, `if (drive) drive->write8AndRotate(outgoing)`.

So Consequences' "unchanged by construction" is false for writes. A validated behaviour would change without disclosure, and Historical Fidelity (§7.3, first) is broken in the same stroke.

**Fix.**
1. Separate the controller's write cadence from the drive's rotation. A Paula-side 112-CCK write cadence would call `am_chipset_disk_output` at every tick while a write is active, **whatever** SEL0\*, the motor or the medium. The drive stores the returned word only when it is selected, spinning and loaded.
   - If the cadence is judged to belong to the controller rather than the drive module, it is A1's to state. Coordinate with R0464 before either ADR is ratified.
2. Correct Consequences.
3. Add D7.1(d) cases: a write completing with DF0 deselected, with the motor off, with no medium, and with an eject mid-write.
4. Answer ADR-0055 D4's handed-over question m-8 here: does an empty or deselected drive deliver words to a read? WinUAE's `disk_doupdate_read_nothing` (`:4660`) is the dissent to record. ADR-0055 D4 and its Future implications say the drive layer *"answers m-8's question"*, and revision 3 never mentions it.

---

## CONDITIONS (to carry into the re-attempt)

### C-1: A1 has not passed Gate 2

ADR-0061's Status says attempt 2 *"runs after A1's own Gate 2"*. A1 is at revision 3, *"AWAITING GATE 2 (attempt 3)"* (`0031:393-394`). This review therefore assumes A1's boundary semantics as proposed. Re-check ADR-0061 against A1's ratified text, and against B-1's cadence question.

### C-2: The placement alternative that was not considered

- ADR-0015 D1/D8's established pattern is that `am_machine_t` owns the components and the bus holds wiring pointers to them (`timing`, `chipset`).
- The cited precedent, `external_ipl`, is a one-byte connector line level, not a device.
- Embedding a 12.8 KB device mechanism *by value* in the arbitration component widens `am_bus`'s responsibility (§14.2, §15.6). It also contradicts `am_bus_reset`'s "Bookkeeping only" contract (`am_bus.c:371`).

**Add alternative (I):** `am_drive_t` as a member of `am_machine_t`, reached through a bus wiring pointer. Argue the choice either way. Both placements satisfy ADR-0023 D6, so the choice does not decide B-3.

### C-3: Complete the reset mapping, field by field and entry by entry

D3.2 names `chng`, `motor`, `cyl` and the track. It leaves unspecified:
- `prev_pins`: zero, or the reset pin level `$8F`?
- `rot_cck` and `word`;
- the written span;
- `bad_sectors`;
- `last_write_cck`. `am_timing_reset` rewinds `cck`, so a kept stamp would lie in the future.

The mapping also needs:
- **Call sites.** The RESET clause in `am_machine.c:462` must call the drive, and `am_bus_init`/`am_bus_reset` change. The Blast radius lists neither.
- **The RESET instruction's pin effect.** CIA-B's reset makes DDRB 0, so SEL0\* reads high. That fires D5.2's "SEL0\* going high" trigger in the next tick; state that the double decode is harmless.
- **`am_machine_shutdown`** (`am_machine.c:509-519`) decodes nothing, so a dirty track is lost unless it is ejected first. State whether that is intended.
- **A Register row for timing.** DRESB's ~17 µs pulse (`:584-585`) is applied at the instruction boundary, not timed against the drive tick.

### C-4: The medium pointer is state, not wiring

D1.6 justifies its survival across reset by *"wiring is identity, not state (ADR-0015 D8)"*. But:
- Insert and eject are guest-observable input events (D4.1, *"recorded by colour clock"*);
- ADR-0015 D8's exclusion rests on pointers *"set once at init and never change"* (`0015:342-343`).

Justify survival on physical grounds instead: the diskette stays in the drive. D7.1(e) must compare `medium != NULL` across machines, because the existing helpers would silently exclude it.

### C-5: No read call while a write is active

D4.1 calls `am_chipset_disk_input` at every boundary, including during a write. Under A1's ungated M-6 path that:
- sets DSKSYN and WORDEQUAL from the old track under a writing head;
- overwrites `dsk_dat`, which contradicts A1.2 item 2's statement that write-direction values *"follow the new fetch cadence"*.

WinUAE does not read while writing (`disk.cpp:4646-4650`). WinUAE master inhibits WORDSYNC while writing (`paula_disk_data_path_g5.txt:289`). Specify the gating; the drive infers DKWEB- from the controller's write state.

### C-6: The write-end list and the written span

- **D5.2 misses A1's re-arm while active** (A1.2 item 3: *"This includes a re-arm while a transfer is active"*), including a write re-armed as a read. Add every arming and disarm as an end of a write.
- **D5.1's single span is undefined when one dirty track holds more than one run.** A C-F2 gap or a re-arm makes two runs. Define the result, either as "decode at each run end" or as a union rule, and add a span of at least one track length (a write longer than one revolution).
- **Otherwise D5.4's contract fails.** *"quiet = 1 therefore means every decodable guest write is in `bytes`"* is exactly what R0463's persistence rests on.

### C-7: Scope flag S-1 is missing from the Register

The state file's R0464 row assigns **S-1 (owner R0462)**: `dsk_synced` is set at idle sync matches and kept at arming, so with a continuously fed drive a WORDSYNC read could start at once. ADR-0061's continuous feed is what makes this reachable, yet the ADR never mentions it.

Add the row with its trigger (a Kickstart read failure traced to it) and its §28.3 routing.

### C-8: The layer boundary and the Blast radius

- **The drive TU would select chip internals directly:** `am_cia_port_b_pin(&chipset->cia_b, …)`, `am_cia_flag_input(&chipset->cia_b)`, plus `dsk_active`, the direction and the FIFO count for D5.2 and D5.4. ADR-0023 D6's rule is that *"the machine stops selecting chip internals from outside the boundary (§14.2)"* (`0023:283-285`).
- **Fix:** name the chipset-boundary entries (for example an index entry and a disk write-state query), or argue the reach explicitly.
- **Add to Consequences:**
  - those entries;
  - the RESET clause;
  - the `am_bus_init`/`am_bus_reset` edits;
  - the update to `tests/check_disk_sense_structure.sh` clause (3) for the changed call;
  - the `check_bus_discipline.sh` impact of the bus calling a new module.

### C-9: Cost criterion and fallback

- **Always-paid cost.** Motor off is still five pin samples per CCK on the hottest loop in the machine, about 3.5 M times a second. ADR-0055 E2 rejected per-CCK work *on cost* (`0055:347-348`). "The tick exists for rotation" answers the need, not the cost.
- **Pre-declare the Gate 4 criterion:** Francesco's 2026-09-04 real-time-is-fidelity ruling, RTF-3 at ≥ 1.15×, mean and per-step worst case.
- **Name the fallback.** PB0–PB3 change only through CIA-B PRB/DDRB writes and CIA reset. PBON touches only PB6/PB7, and PB7 matters only at a SEL0\* edge. So E1's "the event set is not closed" objection does not hold for the drive's pins, and sampling on those events is a viable cheaper design.

### C-10: Acceptance independence (B-iii)

- **(a) The encoder vectors need a stated source.** D7.1(a)'s "one sector's MFM words" must say where the expected words come from and that they are not produced by the unit under test. Round trips are self-consistent only: an encoder and decoder sharing the same error pass.
- **(b) D7.3's read-back is not independent.** Re-synthesis followed by a Kickstart read goes through the model's own encoder. Add a host check of the medium's `bytes` after the write, with the independent ADF tool pinned under ADR-0059 D8: the file exists, its content is correct, and the filesystem is valid.
- **(c) Add D7.1 cases for B-1, C-5 and C-6:** a re-arm, a RESET instruction mid-write, `am_machine_reset` mid-write, and eject mid-write.

### C-11: I-DM1 weighing (Gate 0 protocol B-ii)

I-DM1 cites only Table 8-5's *"a step pulse"*. node0110 says *"Flop is reset when drive is selected and the head stepped"* (`ahrm_disk_nodes.txt:490-493`, quoted in `research_gate0.md:116-117`), and "head stepped" leans against a refused step clearing the latch. Record both readings and say why Table 8-5 governs, or keep I-DM1 explicitly unresolved.

### C-12: The Future implications section is missing (§30.7)

ADR-0061 has no Future implications section. The Manifest lists it among what *"Each ADR must describe"*. ADR-0059 also lacks one, but that is no precedent against the Manifest.

The obvious contents:
- external drives and the ID shift register;
- the swap command;
- save-states covering machine + medium;
- event-driven sampling.

### C-13: Insert and eject legality gaps

- **Insert over a present medium** is unspecified. Return an error, or eject implicitly.
- **D2.2 and D6 contradict each other on insert.** D2.2 says synthesis happens *"at insert"*; D6 says insert *"invalidates the track"*. Pick one.
- **`generation`'s behaviour on a swap** is unspecified. Is it reset at insert? Who owns the mark?

---

## MINOR

- **m-1.** D1.4 should say that B1's ownership half is answered by D1.2 and D6.
- **m-2.** C-DK2 is called "narrowed", but old C-DK2 was already motor-off only (`0055:113-120`). The new row *extends* it to the with-medium case. Decision for Francesco 3 should say so.
- **m-3.** I-DM4's statement and its Register row omit selection, while D4.1 and D7.1(c) gate the index on SEL0\* (node01AA: *"A selected drive pulses"*). Align them.
- **m-4.** The ADR cites `docs/sources/ahrm_node0132.txt`; the file is at `releases/R0462_Drive_And_Medium/docs/sources/ahrm_node0132.txt`. The Register row "pinned — R0462 Gate 3" is stale: it is already pinned, with the HTML sha256 `a4f2c176…` in the file header.
- **m-5.** "Drive tick per-step worst case", trigger "Gate 4", is a scheduled task, not a reopening trigger. Give it one: a Gate 4 reading below criterion.
- **m-6.** D3.3's ESYNC argument holds. Complete it: the other PB0–PB3 change paths (DDRB writes, CIA reset at RESET) are also at least one tick apart, and PBON touches only PB6/PB7. Also cover SEL0\* and PB0 falling in one PRB write, the step analogue of C-DM11.
- **m-7.** D5.4's "no write armed on DF0": the controller has no notion of DF0. Spell the predicate out in controller terms (A1's `dsk_active` and direction, plus `dsk_fifo_n`).
- **m-8.** The Model line should also say the ADR relies on a Gate 2 run whose effort is not configured.

---

## What is right and should survive

- **The reset partition itself.** The DRESB mapping (motor latch only on the RESET instruction; power-up posture on `am_machine_init`/`am_machine_reset`) is correctly sourced, verbatim, and keeps ADR-0023 D6 whole. The keyboard row is honest: on the board, Ctrl-Amiga-Amiga reaches only `am_kbd_post_reset` (`kbd_input.c:48`) and never resets the machine, and ADR-0034 records the A500 `/KBRST` source gap (`0034:504`).
- **D1.** The caller-owned medium, the size, stack and equality arguments (figures verified), non-const, and the exclusive-writer rule.
- **D2.** The geometry and gap arithmetic check out:
  - 6,334 − 350 = 6,392 − 408 = 5,984 = 11 × 544;
  - 0.2 s × 3,546,895 / 112 ≈ 6,334.
  - Synthesis is correctly gated and deferred to the word boundary, with its own track identity.
- **D3.4 and D3.5.** They follow the AHRM. The side polarity and DIRB wording differences are registered. C-DK1 is correctly retired.
- **D4.2.** FLAG is an edge (node0132 verified), the one-CCK EXTER latency is correctly derived from `am_chipset.c:9565-9569`, and it is disclosed.
- **D5.3.** The decoder works on the track's identity, not the head's position. The wholly-inside-span rule and the C-DM7 and C-DM8 dispositions are right.
- **D7.2.** GO does not discharge G1–G4, I-DM3 or I-DM4, consistent with ADR-0060 S6 (`0060:347`).
- **D8.** It covers all six items of ADR-0059 D10 (`0059:553-563`).
- **Scope (§6.5, §28.3).** Retiring the sense-line constants, the FLAG driver and ADR-0031 decision 9's step/side/motor meaning were each assigned in advance to "release 2" by ratified ADR-0055 D4 and its Future implications, so they are this release's objective, not bundling. The FIFO correctly left for R0464.

---

## Gate 3 model

**Opus**, per rule 13. This release adds a new component, a reset mapping and an MFM codec. `gate-deep-investigation` (Fable) should be used only for one specific finding, for example the A500 internal drive's index gating or C-11's CHNG\* question, if hardware-adjacent evidence is sought.

---

**Final approval rests with Francesco.** This FAIL is a recommendation. Re-attempt after revision 4 answers B-1, which needs coordination with R0464 on where the write cadence lives, and C-1 to C-13.

**Relevant paths:**
- `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md`
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (A1 at `:391-844`)
- `/home/francesco/projects/Aminds/releases/R0462_Drive_And_Medium/docs/gate2_review_attempt1.md`
- `/home/francesco/projects/Aminds/releases/R0462_Drive_And_Medium/docs/gate2_attempt1_disposition.md`
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c` (`:5568-5600`, ratified write completion)
- `/home/francesco/projects/Aminds/src/machine/am_machine.c` (`:462`, `:509-519`)
- `/home/francesco/projects/Aminds/PLATFORM_INPUT_MILESTONE_STATE.md` (R0464 row, S-1)
