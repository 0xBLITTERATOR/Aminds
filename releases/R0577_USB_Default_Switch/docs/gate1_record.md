R0577 - GATE 1 RECORD (specification, ADR amendments, sitting plan, no question for him) - 2026-12-01
==========================================================================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0577_USB_Default_Switch.md "Model"). No deviation. No subagent ran. Worktree /home/francesco/aminds-build/r0577-gate0-wt, branch r0577-gate0, from head 7fe68a71 (Gate 0 with his answers D1-D5).
The session read nothing outside the repository (no outside source: the release has no controller, chipset or HID subject). Nothing on the board; no board result is claimed.

1. WHAT WAS WRITTEN (all under releases/R0577_USB_Default_Switch/)
   specs/usb_default_switch.md      the specification, revision 1: 19 sections, statements DS-n.m, each graded; the default switch (the computed defaults, the chain, the drives, the refusals), the RP2040 image as a named build byte-identical to kernel8-r0575-shipped.img, the board-hash image with the USB host and
                                    no flip core and the argument (HK10) with its residue, naming and delivery, every host check to re-pin (file:line), the host tests and the mutants, rule L, the sitting S3 (two boots), the reader derived from read_s4.py, AT-1..AT-9, HP1-HP8, failure modes and rollback, the register, the Amends table.
   docs/adr_0090_a6_draft.txt       ADR-0090 Amendment A6 (the four defaults computed; D2.2's need of the flip core and its refusal with the hash image; U1's wording; HK10's argument; annotations); named decisions A6-i..A6-v.
   docs/adr_0091_a2_draft.txt       ADR-0091 Amendment A2 (the drives' default loses NOT AMINDS_USB_HOST; R0572-1 deleted).
   docs/adr_0086_a6_draft.txt       ADR-0086 Amendment A6 (A3.11's last clause and A4.5 discharged; R-XD-USBXD).
   docs/gate1/sitting_plan.txt      the Italian run sheet for the owner: two boots in tables, every step mandatory, every question positive, the verdict tables decided beforehand, the Oracle's outcomes.
   docs/gate1/host_probe/           the probe's scripts, patches and outputs (README.txt).
   R0577_USB_Default_Switch.md      status "Gate 1 drafts", the gates table.
   docs/gate1/domande.md is NOT written: nothing at Gate 1 is truly his (section 5).

2. WHAT WAS RUN (honest list; scratch only, TMPDIR=/home/francesco/aminds-build/tmp, heavy builds under flock and nice)
   - docs/gate1/host_probe/p6_probe.sh: git archive of 7fe68a71; a scratch CMakeLists.txt (cmake_scratch.diff) and main.c (main_scratch.diff); 12 configure-only rows; 4 builds: the default (pair) 1,132,396 B; the RP2040 image named r0575-f 993,420 B == kernel8-r0575-shipped.img (cmp);
     the same named r0577-f: ONE byte differs (offset 990,117, 0x37 against 0x35); the hash image with the four USB options (H+U) 1,138,992 B.
   - docs/gate1/host_probe/p6_probe2.sh: check_usb_worker.sh on H+U: 23 [PASS], 0 [FAIL]; check_rpi4_boot_image.sh on H+U: 43 [PASS], 0 [FAIL]; no `flip` symbol in the H+U ELF; H built from the scratch tree == H from the unmodified tree (kernel8.img and ELF cmp-identical);
     R0563's check_cck_structure.sh strict: H against H+U `check_cck_structure: PASS` (SC1, every SC2 function the same; SC3 guest_run_kickstart 3,048 -> 3,052, 4 in changed regions); the pair against the RP2040 image `PASS` (2,164 -> 2,164, 2 in changed regions).
   - Reads and greps over the repository; board_compare.sh and ADR-0070's text read for what the capture parser reads; read_s4.py, read_sitting_r0572.py, build_images_r0575.sh and the run sheets of R0572-R0576 read for the precedent.
   - NOT run: the verify; any release test (none exists); the den scan, the flip scan, check_cores_board_structure.sh on H+U (owed at Gate 3, spec 8.4); anything on the board.

3. THE DESIGN CHOICES AND THEIR REASONS (the one-liners are in the report to the coordinator)
   - Defaults: ONE predicate S (the drives' thirteen terms, FLIP_CORE, and BOARD_HASH, CORE0_PROBE, USB_PROBE) and a CHAIN (KBD follows HOST, PTR follows KBD, PAD follows PTR), so `-DAMINDS_USB_HOST=OFF` is the one switch to the RP2040 image and every old refusal for a dependent without its parent stays. No new option, macro, token or message.
   - The drives: the last deny term goes and R0572-1 is deleted (not amended): no combination is refused for being a pair.
   - The RP2040 image is built NAMED r0575-f, because the image name is compiled into the bytes: any other name differs in one byte and D2 a's own clause would send the question back to him; the identical form is taken and stated as an open point for the coordinator (spec 19.2 (1)).
   - H+U: R0568-2 widened (the cores hash image is the second way out of the flip-core need), R0568-4 lifted for the keyboard only, U1's wording amended, ADR-0084 D15.3 left alone (annotated); ONE call added in main.c so that the hash image prints the usb status field; all four options typed (the worker the shipped image runs).
   - The argument that a live core 3 does not perturb the hash has six parts (A-F); A, B, D, E are decided on the host, C is an argument from the W boots of R0542, F is the residue (the physical controller's DMA, core 3's traffic) that only boot 2 decides; the Oracle row is designed to separate perturbation from input-path (a quiet phase with no input, then typed, mouse, joystick) with its verdict table fixed before the boot.
   - The sitting: boot 1 = the shipped bytes (name r0577-f, DF0 Wb13_1.adf: the card's Wb13_1.adf holds Spooky Town for the boot, the R0572/R0575 practice, at the cost of renaming his Workbench); boot 2 = H+U named for its diskette (no card edit between boots); no reset and no F12 in boot 2 ([BK]); one unplug (the Competition Pro) in boot 1; no mouse unplug (D3 b).
   - The reader derives from read_s4.py (loaded by path, private instance) and carries R0574's and R0576's lessons by name (spec 11.2).

4. FINDINGS OF THIS GATE 1 (new facts, beyond Gate 0)
   F1 THE IMAGE NAME IS PART OF THE BYTES: the RP2040 image is byte-identical to kernel8-r0575-shipped.img only if named r0575-f; named r0577-f it differs in exactly one byte of 993,420 (the digit in the banner name).
   F2 THE HASH+USB IMAGE BUILDS from a scratch copy with the widened refusals and one main.c call: 1,138,992 B; U1-U12, K1-K8, X1-X3 PASS on its ELF; H without USB is unchanged byte for byte; core 0's tick is the same structure (strict PASS). The only code obstruction found is that the status line's usb field is compiled only in the flip branch (main.c:2864-2870).
   F3 THE DEFAULT SWITCH REQUIRES THE CHAIN: `-DAMINDS_USB_HOST=OFF` alone configures only because KBD/PTR/PAD defaults follow the host; without the chain the RP2040 recipe would need four flags or be refused by R0573-1.
   F4 A TYPED -DAMINDS_USB_HOST=ON NOW ALSO TURNS THE DRIVES, THE KEYBOARD, THE MOUSE AND THE PAD ON: the research recipes of R0573-R0576 that meant "no drives, no pad" must type the OFFs (their identity scripts are DISABLED, frozen history); the sweep is Gate 3's (spec 7 item 11).
   F5 THE FAKE xHCI ALREADY ASSERTS DMA CONTAINMENT (fake_xhc_u.c:76, :85-86): DS-5.11 (i)'s host half is a citation plus a mutant.
   F6 THE CAPTURE PARSER READS ONLY THE BANNER, [BM], [BI], [BK], [BH], [BF], [XD]: the USB lines (`[USBH]`) cannot break it; the real risk is transport (bytes lost on the serial line, DAMAGED), seen in R0522/R0542/R0572 captures without USB.
   F7 A RESET IN BOOT 2 WOULD STOP THE COMPARISON ([BK]): the sheet forbids Ctrl-Amiga-Amiga and F12 in the hash boot, and the reader requires the typed events before any [BK].
   F8 THE RULES OF R0576'S READER TIED TO ITS STEPS d, e, f (typing with a held direction; the receiver's re-plug) DO NOT APPLY: removed by name in the reader; the receiver's px_walk is 2, not 4.

5. TO HIM: NOTHING. His answers D1-D5 cover the release's scope; everything else is a design choice (section 3), a named decision for his ratification (A6-i..A6-v) or an open point for the coordinator (spec 19.2). The one that would have returned to him (the RP2040 image's identity, D2 a) is taken in the identical form.
   If the coordinator rejects that form (a differently named RP2040 image), D2 a's clause applies and the question to him is: "the RP2040 image differs from the one you use in ONE byte (the banner's release number) - a: use it without booting (Recommended); b: boot it" with this number.

6. NEXT: the coordinator's review; the blind Gate 2 on Opus 5.5 given spec 5, the A6 draft and docs/gate1/host_probe/ (spec 19.1's questions); his ratification of the texts; Gate 3 only after that (tests then code; cut from main at that time; a re-base note if main moved).
