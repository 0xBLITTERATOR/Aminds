# R0462 — Gate 2 Architecture Review, attempt 1 (blind), ADR-0061 draft revision 2

**Provenance.** This is the `gate-architecture-review` subagent's review, run
on **Opus 5** on 2026-09-15 and recorded as received. It has been reproduced
faithfully, with every finding and citation kept.

**Model and effort.** No `effortLevel` is set in either settings file, so the
effort is recorded as unknown.

- `.claude/settings.json` holds a `permissions` block only.
- `~/.claude/settings.json` holds `model: claude-fable-5-1[1m]`, which does
  not govern the subagent.

**What was reviewed.** `docs/adr/0061-drive-and-medium.md` at `8213facf`.
Every file:line was checked at that commit.

**Emulator sources.** WinUAE and vAmiga were re-fetched at their pins, and
all five sha256 values match the evidence file. AHRM node0132 was fetched and
its sha256 `a4f2c176…` matches.

## Verdict: FAIL

The review found five blocking findings:
- **B-1 and B-2:** two defects in the G5 FIFO design, each making the ADR's
  own acceptance tests contradict its decisions;
- **B-3:** a contradiction in the reset semantics of where the drive's state
  lives;
- **B-4:** a §28.3 scope violation under Francesco's 2026-09-10 ruling;
- **B-5:** two evidence anchors that do not hold their claims.

Most of the rest is sound.

**Genuinely new in this ADR:**
- a removable medium the machine does not own;
- the drive mechanism as new chipset state;
- a per-CCK drive tick;
- an MFM encoder and decoder inside `src/machine`;
- a structural change to a ratified, validated controller (the FIFO);
- the first driver of a CIA FLAG input.

**An ADR is needed**, because this changes state ownership and public surfaces
and amends ADR-0031, ADR-0055 and ADR-0022.

## BLOCKING

**B-1 — The FIFO's admission, clear points and length counter are undefined,
and "unreachable overflow" is false outside the steady state.**

- **Citation.** D4.2: *"Read. The drive's words are pushed into the FIFO"*;
  *"Overflow on read … C-DM9 … unreachable"*; D7.1(d): *"C-DM9 and C-DM10's
  counters stay at 0"*.
- **What the ratified design and code do.**
  - ADR-0031 D3 M-6 (`0031:147-152`) keeps the input path ungated by arming
    and DMACON; M-11 (`:219-228`) keeps words arriving while suspended.
  - With WORDSYNC clear, every word is accepted (`am_chipset.c:3148-3152`).
  - `dsk_synced` is set on every match (`:3188`), and arming does not clear
    it (`:2030-2046`).
- **What is undefined.** Which words enter the FIFO, when it clears, and where
  `dsk_lencnt` decrements.
- **Consequences.**
  - With the motor on, idle or suspended, the FIFO fills in 336 CCK. C-DM9
    then counts every revolution.
  - Under drop-newest, stale words are delivered first on the next read.
- **What the emulators do.**
  - WinUAE pushes only while DMA is enabled, a read is armed and length
    remains (`disk.cpp:4150`, `:4165-4169`). The length decrements at the
    push, and the FIFO clears at `DISK_start` (`:4454-4457`).
  - vAmiga pushes ungated, dropping the oldest (`DiskController.cpp:249`),
    and clears at every arm (`DiskControllerRegs.cpp:56`, `:76`, `:85`,
    `:91`) and at the sync that starts a read (`DiskController.cpp:321`).
- **What holds.** In an armed, unsuspended steady state, occupancy never
  exceeds 2.
- **Fix.**
  1. Decide the admission rule, the clear points and the placement of the
     length counter for each direction.
  2. Re-derive C-DM9 case by case.
  3. Restate M-6/M-11 as amended, keeping DSKBYTR, WORDEQUAL and DSKSYN on
     the ungated serializer.
  4. Add the resulting cases to the tests.

**B-2 — A write underrun happens at every write start, contradicting C-DM10
and D7.1(d).**

- **Why it happens.**
  - Drive word boundaries fall every 112 CCK, at a phase independent of the
    arming.
  - The first RAM fetch comes at the next slot, up to about 227 CCK later
    (ADR-0031 D7, N+1).
  - So every write meets one or two empty boundaries.
