R0566 - GATE 0 RESEARCH RECORD (P1 of Native USB Input: sources, design, the move)
==================================================================================

Date: 2026-11-22. Branch r0566-gate0, from roadmap-v2.3-draft 832efd1f (Roadmap
v2.3 approved and the milestone opened; main ef83f887 plus documents only).
Worktree /home/francesco/aminds-build/r0566-gate0-wt.
Standing: Gate 0 (Manifest Part V). No src/ change. Nothing run on the board.
Non-normative: the Manifest, the Roadmap, the ADRs and the state files win
(Manifest 11.1).

MODEL IN FORCE (rule 14, part (a)): the session runs Opus 5.5 (claude-opus-5-5).
.claude/settings.json carries no model key (a permissions block only, read
2026-11-22); ~/.claude/settings.json sets effortLevel "high" under modelSettings
and no model. The Gate Model Policy puts Gate 0 on Sonnet even in an escalated
release (rule 13, third bullet): THIS GATE 0 RAN ON OPUS, a recorded deviation,
not a stop (CLAUDE.md, "Model changes are never a reason to stop"). Two web
fetches went through the session's WebFetch tool (its small model summarised
Intel's page; the agreement's text was then extracted locally and read in full
by the session; ev_intel_xhci_adopters.md).

Files of this record (docs/gate0/ unless said):
  ../gate0_research.md   this file
  sources_r0566.md       the four owed sources: URL, date, sha256, status
  ev_usb2_ch9_ch11.md    USB 2.0 chapters 9 and 11: dispositions, extracts
  ev_hut_keyboard_recheck.md  HUT 1.7 page 0x07 against am_keymap.c
  ev_pci_header.md       the PCI configuration header's public witnesses
  ev_intel_xhci_adopters.md   Intel's xHCI adopter terms, read (N6 a)
  ev_fw_reproducibility.md    the RP2040 firmware's baseline builds
  move_plan.md           what moves, where, the proof, the new check
  adr0034_a2_outline.md  ADR-0034 Amendment A2, first-draft outline
  domande.md             his questions, in Italian
  tools/                  the scripts that produced the evidence

------------------------------------------------------------------------------
1. WHAT P1 IS (Roadmap v2.3 section 9B, as approved)
------------------------------------------------------------------------------
"P1 | Sources, design and the move | The source ruling, an ADR in ADR-0073's
shape (Q3, Q4 a); ADR-0034 Amendment A2 drafted at Gate 1 and ratified at
Gate 2 (Q2 a); the move of the portable units to the common HAL folder, the
RP2040 build pointed at them (Q9 a) | host only: the units' host tests and the
compiled objects (A3); 0 sittings | low". By N2 a: "P1 ha come unico codice lo
spostamento; il filo nasce in P4".

So R0566 delivers: (1) the source ruling, proposed as ADR-0088 (section 6);
(2) ADR-0034 A2 (outline: adr0034_a2_outline.md); (3) the move (move_plan.md);
(4) the four owed sources read before its Gate 2 (sources_r0566.md). It adds
no behaviour, no Pi code, no board step.

ADR number: ADR-0087 is taken by R0565 (docs/adr/0087-mc68000-trace-exception.md
on r0565-gate3, not yet on main). The source ruling takes ADR-0088, reserved
here; ADR-0034 A2 is an amendment, no number.

------------------------------------------------------------------------------
2. THE FOUR OWED SOURCES (R-USB-SRC) - results in one place
------------------------------------------------------------------------------
1 USB 2.0 ch. 9 and 11: READ (ev_usb2_ch9_ch11.md). Every numbered section
  dispositioned, the package's two errata read. One reading for P3 (C1): the
  xHC generates the split transactions (USB 2.0 11.14.1.2 and xHCI 1.2c 4.3.7
  agree, two primary passages); the software owes the hub CLASS driver and
  the Slot Context's hub/TT fields, not the TT state machines of 11.15-11.22.
  The Roadmap's "the hub driver and split transactions ... mandatory" stays
  true and is read that way. The timings P3 waits for are sourced (C2).
