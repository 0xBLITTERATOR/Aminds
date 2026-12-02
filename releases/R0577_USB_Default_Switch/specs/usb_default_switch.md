SPEC - R0577 *the shipped image switches to USB; the RP2040 image delivered beside it; the acceptance* (P6 of Native USB Input): Gate 1's technical specification
==================================================================================================================================================================

Status: revision 2 DRAFT (2026-12-01), the answer to the blind Gate 2 attempt 1 (docs/gate2/blind_review_1.md, Opus 5.5, FAIL: B-1, C-1..C-10, N-1..N-12; every disposition in docs/gate2/response_1.md; the probes re-run for it:
  docs/gate2/response_1_probes/), for a NARROW re-check of the clauses listed in "REVISION 2: CHANGE LIST" below, and then his ratification BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3). Texts only: nothing under src/ was edited;
  the only things run are host probes in scratch directories outside every work tree (docs/gate1/host_probe/ at revision 1; docs/gate2/response_1_probes/ at revision 2: the reviewer's checks re-run on a scratch copy, configure-only rows,
  and check_usbh_structure.sh (g) on the Gate 1 probe's H+U and pair ELFs); nothing was run on the board and none will be by this session.
  Revision 1 (2026-12-01) was the Gate 1 text; it is in the git history (commit b588e276).
  REVISION 2a (2026-12-01, TEXT FIXES ONLY, still revision 2): the answer to the blind narrow re-review 2 (docs/gate2/blind_review_2.md, Opus 5.5, PASS WITH CONDITIONS, C2-1..C2-4, N2-1..N2-9; every disposition in docs/gate2/response_2.md);
  its list is "REVISION 2a: CHANGE LIST" below. No design changes; nothing re-run but reads of the code and grep -a of two board logs.
  REVISION 2b (2026-12-01, TEXT FIXES ONLY, still revision 2): the answer to the blind narrow re-review 3 (docs/gate2/blind_review_3.md, Opus 5.5, PASS WITH CONDITIONS, C3-1..C3-6, N3-1..N3-8, "no further blind round needed"; every
  disposition in docs/gate2/response_3.md); its list is "REVISION 2b: CHANGE LIST" below. Nothing run but reads of the code and the readers.
Base: main 68bfb0a5 (R0576 FROZEN 2026-12-01) plus this branch's Gate 0 records, head 7fe68a71. Every line cited is at that head. No unfrozen text is built on (Gate 0 research section 9).
Model in force: revision 1, Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (Release Document "Model": ESCALATE per rule 13, Gates 2 and 3 on Opus 5.5, Gates 0, 1, 5 on Sonnet 5.5); revision 2, Opus 5.5 (claude-opus-5-5), the Gate 2 author
  under the same decision (Gate 2 runs on Opus 5.5). No subagent ran. No deviation. NEW ARCHITECTURE: section 5 (the board-hash image with the USB host and no flip core); the Gate 2 reviewer is the coordinator's decision (section 19).
Authority (Manifest 11.1): the Manifest, then the Release Document, then this specification. Where a ratified text and this file disagree the ratified text wins. This file proposes amendments (docs/adr_0090_a6_draft.txt, docs/adr_0091_a2_draft.txt,
  docs/adr_0086_a6_draft.txt); they bind only once ratified.
His decisions that bind it (docs/gate0/risposte.md, verbatim there; 2026-12-01):
  D1 "a: solo due avvii (Recommended)" - the sitting S3 has TWO boots; "the core 0 drain cost" of the acceptance stays read on the drive-less images (R0573, R0574), by his choice (section 10.9).
  D2 "a: uso quella, senza avviarla (Recommended)" - the RP2040 image is NOT booted if it is byte-identical to kernel8-r0575-shipped.img (854bb47b...); if it is not, the question returns to him with numbers (section 4).
  D3 "b: lascio la riga aperta" - no mouse-unplug step; R-USB-PTR-UNPLUG-BOARD stays open past the milestone's closure.
  D4 "a: la lascio registrata com'e'" - R-MMU-LOWPERI stays registered; no MMU change beyond what AM_CORES_USB already maps (src/hal/rpi4/mmu.c is not edited).
  D5 "a: decido alla chiusura" - R-USB-PAD-REAL and R-USB-PAD-IDENT are decided at P6's freeze with every result in front of him; no pad is added to the sitting.
  and, from before: his "a" of 2026-11-28 (the shipped image switches to USB; an RP2040-input image is built and delivered beside it at every freeze from P6 on; one input source per image) [REPO NATIVE_USB_INPUT_MILESTONE_STATE.md:79];
  his R0573 D2 a (the pair USB + drives DF1-DF3 is planned and read by P6) and D3 a (the board Oracle with the USB keyboard is P6's); "no lascerei sempre l'input RP2040 sino a quando possibile" (2026-11-28, R-USB-RP2040-OUT HELD);
  "dobbiamo ridurre al minimo e all'essenziale i run sulla board"; his rule of 2026-11-25 (every foreseen failure of a sitting injected on the PC and shown distinguishable before an image is delivered).
Citation forms. "G0 n.m" = docs/gate0_research.md. "DS-n.m" = a statement of this specification. "KB-n.m" = R0573's specs/usb_keyboard.md (ratified), "MJ-n.m" = R0574's, "OP-n.m" = R0576's specs/usb_other_pads.md revision 5. "ADR-0090 Dn/Un/Kn/An.m",
  "ADR-0091 A1.n", "ADR-0086 A3.11/A4.5", "ADR-0070 Dn", "ADR-0081 Dn", "ADR-0084 D15.3" = docs/adr/. "[PROBE]" = docs/gate1/host_probe/ (this release's Gate 1, scratch only). Grades: [REPO] this repository; [OBS] a board
  observation on record; [PROBE]; [INF] an inference of this text; [CONV] a convention with its reason (Manifest 7.2). A statement without a grade restates a ratified text or his answer. No outside source is consulted: the release has no controller,
  chipset or HID subject of its own (G0 preamble).

REVISION 2b: CHANGE LIST (text fixes after the narrow re-review 3; each clause carries "(2b, C3-n)" or "(2b, N3-n)" where it changed)
  C3-1 "the last mount line" replaced by "the latest of the three mount lines' first occurrences (DS-5.12)" in DS-8.9 (MD-R2), DS-11.2 (8), DS-11.4 (a) and 19.2 (5) (and in revision 2's change-list line, marked).
  C3-2 a clean quiet phase rules out only a perturbation that diverges WITHIN Q (about 60-90 s; one sample): DS-5.11, DS-5.12's last paragraph, DS-5.13 (AFTER-INPUT's three-part list of suspects), HP4; A6.6 (F); the plan's row.
  C3-3 ADR-0090 A6.1 item 3's label and the draft-2a header (ADR only).
  C3-4 WRONG-DISKETTE keyed by module and line in DS-11.5 (read_s3b.py:730 REMOVED; read_s3b.py:426 and read_sitting_r0572.py:67, :85, :92, :96 KEPT).
  C3-5 MENU-NO-CHOICE is count-based per drive; a wrong name is INVALID WRONG-DISKETTE: DS-10.9, DS-11.4 (e) (a new injection); the plan's row.
  C3-6 a bumped desk: "non fermarti, continua e dimmelo"; INVALID ORACLE-COVERAGE only if the quiet length falls below 2,500 fields: DS-10.5; the plan's step a.
  N3-1 DS-5.12 (the two FAIL paths that can put a `mouse btn 0` first). N3-3 DS-11.5 (a11 is "no" only on his declared skip of step c; h6 never fed to a11). N3-4 h7 SPLIT into h7 (the joystick) and h8 (the wait), both positive; a12 is
       "no" only on h7 "no" or his declared skip of step d: DS-10.6, DS-10.8, DS-11.5; the plan. N3-5 the source wording of the :353 comment and the :361 description (no "the base", no "B"): section 2 (d), section 18 row 5b.
       N3-6 ADR-0091 A2's header and CONSEQUENCES (ADR only). N3-7 h2 "almeno un minuto": DS-10.6; the plan. N3-2, N3-8: no change.

REVISION 2a: CHANGE LIST (text fixes after the narrow re-review 2; each clause carries "(2a, C2-n)" or "(2a, N2-n)" where it changed)
  C2-1 the mouse's mount line is the FIRST `pad status 1` of the record and must precede the first `mouse btn` line; each mount line is the first occurrence of its text; the quiet length is measured from the latest of the three first
       occurrences; MOUNT-RECORD for the mouse reads "no `pad status 1` before the first `mouse btn`": DS-5.12, DS-5.13 (ii), DS-10.9 (MOUNT-RECORD and coverage rows), DS-11.4 (f) (two injections); the plan's two rows.
  C2-2 phase Q is NOT free of report traffic: the Competition Pro reports about 122 times a second while untouched (S4 and S3b logs), so Q carries the pad's report DMA and transfer events: DS-5.11, DS-5.13 (PERTURBED's suspects; AFTER-INPUT
       leaves unseparated only the keyboard's and the mouse's report traffic and the input's effect), DS-5.12's last paragraph, HP4; A6.6 (F); the plan's Oracle rows. response_1.md's C-5 "verified" is withdrawn in response_2.md.
  C2-3 `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` is relabelled "the base's drive-less UART image" (not R0569's: ADR-0086 A5.8): section 2 (d) (the :353 comment and the option's description at :361), DS-3.5, DS-3.6, DS-8.2, AT-3,
       section 18 row 5b; ADR-0091 A2.3.
  C2-4 DS-11.5's lists completed by name (USB-START, NO-REPORT, NOTE-PTT, NOTE-PTSTAGE, HP2; R0572's SD-ERROR, WRONG-CARD, WRONG-DISKETTE's DF0/DF1 forms, COPY-CARD-ERROR, MENU-REFUSED, COMPARE-FAIL, COMPARE-REFUSED, CAPTURE-DAMAGED and its
       duplicates); MOUSE-NOT-MOVED reads h6 and PAD-NOT-MOVED reads h7.
  N2-3 DS-4.2's reasons and A6.4: "no NEW name for these bytes", the over-stated reasons withdrawn. N2-4, N2-5 the plan's boot 2 step a ("almeno un minuto, guarda l'orologio"; "non toccare il tavolo") and DS-10.5. N2-6 DS-11.4's fixture
       name AFTER-INPUT. N2-7 MENU-NO-CHOICE anchors each step on its own DF0 or DF1 request line, not on the order of the `menu opened` lines: DS-10.9. N2-1, N2-2, N2-8, N2-9: no change (response_2.md).

REVISION 2: CHANGE LIST (the narrow re-check reads these clauses; everything else is revision 1's text, unchanged except for the cross-references the edits forced)
  B-1  THE QUIET PHASE AND THE ORACLE'S COVERAGE: DS-5.12 (the user kinds; phase Q ends at the first user-kind `[BI]` line; the idle lines core 3 publishes itself are EXPECTED inside Q and checked: the three mount status lines and,
       an own finding wider than the review's, the mouse's floor `mouse btn 0` about every 8 ms and its repeat `pad status 1` about once a second), DS-5.13 (the PASS coverage rewritten: every user-kind line compared, phase Q
       measured from the last mount line [2b, C3-1: from the latest of the three mount lines' first occurrences], >= 2,500 fields, user-kind counts; "at most the last two [BI] lines" withdrawn: it cannot hold under the floor), DS-5.14, DS-10.9 (the Oracle rows, the coverage row, MOUNT-RECORD),
       DS-11.2 (8), DS-11.4 (the healthy H+U log carries the mount, floor and repeat lines and reads PASS); A6.6 (F); the plan's boot 2 and its table.
  C-1  section 7 item 15 (check_cores_options.sh's M, F and default rows, by name).
  C-2  DS-3.1 (AMINDS_FLIP_CUT is the EIGHTEENTH term: the M image stays what it was), DS-3.2, DS-3.5 (the spellings that now carry USB, listed), DS-3.6 and ADR-0091 A2.3 (-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is R0569's image [relabelled at 2a, C2-3: the base's drive-less UART image];
       the comment at CMakeLists.txt:353 with it), NEW DS-3.9 (the closed world of S: T-DEFAULT's row S-CW, every input a term or a named exemption with its reason), DS-8.1, DS-8.2, DS-8.9 (MD2e, MD12), AT-1, AT-3; A6.1.
  C-3  section 2 (main.c's row), DS-3.8, section 7 item 2 (R0577_DECLARED carries main.c too), DS-8.9 MD8; A6.7.
  C-4  section 7: items 1, 3, 4 corrected to what the scripts check; NEW items 15-21 (each verified failing on a scratch copy, except 21, which is not run on the host here: check_cores_options.sh (C-1), check_smp_barrier.sh B11,
       check_smp_flip.sh F3, check_usbh_structure.sh (a), check_usbp_structure.sh (a), mutate_default_flip.sh, check_audio_loop_split.sh, which now builds the pair); NEW item 22 (the checks run and found unaffected, R8 of
       check_smp_release.sh included: the review listed it among the failures, it passes).
  C-5  DS-5.7 (R0572's boot 4, H with DF1, and Spooky Town's S2, a cores hash image with the mouse's floor, cited), DS-5.11, DS-5.13 (FAIL INPUT-PATH renamed FAIL AFTER-INPUT; neither FAIL row clears core 3), section 14; A6.6 (F) reworded.
  C-6  DS-11.2 (2) (LOG-NOT-DRAINED counts only `[USBH]` ring records, epst aside, as read_s4.py's code already does), DS-11.4 (the injection; drain-faithful synthetic logs), DS-10.9's row; the plan.
  C-7  DS-11.2 (5) (boot 2's order), NEW DS-11.5 (the rows that read boot 2 and the rows removed there, BY NAME: RULE-L first), DS-11.4 (the healthy boot-2 log built from a real H status line with ` usb:` spliced in).
  C-8  DS-10.4 (two positive questions added: the menu opened at every F12; the machine restarted at every Ctrl-Amiga-Amiga; the questions renumbered q1-q16), DS-10.8, DS-10.9 (FAIL MENU-NOT-OPENED, MENU-NO-CHOICE, RESET-KEYS),
       DS-11.5, HP2, AT-6; the plan.
  C-9  DS-4.2, DS-4.5, DS-6.2 (the RP2040 image IS the existing, unchanged folder kernel8-r0575-shipped/; no new folder, no new file name), section 14, section 15 (R-RP-NAME replaced by R-RP-IMAGE), AT-8, 19.2 (1); A6.4; the plan.
  C-10 DS-5.3 (W with the host is REFUSED: R0568-4's condition gains the forced-wait term), DS-8.3 (the row), DS-8.4 (check_usbh_structure.sh (g) on the H+U ELF; PASSES on the Gate 1 probe's ELF), DS-8.9 (MD10); A6.2.
  N-1..N-12: see docs/gate2/response_1.md (applied in DS-3.1, DS-3.3, DS-4.6, DS-5.4, DS-5.7, DS-5.11, DS-5.14, DS-9.1, DS-9.5, DS-9.6 (new), DS-10.9, section 16.3; the Release Document's sizes and Gates table).
  OWN FINDINGS (new text no reviewer has seen): (a) the mouse's two timed duties (MJ-6.5) put `[BI] mouse btn 0` about every 8 ms and `[BI] pad status 1` about once a second into the hash record from the mouse's mount on, idle or not
       (B-1's wider form); (b) Spooky Town's S2 (2026-11-07) is a cores hash image whose record carried those same floor lines through the UART and read PASS over 17,612 fields (N-3's correction); (c) R0574's reader already FAILs
       MENU-NOT-OPENED from the log (C-8's narrower form); (d) check_cores_default.sh CD7 PASSES on the probe tree but its four USB exemption reasons ("OFF by default; research image until P6") become false text: amended by name
       (section 7 item 1); (e) a missed Ctrl-Amiga-Amiga by the USB keyboard was INVALID too (RESET-KEYS, C-8's class).

Contents
  1  Scope, and what changes on the Amiga side (nothing)
  2  Files and declared regions (rule 3)
  3  The default switch: the computed defaults, the drives, the refusals
  4  The RP2040 image: a named build, byte-identical to kernel8-r0575-shipped.img
  5  The board-hash image with the USB host and no flip core (NEW ARCHITECTURE; HK10)
  6  Naming and delivery of the images
  7  Every host check to re-pin (the list, with file:line)
  8  The host tests of this release, and the mutants
  9  Rule L and core 0
  10 The sitting S3: two boots
  11 The reader: derived from read_s4.py
  12 Acceptance AT-1..AT-9
  13 The hypotheses HP1-HP8
  14 Failure modes and the rollback
  15 The register
  16 Gate 3's order of work and the readings it owes
  17 What the host cannot decide, stated once
  18 The amendments this text asks for (the Amends table)
  19 New architecture, open points, the coordinator's decisions


1. SCOPE, AND WHAT CHANGES ON THE AMIGA SIDE (NOTHING)
------------------------------------------------------

DS-1.1  R0577 changes WHICH CONFIGURATION THE DEFAULT CONFIGURE BUILDS. The shipped image (today F, kernel8-r0575-shipped.img, UART path, DF0 alone by default with DF1-DF3 on the card's say) becomes F + the USB host, keyboard, mouse and pad
        on core 3 and the virtual wire (AMINDS_USB_HOST, _KBD, _PTR, _PAD all ON) + the external drives, in one image: THE PAIR. The Pico's UART0 is no longer read by the guest's input path in that image (one input source per image: ADR-0034 A2/A5;
        KB-3.6). An RP2040-input image (the four options OFF, everything else the same) is built and delivered beside it. [his "a" 2026-11-28; G0 0, 2]
DS-1.2  A THIRD IMAGE is new in kind: the board-hash image H with the USB host (H = AMINDS_BOARD_HASH + AMINDS_SMP_CORES, the cores hash image; plus the four USB options; a flip core it cannot have): section 5. It is a research image and is never
        delivered as a shipped one; it exists to read the acceptance's Oracle row (his R0573 D3 a).
DS-1.3  Nothing is edited in: src/machine/, include/aminds/, reference/, the Oracle (tools/oracle/), the Frozen Reference, src/hal/am_input_bridge.c, src/hal/am_input_record.c, the packet frame and codes, kbd_input.c, usb_*.c, smp_usb_worker.S,
        smp_entry.S, guest.c, mmu.c (his D4 a), am_fb_rpi4.c, the ten units and the new unit of src/hal/usbhid/ and src/hal/rpi4/am_hid_select.*, the firmware. The USB worker's code, the K range and the wire are R0573-R0576's, FROZEN, and are what the shipped
        image runs. [G0 3.1: the pair needs no new code on the machine side; PROBE: the hash image needs one call in main.c, DS-5.9]
DS-1.4  WHAT IS SHOWN, NOT HOPED, ABOUT THE AMIGA SIDE: with the options ON the guest receives from core 3 the same packets the RP2040 would send for the same device (R0573 KB-12.8's T-WIRE, R0574, R0576: one decoder, one bridge); with them OFF the
        image is the one he has run since 2026-11-30 (section 4). The model sees events after the bridge in both. [REPO]
DS-1.5  What the release does NOT do, with the answer that decides each: no change of the RP2040 firmware or its flashing (never reflashed in this milestone, NATIVE_USB_INPUT_MILESTONE_STATE.md:60); no mouse-unplug step (D3 b); no extra pad (D5 a); no
        third boot for the core-0 probe (D1 a); no MMU change (D4 a); no two-player support (R-USB-TWOPLAYER, its own release); no Pang or any other title beyond the one he already used (the acceptance says "a title that reads it").


2. FILES AND DECLARED REGIONS (rule 3)
--------------------------------------

Edited by Gate 3 (every line stated in sections 3 and 5; none under an AM_CORES* macro except the one call of DS-5.9, because the default's lines are not conditional):
  src/hal/rpi4/CMakeLists.txt   (a) the four USB options take a computed default (DS-3.1..3.4, replacing the lines 334, 337, 340, 344 by blocks of the same shape); (b) the drives' default loses its last deny term, NOT AMINDS_USB_HOST (the line 358
                                of the block 354-360), and refusal R0572-1 (lines 893-895) is deleted (DS-3.6); (c) R0568-2 (line 900) and R0568-4 (line 906) become the conditions of DS-5.2 and DS-5.3, their messages reworded; (d) the comments
                                of the four options and of the drives' default are brought to what they now say (the drives' comment at :343-353 included: its last sentence becomes
                                "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the UART image without the drives (ADR-0091 A2.3)" (2b, N3-5: the source names no "base" and no "B", words that mean nothing after the freeze; the identity claim with its base is the ADR's, A2.3; 2a's
                                wording was the ADR's), DS-3.6; the option's description at :361, "OFF = today's image byte for byte", becomes "OFF = the image without the drives (with -DAMINDS_USB_HOST=OFF, the UART one: ADR-0091 A2.3)"; the new block's comment carries N-6's stale-directory sentence, DS-3.1). Nothing else: the banner tokens, the definitions (925-940), the sources and the flags are untouched (PROBE).
  src/hal/rpi4/main.c           ONE added call, usb0_status_field(), in the #else branch of the status line's flip block (the lines 2864-2870 today), under #ifdef AM_CORES_USB (DS-5.9). No other line. It is a DECLARED hunk: R0577_DECLARED
                                carries main.c as well as the CMakeLists (section 7 item 2; revision 1 said main.c needed no layer, which the probe disproves: check_smp_barrier.sh B11 fails on main.c with the call, C-3).
  tests/check_cores_default.sh, tests/r0542_frozen_view.py                 section 7 (a twentieth layer: R0577_DECLARED, for src/hal/rpi4/CMakeLists.txt AND src/hal/rpi4/main.c; the terms; the matrix; the exemptions).
  the frozen checks of section 7 items 15-21 (each amended by name, in a dated note on the script; no frozen record edited).
  releases/R0572_External_Drives_Menu/tests/host/check_ext_drives_default.sh   the amended-by-name rows of section 7 (its deny term and its refusal row).
  releases/R0568_USB_Enumeration/tests/host/check_usbh_refusals.sh         the rows of R0568-2, R0568-4 (I4K, line 65, 102-106) and R0572-1 (I72, line 110), amended by name.
  tests/check_usb_worker.sh     no edit expected: the K rows are selected by the image's banner; PROBE: 23 [PASS] on the hash+USB image's ELF and on the pair's. Fixtures are re-cut only if the K lists move (they do not).
  CMakeLists.txt (root)         R0577's test block appended after R0575's/R0576's; the verify's DEPENDS line.
  tools/check_rpi4_boot_image.sh, main.c's _Static_asserts (CD4)           not edited; PROBE: 43 [PASS] on the pair and on the hash+USB image.
  docs/adr/0090 (A6), 0091 (A2), 0086 (A6), and the annotations of section 18; NATIVE_USB_INPUT_MILESTONE_STATE.md; CLAUDE.md item 1's table (the shipped image's name and sha; the rollback).
New: releases/R0577_USB_Default_Switch/tests/host/ and tests/target/ (section 8, 10, 11, 16).
Not edited (T-ID proves it for the images that must not change): everything listed in DS-1.3.
Shared with nothing concurrent: no other release is open in this milestone; SIMD Paths' R0561 (held) has a disjoint region (the lazy CIA) [G0 9].


3. THE DEFAULT SWITCH
---------------------

THE EXISTING SHAPE [REPO]. Each of the four USB options is `option(... OFF)` and is never set ON by a computed default (src/hal/rpi4/CMakeLists.txt:334, 337, 340, 344). The chain of needs is PAD -> PTR -> KBD -> HOST (R0576-1, R0574-1, R0573-1 at :919, :916, :912);
HOST needs the flip core, the Kickstart ROM and is refused with the USB probe, the board hash, the K instrument (:897-910). AMINDS_EXT_DRIVES has a computed default ON for the shipped configuration with `NOT AMINDS_USB_HOST` as its last deny term
(:354-360, the term on :358) and R0572-1 refuses the pair (:893-895).

DS-3.1  THE PREDICATE S. A new variable `_aminds_usb_default` is ON iff all of: AMINDS_KICKSTART_ROM; AMINDS_LAYOUT STREQUAL "default"; AMINDS_FLIP_CORE (the effective value: the host needs it, R0568-2); AMINDS_FLIP_CUT (the effective value;
        revision 2, C-2); NOT AMINDS_FLIP_CAL; NOT AMINDS_SMP_BARRIER; NOT AMINDS_SMP_FAULT_TEST; NOT AMINDS_SUBSTRATE_PROBE; NOT AMINDS_ENGINE_PROFILE; NOT AMINDS_VSYNC_ALIGN; NOT AMINDS_CORES_K; NOT AMINDS_CORES_FORCE_WAIT; NOT AMINDS_NO_MUSIC;
        NOT AMINDS_BRINGUP_STAGES; NOT AMINDS_VSYNC_PROBE; and three terms the drives' list does not have: NOT AMINDS_BOARD_HASH, NOT AMINDS_CORE0_PROBE, NOT AMINDS_USB_PROBE. EIGHTEEN terms, in this order: the drives' thirteen (ADR-0091 A1.2,
        without its fourteenth, AMINDS_USB_HOST) with AMINDS_FLIP_CORE and then AMINDS_FLIP_CUT inserted after the layout, then the three. The text is the one in docs/gate1/host_probe/cmake_scratch.diff plus the term AMINDS_FLIP_CUT (both
        options are declared above the four USB options, :309 and :314, so S can read their effective values). Computed ONCE, at the option's first configure, as every default before it (a build directory keeps its value: a fresh, named directory
        for every image, R0543's rule). THE STALE DIRECTORY (N-6), said in the new block's comment: a build directory configured BEFORE P6 holds AMINDS_USB_HOST=OFF in its cache and keeps building the RP2040 image after P6; the fresh-directory
        rule covers it, and T-DEFAULT's stale-directory row (DS-8.1) shows it.
DS-3.2  WHY EACH NEW TERM [CONV; each with its reason, none unexplained]:
        NOT AMINDS_BOARD_HASH: every existing H and W recipe (board_compare.sh, R0572-R0575's build_images, the cores sitting (b)) is `-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON` and must configure exactly as before; with the host default ON they would be
          refused (R0568-2 as it stands) or carry core 3's worker. The hash image with USB is typed (DS-5.1), never the hash image's default. [G0 1.5; PROBE: H built from the scratch tree == H from the unmodified tree, ELF too]
        NOT AMINDS_CORE0_PROBE: the core-0 probe's images (R0562, and R0573's P) are "the shipped configuration plus the probe" and are measured as they were; USB with the probe is allowed since R0573 (KB-3.3) but typed.
        NOT AMINDS_USB_PROBE: refused with the host (R0568-1) and a research instrument of its own.
        AMINDS_FLIP_CORE: the pre-flip image C (-DAMINDS_FLIP_CORE=OFF, R0543's) stays what it was, and the host is refused without the flip core (R0568-2 for every image but DS-5.2's).
        AMINDS_FLIP_CUT (revision 2, C-2): the M image (-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF, R0546's measurement recipe, build_flip_images.sh:171, :177; check_cores_options.sh's M row) is a MEASUREMENT image of the
          presentation without the cut, a bench image in the drives' sense; without the term it would silently gain core 3's worker and the wire [PROBE response_1: `-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF` configures `R0568 usb host: ON`
          on the revision-1 tree]. With it, M is what it was [PROBE response_1, revision-2 scratch (cfg_probe_rev2_output.txt): the M and G recipes compute no USB]. The shipped image is F, which has the cut; the core-0 probe already needs it (R0562-2, CMakeLists.txt:826).
        The research and bench terms are the drives' own: "the images that measure the shipped configuration are not the shipped configuration".
        What is deliberately NOT a term (each named in DS-3.9 with its reason): the FEATURE options of the shipped configuration, AMINDS_DISK_MENU and AMINDS_EXT_DRIVES. A typed -DAMINDS_DISK_MENU=OFF or -DAMINDS_EXT_DRIVES=OFF is a delta
          of the shipped image, as it is for the flip core's and the drives' own defaults (neither names the menu; the cores default names neither); after P6 the shipped image is the USB one, so those spellings now carry USB (DS-3.5).
DS-3.3  THE CHAIN. `_aminds_usb_kbd_default` is ON iff `_aminds_usb_default` AND the effective AMINDS_USB_HOST; `_aminds_usb_ptr_default` iff `_aminds_usb_default` AND the effective AMINDS_USB_KBD; `_aminds_usb_pad_default` iff `_aminds_usb_default` AND the
        effective AMINDS_USB_PTR; each option takes its variable. Consequences, each tested (T-DEFAULT): `-DAMINDS_USB_HOST=OFF` alone is the RP2040 image (the three others follow it OFF, no refusal fires); `-DAMINDS_USB_PTR=OFF` leaves host and keyboard
        ON; `-DAMINDS_USB_KBD=OFF` leaves the host alone, WITH the drives (N-4: not R0568's image, which had no drives; R0568's form is `-DAMINDS_USB_KBD=OFF -DAMINDS_EXT_DRIVES=OFF` on a tree of its time) [PROBE response_1: `R0568 usb host: ON`,
        `R0572 ext drives: ON`]; a typed ON of a dependent with its parent typed OFF is the old refusal (R0573-1, R0574-1, R0576-1, unchanged). [PROBE m_rp2040, m_kbd_only, m_pair_explicit]
DS-3.4  ORDER IN THE FILE. The four blocks stay where the four options are (after AMINDS_USB_PROBE's declaration, which they name, and after AMINDS_FLIP_CORE's, which S names), and so ABOVE the freeze of `_img_cfg` (the add_compile_definitions block
        whose comment warns of it, :352), as the drives' default is. The drives' default stays below them (it no longer names the host; the R0572 check's "declared below USB_HOST's" rule is retired with the term, section 7).
DS-3.5  WHAT CHANGES IN THE BUILT IMAGES (the matrix is T-DEFAULT, configure-only except where stated, in scratch directories outside every work tree; PROBE for the rows marked [P]):
        ON for all four and the drives ON: the default configure of the shipped configuration [P: banner `... flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_1.adf`, 1,132,396 B];
        the same with -DAMINDS_EXT_DRIVES=ON typed, or with the four typed ON [P m_pair_explicit];
        OFF (the four) and the image what it was: -DAMINDS_USB_HOST=OFF [P: == kernel8-r0575-shipped.img, section 4]; the plain H and every H/W recipe [P: H built from both trees: kernel8.img and ELF cmp-identical]; the K image; the core-0-probe image
        [P m_c0p]; the USB-probe image [P m_usbprobe]; the pre-flip image C [P m_flipoff]; the bootstrap default and every no-ROM image [P m_noRom: drives OFF too]; the calibration image; every bench and research image the drives' list names;
        and (revision 2) the M image `-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF` (the eighteenth term) and the G image of build_flip_images.sh (the same spelling on State of the Art).
        Typed combinations that changed meaning, listed so that nobody is surprised (Gate 3 sweeps for them, section 7): `-DAMINDS_USB_HOST=ON` typed now also turns the keyboard, the mouse and the pad ON (the chain) and the drives ON (no deny term): R0573's and
        R0574's research recipes that typed HOST+KBD and meant "no drives, no pad" must now add -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_PTR=OFF -DAMINDS_USB_PAD=OFF; those recipes' identity scripts are registered DISABLED or are frozen history.
        THE SPELLINGS THE PREDICATE INCLUDES, WHICH NOW CARRY USB (C-2 (b); each configured on the revision-1 tree: `R0568 usb host: ON` [PROBE response_1]; T-DEFAULT has a row for each): `-DAMINDS_DISK_MENU=OFF` (the shipped image without
        the menu, now with USB: build_identity_r0575.sh:61-64, bss_hotloop_r0571.sh:45-48 typed it to mean the UART image); `-DAMINDS_EXT_DRIVES=OFF` (the shipped image without the drives, now a drive-less USB image: ADR-0091 A1.3's proof recipe,
        build_shipped_r0572_off.sh:39, hotloop_r0570.sh, hotloop_r0572.sh); the default spelled out (`-DAMINDS_SMP_CORES=ON`, `-DAMINDS_FLIP_CORE=ON`, `-DAMINDS_FLIP_CUT=ON`, `-DAMINDS_SMP=ON`, alone or together: the pair). Every one of the scripts
        named is registered DISABLED (CMakeLists.txt:4352, :4447, :4715) or not registered, and each archives its own pinned commit (git archive "${C}"), so none of them changes meaning as written; a recipe that means the UART image on a
        post-P6 tree adds `-DAMINDS_USB_HOST=OFF` (the RP2040 form). The UART image without the drives (the base's drive-less UART image; not R0569's since R0575, ADR-0086 A5.8: 2a, C2-3) is `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF`; without the menu, `-DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF`.
DS-3.6  THE DRIVES. AMINDS_EXT_DRIVES's computed default loses its last term, NOT AMINDS_USB_HOST (the term is the deny that kept every USB image drive-less, G0 1.3), and R0572-1 is DELETED, not amended: no combination remains that the project refuses
        for being a pair. The drives' other terms and the banner token (`ext-drives=on`) are untouched. ADR-0091 A1.2 is amended by its own Amendment (docs/adr_0091_a2_draft.txt); ADR-0086 A3.11 and A4.5 are discharged by
        docs/adr_0086_a6_draft.txt (R-XD-USBXD closes at the freeze if the sitting's boot 1 reads the pair). [PROBE: the pair configures and builds from the unmodified sources with R0572-1 removed (G0 3.1); 1,132,404 B there, named
        r0577-probe-ud; 1,132,396 B in docs/gate1/host_probe/, named r0577-f: the eight bytes are the name's]
        A1.3'S IDENTITY STATEMENT (revision 2, C-2 (c)): "with the option OFF the image is today's, byte for byte" (ADR-0091 A1.3; the comment at CMakeLists.txt:353, "-DAMINDS_EXT_DRIVES=OFF is today's image, byte for byte") is FALSE on a
        post-P6 tree as written: `-DAMINDS_EXT_DRIVES=OFF` now builds a drive-less USB image (DS-3.5). It is AMENDED by ADR-0091 A2.3 to "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the base's drive-less UART image, byte for byte (T-ID: == B's -DAMINDS_EXT_DRIVES=OFF); the literal identity with kernel8-r0569-shipped.img ended at R0575 (ADR-0086 A5.8)" (the drives' OFF form of the RP2040 image),
        and the comment at :353 and the option's description at :361 say the same (section 2 (d)). Revision 1's A2.3 ("untouched") was wrong; revision 2's label "R0569's image" was wrong too (2a, C2-3): A1.3's literal identity with
        R0569's file already ended at R0575 (ADR-0086 A5.8, docs/adr/0086-disk-menu.md:256 and :1012; R0575 gate5_freeze.txt:42-43, "An AMINDS_EXT_DRIVES=OFF build is no longer the R0569 image").
DS-3.7  THE CONFIGURE WITNESSES (the build scripts' and the tests'): `-- R0568 usb host: ON`, `-- R0573 usb kbd: ON`, `-- R0574 usb ptr: ON`, `-- R0576 usb pad: ON`, `-- R0572 ext drives: ON` appear in the default configure and in none of the OFF
        images' (they are the existing messages, unchanged). No new message, no new banner token, no new macro. [CONV: nothing for a reader to learn]
DS-3.8  THE ONE-LINE SUMMARY OF THE EDIT (so that the review reads a small thing): 4 option declarations gain a computed default (about 24 lines with their comments), 1 deny term and 3 lines (R0572-1) leave, 2 conditions change (R0568-2 widens;
        R0568-4 is lifted for the cores hash image with the wire and without the forced wait, DS-5.3), 1 call is added in main.c, comments are brought to what they say. The reverse-apply layer of tests/r0542_frozen_view.py (section 7) is cut from
        exactly these, for BOTH files: src/hal/rpi4/CMakeLists.txt and src/hal/rpi4/main.c (C-3).
DS-3.9  THE CLOSED WORLD OF S (revision 2, C-2 (d); the form of check_cores_default.sh CD7, :526-573). T-DEFAULT's row S-CW reads the condition of `_aminds_usb_default` FROM THE FILE and requires every AMINDS_* configuration input of
        src/hal/rpi4/CMakeLists.txt (the same three patterns CD7 collects: option(), set(... CACHE), the `if(NOT X) set(X` form) to be one of its eighteen terms or in a NAMED EXEMPTION LIST with its reason; no stale exemption; no term that is not
        an input. On the revision-1 tree the inputs are 32 [PROBE response_1]; with AMINDS_FLIP_CUT a term, the 14 exemptions are, each with its reason [PROBE response_1, s_cw_probe_output.txt: on the revision-2 scratch, 32 inputs,
        18 terms, these 14 exemptions, none unclassified, none stale; on the revision-1 tree AMINDS_FLIP_CUT is unclassified]:
          AMINDS_USB_HOST, AMINDS_USB_KBD, AMINDS_USB_PTR, AMINDS_USB_PAD   the options themselves and their chain (DS-3.3): their defaults are what S computes;
          AMINDS_SMP, AMINDS_SMP_CORES     they reach S through the term AMINDS_FLIP_CORE, whose default needs both (the cores default and the effective SMP_CORES, CMakeLists.txt:283-288 and :305-309); a typed OFF of either makes FLIP_CORE OFF, so S OFF;
          AMINDS_DISK_MENU, AMINDS_EXT_DRIVES   FEATURE options of the shipped configuration, not deny terms (DS-3.2): a typed OFF is a delta of the shipped image, which since P6 carries USB (DS-3.5); the flip core's and the drives' own
                                           defaults treat them the same way;
          AMINDS_CORES_K_ALLP, AMINDS_CORES_K_PROBE   dependent options of AMINDS_CORES_K, a term, so they cannot be on where S is (as CD7 says of them);
          AMINDS_IMAGE_NAME, AMINDS_DISK_IMAGE   name strings in the image (CD7's reason);
          AMINDS_VSYNC_LEAD_US, AMINDS_SUBSTRATE_PROBE_SKIP   parameters of a term that forces OFF (AMINDS_VSYNC_ALIGN, AMINDS_SUBSTRATE_PROBE; CD7's reason).
        A new AMINDS_* input added by a later release fails S-CW until it is classified (a term, or an exemption with its reason): "none unexplained" (DS-3.2) is then checked, not claimed. Its mutants: MD12 (a fake input added: S-CW fails
        unclassified), MD2e (the term AMINDS_FLIP_CUT dropped: S-CW fails, the input unclassified, AND T-DEFAULT's M row reads `usb host: ON`: two rows catch it).


4. THE RP2040 IMAGE: A NAMED BUILD, BYTE-IDENTICAL TO kernel8-r0575-shipped.img
---------------------------------------------------------------------------------

DS-4.1  REQUIREMENT R-RP (his "a" 2026-11-28 and D2 a). The RP2040 image is the P6 tree's default configure with `-DAMINDS_USB_HOST=OFF` (the chain turns the other three OFF, DS-3.3), built with AMINDS_IMAGE_NAME=r0575-f and AMINDS_DISK_IMAGE=Wb13_1.adf, the
        Kickstart ROM by name and SOURCE_DATE_EPOCH fixed, as releases/R0575_Menu_Frame/tests/target/build_images_r0575.sh builds F. ITS kernel8.img IS BYTE-IDENTICAL TO /home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img,
        993,420 bytes, sha256 854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817. [PROBE: scratch tree with the DS-3 edits, `-DAMINDS_USB_HOST=OFF`, name r0575-f: `cmp` against the delivered file: IDENTICAL]
DS-4.2  THE NAME IS PART OF THE BYTES, and this is the finding that decides the form of R-RP. AMINDS_IMAGE_NAME is compiled into the image (the banner's first token, CMakeLists.txt:402-528, `AMINDS_IMAGE_NAME="${AMINDS_IMAGE_NAME}"`). The same build named
        r0577-f differs from r0575-shipped in EXACTLY ONE BYTE of 993,420 (offset 990,117: 0x37 against 0x35, the digit of the release in the name; sizes equal) [PROBE]. So "byte-identical to r0575-shipped" holds only for the name r0575-f. The delivered RP2040
        image is therefore built NAMED r0575-f (its banner says r0575-f: it IS the r0575 shipped image, a fact the banner must not hide). If the coordinator prefers a differently named build, it is NOT identical and D2 a's own clause applies:
        the question returns to him with exactly this number (1 byte) and the boot it would cost; this text takes the identical form and asks nothing. [CONV; his D2 a]
        THE DELIVERY (revision 2, C-9): the RP2040 image IS DELIVERED AS THE EXISTING FOLDER /home/francesco/aminds-target-images/kernel8-r0575-shipped/, unchanged (its kernel8-r0575-shipped.img, its config.txt, its SHA256SUMS): NO new folder and
        NO new file name carry these bytes. The reason (2a, N2-3: revision 2 gave three; two were overstated and are WITHDRAWN): it is his D2 a literally ("a: uso quella, senza avviarla": THAT file), and it gives these bytes NO NEW NAME
        (a file named kernel8-r0577-rp2040.img whose banner reads r0575-f would add one; R0460's rule, CMakeLists.txt:392-398, is about the operator's name for the file). Withdrawn: "one sha256, one name" (the delivery directory already holds
        the same bytes as kernel8-r0575-f/ and kernel8-r0575-shipped/, both 854bb47b..., and DS-6.2 keeps kernel8-r0577-f/ beside kernel8-r0577-shipped/, again the same bytes, as R0575 did); and "the banner name matches the file's name"
        (the banner is r0575-f and the file kernel8-r0575-shipped.img: the release matches, the role differs, as for every shipped folder since R0575). His "a" of 2026-11-28 ("an RP2040-input image is built and delivered beside it at every freeze") is met: T-RP rebuilds it from the P6 tree and proves the bytes (built), and the file is on the delivery directory and on his card
        (delivered); the freeze names it as the RP2040 image. The first release whose tree no longer rebuilds these bytes delivers a NEW RP2040 image under its own name (R-RP-IMAGE, section 15).
DS-4.3  THE TEST T-RP (host, enabled in verify only as the cheap part; the full build is run by name like the identity scripts): (a) configure `-DAMINDS_USB_HOST=OFF` on the P6 tree and require the configure witnesses of DS-3.7 for the four USB messages ABSENT and
        `R0572 ext drives: ON`, `R0546 flip: ON, cut: ON, cal: OFF`, `R0542 cores: ON` present; (b) build it twice (name r0575-f, the same recipe as the shipped one), kernel8.img and ELF cmp-identical to each other; (c) kernel8.img sha256 == 854bb47b... and cmp
        with the delivered file (read only); (d) no banner token with `usb-`; (e) `nm` of the ELF holds no usbh_, usb0_, smp_usb symbol and no g_usb_cells (the OFF images' rule since R0568). A failure of (c) makes the RP2040 image "not identical" and stops the
        release at Gate 3 with the numbers (D2 a: it returns to him).
DS-4.4  WHAT THE IDENTITY BUYS (his reason for D2 a): the RP2040 image is not booted at the sitting; its behaviour on the board is that of the file he has run since 2026-11-30 (R0575's sitting PASS on both boots, rule L worst -1,898 us), so the rollback is an image he
        already trusts, byte for byte. [G0 2.3]
DS-4.5  THE ROLLBACK ORDER from P6's freeze (N3 a, his R-USB-RP2040-OUT hold): kernel8-r0575-shipped (the RP2040 image, DS-4.2's delivery), then kernel8-r0572-shipped. The end clause of N3 a (removal proposed at the first milestone's closure after P6) is superseded by his
        word of 2026-11-28; nothing to ask (G0 2.4).
DS-4.6  THE STRICT STRUCTURE READING OF THE PAIR AGAINST THE RP2040 IMAGE (a Gate 3 reading of this release; revision 2, N-7: it does NOT move the base): R0563's check_cck_structure.sh strict reads the pair against the RP2040 image's ELF (the same
        ELF as r0575-f's). [PROBE: shipped-USB image against the RP2040 image's ELF, strict: `check_cck_structure: PASS`, SC1 same structure, SC2 every function the same, SC3 `guest_run_kickstart` 2,164 -> 2,164 instructions, 2 in changed regions]
        AFTER THE FREEZE, DS-9.5 GOVERNS: the verify's base becomes the pair's F Spooky image (boot 1's image). The RP2040 image's structure is then guarded by its BYTES (T-RP's identity with r0575-shipped) as long as the tree rebuilds them; when a
        later release changes them, that release reads the new RP2040 image strict against r0575-shipped's ELF (R-RP-IMAGE's trigger, section 15).


5. THE BOARD-HASH IMAGE WITH THE USB HOST AND NO FLIP CORE (NEW ARCHITECTURE; HK10)
------------------------------------------------------------------------------------

THE FACTS [REPO; G0 3.3; KB-3.4]. R0568-2 makes the host need the flip core (:900); refusal (16) refuses the flip core with the hash image (:771; ADR-0084 D15.3: "the hash image has no presentation window and is built with the flip core off");
R0568-4 refuses the host with the hash image (:906). So "the board Oracle PASSES on Workbench 1.3's board-hash form with typed input" (Roadmap v2.4:441) needs a configuration that exists nowhere. [PROBE: configuring R0575's H recipe plus the four options stops at
CMakeLists.txt:900.] The code does not obstruct it: smp_entry.S places core 3's branch under its own #ifdef AM_CORES_USB, independent of the flip branch (:255-258); nothing in usb_*.c, usb_cells.h, smp_usb_ctx.c, smp_usb_worker.S or pcie_rpi4.c names the flip core
(grep, no hit); the mailbox call is guarded `#ifdef AM_CORES_FLIP` only for the closed flag (am_fb_rpi4.c:1742-1750).

5.A  THE CONFIGURATION
DS-5.1  THE IMAGE H+U: `-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON` (R0575's H recipe plus the four, typed). It carries the
        drives (H's computed default, as H does since R0572), the menu, the cores (core 1 Denise), the USB host on core 3, NO flip core and NO cut. Banner [PROBE]: `layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk-menu=on usb-host=on
        usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=<name>` plus `board-hash=on id=<commit>` where H has it. All FOUR options, not the keyboard alone: it is the worker the shipped image runs (the same K range, the same object code, DS-5.5 (A)), and
        the Oracle then records the three kinds of event the USB path feeds (keys, pointing, the switch word).
DS-5.2  R0568-2 BECOMES: refuse `AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE AND NOT (AMINDS_BOARD_HASH AND AMINDS_SMP_CORES)`; the message names both ways out ("needs AMINDS_FLIP_CORE=ON, or AMINDS_BOARD_HASH=ON with AMINDS_SMP_CORES=ON, the cores hash image,
        ADR-0090 A6"). The hash image WITHOUT the cores (R0522's, AMINDS_SMP=OFF) stays without USB: its core 3 is not released (no secondaries at all), so the host would have no core to run on [PROBE m_hash_usb_nocores: refused with this refusal's text].
DS-5.3  R0568-4 BECOMES (revision 2, C-10): refuse `AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND (NOT AMINDS_USB_KBD OR AMINDS_CORES_FORCE_WAIT)`; the message keeps its first words ("R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused") and names
        the one admitted form ("except in the cores hash image H with the wire, AMINDS_USB_KBD=ON, and without the forced wait, AMINDS_CORES_FORCE_WAIT=OFF - ADR-0090 A6"). Two cases stay refused:
        (i) the hash image with the host and NO wire: lifted for the keyboard (and so the wire) only, as R0568-6 was lifted for it (KB-3.3); it reads nothing the Oracle compares and perturbs for nothing [PROBE m_hash_host_only: refused];
        (ii) W WITH THE HOST (W+U: BOARD_HASH + SMP_CORES + CORES_FORCE_WAIT + the USB options), which revision 1's text admitted without a word [PROBE response_1: W+U configures on the revision-1 tree, `R0568 usb host: ON`, no refusal fires; refusal (10)
        needs the hash and (16) is about the flip core]. THE DECISION, the session's (A6-ii): REFUSED [PROBE response_1, revision-2 scratch: W+U stops at R0568-4 with its message; H+U and H + HOST + KBD configure]. W is the instrument that read the cores machine's insensitivity to core 1's delays (R0542's sitting (b), boots 3-4; ADR-0081 D13, D18-D19); with
        core 3 live it would carry two causes of timing at once and no sitting reads it (his D1 a: two boots); R0536's rule, "a combination nobody sits is not offered" (CMakeLists.txt:259), applies. A later question that wants core 3 under
        the forced wait is a new amendment with its own sitting.
        The refusals with the USB probe (R0567-3, R0568-1), the core-0 probe (R0562-4, R0568-6), the K image (R0568-5) and the flip core ((16)) are untouched and still fire. The keyboard-alone hash image (H + HOST + KBD) configures (N-12; consistent
        with A6's alternative (c)) [PROBE response_1].
DS-5.4  ADR-0084 D15.3 IS NOT AMENDED (R0573's correction of its own revision 1, KB-3.4): the configuration has no flip core, which is what D15.3 prescribes. What IS amended is ADR-0090 D2.2 (its need of the flip core and its refusal with the hash image) and
        U1's wording "AFTER the core-2 branch" (ADR-0090:307, D4 U1): in H+U there is no core-2 branch in smp_idle (the `#ifdef AM_CORES_FLIP` hunk is not compiled), so the sentence reads "after the core-1 branch, and after the core-2 branch where the image has
        one"; the two instructions "cmp x21, #3; b.eq smp_usb_worker" are the same. Both are in docs/adr_0090_a6_draft.txt (A6.2, A6.3). The U1 check (check_usb_worker.sh U1: "smp_idle's core-3 branch after core 2's; the file without it is pre-R0568's; one branch
        to smp_usb_worker in the ELF") PASSES on the H+U ELF unedited [PROBE: 23 [PASS], 0 [FAIL]; U1's text there reads "after core 2's" as a property of the source file, which holds]. ADR-0084 D15.3's sentence "so the board hash covers the same machine as before"
        is ANNOTATED (not changed): it is re-argued with a live core 3 in DS-5.5.
        THE COMMENT AT smp_entry.S:256-257 (N-5; the review cited :252-253): "AMINDS_SMP_BARRIER is refused with AMINDS_FLIP_CORE, so never with this" rests on a false premise in H+U (no flip core); the conclusion holds there through refusal (2) (AMINDS_SMP_CORES with
        AMINDS_SMP_BARRIER is refused). The file is not edited (DS-1.3); A6.3 records it.

5.B  THE ARGUMENT THAT A LIVE CORE 3 DOES NOT PERTURB THE HASH (HK10)
What has to be shown: for the same ROM, the same ADF(s) and the same recorded input script, the board's [BH] fold (and [BF] hash, and the counts) equal the host's replay's, with core 3 running the USB worker. Six parts. Each says what decides it and where.
DS-5.5  (A) CORE 3 TOUCHES NO MACHINE STATE. ADR-0090 D16.2: "core 3 reads no machine state and publishes nothing at the barrier; it touches no cell of Denise's or the flip's." This is not prose: the worker's range is a closed call graph (U3, K1) whose every
        `adrp` resolves into usbh_dma or usbh_state (U10, K7), which never forms an address in [0xFC000000, 0x100000000) (U9), writes no system register, does no cache maintenance but `dc cvac/civac` in two named functions (U5, U7) and no exclusive/LSE
        instruction (U8). A store of the worker therefore cannot reach g_machine, the cores' cells or the record buffer: it can reach only usbh_dma, usbh_state and (through core 0's published cells) g_usb_cells. These are checked on the LINKED ELF of THE IMAGE
        UNDER TEST: check_usb_worker.sh on the H+U ELF: 23 [PASS], 0 [FAIL] (U1-U12, K1-K8, X1-X3) [PROBE]. [REPO; PROBE] DECIDED ON THE HOST.
DS-5.6  (B) THE ONLY DATA THAT CROSSES IS THE WIRE, AND IT ENTERS ABOVE THE RECORD. Core 3 publishes frames into the ring (kbw); core 0's kbd_input_poll (the wire body, AM_CORES_USB_KBD) reads them and calls am_input_bridge_byte, exactly where the UART body calls it
        (KB-3.6); the bridge decodes, the port queues, and the record sink fires at the pop in the boundary (ADR-0070 D3: "the events the models received", after the bridge, `[BI]` per event: keys MAKE/BREAK, RESET, STATUS; pointing DX/DY, BTN; switch state), and
        `[BH]`'s <bi_count>/<bi_digest> vouch for exactly those lines. What the guest received is therefore on the record whatever carried it. The host shows the transport-blindness: R0573's T-WIRE (the same bytes through am_input_bridge_byte directly and
        through the ring and the wire body: identical events, counters and port records) re-run unchanged on the P6 tree, and a new row T-WIRE-H (DS-8.5) that formats the `[BI]` lines of both runs with the shared unit src/hal/am_input_record.c and compares the lines
        byte for byte. [REPO ADR-0070 D3, KB-12.8; INF "transport-blind" is this text's word, as KB-12.8's] DECIDED ON THE HOST (with the one place where the host is not the board: that the board's drain is the body the host ran, DS-9.3).
DS-5.7  (C) THE HASH IS A FUNCTION OF (ROM, ADF, SCRIPT), NOT OF WHEN. ADR-0070 D6 compares the board with the host replay of the board's own script; the cores machine was shown on the board to be insensitive to delays: the W image (a fixed-LFSR delay before each
        core-1 step, ADR-0081 D13, D18-D19) read equal to the host in R0542's sitting (b), boots 3-4 (138,175 full-queue waits in the two W boots, "in every one the output is exactly the host's"; the first W boot was damaged by the transport and repeated as boot 3bis, "PASS over 3188 fields"), and every H since (R0572's c2b: PASS over 27,280 fields, EXIT 0).
        WHAT THOSE H BOOTS HAD AS INPUT (revision 2, N-3 and C-5): R0572's c2 and c2b and R0565's c2 had NONE ("script 0 events"; logs/r0565_c2_h_wb13.cmp.out "PASS over 10720 fields (script 0 events ...)"). Cores hash images compared WITH input:
        R0564's boot 3 (keys through the UART, "PASS over 12555 fields (script 190 events ...)", R0564 gate5_freeze.md:34) and Spooky Town's S2 (2026-11-07, spooky-town-h, `smp-cores=on ... board-hash=on`: the Pico's mouse attached, so the record carried
        the mouse's floor, 58,577 `mouse btn 0` and 470 `pad status 1` lines in the capture; "PASS over 17612 fields (script 48011 events, host 17614 fields)", docs/research/spooky_town/findings.md:22 and s2_board_compare.out): the idle events that fill
        boot 2's quiet phase (DS-5.12) have been through the Oracle on the board before, by the UART. With DF1: R0572's boot 4 (H, drives.txt "external 1" / "df1 ARKANOID.ADF": "PASS over 33678 fields (script 0 events ...)", R0572
        gate4_record.txt:51): the DF1 profile on a hash image is not by itself a cause of divergence in the quiet phase. No H with input AND DF1 has been compared: boot 2 is the first.
        A live core 3 can change only WHEN things happen on core 0 and core 1 (memory bandwidth, the shared L2,
        `dc civac` broadcast in the Inner Shareable domain: ADR-0090 D16.3's own disclosure), never WHAT: the machine's step is a function of its inputs at barriers (scanline determinism, Manifest 4.4). This part is an argument from a board result about the
        machine's design, not about core 3's load. [OBS; INF] NOT DECIDABLE ON THE HOST (part F).
DS-5.8  (D) NO CODE OF CORE 0 MOVED AND THE ONE EDIT IS OUTSIDE THE MACHINE. The strict structure check (R0563's check_cck_structure.sh) of H against H+U on the PC: SC1 and every SC2 function SAME STRUCTURE (the bus's tick, the clones, the hand-overs, the cores' spin),
        `check_cck_structure: PASS`; SC3 information: guest_run_kickstart 3,048 -> 3,052 instructions, 4 in changed regions (the wire body in kbd_input_poll, inlined, and the status calls); the pair against the RP2040 image reads 2,164 -> 2,164, 2 in changed regions (section 9) [PROBE]. The one edit of main.c (DS-5.9) is a status-line field, printed by core 0 outside every line. The board-hash code is NOT edited: H built from the scratch tree (the DS-3 edits and the one call) is cmp-identical to H built from
        the unmodified tree, kernel8.img and ELF [PROBE]. DECIDED ON THE HOST.
DS-5.9  THE ONE EDIT OF main.c: the status line's " usb:" field is printed today only in the flip branch (main.c:2864-2870: `#ifdef AM_CORES_FLIP fc_status(); #ifdef AM_CORES_USB usb0_status_field(); #endif #else vs_status(); #endif`), so an image with the host and no
        flip core would run core 3 and never print its counters, and the sitting's reader would be blind (the preconditions of DS-5.12 and the rows of section 11 read those counters). The edit adds, after vs_status(), `#ifdef AM_CORES_USB usb0_status_field(); #endif`.
        usb0_after_status() (guest.c:1405-1409) is already under AM_CORES_USB alone and is NOT edited; usb0_kb_capture (main.c:2838-2848) likewise. [PROBE: with this one call the H+U image builds and links, 1,138,992 B; check_rpi4_boot_image.sh 43 [PASS], 0 [FAIL] (.bss bound included)]
        With AMINDS_USB_HOST off the line is not compiled, so every other image is what it was (T-ID).
DS-5.10 (E) THE CAPTURE PARSER DOES NOT TRIP ON THE USB LINES. tools/board_compare.sh reads only the banner (`^=== Aminds IMAGE: `, `board-hash=on id=`, ` smp-cores=on`), `[BM]`, `[BI]`, `[BK]`, `[BH]`, `[BF]`, `[XD]` and the Kickstart ROM line; every other line is
        ignored (tools/board_compare.sh:431-434 the banner reads, :468-470 the awk patterns on `[BI]`, `[BK]`, `[BH]`, :514 the script). The USB host's whole lines (`[USBH] ...`, printed by core 0 just after each status line, usb0_after_status) begin `[USBH]`, and the direct prints are never inside a `[BI]`/`[BH]` line (the
        buffered lines are emitted by ks_drain; ADR-0070's T6 covers "a status line interleaved"). The ring's drain is bounded (16 records, 512 bytes a call: usb_boot.c:673-674). So the capture carries more lines and the comparison reads the same ones. [REPO] DECIDED
        ON THE HOST for the grammar (T-HU-CAP, DS-8.6: the tool's own selftest capture gains `[USBH]` lines between `[BI]` lines and the verdict is unchanged); what the host cannot decide is UART bandwidth: R0522 and R0542 saw bytes lost on the serial line
        (DAMAGED, EXIT 3) in captures without USB: a DAMAGED verdict is a transport event and is repeated once (DS-10.7).
5.C  WHAT THE HOST CANNOT DECIDE, AND HOW THE BOARD READING DECIDES IT
DS-5.11 (F) THE RESIDUE, stated once. Two things the PC cannot show: (i) that the physical VL805, mastering the bus into the 64 KiB-aligned usbh_dma block through the PCIe inbound window, writes nowhere else (a real controller can misbehave in ways the fake xHCI of
        T-ENUM does not model; the fake can only show that the CODE programs addresses inside the block, DS-8.4's T-DMA-BOX, plus U9/U10); (ii) that the real memory traffic and cache maintenance of core 3 change nothing but timing (part C is an argument, and the W boots
        are the only board evidence for timing-independence, none with core 3 live). If either is false the Oracle FAILS, and it fails in the machine's own state, which is what the hash covers. HK10 is therefore decided by one reading on the board.
        WHAT THAT READING CAN AND CANNOT SEPARATE (revision 2, C-5; corrected at 2a, C2-2: revision 2 said "with the devices idle ... no report reaches usbh_dma and no transfer event is written", which is FALSE for the Competition Pro).
        THE BOARD FACT [OBS]: on the devices and sockets of boot 2, the Competition Pro REPORTS CONTINUOUSLY WHILE UNTOUCHED, about 122 reports a second: R0576's S4 (logs/r0576_s4_f.log) reads `pd: rep=609 chg=0` at t=5s, 1219 at t=10s,
        1830 at t=15s, 2442 at t=20s, and the xHCI's per-slot event counter `x=0:4,1:0,2:0,3:609` ... `3:2442` (slot 3 = vid 0x0079, the pad), with `kb: rep=0` and `pt: rep=0` throughout; R0574's S3b (logs/r0574_s3b_f.log) the same
        (`pd: rep=610/1220/1831/2442 chg=0`). Only the keyboard and the mouse are NAKed inside the controller while idle. The pad's unchanged reports make NO `[BI]` line: the switch word is published only on a change (usb_ptr.c:124-140,
        :563), so `pd: chg=0`. So phase Q CONTAINS: core 3's presence, its memory traffic and cache maintenance, enumeration's DMA at its start, the idle events core 3 publishes (DS-5.12), AND THE PAD'S CONTINUOUS REPORT DMA INTO usbh_dma AND
        ITS TRANSFER EVENTS (about 6,000 by the end of a 50-second quiet length). Phase Q does NOT contain: the keyboard's and the mouse's report DMA (their reports arrive only when a hand moves them) and the input's effect on the guest.
        The phase split below therefore separates a perturbation present without a hand THAT DIVERGES WITHIN Q (including one coupled to the pad's report traffic, residue (i) itself) from everything after the first user event (2b, C3-2:
        2a said it separated the pad's traffic and core 3's presence as such; it does not). Q is about 60-90 s of a boot whose compared part runs several minutes more, with the pad reporting about 122 times a second throughout, and the boot
        is ONE sample: a perturbation with a small probability per transfer, or any rare effect of core 3's presence or traffic (residue (ii)), is MORE likely to diverge first after the first user event, simply because that part is longer.
        A clean Q rules out ONLY a perturbation that would show within Q's length. What the split leaves UNSEPARATED, exactly where an input-path defect would diverge, is therefore three things:
        (a) THE INPUT PATH; (b) a perturbation coupled to the KEYBOARD'S or the MOUSE'S report traffic (absent from Q); (c) ANY RARE OR LATE-SHOWING PERTURBATION OF WHAT Q ALREADY CONTAINS (core 3's presence, memory traffic and cache
        maintenance, the pad's report DMA and transfer events) whose first divergence happens to fall after the first user event. Neither FAIL row of DS-5.13 clears core 3.
        WHAT IT DOES NOT HASH (N-10): H+U runs core 3 WITHOUT core 2 (no flip core: ADR-0084 D15.3's design, refusal (16)); the shipped mix of two workers (core 2's flip and core 3's USB) is never hashed. The shipped image's machine is read by
        rule L and the guest's behaviour in boot 1, not by the hash.
DS-5.12 THE BOARD READING (boot 2, section 10.5) HAS FOUR PHASES AND THE READER PRINTS THEM SEPARATELY (revision 2, B-1: revision 1 ended phase Q at the first `[BI]` line of ANY kind, which a healthy board emits within a second of power-on).
        THE KINDS OF `[BI]` LINE (am_input_record.c:141-171):
          USER KINDS (only a person's hand makes them): `key make`, `key break`, `key reset`, `mouse dx`, `mouse dy`, `mouse btn n` with n != 0, `joy sw n` with n != 0; and any `[BI]` line of another form (printed; conservative: it ends Q).
          IDLE KINDS (core 3 or the bridge publish them with nobody touching anything): `key status n`, `pad status n`, `mouse btn 0`, `joy sw 0`.
        WHAT A HEALTHY BOOT 2 PUTS IN THE RECORD BEFORE ANY HAND MOVES [REPO; OBS], all three devices being attached before power: (a) THE THREE MOUNT LINES, at enumeration: `key status 1` (the keyboard: usb_kbd.c:229 am_kbd_mcu_attached,
          am_kbd_state.c:27, AM_PKT_STATUS ATTACHED; am_input_bridge.c:118-130; am_input_port.c:335), `pad status 1` (the mouse: usb_ptr.c:387, DEV_STATUS(ATTACHED)) and `pad status 3` (the Competition Pro: the pad's mount, usb_ptr.c:188 under AM_CORES_USB_PAD, :404 without it,
          DEV_STATUS(SWITCH|ATTACHED); am_input_port.c:365; am_packet.h:49-50); (b) FROM THE MOUSE'S MOUNT ON, ITS TWO TIMED DUTIES (MJ-6.5, carried from the RP2040, usbh_ptr_tick, usb_ptr.c:712-748, periods usb_worker.c:223): THE FLOOR, a
          `mouse btn 0` line about every 8 ms (am_mouse_report_floor: the button word, no motion), and THE REPEAT, a `pad status 1` line about once a second; neither is filtered by the bridge or the port (am_input_bridge.c:139-153; the port records
          every popped event, am_input_port.c:352-367). This is an own finding of revision 2, wider than the review's: phase Q is NOT free of `[BI]` lines; it carries about 125 idle lines a second. The same lines came through the UART in
          Spooky Town's S2 (DS-5.7: 58,577 `mouse btn 0` and 470 `pad status 1`), whose Oracle read PASS.
        THE FOUR PHASES: Q (quiet: from the first field to the field of the FIRST USER-KIND `[BI]` line; core 3 enumerates, polls the hub; the three devices are attached and untouched; the machine receives only the idle events above); T (typed: keys
          MAKE/BREAK, Caps Lock); M (the mouse: DX/DY and buttons); J (the joystick: the switch word). Each of T, M, J begins at the field of its first user-kind line of its family.
        THE MOUNT LINES, DEFINED (2a, C2-1: the mouse's mount line `pad status 1` (usb_ptr.c:387) prints exactly as its repeat (usb_ptr.c:744; am_input_record.c:170), so "the last of the three mount lines" was undefined): EACH MOUNT LINE IS
          THE FIRST OCCURRENCE OF ITS TEXT in the record: the first `key status 1`, the first `pad status 3`, and the first `pad status 1`, which MUST PRECEDE THE FIRST `mouse btn` LINE of any n. Nothing of the mouse's kinds can precede
          its mount: the mount is published before the pipes are armed (usb_ptr.c:376-393), and the floor and the repeat start one period after it (the first-run flag P.first, usb_ptr.c:716-720).
          (2b, N3-1) Two paths OUTSIDE the producers can put a `mouse btn 0` before it: the bridge's gap rule (am_input_bridge.c:90-99: release_all then clear_pointing on a SEQ gap), which is already FAIL IP4 by kbd_seq_gaps
          (read_s3b.py:201); and the port's recovery after a refused push (am_input_port.c:47-51, TAKE_BTN), whose counter `in_refused` NO reader reads today (the review said it was already a FAIL; it is not). Neither can occur on a healthy
          board. MOUNT-RECORD's FAIL text therefore prints kbd_seq_gaps and in_refused of the last status line, so that a corrective release sees whether one of these two paths, not a lost mount line, put the `mouse btn 0` first. THE QUIET LENGTH is the number of fields from
          the LATEST of these three first occurrences to the first user-kind line.
        MOUNT-RECORD (a row of its own, checked): the three mount lines (as defined above) are in the record before the first user-kind line (a second `key status 1` or `pad status 3` without a detach between is printed as information: a
          re-enumeration; later `pad status 1` lines are the repeat); a mount line ABSENT while the status line's counters show that device mounted (kb_present, pt's and pd's mount counts) is FAIL MOUNT-RECORD (the record lacks an event the
          wire carried: an input-path defect seen with no user input). For the mouse, ABSENT means: no `pad status 1` before the first `mouse btn` line (2a, C2-1: otherwise the first repeat, a second later, would mask a lost mount line).
          The floor and the repeat are INFORMATION (their counts per second of Q are printed).
        Preconditions that make the Oracle's PASS mean something (a PASS with core 3 idle proves nothing about HK10): the log holds `[USBH] boot start=1` (the notify and BAR0 done), the hub and the three devices enumerated (dev records), the three
        mount lines in the record, the status line's counters moving (kb/pt/pd), and `wr = rd` at the end; otherwise the boot is INVALID (U-IDLE: core 3 was not live), repeated once, unless a FAIL row of the log fires first (DS-11.2 (5)).
        A divergence AT OR AFTER a mount line and BEFORE the first user-kind line is NOT "no input" in the strict sense: the idle events entered the machine. It is classified PERTURBED (DS-5.13) with that said: the first suspects are core 3's
        presence, its idle traffic and the pad's continuous report traffic (DS-5.11, 2a, C2-2); the idle events' path is the second (and a clean Q clears none of these beyond its own length: 2b, C3-2) (T-WIRE-H shows it on the PC, and S2 showed the floor through the Oracle by the UART).
DS-5.13 THE VERDICT OF THE ORACLE ROW (decided here, before any boot; tools/board_compare_exit.sh's EXIT line is the input, the reader adds the phase split):
        PASS            EXIT 0 "PASS over n fields" (revision 2, B-1 and N-2) with: (i) n above the field of the LAST USER-KIND `[BI]` line (every user-kind line compared; the idle lines after it need not all be: the capture's tail, a cut last
                        line and the last valid [BH] lie minutes after it, the plan's two untouched minutes); (ii) the QUIET LENGTH (DS-5.12: from the latest of the three mount lines' FIRST occurrences, 2a, C2-1) at least 2,500 fields [CONV: 50 s at 50 fields a second; R0572's c2b ran 27,280 fields in 545 s of guest time
                        (its last status line reads t=545s), about 50 a second at ratio 96-100, so the plan's minute after the prompt plus the boot to the prompt gives about 3,500 fields or more, and 2,500 leaves the margin a lower ratio or an early
                        start needs; revision 1's "3,000 fields, R0572's c2b in about four minutes" was wrong: c2b ran about nine]; (iii) among the compared lines at least 20 `key make`/`key break` lines, 10 pointing lines OF A USER KIND (`mouse dx`,
                        `mouse dy`, `mouse btn n` with n != 0: the floor's `mouse btn 0` does not count) and 2 `joy sw n` lines with n != 0; (iv) no `[BK]` before the last user-kind line (the boot has no reset: DS-10.5); (v) MOUNT-RECORD holds;
                        (vi) `[BF]: <k> lines equal`. HK10 CONFIRMED. Revision 1's "every `[BI]` line of the capture except at most the last two" is WITHDRAWN: under the floor a field carries two or three idle lines, so the lines after the last
                        valid [BH] are routinely more than two.
        FAIL (PERTURBED) EXIT 1 with the first differing field k BELOW the field of the first user-kind `[BI]` line (phase Q): no hand had moved; the machine had received only the idle events. The first suspect is core 3 (its presence, its
                        enumeration DMA, the PAD'S CONTINUOUS REPORT DMA AND TRANSFER EVENTS (2a, C2-2: residue (i) is in Q), its memory traffic and cache maintenance, the idle events it publishes); the idle events' path is the second (DS-5.12). HK10 REFUTED unless the corrective release shows the cause in that path; a corrective
                        release; the shipped image does not switch.
        FAIL (AFTER-INPUT) EXIT 1 with k at or above the first user-kind field (revision 2, C-5: revision 1 named it INPUT-PATH and called it "a defect of the transport"): THREE CAUSES NOT SEPARATED BY THIS BOOT (DS-5.11; 2b, C3-2: 2a's
                        "the pad's was already present in Q" is withdrawn, a clean Q does not exclude a rare perturbation of what Q contains): (a) the input path; (b) a perturbation coupled to the keyboard's or the mouse's report traffic; (c) a rare
                        or late-showing perturbation of what Q already contains (core 3's presence and traffic, the pad's report DMA). The reader prints the phase (T, M or J) of k and the kind of the last user-kind line before it, as information for the corrective release. HK10 NOT CONFIRMED and NOT CLEARED; a corrective
                        release; the shipped image does not switch.
        NEITHER FAIL ROW CLEARS CORE 3 (C-5). R-HU-DMA (section 15) stays open with the failing log as its evidence until a corrective release reads the cause.
        DAMAGED         EXIT 3 (a damaged line ended the run of valid [BH] lines; `DAMAGED at field k`): a transport event, NOT a divergence (ADR-0070 D6). If the n compared before it satisfies PASS's coverage the part compared PASSES; otherwise INVALID and the boot is repeated once.
        REFUSED         EXIT 2 (build id, ROM, ADF, usage): INVALID, the cause printed; repeated once after the cause is removed.
        [BK] stop       "PASS over n fields, comparison stopped at [BK] at field F" (the guest was reset or a key sequence crossed two field wraps): valid only if the coverage above holds before F; else INVALID (repeat without a reset).
        If the Oracle FAILS on H+U: the recorded cost of his R0573 D3 a ("found at the milestone's last release, before the default switch"): the shipped image is NOT switched; the options then are a corrective release, or his decision to read the Oracle on the RP2040
        image's hash form (today's) and to record the USB path's hash equivalence as host-only (T-WIRE-H). That is HIS call at that moment, not asked now (G0 8). Stated now so that the choice is put to him honestly (C-5): that second option
        would record HK10 as NOT READ, never as cleared, and R-HU-DMA would stay open with the failing log; after a FAIL AFTER-INPUT it is put to him with that sentence.
DS-5.14 HOW SURE: parts A, B, D and E are decided on the host and shown (the numbers in [PROBE]); C rests on the W boots' board result, on the H boots with input (R0564's boot 3, Spooky Town's S2: DS-5.7) and on the machine's design; F is open until
        boot 2, and boot 2 is ONE ten-minute sample, not a proof (N-10: acceptable as acceptance; R-HU-DMA stays a watch after a PASS). The weight of the evidence for F is real but indirect: five board sittings
        (R0568 S2b, R0573 S3a twice, R0574 S3b, R0576 S4) ran the shipped-configuration machine with core 3 live and the USB worker's DMA active, in each of which rule L held, the demo ran and the guest saw no fault; none of them hashed. The author's estimate is that the
        Oracle PASSES (a stray DMA write into the machine's RAM would very probably have shown as a visible fault in those runs), but it is an estimate and boot 2 is what decides it. Gate 2 reviews this section (section 19).
DS-5.15 T-WIRE-H AND THE HOST'S SIDE OF THE ORACLE: the host replay (refexport_new / refexport_xd with the script of `[BI]` lines) is the Reference's, untouched: it has no USB. The equivalence "USB-fed record == UART-fed record" is shown by feeding the same descriptor bytes (R0573's recorded reports, R0574's, R0576's) once through the UART body and once through the wire
        and formatting both runs' port records; the board then supplies the real devices' reports. [DS-8.5]


6. NAMING AND DELIVERY OF THE IMAGES
------------------------------------

DS-6.1  Delivery today (G0 2.2) [OBS /home/francesco/aminds-target-images]: one folder per image, `kernel8-rNNNN-<role>/` holding `kernel8-rNNNN-<role>.img`, a `config.txt` (src/hal/rpi4/config.txt with only `kernel=` changed and a one-line Italian comment first) and a `SHA256SUMS`;
        the SD card gets the folder's contents. Built by a script that clones at a commit, builds each image TWICE and requires kernel8.img and the ELF cmp-identical, runs tools/check_rpi4_boot_image.sh, and writes only to a scratch output directory, NEVER the delivery directory
        (build_images_r0575.sh, which this release's script is derived from). The coordinator delivers; the session never writes to /home/francesco/aminds-target-images.
DS-6.2  The images of R0577, from one commit of the P6 tree (T-DELIVER, tests/target/build_images_r0577.sh):
        | folder (sitting)             | kernel                    | name in the banner | options                                               | role |
        | kernel8-r0577-f/             | kernel8-r0577-f.img       | r0577-f            | the default configure, DF0 name Wb13_1.adf           | boot 1's image AND the shipped image's bytes |
        | kernel8-r0577-h/             | kernel8-r0577-h.img       | r0577-h            | H+U (DS-5.1), DF0 name Wb13_Shell_R0573.adf          | boot 2's image; never shipped |
        | (no folder: built and compared only) | -                 | r0575-f            | `-DAMINDS_USB_HOST=OFF`, DF0 name Wb13_1.adf         | T-RP's build: cmp against kernel8-r0575-shipped.img, then discarded (DS-4.2, revision 2, C-9) |
        At the freeze (Gate 5) the delivery adds ONE folder: `kernel8-r0577-shipped/` (the bytes of kernel8-r0577-f.img: "the sitting's image byte for byte", the R0575 precedent), with its config.txt (only `kernel=` changed) and SHA256SUMS. THE
        RP2040 IMAGE IS THE EXISTING FOLDER `kernel8-r0575-shipped/`, unchanged (DS-4.2): no `kernel8-r0577-rp2040/` is made, at Gate 3 or at the freeze (revision 1 named that folder twice, for the T-DELIVER build and for the freeze copy).
        The sitting's `kernel8-r0577-f` and `-h` folders are the sitting's, kept on disk beside them. CLAUDE.md item 1 then names TWO images: the shipped (USB) kernel8-r0577-shipped.img and the RP2040 image kernel8-r0575-shipped.img
        (854bb47b...), with their sha256, and the rollback order of DS-4.5.
DS-6.3  WHY BOOT 1'S IMAGE IS THE SHIPPED BYTES (name r0577-f, DF0 Wb13_1.adf) rather than a Spooky-named build as R0576's: the strongest claim the freeze can make is "what he sat is what ships" (R0575's). Its cost, stated: the card's file named Wb13_1.adf must hold the
        Spooky Town copy for boot 1 (his R0572 and R0575 practice), so his own Workbench 1.3 must be on the card under another name (the sitting plan says so). The H+U image has no such constraint (a research image, named for its diskette), so boot 2 needs no card edit.
        [CONV; Gate 2 may contest it: the alternative is a Spooky-named sitting image and a shipped image that differs from it by the disk-name string, the R0576 form]
DS-6.4  The two images that ship differ from each other ONLY in the four options (the RP2040 image has no USB code, no wire); both have the drives, the menu, the cores and the flip core. [T-RP, T-DEFAULT]
DS-6.5  The images are built on the Pi-builder as every release's, in fresh named directories, the toolchain 15.2.rel1 pinned, SOURCE_DATE_EPOCH fixed; the sha256 of each goes in docs/gate3/images_build.txt and the run sheet. The H+U image's banner carries the build identity
        (the commit, clean) that tools/board_compare.sh checks against refexport_xd/new --version; a dirty build is refused, as for H.


7. EVERY HOST CHECK TO RE-PIN (the list; Gate 3 does the sweep by grep and records each)
------------------------------------------------------------------------------------

The default is no longer F. Every place that builds "the default" and expects the UART image, or pins the default's configure, is re-read. Cited at the base; each with what it needs.
  1  tests/check_cores_default.sh (R0543, amended per release; registered enabled: root CMakeLists.txt:4722, :5722):
       CD1 (the pinned declared patch of the board CMakeLists: the layers, lines 83-150): takes a TWENTIETH layer, R0577's, off first (before R0576's at :99), its pin read from tests/r0542_frozen_view.py's R0577_DECLARED (cut by releases/R0577_USB_Default_Switch/tests/host/recut_declared_r0577.sh from exactly DS-3.8's edit)
           [PROBE response_1: CD1 FAILS on the revision-1 tree, "R0576's declared patch does not reverse-apply (patch -R -F 0)", and so on down the chain];
       CD2 (the matrix, 58 configurations): it does NOT read the `R0568 usb host:` witness and PASSES unchanged on the revision-1 tree [PROBE response_1] (revision 1's "re-derived" was wrong, C-4): NO EDIT; the default switch's rows are T-DEFAULT's (DS-8.1);
       CD3 (the built default): PASSES unchanged on the revision-1 tree (it requires ` smp-cores=on` and the absence of the research tokens; it reads no `usb-` token) [PROBE response_1]: NO EDIT;
       CD7 (the closed world of the CORES default, not of S): PASSES unchanged on the revision-1 tree [PROBE response_1], but the REASONS of its four USB exemptions (:551-560: "OFF by default ... research image until P6") become false text at P6. They are
           re-worded BY NAME, the exemptions kept (the four options are still not terms of the cores default): "a feature of the shipped configuration since P6 (R0577, ADR-0090 A6.1), default computed by S, a dependent of AMINDS_FLIP_CORE through S;
           the cores condition does not read it". S's own closed world is DS-3.9 (T-DEFAULT's S-CW), not CD7. (Own finding, d.)
  2  tests/r0542_frozen_view.py: R0576_DECLARED (:509), its use at :522 and :673 show the form; add R0577_DECLARED and a twentieth layer for src/hal/rpi4/CMakeLists.txt AND for src/hal/rpi4/main.c (revision 2, C-3: revision 1 said main.c needed NO layer
       because the call is under AM_CORES_USB, which the OFF view resolves away; that is true of off_view(), which gives the same text for the base and the probe's main.c, but the DECLARED-PATCH CHAIN is pinned with zero fuzz and the new hunk sits
       next to R0568's own AM_CORES_USB hunk at main.c:2864-2870: check_smp_barrier.sh B11 FAILS on main.c with the call and PASSES with the CMake edit alone [PROBE response_1, both runs]). recut_declared_r0577.sh cuts both files. The view's definition
       of "shipped" is unchanged: it resolves every AM_CORES* conditional OFF.
  3  releases/R0572_External_Drives_Menu/tests/host/check_ext_drives_default.sh (registered r0572_default, enabled: CMakeLists.txt:4443): DF1's fourteen terms (:40) lose "NOT AMINDS_USB_HOST" (thirteen) and its "the declaration is above AMINDS_USB_HOST's" rule (:55-57) is retired; DF2's matrix row `usb-host|OFF` (:106)
       now expects ON and DF2's row `xd-with-usb-host|REFUSED` (:110) becomes `xd-with-usb-host|ON`. DF3 is the banner-order rule (the token after disk-menu=on, before disk=) and PASSES unchanged [PROBE response_1] (revision 1 described DF3 wrongly,
       C-4). Each by name, in a dated note on the script; the frozen record of R0572 is not edited. [PROBE response_1: DF1 and DF2 FAIL on the revision-1 tree, exactly these two rows of DF2]
  4  releases/R0568_USB_Enumeration/tests/host/check_usbh_refusals.sh (r0568_refusals, enabled; 18 rows, PASS on the base, 10 FAIL on the revision-1 tree [PROBE response_1]), each amended BY NAME with its re-spelling:
       T0, T1, T2, T3 (:57 and its siblings): the banner regex expects `... usb-host=on disk=Wb13_1.adf` (and the KBD, PTR, PAD forms); the configurations now also carry the dependents and `ext-drives=on`: T0 types -DAMINDS_USB_KBD=OFF
           -DAMINDS_EXT_DRIVES=OFF (the host alone, drive-less, as at R0568), T1 types -DAMINDS_USB_PTR=OFF -DAMINDS_EXT_DRIVES=OFF, T2 -DAMINDS_USB_PAD=OFF -DAMINDS_EXT_DRIVES=OFF, T3 -DAMINDS_EXT_DRIVES=OFF, so each banner reads as before;
       R7 (:91, "USB_KBD without USB_HOST is refused" on the real file): the host now defaults ON, so the row types -DAMINDS_USB_HOST=OFF -DAMINDS_USB_KBD=ON;
       I7, I8, I9 (R0573-1, R0574-1, R0576-1): the parent is typed OFF (-DAMINDS_USB_HOST=OFF, -DAMINDS_USB_KBD=OFF, -DAMINDS_USB_PTR=OFF respectively), the dependent typed ON: each fires with its own message, unchanged;
       I4 and I4K (:102-106): they change to DS-5.3's condition (fires without the keyboard and with the forced wait; silent for H with the wire); R0568-2's row I2 follows DS-5.2;
       I72 (:110) R0572-1 fires -> the row is retired (the refusal is deleted) and replaced by R0577's rows (DS-8.3).
       The rows that PASS on the revision-1 tree (I1, I2, I3, I5, I6, L6, L6P, L6D) are unchanged.
  5  releases/R0573_USB_Keyboard/tests/host/check_kbd_drain.sh, kbd_elf_checks.py (r0573_drain, enabled): "on EVERY OFF image kbd_input_poll reads UART0_DR" - the OFF references are built by build_off_refs_r0573.sh from the base's default configuration: those references are
       now the RP2040 build (`-DAMINDS_USB_HOST=OFF`), not the default; the check's inputs are re-pointed by name; the candidate is the default build.
  6  The release-local identity scripts: build_identity_r0568.sh, r0573.sh, r0574.sh, r0576.sh (SHIPPED_SHA at :36, I1 at :184), r0575's build_identity_r0575.sh and tid_r0575.sh, build_identity_r0570-r0572.sh: each builds "F" as the default configure and compares it with the shipped sha. They are registered DISABLED
       (CMakeLists.txt:3766, 3802, 4447, 4707, 4715) and run by name; they are frozen history and are NOT run again on a post-P6 tree as written (the default is no longer F). A dated note on each says "superseded for the default by R0577's T-ID"; none is edited. [G0 6]
  7  tests/check_usb_worker.sh (r0568_usb_worker, enabled): no edit; its K rows are chosen by the ELF's banner; on verify's case (no ELF) the fixtures run [PROBE: 23 PASS on the pair and on H+U]. If a K list moved it would be re-cut: none does.
  8  R0563's check_cck_structure.sh (r0563_cck_structure, enabled --verify): its base is "R0572's F Spooky image"; the CANDIDATE is the tree's default F, now the pair. Gate 3 reads the line (SAME STRUCTURE expected by DS-9.1) and records it; the strict base moves only if the pinned base is rebuilt at Gate 3 by the script's own rule (D-A3.8 item 4 (g)).
  9  tools/check_rpi4_boot_image.sh (the .bss bound) and main.c's _Static_asserts (CD4: 5,060,736 and 1,486,096, main.c:268, :276): PASS on the pair and on H+U [PROBE: 43 PASS, 0 FAIL on both; .bss 18,543,872 -> 19,412,224 on the pair].
 10  tests/check_component_observation.sh (:689 the "host" group names sink_event, sink_reset, sink_pointing, kbd_input_poll), check_uart_overrun.sh (1)-(6), check_input_integration.sh:101: source/ELF checks of the UART body: R0573's KB-3.7 said none changes (the loop is inline in kbd_input_poll); Gate 3 re-runs each on the default tree and records.
 11  The tests that build with the options typed and rely on "the RP2040 default": every script of releases/R0573-R0576 tests/{host,target}/ that configures without a typed -DAMINDS_USB_HOST=OFF while expecting the UART path (build_s3a_r0573.sh, build_s3b_r0574.sh, build_s4_r0576.sh, cck_hot_r0574.sh, cck_hot_r0576.sh,
       mutate_usbkbd.sh, mutate_usbptr.sh, mutate_usbpad.sh, build_off_refs_r0573.sh); Gate 3's sweep is `grep -L "AMINDS_USB_HOST=OFF"` over the files that run `cmake -B`, each hit read and either re-spelled (an enabled test) or noted (a frozen script). The list above is the author's grep (98 scripts hold `cmake -B`).
 12  Recipes outside the verify that built "F + a probe" or the research images: R0562's build_*.sh, R0563's, R0564's (the stack scripts), R0546-R0549's: they deny USB through their own terms (CORE0_PROBE etc.) or are history; each is read once and listed in docs/gate3/identity_record.txt.
 13  The state files and CLAUDE.md item 1: the shipped image's name, sha256 and the rollback (DS-4.5, DS-6.2).
 14  The verify's own length: T-DEFAULT adds configure-only rows (seconds each); the builds are run by name, as the identity scripts are.
 REVISION 2 (C-1, C-4): the consumers below were found by running each on a scratch copy of the revision-1 tree (docs/gate2/response_1_probes/); each FAILS there and PASSES on the base. Each is amended BY NAME, in a dated note on the script.
 15  releases/R0542_Denise_Core1_Board/tests/host/check_cores_options.sh (registered, verify: CMakeLists.txt:5535): it compares each image's exact set of `AM_CORES*=1` definitions and banner tokens. Its M (:154), F (:155) and "the default
       Kickstart image" (:156) rows FAIL [PROBE response_1: "48 configurations, FAILURES above"]: F and the default now carry AM_CORES_USB, _KBD, _PTR, _PAD and the `usb-*` and `ext-drives=on` tokens; their rows expect them. The M row
       (-DAMINDS_FLIP_CUT=OFF) is SETTLED BY DS-3.1's eighteenth term: M computes S OFF, so its row is UNCHANGED (C-1 with C-2 (a)). (C-1)
 16  tests/check_smp_barrier.sh (verify, :5481) B11: "R0539's declared hunks do not reverse-apply" for src/hal/rpi4/CMakeLists.txt AND src/hal/rpi4/main.c; R0577's layer for both files (item 2) is what it needs. B12 PASSES [PROBE response_1]
       (the review named B12 too; it is not affected).
 17  tests/check_smp_flip.sh (verify, :5485) F3: "the pre-R0542 view cannot be made" for the board CMakeLists: R0577's layer.
 18  releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh (a) (verify, :5420): R0576's, R0574's, R0573's declared patches no longer reverse-apply to the CMakeLists: R0577's layer, reverse-applied first (for the CMakeLists and
       main.c), so that (a) reads the two files as they were at R0576's freeze, which is what it checks today; Gate 3 confirms that no further exception is needed. Its (g) is DS-8.4's new row on the H+U ELF.
 19  releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh (a) (verify, :5403): "R0576's declared patch does not reverse-apply" to the CMakeLists: R0577's layer.
 20  releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh (verify, :5724): "the unmutated copy fails check_cores_default.sh: ['CD1']": no edit of its own; it follows item 1's CD1 [PROBE response_1, rc 2].
 21  releases/R0559_Lazy_Audio/tests/target/check_audio_loop_split.sh (verify, :5581): its configuration "F" (:276) is the default configure, so it NOW BUILDS THE PAIR (wanted: the guard of R0559's class of failure, a loop split in the
       audio functions, then reads the shipped image). NO EDIT; Gate 3 records LS1-LS4 on the pair in docs/gate3_record.txt (N-1). Not run at Gate 2 (it builds two images).
 22  RUN AND FOUND UNAFFECTED at revision 2 [PROBE response_1]: check_smp_release.sh (all rows; R8 included: the review listed R8 among the failures, it PASSES), check_substrate_probe.sh, check_usbp_refusals.sh, check_kbd_capture_order.sh,
       releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh, releases/R0558_Spooky_Core0/tests/host/check_r0558_structure.sh, releases/R0546_Flip_Core/tests/host/mutate_flip_rules.sh (28 mutants, every one killed). Gate 3 re-runs
       them on the edited tree; the verify on a clean clone is the final word (16.4).


8. THE HOST TESTS OF THIS RELEASE, AND THE MUTANTS
--------------------------------------------------

All in releases/R0577_USB_Default_Switch/tests/host/ (a release's NEW tests go in its own folder: CLAUDE.md "Where things live"); Gate 3 writes them BEFORE the edits that make them pass (tests then code), and the mutants are planted in scratch copies only.
DS-8.1  T-DEFAULT: the configure matrix of DS-3.5 and DS-3.3 in scratch directories outside every work tree, each with its expected rc, its configure witnesses (DS-3.7) and, for the refusals, the message; plus the stale-directory row (a build directory keeps the value it first
        computed: the first configure without the ROM stays OFF). Registered enabled.
        REVISION 2 (C-2, N-4, N-6): the matrix also holds (a) the row S-CW (DS-3.9: the closed world of S, read from the file); (b) a row for each spelling DS-3.5 lists as now carrying USB (-DAMINDS_DISK_MENU=OFF, -DAMINDS_EXT_DRIVES=OFF,
        the default spelled out) with `R0568 usb host: ON`, and its UART form with -DAMINDS_USB_HOST=OFF added (`usb host` absent); (c) the M row (-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF) with the four USB witnesses ABSENT; (d)
        -DAMINDS_USB_KBD=OFF with `R0568 usb host: ON` and `R0572 ext drives: ON`; (e) the stale directory of N-6: a directory configured with -DAMINDS_USB_HOST=OFF and reconfigured with no option keeps `usb host` absent.
DS-8.2  T-ID: every image that must not change is built at the base B (main 68bfb0a5, the Gate 3 base after any rebase) and at R (the P6 tree) and compared kernel8.img and ELF, cmp, by R0566's differential method: the RP2040 image (== B's F, == the delivered file: T-RP),
        H and W (normalised for the 40-hex build id, as ADR-0084 D16.3: the probe already shows identical bytes without git), K, the core-0-probe image, the USB-probe image, the pre-flip image C, the bootstrap default, the no-ROM default; and the images that DO change are
        exactly: the default F and F-with-the-four-typed-ON (the pair), and H+U (new). No ELF without the host option holds a USB symbol. Registered DISABLED, run by name (the identity form).
        REVISION 2 (C-2): the unchanged set also holds the M image (-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF: S's eighteenth term), the base's drive-less UART image as `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` (ADR-0091 A2.3; not R0569's file: 2a, C2-3) and the menu-less UART image as
        `-DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF` (each == B's spelling without -DAMINDS_USB_HOST=OFF); the CHANGED set also holds, by name, `-DAMINDS_EXT_DRIVES=OFF` and `-DAMINDS_DISK_MENU=OFF` (now USB images, DS-3.5): the
        sentence "the images that DO change are exactly ..." is read with them.
DS-8.3  T-HU-REFUSALS: check_usbh_refusals.sh's rows for DS-5.2 and DS-5.3, for the kept refusals, and for the refusals that matter to the new defaults: HOST with the USB probe (R0568-1), with the K instrument (R0568-5), with the core-0 probe without the keyboard (R0568-6), the hash with the flip core ((16)),
        the hash+host without the cores (DS-5.2), the hash+host without the keyboard (DS-5.3), PTR without KBD, PAD without PTR, KBD without HOST (R0573-1..R0576-1 unchanged). Each fires with its own message and exactly one `CMake Error`. [PROBE m_hash_host_only, m_hash_usb_nocores]
        REVISION 2 (C-10): the row W+U (`-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON` with the four USB options) REFUSED by R0568-4's new condition, its message, one `CMake Error`; and the row H + HOST + KBD
        (the keyboard-alone hash image) CONFIGURES (N-12).
DS-8.4  T-HU-ELF: on the H+U ELF: check_usb_worker.sh U1-U12, K1-K8, X1-X3 (expected 23 [PASS]); check_rpi4_boot_image.sh (43); the den scan and check_cores_board_structure.sh run on the H+U ELF where they run on H's today (NOT run at Gate 1: owed, section 16.3; the flip scan applies to ELFs with the flip worker and is not run on H+U, as it is not run on H); and T-DMA-BOX: the fake xHCI of R0568's T-ENUM
        (releases/R0568_USB_Enumeration/tests/host/fake_xhc_u.c) already reports "pa() of an address outside usbh_dma" as a violation (:85-86) and its seam accepts only the one block (:76): the row CITES that assertion on the P6 tree and adds a mutant that programs one address out (MD9). [DS-5.11 (i)]
        REVISION 2 (C-10): T-HU-ELF also runs releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --elf on the H+U ELF, row (g): the functions reachable from core 0's per-line roots (check_cck_structure.sh's SC1 and SC2 list) name
        no usbh_/usb0_/smp_usb function (g_usb_cells excepted, R0573's amendment), usb0_status_field is reached only from ks_on_status (now through the no-flip branch of DS-5.9) and usb0_after_status only from guest_run_kickstart. [PROBE response_1:
        (g) on the Gate 1 probe's H+U ELF (docs/gate1/host_probe, b_hu): "OK 46 functions reachable from the 11 per-line roots; usb0_status_field from ['ks_on_status.lto_priv.0']; usb0_after_status from ['guest_run_kickstart.constprop.0']";
        the same on the pair's ELF (b_default)] This is part (A)'s companion on core 0's side (DS-5.5 covers core 3's).
DS-8.5  T-WIRE-H: R0573's T-WIRE re-run unchanged on the P6 tree, plus the new row of DS-5.6/5.15: the same recorded reports (the keyboard's of R0573, the mouse's and the Competition Pro's of R0574, a standard pad's of R0576's fixtures) through the UART body and through the wire body into the
        bridge and the port, the record sink installed (am_input_record.c), the `[BI]` lines of both runs compared byte for byte, the `[BH]` fold of a fixed script too. Registered enabled.
DS-8.6  T-HU-CAP: tools/board_compare.sh's selftest capture builder gains `[USBH]` lines (and a status line) between `[BI]` lines and the verdict must be unchanged; a `[BI]` line cut by a direct print is DAMAGED, not a divergence (ADR-0070 T6). The tool is not edited if its selftest already passes with the lines (the awk patterns anchor at `^\[BI\] `, `^\[BH\] `).
DS-8.7  T-DELIVER: build_images_r0577.sh on a clone at the Gate 3 commit: the three images built twice (the RP2040 build compared with kernel8-r0575-shipped.img and NOT written as a folder: DS-6.2, C-9), cmp-identical, check_rpi4_boot_image.sh on each, the witnesses (banner tokens, configure lines), the folders' SHA256SUMS; refuses the delivery directory. Run by name.
DS-8.8  T-READ3: the reader's selftest and its injections (section 11), the PC proof of every foreseen failure of the sitting: his rule of 2026-11-25.
DS-8.9  MUTANTS (planted in scratch copies of the files, each must be caught by exactly its named test): MD1 the chain broken (KBD default not following HOST); MD2 a deny term dropped (BOARD_HASH, CORE0_PROBE, USB_PROBE, FLIP_CORE in turn: four mutants) - T-DEFAULT fails on the row of that image; MD3 R0568-2 left as it was - the H+U configure fails (T-HU-REFUSALS);
        MD4 R0568-4 lifted without the keyboard condition - the host-only hash image configures (T-HU-REFUSALS); MD5 R0572-1 kept - the default configure refuses (T-DEFAULT); MD6 the image name wrong in the RP2040 recipe (r0577-f) - T-RP (c) fails with "1 byte"; MD7 the main.c call missing - the H+U image has no ` usb:` field
        (T-HU-ELF reads the symbol usb0_status_field in the ELF); MD8 the call outside AM_CORES_USB - an OFF image gains the symbol (T-ID); MD9 T-DMA-BOX's out-of-block address. The existing U1-U12/K mutants are untouched and re-run.
        REVISION 2: MD2e the term AMINDS_FLIP_CUT dropped (a fifth MD2 mutant) - T-DEFAULT's M row and S-CW fail; MD8's description: the call outside AM_CORES_USB - an OFF image gains the symbol (T-ID), AND the call moved by one line
        inside AM_CORES_USB - check_smp_barrier.sh B11 on R0577's pinned main.c layer fails (the layer is cut from exactly the edit, C-3); MD10 R0568-4's forced-wait term dropped - W+U configures (T-HU-REFUSALS); MD11 the usb0_status_field call
        reached from a per-line root (a call planted in the boundary in a scratch main.c) - check_usbh_structure.sh (g) on the H+U ELF fails; MD12 an AMINDS_* input added to a scratch CMakeLists without classification - S-CW fails.
        And three reader injections that belong with them (T-READ3, DS-11.4): MD-R1 a healthy H+U log with the mount, floor and repeat lines (DS-5.12) read as PASS; MD-R2 the same with the first `key make` moved before the 2,500th field after the
        latest of the three mount lines' first occurrences (DS-5.12; 2b, C3-1) - INVALID ORACLE-COVERAGE; MD-R3 a `.cmp.out` FAIL at a field below the first user line, with the floor lines around it - FAIL PERTURBED, never AFTER-INPUT.


9. RULE L AND CORE 0
--------------------

DS-9.1  The structure of the tick is the property R0563's failure turned on: the strict check of the pair against the RP2040 image reads `check_cck_structure: PASS` (SC1 `enter_one_cck.part.0` SAME STRUCTURE; every SC2 function the same) [PROBE; G0 3.1 measured the same of the pair against r0575-shipped]; H against H+U PASS strict [PROBE, DS-5.8].
        A structure check cannot see a layout (G0 5): the machine now carries three more drive profiles beside core 3's worker, which no image has run, so rule L is read on the board (boot 1). The risk is named P6-1 and moderate: the minimum before the menu opened was -1,888 / -2,066 / -1,965 us on R0573 / R0574 / R0576
        (drive-less USB images) and -1,805 / -1,795 us on the shipped F (drives, UART), against the criterion -5,000 us. [G0 5] The worst figure of the drives family is R0572's sitting, boot 1: -2,375 us over 75 windows (R0572
        gate5_freeze.txt:44; revision 2, N-1: revision 1 cited the selective figures only); the margin to the criterion is then about 2.6 ms. The pair's layout is new (.bss 18,543,872 -> 19,412,224 B); R0559's class of failure (a loop split in the
        audio functions, -28 to -37 ms) is guarded by check_audio_loop_split.sh, which now builds the pair (section 7 item 21). The failure path is defined: FAIL RULE-L, a corrective release, no switch (section 14).
DS-9.2  RULE L IS A CRITERION from the start of the boot to the FIRST `[R0564] menu opened` line, in every 5-second window: lead_min_us >= -5,000, ratio = 100, throttled 0 (R0574's rule as written; the windows after the menu opens are information). In boot 1 the window is Spooky Town with the pair, DF1 present (the card's drives.txt), the three devices attached.
        The H+U boot reads no rule L (a hash image has no presentation pace; R-DM-PROBE-L's rule: rule L is never read on an instrument image). Its status line nevertheless CARRIES `lead_min_us` and `ratio=` (R0572's c2b: `ratio=96 ...
        lead_min_us=-189886`): the reader REMOVES the row RULE-L for boot 2 BY NAME and prints the removal (DS-11.5, C-7); an inherited row that read it would FAIL a healthy hash boot.
DS-9.3  WHERE THE HOST'S EQUIVALENCE RESTS ON THE BOARD'S BODY: T-WIRE is the wire body in kbd_input_poll as the host compiles it; the board's is the same source (R0573's T-DRAIN reads the ELF's instruction forms: one stlr, the ldar) and DS-5.6's equality assumes the board's `kbd_input_poll` is that body. Gate 3 runs check_kbd_drain.sh on the H+U ELF (D1: the wire's cell is referenced; no uart0_getc_nb;
        the forms) as one row of T-HU-ELF.
DS-9.4  THE CORE-0 DRAIN COST (the acceptance's item "core 0's drain cost measured by the core-0 probe"): by his D1 a it is NOT re-measured on the pair: it stays read on the drive-less USB images, 4,341 cycles a line with the keyboard (R0573 boot 2) and 2,517.3 with the mouse and the joystick (R0574 boot 2), against the UART's 3,091.05 (R0562): information, never a criterion
        [OBS; his D1 a]. The acceptance is satisfied on that reading, "by his choice" (D1 a's cost, as put to him). No core-0-probe image is built for the sitting.
DS-9.5  THE ONE BOARD TERM THAT STILL FOLLOWS A RULE-L READING OF A SHIPPED IMAGE: D-A3.8 item 4 (g): the F Spooky image of the sitting becomes the new base of check_cck_structure at the freeze (the "THE BASE MOVES" rule). Boot 1's Spooky Town image IS that image (it is the shipped bytes); Gate 5 moves the base to it (BASE_IMG/BASE_ELF/BASE_COMMIT), as R0572 and R0565 did,
        and records the move. DS-9.5 GOVERNS AFTER THE FREEZE (revision 2, N-7); DS-4.6's strict reading of the pair against the RP2040 image is a Gate 3 reading of this release, not a base.
DS-9.6  THE UART IN BOOT 2 (revision 2, N-9): the hash image's ring is busier than the shipped image's (R0572's c2b: `tx_stalls=3583 tx_max_fill=4096` by t=15s without input) and boot 2 adds the record's idle lines (DS-5.12, about 125 a second)
        and the `[USBH]` lines. The residual of read_s4.py's drain rule (a drain that finds less than 1,024 bytes free in the 4,096-byte ring prints nothing and looks idle, usb_boot.c:1527) is therefore likelier there. It does not reach boot
        2's verdict: boot 2 has no plug event, so its only ring records that are not epst records are the enumeration's, printed in the first seconds; LOG-NOT-DRAINED is decided minutes before the end. Boot 1 (not a hash image: no `[BI]`,
        `[BH]`) has S4's load. The reader prints `tx_stalls` and `tx_max_fill` of each boot's last status line as INFORMATION; Gate 3 reads them on the synthetic logs' grammar only (the board's numbers exist only after the sitting).


10. THE SITTING S3: TWO BOOTS
-----------------------------

All steps on the board are his alone. The sitting is TWO boots, in one visit (his rule "il minimo e l'essenziale"; D1 a); every step of each is mandatory and every question is in the POSITIVE form: an answer is "si" when the thing happened, "no" when it did not, and a "no" is never a double negative. (R0576's q7 was written "NO" to the negative form
"la direzione NON cambia" and a FAIL was recorded from a mistyped answer: the lesson is carried into every question below; the plan, the reader's help text and the run sheet use the positive sentence only.) No question accepts "na": a step not done is an INVALID boot, repeated once.
DS-10.1 THE TWO BOOTS:
        boot 1: kernel8-r0577-f (the shipped bytes), the pair, the Spooky Town demo, F12 with the DF1 tab and a swap by the USB keyboard, the Shell, Caps Lock and its LED, the mouse and the joystick in Workbench and in a game, one unplug of the joystick; log r0577_s3_f.log.
        boot 2: kernel8-r0577-h (H+U), the Shell diskette, a quiet minute, typed text, the mouse, the joystick; the Oracle; log r0577_s3_h.log with the capture's own `.cmp.out`.
        NOT in the sitting: the RP2040 image (D2 a, identical bytes), the core-0 probe (D1 a), the mouse unplug (D3 b), any other pad (D5 a), a second hash boot with a diskette swap (the menu is closed under the Oracle: R-FR-H).
DS-10.2 PREPARATION (the same card for both boots; the plan lists the roles, the Gate 3 run sheet the exact names, as R0576's): /aminds/drives.txt with `external 1` and `df1 <D1.adf>` (ADR-0091; R0572's form; the diskette D1 present on the card); the Spooky Town copy named Wb13_1.adf FOR BOOT 1 ONLY, hence his own Workbench 1.3 under another name for the menu; the Shell
        diskette Wb13_Shell_R0573.adf (sha256 ff2ad815c3a5f2a0aa67ec0accf59d0dcf81f05dcc3c40279714c2598d6d1114, R0573's D4 a) for boot 2's power-on and boot 1's menu; the joystick game (Bubble Bobble.adf, R0574's and R0576's); the swap diskette for DF1 (prova_r0572.adf, R0572's, a DOS diskette); a Spooky Town copy under the sitting's DF0 name.
        The devices as at S2b-S4: the Logitech mouse (wired) in the upper BLUE socket (port 1), the keyboard's receiver in the upper BLACK (port 3), the Competition Pro in the lower BLACK (port 4), the lower BLUE (port 2) FREE (boot 1's unplug step re-plugs there); ALL THREE ATTACHED BEFORE POWER in both boots; the Pico connected and powered as today, nothing attached to it.
DS-10.3 BOOT 1 - THE SHIPPED PAIR (the steps; each mandatory; ~20 minutes): (a) power on with the three devices attached; let Spooky Town run ~30 s untouched (judged by the log: rule L, no question; the question is only "as always"); (b) F12; F2: DF1's tab shows the diskette named in drives.txt; F1; choose the Shell diskette with Up/Down and Enter ("inserting"), then Ctrl-Amiga-Amiga: the machine restarts from the Shell;
        (c) type five lines and Enter after each; Caps Lock, type, Caps Lock again; watch the keyboard's LED; (d) F12; F2; choose the swap diskette with Up/Down and Enter; in the Shell type `dir df1:` and Enter; (e) F12; F1; choose his Workbench 1.3 and Ctrl-Amiga-Amiga: Workbench: move the mouse in the four directions, click left on an icon, hold the right button for the menu bar;
        (f) F12; F1; choose the game and Ctrl-Amiga-Amiga: the game starts; play a minute with the Competition Pro; (g) hold a direction and UNPLUG the Competition Pro: the character stops; re-plug it in the lower BLUE socket: it moves again; (h) WAIT AT LEAST TWO MINUTES UNTOUCHED before powering off (the log drain lags: LOG-NOT-DRAINED, DS-11.4).
        The ORDER is read from the log (R0576's rule): for each choice the menu's line "[R0479] disk change requested: <name>", then the storage load, then "inserted", then a guest reset; and for DF1's swap the R0529 eject/insert lines of R0572.
DS-10.4 BOOT 1's QUESTIONS (q1-q16, each si/no, in the plan's order; revision 2 adds q3 and q5 and renumbers, C-8): q1 the three devices were attached before power; q2 the demo ran as always; q3 every time you pressed F12 the menu opened;
        q4 F2 showed the named diskette; q5 every time you pressed Ctrl-Amiga-Amiga the machine restarted; q6 the Shell appeared with the prompt 1>; q7 with Caps Lock on the text is capital letters and with it off small letters; q8 the keyboard's
        LED followed Caps Lock; q9 `dir df1:` listed the swap diskette's files; q10 the pointer followed the hand in the four directions; q11 the left button selected an icon; q12 the right button opened the menu bar; q13 the game started;
        q14 the Competition Pro moved the character and fired; q15 after the unplug the character stopped; q16 after the re-plug the Competition Pro moved the character again.
        WHAT A "no" IS (revision 2, C-8: revision 1 made q4 "no" INVALID, "the diskette or the order, not the keyboard", so a USB keyboard that could not drive the menu or the reset read INVALID twice and never FAIL; HP2 is a criterion):
          q1 "no": INVALID (NOT-COLD; the precondition, not a defect).
          q3 "no": FAIL MENU-KEYS (F12 by the USB keyboard did not open the menu); the log decides with it: no `[R0564] menu opened` line at all is FAIL MENU-NOT-OPENED from the log alone (R0574's row, inherited, read_s3b.py:590-591), whatever he answers.
          q5 "no": FAIL RESET-KEYS (Ctrl-Amiga-Amiga by the USB keyboard did not reset the guest: the acceptance's "the reset combo resets").
          q6 and q13 "no": INVALID ONLY WHEN q3 and q5 are "si" and the log holds, for that choice, the menu's lines and the guest reset in order with the sheet's diskette name (then it is the diskette or the order: the operator's); otherwise the
            FAIL rows of DS-10.9 (MENU-NOT-OPENED, MENU-NO-CHOICE, RESET-KEYS) decide first.
          q4, q9 "no" with a sane log: FAIL (the pair's drive path by the USB keyboard). q8 "no" with the log's LED requests acknowledged is INFORMATION (R-USB-KBD-LEDDEV, as R0573's table); without the acknowledgment FAIL.
          The rest (q2, q7, q10-q12, q14-q16) "no" with a sane log: FAIL (R0576's table).
        A step he says he skipped makes the boot INVALID by his word (the plan says so); a FAIL of the log for a rule the skipped step does not touch is reported first and stands (R0574's N-5).
DS-10.5 BOOT 2 - H+U, THE ORACLE (~10 minutes; NO Ctrl-Amiga-Amiga and NO F12 in this boot: a reset makes a `[BK]` and stops the comparison, ADR-0070 D4; the menu is closed under the Oracle): the capture is started BEFORE power (R0572's CAPTURE-LATE lesson), the three devices attached before power, the Shell diskette in DF0 by its own name;
        (a) wait ONE MINUTE untouched after the Shell prompt appears (phase Q); (b) type five lines, Enter after each; Caps Lock, type, Caps Lock (phase T); (c) move the mouse in the four directions; click left once and right once (phase M); (d) move the joystick in the four directions and press fire three times (phase J); (e) wait AT LEAST TWO MINUTES untouched, then power off.
        Then he runs, or the coordinator runs for him, `bash tools/board_compare_exit.sh <capture> <ROM> <the DF0 ADF> <the DF1 ADF> > r0577_s3_h.cmp.out` with REFEXPORT_XD and REFEXPORT_NEW of THE IMAGE'S ID (the command goes in the run sheet, with the environment, R0572's lessons: the missing REFEXPORT_NEW was an operator error).
        THE QUIET MINUTE IS QUIET FOR HIM, NOT FOR THE RECORD (revision 2, B-1): with the mouse attached, core 3 publishes the mouse's floor and repeat from its mount on (DS-5.12); the record carries them, the host replays them, and phase Q is
        measured from the latest of the three mount lines' first occurrences to his first key (DS-5.12, DS-5.13 (ii): at least 2,500 fields; 2a, C2-1). The plan says so in one sentence; nothing he does changes.
        TWO WORDS FOR HIM (2a, N2-4, N2-5): step a says "ASPETTA ALMENO UN MINUTO (guarda l'orologio)", as boot 1's step h does (a short minute after a quick Shell boot lands near the bound: INVALID, not FAIL; S2's hash capture ran at
        ratio 85-100), and "non toccare il tavolo". A BUMPED DESK (2b, C3-6: 2a said it makes the boot INVALID; it may not): an optical mouse's drift or a bump MAY make a user-kind `mouse dx/dy` line and end Q there; the boot is INVALID
        ORACLE-COVERAGE ONLY IF the quiet length then falls below 2,500 fields (DS-5.13 (ii)); otherwise nothing changes. The plan tells him: "se urti il tavolo, NON fermarti: continua il foglio fino in fondo e dimmelo con le risposte";
        the reader, not he, decides whether the boot counts.
DS-10.6 BOOT 2's QUESTIONS (h1-h8, each si/no; 2b: h7 split into h7 and h8, N3-4; h2 "at least", N3-7): h1 the three devices were attached before power and the capture was started before power; h2 you waited AT LEAST one minute
        untouched after the prompt appeared; h3 the Shell appeared with the prompt 1>; h4 the lines you typed appeared as you typed them; h5 with Caps Lock on the text is capital letters;
        h6 the pointer followed the hand in the four directions; h7 you moved the joystick in the four directions and pressed fire three times; h8 after the joystick you waited at least two minutes untouched
        before power off. "no" at h1, h2, h3, h7 or h8 is INVALID; the others FAIL with a sane log. Why the split (N3-4): R0574's reader turns a "no" fed to its a12 into PAD-NOT-MOVED and denies the premise "pad_moved", which suppresses
        PAD-NO-CHANGE (read_s3b.py:497, :689-695); a compound h7 "no" given for the wait alone would hide a pad that moved and changed no switch word. Only h7 feeds a12 (DS-11.5); h8's "no" is the INVALID of a step not done (the drain).
DS-10.7 WHAT REPEATS: a boot that does not count (INVALID: DS-10.8's list) is repeated ONCE with the same image and sheet; a second INVALID stops and goes to him with the log. A FAIL of the log is reported FIRST and counts (R0574's N-5): the INVALID of a capture defect yields to every FAIL. The Oracle's DAMAGED (transport) is repeated once; a repeated DAMAGED is a question to him with the numbers.
DS-10.8 INVALID (decided here; the reader prints the cause): no `[USBH] boot start=` line; two banners; the banner lacking ` usb-host=on usb-kbd=on usb-ptr=on usb-pad=on` or lacking ` ext-drives=on` or with another image name (boot 1: r0577-f; boot 2: r0577-h and `board-hash=on`, no ` flip-core=on`); a wrong sha256 (the delivered folder's);
        a late capture (the log does not start at the banner and the initial SD lines); a boot shorter than two minutes without a FATAL; a status line missing or ratio 0 on a line that is not the first of its segment; LOG-NOT-DRAINED; RECV-DROPPED; the devices not attached before power (q1/h1 or the log's cold cross-check); a precondition answer "no" (q6 and q13 under DS-10.4's condition; h3); a step not done (by his word); the card's drives.txt refused or DF1's
        diskette not loaded (R0572's WRONG-CARD, WRONG-DISKETTE); in boot 2: U-IDLE (core 3 not live: DS-5.12), CAPTURE-LATE, ORACLE-REFUSED (EXIT 2), ORACLE-DAMAGED with the coverage of DS-5.13 not met, ORACLE-COVERAGE (DS-5.13's PASS conditions (i)-(iv) not met on an EXIT 0: the quiet
        length under 2,500 fields, a user-kind line not compared, too few user lines of a kind, a `[BK]` before the last user-kind line). Revision 2 (C-8): a missing choice or a missing reset after a choice is NOT on this list when it is a FAIL
        of DS-10.9 (MENU-NO-CHOICE, RESET-KEYS); "a diskette other than the sheet's" (WRONG-DISKETTE) and "a reset before the request" stay INVALID (the operator's order).
DS-10.9 THE VERDICT TABLES, DECIDED HERE BEFORE ANY BOOT (read_s3.py prints them; the sitting plan carries them in Italian):
        | reading | boot | expected | otherwise |
        | rule L, Spooky Town, to `menu opened` | 1 | lead_min_us >= -5,000, ratio 100, throttled 0 in EVERY window | FAIL RULE-L |
        | F12 by the USB keyboard (revision 2, C-8) | 1 | a `[R0564] menu opened` line for every F12 of the sheet (b, d, e, f) and his q3 "si" | FAIL MENU-NOT-OPENED (no such line at all: R0574's row, inherited) / FAIL MENU-KEYS (q3 "no") |
        | the choice by Up/Down and Enter (C-8; anchored by request line at 2a, N2-7) | 1 | EACH STEP BY ITS OWN REQUEST LINE, not by the order of the `menu opened` lines (an extra F12 must not shift the mapping): step b, DF0's `[R0479] disk change requested: <the Shell diskette>` (main.c:3325-3328 with the drives: no `df` tag for unit 0); step d, DF1's `[R0479] df1 disk change requested: prova_r0572.adf` (ks_xd_tag, main.c:1955-1961) and its R0529 eject/insert lines; step e, DF0's request for his Workbench; step f, DF0's request for the game | COUNT-BASED PER DRIVE (2b, C3-5: 2a's "a step's own line absent" made an operator's wrong choice on a healthy board a FAIL): FAIL MENU-NO-CHOICE only when a drive has FEWER request lines than the sheet's choices on that drive (DF0: 3, steps b, e, f; DF1: 1, step d), the missing step not declared skipped (an extra F12 makes no request and changes nothing; was INVALID NO-SWAP in R0574's reader) / INVALID WRONG-DISKETTE when a drive has its count of request lines but a step's own name is absent (a request of that drive names a diskette other than that step's: the operator's choice) |
        | the reset by Ctrl-Amiga-Amiga (C-8, own finding e) | 1 | after each request of steps b, e, f a `MACHINE TIME REWOUND (reset)` line; his q5 "si" | FAIL RESET-KEYS (no reset after a request and q5 "no", or q5 "no" alone) / INVALID ORDER (no reset after the request and q5 "si": a reset before the request, the operator's order; was INVALID NO-RESET-AFTER-SWAP) |
        | DF1's tab and the swap into DF1 | 1 | DF1's name in the log (drives.txt external=1, df1 power-on); F2 showed it (q4); DF1's swap lines (R0529 eject/insert) and `dir df1:` (q9) | FAIL MENU-REFUSED (the swap NOT taken) / FAIL (q4 or q9 "no" with a sane log) |
        | the counters identities IP*, IPX* | 1, 2 | hold on every complete status line | FAIL |
        | TORN | 1, 2 | at most 10 percent of the status lines torn, never three in a row, never the last (TORN-DENSE) | FAIL TORN-DENSE |
        | the receiver's two interfaces | 1, 2 | `padcls` verdict `notjoy` for both, the lines of R0576's RECV_LINE (if1 `app=c:1 len=177/0`, if2 `app=ffff:2 len=20/0`); px_walk = 2 | FAIL RECV-LINE |
        | the Competition Pro | 1, 2 | `rd=named`, no device with vid 0x0738, pd_map 1, pd_rep and pd_chg > 0 after he moves it, pd_lost 0, pd_drop 0, px_mount - px_unmount = 1 at the end (boot 1 after the re-plug: it was unplugged and re-plugged once: mount 2, unmount 1) | FAIL |
        | the keyboard | 1, 2 | kb_present, wr = rd at the end, kb_drop 0, kbd_seq_gaps 0, led requests acknowledged (boot 1) | FAIL |
        | the stack, dead, FATAL, WARNING flip-mbox | 1, 2 | stk <= 4,096; none of the others (a hash image has no flip-mbox line: the WARNING row is read on boot 1 only) | FAIL |
        | the joystick unplug | 1 | pd unmount/mount records and the log's two enumerations of the joystick (the unplug and the re-plug in another socket) | INVALID (step g not in the log) |
        | the pair's drives | 1 | no `WARNING` of R0572's REFUSED_KEPT; `xd: twosel=0 pbon_sel3=0` or the values he left (information) | FAIL KEPT-WARNING |
        | the drain at the end (C-6) | 1, 2 | after the last `[USBH]` ring record that is not an epst record, two status lines with NO `[USBH]` ring record between them (the `[BH]`, `[BI]`, `[BF]` lines of a hash log are not ring records and do not count) | INVALID LOG-NOT-DRAINED |
        | U-IDLE: core 3 live | 2 | `boot start=1`, hub and three devices enumerated, the three mount lines in the record (DS-5.12), kb/pt/pd counters moving, wr = rd | INVALID U-IDLE (unless a FAIL row fires first) |
        | MOUNT-RECORD (B-1; 2a, C2-1) | 2 | the FIRST `key status 1`, the FIRST `pad status 3` and the FIRST `pad status 1` in the record before the first user-kind line, the first `pad status 1` also before the first `mouse btn` line; later `pad status 1` lines are the repeat; the floor and the repeat counted (information) | FAIL MOUNT-RECORD (a mount line absent while the counters show the device mounted; for the mouse: no `pad status 1` before the first `mouse btn`) |
        | the Oracle | 2 | DS-5.13's table: PASS / FAIL PERTURBED / FAIL AFTER-INPUT / DAMAGED / REFUSED / [BK] | per DS-5.13 |
        | the Oracle's coverage (B-1, N-2) | 2 | every user-kind `[BI]` line compared; the quiet length (from the latest of the three mount lines' FIRST occurrences to the first user-kind line; 2a, C2-1) at least 2,500 fields; >= 20 key make/break, 10 pointing lines of a user kind (dx, dy, btn != 0), 2 `joy sw` != 0 lines compared; no `[BK]` before the last user-kind line [CONV, DS-5.13 (ii)'s reasoning; re-based at Gate 3 on the first synthetic run] | INVALID ORACLE-COVERAGE (the boot did not exercise what it must) |
        | his answers | 1, 2 | all `si` | per DS-10.4, DS-10.6 |
        S3 VERDICT PASS = both boots valid, every row above met, every answer `si` (or the information rows noted). S3 FAIL = any FAIL row or any "no" that is a FAIL; the shipped image is NOT switched and the release returns to Gate 3 as a corrective release, rule 4 of the protocol. Anything INVALID repeats that boot once.
DS-10.10 WHAT THE SITTING DOES NOT PROVE, stated so that the freeze does not claim it: the RP2040 image on the board (identical bytes, R0575's sitting); the core-0 drain cost on the pair (D1 a); a mouse unplug (R-USB-PTR-UNPLUG-BOARD, D3 b); any pad but the Competition Pro, and the receiver's interfaces classified as before (R-USB-PAD-REAL, -IDENT: D5 a);
        the keyboard's unplug on the pair (R0573's two records on the drive-less image; the code is the K range, identical); "Pang" (the Roadmap's example, not a requirement).


11. THE READER: DERIVED FROM read_s4.py
----------------------------------------

DS-11.1 releases/R0577_USB_Default_Switch/tests/target/read_s3.py, `S3 VERDICT`. As read_s4.py loads R0574's read_s3b.py by path as a PRIVATE instance (not edited, not copied), read_s3.py loads read_s4.py by path as a private instance and reads boot 1 with read_boot(); it adds R0572's drive rows (loaded by path from read_sitting_r0572.py: the [XD] lines, the DF1 power-on, the swap lines,
        KEPT-WARNING) and, for boot 2, the hash rows and the Oracle row of DS-5.13. The exit codes: 0 PASS, 1 FAIL, 2 unreadable, 3 INVALID, 4 usage, as read_s4.py's. It is written by Gate 3 AFTER this table and tested by --selftest and its injections (DS-8.8). [CONV]
DS-11.2 THE RULES IT CARRIES, each with the lesson that gave it (the names are the code's):
        (1) RATES FROM ratio=, NOT t= (R0574's N-5): t= on a status line is the guest's (machine) time; ratio= is (guest ms / real ms) x 100 over the window that ENDS at that line; every interval used by a rule (IP7b, IP8, IP10b, the drain's lag) is the TRUE interval, the sum of (t(k) - t(k-1)) x 100 / ratio(k) over the lines, never t(L2) - t(L1); a ratio of 0 or none, or a step of t= other than the period inside a segment, makes the pair NOT judged (counted, printed as information);
        (2) THE DRAIN LAG, LOG-NOT-DRAINED (R0576's blind review S4): core 0 prints core 3's ring records only after each status line, at most 16 records and 512 bytes a call; a boot is drained iff after the last `[USBH]` RING RECORD that is not
            an epst record the log holds TWO status lines with NO `[USBH]` RING RECORD between them (revision 2, C-6: revision 1 said "no record of any kind", which in a hash log, where `[BH]`, `[BI]` and `[BF]` lines, "the record" of ADR-0070, stream
            between every pair of status lines, would never find an idle drain and would make a healthy boot 2 INVALID; the ring records are exactly read_s4.py's RING names, read_s4.py:301-302, and its drain_idle already counts only them,
            :317-333: the text now says what the code does); otherwise INVALID LOG-NOT-DRAINED, which takes precedence over RECV-NOT-REPLUGGED-like rows and over exactly the FAIL instances whose shape undrained records can make (printed
            "NOT-JUDGED <row> (LOG-NOT-DRAINED)"); the plan's two untouched minutes before power-off make it idle; boot 2's residual is DS-9.6;
        (3) THE CUT LAST LINE (R0576 BLOCKER-2): a last line with no line end is DROPPED before every rule and printed as information ("THE CAPTURE WAS CUT MID-LINE"), except a USB record cut mid-way (a fragment that may still become a record other than epst: INVALID LOG-NOT-DRAINED); one numbering of the lines (the characters str.splitlines() splits on are replaced by '?');
        (4) TORN-DENSE (R-S3B-READER-TORN; R0576's rule, carried and tested here, which CLOSES the row): a status line is torn when its kb/pt/pd/px snapshot is absent (` kb: - pt: - pd: - px: -`) or a token does not parse; FAIL TORN-DENSE if more than 10 percent of the lines are torn, or three or more consecutive, or the last; the count is always printed; in the H+U log the same rule reads the H status line's usb field;
        (5) FAILs ARE REPORTED BEFORE INVALIDs (R0574's N-5): the order is (1) the INVALIDs of the capture itself (two banners, late capture, wrong image, wrong sha, no USB boot line), (2) EVERY FAIL the log shows, except those held NOT-JUDGED
            by LOG-NOT-DRAINED or RECV-DROPPED and those whose premise his answers or the cold-plug cross-check deny, (2b) INVALID LOG-NOT-DRAINED then RECV-DROPPED, (3) INVALID of the precondition or the order, (4) his FAIL answers;
            the capture INVALIDs STATUS-GAP and STATUS-RATIO yield to any FAIL; a FAIL for a rule that a skipped step does not touch stands.
            BOOT 2's PLACES (revision 2, C-7): in (2), the Oracle's FAIL PERTURBED and FAIL AFTER-INPUT, a `.cmp.out` with no EXIT line (FAIL, R0542's rule), FAIL MOUNT-RECORD, and every inherited FAIL row DS-11.5 applies to boot 2; in (3), in this
            order: NOT-COLD (h1 or the log's cold cross-check), U-IDLE, ORACLE-REFUSED (EXIT 2), ORACLE-DAMAGED (EXIT 3 with the coverage not met), ORACLE-COVERAGE, a step he declares skipped; in (4), h4-h6 (h7 and h8 are INVALIDs of (3)). A DAMAGED whose compared part meets
            the coverage is not an INVALID: the part compared PASSES (DS-5.13).
        (6) EVERY ANSWER si OR no (no "na"), each question in the positive sentence; the reader's usage text and `--selftest` print the same sentences as the plan and the run sheet (a test compares them: T-QTEXT), so that a sentence cannot drift between the sheet and the reader; a negative-form sentence in either is a test failure;
        (7) THE RULES TIED TO STEPS THIS SHEET DOES NOT HAVE are removed BY NAME and the removal printed: R0576's steps d (typing while a direction is held), f (the receiver's re-plug) and its rows RECV-NOT-REPLUGGED and the two-enumeration count of the receiver (px_walk is 2, not 4); R0574's mouse-unplug row stays NOT-REACHED (D3 b). The Competition Pro's unplug/re-plug (step g) is R0576's step e: its rows are kept;
            Revision 2 (C-8): R0574's INVALIDs NO-SWAP (when a `menu opened` line exists) and NO-RESET-AFTER-SWAP are RECLASSIFIED for boot 1 by name, as DS-10.9 says (FAIL MENU-NO-CHOICE; FAIL RESET-KEYS or INVALID ORDER by q5); the
            reclassification is printed. Boot 2's removals are DS-11.5's list.
        (8) THE ORACLE ROW (boot 2): the reader calls tools/board_compare_exit.sh's output (the `.cmp.out` file with its EXIT line; a boot whose output has no EXIT line is a FAIL, never a guess: R0542's rule) and applies DS-5.13, printing
            the phase split (revision 2, B-1): the USER KINDS and IDLE KINDS of DS-5.12; Q from the first field to the first user-kind line; T, M, J each from the first user-kind line of its family; the quiet length from the latest of the three mount lines' first occurrences (DS-5.12; 2b, C3-1); the
            number of compared lines of each user kind; the idle lines' counts (the mount lines, the floor, the repeat) as information; and `[BF]: k equal, u not compared`;
        (9) the image identity: sha256 of the booted kernel and config.txt against the delivered folders' pins (--img, --cfg), as read_s4.py.
DS-11.3 WHAT IT LOADS: R0574's read_s3b.py (rows IP1-IP10b, the cold-plug cross-check, rule L, swaps, resets, the dump identity), R0576's rdesc_check.py (the selection model, for the receiver's padcls lines), R0572's read_sitting_r0572.py (the drives' rows). Each as a private module, none edited. The one amended R0574 row (IP7's first inequality replaced by IPX3 under the pad option) is inherited through read_s4.py.
DS-11.4 INJECTIONS (the PC proof, T-READ3): every foreseen failure of the sitting injected into a synthetic healthy log and shown distinguishable: a late capture; two banners; a missing hash tag; the menu refused for DF1; a swap without its reset; the Oracle's five outcomes (PASS, PERTURBED, AFTER-INPUT (2a, N2-6: revision 1's INPUT-PATH), DAMAGED, REFUSED) as fixture `.cmp.out` files; a U-IDLE log (core 3 idle in the hash boot); a torn run of three; a cut last line; an undrained log; a "na" answer; a negative-form question text; and the 93 + 106 injections of read_s4.py's own selftest that still apply. [CONV]
        REVISION 2 (B-1, C-6, C-7, C-8): (a) the synthetic HEALTHY boot-2 log carries the three mount lines, the mouse's floor (`mouse btn 0` at about 8 ms, i.e. two or three a field) and repeat (`pad status 1` at about 1 s) from the mouse's
        mount on, its first user-kind line 3,000 fields after the latest of the three mount lines' first occurrences (DS-5.12; 2b, C3-1), and reads PASS (MD-R1); with the first `key make` moved to 2,000 fields after it: INVALID ORACLE-COVERAGE (MD-R2); a `.cmp.out` FAIL below the first user
        line: FAIL PERTURBED (MD-R3), above it: FAIL AFTER-INPUT; a mount line removed while the counters show the device mounted: FAIL MOUNT-RECORD; (b) a DRAINED H+U log with `[BH]`/`[BI]`/`[BF]` lines between every pair of status lines
        reads idle, and the same with one `[USBH] dev` record after the last status line reads LOG-NOT-DRAINED (C-6); (c) EVERY synthetic healthy log of both boots is DRAIN-FAITHFUL: its ring records are re-flowed through the 16-record,
        512-byte drain after each status line, never emitted at event time (R0576 blind_review_s4 BLOCKER-1: inject_s4.py:163 emitted them at event time); (d) the healthy boot-2 log is built from a REAL H status line (R0572's c2b form) with
        the ` usb:` field spliced where the probe's main.c prints it in H+U (:2870-2872 of the scratch copy, after vs_status() at :2869) (after ` vs: off`, before ` aw:`) (C-7); and an H status line with `lead_min_us=-189886` reads no RULE-L row in boot 2 (C-7); (e) boot 1: no `menu opened` line: FAIL
        MENU-NOT-OPENED; `menu opened` and no request: FAIL MENU-NO-CHOICE; a request and no reset with q5 "no": FAIL RESET-KEYS, with q5 "si": INVALID ORDER; q3 "no": FAIL MENU-KEYS (C-8); step b's DF0 request naming his Workbench instead of the Shell diskette (three DF0 requests in all): INVALID
        WRONG-DISKETTE, not FAIL; two DF0 requests in all: FAIL MENU-NO-CHOICE (2b, C3-5).
        REVISION 2a (C2-1): (f) two injections on the mouse's mount line: (f1) the healthy boot-2 log with the repeat's `pad status 1` lines running up to the first user-kind line reads PASS, its quiet length measured from the FIRST
        `pad status 1` (a reader that took the last occurrence would read INVALID ORACLE-COVERAGE: the injection pins the definition); (f2) the first `pad status 1` removed (the repeats kept) while the counters show the mouse mounted reads
        FAIL MOUNT-RECORD. The synthetic log and the reader must not share a reading: (f1)'s expected quiet length is written as a number in the test, derived by hand from the injected fields.
DS-11.5 THE ROWS THAT READ BOOT 2, AND THE ROWS REMOVED THERE, BY NAME (revision 2, C-7; completed at 2a, C2-4: the names are read_s3b.py's, read_s4.py's and read_sitting_r0572.py's, every row name the three loaded modules can raise). R0574's read_boot(path, 2, ...) cannot read H+U (its boot 2 is the core-0-probe image: it requires
        `core0-probe=on`, read_s3b.py:418-419), so read_s3.py reads boot 2 through the private instance's boot-1 path and REMOVES, BY NAME, printing each removal with its reason:
          RULE-L (R-DM-PROBE-L: never on an instrument image; the H status line carries `lead_min_us` and `ratio=`, DS-9.2); MENU-NOT-OPENED, NO-SWAP, NO-SWAP-WB, NO-SWAP-GAME, SWAP-NOT-LOADED, SWAP-NOT-INSERTED, SWAP-REFUSED,
          NO-RESET-AFTER-SWAP, R0574's MENU-LOAD WRONG-DISKETTE (read_s3b.py:730, in the swap block, which boot 2 does not run; 2b, C3-4) and NO-GAME (no menu, no swap, no reset in boot 2: DS-10.5); FLIP-MBOX (no flip core); R0572's KEPT-WARNING and its swap rows (no swap); CPRO-NOT-REPLUGGED and the "two enumerations of the joystick"
          count (no unplug in boot 2: px_mount - px_unmount = 1 with mount 1, and PAD-NOT-ATTACHED's need is 1, not 2); RECV-NOT-REPLUGGED (removed already, DS-11.2 (7)); the mapped R0574/R0576 ANSWER-* rows (boot 2's answers are h1-h8).
          From R0572's read_sitting_r0572.py (2a, C2-4): COPY-CARD-ERROR (a swap's load into DF1; no swap in boot 2); MENU-REFUSED (DF1's request NOT taken; no menu in boot 2); its own Oracle rows COMPARE-FAIL, COMPARE-REFUSED and
          CAPTURE-DAMAGED (boot 2's Oracle row is DS-5.13's, which reads the same `.cmp.out` with the phase split: two readers of one EXIT line must not both decide); its RULE-L, MENU-NOT-OPENED and KEPT-WARNING (as above).
        KEPT for boot 2 (each as for boot 1): the capture rows (REBOOTED, CAPTURE-LATE, WRONG-IMAGE with boot 2's banner rule of DS-10.8, WRONG-SHA, NO-USB-BOOT, BOOT-NOT-COMPLETED, STATUS-GAP, STATUS-RATIO, NO-SNAPSHOT); the keyboard's (NOT-PRESENT,
          KB-PROT, KB-SHORT); the mouse's (MOUSE-NOT-ATTACHED, MOUSE-NOT-MOVED, PTR-NO-REPORT, PTR-PROT, PTR-SHORT, DEAD-PTR); the Competition Pro's (NAMED-NOT-TAKEN, NAMED-RDESC, PAD-NOT-ATTACHED with need 1, PAD-NOT-MOVED, PAD-NO-REPORT,
          PAD-NO-CHANGE, PAD-UNSUP, PD-MAP, NO-PAD-ENUM, PD-LOST); the machine's (STACK, DEAD, FATAL, ORPHAN, DUMP); the identities (R0573's I2, I3, I5 through R0574's identities(), IP1-IP10b with IPX3 for IP7's first inequality, IPX1-IPX5); the receiver's (RECV-LINE, RECV-IDENTITY,
          RECV-RECORDS, RECV-DROPPED, PADCLS-COUNT, PADCLS-DT, PADCLS-FORMAT, PADCLS-NO-DUMP, PADCLS-PRED, PX-WALK, PX-VERDICTS, PX-MOUNT, PX-RID, NO-PX); TORN-DENSE (reading the usb field of the H line); LOG-NOT-DRAINED (DS-11.2 (2)); NOT-COLD
          with h1.
          Completed at 2a (C2-4), from read_s3b.py: USB-START (FAIL, `[USBH] boot start=` not 1, read_s3b.py:444: core 3's bring-up failed; it precedes U-IDLE, which it makes moot); NO-REPORT (FAIL, kb_rep 0, :474: he types in step b, so a keyboard
          that never reported is a defect); NOTE-PTT and NOTE-PTSTAGE (FAIL, the pad table absent or rejected, the stage guard fired, :534-536: independent of the steps); HP2 (FAIL, a dev record with vid 0x0738, :581: the same Competition Pro is
          attached in boot 2, and an identity switch is a FAIL of P5 whatever the image). From read_sitting_r0572.py: SD-ERROR (INVALID, a card operation refused before the machine ran); WRONG-CARD (INVALID, the `[XD] drives.txt` line is not
          boot 2's, `external=1 profile=a500_pal_df1`: the reader is called in its boot-4 form, H with DF1); its WRONG-DISKETTE forms of the power-on (the banner's disk=, the DF0 insert, DF1's power-on line and the `[BM]` df1 medium_id: :67,
          :85, :92, :96), together with R0574's POWER-ON WRONG-DISKETTE (read_s3b.py:426, the banner's disk= against the sheet's DF0, on the head path boot 2 runs), one instance printed: KEPT, keyed by module and line (2b, C3-4: 2a named "WRONG-DISKETTE" both REMOVED and KEPT; T-READ3's row for the name is the kept power-on injection), as distinct from R0574's menu-load form (:730) removed above; its CAPTURE-LATE, BOOT-NOT-COMPLETED and WRONG-IMAGE are the same rows as R0574's (one instance each is printed).
          THE ANSWERS THAT FEED R0574's TWO STEP ROWS (2a, C2-4; made exact at 2b, N3-3, N3-4; read_s3b.py:676-680 read a11/a12, and a "no" there both returns its INVALID BEFORE the answer FAILs (:780-797) and denies a premise,
          "mouse" or "pad_moved", which suppresses PTR-NO-REPORT or PAD-NO-CHANGE (:484-497, :689-695)):
            a11 (MOUSE-NOT-MOVED) is "no" ONLY on his DECLARED SKIP of step c; h6 is NEVER fed to a11. h6 "no" without that declaration is DS-10.6's FAIL (ANSWER h6), and a broken mouse with h6 "no" reads FAIL (PTR-NO-REPORT from the
              log, or the answer's FAIL), never INVALID. Precedence: a log FAIL first; then, with no log FAIL, his h6 "no" as a FAIL; INVALID MOUSE-NOT-MOVED only by his declared skip.
            a12 (PAD-NOT-MOVED) is "no" ONLY on h7 "no" (the joystick step itself) or his declared skip of step d; h8 (the wait) is never fed to a12. h7 "si" with pd_chg 0 is FAIL PAD-NO-CHANGE.
          NOT RAISED on the boot-1 path, named so that the list is closed: R0574's P-image rows (NOT-MOUNTED and the pre-init stall information, read_s3b.py:698-705, its `boot == 2` branch; their subject is covered by NOT-PRESENT and U-IDLE);
          the swap block's USAGE INVALID (:739, "the reader needs --wb-disk and --game-disk"): the swap block is not run on boot 2 (its rows are removed above); the hypotheses (HP1, HP3-HP10 of R0574 and R0576: information, R0577 prints its own
          HP1-HP8); the labels PASS, CONFIRMED, REFUTED, NOT-REACHED, INFORMATION, INCOMPLETE (not rows).
          ADDED for boot 2: U-IDLE, MOUNT-RECORD, the Oracle row and its coverage (DS-5.12, DS-5.13).
        Gate 3 writes the list into read_s3.py as a table the reader prints, and T-READ3 has a row per removed name (an H+U log that would trip it reads no such row) and per kept name (its injection still fires on boot 2).


12. ACCEPTANCE AT-1..AT-9
-------------------------

AT-1  The default configure of the shipped configuration builds the pair (the four USB options and the drives ON) and every configuration of DS-3.5 computes as stated, with the exact refusals (T-DEFAULT, T-HU-REFUSALS).
      Revision 2 (C-2): including S-CW (DS-3.9: every AMINDS_* input a term of S or a named exemption), the M row (S's eighteenth term) and the rows of the spellings that now carry USB (DS-3.5).
AT-2  The RP2040 image (`-DAMINDS_USB_HOST=OFF`, name r0575-f) is byte-identical to kernel8-r0575-shipped.img, sha256 854bb47b... (T-RP). If it is not, the release stops and the question returns to him with the numbers (his D2 a).
AT-3  Every image the default switch must not change is byte-identical to the base's (T-ID): H and W (build id normalised), K, the core-0-probe image, the USB-probe image, the pre-flip image C, the bootstrap default; and no ELF without the host option holds a USB symbol.
      Revision 2 (C-2): the unchanged set includes the M image, `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` (the base's drive-less UART image, ADR-0091 A2.3; 2a, C2-3) and `-DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF`; the changed set names
      `-DAMINDS_EXT_DRIVES=OFF` and `-DAMINDS_DISK_MENU=OFF` (now USB images).
AT-4  The pair and H+U build, each twice cmp-identical; check_usb_worker.sh (23 [PASS]), check_rpi4_boot_image.sh (43) pass on both; the strict structure checks read PASS (pair against the RP2040 image; H against H+U); T-DMA-BOX, T-WIRE, T-WIRE-H, T-HU-CAP pass (T-HU-ELF).
      Revision 2 (C-10): check_usbh_structure.sh (g) passes on the H+U ELF; W+U is refused (T-HU-REFUSALS).
AT-5  The reader's selftest and every injection of DS-11.4 are classified as declared; the sentences of the questions are equal in the reader, the plan and the run sheet and all in the positive form (T-READ3, T-QTEXT).
AT-6  THE SITTING S3 reads PASS (DS-10.9) on both boots, each valid: the pair's rule L, the menu and a swap into DF1 by the USB keyboard, the keyboard, the mouse and the joystick on the shipped image, the joystick's unplug; and the board Oracle PASSES on H+U's Workbench 1.3 board-hash form with typed input (DS-5.13), HK10 read.
      Revision 2 (C-8): "the menu by the USB keyboard" includes the menu opened at every F12 (q3; MENU-NOT-OPENED), a choice made by Up/Down and Enter (MENU-NO-CHOICE) and the guest reset at every Ctrl-Amiga-Amiga (q5; RESET-KEYS): each has a
      FAIL path, none only an INVALID one.
AT-7  THE ACCEPTANCE OF THE ROADMAP v2.4:439-446, item by item (G0 4), each with its evidence: keyboard types in Workbench 1.3 - boot 1 and 2; Caps Lock locks and the LED follows - boot 1 q7, q8; the reset combo resets - boot 1 q5 and RESET-KEYS (revision 2); F12 opens the menu and a swap is made - boot 1 q3, q4, q9 and MENU-NOT-OPENED, MENU-NO-CHOICE; the mouse - boot 1; a joystick in a title that reads it - boot 1; unplugging a device releases its keys - the Competition Pro, boot 1 (the keyboard: R0573's two records; the mouse: R-USB-PTR-UNPLUG-BOARD stays open, D3 b);
      every standard HID joystick - the PC proof, the board has the Competition Pro and the receiver (R-USB-PAD-REAL, -IDENT decided at the freeze, D5 a); the board Oracle - boot 2; rule L - boot 1; core 0's drain cost - R0573 and R0574 (D1 a); the RP2040 image still builds, the rollback - AT-2; the milestone's "default images byte-identical until P6" ENDS here and is re-pinned (AT-3, section 7).
AT-8  The images are built twice and delivered as DS-6.2 says (T-DELIVER): ONE new folder at the freeze, kernel8-r0577-shipped/, with its SHA256SUMS; the RP2040 image is the existing folder kernel8-r0575-shipped/, unchanged (revision 2, C-9);
      CLAUDE.md item 1 and the state files name the shipped image (kernel8-r0577-shipped.img) and the RP2040 image (kernel8-r0575-shipped.img, 854bb47b...) with their sha256 and the rollback order of DS-4.5.
AT-9  The register: R-USB-PTR-UNPLUG-BOARD stays OPEN; R-MMU-LOWPERI stays registered (his D4 a); R-XD-USBXD and R-USB-HASHUSB close if boot 1 and boot 2 read; R-S3B-READER-TORN closes at the reader's selftest (DS-11.2 (4)); R-USB-PAD-REAL and R-USB-PAD-IDENT are put to him at the freeze with every result in front of him (D5 a).


13. THE HYPOTHESES HP1-HP8
--------------------------

Each is read at the sitting and comes out CONFIRMED, REFUTED or NOT-REACHED; none decides the verdict by itself except where the table says so.
HP1  The pair runs Spooky Town with rule L >= -5,000 us in every window to `menu opened` (expected near the USB images' -1.9..-2.1 ms; the shipped F's -1.8 ms plus the pair's added drive profiles and core 3). [boot 1; criterion]
HP2  The USB keyboard drives the F12 menu's F1/F2 tabs and a swap into DF1 (the host map of the menu with the wire: never read with drives). [boot 1; criterion]
     Revision 2 (C-8): REFUTED by FAIL MENU-NOT-OPENED, MENU-KEYS, MENU-NO-CHOICE or RESET-KEYS (DS-10.9), each a FAIL, never an INVALID.
HP3  (HK10) A live core 3 does not perturb the board hash: the Oracle PASSES on H+U. [boot 2; criterion]
HP4  The `[BI]` records of a typed, mouse and joystick run through the wire replay on the host to the same fields. [boot 2; part of HP3's row, read by phase] Revision 2 (C-5): HP4 is CONFIRMED by a PASS; a FAIL AFTER-INPUT leaves HP3 and HP4
     both NOT CONFIRMED (DS-5.11's three causes are not separated by this boot: the input path; a perturbation coupled to the keyboard's or the mouse's report traffic; a rare or late-showing perturbation of what Q already contains, core 3's
     presence and traffic and the pad's report DMA; 2b, C3-2); a FAIL PERTURBED refutes HP3 first (DS-5.13).
HP5  Core 3 is live in the hash image: the notify, BAR0, the hub, three devices, the counters. [boot 2; precondition U-IDLE]
HP6  The Competition Pro unplug and re-plug into another socket releases and restores the direction on the shipped image. [boot 1; criterion]
HP7  The receiver's two interfaces are classified `notjoy` as at S4 on the pair. [boot 1, 2; criterion]
HP8  Information only: px_dt_max, stk, the status field's usb counters in the hash image, the drives' `xd:` counters.


14. FAILURE MODES AND THE ROLLBACK
----------------------------------

| failure | seen as | the response | the shipped image |
| rule L fails on the pair (the structure is the same, the layout is not read) | FAIL RULE-L | a corrective release | not switched; rollback = the RP2040 image (r0575's bytes) |
| the pair does not boot, or a DF1 tab or swap misbehaves by the USB keyboard | FAIL / INVALID order | corrective release; kernel8-r0576-f (the USB image without drives) stays on disk as the working USB image | not switched |
| H+U does not build | Gate 3 stops | design change back to Gate 2; the coordinator informs him | not switched |
| the Oracle FAILS PERTURBED (core 3 or its DMA changes the machine) | FAIL | corrective release; or his decision to read the Oracle on the RP2040 hash image and record the USB path as host-only (DS-5.13): HIS call then | not switched until decided |
| the Oracle FAILS AFTER-INPUT (revision 2, C-5: was INPUT-PATH) | FAIL | corrective release; it must separate the input path from a perturbation coupled to report traffic (DS-5.11), which this boot cannot; his decision to read the Oracle on the RP2040 hash image records HK10 as NOT READ, never cleared (DS-5.13) | not switched |
| the USB keyboard does not open the menu, choose in it, or reset the guest (revision 2, C-8) | FAIL MENU-NOT-OPENED / MENU-KEYS / MENU-NO-CHOICE / RESET-KEYS | corrective release | not switched |
| NEITHER Oracle FAIL row clears core 3 (C-5) | - | R-HU-DMA stays open with the failing log | - |
| core 3 not live in the hash boot | INVALID U-IDLE | repeated once; a second time goes to him | - |
| a USB fault leaves him without a keyboard on the shipped image | (field) | the delivered RP2040 image boots with the Pico (never reflashed) | the rollback image |
| a hot-plug fault, a device not enumerated, a hub fault | core 3 halts alone, the machine runs, only input is lost (Roadmap v2.4:412); R-USB-KBD-STALL, R-USB-REINIT | information | - |
| a build error on a post-P6 tree in a recipe that relied on "default = UART" | the sweep (section 7, 11) | re-spell the recipe | - |
THE ROLLBACK is the RP2040 image, the existing folder kernel8-r0575-shipped/ (revision 2, C-9: no new folder carries these bytes), then kernel8-r0572-shipped; nothing is removed (his R-USB-RP2040-OUT).


15. THE REGISTER (rows due or touched at P6)
--------------------------------------------

R-XD-USBXD (owner P6): CLOSES when boot 1 reads the pair (ADR-0086 A6). R-USB-HASHUSB (new at R0573): CLOSES when boot 2 reads (ADR-0090 A6). R-S3B-READER-TORN: CLOSES at the reader's rule (DS-11.2 (4)). R-USB-KBD-STALL (owner P6): read by the reader (a `polls` stall with a key held): no action unless seen.
R-USB-PTR-UNPLUG-BOARD: stays OPEN (his D3 b). R-MMU-LOWPERI: stays registered (his D4 a); owner stays "the first release that uses another peripheral below 0xFE000000" (P6 uses none). R-USB-PAD-REAL, R-USB-PAD-IDENT: decided at P6's freeze (his D5 a); R-USB-OTHERPAD closes with them. R-USB-RP2040-OUT: HELD.
NEW rows this text opens (revision 2, C-9: R-RP-NAME of revision 1 is REPLACED by R-RP-IMAGE): R-RP-IMAGE (the RP2040 image is the file kernel8-r0575-shipped.img, delivered unchanged in its own folder, its bytes given no new name (2a, N2-3);
trigger: the first release whose tree no longer rebuilds those bytes (T-RP (c) fails); that release delivers a NEW RP2040 image under its own name, reads its structure strict against r0575-shipped's ELF, and puts D2 a's boot
question to him with the numbers); R-HU-UART (the H+U capture's bytes lost on the serial line: DAMAGED; repeated once; trigger: a second DAMAGED; DS-9.6 says why the ring is busier in boot 2); R-HU-DMA (the residue DS-5.11 (i) and (ii): read
only by boot 2, one sample; trigger: an Oracle FAIL of either kind, PERTURBED or AFTER-INPUT, C-5; after a PASS it stays a WATCH, N-10).
Stay as opened, no P6 action: R-USB-PAD-MULTICOLL, -MULTIPKT, -DPAD, -LONG, -TOORID, -POOLFULL, R-USB-TWOPLAYER, R-USB-LSFS-SPEED, R-USB-KBD-MULTI, -DROP, -LOCKRESET, -RANGE, R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET, R-USBP-FWEVID, R-USBP-RCRESET, R-KBD-SOTA, R-PRES-CORE3, G-GIC, R-SMP-ASYNC, R-DM-FWHASH, R-DM-JOY, R-DM-PROBE-L (binds: rule L never on a probe image).


16. GATE 3'S ORDER OF WORK, AND THE READINGS IT OWES
-----------------------------------------------------

16.1 Tests first (T-DEFAULT, T-ID, T-HU-REFUSALS, T-HU-ELF, T-WIRE-H, T-HU-CAP, T-RP, T-READ3 skeletons) failing on the base; then the edits of section 2 (CMakeLists.txt, the one call of main.c); then the re-pins of section 7; then the images (T-DELIVER); then the reader and the run sheet (names and sha256 from the built images).
16.2 The declared patch is cut by recut_declared_r0577.sh from exactly the edit, the pin written into R0577_DECLARED, CD1 and the frozen view re-run.
16.3 Readings it owes, written in docs/gate3_record.txt (revision 2 adds: check_audio_loop_split.sh's LS1-LS4 on the pair, N-1; check_usbh_structure.sh (g) on the H+U ELF, C-10; S-CW's line, C-2; the re-run of section 7 items 15-22; and the
     T-READ3 rows of DS-11.4 (a)-(e)): the strict structure checks (pair vs RP2040; H vs H+U; the verify's --verify line); T-ID's matrix; T-RP's cmp; the sweep of section 7 (each hit read); the H+U ELF checks; T-DMA-BOX; the images' sha256 (built twice); the one-byte fact of DS-4.2 re-run on the Gate 3 tree.
16.4 The verify on a clean clone (the full suite) is Gate 3's and Gate 5's, never this Gate 1's: it was not run here.
16.5 Gate 3 runs on Opus 5.5 (the Gate 0 decision); Gate 4 is the sitting and its reading (the coordinator); Gate 5 (freeze, the two folders, the state files, the base move of DS-9.5) on Sonnet 5.5.


17. WHAT THE HOST CANNOT DECIDE, STATED ONCE
--------------------------------------------

Behaviour of the real pair (rule L, the menu by the USB keyboard with drive tabs, the drain); that the physical VL805's DMA stays in its block and that core 3's traffic changes only timing (DS-5.11), i.e. whether the Oracle passes on H+U; the board's UART capture integrity with the extra `[USBH]` lines; the real devices' behaviour. Everything else of the release is on the PC.


18. THE AMENDMENTS THIS TEXT ASKS FOR (the Amends table)
--------------------------------------------------------

| # | text | kind | what it says after |
|---|---|---|---|
| 1 | ADR-0090 D2.1/D2.3 ("default OFF"; "With the option OFF every image is byte-identical to R0568's base") | AMENDMENT (docs/adr_0090_a6_draft.txt A6.1) | the four options' defaults are COMPUTED (DS-3.1..3.4); the identity statement holds for every image the predicate S excludes and for the RP2040 image (DS-4) |
| 2 | ADR-0090 D2.2 (R0568-2, R0568-4) | AMENDMENT (A6.2) | DS-5.2, DS-5.3 |
| 3 | ADR-0090 D4 U1's wording "AFTER the core-2 branch" | AMENDMENT of the wording (A6.3) | DS-5.4 |
| 4 | ADR-0090 D16.1 ("every default image (D2.3); the shipped image (kernel8-r0565-shipped.img)") | annotation (A6.4) | the shipped image is the pair since P6; D16.2 and D16.3's reasoning stand |
| 5 | ADR-0091 A1.2 (the drives' deny term USB_HOST) | AMENDMENT (docs/adr_0091_a2_draft.txt) | DS-3.6 |
| 5b | ADR-0091 A1.3's identity statement ("with the option OFF the image is today's") and the comment at CMakeLists.txt:353 (revision 2, C-2) | AMENDMENT (A2.3 of the same draft) | A1.3: "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the base's drive-less UART image, byte for byte (T-ID: == B's -DAMINDS_EXT_DRIVES=OFF); the literal identity with kernel8-r0569-shipped.img ended at R0575 (ADR-0086 A5.8)" (2a, C2-3); the SOURCE (the :353 comment and the :361 description) says only "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the UART image without the drives (ADR-0091 A2.3)" (2b, N3-5; section 2 (d)) |
| 6 | ADR-0086 A3.11, A4.5 (R-XD-USBXD) | DISCHARGE (docs/adr_0086_a6_draft.txt) | the pair planned and read by P6 |
| 7 | ADR-0084 D15.3 ("so the board hash covers the same machine as before") | annotation (A6.5) | re-argued with a live core 3: DS-5.5..5.8; D15.3 itself unchanged |
| 8 | ADR-0070 D2/D3 (the hash image's input) | annotation (A6.6) | the hash image may carry the virtual wire as its input source; the record is after the bridge; the capture may carry `[USBH]` lines |
| 9 | ADR-0034 A2/A5 (one input source per image; "the shipped image's input is the RP2040") | annotation (A6.7) | the shipped image's source is the wire since P6; the RP2040 image is the other |
| 10 | ADR-0089 D3.3 / R-MMU-LOWPERI | annotation only (his D4 a) | stays registered; no MMU change |
| 11 | ADR-0093 (the wire) | none: the frames, codes, contract are unchanged | - |
| 12 | the frozen checks of section 7 (revision 2: items 1-4 corrected, 15-21 added) | amended by name | each |
The state files and CLAUDE.md item 1 are updated by the coordinator at Gate 5.


19. NEW ARCHITECTURE, OPEN POINTS, THE COORDINATOR'S DECISIONS
----------------------------------------------------------------

19.1 NEW ARCHITECTURE (the Gate 0 finding, rule 13): the board-hash image with the USB host and no flip core: an amendment of ADR-0090 D2.2 and of U1's wording, one new configuration, one main.c call, and the argument of DS-5.5..5.8 with its residue DS-5.11. Gate 2 should be a blind review by a model of the escalated tier (Opus 5.5), given THIS text, A6, and the probe records, not the author's conclusion; the questions it should answer: is
        part (C) sound (is the hash really independent of when events happen, given that the W boots delayed core 1 and not core 0's memory); is the quiet phase Q enough to separate a perturbation from an input-path defect; is "all four options in H+U" the right image (versus the keyboard alone); is DS-5.13's coverage rule strong enough that a PASS means something.
19.2 OPEN POINTS for the coordinator (design choices of this text, not his; each can be contested at Gate 2 and none is asked of him now):
      (1) the RP2040 image is named r0575-f so that it is byte-identical (DS-4.2). The alternative (a name of this release) is NOT identical: ONE byte differs of 993,420 [PROBE], and D2 a's clause would put the boot question to him with that number. This text takes the identical form.
          Revision 2 (C-9): DELIVERED AS THE EXISTING FOLDER kernel8-r0575-shipped/, unchanged; no kernel8-r0577-rp2040 folder (DS-4.2, DS-6.2).
      (2) boot 1's image is the shipped bytes (DS-6.3); its cost is that the card's Wb13_1.adf holds Spooky Town for the boot and his Workbench needs another name.
      (3) boot 1 includes the Competition Pro's unplug and re-plug (the acceptance lists unplugging) but no keyboard or mouse unplug (R0573 read the keyboard's twice; the mouse is his D3 b).
      (4) H+U carries all four options and the drives (DS-5.1).
      (5) the Oracle's coverage numbers (revision 2, B-1 and N-2: 20 key make/break, 10 pointing lines of a user kind, 2 `joy sw` != 0 lines; the quiet length >= 2,500 fields from the latest of the three mount lines' first occurrences (DS-5.12; 2b, C3-1); every user-kind line compared) are conventions
          with the reasoning: enough events of each kind to exercise every record kind; most of a minute of quiet machine time with core 3 live (DS-5.13 (ii)).
      (6) (revision 2, C-10) W with the host is REFUSED (DS-5.3): the session's decision, with its reason; nothing is asked of him.
19.3 NOTHING IS PUT TO HIM at Gate 1: his five answers cover D1-D5; every other decision is the session's, stated with its reason above; the one that would return to him (the RP2040 image's identity) is taken in the identical form. (docs/gate1/domande.md is not written.)
     Revision 2: nothing is put to him at Gate 2 either. Every finding was answered within his D1-D5 and the texts he ratifies; the decisions taken (C-2's eighteenth term and the spellings that now carry USB, C-9's delivery, C-10's
     refusal of W+U, B-1's phases) are the session's, each stated with its reason, and are ratified with the texts. (docs/gate2/domande.md is not written.)
19.4 Revision log: revision 1 (2026-12-01), the Gate 1 text (commit b588e276). Revision 2 (2026-12-01), the answer to the blind Gate 2 attempt 1 (B-1, C-1..C-10, N-1..N-12): "REVISION 2: CHANGE LIST" at the head; dispositions in
     docs/gate2/response_1.md.
19.5 DATED NOTE OF THE COORDINATOR (2026-12-02, Gate 3, after the blind review of the reader, docs/gate3/blind_review_s3.md; no step at the board changes; recorded in docs/gate3/response_s3.md and gate3_record.txt):
      (1) G3-3: an UNDECLARED missing step g with NO trace in the log (the Competition Pro enumerated once, pd_mount 1, pd_unmount 0, no orphan) reads DS-10.9's specific row "the joystick unplug: INVALID (step g not in the
          log)"; the rows resting on step g are held as for a declared skip. Any incomplete trace of g, and q15 or q16 "no", stay FAIL. Reason: under the general FAIL-first order that specific row could never fire.
      (2) RULE-L-SHORT (MAJOR-1) is added to DS-10.8's INVALID list: boot 1 with fewer than 4 complete 5-second windows before the first `menu opened`, or with rule L not computed, does not count (it never reads PASS
          on too few windows, and never FAIL). Step a of the sheet says "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)" (at least 6 windows; the real sittings gave 9 and 14).
      (3) DS-10.8's "a boot shorter than two minutes" (BOOT-NOT-COMPLETED) holds only the FAIL rows that the early end itself creates (a later choice missing, the Caps Lock LED not reached, the last swap cut off), as
          LOG-NOT-DRAINED holds rows by shape (R0576); every other FAIL is reported first and counts (DS-10.7).
      (4) A board_compare host-side shortfall ("the host run has only m F lines") reads FAIL ORACLE-HOST-SHORT, which names no phase and neither blames nor clears core 3 (DS-5.13 gives EXIT 1 only FAIL rows; DS-10.8's list
          is closed). At Gate 4 such a FAIL is read first as a host or run defect, and its disposition goes to him with the numbers.