- **What the emulators do.**
  - WinUAE starts its serializer only after the first push: `fifo_filled`
    (`disk.cpp:3962`), set at `:5015` and reset at `:4457`.
  - vAmiga's `writeByte` does nothing on an empty FIFO
    (`DiskController.cpp:335-347`).
- **What is undefined.**
  - the fetch cap by remaining length (WinUAE `disk_dmal`, `:5045-5049`);
  - where the write-side length decrements;
  - the ordering of `dsk_active`, the counter and DSKBLK.
- **Fix.** Define when the serializer starts, what the head records before
  that point, the cap and the sequencing. Then re-derive C-DM10.

**B-3 — Drive state lives in `am_chipset_t`, which every reset clears, yet the
ADR says the latch and head survive reset.**

- **The contradiction in the ADR.**
  - D3's state table and D2.1's track buffer are in `am_chipset_t`.
  - D3.4 says *"The latch survives reset"*, and D7.1(b) tests it across
    `am_machine_reset` and RESET.
  - D1.4 itself argues the chipset's reset runs on RESET and resets the whole
    chipset.
- **What the code does.**
  - `am_chipset_reset` resets every field, with the rule that a field it
    leaves out keeps its pre-reset value (`am_chipset.c:396-406`; the disk
    fields are at `:716-725`).
  - It runs on RESET (`am_machine.c:462-463`).
  - `am_machine_reset` cascades to everything (`am_machine.h:168-171`), and
    it is the stage's boot reset (`guest.c:778`).
- **The dilemma.** Either the fields reset, which contradicts D3.4 and
  D7.1(b), or the reset gains an exemption, which amends ADR-0023 D6's "whole
  chipset". That amendment is not listed.
- **Also undefined.**
  - which entry is power-up;
  - the medium pointer across `am_bus_init`, which memsets it (`am_bus.c:355`),
    versus `am_bus_reset`, which keeps pointers (`:362-402`);
  - the keyboard hard reset that drives DRESB (`ahrm_disk_nodes.txt:586-587`).
- **Fix.**
  1. Partition the drive state into DRESB-reset (the motor latch) and
     power-up-only (CHNG\*, the head, the track buffer).
  2. Handle a dirty track across RESET.
  3. Map the entries: `am_machine_init`, `am_machine_reset` and RESET.
  4. State that the pointer survives `am_bus_reset`.
  5. List the ADR-0023 D6 amendment and align D7.1(b).

**B-4 — Amending ADR-0031's validated controller inside R0462 violates §28.3
as Francesco ruled it.**

- **The rule.** §28.3 (`Manifest:2672-2679`) says *"a validated machine
  behavior changes"* requires a new release. Francesco's correction of
  2026-09-10 forbids bundling such a change into a release opened for
  another objective. R0450 is the precedent.
- **Why the FIFO falls under it.**
  - It changes R0416's validated controller.
  - It is separately testable.
  - It carries its own test re-derivation and its own Gate 4.
  - "Cannot be met otherwise" is a dependency argument, not a scope argument.
- **Fix.**
  - R0462 returns to Gate 0 for scope.
  - A controller-FIFO release is opened, owning the ADR-0031 amendment. R0462
    depends on it, and the integration is serialized.
  - ADR-0061 keeps only the drive's use of the seam.
  - Bundling is otherwise Francesco's explicit decision.

**B-5 — Two evidence anchors do not hold their claims (§6.4).**

- **H-G5.1.**
  - *The ADR cites:* vAmiga six bytes at `:297`.
  - *The actual line:* `:297` holds `fifoHasWord`/`fifoCanStoreWord`. The six
    is at `:296` (`fifoIsFull … == 6`).
  - *Fix:* cite `:296`.
- **H-G5.5.**
  - *The ADR cites:* DSKBYTR at `:304`.
  - *The actual line:* `:304` is vAmiga's FIFO feed. The serializer feeding
    DSKBYT is at `:303` and `:320-321`.
  - *Fix:* cite `:303` and `:320-321`.

## CONDITIONS

**C-1 — Engage ADR-0016 B1.** ADR-0016 rejected *"Pointers to external buffers
… breaks byte-wise snapshot determinism"* (`0016:55-56`). D1 must say why a
removable medium differs.

