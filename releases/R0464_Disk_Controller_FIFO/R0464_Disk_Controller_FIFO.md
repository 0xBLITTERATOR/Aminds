# R0464 — The disk controller FIFO: Paula holds words between the serializer and the DMA slots

**OPENED 2026-09-15** under Manifest §28.3: *"a validated machine behavior
changes"*. It follows Francesco's standing ruling of 2026-09-10: such a
change gets its own release and is never bundled into a release opened for
another objective. R0450 is the precedent.

**Why it exists.** ADR-0061's blind Gate 2 attempt 1 (`releases/R0462_Drive_And_Medium/docs/gate2_review_attempt1.md`,
**B-4**) found that ADR-0061 amended ratified ADR-0031's validated
controller from inside R0462. This release takes that amendment out.

## What was found, and how

**The defect.** The shipped controller (R0416, ADR-0031) cannot sustain a
drive's word rate.
- It overwrites a one-word buffer when a word arrives before the previous
  one has moved (`am_chipset.c:3155-3161`, convention CC-26).
- It moves words only at the three disk DMA slots, hpos `$07`/`$09`/`$0B`
  (`am_chipset.c:5506-5510`), on a 227/228-CCK line.
- At the admitted rate of one word per 112 CCK (ADR-0060 S6, G2b), a script
  of those rules loses **48.9 % of read words and 65.5 % of write words**.

**Gate 0 already exists.** It is R0462's Gate 0 addendum 2
(`releases/R0462_Drive_And_Medium/docs/research_gate0.md:448-510`, evidence
`releases/R0462_Drive_And_Medium/docs/sources/paula_disk_data_path_g5.txt`).

- **Primary sources.** They entail that Paula holds **at least two words**
  and that **flow control is Paula's**: 2 µs cells, three disk slots per
  line, no drive handshake, and DMAL as the request line to Agnus (that
  Paula drives it, and that the internal drive also lacks a handshake, are
  inferences).
- **Emulator evidence (hypothesis grade, ADR-0027 A1.6(2)).** WinUAE and
  vAmiga both model a **three-word FIFO**.
- **Dissents recorded:** request sampling, overflow policy, and the
  write-side DSKBLK instant.

## Status (2026-09-15)

**Gate 0 COMPLETE** (`docs/research_gate0.md`). **ADR-0031 Amendment A1, revision 6**
(`docs/adr/0031-disk-dma.md`, end of file). Gate 2:
- attempt 1 FAIL (four blockers);
- attempt 2 FAIL on one narrow evidence blocker, with the rules confirmed
  sound by an independent model;
- attempt 3 PASS WITH CONDITIONS on revision 3.

