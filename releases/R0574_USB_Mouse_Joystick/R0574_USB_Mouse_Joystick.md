R0574 - NATIVE USB INPUT, P5: THE MOUSE AND THE JOYSTICK END TO END (the pointing and switch glue on core 3, the three families on one virtual wire, the Competition Pro's identity)
==================================================================================================================================================================================

Status (2026-12-01): **FROZEN 2026-12-01** (his "a: congela e unisci (Recommended)", `docs/gate5/risposte.md`; the record `docs/gate5_freeze.txt`): Gate 4 PASS on both boots of the sitting S3b under N-5 (his answers 1-7 and 9-12 yes, 8 "N/A"; S3B VERDICT PASS, `docs/gate4/gate4_record.txt`); the full verify on a clean clone VERIFY_EXIT=0, 35,790 [PASS]; the shipped image UNCHANGED (`kernel8-r0575-shipped.img`, sha256 `854bb47b...`; the mouse and the joystick stay behind `AMINDS_USB_PTR`, off, until P6; rollback `kernel8-r0572-shipped.img`); ADR-0090 A4 and ADR-0093 A1 FROZEN; named risks opened: R-USB-PTR-UNPLUG-BOARD, R-S3B-READER-TORN; merged to `main` by the coordinator. Next: R0576 Gate 3. *(Before the freeze this line read:)* Status (2026-11-26, Gate 0 DONE; Gate 1 redrafted after the blind Gate 2 attempts 1 and 2 (both PASS WITH CHANGES), awaiting his ratification): the record docs/gate0_research.md, the sources docs/gate0/sources_r0574.md, the questions docs/gate0/domande.md and his
answers docs/gate0/risposte.md (D1 a "a: mai la richiesta (Recommended)", D2 a "a: una release (Recommended)"); Gate 1: the specification specs/usb_mouse_joystick.md revision 3 (MJ-n.m, IP1-IP9, IP10 and IP10b,
HP1-HP10, FP1-FP34), docs/adr_0090_a4_draft.txt, docs/adr_0093_a1_draft.txt, docs/gate1/domande.md (one question, E1), docs/gate1/sitting_plan.md, docs/gate1_record.md (the coordinator renames .txt to .md).
Branch r0574-gate0 from origin/main c9c4d50d. DRAFTED AGAINST R0573's UNMERGED RATIFIED TEXTS at origin/r0573-gate0 head 85b39078 (spec rev 5, ADR-0093 draft 5, ADR-0090 A3 draft 5). No src/ change; nothing built,
run or verified; nothing on the board. Next: his ratification of spec revision 3 and the ADR drafts 3 (A4, A1), of A4, A1 and the specification's choices BEFORE ANY CODE (ADR-0034
A2.4); Gate 3 is cut from main only after R0573's freeze-merge, with a re-base note.

Milestone. Native USB Input (NATIVE_USB_INPUT_MILESTONE_STATE.md), P5 of six (Roadmap v2.4 section 9B). Release numbers are one sequence across the open milestones: R0566 P1, R0567 P2, R0568 P3, R0569-R0572 External
Drives and Disk Menu, R0573 P4, R0574 P5.

