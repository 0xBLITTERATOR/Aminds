R0567, Gate 5: the freeze, 2026-11-24
=====================================

The session ran this freeze on Sonnet 5.5 (claude-sonnet-5-5), a subagent of the coordinating session (the project's .claude/settings.json
carries no model key). The Gate Model Policy names Sonnet for Gate 5 (rule 13): no deviation here. Gates 0 and 1 ran on Opus 5.5 (recorded
rule-14 deviations), the three blind Gate 2 passes of ADR-0089 and the three of its Amendment A1 on Opus (gate-architecture-review), Gate 3
(both) on Opus 5.5 (gate-new-mechanism-implementation, his Q10 a), Gate 4 (docs/gate4_record.md) collated on Sonnet 5.5 (deviation 1).

1. His words, verbatim
----------------------
- Roadmap v2.3 and the milestone, 2026-11-22: "a: approvo (Recommended)"; to N1-N7, "a: tutte raccomandate (Recommended)".
- His standing instruction, 2026-11-22: "ok avvia automaticamente e non chiedermi conferma" (Gate 0's D1 was answered under it).
- The ratification of ADR-0089, 2026-11-23: "a: ratifico (D1 a) (Recommended)" (docs/gate0/risposte.md).
- After sitting S1's FAIL, 2026-11-23 (docs/gate4/risposte.txt): D-B1 "a: spegni sempre (Recommended)"; D1 "a: ratifico (Recommended)"; D2 "a: no
  (Recommended)"; D3 "a: R0567 torna al Gate 1 (Recommended)". ADR-0089 Amendment A1 RATIFIED by them.
- The sitting S1b, 2026-11-24 (docs/gate4/s1b_record.txt): "desktop sì; puntatore sì".
- THE FREEZE, 2026-11-24, to the question "Congelo R0567 e la unisco a main?": "a: congela e unisci (Recommended)". The option he chose said:
  R0567 becomes FROZEN and goes to main; the shipped image stays kernel8-r0569-shipped, with no further boot, because the code he sat is the
  branch's and the shipped image does not change.

2. What the freeze rests on
---------------------------
- The rules. ADR-0089 (the board probe; D1-D9, H1-H17) RATIFIED 2026-11-23 and its Amendment A1 (A1.11 option (a); new D5.5, H18; the
  S0-S1r-L1-L4 order, the release guarded, DISABLE from the first notify, the pre-sizing Command write) RATIFIED 2026-11-23, both after a
  blind Gate 2 on Opus; the spec specs/usb_probe.md at revision 5.
- Gate 3 on the corrective (docs/gate3_a1_record.txt): the code commit 1b35b5ad on main 53266ccb (R0569 FROZEN, merged in at 4356dd04); the
  records df35be49; the delivery note 8da50ab0. The full verify on a clean clone of 1b35b5ad: VERIFY_EXIT=0, 34,772 [PASS], 0 [FAIL], 2 [SKIP]
  by design (docs/gate3_a1/verify_record.txt).
- Gate 4 (docs/gate4_record.md): AT-1 .. AT-9 all met; AT-9 by sitting S1b, S1 VERDICT PASS on logs/r0567_s1b_usbprobe.log with his words.
- The freeze commit's build inputs equal the code commit's: git diff 1b35b5ad <this record's commit> -- src include firmware tools tests
  third_party reference CMakeLists.txt lists no file (the commits after 1b35b5ad add documents only; checked in the record's own commit
  message and re-run on the merge commit, section 5).

3. The sitting S1b, read
------------------------
- Image fb4d227e69185d7d41ea38828fac17257ac253f43131eb2819ecfec031e99520 (kernel8-r0567-s1b-usbprobe.img, built from 1b35b5ad, banner
  r0567-s1b-usbprobe; in /home/francesco/aminds-target-images/kernel8-r0567-s1b-usbprobe/, a sitting folder, not the shipped image). One boot.
  Log logs/r0567_s1b_usbprobe.log, sha256 8f1f34736ad9593230af1ca46f2eb4826a3fbe6331ee0cd79bda7159fa21a342 (root-owned, NUL bytes, never committed).
- The reader: S1 VERDICT PASS; L2 and L3r printed; every isr_a after L0 is 0; H1-H16 and H18 CONFIRMED, H17 INFO by design; no row refuted, none
  not reached. The probe's chain, with the release guarded and the root-complex registers read only after it: the link came up, the VL805
  answered (id 0x34831106), the notify (form A) gave w50 0x000138c0, the controller was alive (HCIVERSION 0x0100), HCRST, Run, a No Op and an
  Enable Slot both code 1, a disable; Workbench 1.3 reached the desktop and the pointer moved with the mouse (his words).
  Full reading: docs/gate4/s1b_record.txt, s1b_reader_output.txt, docs/gate4_record.md section 2.
- The limit A1.10 declared stands: S1b does not prove that the root-complex reads with the bridge in reset caused S1's minute and its
  asynchronous error; it shows that without those reads neither occurs.

4. Not read on the board, and said so
-------------------------------------
- Only the probe image was sat; the shipped image (kernel8-r0569-shipped.img) was not booted for this release. R0567 changes no byte of it
  (AT-2: cmp-identical at B and R; F equals kernel8-r0569-shipped.img), so by his decision no further boot was owed.
- No interrupt (nothing unmasked), no port power or reset, no device enumeration, no HID, no keyboard, mouse or joystick through USB: P3 and later.
- The rule L on Spooky Town: no row owed (check_cck_structure: PASS against the unmoved base 8d83b210, docs/gate3_a1/cck_structure.txt).
  check_cck_structure.sh's base is not moved by this freeze (it stays R0565's sat c3 image).
