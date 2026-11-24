R0570 - GATE 3 RECORD: DF1-DF3 AS MACHINE PROFILES IN THE MACHINE, BEHIND AM_EXT_DRIVES (External Drives P1; host only, zero sittings)
==================================================================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent (its frontmatter: model opus), by the Gate
Model Policy's rule 13 (new machine state; the coordinating session's decision at Gate 0, EXTERNAL_DRIVES_MILESTONE_STATE.md "The model
policy"). Effort as configured, read from the settings files: ~/.claude/settings.json modelSettings claude-opus-5-5 effortLevel "high";
the repository's .claude/settings.json carries a permissions block and no model pin. No fallback was observed.
Date: 2026-11-24. Branch r0570-gate0 (worktree /home/francesco/aminds-build/r0570-gate0-wt), fast-forwarded to origin/main 74e5a65c first.
Ratified text: ADR-0091 revision 3.1 and the specification revision 3.1 at 2c0a9073, RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico
(Recommended)"); D-PBON (b) confirmed ("b: confermo la convenzione (Recommended)"); recorded at 6d5e8475 (docs/gate2/risposte.md).

COMMITS
  d305de85  Gate 1 placement: ADR-0091 placed (docs/adr/0091-external-drives-profile.md, to be renamed .md, referenced as .md), RATIFIED;
            the dated notes and amendments of its table in ADR-0020 (A1), ADR-0055 (A2), ADR-0061 (A3), ADR-0069 (A1), and annotations in
            ADR-0022, ADR-0063, ADR-0015, ADR-0080, ADR-0068; the Release Document and the state file.
  c856156b  Gate 3, THE CODE COMMIT (R of the first identity proof; the commit the FIRST full verify ran on).
  81650c8d  oracle_r0570.sh made disk-frugal (a test runner only).
  0651f076  the guards found by the first full verify and its pre-scan, amended where they live (R0567's check_usbp_structure.sh (a),
            R0543's and R0536's mutation runners); the (D) criterion corrected; cores_end_r0570.sh. No src/, include/, tools/ or
            CMakeLists.txt change since c856156b (git diff --stat empty): the identity's R and the verified tree build the same images.
  a2fecd8c  verify's three R0570 echo lines without an apostrophe or parentheses (the second full verify stopped at the first one);
            THE COMMIT THE FINAL FULL VERIFY RAN ON; the identity proof rerun with R = a2fecd8c: PASS, 29 of 29 rows.
  (this record's commit)  the records, docs/gate3/*.txt, the Release Document, the state file, the spec's ratification note.

==================================================================================================================================
1. WHAT WAS BUILT (ADR-0091 D1-D9; spec 1-10). Every change in src/machine, include/aminds and tools/refexport is inside
   #ifdef AM_EXT_DRIVES, its #else the base's text (check_xd_hunks.sh H1: with the XD regions resolved OFF and comments stripped, every
   changed file is the base's text; H2: each of the 85 XD branches brace-balanced on its own). Code diff 74e5a65c..c856156b under src,
   include, tools: 13 files, 1,038 lines added, 0 removed.
==================================================================================================================================
  The drive (am_drive.h/.c): the unit's identity sel_pin ($08 DF0, $10/$20/$40 DF1-DF3), external, unit (appended after medium_id,
    inside the cyl-to-end range: [DECIDE-G3 4.1], the comparison test needs no edit); am_drive_init_unit; every SEL0* test reads the
    drive's own bit; stored pins masked with $87 | sel_pin ($8F for DF0, unchanged), the reset level likewise; the external
    identification - RDY* low while the motor latch is off [INF, D4.3]; am_drive_word_boundary_ex(drive, chipset, now, deliver,
    live_sel) - deliver 0 suppresses the read word and the index and nothing else, live_sel 0/1 is DF3's live SEL3* and live_sel 0
    calls end_run first (spec 4.4, 5.5b.2); am_drive_word_boundary = _ex(..., 1, -1); the unit taps (am_drive_set_write_tap_unit,
    am_drive_set_track_tap_unit), the unit-less taps keeping DF0's events; the accessors am_drive_select_bit and am_drive_serving(drive,
    live_sel) [DECIDE-G3 7.1: the accessor takes the boundary's live_sel as its second parameter, within the bound "an accessor in
    am_drive.h, static inline, so am_bus.c reads no new drive field"].
  The bus (am_bus.h/.c): ext[3] (wiring), drv_next (the merged word; UINT64_MAX at am_bus_init), twosel (saturating; zeroed by
    am_bus_reset, spec 7.2), pbon_sel3 (saturating; zeroed only by am_bus_init - see deviation V5); enter_one_cck's one load and one
    compare against drv_next, and at a match, in unit order: a drive below the clock refused (AM_ERROR_NOT_INITIALIZED), every due drive
    entered with deliver = no lower-numbered attached drive serving and DF3's live SEL3* read once, twosel counted when the drive is
    itself serving and deliver is 0, then the recompute; the recompute (the one bus_drv_recompute) refuses a drive below the clock; the
    pins event tells every attached drive (DF0 first, every drive even after a refusal, the first refusal returned), recomputes, and on a
    refusing recompute sets drv_next = cck + 1 (site A's loud path, B2-1); the sense composition ($3C ANDed with every attached drive
    whose own select is low; with no drive attached $38/$3C by SEL0*); am_bus_drive_attach_unit; am_bus_drive_units_reset/_dresb (every
    attached drive, then the recompute - see V8); am_bus_drive_cra_pbon (counts only with DF3 attached); AM_EXT_DRIVES_CHECK (test-only):
    the invariant asserted at every colour clock's entry (see V9).
  The chipset (am_chipset.c): am_chipset_disk_drive_pins returns PB4-PB6 (through am_cia_port_b_pin, PBON included), floating $FF;
    am_chipset_disk_sense takes the bus's value as it comes (the one call with the literal $3C mask unchanged).
  Memory (am_memory.c): hook site A counts every successful CIA-B CRA write with PBON set (through the bus); the site-A comment
    amended where it lives (B2-1).
  The machine (am_machine.h/.c): am_machine_profile_t.ext_drives; the four PAL objects and NTSC with 0; ext_drives > 3 refused before the
    machine is touched; DF1-DF3 always initialised as their units, DF1..DF(ext_drives) wired after DF0; the reset and the RESET clause
    through the units' bus entries; am_machine_shutdown flushes the attached external drives (V7); the four entries with a unit (a unit
    above ext_drives is AM_ERROR_INVALID_ARGUMENT, medium_id 0; insert and eject end with the recompute) and the unit-less insert/eject
    forwarding to unit 0; the unit taps attached by am_line_attach (units 1..3 fold their unit first, one byte); group 5's appendix for
    each attached unit (the group-0 drive word, group 5's list, sel_pin, external, unit), then twosel, drv_next, pbon_sel3; the
    HASH-EXCLUSIONS table gains am_bus_t.ext (V2).
  The exporter (refexport.h/.c, refexport_main.c): --machine-profile (refexport_xd only; unknown names refused, exit 2); the script's
    "disk insert [dfN] PATH" and "disk eject [dfN]"; per unit its own pair of buffers and xinserted, R0525's rule per unit
    (apply_unit_event, beside an unchanged apply_event); a unit the profile lacks is a script error (exit 2) at load; the publication
    fold takes the unit's medium_id; the footer line "xd: twosel=<n> pbon_sel3=<n>" on the log stream (V4).
  The build: CMakeLists.txt gains aminds_machine_xd, aminds_machine_xd_check, aminds_machine_cores_xd (PUBLIC -D sets), refexport_xd,
    test_cores_xd_export (the cores twin of refexport_xd, the replay wraps, named test_cores_* as CS10 requires), the release's tests and
    runners (verify runs test_xd_units, test_xd_layout, test_cores_xd_layout and check_xd_hunks.sh; the ROM runners are DISABLED and run
    by name). src/hal/rpi4/CMakeLists.txt: the option AMINDS_EXT_DRIVES (OFF) and `if(AMINDS_EXT_DRIVES) add_compile_definitions(
    AM_EXT_DRIVES=1) endif()`, after R0567's AM_USB_PROBE block, nothing else (H3).

  CONVENTIONS RECORDED IN THIS PROJECT'S FORM (CPU_MILESTONE_STATE.md's list, read for a machine release):
  - MASK/MATCH: none - no opcode, no dispatch row (am_cpu.c untouched).
  - CCR: none - no flag computation. PC advancement: none. A7 aliasing: none.
  - Fallible operations, per new or changed entry (XD): am_bus_drive_pins_event: one am_drive_pins_event per attached drive (each
    INVALID_ARGUMENT/NOT_INITIALIZED, unreachable on a composed machine) and one recompute (NOT_INITIALIZED on a stale schedule), the
    first refusal returned; the match in enter_one_cck: per due drive one am_drive_word_boundary_ex (its four chipset entries with
    deliver 1, two or one with deliver 0 - no input and no index) plus the stale refusal, then one recompute; am_bus_drive_attach_unit: 2
    (the video standard, the recompute); am_bus_drive_units_reset/_dresb: one per attached drive (NULL only) and the recompute;
    am_machine_disk_insert_unit/_eject_unit: 2 (the drive's entry, the recompute); am_drive_init_unit: 1. The RESET clause keeps FOUR
    operations at its own level (am_chipset_reset, am_bus_drive_units_dresb, am_bus_drive_pins_event, am_memory_set_overlay).
  - The per-colour-clock cost (ADR-0061 A1's "one load and one compare"): XD's compare reads bus->drv_next - one load, one compare, no
    NULL test (the default build's reads bus->drive, then its next_boundary_cck through the NULL-testing accessor).

==================================================================================================================================
2. TESTS FIRST, AND THE ORDER AS IT HAPPENED (docs/gate3/tests_on_base.md)
==================================================================================================================================
  The code was DRAFTED before the test files were written (deviation V1). The tests were then written before any new code was compiled
  or run, from the sources, the ratified text and arithmetic, never from an observed value; each was compiled against the base
  (d305de85) and FAILS there (149, 1, 15 and 1 compile errors); the mutants show they discriminate.

  test_xd_units (aminds_machine_xd): 128 checks, 0 failed (docs/gate3/units_record.md) - groups (a) the profile and the wiring, (b)
  each drive's motor latch at its own select's fall, the deselected memory, the step, (c) the sense composition (none, one, two
  selected; unattached lines; the bench bus's $38/$3C), (d) node01AB's 32-iteration identification decoded with node0111's inversion
  ($FFFF FFFF attached, $0000 0000 absent, DF0 C-DK2), (e) am_machine_reset and the RESET instruction stop every drive; the units'
  DRESB and reset entries recompute alone, (f) the merged word: the minimum after each event, no lost boundary over 3 and 10 words,
  insert/eject refusals, the match's refusal, site A's loud path within one colour clock, (g) deliver 0 at the drive's entry; the
  bus's decision with two serving; a deselected spinning lower drive not counted; writes stored by both; twosel saturates, (h) D-PBON
  (b): the timer-made fall latched late at the next PRB write; lost at a RESET; lost after a timer-made rise; a timer-made rise ending
  DF3's run at its next boundary and a timer-made reselect opening a second run; DF3's work gate on a PBON-held SEL3*; pbon_sel3
  counts, ignores CRB and CIA-A, saturates, stays 0 without DF3, (i) the hash: nothing added on the DF0 profile (27 perturbations of
  the unattached units and the bus words leave it unchanged), the perturbation test on an attached DF1 (all 24 hashed members and the 3
  bus words move it), the unit byte folded first for DF1 and not for DF0.
  test_xd_layout / test_cores_xd_layout (spec 3.1's record): XD sizeof(am_machine_t) 1,524,704, am_drive_t 12,856, am_bus_t 256,
  offsetof drive 1,311,744, ext 1,324,600, denise 1,363,168; XD + AM_CORES 5,099,392 / 12,856 / 584, drive 1,312,072, ext 1,324,928,
  denise 1,363,584 (128-aligned; the assert kept). Default, for comparison: 1,486,096 and 5,060,736 (main.c's figures).

==================================================================================================================================
3. THE MUTANTS (spec 12.6; docs/gate3/mutants_record.md)
==================================================================================================================================
  mutate_r0570.sh on the final code: the unmutated copy PASSES (128 checks); 20 of 20 non-equivalent mutants KILLED - M1, M2, M3 the
  three spec 12.6 names (the recompute dropped after a pins event, an insert, DRESB), M4-M6 (after an eject, after the units' reset, site
  A's loud path), M8-M21 (every drive delivering, twosel uncounted, DF3's live select unread, no run end on a live deselect, the external
  identification unanswered, the sense ANDed without the selects, pbon_sel3 counted without DF3, every drive latched on SEL0*, the pins
  event to DF0 only, the unit not folded, the attached units not hashed, `unit` not hashed, the index delivered with deliver 0,
  ext_drives 4 admitted); M7 (the match's own refusal removed) EQUIVALENT as declared - the post-match recompute refuses the same drive
  with the same status (both refusals are the ratified text's); S1-S6, a planted defect for each amended check (check_drive_event_closure
  twice, check_hash_coverage, check_disk_sense_structure, check_component_observation, check_bus_discipline), each CAUGHT.

==================================================================================================================================
4. THE CHECKS (spec 12.10; docs/gate3/structure_checks.md)
==================================================================================================================================
  Amended where they live, as the spec names: check_bus_discipline.sh (8)(c) (the pattern widened to am_drive_word_boundary(_ex)?\(,
  the XD order recognised by the merged word's compare); check_hash_coverage.sh (4) (the unit track tap's one call inside track_taps,
  the unit setter's two sites; coverage (1) reads 247 hashed and 83 excluded members); check_drive_event_closure.sh (the header for
  E-DT1/CONV-DT1 as amended; clause (6): DF3's live read once, pbon_sel3's one writer and its one caller at site A; clause (7): every
  writer of next_boundary_cck in the drive's entries, every bus entry calling one ends with the recompute, insert/eject with a unit
  too); check_disk_sense_structure.sh clause (5) (the XD value form, its #else, the one call).
  Amended as the ratified edits' MECHANICAL CONSEQUENCE (V13 - guards that exist to force an explicit re-pin after any edit of the files
  they hold): check_component_observation.sh R9 (the unit insert's own spare, once, in the insert block's order); check_cores_default.sh
  CD1 (an eleventh layer: R0570's declared patch of the board CMakeLists off first) and CD7 (AMINDS_EXT_DRIVES exempt, a machine
  option, not a deny term); tests/r0542_frozen_view.py (a thirteenth layer, R0570_DECLARED, read by check_smp_flip.sh F3 and
  check_smp_barrier.sh B11); check_smp_barrier.sh B12 (the pins of am_chipset.c, am_chipset.h, am_memory.c moved, am_drive.c and
  am_drive.h added, check_component_observation.sh's pin moved, each previous value on its line); and, found by the first full verify and
  its pre-scan (V17), releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh (a) (R0570's declared patch reverse-applied
  before R0567's comparison), releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh and
  releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh (R0570's declared directory in their scratch copies). The declared patch:
  releases/R0570_External_Drives_Profile/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch (sha256 4f197d25...), cut by git diff
  --abbrev=7 against 74e5a65c, reverse-applying with zero fuzz to B's text.
  Every check passes on the base clone and on the tree (the sweep of every tests/check_*.sh; check_cores_structure.sh CS1-CS10; CS7 the
  OFF preprocessed identity: every unit and header preprocesses, AM_EXT_DRIVES undefined, to the base's text, no declared hunk needed).
  The release-local check_xd_hunks.sh (H1-H3) PASSES; it is RETIRED at the freeze.

==================================================================================================================================
5. THE IDENTITY (spec 12.1; docs/gate3/identity_record.md, shipped_record.md, cck_structure.md)
==================================================================================================================================
  R0566/R0567's differential method by citation, B = 74e5a65c, R = c856156b, git archives outside every repository into the same paths,
  SOURCE_DATE_EPOCH 1795003200: F, H and boot kernel8.img and ELFs cmp-identical at B and R; F = kernel8-r0569-shipped.img (sha256
  daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a), cmp-identical to the delivery file (read only); the twelve
  machine objects and refexport / refexport_new identical after objcopy --strip-debug -R .note.gnu.build-id (raw, the objects whose
  text or included headers gained comments differ by their DWARF, and the binaries by the DWARF and the build-id: D3.2's [INF]
  settled); I2 no __LINE__, __FILE__ or assert( at R. R0569's recipe from c856156b: the shipped image twice, reproducible, its
  CONTROL equal to the stacked F. The proof rerun with R = a2fecd8c (the final verify's commit): PASS, every row the same.
  check_cck_structure --verify: PASS (its base 836a7801 / 8d83b210 unmoved; SC1 and every SC2 of the
  base's structure).  VERDICT: IDENTICAL.

==================================================================================================================================
6. THE DF0 PROFILE IN THE XD BUILD (spec 12.2-12.4; docs/gate3/oracle_record.md)
==================================================================================================================================
  The XD build's DF0 profile against the default machine and the Reference, the three titles (docs/gate3/oracle_record.md):
  (G) every F line and END equal golden/ - State of the Art 12,800, Capricorn One 12,000, Workbench 1.3 6,000;
  (O) oracle frames and oracle audio against the Frozen Reference: VERDICT PASS, epsilon 0, every field exact;
  (M) refexport_xd --machine-profile a500_pal's manifest equals refexport_new's byte for byte (spec 10.3);
  (H) the barrier streams cmp-identical at every barrier (4,006,295 / 3,755,160 / 1,877,895 barriers; Workbench's sha256 4104ee6b...,
      the same stream refexport_new gives);
  (T) 12.3: the per-cycle bus trace, the rows-and-samples stream and the end state equal (default library against
      aminds_machine_xd_check), power-on to Workbench's quiescence (5,000 fields) and 3,000 fields of each demo; the merged word's
      invariant held at every colour clock's entry (AM_EXT_DRIVES_CHECK aborts otherwise); DF0-alone equal after every step (0 violations).

==================================================================================================================================
7. KICKSTART 1.3 WITH THE FOUR PROFILES, THE COUNTERS, THE HOST COST (spec 12.7; R-XD-NUMBERS; docs/gate3/kickstart_record.md)
==================================================================================================================================
  (docs/gate3/kickstart_record.md) Workbench 1.3 in DF0, 6,000 fields, the four profiles, DF1 empty or with *Eon (The Black Lotus)* disk
  B, read in place: every pass condition of D1.3 (b) HOLDS on all six runs - one identification burst per external line, attached or not,
  at field 104 (34 select falls); an unattached line selected only in that burst; every attached unit polled after it (150 falls, 50 steps
  for an empty unit); with Eon B in DF1, CHNG* cleared at field 486 and one track read (above zero). Free memory: 887,224 (DF0 profile),
  864,112 (DF1 empty, -23,112), 863,560 (DF1 with Eon B), 840,944 (DF1-DF2), 817,808 (DF1-DF3, -69,416), 817,312 (DF1-DF3, Eon B). The
  counters twosel and pbon_sel3: 0 on every run (probe and refexport_xd's footer alike). refexport_xd: a script naming df2 on
  a500_pal_df1 is a script error (exit 2), an unknown --machine-profile refused (exit 2). R-XD-NUMBERS CLOSES (the figures re-measured at
  this commit; against 47e73207: the burst field and DF0's first select unchanged, free memory within 24-56 bytes).
  THE HOST COST, State of the Art 3,000 fields, three runs each interleaved, nice -n 19, under the lock: on a -O2 build (the 2026-11-16
  method's optimisation): base refexport_new 17,337 ms (spread 0.04 %), refexport_xd a500_pal 17,444 ms (+0.61 %), a500_pal_df1_df3
  17,739 ms (+2.31 %); on the Debug evidence build (-O0, first series): 68,791 / 68,973 (+0.26 %) / 69,881 (+1.58 %). Recorded, not
  asserted; the XD DF0 profile's host cost is now MEASURABLE (beyond the base's spread), unlike 2026-11-16's +0.3 % (V16).

==================================================================================================================================
8. DETERMINISM (spec 12.8; docs/gate3/oracle_record.md (D))
==================================================================================================================================
  (docs/gate3/oracle_record.md (D)) Workbench 1.3, 6,000 fields: a500_pal_df1 and a500_pal_df1_df3 with Eon B in DF1 (the script, a
  symbolic link: V11), a500_pal_df1_df2 empty: two refexport_xd runs cmp-identical at every barrier (1,877,895) and in manifest, their
  sha256s equal in two separate invocations; the cores schedule (aminds_machine_cores_xd, test_cores_xd_export) equal to the serial one at
  every barrier the serial run has, the manifests identical but for the footer line - after the criterion's correction (T8): the cores
  exporter's run ends ONE line advance later, a property of the DEFAULT libraries too (cores_end_r0570.sh: refexport_new against
  refexport_cores, 1,877,895 of 1,877,896 barriers equal, the serial stream a byte prefix), not of R0570. PASS.

==================================================================================================================================
9. 12.9, THE HOT LOOP: NOT DISCHARGED - STOPPED AND REPORTED (docs/gate3/hotloop_record.md)
==================================================================================================================================
  The XD board build of spec 1.3 (F's configuration with -DAMINDS_EXT_DRIVES=ON) fails to compile: src/hal/rpi4/main.c:257,
  "static assertion failed: am_machine_t (AM_CORES) changed size" - main.c pins sizeof(am_machine_t) by figure (5,060,736 with AM_CORES,
  1,486,096 without), and the ratified ext[3] makes it 5,099,392 / 1,524,704. Admitting the XD figure is an edit of main.c (and of mmu.h's
  comment and check_cores_default.sh CD4's two literals), which the ratified text excludes (Scope, D3.4, D9: the option block is the
  ONLY src/hal/ change). The ratified text is not implementable as written here, so 12.9 was NOT worked around: no edit of main.c, no
  scratch image with a relaxed assertion, no figure measured. D3.4's last sentence ("A board build with it ON and no P2 composes
  am_machine_profile_a500_pal") is unbuildable for the same reason. FOR FRANCESCO: a dated correction admitting the XD figures under
  #ifdef AM_EXT_DRIVES in main.c's two assertions (mmu.h's comment, CD4 following) would let 12.9 be done on the host at no cost to any
  default image; or 12.9 moves to P3, whose shipped switch must edit main.c anyway. Until then 12.9 is OPEN.

==================================================================================================================================
10. THE FULL VERIFY (docs/gate3/verify_record.md)
==================================================================================================================================
  Attempt 3, on a clean clone of a2fecd8c under the lock, alone: VERIFY_EXIT=0, 34,923 [PASS] lines, 0 [FAIL], 2 [SKIP] by design (R0536
  B14, R0534 S1), 2026-11-24 14:03:01 - 15:42:15; the host-timing tests R0536 T10/T11 and R0541 T-WAKE-LAT passed at the first run (p90
  417 ns below 550 ns). 34,923 = 34,772 (R0567's Gate 3) + 128 (test_xd_units) + 5 (the layouts) + 15 (check_xd_hunks.sh) + 1
  (check_disk_sense_structure (5)) + 2 (check_drive_event_closure (6), (7)), measured section by section; predicted before the run.
  Log /home/francesco/aminds-build/r0570-verify3.log, sha256 b18b7106238e1300a2a195819d0c4b23abe67c7ce0c8516f90309876952452c7.
  Attempts 1 (c856156b, V17: R0567's check_usbp_structure (a)) and 2 (0651f076, T9: this Gate's echo line) stopped for two DIFFERENT
  non-timing causes, each fixed in the tree; none repeated. In the letter of the brief's rule ("anything else fails twice") this is two
  non-timing failures, recorded for the orchestrating session's judgement; attempt 3 on the fixed commit is the verdict, PASS.

==================================================================================================================================
11. DEVIATIONS, DECISIONS WITHIN THE STATED BOUNDS, FINDINGS (each recorded, none worked around silently)
==================================================================================================================================
  V1  THE ORDER: the code was drafted before the test files (spec 12's "tests first"). Mitigated as section 2 states.
  V2  am_bus_t.ext IS EXCLUDED, NOT HASHED. Spec 8.4 and ADR D7.3 list "am_bus_t.ext ... ALL HASHED". It is a host pointer (the wire to
      &machine->ext[u]): hashing its value would make the barrier hash depend on an address, breaking D1.3 (c)/(d) (two runs, the board
      against the host) and ADR-0069 D2's rule for host pointers; D7.2, the operative list ("exactly ..."), hashes the units it wires by
      content and does not name it. Implemented as an exclusion by name, "host pointers (wiring): the units they wire are hashed by
      content at the end of group 5 (D7.2)", in the precedent of am_bus_t.drive and of am_drive_t.medium (excluded, its presence
      hashed). The members that ARE state are hashed and the check counts them so: am_machine_t.ext (reached), drv_next, twosel,
      pbon_sel3, sel_pin, external, unit. A reading of an internal inconsistency of the ratified text in favour of its operative clause:
      FOR FRANCESCO's acknowledgement, or a dated correction of D7.3/8.4's parenthesis.
  V3  12.9 NOT DISCHARGED (section 9): the ratified text excludes the main.c edit its own obligation build needs. STOPPED, REPORTED.
  V4  THE FOOTER LINE "xd: twosel=<n> pbon_sel3=<n>" IS PRINTED ON THE LOG STREAM (stderr) at the run's end, not in the manifest: spec
      10.3 requires refexport_xd --machine-profile a500_pal's manifest to reproduce refexport_new's byte for byte, which a manifest line
      would break; R0541's precedent for the cores counters ("to the log, never to the manifest"). The (M) row of section 6 shows the
      manifests identical.
  V5  pbon_sel3 IS NOT RESET BY am_bus_reset (spec 5.5b.3 is silent; 7.2 resets twosel). An alarm whose purpose is "non-zero on a run"
      keeps its count across a machine reset (a keyboard /KBRST in the exporter would otherwise erase it), as fields_closed is touched by
      no reset. A decision where the text is silent, recorded.
  V6  THE BENCH CASE OF THE SENSE LINES: with the select applied by the bus (D4.4), a memory with a chipset but NO bus (a bench-only
      posture; a composed machine always has its bus, ADR-0015 obligation (f)) reads $38 regardless of SEL0* in the XD build, where the
      default build applied SEL0* in the chipset. The function's documented total answer ($38 for a NULL or uninitialized bus) is kept.
  V7  am_machine_shutdown FLUSHES EVERY ATTACHED EXTERNAL DRIVE (spec silent; D4's "four drives of one code": a shutdown with a dirty
      track on DF1 would otherwise lose the guest's write).
  V8  THE UNITS' RESET AND DRESB LOOPS ARE BUS ENTRIES (am_bus_drive_units_reset/_dresb), each ending with the recompute, called by
      am_machine_reset and the RESET clause: in the composed machine the recompute after DRESB is otherwise masked by site B's (mutant
      M3 would be equivalent); as an entry of its own it is testable alone, and test (e) kills M3.
  V9  AM_EXT_DRIVES_CHECK ASSERTS THE INVARIANT AT EVERY COLOUR CLOCK'S ENTRY (spec 6.3 says "after every recompute", where the equality
      holds by construction - a check there is tautological); the bus-trace instrument also asserts DF0-alone after every step.
  V10 THE REFUSAL RULE IS "BELOW" AS WRITTEN (<): a drive whose boundary EQUALS the clock at an off-match recompute (a pins event, an
      insert) can only be one a defect skipped; it is not refused at that recompute but at the next one (where it is below). An
      observation for Gate 4, not a change.
  V11 THE DF1 DISKETTE REACHES refexport_xd's SCRIPT THROUGH A SYMBOLIC LINK in the run's work directory (the script grammar splits on
      spaces; "Eon (The Black Lotus) B.adf" has them): a name, not a copy; the file is read in place. kickstart_r0570 takes the path
      directly (argv).
  V12 THE UNIT-LESS INSERT AND EJECT FORWARD TO UNIT 0 (spec 9.1), so they too end with the recompute in the XD build (it cannot refuse on
      a sane machine; the DF0 profile's output is unchanged, section 6).
  V13 THE GUARDS AMENDED BEYOND THE SPEC'S LIST (section 4): component observation R9, CD1/CD7, B12's pins, the frozen view's layer and
      the declared patch - the established mechanism for any edit of the files they hold; no rule's meaning changed.
  V14 THE PLACED ADR's line 7 reads "revision 3 (review N3-1)" although response_3.md says N3-1 made it 3.1: the ratified text at
      2c0a9073 is placed unchanged below the status line; the discrepancy is recorded, not corrected.
  V15 PROCEDURE: the structure-check sweep of docs/gate3/structure_checks.md ran without the timing lock while the chain's identity step
      held it (no timing measurement was running); a typo (flock on /home/francesco/aminds-build.timing.lock) created an empty stray file
      in /home/francesco, removed at once; the first evidence chain's Oracle step was stopped by PID when the host's disk (2.4 GB free)
      could not hold its barrier files, and rerun with the disk-frugal runner (81650c8d); the first mutation run was stopped by PID after
      the unbounded loop of T1 below.
  V17 THE FIRST FULL VERIFY (on a clean clone of c856156b, under the lock, alone) STOPPED AT 24 MINUTES: R0567's release-local
      check_usbp_structure.sh (a) compares the board CMakeLists, minus R0567's blocks, with R0567's base, so R0570's adjacent option block
      read as foreign (32,607 [PASS] lines and that one [FAIL] at the stop; log /home/francesco/aminds-build/r0570-verify1.log, sha256
      cc4f5d7f...). The structure sweep of section 4 had covered tests/check_*.sh, not the release-local checks verify runs. Rather than
      rerun 1.5 hours per finding, every script command verify runs AFTER that check (83 of them) was run in the work tree under the lock
      (the pre-scan): one more failed, R0543's mutate_default_flip.sh, whose scratch copy lacked R0570's declared directory (exactly R0567's
      own first-verify finding). Both amended where they live by the declared-layer mechanism (R0567's (a) reverse-applies R0570's pinned
      patch first; R0543's runner copies the directory, then 76 of 76 killed), and R0536's runner, which verify does not run but which
      copies the same list, likewise. Commit 0651f076; the second full verify ran on its clean clone and stopped at T9 below; the
      third, on a2fecd8c, PASSED (section 10).
  V16 THE TIMED RE-MEASURE: the evidence build is CMake's default Debug (-O0); the 2026-11-16 base was -O2. The series is reported on both,
      the -O2 one (RelWithDebInfo) being the method's. At -O2 the XD DF0 profile reads +0.61 % on the host (above the base's 0.04 % spread)
      and DF1-DF3 attached +2.31 %: a host figure, recorded; the board's is unmeasured (12.9 open, rule L read at P3).
  TEST-AUTHORING AND TOOLING BUGS FOUND AND FIXED (recorded rather than silently corrected):
  T1  test_xd_units group (g) waited for DF1's boundary with an UNBOUNDED loop; mutants M15/M16 (which never arm DF1) hung it until the
      runner's 900 s timeout. Bounded, with a precondition check (127 -> 128 checks).
  T2  check_drive_event_closure.sh clause (7), first form, compared the LAST drive call with the last recompute; it FAILED on the unmutated
      tree, because the default (#else) bodies of the same function name follow the XD ones in the text. Now the first call.
  T3  check_bus_discipline.sh (8)(c), first form, recognised the XD order by the presence of the _ex( call itself, so deleting the XD call
      would have passed (found by planting S5 before running it). Now keyed on the merged word's compare.
  T4  mutant M8 did not compile (-Werror: lower_serving unused); M19's description held backquotes run as a command substitution.
  T5  TWO XD HUNKS WERE NOT BRACE-BALANCED PER BRANCH (the drive's index condition and work gate; the exporter's insert case): the code
      compiled and ran, but text parsers lost function boundaries - check_audio_lazy_structure (d) attributed am_drive_init's memset to
      word_boundary, check_component_observation R9 lost apply_event and rx_run. Rebalanced (the gate duplicated inside its branch; an
      early return for deliver 0; the unit events in apply_unit_event, apply_event's text unchanged); H2 now guards it.
  T6  the check build's invariant call sat under AM_EXT_DRIVES_CHECK alone, outside an AM_EXT_DRIVES region; check_xd_hunks.sh H1 found
      it; nested.
  T7  the first rebalancing splice of am_drive.c dropped the default branch's two opening lines (the old XD block's #endif sat after its
      #else); caught reading the result, restored from the base text (H1 would also have caught it).
  T8  oracle_r0570.sh (D), first form, demanded the cores run's barrier file and manifest equal to the serial run's WHOLE; the cores runs
      FAILED it (the first rows are kept in oracle_record.md). They differ only by one trailing barrier and the footer line, and so do the
      DEFAULT libraries' (cores_end_r0570.sh): the cores exporter ends one line advance later. Corrected to the prefix criterion, (D) rerun
      whole, PASS. The new runner releases/R0570_External_Drives_Profile/tests/host/cores_end_r0570.sh is the measurement.
  T9  my three verify echo lines in CMakeLists.txt held an apostrophe ("D-PBON's") and parentheses: the generated shell command broke
      ("/bin/sh: 1: Syntax error: Unterminated quoted string") and the SECOND full verify (0651f076) stopped there, after 34,116 [PASS]
      lines and no [FAIL] - every command before it, R0567's amended check and the whole stretch the first verify never reached among
      them, had passed. The other releases' echo lines carry neither character; mine now carry neither (a2fecd8c).

==================================================================================================================================
12. WHAT REMAINS (Gate 3 is NOT complete while 12.9 is open)
==================================================================================================================================
  - 12.9: Francesco's decision (section 9).
  - V2: his acknowledgement or a dated correction.
  - Bare-Metal Target Validation: none in R0570 (zero sittings); P3's obligations stand (the board counter field, the XD image's banner).
  - At the freeze: check_xd_hunks.sh retired; R0561's register row annotated (the ADR-0022 row of the Amends table).
  Gate 3 does not declare anything frozen; Gate 4 and Gate 5 are separate steps.
