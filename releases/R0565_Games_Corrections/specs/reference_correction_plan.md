R0565 - GATE 1 SPECIFICATION, SECTION I: THE REFERENCE CORRECTION PLAN (ONE BASE-PLUS-PATCH, AFTER R0563's)
2026-11-22. Opus 5.5. Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (unchanged by Gate 2 attempt 2; restamped with the release's texts) (the Gate 2 rework of attempt 1; first ratified text eb8c6adf).
His Q1 a, within the bundled answer "a: tutte raccomandate (Recommended)": one Reference correction patch for the
release (R0556's precedent, R4 a). Procedure: ADR-0023 Amendment A1; reference/README.md "The procedure", steps 1-6.
Gate 1 writes NOTHING under reference/. This is the plan Gate 3 executes.

1. THE PATCH
- Name: reference/corrections/R0565_games_corrections.patch. The file-name order puts it after
  R0563_register_write_latency.patch (README: corrections apply "in file-name order").
- A unified diff with paths a/src/machine/... and a/include/aminds/... only (step 1), never a path outside those
  two trees.
- Cut against the named commit 8aa205e5 plus every earlier correction, applied strictly in order: R0530, R0531,
  R0549, R0551, R0556, R0557, R0563. So its line numbers are exact for the sequential application. Like R0556's
  and R0563's, it is not required to apply to the named commit alone.
- Contents, by correction (the rules and lines are the spec's sections A-G, the Ref columns):
    src/machine/am_chipset.c    A (DSKLEN start: one line + comment annotations); D (bpl_ddf_window's clause +
                                 comments); G (custom decode case $02A, class BEAM_WRITE)
    src/machine/am_cia.c        B (SDR write, the TA-underflow block, the CRA clear, comments)
    src/machine/am_memory.c     C (window row, offset mask, comments); G (custom_reg_for_cycle's class case;
                                 path_word_write's route)
    src/machine/am_timing.c     G (the wrap under the line wrap with >=; C-IL3 kept; am_timing_set_field_long)
    src/machine/am_bus.c        G (am_bus_field_flop_write)
    src/machine/am_cpu.c        E (cur_opcode store; ae_consumed_bytes; the push); F (trace_pending writers,
                                 vector 9's cell, am_cpu_take_trace, the comment at :1731)
    src/machine/am_machine.c    F (the trace clause ahead of the poll)
    include/aminds/am_cia.h     B (two fields)
    include/aminds/am_cpu.h     E, F (cur_opcode, trace_pending; am_cpu_take_trace; the stopped block's annotation)
    include/aminds/am_timing.h  G (the setter)
    include/aminds/am_bus.h     G (the entry)
    include/aminds/am_chipset.h A (dsk_synced's text); G (the class)
    include/aminds/am_memory.h  C (the map text); G (the VPOSW sentence)
  Thirteen files. The hunk count is recorded at Gate 3.
- The five DA DECIDERE points are decided by his answers, as received (docs/gate0/risposte.md, 2026-11-22):
  E-1 "a: solo questa istruzione (Recommended)"; G4 "a: solo l'accensione (Recommended)"; CC-45, the C-IL7
  line-312 case and CC-48 (1) "a: tutte raccomandate (Recommended)". The patch is cut with those readings.
  The patch's README row quotes them.

2. HOW IT IS MADE (Gate 3, step 2)
(1) Write the change in the Reference tree's working copy (reference/src/machine, reference/include/aminds),
    exactly the spec's text.
(2) Produce the patch: extract the named commit with every earlier patch applied into a clean directory under
    /home/francesco/aminds-build/, then diff -u that against (1), with a/ and b/ prefixes.
(3) Strict application (step 2): on a second clean extract of 8aa205e5, apply the seven earlier patches, then
    this one, with `git apply --check` then `git apply` (no fuzz, whole or nothing). The result must equal (1)
    byte for byte.
(4) reference/src and reference/include are made equal to the result (step 3).
(5) MANIFEST.sha256 is regenerated: every file's hash plus one line per patch (step 4).
(6) The README correction table gains one row (step 5). Its form follows R0563's row:
      `corrections/R0565_games_corrections.patch` | <sha256> |
      R0565 (ADR-0031 A3, ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 / ADR-0025
      A1, RATIFIED by Francesco 2026-11-22, "ok ratifico a priori tutto quello che avrai da richiedermi al
      punto 2", within his Q1-Q11, and his answers of 2026-11-22 to the five points outside it, as received; seven corrections in
      one patch, his Q1 a): the WORDSYNC gate closed by the starting write (CC-42); CIA serial output, 16 Timer A
      underflows to SP (CC-43/44/45); chip RAM repeated to $1FFFFF (CC-46); the hires unit at a clamped DDFSTOP
      of $D8 (node0072); the Address Error's stacked PC (CC-47); the trace exception (ADR-0087, CC-48); VPOSW bit
      15 writes LOF, a non-interlaced wrap keeps it (C-IL3, C-IL7). New state: am_cia_t sdr_out_left /
      sdr_out_pending, am_cpu_t cur_opcode / trace_pending. Thirteen files, N hunks; cut against the named
      commit plus R0530, R0531, R0549, R0551, R0556, R0557 and R0563 |
      `frozen-reference-r0565`
(7) tests/check_reference_frozen.sh passes, with verify. It checks the manifest, the list against corrections/,
    and that the tree equals the named commit plus every patch.
(8) A release check, tests/host/check_reference_correction_r0565.sh (R0556 and R0563 shape), asserts:
    - the patch applies strictly in sequence;
    - it touches only the thirteen files;
    - each rule's signature line is present in the Reference (the DSKLEN clear, the 16, the 0x1FFFFF row and
      mask, the clamped-stop clause, ae_consumed_bytes, the vector-9 cell and the trace clause, the >= wrap and
      the kept LOF);
    - the twin check (spec J item 7) holds.
(9) Goldens: step 6 is specs/goldens_plan.md.

3. THE TAG AND THE FREEZE (Gate 5)
- The tag frozen-reference-r0565 is placed on the commit that lands on main (R0563's D-A3.8 item 6 precedent:
  the identity is taken on the merge commit).
- The tag frozen-reference stays at 8aa205e5.
- The Frozen Reference's eighth correction is recorded in CLAUDE.md's "corrected N times" sentence, the
  milestone state file and the Reference's residual register (PLATFORM_INPUT_MILESTONE_STATE.md).

4. WHAT THE REFERENCE IS NOT GIVEN
- Nothing of the HAL. R-KS-FIELD-US is a HAL and host-exporter constant, outside reference/ (it is
  tools/refexport's, which links the Reference, and is annotated there).
- The new machine's own instruments: the barrier hash, the size pins, the cores schedule. These are section J.
