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

GATE 2 ATTEMPT 1 ANSWERED - 2026-12-01 (addendum; the Gate 1 record above is unchanged)
-------------------------------------------------------------------------------------------
The blind review (docs/gate2/blind_review_1.md, Opus 5.5, kept at 50925d2a) read FAIL: one blocker (B-1) and ten conditions (C-1..C-10), with notes N-1..N-12. Every claim was verified before it was applied, and each disposition is in docs/gate2/response_1.md.
Model for this step: Opus 5.5 (claude-opus-5-5), the Gate 2 author under the Gate 0 decision. No subagent ran. No deviation.

Commits:
  14826d4d  the dispositions (docs/gate2/response_1.md) and the probes (docs/gate2/response_1_probes/)
  500f0b4b  specification revision 2 (its change list at the head), ADR-0090 A6 draft 2, ADR-0091 A2 draft 2, ADR-0086 A6 draft 2, the sitting plan revision 2, the Release Document's status

What was run (host only, scratch only, in /home/francesco/aminds-build/r0577-probe/g2resp/; heavy runs under flock and nice):
  - The repository's checks, on a git clone --shared of this worktree at 50925d2a with the Gate 1 probe's two patches:
    - check_smp_barrier (also with the CMake patch alone), check_smp_flip, check_smp_release;
    - check_usbh_structure, check_usbp_structure;
    - check_cores_default, mutate_default_flip;
    - check_usbh_refusals, check_ext_drives_default, check_usbp_refusals;
    - off_preprocessed_identity, check_r0558_structure, mutate_flip_rules;
    - check_cores_options.
  - check_usbh_structure.sh (g), on the Gate 1 probe's H+U and pair ELFs.
  - r0542_frozen_view.off_view() on the base main.c and the probe's main.c.
  - Configure-only rows, on the revision-1 tree and on a revision-2 scratch tree (the eighteenth term and R0568-4's forced-wait term), and S's closed world on both.
  - grep -a (read-only) on board logs: spooky_h.log, r0564_c3_h_wb13.log, r0572_c2b_h_wb13.log and its .cmp.out, r0565_c2_h_wb13.cmp.out.
NOT run: the verify; any image build for delivery; R0577's main.c and CMakeLists layer (Gate 3's); anything on the board.

Dispositions:
  - Accepted: B-1 (and widened by an own finding: the mouse's floor and repeat are in the hash record), C-1, C-2 (a)-(d), C-3, C-5, C-8 (narrower and wider), C-9, C-10 (W+U refused; (g) added), N-1..N-7, N-10.
  - Partly accepted:
    - C-4: R8 of check_smp_release.sh and B12 are not affected;
    - C-6: the text was wrong, the code it derives from was not;
    - C-7: boot 2 is read through the boot-1 path with removals by name, because R0574's boot-2 path is the P image's;
    - N-8: both sizes are right; the eight bytes are the image name;
    - N-9: the residual cannot reach boot 2's verdict.
  - Noted: N-11, N-12.

Decisions of the session in this step (each ratified with the texts; NONE is put to him, so docs/gate2/domande.md is not written):
  - AMINDS_FLIP_CUT is S's eighteenth term.
  - AMINDS_DISK_MENU and AMINDS_EXT_DRIVES stay feature deltas, so their OFF spellings now carry USB; ADR-0091 A1.3 is amended to "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is R0569's image".
  - The RP2040 image is delivered as the existing folder kernel8-r0575-shipped/.
  - W with the host is refused.
  - A divergence in the quiet phase is PERTURBED, with its meaning stated. The input-path defect visible there has its own row (MOUNT-RECORD).

Next: a narrow re-check of the changed clauses (the spec's change list; response_1.md's "What the narrow re-check should read"), then his ratification, then Gate 3 (Opus 5.5).

GATE 2 NARROW RE-REVIEW 2 ANSWERED - 2026-12-01 (addendum)
------------------------------------------------------------
The narrow re-review (docs/gate2/blind_review_2.md, Opus 5.5, kept at bfad90de) read PASS WITH CONDITIONS: C2-1..C2-4 and N2-1..N2-9, with no blocker. All four conditions were accepted after verification; the dispositions are in docs/gate2/response_2.md.
Model: Opus 5.5 (the Gate 2 author). No subagent ran. No deviation.

Commit:
  42d9d383  response_2.md; specification revision 2a (text fixes only, its change list at the head); ADR-0090 A6 and ADR-0091 A2 drafts 2a; the sitting plan revision 2a; the Release Document's status

What was run (read-only; nothing built, no probe re-run):
  - code reads: usb_ptr.c :124-140, :375-393, :563, :712-748; am_input_record.c :170; main.c :1955-1961, :3325-3328;
  - grep -a on logs/r0576_s4_f.log and logs/r0574_s3b_f.log (the Competition Pro's pd rep at about 122 a second, the xHCI's slot-3 counter, kb/pt rep 0);
  - ADR-0086 A5.8 (docs/adr/0086-disk-menu.md:256, :1012) and R0575 gate5_freeze.txt:40-43;
  - sha256sum of the delivery directory's kernel8-r0575-f/ and kernel8-r0575-shipped/ images (the same bytes);
  - a script over the row names of read_s3b.py, read_s4.py and read_sitting_r0572.py against DS-11.5.

response_1.md is not edited. Its C-5 premise (no report DMA while idle) and C-9's "one sha256, one name" are withdrawn in response_2.md.

Next: his ratification (no question for him), then Gate 3 (Opus 5.5).

GATE 2 NARROW RE-REVIEW 3 ANSWERED - 2026-12-01 (addendum)
------------------------------------------------------------
The narrow re-review (docs/gate2/blind_review_3.md, Opus 5.5, kept at caf0ce54) read PASS WITH CONDITIONS: C3-1..C3-6 and N3-1..N3-8, with no blocker and, in the reviewer's words, no further blind round needed. The dispositions are in docs/gate2/response_3.md:
  - Accepted: all six conditions, and N3-3..N3-7.
  - Partly accepted: N3-1. The port's recovery path is not a FAIL today (no reader reads in_refused), so MOUNT-RECORD's FAIL text now prints kbd_seq_gaps and in_refused.
  - Noted: N3-2, N3-8.
Model: Opus 5.5 (the Gate 2 author). No subagent ran. No deviation.

Commit:
  89fba684  response_3.md; specification revision 2b (text fixes only, its change list at the head); ADR-0090 A6 and ADR-0091 A2 drafts 2b; the sitting plan revision 2b (h7 split into h7 and h8, both positive; h2 "almeno un minuto"; the bumped desk); the Release Document's status

What was run (read-only; nothing built, nothing re-run):
  - code reads: am_input_bridge.c:80-100; am_input_port.c:47-51;
  - read_s3b.py :201, :426, :484-497, :676-700, :730, :780-797; read_s4.py:408;
  - greps for "last mount line" in the texts, and for in_refused in the readers and in r0572_c2b_h_wb13.log;
  - git diff of the A2 draft.

Next: his ratification (no question for him), then Gate 3 (Opus 5.5).
