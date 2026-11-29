R0573 - NATIVE USB INPUT, P4: THE KEYBOARD END TO END (the virtual keyboard MCU on core 3, the virtual wire, F12, the Caps Lock LED, hot-plug)
===========================================================================================================================================

Status (2026-11-26, Gate 1 DONE; REDRAFTED the same day after his D3 a and D4 a, and again after the blind Gate 2 attempt 1, BLOCKED: docs/gate2/review_1.txt, dispositions in docs/gate1_record.md section 9): the specification specs/usb_keyboard.md (revision 5: statements KB-n.m, K1-K9 and one named exception, AT-1..AT-9, HK1-HK10, failure modes F1-F40 with F25 reserved: 39),
the amendment drafts docs/adr_0090_a3_draft.txt and docs/adr_0086_a4_draft.txt (A3 draft 5; A4 draft 4), ADR-0093's draft docs/adr_0093_draft.txt (draft 5), the questions docs/gate1/domande.md (D3 and D4 answered; D5, the ISO/ANSI
keymap, is NOT a question: the question check made it an informational line of the sitting sheet), his answers docs/gate1/risposte.md, the sitting sheet docs/gate1/sitting_plan.md, the record docs/gate1_record.md. Gate 0: docs/gate0_research.md; his answers D1 a
and D2 a: docs/gate0/risposte.md. Branch r0573-gate0 from origin/main 309cece5. No src/ change; nothing built, run or verified; nothing on the board. Gate 2: attempt 1 BLOCKED, attempt 2 BLOCKED (N1, N2), attempt 3 PASS WITH CHANGES (M1-M5, applied 2026-11-26: docs/gate1_record.md section 11). Next: his
ratification of ADR-0090 A3, ADR-0086 A4 and ADR-0093, BEFORE ANY CODE (ADR-0034 A2.4).

Milestone. Native USB Input (NATIVE_USB_INPUT_MILESTONE_STATE.md), P4 of six (Roadmap v2.4 section 9B). Release numbers are one sequence across the open milestones: R0566 P1, R0567 P2, R0568 P3, R0569-R0572 External
Drives and Disk Menu, R0573 P4.

Model. Decided once at Gate 0 (rule 10; Q10 a): Sonnet 5.5 at Gates 0 to 5; the blind Gate 2 on a fresh Sonnet reviewer; one named escalation (an unexplained rule-L, structure-check or hot-loop finding goes alone to
gate-deep-investigation). Gate 0 ran on Sonnet 5.5, the model in force: no deviation. Reason and the arguable point (the worker rule set's amendment): docs/gate0_research.md section 6.

WHAT OPENS IT
- Roadmap v2.4 section 9B, P4's row, approved by him 2026-11-22 ("a: approvo (Recommended)"; N1-N7 "a: tutte raccomandate (Recommended)"; N2 a: the virtual wire is born in P4).
- R0568 FROZEN 2026-11-25 (S2b PASS under spec revision 7; merged to main); ADR-0034 Amendment A2's table A2.4 names the texts owed to P4.
- His standing instructions: "ok avvia automaticamente e non chiedermi conferma"; "dobbiamo ridurre al minimo e all'essenziale i run sulla board". Ratifications of new ADR text and the board sitting remain his.
- His open decision at this Gate 0: question D1 (P5 into P4); and D2 (the image and R-XD-USBXD).

SCOPE (proposed; the ADR and the spec at Gate 1 are the texts)
1. A new ADR (ADR-0093, drafted: docs/adr_0093_draft.txt): the virtual keyboard MCU on core 3 (the keyboard's six portable units, unchanged, with a new glue file); the virtual wire (a single-producer single-consumer byte
   ring in the shared cells, core 3 writing, core 0 draining into am_input_bridge_byte); the class requests SET_IDLE and SET_PROTOCOL(boot) to boot keyboards; the Caps Lock LED by SET_REPORT(Output) with a new OUT data
   stage in the control encoders; the report path (copy then re-arm; backpressure); hot-plug and DEAD (STATUS detached, release-all); core 0's drain and the status counters; the build option AMINDS_USB_KBD (macro
   AM_CORES_USB_KBD, needs AMINDS_USB_HOST, off by default, one input source per image) and its refusal R0573-1; the hypothesis register HK1-HK10; the conventions table; the Amends table (ADR-0034 A2.4's rows, the packet
   contract sections 1, 3 and 6, ADR-0068 D4 and A1.D3, ADR-0079 D2.3, ADR-0090 D6.3, D6.4, D11.2-D11.4, D12, D13, D14.1, D14.3, D14.4 by annotation; D6.1 cited, not amended). Beside it, two amendments that
   are not part of the ADR: ADR-0090 Amendment A3 (docs/adr_0090_a3_draft.txt: the K range and rules K1-K9 for the units on core 3, D4; R0568-6 lifted for the option only, D2 item 2; clause (c) of D16.3 amended by name;
   R0568-4 and D2.2's need of the flip core NOT changed, his D3 a) and ADR-0086 Amendment A4 (D1.1, D1.6, D2.5-D2.7, D2.9: the producer and the consumer are one image; the letter assumes R0572's A3 lands first).