2 HUT 1.7 keyboard page: RE-CHECKED, no discrepancy over the 90 usages
  am_keymap.c maps; Caps Lock is a non-locking usage the host latches
  (footnote 6), consistent with ADR-0034 D3.5 and his Q8 a.
3 PCI configuration header: SOUGHT; xHCI 1.2c section 5.2 (already primary)
  gives the Type 0 layout an xHC must implement; Intel 615212-003 (public,
  not admitted: question D2) gives the Type 1 layout and the Command and BAR
  bits. No public PCI-SIG text found. His Q3 3d (a hypothesis confirmed on
  the board) is unchanged by either.
4 Intel's xHCI adopter terms: READ in full. An opt-in, reciprocal,
  royalty-free patent licence among signatories, plus a licence to reproduce
  the specification; nothing binds a party that has not signed it. By N6 a
  this does NOT go back to him as a question; it is reported, with its one
  residual stated (no patent licence is received without signing;
  ev_intel_xhci_adopters.md R3).
And one finding not owed, made while setting the baseline (ev_fw_
reproducibility.txt): the RP2040 firmware rebuilds byte for byte, path-
independent, once SOURCE_DATE_EPOCH pins the Pico SDK's build date; at
2026-11-18 it reproduces his RP2040's firmware (d9753901...) exactly. P1 can
therefore prove the firmware unchanged by hash, and R-DM-FWHASH's probable
cause is the date string.