Model. Decided once at Gate 0 (rule 10; Q10 a): Sonnet 5.5 at Gates 0 to 5; the blind Gate 2 on a fresh Sonnet reviewer; one named escalation (a Gate 2 finding that needs a third worker range or changes a K rule's meaning, an
unexplained rule-L, structure-check or hot-loop finding, or an identity question that needs a new descriptor mechanism, goes alone to the escalation agent its kind names, never the whole Gate). Gate 0 ran on Sonnet 5.5,
the model in force: no deviation. Reason and the arguable point (the K range's second tenant): docs/gate0_research.md 5.5.

WHAT OPENS IT
- Roadmap v2.4 section 9B, P5's row; his D1 a at R0573's Gate 0 ("a: solo tastiera (Recommended)": mouse and joystick stay P5, a release of its own); N4 a (the acceptance requires the joystick).
- R0568 FROZEN (the enumeration, S2b PASS under spec revision 7; the two joystick identities handed to P5, gate5_freeze.md); R0573 RATIFIED 2026-11-26 (the virtual wire, the K range, ADR-0093, ADR-0090 A3, ADR-0086 A4).
- His standing instructions: "ok avvia automaticamente e non chiedermi conferma"; "dobbiamo ridurre al minimo e all'essenziale i run sulla board". Ratification of new ADR text and the board sitting remain his.
- His open decisions at this Gate 0: D1 (the Competition Pro's identity) and D2 (one release or two).

SCOPE (proposed; the amendment texts and the specification at Gate 1 are the texts)
1. The pointing glue on core 3 (a new file, working name src/hal/rpi4/usb_ptr.c): the mouse (class 3/1/2): SET_PROTOCOL(boot), a mouse mount tracker of its own, am_mouse_report_feed on each report copied out of the controller's
   buffer before the re-arm, DEV_STATUS attached/detached, the 8 ms floor and the once-a-second DEV_STATUS from the worker's poll (A1.2 (13), (16); never from a completion), the units unchanged (am_mouse_report).
2. The switch glue: the joystick (class 3/0/0): the map from the stored descriptor walked by core 0 at init and published in a cell (the Competition Pro, 0079:181c; the C-PAD3 descriptor) or from the retained report
   descriptor walked on core 3 (any other pad); SW_STATE only on change; DEV_STATUS 0x03 attached, 0x06 refused, 0x02 detached; the units unchanged (am_hid_descriptor, am_pad_report, am_pad_quirk on core 0 only).
3. The Competition Pro (D1 a, if he agrees): a static entry beside rule 2's learned list so that the first enumeration skips the report-descriptor request (rd=skip) and the device keeps 0079:181c; the retained-descriptor hex
   dump in the [USBH] hid record for every other HID interface (a diagnostic that is also the route to 0738:2217's descriptor).
4. The one wire for three families: the same packetizer and SEQ stream; the arm test generalised (free >= the worst report of the pipe's kind: 15 bytes mouse, 5 pad, 100 keyboard); per-kind hold and drop counters.
5. The texts (BEFORE code): ADR-0090 Amendment A4 (the K range's second tenant; E15's static skip, rule 2 amended by name); ADR-0093 Amendment A1 (or a small ADR-0094: Gate 1's choice); annotations of ADR-0034 A2.4
   and the packet contract section 3; check_usb_worker.sh's K lists extended with the same --selftest discipline; check_usbhid_move.sh's M6 amended by name for the four pointing/switch units.
6. The option AMINDS_USB_PTR (macro AM_CORES_USB_PTR; needs AMINDS_USB_KBD, therefore AMINDS_USB_HOST), off by default, one input source per image; with it OFF every image cmp-identical to the base.
7. Host proofs in R0574's own tests/: the converter and the pad mapping on recorded reports; the walk on the 123-byte descriptor, on HID Appendix D.1 and on bSize-3 items; T-WIRE for the mouse and pad streams against the UART
   path; T-PTR against R0568's fake xHCI extended with a low-speed mouse behind the TT and a pad that leaves at the descriptor request; the ELF checks with mutants; T-ID; the reader with every foreseen cause injected.
8. Sitting S3b (his): one visit, TWO boots (the candidate; the core-0 probe image), docs/gate0_research.md 8.2.

OUT OF SCOPE
- The keyboard (R0573), the default switch and the acceptance on the shipped image (P6), the board-hash image and the Oracle with the wire (P6), the USB+drives pair (P6), removal of the RP2040 path.
- Non-boot mice and pointing devices (the receiver's if1 and if2), analogue sticks beyond C-PAD2's threshold, the mouse resolution beyond the CPI convention, a second mouse or pad's separate state, USB 3, interrupts, the GIC.
- Any change to src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference, the packet frame, the six keyboard units and the four P5 units' behaviour, any default image, the Amiga-side port convention and
  the CIA fire-bit resolution (R0471, inherited).

DESIGN DECISIONS (the session's, each for him to ratify or change with the texts; the recommended answer in brackets)
- (i) the duties on the wire [carry A1.2 (13) and (16) as ratified, for the mouse only; none invented for the pad]; (ii) the arm test per kind [worst report per kind]; (iii) the pad's refused device [DEV_STATUS 0x06, no frames,
  pipe armed and dropped or not armed: Gate 1]; (iv) the stored map's place [core 0's walk at init, a cell with a magic as kbt]; (v) the K range [a second tenant by additive lists, not a third range]; (vi) the option name
  and refusals; (vii) the boots (two); (viii) the joystick title [Shinobi, as R0565].

ACCEPTANCE (proposed at Gate 0; FINAL at Gate 1 in the specification)
- AT-1  The texts RATIFIED after a blind Gate 2, before any code.
- AT-2  With AMINDS_USB_PTR=OFF every image cmp-identical to the base (kernel8.img and ELF); no default ELF holds a pointing wire symbol.
- AT-3  Rule L on core 0 does not move on the candidate image (check_cck_structure.sh --verify SAME, or DIFFERS recorded and boot 1's rule-L row a criterion).
- AT-4  The option builds; its refusals fire; check_usb_worker.sh with the extended K lists and its --selftest, the drain checks and check_rpi4_boot_image.sh pass on the candidate's ELF.
- AT-5  The host proofs pass; every foreseen failure of docs/gate0_research.md 8.4 injected on the PC and shown distinguishable (or declared not separable in advance).
- AT-6  The mutants of the new code killed (survivors argued); the frozen checks amended where they live.
- AT-7  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock.
- AT-8  S3b (his): the reader prints PASS: the mouse moves the pointer in the right directions and clicks; the joystick moves and fires in the title as on the RP2040; unplugging each releases it; rule L on Spooky Town with the
        three devices attached up to "menu opened" (criterion); the drain figure with the floor (information); the Competition Pro keeps 0079:181c from a cold plug (HP2); a cold boot in which it switches identity anyway is a FAIL of P5 (spec AT-8, which supersedes this proposal).
- AT-9  Every HP1-HP10 recorded CONFIRMED, REFUTED or NOT-REACHED.

SITTING. S3b, one visit, two boots; his table form at Gate 1. Rollback: kernel8-r0569-shipped. May join R0573's visit if both image sets exist (his choice at Gate 4).

DEPENDENCIES (docs/gate0_research.md section 5)
- R0568 and before: FROZEN, in main. R0572: open, Gate 4, not integrated; disjoint in src/. R0561: held, machine-side, disjoint.
- R0573 (P4): RATIFIED, Gate 3 not started: P5 BUILDS ON ITS UNFROZEN ARTIFACTS (the wire, the K range, usb_kbd.c's structure, option AMINDS_USB_KBD). Gates 0-2 in parallel; Gate 3 cut from main AFTER R0573's freeze-merge.
- INTEGRATION ORDER: R0572 -> R0573 -> R0574, serial, full suite after each (rule 4).

GATES
| Gate | state | model | record |
| 0 research | DONE 2026-11-26 | Sonnet 5.5 | docs/gate0_research.md, docs/gate0/ |
| 1 specification | DONE as drafts 2026-11-26 (his D1 a, D2 a, E1 a applied); REDRAFTED the same day after Gate 2 attempt 1 (rev 2, drafts 2) and narrowly after attempt 2 (spec revision 3, ADR-0090 A4 draft 3, ADR-0093 A1 draft 3) | Sonnet 5.5 | specs/usb_mouse_joystick.md, docs/adr_0090_a4_draft.txt, docs/adr_0093_a1_draft.txt, docs/gate1_record.md, docs/gate1/ |
| 2 blind review, ratification | attempt 1 PASS WITH CHANGES (docs/gate2/review_1.txt: C1-C6, N1-N11); attempt 2 PASS WITH CHANGES (docs/gate2/review_2.txt: C-A, C-B, N-1..N-9; applied in revision 3 and drafts 3); his ratification pending | Sonnet (fresh, blind), then his ratification | docs/gate2/ |
| 3 tests and implementation | after R0573's freeze-merge | Sonnet | docs/gate3_record |
| 4 acceptance (host + S3b) | - | Sonnet; the sitting is his | - |
| 5 freeze | - | Sonnet | - |

ROLLBACK
Revert R0574's merge. The default images are unchanged by construction (AT-2).

REGISTER (rows this release opens, carries or closes)
- R-USB-KBD-RANGE (R0573's): closed or re-owned by the amendment's text at Gate 1. R-DM-JOY: closed (R0565); its "today" is the standard. R-PAD1 (the refusal bit the Pi ignores): carried; a status-line field is Gate 1's
  option. R-USB-PTR-CPI (new, informational): CPI 1000 is a convention, owner Francesco, trigger his "il puntatore va troppo veloce/piano". R-USB-HATORIGIN (new, informational): the hat's origin has no primary source
  (HID 1.11 and HUT 1.7 are silent), inherited unchanged, not exercised by the Competition Pro; trigger a pad whose hat is used. R-USB-CPRO-CAUSE (new): why the device changes identity is not established; trigger P16's
  signature or a primary source.
- HP1-HP10: hypothesis -> observation at S3b. (IP2, IP3 and IP5 of the reader are R0573's I2, I3 and I5: spec 12.4.)

GATE NOTES
- Gate 0 (2026-11-26, Sonnet 5.5): DONE. The Amiga side shown unchanged by P5 (55 AHRM nodes dispositioned; the port-bit dissent of node010C inherited as resolved at R0471); the USB side sourced to HID 1.11 (boot mouse,
  Set_Protocol, short items, report IDs, null state), HUT 1.7 (usages; Y increases toward the user, which with node017F confirms the identity sign mapping) and USB 2.0 5.7.3. Findings: the brief's "receiver's mouse" is the wired
  Logitech 046d:c05a (802 reports) - corrected; the RP2040 comment "already in boot protocol" contradicts HID 7.2.6 and P5 must send SET_PROTOCOL(boot); the Competition Pro's 0738:2217 descriptor is NOT decodable from the
  records (length 49, sum 0x9a8 only) and its identity switch is associated with the report-descriptor request (4 against 4 non-requested episodes), cause not established; the joystick has no floor or keep-alive today
  (they are the mouse's); the K range's lists, the arm test and the stage are keyboard-shaped and need a second tenant; the hat's origin and the CPI have no primary source (inherited). Two questions for Francesco (D1, D2).
- Gate 1 (2026-11-26, Sonnet 5.5): DONE as drafts. His D1 a applied: ADR-0090 A2.1 rule 2 gains a NAMED DEVICE (0x0079:0x181C, never asked for its report descriptor, rd=named; the identity published by core 0 in the
  cell ptt from am_pad_quirk.h, the magic 0x50545431); the other class 3/0/0 interfaces keep P3's behaviour and their descriptor bytes go to the log (RDESC records, at most 256 bytes an interface, a sum identity). His
  D2 a applied: one release, one sitting (S3b: one visit, two boots, the Competition Pro COLD-PLUGGED). The K range's second tenant is a change of the LIST (A4.2): the units were read in full, no rule is failed by them,
  no third range and no changed rule meaning: the milestone's escalation trigger was NOT hit; the arguable point stands for Gate 2. The wire has three tenants and one stage, one publisher, one SEQ stream; the
  arm test is per kind (mouse 15, pad 5, keyboard 100 bytes) and every report and timed frame of the new tenants is room-tested BEFORE its unit is called (no SEQ value spent without room); the shared publisher
  returns the dropped count and the keyboard's entry points do the unit resync (the one change of R0573's text, behaviour-preserving). The mouse: SET_PROTOCOL(boot) (E18 for {3,1,2}), no SET_IDLE (HID 7.2.4), the
  floor and the repeat from the worker's tick with `now` passed in, never from a completion. The pad: nothing periodic (a discrepancy of A1.2 (13)/(16) "a device" against A2.2 (3) "pointing" is named). Findings:
  the receiver's non-boot 3/0/0 interfaces are a hazard for a descriptor-walking pad (his question E1); Gate 0's P14 and its Appendix G page were wrong (corrected). Acceptance, hypotheses and the sitting as
  specs/usb_mouse_joystick.md 14-16; the Proposed acceptance above is superseded by it where they differ (AT-3 and AT-8 as written there; the HP list gains HP10).

GATE 3 DONE ON THE HOST (2026-11-30, Sonnet 5.5): docs/gate3_record.txt. N-2/N-3 (the edge reserve, RATIFIED 2026-11-29) in the spec's section 21; the verify VERIFY_EXIT=0, 35,766 [PASS]; the images in
/home/francesco/aminds-build/r0574-images/deliver/ (not delivered); the run sheet docs/gate3/run_sheet_s3b.txt. Next: Gate 4 = the sitting S3b, his alone. Rollback kernel8-r0572-shipped (not r0569).

GATE 3, N-4 (2026-11-30, his "a: dentro R0574, ora (Recommended)"): R-USB-EPRESET-IDX fixed in usb_enum.c (the pipe index of the endpoint reset on pipes 2 and 3), test T-EPRESET first, 11 mutants, the two S3b images rebuilt (new sha256 in
docs/gate3/images_build.txt and the run sheet; the sitting is unchanged); docs/gate3_record.txt section 14, spec section 21 N-4.