**C-2 — D7.1(e) cannot use a plain machine memcmp.** `am_bus_t` sits inside
`am_machine_t` (`am_machine.h:99`), and the existing helpers exclude wiring
pointers (`test_agnus_skeleton.c:342`). The unused PAL tail of the buffer must
also be deterministic.

**C-3 — Decode at every end of a write transfer.** That includes aborts: a
DSKLEN bit-15-clear write, RESET, deselect and motor-off. Otherwise
writes-quiet can stay false indefinitely, and ADR-0059 D5 guard 4 never
clears.

**C-4 — Decoder rules.**
- The track buffer needs its own identity field.
- Sectors from the latest written span take precedence.
- A write shorter than one revolution leaves a remnant of up to 350 words, so
  C-DM8's trigger is ill-posed. Exclude sectors that straddle the span, or
  redefine the trigger.

**C-5 — GO confirms neither G2a/G2b/index nor the node015C reading.**
- ADR-0060 S6 lets admitted emulator evidence support *"only a convention
  with a hardware trigger"* (`0060:347`). Keep those rows open, owned by
  Platform Input, with hardware triggers.
- The literal wording *"Even bits are shifted left"* matches no bit numbering
  under the chosen reading. Record it as interpretation I-DM3.

**C-6 — Align the write tests with ADR-0059 D8.** D7.4's "a file saved from
the Shell" contradicts D8's no-input-device method (`0059:478-485`), and
D7.3's mechanism is unstated.

**C-7 — Complete the amendment surface.**
- ADR-0036 D6 (`0036:560-572`): a write slot with a full FIFO no longer sets
  `dma_slot_taken`, which is newly observable to the blitter.
- `dsk_dat`'s update point under the FIFO, which matters for CC-27 and M-8.

**C-8 — Disposition ADR-0055 E2 and E3 for per-CCK sampling.**
- E2 rejected per-CCK derivation (`0055:347-348`) and named E3 as the drive
  layer's option.
- State why a step pulse cannot rise and fall inside one CCK.
- Name a convention for SEL0\* and PB7 changing in the same write.

**C-9 — Worst-case cost.**
- Synthesis and decode run about 6,334 words inside one CCK, on every PB2
  change, even when deselected.
- Measure the spike at Gate 4.
- Gate re-synthesis on selection, or defer it to the word boundary.

**C-10 — Register completeness.** Add rows for:
- PB2→SIDEB\* non-inversion;
- the clock bit at the track wrap;
- INDEX with the motor on and no medium;
- node0110's DIRB wording versus node01AA's;
- the medium's exclusive-writer rule, and loading before insert;
- C-DK2 covering motor-off without a medium.

Also pin node0132 in an evidence file.

## MINOR

- **m-1.** `am_chipset_tick` has 14 call sites in 6 test files, not seven
  callers. The count of eighteen test files is correct.
- **m-2.** `am_memory.c` also holds the bus attach.
- **m-3.** D1.4's reset argument rules out `am_chipset_t`, not `am_machine_t`.
- **m-4.** H-G5.3 vanishes from the table without saying it became C-DM9.
- **m-5.** State CHNG\*'s latch polarity.
- **m-6.** The return type of `am_machine_disk_writes_quiet` is unstated.
- **m-7.** I-DM1's trigger cannot fire in D7.2; name a swap test.
- **m-8.** The drive tick sits outside the `CHIP` profiler bucket
  (`am_bus.c:96-98`); state how Gate 4 attributes it.
- **m-9.** The decisions list should gain B-3's reset mapping and B-4's split,
  each explained.

## What is right and should survive

- **D1's pointer.** Putting the medium pointer on `am_bus_t` respects ADR-0022's
  no-pointer rule, and it is correctly non-const.
- **Figures.** The size and stack figures are accurate.
- **Primary quotations.** Every AHRM and RKRM quotation checks out verbatim.
- **G5.** The finding and its primary floor are sound, and the emulator
  quotations and their dissents are honest.
- **Track geometry.** The arithmetic is verified.
- **FLAG as an edge.** node0132 is verified, and the latency disclosure is
  correct.
- **Coverage.** D8 covers all six items of ADR-0059 D10.
- **C-DK2.** Its narrowing is handed over honestly, and alternatives (B), (C),
  (D) and (F) are argued properly.

## Gate 3 model

**Opus**, per rule 13. The same holds for the split-off controller-FIFO
release. `gate-deep-investigation` should be used only for a specific finding.