**Revision 4 changes a rule, so it is re-reviewed.** ADR-0061's Gate 2
attempt 2 (B-1) showed that revision 3 let the drive's word boundary clock
the write serializer, so a write armed with DF0 deselected, stopped or empty
never completed. Revision 4 gives the controller its own serializer clock and
answers attempt 3's conditions. Its sweep is
`docs/analysis/fifo_rule_sweep_rev4.c`. Attempt 4 FAIL (a false WinUAE citation; the clock's phase at a re-arm; the matrix budget) → revision 5 (keep-phase clock, re-arm sweep `fifo_rule_sweep_rev5.c`). **Attempt 5 PASS WITH CONDITIONS** (text and test plan only) → revision 6 applies them. **RATIFIED by Francesco 2026-09-16** ("Ratifico A1 rev 6"), after ADR-0061's attempt 5 raised no A1 point. **Gate 1 CLOSED 2026-09-16** (`specs/disk_controller_fifo.md`: the state and its layout, the boundary's three entries with `am_chipset_disk_output` as a query, the read and write rules, the clock's phase and run conditions, the order inside the tick, the pre-declared `verify` matrix of ≈ 43 s with its cut order, and the two test targets). **Next: Gate 3** (Opus, rule 13), integrated before R0462.

**Owed at Gate 5** (from ADR-0061's Gate 2 attempt 6 sweep): A1's steady-state
paragraphs state contiguity unqualified, while its own Register row discloses
the re-arm gaps. The Gate 5 annotation carries ADR-0061's qualifier, so the
two documents do not read differently in isolation.

## What Gate 0 owed (answered in `docs/research_gate0.md`)

These come from ADR-0061 Gate 2 attempt 1: **B-1, B-2, B-5, C-7**. Each needs
a **Gate 0 addendum** that reads the emulators' rules at their pins, before
the design is written:

1. **Admission.** Which words enter the FIFO:
   - WinUAE pushes only while DMA is enabled, a read is armed and length
     remains (`disk.cpp:4150`, `:4165-4169`);
   - vAmiga pushes ungated and drops the oldest (`DiskController.cpp:249`).

   **Constraint:** ratified ADR-0031 M-6 keeps DSKBYTR, WORDEQUAL and DSKSYN
   ungated (`0031:147-152`). That must stay true of the serializer.
2. **Clear points:**
   - WinUAE clears at `DISK_start` (`:4454-4457`), except on a **read** re-arm
     while active (`:4699-4704`);
   - vAmiga clears at every arm (`DiskControllerRegs.cpp:56`, `:76`, `:85`,
     `:91`) and at the sync that starts a read (`DiskController.cpp:321`).
3. **Where the length counter decrements:** at the push (WinUAE) or at the
   slot (vAmiga), on each side.
4. **Write-side serializer start.** WinUAE starts only after the first push
   (`fifo_filled`, `disk.cpp:3962`, `:5015`, `:4457`); vAmiga's `writeByte`
   does nothing on an empty FIFO (`DiskController.cpp:335-347`). Also the
   fetch cap by remaining length (`disk.cpp:5045-5049`), and the ordering of
   `dsk_active` and DSKBLK.
5. **Interaction with ADR-0036 D6.** A write slot with a full FIFO no longer
   sets `dma_slot_taken`, which the blitter can observe
   (`0036:560-572`).
6. **`dsk_dat`'s update point** under the FIFO: CC-27's DSKDATR read-back,
   and M-8's WORDEQUAL.
7. **The R0416 tests** that assume the one-word buffer: a repository sweep
   for `dsk_datpend` and `dsk_dat`, with a disposition for each.

## Scope

- **The controller FIFO** inside `am_chipset_t`, behind the existing drive
  boundary (`am_chipset_disk_input` / `am_chipset_disk_output`, ADR-0031
  D2), plus the query `am_chipset_disk_write_state`.
- **The controller's own write serializer clock**, so a write completes
  whatever the drive does.
- **An amendment to ADR-0031** (decisions 1–4 and 8, CC-26 and M-11), in the form
  ADR-0036 Amendment A1 used, with dissents recorded against CC-27 and
  decision 5's bug 2.
- **The re-derived R0416 controller tests**, plus new host tests that inject
  words at 100–120 CCK per word with no drive layer. The bench posture from
  ADR-0031 is used.

## What it does NOT do

- **No drive, medium, track synthesis or index.** Those are R0462.
- **No change** to WORDSYNC's sync rules, arming, DSKSYN or the
  suspend-on-DMACON-clear decision, except where the FIFO forces a stated
  restatement.

## Dependencies

- **R0462 depends on this release.** Its drive feeds the FIFO. ADR-0061
  keeps only the drive's use of the seam.
- **Integration order.** R0464 is integrated before R0462
  (`CONCURRENT_RELEASE_PROTOCOL.md`).

## Model

Opus, per rule 13: genuinely new controller state in a ratified mechanism.

## Objective

The disk controller moves every word a drive delivers at the real rate, in
both directions, with no loss and no stale word in any transfer that is not
suspended by DMACON or re-armed mid-way (those cases are disclosed and
counted). A write completes whatever the drive does. This is shown on the
host by bench injection at 100–120 CCK per word, and then by Kickstart 1.3
reading and writing synthesised tracks through R0462.
