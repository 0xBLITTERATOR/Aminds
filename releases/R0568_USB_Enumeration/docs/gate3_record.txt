R0568 - GATE 3 RECORD (in progress; stopped at a clean commit boundary, 2026-11-24)
==================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent (his Q10 a: Opus at Gates 2-3 of P1-P3).
Branch r0568-gate0, worktree /home/francesco/aminds-build/r0568-gate0-wt. This record is .txt (the session cannot write .md); the
coordinating session converts it.

STATUS IN ONE LINE: Gate 1 placement DONE; Gate 3 proper PART DONE (the worker, core 0's unit, the fake, 32 T-ENUM scenarios,
T-ENC-U, T-INTV); NOT DONE: the build option and the shared edits, the remaining tests and scenarios, the mutants, the identity, the
verify, the S2 image and its run sheet. The S2 image is BLOCKED by finding G3-F1 (his decision) in any case.


1. COMMITS (all pushed to origin/r0568-gate0)
---------------------------------------------
734a6218  Merge origin/main (74e5a65c: documents only) into r0568-gate0; no conflict (the auto-merge message amended to carry the
          attribution line before the push).
06b4de95  Gate 1 placement, part 2 (texts only): the dated notes of ADR-0090's Amends rows 1-14 (and 9a, 12a) and of A1's tables in
          ADR-0074, 0075, 0079, 0081, 0084, 0088, 0089, 0034, ADR-0090's own lines, SIMD Paths' R-SMP-MAPCOUPLE and R-PRES-CORE3;
          specs/usb_host.md now revision 5 (A0-A37; Part B carried as 11.1a, 11.2a and section 12's K55-K76). Both scripts kept
          as evidence: docs/gate3/place_notes_script.py.txt, docs/gate3/apply_rev5_script.py.txt (every anchor checked against
          revision 4's line and text before writing).
3baa28f7  A mechanical placement fix: A11's note had split 6.12's sentence "caplen passed W1, USBSTS / read now"; moved inside the
          line after the why list.
b32cfabc  Step 2 part 1: the worker units, core 0's unit, the fake, T-ENUM, T-ENC-U, T-INTV (built by nothing yet). Its message
          stated the one check it left failing (r0546_flip_mbox M2/M3/M9: usb0_prop seen), fixed by the next commit.
(next)    check_flip_mbox.sh amended (spec 10.3, part 1) and this record.

Notes on placement checked against the Amends tables: every row of ADR-0090's table (1-14; 15 "not amended") and A1's two
annotations of ADR-0089 (D8.4 as amended by A1.11 (a.1)/(a.2); R-USBP-RCRESET) has its dated note; row 12's "[to be confirmed by
the reviewer]" is read as the Gate 2 attempt 1 reviewer's N-13 ("AT-11 Accepted: the four hashes are equal and the quoted lines
are present", docs/gate2/blind_review_1.md) - a reading recorded here, his to correct.


2. RE-READS AT GATE 3 (spec 15 and A36)
--------------------------------------
xHCI 1.2c text layer (ref-notes-usb/spectxt/868295.txt, ADR-0088 S1's pin):
- the extended capability's Next pointer: "a relative offset, in Dwords, from this Dword" (Table 7-1, p.476) - usb_host.h XCAP_NEXT;
- PLT values: 0 symmetric, 1 reserved, 2 asymmetric Rx, 3 asymmetric Tx (Table 7-10, p.482); PSIV 0 reserved; PSIE 0..3 = b/s,
  Kb/s, Mb/s, Gb/s - usb_host.h PSI_*;
- the Slot and Endpoint Context fields (Tables 6-4..6-10, p.408-416) - usb_host.h SC_*, EC_*;
- the completion codes 23 Missed Service ("unable to service a Isochronous endpoint"), 24 Command Ring Stopped, 25 Command
  Aborted, 26 Stopped (Table 6-90, p.468): Missed Service cannot occur on an interrupt endpoint; it is counted only, as 6.11 says;
- Link TRBs inside a TD (p.213-214): "Software shall not define a Link TRB as the first [or last] TRB of a multi-TRB TD". The
  worker builds only single-TRB TDs (each control stage is its own TD, as spec 6.5 builds them; a Normal TRB per interrupt TD), so
  a Link TRB only ever separates TDs and needs no Chain bit.
Not re-read yet (owed before the code that relies on them is declared final): the Slot ID range (p.96; the map refuses an ID above
8, which also covers the case), CRCR's writable bits during a run (p.367-369; the abort writes CA | RCS), PORTSC's RWS set
(p.374-379; spec 6.10's PRESERVE mask is used as written), HCSPARAMS field pages (p.348-356).


3. WHAT IS BUILT (and how it was checked)
-----------------------------------------
src/hal/rpi4/ (new; no CMake references them yet, so every image is unchanged):
  usb_cells.h, usb_host_hw.h, usb_host.h, usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c, usb_boot.c/.h, smp_usb_ctx.c/.h,
  smp_usb_worker.S.
  Cross-compiled with aarch64-none-elf-gcc 15.2.rel1, -O3 -mcpu=cortex-a72 -mgeneral-regs-only -fno-lto -mno-outline-atomics
  -fno-jump-tables -fno-tree-switch-conversion: the four worker objects have NO .rodata section, every undefined symbol is a usbh_
  symbol (no memset, memcpy or helper), no ldxr/stxr/ldaxr/stlxr/cas/ldadd/swp/br/blr (a first, informal reading of U3, U4, U6, U8;
  check_usb_worker.sh is not yet written).
  The design of the worker [CONV, inside spec 6.6's "one device past E3 at a time"]: ONE job at a time from a FIFO (an
  enumeration, a hub's status change, a removal, an interrupt pipe's reset); a job advances when its one pending operation
  completes. The default-address token is therefore held by at most one job by construction; an abandonment that holds it
  disables the port first (C2-5).
  Mechanical readings made in the code, each to be confirmed or corrected by him or by Gate 4:
  - g_usb_ctx follows smp_flip_ctx.h's form (a one-word struct, .cells), as spec 3.3 (b) tells Gate 3 to copy;
  - stk= is core 0's reading of core 3's painted stack slice (as fc_stack_high_water reads core 2's, main.c:2268); the stat cell's
    stk_hw word stays in the layout, written 0 (core 3 cannot form g_smp_stack's address: U10);
  - the up record's dma= is a second record "up2" (as 7.2's packing note says);
  - the psi record's at=: "-" is printed when hs = 0 (no extra bit beyond 7.2's "f ls | at14 << 4");
  - the record payloads 7.2 leaves unpacked (if, hub, hid, gone, err, note, dead) are packed as usb_host.h / usb_boot.c's formatter
    state; the printed grammar is 7.2's;
  - usb_host_hw.h includes pcie_rpi4.h for PCIE_RPI4_DMA_LIMIT only (T-STRUCT-U (f): no PCIe literal in a new file); the four
    units never name it (U4);
  - zeroing a slot's pages civacs them first (the controller's last writes taken before the stores), found by the fake's
    "dirty-line write-back over controller data" violation in N2.

releases/R0568_USB_Enumeration/tests/host/ (new; run by hand at this commit, not yet in ctest):
  fake_u.h, fake_xhc_u.c, fake_hub_u.c, fake_dev_u.c - the fake of 11.1/11.1a: registers with the CNR/HCRST/HCH rules, the xECP
    chain with the PSI dwords per scenario (A27, N33), root port 1 after Run 0x400202E1 with one PSC event (S1b [OBS]), commands
    and their abort, transfer rings sampled at the doorbell, the event ring, the non-coherent DMA with the dirty-line rule,
    TRB_OVERFETCH, EP_CTX_BROKEN_DCS, AVOID_DQ_ON_LINK, VLI_HUB_TT_QUIRK, B2's convention model (and lsfs_refuse), the hub model
    with its TT busy buffer, the device models with their toggles; every listed protocol rule a recorded violation.
  T-ENUM (test_usbh_enum.c): 32 scenarios - N1, N2, N25, N23 (caplen, cnr, hch, hcrst, pagesize, slots, spb, xecp, usb2, mem,
    run), N33 (a)-(o), N34 (PSIC 1 abandon; PSIC 0 enumerated as FS), N35 - 32 of 32 PASS, no violation; every golden reviewed by
    hand against sections 6-7 and pinned (golden/SHA256SUMS). The full-tree scenarios also assert three devices, one hub and a
    non-zero report count per device (N1's "reports counted for the three").
  T-ENC-U (test_usbh_encode.c): spec 11.2's literals and 11.2a B4's PSI set and selector: 0 failures.
  T-INTV (test_usbh_interval.c): 6.9's table and the 1..255 sweep: 0 failures.
  Each fails on the base by not building (the units do not exist at 3baa28f7).
  Authoring order, recorded honestly: the units were written before these tests' goldens existed; 14.3 orders tests first.


4. FINDINGS
-----------
G3-F1 (BLOCKS THE S2 IMAGE; HIS DECISION). Spec 7.3 and ADR-0090 D14.3 have core 0 drain the log ring "then", inside
  usb0_status_field, which ks_on_status calls after fc_status - in the MIDDLE of the 5 s status line (its newline is printed by
  guest.c after on_status returns; the aw: block and others follow the usb field). Every "[USBH] <type> ..." line drained there,
  and 6.12's "> D disable" marker, "boot disable ..." and "boot disable pending ..." lines and the "lost" line at a status line,
  would split the status line: the line's later fields would land on the last [USBH] line, breaking rule_l_reader.py and every
  key=value reader of the status line (T-READ2 (d)) and G1's grammar. As built: the status-time WRITES (the Command register's 0
  on a disable) stay where 6.12 puts them; their LINES are queued, and usb0_drain() prints them with the log records; usb0_drain's
  call site is OPEN. Consequence today: 6.12's marker is not flushed before the write at a status line (C3-6 deviated while the
  call site is open). Options for him (none chosen): (a) one more hunk, in guest.c after the status line's "\n", calling a HAL
  hook that runs usb0_drain (guest.c is outside R0568's declared files); (b) a second ks_* hook (main.c) that the status path
  calls after the line (the same need); (c) print the drained lines at the next status line's START by printing them BEFORE the
  line is begun (requires a hook before the line, the same need). Each changes spec 1's file list or 3.3's hunks and ADR-0090
  D14.3's text: a change to ratified text, his.
G3-F2 (a test vector, recorded; no rule changed). N33 (o) as written ("PSIC 2, 10h = 0x00000000, 14h = 0x01E00023, 18h =
  0x000C0026 -> DEAD psic (guard (iii) on the 14h reading)", the N-9 change's mechanical check N-9) cannot reach its stated
  purpose: with PSIC 2 the set "from 10h" is {10h, 14h}, so the HS dword at 14h is selected AT 10h by A1.3.2's rule (RUN, at=10),
  and a mutant removing guard (iii) on the 14h reading (K76) would survive it. The two dwords are swapped (14h = 0x000C0026, 18h =
  0x01E00023): the 10h set {0, 0x000C0026} has no HS dword, the 14h reading {0x000C0026, 0x01E00023} has one beside a 12 Mb/s
  dword, and guard (iii) on the 14h reading gives DEAD psic, as the spec expects. T-ENC-U pins both: the swapped vector -> psic,
  the literal one -> selected at 10h.
G3-F3 (to settle with the next step). Spec 10.3 M9 (e) requires every function of usb_boot.c other than usb_boot_run, usb0_prop and
  usb0_status_field to be static. usb0_format_rec (the host tests' formatter, spec 11.2: "generated by the test's formatter of
  section 7") and usb0_drain (G3-F1) are public today. The next step either makes them reachable to the tests without being
  public (the tests include usb_boot.c under USB0_FMT_ONLY) or records (e)'s list as widened - a change of a ratified check text,
  then his.
G3-F4 (carried, not R0568's): ADR-0090 A1.4 / F-1 - check_den_worker.sh W9-4 FAILS on the shipped ELF itself; spec 10.7 reads
  the den scan as "no new rejection on U" (to be read at the identity step).


5. NOT DONE (precisely; the next Gate 3 session's list, in spec 14's order)
---------------------------------------------------------------------------
Tests and tools:
- T-ENUM's remaining scenarios N3-N22, N24, N26-N32 (and N13's C3-5 variants, N24's abort race and guard, N8's TT quirk, N29's
  ClearTTBuffer, N30's toggle) with their goldens; the fake already models most of what they need (the torn event, the abort,
  ped_stuck, hub_disable_stall, hub_cfg_fail, hub_stall_once, the TT busy buffer, the toggles); the scenario builders and the
  per-scenario assertions (K23's pace, K24's MMIO-per-idle-poll count) are not written.
- T-CELLS (test_usbh_cells.c), T-BOOT (test_usb0_boot.c with R0567's fake_xhc.c by inclusion and R0568's own mailbox fake),
  T-MMU-U, T-REF2 (check_usbh_refusals.sh), T-STRUCT-U (check_usbh_structure.sh), T-WORKER (tests/check_usb_worker.sh +
  usb_worker_scan.py with its self-test MU1-MU12, MU4b/c, MU5b/c/d, MU6b, MU10b), T-READ2 (tests/target/read_s2.py with its
  self-test (a)-(l)), mutate_usbh.sh (K1-K76), build_identity_r0568.sh.
- Registration in the root CMakeLists.txt (set(R0568_TESTS ...), add_test, verify's COMMAND and DEPENDS lists).
Code and shared edits (spec 2, 3):
- src/hal/rpi4/CMakeLists.txt: AMINDS_USB_HOST, R0568-1..6, the banner token, the sources and their flags;
- mmu.c's and am_fb_rpi4.c/.h's two directive lines widened; main.c's hunks (a)-(d); smp_entry.S's core-3 branch;
- the frozen checks of section 10: the r0542_frozen_view.py layer and its declared patches, check_cores_default.sh CD1's chain,
  check_flip_mbox.sh's remaining M9 clauses and K9c/K9f-K9h (part 1 done: M2, M3, M9 (b)), check_smp_release.sh R13/R15,
  check_cores_board_structure.sh S1's WFE_OK, tools/check_rpi4_driver_syntax.sh, R0567's check_usbp_structure.sh (a)/(f).
Gate 3's closing steps:
- the identity (F = kernel8-r0569-shipped.img, daf1645b...; base build_shipped_r0569.sh); check_cck_structure --verify (base
  836a7801 / 8d83b210); the full verify on a clean clone; the S2 image (BLOCKED by G3-F1) and docs/gate3/run_sheet_s2.txt.

No image was built; nothing was written to /home/francesco/aminds-target-images/ or /home/francesco/aminds-build/r0568-images/;
nothing touched the board.
