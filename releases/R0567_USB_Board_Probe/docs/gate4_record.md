R0567 - GATE 4: THE ACCEPTANCE RECORD, 2026-11-24
=================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), a subagent of the coordinating session (the project's .claude/settings.json carries
no model key). The Gate Model Policy names Opus for Gate 4 of this release (his Q10 a; rule 13); Sonnet was the model in force for
this record: a rule-14 deviation (deviation 1 of docs/gate5_freeze.md). The Gate 4 work that needed judgement (the first Gate 4,
S1's reading, the hang investigation, the corrective's blind Gate 2) ran on Opus, and the host evidence below was produced at
Gate 3 on Opus; this record only collates it and the sitting's reading. Nothing was run on the board by this record.

What this record is: each acceptance test of the Release Document (AT-1 .. AT-9, revision 5's AT-9 being S1b) with its evidence and
its verdict. Every host row was produced at the corrective's Gate 3 on the code commit 1b35b5ad (docs/gate3_a1_record.txt, section 4,
and docs/gate3_a1/*); the branch's later commits (df35be49, 8da50ab0, cbc4d73b) add documents only (git diff 1b35b5ad HEAD over
src, include, firmware, tools, tests, third_party, reference and CMakeLists.txt lists no file: checked at the freeze, section 2 of
docs/gate5_freeze.md).

-----------------------------------------------------------------------------------------------------------------------------
1. The acceptance tests
-----------------------------------------------------------------------------------------------------------------------------
AT-1   ADR-0089 RATIFIED after a blind Gate 2, before any code. MET 2026-11-23: three blind attempts and the mechanical check
       (docs/gate2/), ratified by his "a: ratifico (D1 a) (Recommended)" (docs/gate0/risposte.md); the code commit 0e509714 follows
       it. PASS.

AT-1b  ADR-0089 Amendment A1 RATIFIED after a blind Gate 2, before any code of the corrective. MET 2026-11-23: blind attempts 1-3
       (docs/gate4/a1_blind_review_1..3.md, a1_response_1..3.txt; attempt 3 PASS WITH CONDITIONS, applied); his answers, as
       received (docs/gate4/risposte.txt): D-B1 "a: spegni sempre (Recommended)", D1 "a: ratifico (Recommended)", D2 "a: no
       (Recommended)", D3 "a: R0567 torna al Gate 1 (Recommended)". Texts placed at 6cf7a836, which precedes the code commit
       1b35b5ad. PASS.

AT-2   The default images (F, H, bootstrap) cmp-identical to the base; F's kernel8.img equals kernel8-r0569-shipped.img; SAME
       STRUCTURE in check_cck_structure; no probe symbol in a default ELF. Evidence: docs/gate3_a1/identity_record.txt (B = 53266ccb,
       R = 1b35b5ad): F kernel8.img sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a (955,620 B) and its ELF
       a84c6bf7..., H (6e94b78f...) and the bootstrap image (046301c1...), kernel8.img and ELF, cmp-identical at B and R; I1 F equals
       the shipped image and is cmp-identical to the delivered file (read only); I2 no match for usbp_|usb_probe|pcie_rpi4|
       am_fb_rpi4_probe_property in the F, H or bootstrap ELF; "R0567 IDENTITY: PASS". check_cck_structure --verify
       (docs/gate3_a1/cck_structure.txt), read by Gate 3 itself: "check_cck_structure: PASS" (base 836a7801 rebuilt to its pinned
       8d83b210; SC1 and every SC2 function SAME STRUCTURE); no Spooky Town row owed. PASS.

AT-3   The probe image builds; R0567-1..5 fire with their messages; the boot-image check and the two worker scans pass on the probe
       ELF. Evidence: the identity record's I3 (kernel8.img 986,816 B, sha256 fb4d227e69185d7d41ea38828fac17257ac253f43131eb2819ecfec031e99520;
       banner "... disk-menu=on usb-probe=on disk=Wb13_1.adf"; usbp_dma 0xb50000, 64 KiB-aligned, 544,768 B, below 0xC0000000;
       tools/check_rpi4_boot_image.sh 41 PASS; check_flip_worker.sh 11 PASS; check_den_worker.sh: the probe ELF's rows equal the
       shipped F ELF's, 8 PASS and 1 FAIL (W9-4) on both, the carried finding F-1: the probe adds no rejection); T-REF
       check_usbp_refusals 6 of 6. PASS (with F-1 carried, not R0567's: it fails on the shipped image itself).

AT-4   T-ENC and T-MBOX pass. T-ENC 73 checks, 0 failures; T-MBOX (run_usbp_mbox) PASS (gate3_a1_record.txt section 4). PASS.

AT-5   T-SEQ passes. 51 scenarios, 0 failed; the 51 goldens match their pin (run_usbp_seq.sh); tests first: the new T-SEQ failed on the
       pre-change units, 50 of 51 (dma_window a guard by construction: docs/gate3_a1/tests_on_base.txt). PASS.

AT-6   T-MMU passes: the tables differ from the option-off build in exactly the two descriptors; R-SMP-MAPCOUPLE's entries unchanged.
       T-MMU PASS (gate3_a1_record.txt section 4). PASS.

AT-7   T-STRUCT; the amended frozen checks and the still-holding ones; every mutant killed; T-READ. check_usbp_structure PASS (a)-(g);
       check_flip_mbox.sh every row as declared (M9 PASS), check_smp_release.sh R8, check_smp_barrier.sh B12, check_cores_default.sh,
       tools/check_rpi4_driver_syntax.sh PASS; mutants 43 of 43 killed (K1-K38 with K5b and K9a-K9e; docs/gate3_a1/mutants_record.txt);
       T-READ read_s1 selftest 83 cases as expected; the directory sweeps, 64 commands, all exit 0, no [FAIL]
       (docs/gate3_a1/directory_sweeps.txt). PASS.

AT-8   The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit. docs/gate3_a1/verify_record.txt: a clean clone of
       1b35b5ad, alone, under flock -x /home/francesco/aminds-build/.timing.lock, 2026-11-23 20:37:09 to 22:13:20: VERIFY_EXIT=0; 0 lines
       beginning [FAIL]; 34,772 [PASS] (34,529 at main 53266ccb + 222 + 4 + 17, predicted before the run); 2 [SKIP] by design
       (R0536 B14, R0534 S1); the host-timing tests passed at the first run (R0541 T-WAKE-LAT real p90 125 ns; R0536 T10, T11). One
       attempt. PASS.

AT-9   (revision 5) S1b, his: read_s1.py on r0567_s1b_usbprobe.log, given his report, prints "S1 VERDICT PASS", L2 and L3r printed;
       and his words: Workbench 1.3 at the desktop, the pointer moving; every hypothesis row recorded CONFIRMED, REFUTED or NOT-REACHED.
       Evidence: docs/gate4/s1b_record.txt and docs/gate4/s1b_reader_output.txt (cbc4d73b). One boot (one banner in the log), the image
       fb4d227e69185d7d41ea38828fac17257ac253f43131eb2819ecfec031e99520 (built from 1b35b5ad). His words, as received: "desktop sì;
       puntatore sì". The reader (tests/target/read_s1.py <log> --desktop yes --pointer yes) exit 0, "S1 VERDICT PASS", with L2 and
       L3r printed. The log: logs/r0567_s1b_usbprobe.log (root-owned, NUL bytes, 59,748 B, sha256
       8f1f34736ad9593230af1ca46f2eb4826a3fbe6331ee0cd79bda7159fa21a342; never committed; read with grep -a). No INVALID boot, so no
       repetition. Hypothesis rows (reader output): H1-H16 and H18 CONFIRMED; H17 INFO by the spec's own design (the lnksta decode
       masks were not read at the pin; N-9's INFO rule); none REFUTED, none NOT-REACHED. PASS.

All nine rows are met. Revision 4's AT-9 (S1) read FAIL on 2026-11-23 (docs/gate4/s1_record.txt, RESULT FAIL step=S3 reason=serror):
that reading stands as S1's record and was the probe's answer, which the corrective (A1) answered; revision 5's AT-9 supersedes it as
the acceptance row, by the Release Document's own text.

-----------------------------------------------------------------------------------------------------------------------------
2. What S1b says, and what it does not
-----------------------------------------------------------------------------------------------------------------------------
Says [OBS, one boot] (s1b_record.txt, s1b_reader_output.txt):
- L2: SW_INIT_1 as the firmware left it (an SD-card handover), 0x00000003, read in 0 us, isr_a 0 (H18 CONFIRMED).
- L3: the release read back, swinit 0x00000001, ok 1, isr_a 0.
- L3r: the seven root-complex registers after the release read in 1 us (S1 read them with the bridge in reset: all 0, slow), isr_a 0.
- SE: every isr_a after L0 is 0: no asynchronous error pending at any checkpoint (S1 had one by L5).
- CMD0: the pre-sizing Command write read back 0x00100000, bits 1-2 = 00 (D-B1 a). E2 (INFO): the message to the VideoCore set memory
  and bus master again (cmd 0x00100146), as in S1 (D-6).
- L5 link up after 100,000 us; L8 the VL805 (id 0x34831106), w50 0 before the notify, pre=0; L9 form A, w50 0x000138c0 after;
  L11 controller alive, HCIVERSION 0x0100 (H10); L12 ports 5, slots 32; L16 HCRST; L18 Run; L20 No Op and L21 Enable Slot both code 1;
  H15 CONFIRMED with A1's corrected row (port 1 connected, not enabled, PLS 7); LD disable PASS (rs 0, hch 1, cmd 0x00000000);
  B1-B4 PASS (no FATAL line; 42 Kickstart status lines after "[USBP] end"); D1 and D2 PASS from his words.
- ADR-0088's two board rows are read: HCIVERSION 0x0100 (H10) and the header layout (H7, root port Type 1, device Type 0, diff none).

Does not say (A1.10, said before the sitting): this boot does not prove that the root-complex reads with the bridge in reset were the
cause of S1's minute and its asynchronous error; it says that without those reads the minute and the error are absent. Coherent with
the cause; not a proof of it (I-H1 is not confirmed and S1b does not test it: R-USBP-RCRESET).
Not read on the board: no interrupt (INTE and IE stay 0, nothing unmasked); no port power, port reset or BIOS handoff (read only);
no device enumeration (P3's); only the probe image was sat, never the shipped image; no Spooky Town row (none owed: AT-2's
check_cck_structure PASS); the keyboard, the mouse and the joystick were not exercised (no USB device is driven by P2).

-----------------------------------------------------------------------------------------------------------------------------
3. Deviations and findings
-----------------------------------------------------------------------------------------------------------------------------
1. This record on Sonnet 5.5, not Opus (rule 13 for this release; Q10 a): the model in force, recorded, not a stall.
2. F-1 (tests/check_den_worker.sh W9-4 fails on the shipped F ELF itself) is carried unchanged, not R0567's.
3. This record is .txt (the session cannot create .md files); the coordinating session converts it.
