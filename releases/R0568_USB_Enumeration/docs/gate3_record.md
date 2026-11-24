R0568 - GATE 3 RECORD (2026-11-24; Gate 3 DONE at the host layer; the S2 image built, NOT delivered and NOT sat)
==================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent (his Q10 a: Opus at Gates 2-3 of P1-P3).
Branch r0568-gate0, worktree /home/francesco/aminds-build/r0568-gate0-wt.
[2026-11-24, the second Gate 3 session: this record said ".txt (the session cannot write .md); the coordinating session converts it",
 true until 5598ae3d renamed it. Its sections 1-5 are kept below as the first session wrote them (5 was "NOT DONE"), each with what the
 second session did; the second session's own work is sections 6-12. Fixed, not worked around.]

STATUS IN ONE LINE: Gate 3's work of spec 14 is done: G3-F1 a and G3-F3 a applied; the option, the hunks
and the frozen checks; every host test (T-ENUM 75 scenarios) and tool; 82 mutants (80 killed, 2 equivalent argued); the identity PASS
(F = kernel8-r0569-shipped.img byte for byte; 10.8 (b) SAME); the full verify VERIFY_EXIT=0 (attempt 2; attempt 1 failed on R0568's own
echo string); the S2 image built twice, cmp-identical, sha256 a60f5041...6ab8, in /home/francesco/aminds-build/r0568-images/; the run
sheet written. Two worker defects found and fixed (G3-F7, G3-F8). OPEN FOR HIM: G3-F5 (his confirmation of the M9 (e) reading). Next:
Gate 4, then his sitting S2. Nothing touched the board; nothing was written to /home/francesco/aminds-target-images/.


1. COMMITS (all pushed to origin/r0568-gate0)
---------------------------------------------
The first session (to 5598ae3d):
734a6218  Merge origin/main (74e5a65c: documents only) into r0568-gate0; no conflict.
06b4de95  Gate 1 placement, part 2 (texts only): the dated notes of ADR-0090's Amends rows and A1's tables; spec revision 5.
3baa28f7  A11's note moved inside 6.12's line (a mechanical placement fix).
b32cfabc  Step 2 part 1: the worker units, core 0's unit, the fake, T-ENUM (32 scenarios), T-ENC-U, T-INTV.
4fac6e70  check_flip_mbox.sh amended (spec 10.3, part 1) and this record.
4b932648  His answers G3-F1 and G3-F3, verbatim (docs/gate3/risposte_a1_impact.md).
5598ae3d  This record renamed .txt -> .md.
The second session:
fd3b5fe7  G3-F1 a and G3-F3 a applied: the dated corrections (spec 1, 3.3 (d)/(e), 6.12, 7.3, the G3-F5 reading in 10.3; ADR-0090
          D14.3), usb0_after_status after the status line's newline in guest.c, the tests including usb_boot.c.
08df7b9d  Step 2 part 3: AMINDS_USB_HOST (spec 2), the image hunks (spec 3), the frozen checks of section 10.
d83a1835  Step 3 part 1: T-CELLS, T-BOOT, T-MMU-U, T-REF2, T-STRUCT-U, T-WORKER; ctest and verify registration.
386c38fa  Step 3 part 2: T-ENUM's remaining scenarios; worker defects G3-F7 and G3-F8 fixed; three fake defects fixed.
4349ea95  Step 3 part 3: T-READ2 (read_s2.py), mutate_usbh.sh, N19dq and the ClearTTBuffer count.
d963011e  The first mutant run's survivors answered (two fake defects, K46b and K52 re-cut, K4 and K10 equivalent); the fixture re-cut.
          THE CODE COMMIT: src/ is 386c38fa's; the identity, the mutants, the verify and the S2 image are read on d963011e.
aed77d0c  verify's R0568 echo strings without apostrophes (attempt 1 of the verify failed on one); THE VERIFIED COMMIT: attempt 2
          passed on it; src/ unchanged (386c38fa's); the S2 image is built from it.
5a9ff586  The records: this file, docs/gate3/verify_record.txt, identity_record_d963011e.txt, mutants_d963011e.txt, cck_strict_s2.txt,
          s2_image.txt, run_sheet_s2.txt; sitting_plan_a1.txt finalised; tests/target/build_s2_r0568.sh.
c6c05e48  tests/check_usb_worker.sh no longer execs python (its EXIT trap never ran: one scratch directory left per run, 20 so far, in
          /home/francesco/aminds-build/tmp/r0568_uw.*, left for the coordinator); output and exit codes unchanged; not re-verified
          (the script's two ctest entries re-run: PASS, no directory left).
(this)    This list brought up to date.


2. RE-READS AT GATE 3 (spec 15 and A36)
--------------------------------------
xHCI 1.2c text layer (ref-notes-usb/spectxt/868295.txt, ADR-0088 S1's pin). The first session's (kept):
- the extended capability's Next pointer: "a relative offset, in Dwords, from this Dword" (Table 7-1, p.476) - usb_host.h XCAP_NEXT;
- PLT values: 0 symmetric, 1 reserved, 2 asymmetric Rx, 3 asymmetric Tx (Table 7-10, p.482); PSIV 0 reserved; PSIE 0..3 = b/s,
  Kb/s, Mb/s, Gb/s - usb_host.h PSI_*;
- the Slot and Endpoint Context fields (Tables 6-4..6-10, p.408-416) - usb_host.h SC_*, EC_*;
- the completion codes 23 Missed Service, 24 Command Ring Stopped, 25 Command Aborted, 26 Stopped (Table 6-90, p.468);
- Link TRBs inside a TD (p.213-214): the worker builds only single-TRB TDs, so a Link TRB only ever separates TDs.
The four owed, done by the second session (each CONFIRMS the code as written; nothing changed):
- the Slot ID range: Table 5-26 (CONFIG, p.370): "MaxSlotsEn ... Enabled Devices Slots are allocated contiguously. e.g. A value of 16
  specifies that Device Slots 1 to 16 are active." With MaxSlotsEn = 8 the Slot IDs are 1..8; the map's refusal of an ID above 8 is
  the case that cannot arise, kept as a guard.
- CRCR's bits during a run: Table 5-24 (p.367-368): RCS and the Command Ring Pointer "Writes ... are ignored when Command Ring Running
  (CRR) = '1'"; CA "RW1S", "Writes to this flag are ignored by the xHC if Command Ring Running (CRR) = '0'"; CRR "cleared to '0' when
  the Command Ring is 'stopped' after writing a '1' to ... (CA)". The abort's write (CA | RCS, the pointer 0, the high dword 0) is made
  with CRR = 1, so its other bits are ignored, as spec 6.4 requires; CRCR is not rewritten after.
- PORTSC's RWS set: Table 5-27 (p.372-379): PLS 8:5 RWS, PP 9 RWS, PIC 15:14 RWS, WCE/WDE/WOE 25-27 RWS; PED RW1CS, PR RW1S, LWS RW,
  CSC..CEC 17-23 RW1CS, WPR 31 RW1S. usb_host.h PS_PRESERVE = PLS | PP | PIC | WCE/WDE/WOE and PS_CHANGES = bits 17-23: as spec 6.10.
- HCSPARAMS/HCCPARAMS field bits (p.348-356): MaxSlots 7:0, MaxPorts 31:24 (HCSPARAMS1); Max Scratchpad Bufs Hi 25:21 and Lo 31:27
  (HCSPARAMS2); CSZ 2, PPC 3, xECP 31:16 (HCCPARAMS1) - usb_host.h XC_HCSP1, XC_HCSP2_SPB, XC_HCCP1_*.


3. WHAT IS BUILT
----------------
The first session's text (kept in substance): src/hal/rpi4/usb_cells.h, usb_host_hw.h, usb_host.h, usb_worker.c, usb_xhci.c, usb_enum.c,
usb_hub.c, usb_boot.c/.h, smp_usb_ctx.c/.h, smp_usb_worker.S; the design of the worker [CONV]: ONE job at a time from a FIFO; the
mechanical readings it recorded (g_usb_ctx in smp_flip_ctx.h's form; stk= core 0's reading of core 3's painted slice, stat.stk_hw
written 0; the up record's dma= in "up2"; at= "-" when hs = 0; the unpacked payloads; usb_host_hw.h's include of pcie_rpi4.h; a
slot's pages civac'd before they are zeroed) stand. The second session's additions and readings are sections 6-8.


4. FINDINGS
-----------
G3-F1 (the status line split) - ANSWERED by him 2026-11-24, "a: subito dopo la riga di stato (Recommended)" (docs/gate3/
  risposte_a1_impact.md). APPLIED at fd3b5fe7: usb0_status_field (inside the line) prints the " usb:" field and latches 6.12's
  triggers; the new usb0_after_status, called from guest.c just after the line's newline (under #ifdef AM_CORES_USB, before #ifdef
  AM_CORES_C0P), prints the lost line, runs core 0's disable ("> D disable" and the flush after the link reads up, BEFORE the Command
  write: C3-6) and the drain. Dated corrections carrying his words: spec 1, 3.3 (d) and (e), 6.12, 7.3; ADR-0090 D14.3. T-BOOT
  asserts no status line is split and the marker precedes the one write.
G3-F2 (N33 (o)'s vector) - unchanged: the swapped vector is the scenario's; T-ENC-U pins both readings.
G3-F3 (M9 (e) and the tests' formatter) - ANSWERED, "a: i test includono usb_boot.c (Recommended)". APPLIED at fd3b5fe7:
  usb0_format_rec and usb0_drain static; fake_xhc_u.c, T-CELLS and T-BOOT #include usb_boot.c.
G3-F4 (ADR-0090 A1.4 / F-1, check_den_worker.sh W9-4 on the shipped ELF) - carried, not R0568's; the identity reads "no new rejection on
  U" (section 9).
G3-F5 (NEW, FOR HIS CONFIRMATION; the S2 image does not depend on the answer's form unless he chooses (b)): G3-F1 a needs ONE more
  non-static function of usb_boot.c - usb0_after_status, called from guest.c - which M9 (e)'s exception list as ratified (usb_boot_run,
  usb0_prop, usb0_status_field) cannot hold, while G3-F3 a kept (e)'s text unchanged. Applied as the reading written into spec 10.3 (a
  dated "GATE 3 READING ... FOR HIS CONFIRMATION" under M9): the list gains usb0_after_status and clause (f) holds for it too (it reaches
  no mailbox function; check_flip_mbox.sh checks both). Options for him: (a) confirm the reading (nothing changes); (b) keep (e)
  literal: usb0_after_status becomes static and is reached through a function pointer the boot stores (an indirect call the source
  call-graph checks no longer see; the image changes, S2 rebuilt). The session recommends (a).
G3-F6 (mechanical, recorded): spec 3.1 says R0568 widens "the two directive lines" of mmu.c; at the merged text there are THREE (the
  include of pcie_rpi4.h has its own #ifdef AM_USB_PROBE block, which spec 3.1 counted inside the constants' block). All three are
  widened (else a USB-host image does not compile); check_usbh_structure.sh (a) names 3 for mmu.c; the frozen view's thirteenth layer
  says so.
G3-F7 (a WORKER DEFECT, found by T-ENUM N13hubdis; fixed at 386c38fa): a hub abandoned with its subtree left its queued port jobs
  behind; they ran against the freed slot (commands to a disabled Slot ID). usbh_job_purge (usb_worker.c), called from usbh_ws_free,
  drops every queued job naming the slot being freed.
G3-F8 (a WORKER DEFECT, found by T-ENUM N24cmd; fixed at 386c38fa): the aborted command's own completion cleared the abort, so a CRR
  stuck at 1 never reached DEAD [cmd] (spec 6.4: "CRR = 0 bounded 5 s, else DEAD"). The abort now stays until CRR reads 0 (or 5 s:
  DEAD), and no job advances meanwhile (so no next command is written before the ring stopped, p.93).


5. THE FIRST SESSION'S "NOT DONE" LIST, AND WHAT BECAME OF EACH
---------------------------------------------------------------
- T-ENUM's remaining scenarios: DONE (75 scenarios; section 7).
- T-CELLS, T-BOOT, T-MMU-U, T-REF2, T-STRUCT-U, T-WORKER, T-READ2, mutate_usbh.sh, build_identity_r0568.sh: DONE (sections 7-9).
- Registration in the root CMakeLists.txt: DONE (d83a1835; R0568_TESTS, add_test, verify's COMMAND and DEPENDS).
- src/hal/rpi4/CMakeLists.txt, mmu.c, am_fb_rpi4.c/.h, main.c (a)-(d), smp_entry.S: DONE (08df7b9d); guest.c (3.3 (e)): DONE (fd3b5fe7).
- The frozen checks of section 10: DONE (08df7b9d; section 6).
- The identity, check_cck_structure --verify, the full verify, the S2 image and run sheet: sections 9-11.


6. THE SHARED EDITS AND THE FROZEN CHECKS (spec 2, 3, 10)
---------------------------------------------------------
Readings made, each recorded so he or Gate 4 can correct it:
- main.c (b): g_usb_ctx.cells is filled right AFTER the flip descriptor's fill and BEFORE R0542's den fills (so "only the other descriptor
  fills lie between it and the release", smp_flip_ctx.h's form), not after them: placed after them it breaks the anchor of
  check_cores_board_structure.sh's frozen self-test mutant S2a ("g_den_ctx.cores = ...;\n#endif\n#ifdef AMINDS_SMP\n
  smp_rpi4_release_all();").
- usb_xhci.c's four seam functions (usbh_hw_rd32/wr32/clean/civac) are noinline but NOT static (spec 5.1 says "static"): the other three
  units call them, so they cannot be static to usb_xhci.c; U7's "only inside the two helpers" is read on their symbols as written.
- The worker units' 47 static helpers renamed usbh_* (d83a1835; one usbh_in_enum_run beside the public usbh_enum_run): D4 U3 requires
  every branch target leaving a function of the range to begin usbh_. Helpers whose signatures name usbh_ types (tt_quirk, slot) were
  not renamed: inlined today (U3 passes on the ELF); a future outline would fail U3 and they would be renamed then.
- R0567's check_usbp_structure.sh (a) now also takes R0568's own additions out before it compares with R0567's base (an extension of
  spec 10.6's "accept the widened directive", without which (a) cannot pass on any tree carrying R0568).
- check_flip_mbox.sh: AM_USB_PROBE is put in every view's macro set (the widened directive names AM_CORES_USB, which the views resolve;
  without it M1 would lose the probe call in F, M and CAL, against 10.3's "M1 unchanged"); M3 also reads a USB-host view.
The amendments, each a dated annotation where the check lives: tests/r0542_frozen_view.py (the thirteenth layer: mmu.c, main.c, the
board CMakeLists, check_smp_release.sh; patches in tests/host/declared/ cut against fd3b5fe7); check_cores_default.sh (CD1's eleventh
layer, CD7's exemption of AMINDS_USB_HOST; TERMS unchanged); check_flip_mbox.sh (M9 (a), (c)/(d) for usb_boot_run, (e) for usb_boot.c,
(f) new, K9c re-cut, K9f-K9h: 27 self-test cases as declared); check_smp_release.sh R13/R15; check_cores_board_structure.sh (WFE_OK
uw_loop/uw_idle, the stage set, the USB-host wfe mutant); tools/check_rpi4_driver_syntax.sh (the AM_CORES_USB passes); R0567's
check_usbp_structure.sh (a)/(f) and mutate_usbp.sh K9c; R0536's mutate_smp_bar.sh and R0543's mutate_default_flip.sh copy R0568's
declared directory.


7. THE HOST TESTS (spec 11; AT-5, AT-6, AT-7, AT-8)
---------------------------------------------------
Every test below is registered in ctest (r0568_*) and in verify; each fails or does not build on the base 734a6218
(docs/gate3/tests_fail_on_base.txt).
- T-ENC-U, T-INTV: 0 failures.
- T-ENUM: 75 scenarios (N1-N35 with their variants: the first session's 32, the second's 43), every transcript equal to its pinned
  golden (golden/SHA256SUMS, 75 rows, checked by run_usbh_golden.sh before the run), no violation; N1 also asserts the three devices,
  the one hub and their reports; N1/N1wake the pace (<= 15,625 polls a fake second: K23) and no MMIO read in idle polls beyond the
  once-a-second USBSTS (K24); N8 ttq 0; N20 late > 0; N26 lost > 0; N28 the torn read happened; N29/N29stall a ClearTTBuffer sent.
  The 43 new goldens were reviewed scenario by scenario against sections 6-7 (their record counts and the lines each scenario exists
  for), not line by line; readings: N16deep's sixth hub is addressed and then abandoned at H1 with its deep note (no dev record: "not
  enumerated" read as never configured); N18's burst is 140 Port Status Change Events of a USB 3 port, each logging an ss note.
- T-CELLS (test_usbh_cells.c): the layout; the ring with the real producer and consumer (20 orders, full, wrap); the drain's bounds; the
  seqlock's real reader and writer, and a model of the six stores' 924 interleavings (the model states the code's order; it is not the
  code). PASS.
- T-BOOT (test_usb0_boot.c, usb_boot.c and R0567's fake_xhc.c by inclusion): 13 scenarios (7 of B5, 6 of C-10), goldens pinned
  (golden_boot/), every assertion of B5 and C-10. PASS.
- T-MMU-U: PASS. T-REF2: 7 of 7. T-STRUCT-U: (a)-(f) PASS; (g) on U's ELF PASS.
- T-WORKER: tests/usb_worker_scan.py + tests/check_usb_worker.sh: U1-U12 PASS on U's ELF (81 functions reachable, the deepest frame
  chain 608 bytes); the self-test's 19 mutants each fail their rule alone (MU11: {U3, U11}); verify runs the self-test on the committed
  fixture (fixture_usb_worker/, cut from U at the code commit), the ELF rules SKIP without USBH_ELF (stated).
- T-READ2 (tests/target/read_s2.py --selftest): every case (a)-(l) as expected (29 cases).
TEST-AUTHORING BUGS FOUND AND FIXED (recorded, not silently corrected): in the fake - the runtime registers read as capability space
(MFINDEX always 0: the TT quirk's wait always ran to its bound; found by N8), the xECP-33 chain re-cut, a re-plugged device keeping its
toggles (N19), a powered root port not connecting its device (N7), the torn event's other dwords never landing (N28's golden had pinned
a stale event's acceptance; found by K38 surviving), the toggle flipping on a transaction error (found by K44 surviving); in T-BOOT the
torn hook leaving seq odd; in T-CELLS a missing include; in read_s2.py two line references (H22, T5).


8. THE MUTANTS (spec 12; AT-8)
------------------------------
releases/R0568_USB_Enumeration/tests/host/mutate_usbh.sh (R0567's form; registered DISABLED, run by name). On the code commit d963011e
(docs/gate3/mutants_d963011e.txt): every killer passed on the unmutated clone first; then 82 mutants (K1-K76, the twins K42b and K54b,
and K45b, K46b, K46c, K46d): 80 KILLED, 2 EQUIVALENT (argued below), 0 survived. Each kill names the killer and its failing line in the
log.
EQUIVALENT MUTANTS, argued (printed [EQUIV] by the harness, not counted as kills):
- K4 (the IN buffer's civac before the doorbell removed): no CPU store ever reaches an IN buffer between its zeroing (whose lines are
  civac'd, usbh_zero_pages) and its transfer, and every read of it after a completion is preceded by its own civac (usb_enum.c, the
  data stage and E15/E16): with or without the pre-doorbell civac no dirty line can be written back over the controller's data and no
  stale line can be read. The civac stays (ADR-0090 D6.2) as defence in depth for a future write to that page.
- K10 (the token taken after the port reset): the worker runs ONE job at a time (the record's [CONV] in section 3, inside spec 6.6's
  "one device past E3 at a time"): no second port is reset until the job holding the device at address 0 has passed E8 or ended, so the
  token's place changes nothing observable. The token stays as written (C-2), which also covers a future concurrent design.
The first run's survivors and what answered them: d963011e's message (K38, K44: fake defects; K46b: the mutant now plants the
value-returning switch its row presupposes; K52: re-cut after G3-F8).


9. THE IDENTITY (spec 9, T-ID2; AT-2, AT-4) AND RULE L ON CORE 0 (10.8; AT-3)
-----------------------------------------------------------------------------
build_identity_r0568.sh 74e5a65c d963011e (B = main at Gate 3's base, R0567 and R0569 merged; R = the code commit;
docs/gate3/identity_record_d963011e.txt): R0568 IDENTITY: PASS, every row:
- P-1 (a): F, H, the bootstrap default and P (R0567's probe image) each cmp-identical at B and R, kernel8.img and ELF: F 955,620 B
  daf1645b...8c0a (ELF a84c6bf7...), H 964,264 B 56d81b5d..., boot 641,620 B 046301c1..., P 986,816 B fb4d227e... (AT-2);
- I1: F's kernel8.img has the shipped sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a and is cmp-identical to
  /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (read only);
- I2: no symbol matching usbh_|usb0_|smp_usb|g_usb_|uw_ in F, H, boot or P;
- I3: U (F's recipe plus -DAMINDS_USB_HOST=ON, name r0568-u) builds, 1,038,084 B, sha256 246bad17...2a53 (ELF 42348f07...); banner
  "... flip-core=on flip-cut=on disk-menu=on usb-host=on disk=Wb13_1.adf"; the witness "R0568 usb host: ON"; usbh_dma 0xb50000
  (64 KiB-aligned) 741,376 B; g_usb_cells 0xb43180 (128-aligned) 8,960 B; usbh_state 0xb45500 (128-aligned) 7,680 B (a multiple of
  128); every .rodata* section of the four worker objects of size 0 (U4 on the real objects, AT-4); check_rpi4_boot_image.sh 41 PASS
  (.bss 11,099,640 B); check_usb_worker.sh U1-U12 12 PASS; check_den_worker.sh on U: 8 PASS, 1 FAIL (W9-4), the same rows as the
  shipped F ELF's (F-1, G3-F4: R0568 adds no rejection); check_flip_worker.sh 11 PASS on U; check_cores_board_structure.sh PASS on U;
  T-STRUCT-U (g) PASS (45 functions reachable from the 11 per-line roots, none usbh_/usb0_/smp_usb; usb0_status_field only from
  ks_on_status, usb0_after_status only from guest_run_kickstart);
- 10.8 (b): check_cck_structure.sh strict, B's F ELF against U's ELF: SAME STRUCTURE at SC1 and SC2 (11 functions). So S2's rule-L
  row stays INFORMATION (read_s2.py without --cck DIFFERS); the S2 image's own ELF differs from U only in the disk name.
- 10.8 (a): check_cck_structure.sh --verify runs inside the full verify (ctest r0563_cck_structure) against the pinned base
  BASE_COMMIT 836a7801 / BASE_IMG 8d83b210 (the script's :88-90 at the code commit, unmoved): section 10.


10. THE FULL VERIFY (AT-9)
--------------------------
docs/gate3/verify_record.txt. Attempt 1 (d963011e) ended VERIFY_EXIT=2 at R0568's first verify line: an apostrophe in an
echo string broke the generated /bin/sh command (R0565's recorded lesson, not heeded) - fixed at aed77d0c. Attempt 2 (aed77d0c, a clean
clone, alone under the timing lock, 22:50:12 to 00:29:08): VERIFY_EXIT=0; 0 lines beginning [FAIL]; 35,055 [PASS] = 34,772 (R0567's
count) + 280 (R0568's verify commands) + 3 (check_flip_mbox.sh K9f-K9h); 4 [SKIP] by design; R0536 T10/T11 and R0541 T-WAKE-LAT passed
at the first run (p90 500 ns); check_cck_structure --verify "check_cck_structure: PASS" against BASE_COMMIT 836a7801 / BASE_IMG 8d83b210,
unmoved (AT-3). Both clones removed by their literal paths.


11. THE S2 IMAGE AND ITS RUN SHEET (spec 14.7)
----------------------------------------------
releases/R0568_USB_Enumeration/tests/target/build_s2_r0568.sh aed77d0c (docs/gate3/s2_image.txt): the F configuration plus
-DAMINDS_USB_HOST=ON, name r0568-s2-usbhost, disk spooky_town_fixed.adf (the Spooky Town F images' disk name), built twice from a git
archive into two build directories: kernel8.img 1,038,124 B, sha256 a60f5041f6b2127b5b48489531fc634f5718dde57cbdc262d3478141af866ab8,
both cmp-identical (ELF 42dfad05766b3de20ae64689e6857b3fc1d7968b6de26d7ef8cec89c51f4ed2d, both cmp-identical; a third build, the
script's first run, gave the same bytes); banner "... flip-core=on flip-cut=on disk-menu=on usb-host=on disk=spooky_town_fixed.adf";
the configure witnesses; check_rpi4_boot_image.sh 41 PASS; check_usb_worker.sh U1-U12 12 PASS on its ELF; check_cck_structure.sh strict
on B's F ELF against the S2 ELF: SAME STRUCTURE at SC1 and SC2 (docs/gate3/cck_strict_s2.txt). (The script's first run failed its banner
row: GNU grep -a under the it_IT.UTF-8 locale found no banner in the image bytes; LC_ALL=C added, as R0567's identity script has it.)
The folder: /home/francesco/aminds-build/r0568-images/kernel8-r0568-s2-usbhost/ - kernel8-r0568-s2-usbhost.img, config.txt (the tree's
src/hal/rpi4/config.txt with only kernel= changed, an Italian first comment line naming the image and the log), SHA256SUMS
(config.txt b244c961...b281). NOT delivered to /home/francesco/aminds-target-images/ (the coordinator's, A1.7 I-15).
The run sheet: docs/gate3/run_sheet_s2.txt (Italian; the table kernel / nome log / esito da verificare; the sockets; the Pico as it is;
the rollback kernel8-r0569-shipped; one boot); docs/gate3/sitting_plan_a1.txt finalised with the sha256 and the SAME reading.


12. DEVIATIONS AND WHAT IS LEFT
-------------------------------
Deviations and readings of this session (each also where it is made), for him or Gate 4 to correct:
 1. G3-F5: M9 (e)'s exception list read as gaining usb0_after_status (section 4) - HIS CONFIRMATION ASKED.
 2. G3-F6: three mmu.c directives widened, not two (section 4).
 3. main.c (b): the descriptor fill placed before R0542's den fills (section 6).
 4. usb_xhci.c's four seam functions noinline but not static (section 6); the 47 helpers renamed usbh_* (section 6).
 5. R0567's check_usbp_structure.sh (a) extended to take R0568's own additions out; check_flip_mbox.sh's views given AM_USB_PROBE and a
    USB-host view (section 6).
 6. T-CELLS's interleaving part is a model of the code's load/store order, not the code (section 7).
 7. read_s2.py: a "device" is a VID:PID; V runs only with --s1 and its self-test (e) feeds it a stub read_s1 OUTPUT (the S1 grammar is
    R0567's reader's; the stacked case did not arise, A1.7 I-6); spec 11.2a (g) is read on N33 (k)'s transcript (both readings DEAD),
    because N33 (c) itself is RUN at 14h under his N-9 b (its (l) case).
 8. The 43 new T-ENUM goldens reviewed scenario by scenario, not line by line (section 7); N16deep's and N18's readings (section 7).
 9. Equivalent mutants K4 and K10 (section 8); K46b also plants the switch its row presupposes; K52 re-cut after G3-F8.
10. Authoring order: the first session wrote the units before the goldens (its record); this session wrote each test with the fixes it
    found (G3-F7, G3-F8 and the fake's defects, sections 4 and 7), every golden pinned only after its scenario's review.
11. Host contention, recorded: this session's full mutant run and the identity proof (heavy builds, 20:46-21:17) ran while R0570's freeze
    verify - another session's, which had taken the timing lock at 20:46:19 - was running; R0536 T10 and T11 had passed in that verify
    before the overlap ended; whether its R0541 T-WAKE-LAT was touched is that session's to read. This session's own verify waited for
    the lock (section 10).
12. Not done here, as the brief left them to others: NATIVE_USB_INPUT_MILESTONE_STATE.md and CLAUDE.md item 1 (spec 1: "at the
    freeze"); Gate 4; the sitting (his).
What is left before S2: his confirmation of G3-F5 (option (a) changes nothing; (b) would rebuild the image), and Gate 4.