------------------------------------------------------------------------------
3. THE REPOSITORY SWEEP FOR THE MOVE (protocol A-i, A-ii)
------------------------------------------------------------------------------
Commands (at 832efd1f; LC_ALL=C /bin/grep -a; file lists by bare -l):
  S1 /bin/grep -rl -a "firmware/rp2040" --exclude-dir=.git .   (outside
     releases/ and docs/research/): 12 files; in releases/ and docs/research/:
     58 files.
  S2 /bin/grep -rn -a '#include "<unit>.h"' for the ten unit headers over
     src include reference tools tests: 0 hits; over releases/*.c,*.h: 3 files
     (R0472's test_pad_quirk.c, R0564's test_dm_firmware.c, R0424's two
     "as_supplied" copies).
  S3 the Pi build's source list (src/hal/rpi4/CMakeLists.txt): explicit lists,
     no GLOB (root CMakeLists.txt has none either); no firmware path in it.
  S4 scripts naming the units or the path: tools/check_rpi4_driver_syntax.sh
     (19 hits); tests/check_smp_flip.sh:516 copies the "firmware" directory
     whole into a scratch tree (unaffected by a move inside it); no other.
Dispositions:
  CMakeLists.txt (root) ............ USED: R2 of move_plan.md
  firmware/rp2040/CMakeLists.txt ... USED: R1
  tools/check_rpi4_driver_syntax.sh  USED: R3
  src/hal/rpi4/am_disk_menu.h:61 ... USED: a path comment, R4
  firmware/rp2040/include/am_hid_report.h:61 ... USED: a path comment, R4
  docs/adr/0060 (:66), 0086 (:27, :42, :44, :124) ... consulted: ratified texts
      citing the tree at their date; not rewritten (move_plan 5)
  Aminds_Strategic_Roadmap_v2.2.md, v2.3.md, CUSTOM_CHIPSET_ and
      PLATFORM_INPUT_MILESTONE_STATE.md, NATIVE_USB_INPUT_MILESTONE_STATE.md
      ... consulted: history or this milestone's own text naming the old
      place as the starting point; unchanged
  releases/* (58 files) ... consulted: frozen records; their two build scripts
      that build firmware/rp2040 (R0564's build_r0564_images.sh,
      build_stack_r0563_r0564_images.sh) clone a given older commit:
      unaffected; R0472's and R0564's test files are built by root CMake
      lines that R2 re-points, the files themselves unedited
  tests/check_smp_flip.sh:516 ... consulted: copies firmware/ whole; the
      F8 FP-neutrality build is of src/hal/rpi4 only; unaffected
Nothing found that compiles a unit into a Pi image (S2, S3): the premise of
the byte-identity proof (move_plan P-1), to be re-checked by depfiles at
Gate 3.

------------------------------------------------------------------------------
4. DEPENDENCY ANALYSIS (CONCURRENT_RELEASE_PROTOCOL.md rule 3) AND THE
   CONCURRENCY POSITION
------------------------------------------------------------------------------
Open releases on 2026-11-22: R0565 (SIMD Paths, Gate 3 done, r0565-gate3,
unfrozen), R0561 (SIMD Paths, Gate 3 done, HELD by his decision, unmerged).
- Foundation: R0566 builds on frozen main only (832efd1f = ef83f887 +
  documents). It uses no artifact of R0565 or R0561. PASS.
- New architecture: R0566's Gate 2 ratifies ADR-0034 A2 (variant D) and a
  source ruling: new architecture, so R0566 is a singleton release (rule 3,
  second bullet), never a batch member. Its CODE is a move and introduces no
  mechanism. Neither R0565 nor R0561 needs anything R0566 introduces, nor
  the reverse. PASS.
- Touched regions, declared (move_plan.md section 2): root CMakeLists.txt
  2980-3061 and 4127-4130; firmware/rp2040/ (CMakeLists.txt; the 24 files
  moved out); src/hal/usbhid/ (new); tests/hal/usbhid/ (new);
  tools/check_rpi4_driver_syntax.sh 120-141; src/hal/rpi4/am_disk_menu.h:61
  (comment); releases/R0566_.../; the verify target (one line for the new
  check, inserted after the check_rpi4_driver_syntax.sh line, ~4808);
  NATIVE_USB_INPUT_MILESTONE_STATE.md; ADR-0034, ADR-0088 (new), the packet
  contract section 2 PTR_DX row annotation, ADR-0086 annotations, the annex.
  R0565's root CMake hunks: @2580, @3700, @4633..4726, @5146; R0561's:
  @4061, @4841, @5013. The verify insertion near 4808 lies between R0565's
  @4726 (about 80 lines after) and R0561's @4841 (about 33 lines before) and
  touches neither; to be re-measured on the base at Gate 3. Files: R0565 touches
  src/hal/rpi4/main.c, mmu.h, am_audio_rs_window.h,
  tools/check_rpi4_boot_image.sh, include/aminds/*, src/machine/, reference/;
  R0561 include/aminds/am_chipset.h, am_cia.h and tests; R0566 none of
  these. PAIRWISE DISJOINT.
  (2026-11-22, R0566 after Gate 2 attempt 1, B-1: NOT DISJOINT for one file.
  The move brings src/hal/usbhid/am_keymap.c's two memsets into
  tests/check_audio_lazy_structure.sh row (d)'s src/ sweep, which R0566 must
  therefore amend; R0561 edits the same list and adds
  tests/check_cia_lazy_structure.sh, whose row (d) sweeps src/ the same way.
  The release that integrates second re-amends; R0561's rebase owes the two
  rows in both lists if R0566 integrates first (specs/usbhid_move.md 2.6,
  2.7). This record said the regions were pairwise disjoint. Fixed, not
  worked around.)
- Rule 2 (single milestone) does not apply as written: the Concurrent
  Release Extension was scoped to the CPU Architecture milestone and
  "expires with it"; running beside SIMD Paths is his decision (Q1 a), as
  Disk Menu's was ("1:a"). Integration is serialized (rule 4). ID order
  would integrate R0565 before R0566; R0561 is held by him and does not
  block (precedent: R0563 and R0564 froze while R0561 was held, R0564 first).
  The order at each freeze is his.
- Byte-identity across the integration: if R0565 freezes first, it changes
  the shipped image (its src/hal/rpi4/main.c, the machine). R0566's proof is
  therefore DIFFERENTIAL against whatever main is at its Gate 3 (move_plan
  P-1), never against a recorded hash of another base.

------------------------------------------------------------------------------
5. THE MODEL DECISION (rules 10-15), made once
------------------------------------------------------------------------------
Finding: R0566 introduces genuinely new architecture at its Gate 2 (ADR-0034
A2's variant D; a source ruling that extends ADR-0060 S4 and ADR-0073 S5),
and Q10 a, his, already reads "Opus at Gates 2-3 of P1-P3".
Decision:
- Gate 2: Opus, BLIND, by the `gate-architecture-review` subagent invoked by
  name (rule 15, subagent level), on ADR-0034 A2, ADR-0088 and the move plan;
  the independent pass precedes the freeze ("Gate ordering for
  new-architecture ADRs").
- Gate 3: Opus (Q10 a). The move is mechanical and the research had proposed
  Sonnet for it; Q10 a decided Opus and wins (Roadmap 9B, the model policy's
  last sentence). By the `gate-new-mechanism-implementation` subagent or the
  session, whichever is in force.
- Gates 0, 1, 5: Sonnet by rule 13. Gate 0 ran on Opus (the header above): a
  recorded deviation. Gates 1 and 5 likewise unless Sonnet can be arranged
  through the three channels CLAUDE.md names.
- Gate 4: Opus with Gate 3 (rule 13 says Gates 2-4 for an escalated release),
  Fable only for a specific finding of machine behaviour, recorded.

------------------------------------------------------------------------------
6. THE SOURCE RULING: ADR-0088 OUTLINE (in ADR-0073's shape; drafted at Gate 1)
------------------------------------------------------------------------------
Title: "ADR-0088 - Native USB Input's sources: the USB, HID and xHCI
specifications, the PCIe implementations, the vendor documents".
Status line: his words already given are recorded as his ("decisione b";
"tutte raccomandate" to Q3 3a-3d and Q4 a); the session's proposals marked
PROPOSED (the pins, the extracts' practice, D2's witness).
S0 The route: ADR-0073 S0's, Manifest 4.3.1's "Additional information
   sources may be considered only when their reliability is evaluated"; no
   Manifest text changes (Q4 a). Recorded fact, not a change: Manifest 13.2's
   "official, freely available datasheet" premise does not cover the VL805
   (R-USB-DATASHEET).
S1 PRIMARY for host-platform USB questions (Q3 3a): xHCI 1.2c (868295,
   0b063180...; read with the VL805 a 1.0 controller, 1.1/1.2 features only
   behind their capability bits, F1.6); USB 2.0 (usb_20_20250603.zip
   5fe9c53c..., usb_20.pdf d39698a3..., with the two errata 1b94cd1c...,
   0d5d8aa0...); HID 1.11 (206272da...); HUT 1.7 (65e85bd8...). Each graded
   for its own subject; none for the Amiga or the 68000.
S2 HYPOTHESIS-GRADE (Q3 3b; his "decisione b"): Linux v6.12 adc21867,
   raspberrypi/linux rpi-6.12.y dcc3a57b, U-Boot v2026.10 55084065, Circle
   Step51.1.1 7a81e1b4, ONLY for the BCM2711 PCIe registers and bring-up
   order, tag 0x00030058 and its payload, and the VL805 quirks; read and
   cited at the pin, never copied, translated or paraphrased line by line;
   every fact confirmed on the board before it is built on; on PCIe the four
   count as ONE witness (F2.4). This answers ADR-0073 S5's "needs asking"
   for these subjects only; ADR-0060 S4's Linux admission (EMMC2) unchanged.
S3 VENDOR SECONDARY (Q3 3c): raspberrypi/documentation 97485d97 (CC BY-SA
   4.0), rpi-eeprom 439fc2e9 (BSD-3), the mailbox property wiki; board facts
   only; ADR-0060 S4 extended beyond EMMC2.
S4 THE PCI CONFIGURATION HEADER (Q3 3d): a hypothesis confirmed on the board.
   Witnesses: xHCI 1.2c section 5.2 (primary, Type 0); the S2 lineage (one
   witness); and, if he admits it (question D2), Intel 615212-003
   (0b4936ca...) as vendor secondary for the layout and bit positions of
   standard header fields only (ev_pci_header.md).
S5 NOT ADMITTED: TinyUSB as a source for the Pi stack; forums and mailing
   lists beyond a pointer to a commit; the unofficial VL805 datasheet copy;
   third-party copies of vendor datasheets.
S6 TERMS READ AND RECORDED (N6 a): Intel's xHCI adopters agreement and the
   USB 2.0 adopters agreement bind nothing for a non-signatory; the
   specifications' own "no licence ... all rights reserved" govern;
   ev_intel_xhci_adopters.md.
S7 PRACTICE: local copies outside the tree, pinned by sha256; only short
   attributed extracts committed (R0460, ADR-0073 S4); no code taken from any
   S2 source (findings F2.2's discipline); Circle never linked.
Amends/annotates: ADR-0060 S4 (extended), ADR-0073 S5 (answered for three
subjects), and a paragraph in docs/guides/GATE0_RESEARCH_PROTOCOL.md beside
the WinUAE/vAmiga admission (the protocol outlives milestones), proposed at
Gate 1.

------------------------------------------------------------------------------
7. THE PROTOCOL'S CHECKLISTS, AS APPLIED TO THIS GATE 0
------------------------------------------------------------------------------
A-i   Searches shown: section 3 (the repository, S1-S4); the USB 2.0 text
      layer's chapter and section headings, its reset timings (E-U9); the
      xHCI text for the Slot Context hub/TT fields, section 5.2 and the
      Interval section (6.2.3.6); HUT's page 0x07 table; Intel 615212-003 for
      the Type 1 fields, PCICMD bits and the BAR type bits; web searches for
      the PCI-SIG texts, a public vendor header, and the xHCI agreement.
A-ii  Dispositions: every numbered section of USB 2.0 ch. 9 and 11 and both
      errata (ev_usb2 A); the package's other 34 files listed and not read,
      none on chapter 9's or 11's subject (sources_r0566 5); section 3's hits.
      No on-topic source is left "not read".
A-iii No completeness claim over an external tree is made.
A-iv  Page counts against text layers: usb_20.pdf 650 pages, 0 near-empty;
      the errata 31 and 7 pages, 0 near-empty; the USB 2.0 adopters agreement
      6, 0; Intel 615212-003 395 pages (searched, not read whole); the xHCI
      agreement 7; HUT 1.7 441, 0 (research E0). Figure 5-1 of xHCI 1.2c is
      text boxes whose labels are in the text layer; read with its offsets.
A-iv-bis  LC_ALL=C /bin/grep -a for every content sweep.
A-v   Every "not found" states what was found beside it (the PCI-SIG texts:
      what xHCI 5.2 and Intel's datasheet do give).
B-i   The split-transaction reading rests on two primary passages (USB 2.0
      11.14.1.2; xHCI 1.2c 4.3.7 and 4.5.2). The keymap re-check rests on HUT
      plus the repository's AHRM-checked test. The firmware identity rests on
      a cmp against the delivered file, not on a recorded hash.
B-ii/iii  The PCI header: no vote between witnesses; each cited for the fields
      it covers (ev_pci_header WEIGHING).
B-iv  No earlier resolution reopened: F2.4's "one witness" stands; Q3 3d
      stands.

------------------------------------------------------------------------------
8. BOARD, RISKS, REGISTER
------------------------------------------------------------------------------
Board: 0 sittings (Roadmap 9B, P1 "host only"). Nothing for him to boot or
flash: P-2 proves his RP2040's firmware is the moved code's image.
Risks: low (the Roadmap's). The one way the move can change an image is a
path entering a binary; the Gate 0 builds show the firmware is
path-independent (ev_fw_reproducibility A=B) and the Pi build compiles no
unit (section 3), and Gate 3 proves both (move_plan P-1, P-2).
Register (NATIVE_USB_INPUT_MILESTONE_STATE.md):
- R-USB-SRC: discharged by this Gate 0 for all four items; CLOSED at R0566's
  Gate 2 if the reviewer accepts the dispositions (its trigger).
- R-DM-FWHASH (SIMD Paths' register): an annotation is proposed (probable
  cause and method, ev_fw_reproducibility F3); not applied from this branch,
  because the row is SIMD Paths'; to be applied by the next SIMD Paths state
  edit or at R0566's freeze, as the coordinator decides.
- No new row.

------------------------------------------------------------------------------
9. WHAT IS NEXT
------------------------------------------------------------------------------
His answers to domande.md (D1 the layout, D2 the PCI witness). Then Gate 1:
ADR-0034 A2 and ADR-0088 drafted, the move's spec written from move_plan.md.
Then Gate 2, blind, on Opus. No code before his ratification.