2. The specification (specs/): the wire's cell, the glue's sequences, the encoders' literals, the counters, the refusals, the checks.
3. The code (Gate 3, behind the option): src/hal/rpi4/usb_kbd.c (new), usb_cells.h (the wire's cell), usb_host.h, usb_worker.c, usb_enum.c, usb_xhci.c, usb_boot.c, kbd_input.c (kbd_input_poll's wire body),
   main.c (the status line's input block and the init), the board CMakeLists, the frozen checks amended where they live (R0566's M6, R0568's AT-3 structure clause and U3/U4 checks, the three drain checks).
4. Host proofs (R0573's own tests/): T-ENC-K (the OUT data stage and the class requests' TRB literals against the spec's hand-derived values), T-WIRE (the ring; the wire against the UART path on recorded frame
   streams, events, counters and port records), T-KBD (the glue against R0568's fake xHCI extended with a keyboard device: sequences, STALLs, timeouts, removal, DEAD, coalesced LED, ErrorRollOver, first report
   holding a key, F12, two keyboards), T-CELLS and T-ID (the option OFF byte-identical), the ELF checks with their self-test mutants, the mutants of the new code, the sitting reader with every foreseen cause injected.
5. Sitting S3a (his): TWO boots, one visit (the candidate; the core-0 probe image), read by tests/target/read_s3a.py; the candidate boot types in a Shell from a diskette that boots to one (his D4 a: his own, or a
   Workbench 1.3 copy with the CLI kept open prepared for the card only; specs/usb_keyboard.md 17.2a). The board-hash boot is P6's (his D3 a). The mouse and the joystick are P5 (his D1 a).

OUT OF SCOPE
- The mouse, the pointing duties (DEV_STATUS keep-alive, the 8 ms sample), the joystick, the report-descriptor walk and the Competition Pro's two identities: P5 (or this release by his D1 b/c).
- The default switch and the acceptance on the shipped image (P6); removal of the RP2040 path (R-USB-RP2040-OUT).
- Any change to src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference, the packet frame, the keymap and the six units' behaviour; any default image; any model of the keyboard's reset (the
  A500's is undocumented: AHRM node0178/node0179).
- Non-boot keyboards (report-protocol-only, NKRO bitmaps), a second keyboard's separate state (R-USB-KBD-MULTI), USB 3, interrupts, the GIC.

DESIGN DECISIONS (the session's, each for him to ratify or change with the ADR; Gate 1 closes them; the recommended answer in brackets)
- (i) the wire's size and overflow rule [512 bytes; backpressure first, drop counted]; (ii) core 0's per-call bound [16 bytes]; (iii) the worker rule set's amendment [core 0 builds the 256-byte tables; a second range, the K range with rules K1-K9, ADR-0090 A3.1; .rodata stays 0]; (iv) SET_IDLE's duration [0, indefinite]; (v) the OUT data stage [IDT, one byte]; (vi) the LED sent at attach and on each change, coalesced, never retried; (vii) the STATUS detached
  on DEAD and on removal; (viii) the status counters; (ix) the option's name, refusals and banner token; (x) R0568-6 lifted for the option only, R0568-4 not (his D3 a); (xi) the boots (two).

ACCEPTANCE (proposed at Gate 0; FINAL at Gate 1 in specs/usb_keyboard.md section 15: AT-1 gains ADR-0090 A3 and ADR-0093; AT-3 makes boot 1's rule-L row a criterion; AT-8 drops the Oracle row and the hash boot (Gate 1's finding NEW-2: a hash image with the USB host has no flip core, so ADR-0090 D2.2 and U1 would have to change, which is P6's: his D3 a) and keeps two boots, the typed text read in a Shell (his D4 a); the bodies below are the Gate 0 proposal where they are not marked, and the specification governs)
- AT-1  The ADR (with ADR-0086 A4 and the worker rule-set amendment) RATIFIED after a blind Gate 2, before any code.
- AT-2  With AMINDS_USB_KBD=OFF every image (F, H, bootstrap, probe, USB-host) cmp-identical to the base (kernel8.img and ELF); no default ELF holds a wire symbol (T-ID).
- AT-3  Rule L on core 0 does not move: check_cck_structure.sh --verify against the base reads SAME at SC1 and SC2, or its DIFFERS is recorded and S3a boot 1's rule-L row becomes a criterion; R0568's "no USB name
        reachable from core 0's per-line functions" amended by name (the drain reads a usb_cells_t member) and its amended form holds.
- AT-4  The option builds; R0573-1 fires; R0568-6's lift is exact (R0568-6 silent with the option, firing without it; R0568-1, -2, -3, -4, -5 and R0572-1 unchanged); check_usb_worker.sh with K1-K9 and U1-U12 and its
        --selftest, the den and flip scans, the drain checks (the wire's ELF check), check_rpi4_boot_image.sh, check_usbhid_move.sh (M6 amended by name) pass on the candidate's ELF.
- AT-5  T-ENC-K, T-WIRE, T-KBD, T-CELLS pass; every foreseen failure of docs/gate0_research.md 8.4 injected on the PC and shown distinguishable (or declared not separable in advance).
- AT-6  The mutants of the new code killed (survivors argued); the frozen checks amended where they live.
- AT-7  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock.
- AT-8  S3a (his): read_s3a.py prints PASS on the two logs: from a diskette that boots to a Shell the keyboard types; Caps Lock locks and the guest agrees; the LED follows (his yes/no; text and LED are compared only if it does); the reset combo resets; F12
        opens the menu and the swap is made from it (order: select, Ctrl-Amiga-Amiga, the Shell appears); unplugging the keyboard releases its keys; rule L holds on Spooky Town with the keyboard attached up to "menu
        opened" (criterion); the core-0 probe's drain figure is recorded against the UART path's (information). The Oracle on Workbench 1.3's board-hash form with typed input is NOT read in R0573: it is P6's (his D3 a);
        R0573 shows the equivalent on the PC (T-WIRE). An INVALID boot is repeated once; a FAIL is the board's answer (a corrective release).
- AT-9  Every HK1-HK10 recorded CONFIRMED, REFUTED or NOT-REACHED.

SITTING. S3a, one visit, TWO boots (specs/usb_keyboard.md 17.2; Gate 0 had three: the hash boot is P6's by his D3 a); his table form (kernel, log name, outcome to verify) at Gate 1. Rollback: kernel8-r0569-shipped. Batching: joins R0572's visit if it has not been held when the
images are ready (his choice at Gate 4).

DEPENDENCIES (docs/gate0_research.md section 5)
- R0568 and everything before it: FROZEN, in main (no wait).
- R0572 (External Drives P3: the F12 tabs, the drive lights), open, in Gate 3-4, not integrated: disjoint in src/ and in main.c's hunks; shares the root CMakeLists.txt's verify DEPENDS line,
  tests/check_component_observation.sh, tests/r0542_frozen_view.py, tools/check_rpi4_boot_image.sh, the neighbourhood of the AMINDS_USB_HOST block in src/hal/rpi4/CMakeLists.txt, docs/adr/0086 (A3 is
  R0572's, A4 is this release's), the state files and CLAUDE.md's table. INTEGRATION ORDER: R0572 first (lower ID), R0573 after; Gates 0-2 now in parallel; Gate 3 cut from main AFTER R0572's freeze-merge.
  R0572's refusal R0572-1 (the drives with the USB host) keeps R0573's image drive-less unless his D2 b.
- R0561 (held, SIMD Paths; needs a rebase on main): machine-side, disjoint; guarded by the board Oracle, not by a P4 change.
- Rule L: R0572 and this release each owe their own reading on their own image (R0568's freeze record, section 5).

GATES
| Gate | state | model | record |
| 0 research | DONE 2026-11-26 | Sonnet 5.5 | docs/gate0_research.md, docs/gate0/ |
| 1 specification | DONE 2026-11-26, redrafted after D3 a and D4 a, and after Gate 2 attempt 1 (D5 informational) | Sonnet 5.5 | specs/usb_keyboard.md, docs/adr_0090_a3_draft.txt, docs/adr_0086_a4_draft.txt, docs/gate1/, docs/gate1_record.md |
| 2 blind review, ratification | attempt 1 BLOCKED (docs/gate2/review_1.txt); attempt 2 on the changed clauses next | Sonnet (fresh, blind), then his ratification | docs/gate2/ |
| 3 tests and implementation | after R0572's freeze-merge | Sonnet | docs/gate3_record |
| 4 acceptance (host + S3a) | - | Sonnet; the sitting is his | - |
| 5 freeze | - | Sonnet | - |

ROLLBACK
Revert R0573's merge. The default images are unchanged by construction (AT-2).

REGISTER (rows this release opens or carries)
- R-USB-HID-CLASSREQ: closed by this release's class requests (ADR-0090 A2 register). R-USB-RULEL-S2: carried; read again on the candidate (boot 1). R-USB-LSFS-SPEED: carried (an FS keyboard behind the TT).
- R-USB-KBD-LOCKRESET (new): the lock and its LED survive the reset combo as today (the A500's reset behaviour is undocumented: AHRM node0178, node0179); the LED makes it visible. Owner Francesco; trigger his report
  or a primary source.
- R-USB-KBD-MULTI (new): two keyboards share one previous-report state (as on the RP2040); spurious edges possible. Trigger: his use of two keyboards.
- R-USB-KBD-LEDDEV (new, informational): a device or receiver that ignores the LED report (not separable from success in the log). Trigger: his "il LED segue" answer.
- R-XD-USBXD (R0572's): owner P6 (or this release by his D2 b); trigger: the image carrying both is planned.
- HK1-HK10: hypothesis -> observation at S3a.

GATE NOTES
- Gate 0 (2026-11-26, Sonnet 5.5): DONE. The Amiga side sourced to the AHRM (the sweep of 54 of 745 nodes, every node dispositioned) and shown unchanged by P4; the USB side sourced to HID 1.11 (the class
  requests, the boot keyboard, the LED report), HUT 1.7 (the usages) and xHCI 1.2c (the OUT data stage); what exists today read at file:line (the RP2040 glue, the Pi's drain, P3's transport half); R0572's branch read
  for what P4 touches. Findings for Gate 1: the worker rule set U3/U4/U10 does not admit the units as written; P3's control path has no OUT data stage; R0572-1 keeps the USB image drive-less; the hash and probe
  images need R0568-4 and -6 lifted for the option; the lock outlives the reset combo today. Two questions for Francesco (D1, D2).
- Gate 1 (2026-11-26, Sonnet 5.5): DONE as drafts. His D1 a and D2 a applied (the keyboard alone; the image without DF1-DF3, the pair P6's: ADR-0086 A4.5 restates A3.11's sentence with his words). Findings beyond
  Gate 0 (docs/gate1_record.md section 3): the units call through function pointers (U6) and need function addresses (U10), so the worker rule set gets a second range K1-K9 (ADR-0090 A3.1; arguable: a change of
  contract?); the board-hash image cannot be built by lifting R0568-4 alone (R0568-2 needs the flip core, ADR-0084 D15.3 refuses it with the hash): question D3; the sitting has no mouse: question D4; the worst report
  is 20 frames, 100 bytes (Gate 2 attempt 1 said 21 and then 105 bytes; the derivation is KB-6.7, docs/gate1_record.md section 9); the OUT data stage and the class requests specified with hand-derived TRB literals. (ADR-0093 drafted later 2026-11-26: docs/adr_0093_draft.txt.) Redraft 2026-11-26: his D3 a (no hash boot; the false premise "two ratified texts must change" corrected: ADR-0084 D15.3 untouched, P6 changes ADR-0090 D2.2 and U1) and D4 a (a diskette with a Shell; the order select, Ctrl-Amiga-Amiga, Shell). D5 (ISO or ANSI) is an informational line of the sheet, not a question. Gate 2 attempt 1: BLOCKED (B1 the am_keymap_modifier call, B2 an unsupported citation, 13 CHANGE findings), redrafted 2026-11-26 (section 9 of the record); Gate 2 attempt 2: BLOCKED on N1 (the exception's safety citation) and N2 (I1b's equality clause), both repaired in the narrow redraft of 2026-11-26 (record section 10: spec rev 4, A3 draft 4, ADR-0093 draft 4, A4 draft 3); open: the blind Gate 2 attempt 3, narrow (N1, N2).
- Gate 3 (2026-11-28, Sonnet 5.5; docs/gate3_record.txt): DONE on the host, the code behind AMINDS_USB_KBD (OFF = every default image cmp-identical to the base; F equal to kernel8-r0572-shipped.img), the tests
  first (failing runs on the base c9242d33), T-ENC-K, T-CELLS, T-WIRE, T-KBD, the K range checks (50 of 50 self-test mutants), T-K-NAMES, T-DRAIN, 84 mutants (74 killed, 10 argued), the reader (95 of 95), the images built
  twice. Dated corrections (specs/usb_keyboard.md section 21): the shipped image and the rollback are kernel8-r0572-shipped (not r0569/r0565); check_cck_structure's base moved to R0572's F Spooky image; the drives are
  a deny term with the USB host. Next: Gate 4, the sitting S3a (his).