- I-H1 (that the root-complex offsets other than SW_INIT_1 do not answer, or answer slowly, while the bridge reset is set) is not tested.

5. The register
---------------
Stated only as far as S1b's evidence carries:
- ADR-0089 H1-H16 and H18: recorded CONFIRMED by S1b's reading (H17 INFO: the lnksta decode masks were not read at the pin; unchanged). ADR-0088's
  two board rows (HCIVERSION; the header layout): read, confirmed (H10, H7). Both owed rows are closed by the reading.
- R-USBP-RCRESET (A1): STAYS OPEN, owner P3. A1.2's rule rests on the lineage's order and on S1's association; S1b is consistent with it and does
  not test it (I-H1). P3's driver inherits the rule; its trigger (P3's Gate 0, or a source stating the BCM2711's behaviour in reset) is unchanged.
- R-USBP-FWEVID: its trigger (S1 shows FAIL S7 "no firmware evidence", or pre=1) did not fire at S1b: w50 0 before the notify (pre=0), evidence
  met after it. Not closed by this freeze: the row guards the probe's reads and P3's driver reuses the notify; carried unchanged to P3.
- R-USB-INTXHCI: its trigger (P2's probe fails in a way no corrective release can retire) did not fire: the probe passed on the PCIe path. Unchanged.
- R-MMU-LOWPERI: stays (owner P6 or the first release using another peripheral below 0xFE000000). R-SMP-MAPCOUPLE: fired by P2's mmu.c edit, re-checked
  by T-MMU, nothing it protects moved; stays open for the next mmu.c edit. R-USB-REINIT, R-USB-DATASHEET: unchanged.
- F-1 (tests/check_den_worker.sh W9-4 on the shipped image itself): carried, unchanged, not R0567's.
- Opened here: none.
- Next: P3, R0568 (the enumeration on core 3; ADR-0090 and ADR-0088 A1 RATIFIED 2026-11-23, texts at 48c9159a), at its Gate 3, on a branch
  that does not yet contain main's R0569 and R0567; it merges main first (NATIVE_USB_INPUT_MILESTONE_STATE.md).

6. Tag, merge and delivery
--------------------------
- No Reference correction, no tag: R0567 touches no file under reference/, src/machine/ or include/.
- Branch r0567-gate0, with main (53266ccb) merged in at 4356dd04. Merged into main with --no-ff by the session, under his decision (section 1).
- Delivery: nothing new for the shipped image. The shipped image stays kernel8-r0569-shipped.img (daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a);
  kernel8-r0565-shipped/ stays its rollback. /home/francesco/aminds-target-images/ is not touched by this freeze (the sitting folder
  kernel8-r0567-s1b-usbprobe/ is his, left as it is). The RP2040 firmware is not touched.
- The merge commit's identity, the full verify on it and the shipped-image cmp: sections 7-9, added in the commit after the merge.

7. The merge commit's identity
------------------------------
The merge commit 2b1a3c27c01d813ca8c90e8e39281f4b204f5eff (main 53266ccb, which had not moved, plus r0567-gate0 at 02436b64; pushed with the branch).
git diff 1b35b5ad 2b1a3c27 over src, include, firmware, tools, tests, third_party, reference and CMakeLists.txt lists no file (the build inputs
equal the code commit's); git diff 53266ccb 2b1a3c27 over reference, src/machine and include lists no file.

8. The full verify on the merge commit (alone, under the lock)
--------------------------------------------------------------
A clean clone of 2b1a3c27 (/home/francesco/aminds-build/r0567-freeze-verify, cloned from /home/francesco/projects/Aminds, git status empty),
cmake -B build-verify (as Gate 3's verify), TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 cmake --build build-verify -j3 --target verify under
flock -x /home/francesco/aminds-build/.timing.lock, alone on the host. 2026-11-24 06:38:04-08:15:26: VERIFY_EXIT=0 at the first attempt;
34,772 lines containing [PASS] (the same count as Gate 3's verify on 1b35b5ad: the merge adds documents only); 0 lines beginning [FAIL];
2 [SKIP] by design. The host-timing tests passed at the first run (R0536 T10 and T11 PASS; R0541 T-WAKE-LAT: 0 failure(s)); no rerun.
Log /home/francesco/aminds-build/r0567-freeze-verify.log (50,760 lines, sha256 prefix 8e64affd3dda76ec), outside the repository.

9. The shipped image, rebuilt from the merge commit
---------------------------------------------------
releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh 2b1a3c27 (a git archive extracted outside every work tree; SOURCE_DATE_EPOCH
1795003200; output /home/francesco/aminds-build/r0567-ship-merge.out): "R0569 SHIPPED: ALL CHECKS PASS", rc 0. kernel8.img sha256
daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a (955,620 bytes), built twice cmp-identical; ELF a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3;
CONTROL (name r0565-f) b01d846d... = the stacked tree's F, one byte from the shipped (the name's digit). cmp against
/home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (read only): IDENTICAL. The shipped image is unchanged by R0567.

10. Deviations
--------------
1. Gate 4's record collated on Sonnet 5.5, not Opus (rule 13; Q10 a); the host evidence it cites was produced on Opus at Gate 3.
2. This record is .txt (the session cannot create .md files); the coordinating session converts it. The references to it name the .txt until then.
3. check_cck_structure.sh's base is not moved (nothing owed; no Spooky Town sitting of R0567's bytes).
