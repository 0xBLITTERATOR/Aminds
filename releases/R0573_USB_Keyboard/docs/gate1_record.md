R0573 - GATE 1 RECORD (specification) - 2026-11-26
===================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0573_USB_Keyboard.md "Model"; docs/gate0_research.md section 6): Sonnet for Gates 0-5. No deviation. No subagent ran. The session
read no source outside the repository and the pinned text layers (ref-notes-usb/spectxt: xHCI 1.2c, HID 1.11); no Circle, Linux or U-Boot; no WinUAE or vAmiga. Nothing was built, run or verified
(R0572's verify holds /home/francesco/aminds-build/.timing.lock); nothing on the board. Branch r0573-gate0 (pulled: up to date at 938b8a55 when this Gate 1 began).

1. WHAT WAS WRITTEN (all under releases/R0573_USB_Keyboard/)
   specs/usb_keyboard.md           the specification, revision 1: 20 sections; 95 numbered statements KB-n.m, each graded [PRIMARY]/[AHRM]/[REPO]/[OBS]/[HYP]/[INF]/[CONV]/[EXT] with its source or its
                                    reason; plus K1-K9 (the rule set, in ADR-0090 A3), AT-1..AT-9, HK1-HK10, F1-F35 (every foreseen failure with its PC injection and signature), I1-I6 (the reader's
                                    identities), O1-O9 (open points), the register rows
   docs/adr_0090_a3_draft.txt       ADR-0090 Amendment A3: the K range and K1-K9 (D4); R0568-6 lifted for AMINDS_USB_KBD; clause (c) of D16.3 amended by name; R0568-4 NOT lifted (A3.3)
   docs/adr_0086_a4_draft.txt       ADR-0086 Amendment A4, drafted against A3 AS IT STANDS ON origin/r0572-gate0 (43304419; blob 30f466fcc3), not yet in main: the producer of the keyboard's events
                                    (D1.1, D1.6, D2.5-D2.7, D2.9), A3.11's sentence on who reads rule L on the pair USB+drives (P6, his D2 a quoted verbatim as the authority), what P4 changes in the menu (nothing)
   docs/gate1/domande.md           D3 and D4, for Francesco (Italian); they have NOT been through the question check (his rule of 2026-11-25): that is the coordinator's step
   docs/gate1/sitting_plan.md      the sitting S3a's sheet (Italian, his table form: kernel, log name, outcome), with the verdict table written before the sitting
   docs/gate1_record.md            this file
   R0573_USB_Keyboard.md            its Gate 1 section and status updated (the draft's Gates table, the acceptance as revised, the notes)
   Not written: ADR-0093 (see section 4, O1). Nothing in src/ or tests/ was touched.

2. THE DECISIONS (each is the session's under "ok avvia automaticamente e non chiedermi conferma", marked [CONV] in the spec with its reason; he ratifies or changes them with the ADR texts)
   (i)    the wire: three cells kbw (core 3 writes), kbr (core 0 writes), kbt (the tables, core 0 before start); 512 data bytes (102 frames); free-running u32 indices; whole frames only, one stlr per report
          group (KB-4, KB-6.6).
   (ii)   overflow: backpressure first (a keyboard pipe is armed only when 105 bytes are free; 105 = 21 frames, the worst report, derived KB-6.7: it is 21, not Gate 0's "about 14" [CORRECTED in section 9: 20 frames, 100 bytes]); drop counted as
          the last resort, whole report group, followed by am_hid_report_init so the next report re-MAKEs the keys still held (KB-6.6, KB-6.9).
   (iii)  core 0's per-call bound: 16 bytes; the loop inline in kbd_input_poll so no frozen check changes a name (KB-10.2, KB-12.5).
   (iv)   the worker rule set: a SECOND RANGE (the K range) with rules K1-K9, additive, instead of relaxing U3, U4, U6, U10 (KB-5, ADR-0090 A3.1). Core 0 builds the two 256-byte tables into a cell with a
          magic word, before ctl.start (KB-4.5, KB-10.1).
   (v)    SET_IDLE(0, indefinite) then SET_PROTOCOL(boot) per keyboard interface, steps E17 and E18, BEFORE E16 arms any pipe; a STALL to E17 is harmless, to E18 means "not driven as a boot keyboard" (KB-7).
   (vi)   the OUT data stage: new encoders beside the frozen ones (usbh_trb_setup_out, usbh_trb_data_imm, usbh_ctl_begin_out); IDT, one byte; the literals hand-derived in KB-7.7 (T-ENC-K).
   (vii)  the LED: a new job J_KBDLED, step E19; sent at every mount and at each change of the unit's lock, coalesced by reading led_want when the job starts, never retried, outcome in a note record and
          counters (KB-8).
   (viii) hot-plug: STATUS detached at the last unmount, at a keyboard pipe's disarm and (best effort) at DEAD; a hang without DEAD writes nothing (R-USB-KBD-STALL) (KB-9).
   (ix)   the counters stat.kb[20] and the status field's " kb:" tokens, " wire_rd=", the identities I1-I6 (KB-13).
   (x)    the option AMINDS_USB_KBD / AM_CORES_USB_KBD, refusal R0573-1 (needs USB_HOST), banner token " usb-kbd=on", R0568-6 lifted for it only, no new drive refusal (inherited) (KB-3).
   (xi)   the boots: two (the candidate F + USB + KBD, and the same with the core-0 probe), one visit; the rule-L row of boot 1 is a CRITERION whatever the structure check reads, measured from the start to
          "menu opened" (KB-12.2, KB-17.3).
   (xii)  the tests and failure modes: F1-F39 (F25 reserved; F1-F40 after section 9), each with a PC injection and a signature, or declared NOT SEPARABLE in advance (F14, F33, F35, and F37/F39 as stated) (KB-17.4; F36-F39 added in section 8).
   (xiii) what was settled by his answers and nothing else: D1 a (the keyboard alone: mouse, joystick, DEV_STATUS, the descriptor walk are P5; the sitting plan goes from three sittings to four); D2 a (the
          USB image carries no DF1-DF3; the pair is P6's; A3.11's sentence restated in A4.5 with his words).

3. FINDINGS OF THIS GATE 1 (G0's findings read again against the code; items marked NEW were not in Gate 0)
   NEW-1 The worker rule set's problem is larger than Gate 0's finding 1: the units call through FUNCTION POINTERS (am_hid_key_fn, am_hid_host_fn, am_kbd_emit_fn, am_pkt_tx_fn: a blr each,
         am_packetizer.c:23-25), which U6 forbids ("no br and no blr in the range"), and the glue must form four function addresses (an adrp into .text), which U10 forbids. Gate 0 named U3, U4, U10's
         .rodata clause only; core 0 building the tables settles .rodata alone. Hence the K range (A3.1), designed to be checkable (every blr located and counted per function; the callback targets
         exactly four named functions formed in one place). This strengthens G0 section 6's "arguable point": it may be read as a change of the rule set's CONTRACT. Stated for the blind Gate 2 in A3's header
         and Consequences; the consequence is a return to Gate 1 with the coordinator's recorded decision on the redraft's model.
   NEW-2 THE BOARD-HASH IMAGE CANNOT BE BUILT BY LIFTING R0568-4 (corrected 2026-11-26, section 8): AMINDS_USB_HOST needs AMINDS_FLIP_CORE (R0568-2, src/hal/rpi4/CMakeLists.txt:858-859) and AMINDS_FLIP_CORE is
         refused with AMINDS_BOARD_HASH (refusal (16), src/hal/rpi4/CMakeLists.txt:733-734; ADR-0084 D15.3, docs/adr/0084-flip-core.md:335; R0568-4 is :864-865; the root CMakeLists.txt carries none of
         them). A hash image with the wire is a configuration WITHOUT a flip core (D15.3 prescribes exactly that), which exists nowhere: smp_entry.S's core-3 branch sits under its own #ifdef AM_CORES_USB
         (:248-258), independent of core 2's branch under AM_CORES_FLIP, so the code does not obstruct it, but no CMake combination builds it. Gate 0's finding 3 and its AT-8 Oracle row and boot 2 (the hash
         boot) therefore could not be met as written. THE FALSE PREMISE of this paragraph's first version ("two ratified decisions amended: ADR-0090 D2.2's need of the flip core, and ADR-0084 D15.3") is
         CORRECTED (the question check, docs/gate1/question_check_gate1.txt, D3 item 4): D15.3 is untouched (the hash image stays without the flip core; it would at most be annotated); what changes is
         ADR-0090 D2.2 (its need of the flip core and its refusal with the hash image) and U1's wording "AFTER the core-2 branch" (docs/adr/0090-native-usb-host-stack.md:307), and that is P6's. Resolved by
         his D3 "a: rinvio a P6 (Recommended)" (docs/gate1/risposte.md): no hash boot in R0573, ADR-0090 D2.2 and R0568-4 unchanged, the PC equivalence test (T-WIRE) stays. The R0568-6 lift (the probe) has no
         such obstacle.
   NEW-3 (answered by his D4 a, section 8) The sitting has no mouse: the wire image reads the keyboard only (the mouse and joystick are P5), so Workbench cannot be driven as G0 8.2 assumed ("type in a Shell" by opening one with the
         mouse). The typed-text and Caps Lock rows need a disk that boots to a Shell without a mouse: question D4 (his knowledge of his catalogue). The spec and the sheet carry a placeholder.
   NEW-4 usbh_ctl_result_retry returns -1 (abandon) for a STALL: E15 handles a STALL before calling it. E17 and E18 do the same (KB-7.5); otherwise a STALL to SET_IDLE (a valid answer) would abandon the
         device.
   NEW-5 The worst report is 21 frames (105 bytes), not about 14: 6 releases + 8 modifier edges + 6 presses + one RESET (KB-6.7). The ring's size (512) and the arm threshold follow from 21. [CORRECTED in section 9, C13 (b): 7 modifier edges, one RESET, 20 frames, 100 bytes; the ring and the threshold follow from 100.]
   NEW-6 An unwritten kbt cell reads as zeros and a zero keymap maps every usage to Amiga $00 (the grave key): a typing keyboard with no error. Hence the magic word (KB-4.5) and the glue's DISABLED state.
   NEW-7 The copy loops in the units can be turned into memset/memcpy by GCC at -O2: the K5 flag -fno-tree-loop-distribute-patterns (KB-3.10); a K1 finding is resolved by a flag, never by editing a unit.
   NEW-8 After a dropped report the unit's previous-report state would still list keys the guest has just been told were released: the drop re-initialises it (KB-6.6). A drop carrying a Caps Lock edge
         leaves the unit's and the guest's locks different (release_all BREAKs $62): registered R-USB-KBD-DROP, expected at 0 by KB-6.8.
   NEW-9 R0572's A3.11 and its computed default already make the USB image drive-less; no new drive refusal is needed, and the D2 a deferral changes one sentence (A4.5), not a refusal.
   G0-1 (kept) core 0 builds the tables so .rodata stays 0 in the worker's objects (KB-4.5, KB-10.1); G0-3 (kept, narrowed) the probe's R0568-6 lift (KB-3.3); G0-5 (kept) the lock survives the reset
         combo and the LED makes it visible: KB-11.5 specifies the unit's behaviour only (the A500's is undocumented: AHRM node0178, node0179) and registers it; the board answer is information.
   G9 (kept) the stale page citation (usb_host.h:161, :166 and usb_xhci.c:154 "Table 6-26, p.441"; the table is at p.431-432 in the pinned layer): a comment-only Gate 3 correction (spec 19.2). I re-read
         Table 4-7 (p.193), Table 6-26 (p.431), 6.4.1.2.2 and Tables 6-27 to 6-29 (p.432-433) in the text layer: the field positions the spec uses (IDT bit 6, DIR bit 16, TRT 17:16, Length 16:0, TD Size 21:17)
         are as stated; HID 7.2.2, 7.2.4, 7.2.6, App. B, C, F.3-F.5 are at the pages cited (62-64, 69-73, 84-85).

4. OPEN POINTS
   O1 ADR-0093 (the virtual keyboard MCU and the wire; the Amends table for ADR-0034 A2.4's rows, the packet contract, ADR-0068 D4/A1.D3, ADR-0079 D2.3, ADR-0090 D6, D11-D14) is NOT drafted: it was
      not in the assignment (the assigned drafts were ADR-0090's amendment for D4 and D2.2, and ADR-0086 A4). Without it the blind Gate 2 has no ADR to ratify for the wire itself (A2.4's sentence, Manifest 6.3).
      Its content is specs/usb_keyboard.md sections 3-13. RECOMMENDED: the coordinator asks for it (a mechanical derivation; one more pass).
   O2 D3 and O3 D4 (ANSWERED a and a, section 8): docs/gate1/domande.md, Italian, with (Recommended) options; they must pass the question check before reaching him.
   O4 The K range may be read as a change of contract (NEW-1): stated in A3's header; the blind Gate 2 decides; a return to Gate 1 costs a redraft.
   O5 ADR-0086 A4 is drafted against A3 at origin/r0572-gate0 (not in main). If R0572 does not merge first, the letter and A3.11's quoted sentence change (A4's header).
   O6 Gate 3 reads, and the spec does not guess: J_HUBCHG's control-error path for a halted EP0 (KB-8.5); the err-record grammar of steps 17-19 (R0568 SPEC 7.2); the exact CMake acceptance of the probe
      configuration with USB_KBD (KB-3.3); that the drives file on the card is ignored without AM_EXT_DRIVES (the sheet says [DEDOTTO]); the K1 list of worker calls from the glue's real calls.
   O7 HK1: a STALL behind the TT cannot be told from a reflected transaction error (KB-7.5); the receiver's behaviour decides.
   O8 The spec's section 2 lists the declared regions; the per-file declared patches of the frozen-view check (a patch per frozen-view file) are Gate 3's (none expected, KB-3.1).
   O9 R0572's merge: this Gate 1 cut no base; main moves; every cited line is re-read at Gate 3's base (spec 19.1).

5. BLOCKING
   None for Gate 1 itself. Two things are not decidable by the session and are put as questions: D3 (hash row scope) and D4 (typing disk). The blind Gate 2 cannot ratify the wire without ADR-0093 (O1).

6. WHAT THE BLIND GATE 2 SHOULD BE GIVEN
   specs/usb_keyboard.md, docs/adr_0090_a3_draft.txt, docs/adr_0086_a4_draft.txt (with the note on A3), the ratified ADR-0090 (A1, A2), ADR-0034 A2, ADR-0086 (A3 at origin/r0572-gate0) and the sources named;
   NOT this record's section 2-3 reasoning, nor docs/gate0_research.md's section 6.

7. UPDATE 2026-11-26 (later the same day): ADR-0093 DRAFTED (O1 resolved as to the text): docs/adr_0093_draft.txt (D1-D17, Amends table, conventions, hypotheses; inconsistencies found listed in its section "For the coordinator"). Number 0093 free on r0573-gate0, origin/main and origin/r0572-gate0. Not yet through the blind Gate 2; D3 and D4 still open.

8. REDRAFT 2026-11-26 (after his D3 a and D4 a: docs/gate1/risposte.md; the questions had passed the question check, docs/gate1/question_check_gate1.txt). Specification revision 2, A3 draft 2, ADR-0093 draft 2.
   Model: Sonnet 5.5, no deviation, no subagent. No code, build, test or board. Authorized sources only; nothing outside the repository and the pinned layers read (the AHRM cache for D5: node019A).
   8.1 D3 a APPLIED. No board-hash boot in R0573; the PC equivalence test (T-WIRE) stays; ADR-0090 D2.2's flip-core requirement and R0568-4 are NOT changed in R0573. The false premise ("two ratified texts
       must change") corrected where it stood: this record (NEW-2), spec KB-3.4 and R-USB-HASHUSB (and KB-12.8, 19.4, O2), ADR-0090 A3 draft (A3.3 rewritten; A3.3 (b) removed), ADR-0093 D14 item 5 and its
       lists: ADR-0084 D15.3 untouched; what P6 changes is ADR-0090 D2.2 and U1's wording. The refusals are cited with their real file, src/hal/rpi4/CMakeLists.txt:733-734 (refusal 16), :858-859 (R0568-2),
       :864-865 (R0568-4), not "CMakeLists.txt:733-734". "Transport-blind (ADR-0070)" is marked as an INFERENCE (ADR-0070 contains no such sentence; the record is taken after the bridge, D3,
       docs/adr/0070-board-hash-against-host-run.md:78-92) in KB-12.8, A3.3 and ADR-0093 D14 item 5. The row's placement is stated: P6's, on P6's hash image (Roadmap v2.4 :441), not the shipped one; the
       Roadmap's S3 row (:432) put that boot with P4, which no longer coincides with R0573 (D1 a, D3 a); the cost: a failure is found at the milestone's last release.
   8.2 D4 a APPLIED. The sitting uses a diskette booting to a Shell from /aminds/disks: his own if he has one, else a Workbench 1.3 copy with the CLI kept open that the session prepares for the card only
       (never committed; no ADF bytes in evidence; R0470's precedent, releases/R0470_Input_Integration/docs/gate4_sitting3.md:34-36); spec 17.2a. The order is fixed: select in the F12 menu (the swap only
       inserts the diskette), Ctrl-Amiga-Amiga, the Shell appears, type, Caps Lock twice (17.2, the sheet). docs/gate1/sitting_plan.md rewritten (two boots, his table form: kernel, nome log, esito da
       verificare; a section on the diskette and the order; the outcome table gains the Shell answer and the INVALID classes). Failure modes added to KB-17.4: F36 wrong diskette selected, F37 the card's copy
       is not the prepared one / no Shell (separable only if the loading line prints the diskette's hash; else NOT SEPARABLE from F38 and told apart by his answer; INVALID, never a keyboard FAIL), F38 wrong
       order (a RESET with no swap line before it, or a swap with no RESET after), F39 the keymap's form factor (information, NOT SEPARABLE by the log). KB-17.3's INVALID class gains the same causes and the
       answer "la Shell e' comparsa". Gate 3 reads the exact swap/loading line the image prints; the spec does not guess it.
   8.3 ADR-0093's "For the coordinator" items: 1 RESOLVED (the Release Document's Scope items 1 and 5, AT-4 and AT-8, the design-decisions list (iii) and (x), the acceptance note and the Gates table rewritten to
       match the spec); 2 RESOLVED (ADR-0090 D6.1 cited, not amended: the OUT data stage uses immediate data, KB-7.6, A3.4; spec O1); 3 RESOLVED (D14.4 added to the spec's O1 as an annotation); 7 RESOLVED
       (KB-4.2 now cites KB-6.7; KB-6.5 states the stage array is 128 bytes and holds at most one report's group of 105 bytes, 110 = 105 + a 5-byte STATUS which never shares a call with a report).
       Items 4-6 are left AS STATED in ADR-0093 and are OPEN FOR THE BLIND GATE 2: (4) ADR-0068 A1.D3 (:876) names no UART and kbd_input_poll is not in the host group: an annotation only, Gate 2 may find no
       edit needed; (5) the contract's amended sections 1, 3 and 6 have no KB statement giving their final wording (Gate 3 writes the notes); (6) the contract's "reverse channel ... reserved, out of scope for v1"
       is read by the draft as not used by kbr.rd [INF]: confirm or strike.
   8.4 D5 (the ISO or ANSI keymap): NOT A QUESTION (the question check, docs/gate1/question_check_d5.txt, 2026-11-26; applied in the redraft of section 9). It was drafted as a question in docs/gate1/domande.md and is removed from it (one line
       remains). It is an INFORMATIONAL note: no answer changes the table, the specification, the ADR or the image, because the ISO table is a strict superset of the ANSI one (two usages more, no collision: am_keymap.c:113-116,
       130-135) and HUT 1.7's footnotes 5, 9, 10 (hut1_7.pdf.txt:3078, 3083-3085) show that an ANSI keyboard may send usage 0x32 for its backslash, so the ANSI table could lose a key and the ISO table loses none. The ISO constant
       stands (KB-10.1, ADR-0093 D4 item 4, spec O10, F39). The note's text, corrected by the check (R2 the HUT does say something; R3 no "decide the table before Gate 3"; R5 "la tabella di core 0"), as carried in the sitting sheet:
         "Nota D5 (non e' una domanda, nessuna risposta richiesta). La tabella che traduce i tasti USB in codici Amiga ha due forme, ISO e ANSI, e R0573 usa la ISO come il firmware del Pico oggi (firmware/rp2040/src/main.c:74).
          La ISO contiene tutto quello che contiene la ANSI piu' due tasti (USB 'Non-US #' -> Amiga $2B, vicino a Invio; USB 'Non-US \' -> Amiga $30, vicino allo Shift sinistro; src/hal/usbhid/am_keymap.c:113-116; AHRM node019A:
          sono i due tasti delle tastiere internazionali 'ritagliati' da Invio e dallo Shift sinistro). Quindi con la ISO nessuna tastiera, ISO o ANSI, perde un tasto, e la tua risposta non cambierebbe niente. Nella seduta il foglio
          ti chiede solo di scrivere 'ISO' o 'ANSI' per il registro, e se e' ISO di premere quei due tasti come informazione, mai come condizione."
   8.5 FOR THE BLIND GATE 2: the same inputs as section 6, with the spec at revision 2 and the A3 and ADR-0093 drafts at draft 2. Open or BLOCKING for it: ADR-0093 items 4-6 (above); the arguable point NEW-1
       (O4: the K range as a possible change of the rule set's contract; consequence a return to Gate 1); the spec's O6/O9 items Gate 3 reads (J_HUBCHG's halted-EP0 path, the err-record grammar of steps 17-19, the
       CMake acceptance of the probe configuration with USB_KBD, that the drives file is ignored without AM_EXT_DRIVES, the K1 list of worker calls); that ADR-0086 A4 is drafted against R0572's A3 not yet in
       main (O5). Not BLOCKING: D5 (it changes a constant's choice, not the structure). No BLOCKING item for Gate 1. [This section 8.5 is the input of attempt 1; attempt 1's result and the redraft are section 9.]

9. REDRAFT AFTER GATE 2 ATTEMPT 1 (2026-11-26). Input: docs/gate2/review_1.txt (a fresh Sonnet 5.5, blind; verdict BLOCKED: two BLOCKING findings B1 and B2, thirteen CHANGE findings C1-C13, the arguable point NEW-1/O4 judged a change of
   the LIST, and a list of eight decisions that are his) and docs/gate1/question_check_d5.txt. Output: specs/usb_keyboard.md revision 3, docs/adr_0090_a3_draft.txt draft 3, docs/adr_0093_draft.txt draft 3, docs/adr_0086_a4_draft.txt
   draft 2 (one parenthesis), R0573_USB_Keyboard.md, docs/gate1/domande.md (D5 removed), docs/gate1/sitting_plan.md, this record.
   Model: Sonnet 5.5 (claude-sonnet-5-5), the coordinator's recorded decision (the release stays on Sonnet; the defects are text gaps the Sonnet review caught, and attempt 2 re-checks them); no subagent; no code, build, test or board.
   Sources read for this redraft, beside the review: src/hal/usbhid/am_keymap.c, am_hid_report.c, am_kbd_state.c, am_packetizer.c, the unit headers; src/hal/rpi4/usb_enum.c, usb_worker.c, usb_xhci.c, usb_cells.h, usb_boot.c (the
   record printer, note_name, why_name), usb_host.h, smp_entry.S, link.ld, CMakeLists.txt; HID 1.11 (the text layer: 7.2 table and footnotes p.61, 7.2.4 p.62-63, F.3 p.84, F.4 p.85); USB 2.0 (usb_20.txt: 11.17.5, 11.24.2.3,
   Table 11-18 p.452); xHCI 1.2c (the page markers 431, 432 of Table 6-26); Manifest v2.2 4.4; ADR-0090 D4 and D1.1; the packet contract; HUT 1.7 by the check's lines. Every finding was verified against the code before it was applied.
   9.1 THE B1 CHOICE: a NAMED EXCEPTION, not "core 0 builds the 8-byte table too". The reason, from the code: the call is am_hid_report.c:112 (diff_modifiers -> am_keymap_modifier, on every report); the function is defined in am_keymap.c:145-147
       and reads the static const k_modifiers[8] (am_keymap.c:119-122). Having core 0 build a table does not remove the unit's CALL: the function would have to be defined a second time on core 3 (a function in usb_kbd.o not named usbh_kbd_*,
       with a body the RP2040 does not run) and the real one renamed out of am_keymap.o by a -D on its compile line (a duplicate symbol otherwise): three build and naming exceptions to avoid one, and a unit's behaviour no longer the one copy both
       producers run (ADR-0034 A2.3). The exception is one leaf function and one 8-byte read-only object, admitted through K1, K4 (am_keymap.o is outside K4's list), K7 (one .rodata adrp) and K5 (am_keymap.c -fno-lto so the names are the
       source's), proved by the ELF checks KB-5.7 lists, with three mutants (MK1c, MK7b, MK7c). Why it is safe on core 3: the object is constant, in a read-only PT_LOAD (link.ld:30-34, :78), at a fixed link address (link.ld:38, 0x80000, nothing
       relocated), read by core 3 under core 0's own translation tables with MMU and caches on (smp_entry.S:154-175). D4's "no .rodata on core 3" gains this one named 8-byte exception; he ratifies it (A3.1, ADR-0093 D5 and Consequences, KB-5.7).
   9.2 THE FINDINGS, ONE BY ONE (A = applied, R = rejected or partly rejected with evidence, V = what was checked in the code):
   B1  A. V: am_hid_report.c:112 calls am_keymap_modifier; am_keymap.c:145-147, :119-122; a grep of the spec/A3/ADR-0093 for am_keymap_modifier found nothing before. Written: 9.1; KB-5.1 (e), KB-5.7, KB-3.10, K1/K4/K5/K7, A3 THE EXCEPTION, ADR-0093 D5.
   B2  A. V: node0199 and node019A contain no word on repeat (grep); no AHRM node on key repeat. The clause is deleted in KB-7.4, ADR-0093 D8 item 3; the argument for SET_IDLE(0) no longer rests on it (the unit never repeats; HID gives
       typematic to the host). docs/gate0_research.md lines 144 and 384-385 carry the old clause in the CLOSED Gate 0 record: left as history, superseded by KB-7.4.
   C1  A. V: KB-6.4 (d) passed cb_key and cb_host as arguments of every report. Chosen: store the key callback and the host sink in usbh_state at init, so K3's "formed in usbh_kbd_init and nowhere else" stands (KB-6.1, 6.2, 6.4). The alternative
       (K3 restated as "two named functions") was weighed: it keeps two formation sites in K3's text and in the K9 mutants.
   C2  A. V: emit's last statement (am_kbd_state.c:5-13) and emit_usage's on_key call (am_hid_report.c:71, 76) are calls through pointers in tail position; -O3 is in src/hal/rpi4/CMakeLists.txt:76. K5 gains -fno-optimize-sibling-calls
       (KB-3.10, ADR-0093 D2 item 7) AND K2 counts br beside blr, the rule being "calls through pointers", not "blr" (K2, MK2c).
   C3  A. V: the chain feed -> cb_key -> am_kbd_mcu_key -> emit -> cb_emit -> am_packetizer_send -> cb_tx nests. K8 builds the graph, with per-function target sets for the indirect transfers (a literal table: key and host have the SAME C type, am_hid_key_fn
       and am_hid_host_fn are both void(void*, uint8_t, bool), so types cannot separate them: pinned by T-KBD's tagging fakes), requires it ACYCLIC and takes the heaviest path (MK8b). HK5's mark stays.
   C4  A. V: usb_enum.c:121-124 (has_data = wlen != 0), :231-258 (fail_dir = data TRB ? 1 : status ? (has_data ? 0 : 1) : 0), :160-163 and usb_xhci.c:225-228 (Clear_TT_Buffer's bit 15); USB 2.0 Table 11-18 "1 = IN, 0 = OUT". Specified (KB-7.6): the
       op's reserved byte rsv0 named dout; begin_out sets wlen = 0 (so the success branch's civac does not run), has_data = 1, dout = 1; fail_dir = setup 0, data (dout ? 0 : 1), status (has_data ? dout : 1) - equal to today's values for dout == 0
       (T-ENUM unchanged). "No new recovery code" is WITHDRAWN: the recovery path is the xfer op's (X_RESETEP, X_CTT, X_SETDQ / X_STOP) with the corrected input. New failure row F40; T-KBD's fake models the TT's Clear_TT_Buffer; KB-2 lists the edits.
   C5  A. V: usb_worker.c:190-208, 226-229: usbh_publish at core 3's START and once a second. Chosen: publish kb_wr (the producer's own copy of wr) in the same snapshot (stat.kb[21]); the identities are of three kinds (snapshot exact: I1 kb_wr == 5 *
       kb_fr, I6's first half; live exact by read order: I2 (rd before wr), I3, I4, I5; cross-checks as inequalities with equality after quiescence: I1b, I6's second half); the reader's injections include a log with a one-second-old snapshot (KB-4.6,
       KB-13.2, 13.3, 13.5, 14.1, 17.5; ADR-0093 D15, A4.2's parenthesis).
   C6  A. V: usb_rec_t.a is uint16 and is the NOTE's subject, printed what=note_name(a) n=b (usb_boot.c:444-446); c..f are not printed. Restated (KB-13.1): the subject is always a; KBT n = the 32-bit magic (hex), KBDPROTO n = the interface, LED n = the
       completion code plus printed byte= and if= for this subject only, KBSTAGE (new) n = stage_n; note_name's four cases, why_name's "kbd" and the printer's extra keys are in KB-2's edit list (existing lines byte for byte as today).
   C7  A. The reader's rows: "il testo va in maiuscolo..." (the guest's lock, FAIL if no) and "la spia e il testo concordano" judged ONLY if "il LED segue" = si; with "no" and the request acknowledged the result is "acknowledged, dark", information (F14,
       KB-8.7, KB-17.3); both answers injected in T-READER; the sitting sheet's answers are now seven (docs/gate1/sitting_plan.md).
   C8  A. One count and one list: F1-F40 with F25 reserved = 39 foreseen failure modes (F40 is new); NOT SEPARABLE in advance: F14, F33, F35, F37 (when the loading line prints no hash) and F39, in ONE place (KB-17.4's last lines) referred to from AT-5,
       ADR-0093 D16, the sitting sheet and this record; KB-2's directive-line sentence corrected ("the ONE directive line", plus the comment-only lines and the one usb_enum.c line); the Release Document's counts and D5 wording aligned. D5 as in 9.4.
   C9  A. ADR-0093 gains D18 (the scanline-determinism argument, graded [INF]): input timing is fixed at the boundary, never by core 3's pace; the 16-byte bound keeps the per-call work no larger than today's; a stalled or dead core 3 only withholds events;
       T-WIRE is the PC evidence, the board Oracle with typed input is P6's.
   C10 A. KB-12.5 gains the instruction forms: usbh_kbd_publish (a noinline function so it can be found) has exactly one stlr, at least one ldar, no exclusive or LSE; kbd_input_poll's wire body has an ldar of wr and an stlr of rd, no exclusive or LSE;
       a plain-instruction mutant each (KB-14.1 T-DRAIN, KB-14.2).
   C11 A. ADR-0093 gains "THE WORDS OF THE AMENDED TEXTS" W1-W7 as quoted bodies (the contract's title/preamble, section 1, section 3, section 6's comment, ADR-0034 D4's link text, ADR-0068 A1.D3 as ONE DATED LINE, ADR-0068 D4); item 6 (kbr.rd is
       flow control, not the reserved reverse channel) is a DECISION (D3 item 5). V: the contract's lines 1, 9, 16-29, 44-76, 120 read; ADR-0068 A1.D3's :876 describes the boundary's dispatch and names neither the UART nor the drain (the review's reading).
   C12 A. K1's closed list is written now, six names from the spec's own glue with reasons (usbh_log, usbh_job_push, usbh_job_queued, usbh_pipe_arm, usbh_buf8, usbh_dead); usbh_hw_now of draft 2 is dropped (the glue reads no clock); a name added at Gate 3 is a
       dated note he ratifies. The DEAD cycle: the stage guard no longer calls usbh_dead from a callback; the entry point resets the stage first and then calls usbh_dead (a new DEAD why "kbd", appended; usbh_kbd_dead never calls usbh_dead); K8 requires
       acyclicity (KB-5.3, KB-6.5, KB-9.5; A3 K1, K8; MK1d).
   C13 (a) A, and EXTENDED: the first arm at E16 (usb_enum.c:923-932 arms every pipe in a loop), the re-arm after a report AND the CC_MISSED re-arm (usb_enum.c:210-212, a site the review did not list) and the arm after J_EPRESET all go through the room
       test (KB-6.9, KB-2).
       (b) PARTLY REJECTED, with evidence. The 7 modifier edges are right (the two Ctrl bits fold into one Amiga Ctrl; am_hid_report.c:90-117) and are applied. "A report can carry TWO resets, 6 + 7 + 6 + 2 = 21 = 105" is NOT TRUE of the code: am_kbd_mcu_key
       emits RESET only on a qualifier PRESS that completes the combo while reset_sent is false, and reset_sent is cleared only by a qualifier RELEASE (am_kbd_state.c:52-66); am_hid_report_feed's four steps put every release (steps 1-2) before every
       press (steps 3-4), and the ErrorRollOver branch does the same, so no release can follow the first completion in the same report: AT MOST ONE RESET. The reviewer's own example (the Application key, am_keymap.c:90, released in step 1, RGUI pressed
       in step 3) gives ONE. Total: 6 + 7 + 6 + 1 = 20 frames = 100 bytes, not 105. Consequence, applied everywhere: the arm threshold is 100, the stage guard's slack 128 - 100 - 5, the ring (512) is a convention and no longer called "4.8 worst reports"
       (KB-4.2, KB-6.5, KB-6.7-6.9; ADR-0093 D3 item 2, D7, the conventions table). If the reviewer or he prefers the margin of 105, it is one constant; the derivation does not support it, and a constant without its derivation is the thing "No Magic" forbids.
       (c) A (KB-6.5, KB-9.5: the stage is reset first; the guard cannot occur for a legal report). (d) A, as decided in 9.3 (KB-7.5). (e) A: "tolerated", not "a valid answer" (KB-7.5). (f) A, V: xHCI Table 6-26 is at p.431 (bits 0-8) and its Transfer Type
       bits 17:16 are on p.432 (868295.txt: Table 6-26 at line 19861, PAGE 432 at line 19870, TRT at 19877); KB-7.6's citation corrected. (g) A: the ring size is a convention (the smallest power of two holding four worst reports), the derived minimum is one
       report; KB-4.2, D3 item 2. (h) A: the code's words (usbh_pipe_t dci != 0 and hid != 0 for "selected for arming"; armed == 0 for "no TD outstanding") in KB-6.3, 6.9, 7.1. (i) A (KB-6.6: the STATUS-detached group is the one a drop is not expected for;
       kb_drop > 0 FAILs the reader).
   9.3 THE DECISIONS THE REVIEW LEFT TO THE DESIGN (they reach him in the ratification sheet, not as separate questions; the model's reasons are in the texts):
       Item 2 (a failed SET_IDLE): CONTINUE. HID 1.11 7.2 (PDF p.61, printed 51) footnotes mark as required only Get_Report ("mandatory and must be supported by all devices") and, "only for boot devices", Get_Protocol and Set_Protocol; Set_Idle has no footnote;
         F.4 (p.85) lists Set_Protocol among what a non-USB-aware system shall do and mentions Set_Idle only as an option for typematic timing; F.3 (p.84) makes Set_Idle a duty of the DEVICE ("The Boot Keyboard shall support the Set_Idle request"). So the host
         need not send it, the unit's correctness does not depend on it, and a failure after the one retry is logged (kb_idle_fail) and the enumeration goes on to E18, where an unresponsive device fails by its own rule (KB-7.5, ADR-0093 D8 item 4, F4).
       Item 3 (SET_IDLE(0) against the device default): KEEP SET_IDLE(0). HID 1.11 7.2.4 (p.62-63): an upper byte of 0 means "the duration is indefinite. The endpoint will inhibit reporting forever, only reporting when a change is detected in the report data";
         the recommended default is 500 ms for keyboards "(delay before first repeat rate)" (p.63). The unit diffs every report against the previous one, so a periodic duplicate carries nothing, and never repeats a key; typematic is the host's (F.4 p.85); it saves
         periodic split transactions through the single TT. The cost (a lost report not repaired within 500 ms) is bounded by the controller's own retry and counted by I1-I5; HK4 reads it, and a corrective release restores the default (one wValue byte). The old
         "the Amiga's input.device repeats" clause is not part of the argument (B2).
   9.4 D5: removed from docs/gate1/domande.md (one line remains); the note is in KB-10.1, O10, F39, section 8.4 above, ADR-0093 D4 item 4 and its not-decided list, and the sitting sheet (one line: he writes ISO or ANSI; if ISO he presses the two keys as
       information). The "not yet asked" wording is gone from the spec, the ADR and the Release Document.
   9.5 REVISIONS: specification revision 3; ADR-0090 A3 draft 3; ADR-0093 draft 3; ADR-0086 A4 draft 2 (one parenthesis of A4.2: the identities of KB-13.5); the Release Document's status, gates table and gate notes.
   9.6 STILL OPEN (for attempt 2 and his ratification): the K range and its exception are his rules (review list item 1); the "100, not 105" total (9.2 C13 (b)) is a rejection of part of a finding and attempt 2 should re-derive it; the decisions of 9.3; the words
       W1-W7; ADR-0086 A4's dependency on R0572 merging first (O5); the Gate 3 readings the spec names (the err-record grammar of steps 17-19, the CMake acceptance of the probe configuration with USB_KBD, that the drives file is ignored without AM_EXT_DRIVES,
       K1's list against the glue's real calls, the exact swap line); nothing was built, so every K-rule behaviour on the real objects (the counts of K2, the symbol k_modifiers under -fno-lto, the frames of K8) is Gate 3's reading, and the specification says so.
