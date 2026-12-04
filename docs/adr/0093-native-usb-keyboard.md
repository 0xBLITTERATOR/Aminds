# ADR-0093 - Native USB Input's keyboard: the virtual keyboard MCU on core 3 and the virtual wire

Status: RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)", draft 5, after the blind Gate 2 (three attempts); placed 2026-11-28 at Gate 3 of R0573 from releases/R0573_USB_Keyboard/docs/adr_0093_draft.txt, unchanged below this status line (releases/R0573_USB_Keyboard/docs/gate2/ratifica.md; docs/gate1_record.md section 11). The dated notes of the Amends table are placed in the amended texts (the packet contract, ADR-0034, ADR-0068, ADR-0075, ADR-0079, ADR-0090), Amendment A3 at the end of ADR-0090 and Amendment A4 at the end of ADR-0086. The draft's status line before the ratification read: "PROPOSED, draft 5 (2026-11-26, the narrow redraft after the blind Gate 2 attempt 3, PASS WITH CHANGES: docs/gate2/review_3.txt; dispositions in docs/gate1_record.md section 11: M1 D16 item 3 and the identities captured before the status line's first puts, M2 D-DEAD item 5 calls usbh_kbd_dead before usbh_dead's publish, M3-M4 the no-store clause is X3 and a mnemonic check, M5 the publication period); draft 4 (2026-11-26, the narrow redraft after the blind Gate 2 attempt 2, BLOCKED on N1: docs/gate2/review_2.txt; dispositions in docs/gate1_record.md section 10: N1 the safety argument of the exception, N2 I1b/I1c, N3-N7); draft 3 (2026-11-26; the redraft after the blind Gate 2 attempt 1, BLOCKED: docs/gate2/review_1.txt, findings dispositioned in docs/gate1_record.md section 9; draft 2 was the redraft after his D3 a and D4 a, docs/gate1/risposte.md). To be put to the blind Gate 2 attempt 2 (the changed clauses; a fresh Sonnet, given this file, specs/usb_keyboard.md revision 5, docs/adr_0090_a3_draft.txt, docs/adr_0086_a4_draft.txt, the ratified ADR-0090 with A1 and A2, ADR-0034 with A2, and not the drafter's reasoning), and then to be ratified by Francesco, BEFORE ANY CODE (ADR-0034 A2.4: each companion text "drafted at the release that first needs it, put to a blind Gate 2 and ratified by him before code"; Manifest 6.3). Texts only: nothing was built, run or verified."
Number: 0093 is free. Checked 2026-11-26 on branch r0573-gate0 (docs/adr ends at 0092-external-drives-board.md), on origin/main and on origin/r0572-gate0
  (git ls-tree: the same last number, 0092): no other branch or file named 0093 at the time of this check. A branch opened later must be re-checked at placing.
Release: R0573, Native USB Input P4 (Roadmap v2.4 9B; NATIVE_USB_INPUT_MILESTONE_STATE.md). Gate 0: docs/gate0_research.md (cited "G0 n"); his answers: docs/gate0/risposte.md; the
  specification: specs/usb_keyboard.md revision 3 (cited "KB-n.m"; "SPEC n" a section); companions: docs/adr_0090_a3_draft.txt (cited "A3"), docs/adr_0086_a4_draft.txt (cited "A4"),
  docs/gate1_record.md (cited "the record").
Model: drafted on Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (G0 6; Q10 a). No deviation. No subagent ran. No source outside the repository and the pinned text layers was read.
Grades: those of the specification ([PRIMARY], [AHRM], [REPO], [OBS], [HYP], [INF], [CONV], [EXT]); each decision below names the KB statements it takes its grade from. A decision
  that carries no KB number is stated as the session's design choice with its reason (Manifest 7.2).
His decisions that bind it (premises, not reopened): ADR-0034 Amendment A2 (variant D: "the Pi decodes HID on core 3", one input source per image, B the default until P6); ADR-0090 RATIFIED
  2026-11-23 with A1 (2026-11-24) and A2 (2026-11-25); "decisione b" (Circle consult-only); Q1-Q10 and N1-N7 as recommended; D1 "a: solo tastiera (Recommended)" and D2 "a: rinvio a P6
  (Recommended)" of 2026-11-26 (docs/gate0/risposte.md); D3 "a: rinvio a P6 (Recommended)" and D4 "a: dischetto con la Shell (Recommended)" of 2026-11-26 (docs/gate1/risposte.md); "ok avvia automaticamente e non chiedermi conferma"; "dobbiamo ridurre al minimo e all'essenziale i run sulla board"; his rule of
  2026-11-25 (every foreseen failure of a sitting injected on the PC before an image is delivered).
What is NOT yet his and is put to him with this text: every decision D1-D18 below marked [CONV] or [INF] in the specification (the session's choices, "each for him to ratify or change with the ADR",
  record section 2); the Amends table; and, through A3, the K range (see D5).


SCOPE
-----

All of it compiled only with AM_CORES_USB_KBD (the build option AMINDS_USB_KBD, OFF by default, D2): every image built without it is byte-identical to the same image built from the base (KB-3.8).
- src/hal/rpi4/usb_kbd.c (new): the glue, the virtual keyboard MCU's core-3 half (KB-6).
- src/hal/rpi4/usb_cells.h, usb_host.h, usb_xhci.c, usb_enum.c, usb_worker.c, usb_boot.c(.h), kbd_input.c, main.c (the status line's input block only), CMakeLists.txt: every added line under the macro
  (KB-2). The frozen checks that pin the drain, the structure and the units' absence from Pi images are amended where they live (KB-12).
- the keyboard's six units, src/hal/usbhid/ (am_hid_report, am_kbd_state, am_packetizer, am_hid_mount; am_keymap and am_hostmap on core 0): LINKED, NOT EDITED (KB-5.4).
Not touched: src/machine/, include/aminds/, reference/, src/hal/am_input_bridge.c, the packet frame (the fields {ver, seq, type, arg, chk}, the codes), the keymap and the units' behaviour,
the Oracle, the Frozen Reference, the firmware, the default images, the shipped image (kernel8-r0569-shipped.img) and the rollback (kernel8-r0565-shipped.img) (KB-1.3, KB-12.9).


CONTEXT
-------

1. WHAT IS OWED. ADR-0034 Amendment A2 adopted variant D (the core-3 worker decodes HID and emits the same frames from the same units into an in-memory link) and, in A2.4, NAMED and did not decide
   the texts that P4 owes: the packet contract's link layer (section 1), who sends STATUS attached and whose lock it is (section 3), the codec comment (section 6); ADR-0068 D4 and A1.D3 and ADR-0034
   D4's "over UART (baseline) or SPI" (core 0's drain of the link); ADR-0086's wording of the producer (A4's); the Caps Lock LED; the keyboard's part of A1.2 (13) and (16); the drain-shaping checks
   and R0566's row M6. The memory of the link, the shape of the glue and the keyboard's USB class requests are decided nowhere yet. ADR-0090 (P3) built the host stack, armed the HID endpoints,
   counted their reports and decoded nothing ("it decodes nothing", D11.2; "No SET_IDLE and no SET_PROTOCOL in P3", D11.4's A2 note); P4 keeps "the decode, the boot protocol and the virtual wire"
   (D11.2's H23). [REPO]
2. WHAT P4 IS, BY HIS D1 a. The keyboard alone. Mouse, joystick, DEV_STATUS once a second, the pointing sample at least every 8 ms, the report-descriptor walk and the Competition Pro's two identities
   are P5's (KB-1.2); reports of every non-keyboard interface stay counted and dropped as P3 ships them. The USB image carries no DF1-DF3, by his D2 a (KB-1.4; A4.5).
3. WHAT THE SHAPE OF THE PROBLEM IS. Four things are new at once on core 3 and core 0: (a) code that is not the host stack (the six units) runs in the worker's time, under a rule set written for the
   stack (A3: the K range); (b) a memory link between cores that carries bytes, not events (this ADR); (c) a control transfer with a data stage OUT, which no encoder of P2/P3 can send (D9);
   (d) a change of core 0's per-line machine code (the drain's body), which is rule L's business (D14). The units' own behaviour (ErrorRollOver, the Ctrl fold, the first-report rule, Caps Lock, the
   reset combo) is unchanged and is not decided here (KB-6.12).
4. WHAT THE GATE 1 READING FOUND (record section 3), as it bears on this ADR: the worst report is 20 frames, 100 bytes (draft 2 said 21 and 105: Gate 2 attempt 1 corrected the modifier edges to 7; the second RESET it counted is not reachable, KB-6.7), not Gate 0's "about 14" (NEW-5; D7); an unwritten tables cell reads as zeros and
   types the grave key with no error (NEW-6; D4); a STALL to E17/E18 must be handled before usbh_ctl_result_retry, which would abandon the device (NEW-4; D8); after a dropped report the unit's previous
   state would be wrong (NEW-8; D7); a board-hash image with the wire cannot be built by lifting R0568-4 and is P6's by his D3 a (NEW-2; D14 item 5).


DECISIONS
---------

D1 - The virtual keyboard MCU on core 3: the six units unchanged, one new glue file (THE SESSION'S CHOICE [CONV]; ADR-0034 A2.2 (3))
  1. The virtual keyboard MCU is the units plus one glue file, usb_kbd.c, running inside core 3's worker: its state (one am_hid_report_t, am_hid_mount_t, am_kbd_mcu_t, am_packetizer_t, a 128-byte
     stage, the LED fields, the pointers to the cells) lives in usbh_state, about 340 bytes, sizeof(usbh_state_t) % 128 == 0 kept; the unit objects and usb_kbd.o define no .data, .bss or .rodata, but for the ONE named exception of D5
     (KB-4.7, KB-4.8, KB-5.7, KB-6.1). The units are called with the tables of D4 and with four glue callbacks (KB-5.6, KB-6.5).
  2. Core 3 calls no function of the port, a model, a seam, the menu or the bridge; its only output toward the guest is the wire (D3). The invariant "no physical input driver directly changes CIA
     state" holds as ADR-0034 A2.2 (2) restates it. T-K-NAMES scans usb_kbd.o's undefined symbols (KB-5.5).
  3. THE STATUS FRAMES: the glue is the producer of STATUS (D11). The first frame of the stream is STATUS attached, published at the first keyboard mount (KB-6.3), not at "link bring-up"; with no
     keyboard no frame is produced and kbd_present stays false.
  4. Two keyboard interfaces share one report state, one mount table and one MCU, as the RP2040's single g_hid, g_mount, g_mcu do: spurious edges are possible and are registered, not fixed
     (KB-6.11, R-USB-KBD-MULTI).
  Grades: [CONV, REPO]. Reason: the units are the one copy both producers build (ADR-0034 A2.3), so the keyboard's behaviour cannot drift; everything new is glue.

D2 - The build option, its refusals, the one input source (THE SESSION'S CHOICE [CONV]; KB-3)
  1. AMINDS_USB_KBD (CMake option, default OFF) defines AM_CORES_USB_KBD=1; the macro begins AM_CORES so that tests/r0542_frozen_view.py resolves it OFF in the files it views (KB-3.1) [REPO,
     the mechanism ADR-0090 D2.1 uses].
  2. R0573-1 (FATAL_ERROR, in the file's form, naming the fix): AMINDS_USB_KBD without AMINDS_USB_HOST is refused (KB-3.2).
  3. R0568-6 (USB_HOST with CORE0_PROBE) is lifted for AMINDS_USB_KBD only (condition "... AND NOT AMINDS_USB_KBD"); the amending text is A3.2 (2) (KB-3.3). R0568-4 (USB_HOST with BOARD_HASH) is
     NOT lifted (his D3 a): see D14 item 5. R0568-1, -2, -3, -5, R0572-1 and the computed default of AMINDS_EXT_DRIVES are unchanged; no refusal is added for the drives (KB-3.5; his D2 a).
  4. ONE INPUT SOURCE PER IMAGE (ADR-0034 A2, A5): with the option kbd_input_poll has the wire body and no reference to uart0_getc_nb; without it, the UART body and no reference to the wire's cells.
     No option selects "the UART path", so no refusal exists for "the wire with the UART path". The R0422 bring-up stage's kbd_ingest_loop is not a Kickstart path and is unchanged; UART TX is
     untouched; with the option on UART0 RX is not read by the guest path (KB-3.6, KB-1.6).
  5. The banner token " usb-kbd=on" follows " usb-host=on" and precedes " disk=" (KB-3.7).
  6. With the option OFF every image (F, H, bootstrap default, R0567's probe, the core-0 probe, the USB-host image) is byte-identical to the base B, kernel8.img and the ELF, by R0566's differential
     method; no default ELF holds a symbol of the wire (T-ID). With it ON exactly two images change: F + USB_HOST + USB_KBD and the same with CORE0_PROBE; the USB-host-only image does not (KB-3.8, KB-3.9).
  7. Sources and flags: usb_kbd.c and the four unit objects (am_hid_report, am_kbd_state, am_packetizer, am_hid_mount) take the worker's compile options and add -fno-tree-loop-distribute-patterns and
     -fno-optimize-sibling-calls (a call through a pointer in tail position stays a blr; K2 counts br as well); am_keymap.c and am_hostmap.c are core 0's, outside the K range but for the ONE function of D5, and take
     -fno-lto (KB-3.10).
  Grades: [CONV, REPO]. Reason: the shape ADR-0090 D2 chose for the host option, extended by one option that needs it.

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A1.1; Amends row D1, D3 item 1, D6) The virtual MCU of D1 and the wire of D3 have THREE TENANTS (the keyboard, the mouse, the pad), one producer (core 3), one consumer (core 0), one packetizer, one SEQ stream, one stage and one publisher; no new wire cell. D1 item 3's "pointing duties are P5's" is realised by A1.4 (the mouse carries the 8 ms floor and the 1 s DEV_STATUS repeat; the pad carries neither). The text of D1, D3 and D6 is not removed.

D3 - The virtual wire: three cells, a byte ring, whole frames only (THE SESSION'S CHOICE [CONV]; KB-4.1-4.4; packet contract section 1)
  1. usb_cells_t gains, under AM_CORES_USB_KBD, three cells after logr (the block grows from 8,960 to 10,368 bytes; without the macro it is as R0568 froze it):
       kbw  at 8,960, 640 bytes: writer core 3, reader core 0: wr (uint32, bytes written, free-running) at 0, reserved to 128, data[512] at 128;
       kbr  at 9,600, 128 bytes: writer core 0, reader core 3: rd (uint32, bytes consumed) at 0, reserved to 128;
       kbt  at 9,728, 640 bytes: the tables (D4), writer core 0 BEFORE ctl.start, reader core 3.
     Each cell is 128-byte aligned, a multiple of 128 bytes, ONE (writer, reader) pair, no other object on its lines, its offsets and sizes _Static_assert'ed (KB-4.1). kbw and kbt are multi-line cells:
     ADR-0075 D5's two-line rule, as ADR-0090 D6.4 already amends it for ctl, stat, logw and logr, is amended in the same way for these two (Amends table).
  2. The wire is a byte ring of 512 bytes (102 whole frames and 2 bytes); indices are free-running uint32, a byte's position is index & 511, free = 512 - (wr - rd) (KB-4.2). The derivation fixes
     only a minimum, one worst report (D7: 100 bytes), which the arm test enforces; 512 is a convention, the smallest power of two that holds four worst reports (400), so that a core 0 a few milliseconds late never reaches the
     room test (any power of two from 256 up would be correct; changing it touches the constant and the layout assertions only); the downstream port queue holds 4,096 events, so core 0's drain is never the limit.
  3. Producer (core 3): ldar rd, check room, plain stores into data[], then ONE stlr of wr advanced by the bytes written, after the data stores. Consumer (core 0): ldar wr, read the bytes, THEN
     stlr rd. No read-modify-write instruction on any cell (U8); no cache maintenance on the cells (Normal Write-Back, Inner Shareable, coherent: ADR-0090 D6.4) (KB-4.3).
  4. Frame discipline: only whole 5-byte frames are published, so wr is always a multiple of 5 (mod 2^32, as I1 states it) and the consumer never sees a half frame by construction; the bridge's resync stays a
     defence, not a path (KB-4.4).
  5. DECISION [CONV; a decision and not an inference, Gate 2 attempt 1, C11 item 6]: the link is unidirectional for frames, core 3 to core 0. kbr.rd is the consumer's index, FLOW CONTROL for the producer (it tells core 3 how much
     room the ring has), not a data channel and not the packet contract's "reserved reverse channel" (a future keyboard-LED write), which stays reserved and unused. Reason: under D the LED is a USB request issued by core 3 from its
     own state (D10), so nothing needs to travel from core 0 to the producer but its index. The words the contract carries: W2 below.
  6. The cells' stat counters: stat gains kb[21] (uint32) in its reserved bytes, the member's size unchanged, through the same seqlock (KB-4.6, D15).
  Reason for the cell shape: the wire's cells are the log ring's twin in the same direction (usb_cells.h:70-85; ADR-0090 D6.4). Reason for a byte ring and not a frame ring: the unit under the
  packetizer emits bytes through one callback (am_pkt_tx_fn); the glue stages them and publishes whole frames (D7).

D4 - The tables: core 0 builds them, core 3 reads them behind a magic word (THE SESSION'S CHOICE [CONV]; KB-4.5, KB-5.6, KB-10.1)
  1. On the success path of usb_boot_run, after ctl is filled and BEFORE the store-release of ctl.start, core 0 builds the two 256-byte tables into kbt with am_keymap_build(keymap, AM_KEYMAP_ISO)
     and am_hostmap_build(hostmap), stores kbt.form, then stlr kbt.magic = 0x4B425431 ("KBT1"). On a FAIL path (start = 2) no table is built; no boot marker is added (the status field's " kb:" is
     the witness) (KB-10.1).
  2. Core 3 reads kbt.magic after ldar of ctl.start (the ctl cell's own pattern). If it is not 0x4B425431 at usbh_kbd_init the glue is DISABLED: one note record (what=kbt), kb counters 0, no keyboard
     pipe flagged, the host stack otherwise unaffected (KB-4.5, KB-6.2).
  3. Reasons: core 0 may use memset and the const tables, so the per-report units contain no 256-byte table and U4's ".rodata size 0" stays word for word for the units' objects (G0 4.2 (i); the one 8-byte table the unit am_hid_report itself reaches is D5's named exception); an unwritten cell reads as zeros and
     a zeroed keymap maps every usage to Amiga code 0x00, the grave key, which would type with no error, hence the magic (record NEW-6).
  4. The form factor is the RP2040's constant, AM_KEYMAP_ISO (firmware/rp2040/src/main.c:74, 506-507 [REPO]). Whether his keyboard is ISO or ANSI is INFORMATIONAL, NOT A DECISION and not a question to him (the question check,
     docs/gate1/question_check_d5.txt): the ISO table is a strict superset of the ANSI one (two usages more, no collision), so with ISO no keyboard loses a key and no answer changes this ADR, the specification or the image; the
     sitting sheet has him write "ISO" or "ANSI" for the register. The two tables differ in exactly two usages (HID 0x32 -> Amiga $2B, HID 0x64 -> Amiga $30; src/hal/usbhid/am_keymap.c:113-116, :130-135; AHRM node019A), and
     HUT 1.7's footnotes (5, 9, 10) say why the superset is the safe one: an ANSI keyboard may send usage 0x32 for its backslash, and 0x64 is the AT-102 key near the Left Shift (KB-10.1).
  Grades: [CONV, REPO]; No Magic: the constant 0x4B425431 has the reason of item 3.

D5 - The worker rule set: what this ADR leaves to ADR-0090 A3 (KB-5)
  This ADR does NOT decide the rules under which the units run on core 3; ADR-0090 Amendment A3 does (the K range, K1-K9 and ONE NAMED EXCEPTION, U3's clause, U4's and U10's .rodata clauses for the K range, U12's chain,
  R0568-6's lift, clause (c) of D16.3). This ADR depends on A3 as follows: the units can run on core 3 only if A3.1 is ratified or a rule set he names instead admits them (KB-5.1: the units call through function pointers,
  which U6 forbids; the glue forms four function addresses, which U10 forbids; and the unit am_hid_report calls am_keymap_modifier, a function of the tables' file that reads an 8-byte static const table, which U3, U4 and U10
  forbid). THE EXCEPTION, stated here so that he ratifies it with this ADR and not only with A3 (Gate 2 attempt 1, B1; KB-5.7): the K range admits ONE function of am_keymap.o, am_keymap_modifier (a leaf), and ONE read-only
  8-byte object, k_modifiers, through ONE adrp (read as the adrp's page plus the lo12 of the consuming add or load); nothing else of am_keymap.o, nothing of am_hostmap.o, no other .rodata address. WHY IT IS SAFE (Gate 2 attempt 2, N1): the object is static const and is read by one leaf with one load and NO store instruction (the ELF check, X3, MK7d), at the fixed link address (link.ld:38), by core 3 on core 0's own page tables with MMU and caches on (smp_entry.S:154-175); NOT because of the linker's read-only segment, which carries no behaviour (link.ld:20-28; mmu.c maps flat): the property is the code's, not the MMU's. D4's "no .rodata on core 3" therefore gains one named 8-byte read-only exception (Consequences).
  The alternative (core 0 builds that table too) cannot remove the unit's call and was weighed and rejected in A3.1 and KB-5.7. If A3.1 is refused, nothing of D1-D4 and D6-D18 changes in substance, and the release returns
  to Gate 1 (A3, Consequences). The point the first blind Gate 2 was asked to decide is A3's: whether a second range is a change of the rule set's CONTRACT (O4 of the specification); attempt 1 judged it a change of the
  LIST, on condition that B1, C2 and C3 be repaired (they are in A3 draft 3); the judgement is his to ratify.

D6 - The glue: mount, the report path, the callbacks (THE SESSION'S CHOICE [CONV]; KB-6.2-6.5, 6.10, 6.12-6.13)
  1. usbh_kbd_init is called once by core 3 after it reads ctl.start == 1 and before its first poll; it checks the magic, initialises the units, and starts with the LED dark (KB-6.2).
  2. A KEYBOARD PIPE is the first interrupt-IN pipe of an armed HID interface with class/subclass/protocol 3/1/1, the glue enabled, and SET_PROTOCOL(boot) completed with CC_SUCCESS (D8); its pipe
     record's kbd flag is 1. At E16, BEFORE the pipes are armed, usbh_kbd_mount runs for each keyboard pipe: for the first interface it initialises the report state and publishes STATUS attached
     (a second interface's add returns false: no frame), then queues the LED job (D10) (KB-6.3).
  3. A report: in usbh_pipe_event, for CC_SUCCESS or CC_SHORT on a pipe with kbd == 1, AFTER the existing count, length and civac of the report buffer and BEFORE the re-arm: (a) length != 8 is
     counted (kb_short) and nothing else; (b) the 8 bytes are copied to a private array on the stack, and the order "copy, then re-arm" is a rule (the re-armed TD reuses the buffer); (c) a
     report of an unmounted interface is counted and dropped; (d) the units are fed with the tables of D4; (e) the LED check (D10); (f) publication (D7); (g) the arm decision (D7) (KB-6.4).
  4. The four callbacks (usbh_kbd_cb_key, _host, _emit, _tx) are static to usb_kbd.c, formed in usbh_kbd_init only: init stores the key callback and the host sink in usbh_state (the other two are stored in the units'
     own state by their init calls), so a report only LOADS them and K3's "formed in usbh_kbd_init and nowhere else" holds (KB-6.1, KB-6.2; Gate 2 attempt 1, C1). cb_tx appends to the 128-byte stage; a byte beyond it is not
     stored and sets stage_over (a callback calls nothing of the worker); the entry point resets the stage FIRST, then raises DEAD "kbd" by a runtime guard (a new DEAD why, appended), from the entry points only and never
     from usbh_kbd_dead's closure; the case cannot arise for any report, legal or not (KB-6.5, KB-6.7: the counts use only structure).
  5. Reports of interfaces that are not keyboard pipes are counted and re-armed exactly as P3 shipped; no code of usbh_pipe_event changes for them (KB-6.10). The glue sends no frame but through the
     packetizer and writes no byte of the wire but in D7's publication (KB-6.13).
  Grades: [CONV, REPO].

D7 - Publication, backpressure, the drop (THE SESSION'S CHOICE [CONV, INF]; KB-6.6-6.9)
  1. PUBLICATION. At the end of each call that can stage frames (mount, unmount, report, dead) the staged group is published as ONE unit: if the group fits (stage_n <= free) its bytes are stored and
     wr is advanced by one stlr; otherwise the WHOLE group is dropped, kb_drop counts its frames, and am_hid_report_init is called (KB-6.6).
  2. Reasons: a frame cut from the middle of a report is worse than a whole report lost (the packetizer's SEQ values already spent make the loss a gap, which the bridge answers with a release-all,
     "today's documented answer to a lost packet"); after a drop the unit's previous-report state would still list keys the guest was just told were released, so it is re-initialised and the next
     report MAKEs every key still held.
  3. Worst report: at most 6 key releases + 7 modifier edges (the two Ctrl bits fold into one Amiga Ctrl) + 6 key presses = 19 frames, plus at most ONE RESET (the unit re-arms the combo only on a release, and the four steps
     put every release before every press) = 20 frames = 100 bytes (KB-6.7; Gate 0's "about 14" is withdrawn, and so is draft 2's 21 frames and 105 bytes: Gate 2 attempt 1 counted 7 edges correctly and a second RESET that the
     unit cannot emit; the review's total of 105 is not kept because its derivation does not hold). The stage is 128 bytes.
  4. BACKPRESSURE IS THE RULE, THE DROP THE COUNTED LAST RESORT: a keyboard pipe is armed only if free >= 100 bytes, at each of the three arm sites of the code (the first arm at E16, the re-arm after a report and after
     CC_MISSED, the arm after J_EPRESET: KB-6.9); otherwise the pipe record's held flag is set (kb_hold, once per episode) and the pipe is NOT armed; usbh_worker_step polls the held pipes each step and arms them when room returns. A held pipe has no TD outstanding: the device NAKs and keeps its report
     (xHCI: no TD queued, no transaction; read on the board only if it ever happens, F7). Removal, disarm and J_EPRESET clear held (KB-6.8, KB-6.9).
  5. With ONE keyboard interface armed the guarantee holds and kb_drop stays 0 (I4); with two it is not joint and a drop is possible (R-USB-KBD-MULTI).
  6. Stated consequence: a drop that carries a Caps Lock edge leaves the unit's lock and the guest's lock different (release_all BREAKs $62 if held); the drop is a defect path, expected at 0, and is
     not repaired (R-USB-KBD-DROP). The group that carries STATUS detached (unmount, disarm, DEAD) is the one a drop is not expected for while the pipe is ARMED (the arm test keeps 100 bytes free); for a HELD pipe (D7 item 4) the ring can be nearly full at a removal and the group may be dropped; if the ring is full anyway, keys stay down with no frame ever sent, kb_drop counts it and the
     reader FAILs on kb_drop > 0 (KB-6.6).

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A1.2, A1.3; Amends row D7 items 1-5 and KB-6.6, KB-12.5) The arm decision is PER KIND (a mouse pipe 15 bytes, a pad pipe 5, a keyboard pipe 100) and every refusal of the arm test is a HOLD; the room tests that spend no SEQ value (a mouse report 15, a pad report 5, the floor and the repeat 15 after N-3) and the mouse's one-slot pending report are A1.2; the shared publisher returns {published, dropped}, is extern, and no longer counts kb_fr and kb_drop or resets the keyboard's unit (the keyboard's four entry points do, from its return): A1.3, behaviour-preserving, proved by R0573's T-KBD and T-CELLS re-run on the candidate. D7's text is not removed.

> **[Annotated by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.3; SPEC OP-7.5, OP-11; Amends row D7, D15) In an image built with AMINDS_USB_PAD a pad pipe's arm need (5 bytes) is unchanged; a pad report that finds no room is stored and its frame deferred (the dirty flag; px_defer, px_flush in px[16]) instead of discarded. D7's text is not removed.

D8 - The class requests: SET_IDLE, then SET_PROTOCOL(boot), before any pipe is armed (THE SESSION'S CHOICE [CONV]; KB-7.1-7.5, 7.9; HID 7.2.4, 7.2.6, F.4, F.5)
  1. After SET_CONFIGURATION (E14) and the report descriptors (E15), and BEFORE E16 arms any pipe, for each armed pipe with class 3/1/1 the enumeration job sends step E17 SET_IDLE then step E18
     SET_PROTOCOL(boot) on that interface; the first report is therefore a boot report. The Competition Pro's descriptor path (E15, U7) is untouched (per-keyboard-interface only).
  2. SET_IDLE: 0x21, 0x0A, wValue 0x0000 (duration 0, indefinite; report ID 0), wIndex = the interface, wLength 0. SET_PROTOCOL: 0x21, 0x0B, wValue 0 (boot), wIndex = the interface, wLength 0
     [PRIMARY HID 7.2.4, 7.2.6]. The order idle-then-protocol is not stated by the specification (H7 asks only for a Set_Protocol after configuring) and nothing depends on it [CONV].
  3. WHY IDLE 0, and not the keyboard default of 500 ms (HID 7.2.4 p.63) - A DECISION of this draft for his ratification (Gate 2 attempt 1's list, item 3): an upper byte of 0 means the endpoint reports only on a change (HID
     7.2.4 p.62-63), which is what am_hid_report's diff consumes, so a periodic duplicate carries no information; the unit never repeats a key (one MAKE per press, one BREAK per release, no timer); HID gives typematic to the host
     (F.4 p.85) and what the guest does with a held key is the guest's own behaviour, on which no statement here depends (drafts 1-2's claim that "the guest's input.device repeats from the MAKE code", with AHRM node0199, is
     DELETED: node0199 carries no word on repeat; Gate 2 attempt 1, B2). It saves periodic split transactions through the single TT. Cost: a report lost between controller and unit is not repaired by a duplicate within 500 ms;
     the controller retries a failed interrupt transaction itself and every loss path of the ring is counted (I1-I5). If HK4 reads a stuck key with I1-I5 holding, a corrective release restores the default (one wValue byte; KB-7.4).
  4. E17 (SET_IDLE) NEVER COSTS THE KEYBOARD - A DECISION of this draft for his ratification (Gate 2 attempt 1's list, item 2): SET_IDLE is not required of the host (HID 7.2 p.61 footnotes mark Get_Report and, for boot devices,
     Get_Protocol and Set_Protocol as required; F.4 p.85 names Set_Idle only as an option for typematic timing; F.3 p.84 makes Set_Idle a duty of the DEVICE). A STALL is logged (kb_idle_stall), not retried, not an abandon, the
     interface still driven, and TOLERATED as a nonconforming device's answer, not a "valid answer". Any other completion code takes usbh_ctl_result_retry's rule once (one retry, err record of step 17); after the retry fails E17 is
     logged (kb_idle_fail) and the enumeration CONTINUES to E18. A STALL to E18 means "not driven as a boot keyboard" (H6): logged (kb_prot_stall), HID record USBH_HID_SKIP, note what=kbdproto, kbd stays 0, the device is
     kept. A STALL is handled BEFORE usbh_ctl_result_retry (which returns -1 for it). Any other completion code on E18 takes that function's existing rule (one retry, then abandon of the device) with the err record of step 18. Behind the TT a transaction error is reflected as a STALL, so a STALL behind the TT
     is not separable from the device's own answer; both are taken as the device's answer, and HK1 reads the receiver. The 1 s wait for a disconnect is E15's alone (KB-7.5).
  5. A device that offers only the report protocol is not driven (KB-1.5).
  Closes R-USB-HID-CLASSREQ (D17).

> **[Amended by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (ADR-0090 A4.5, A4-N6; SPEC MJ-6.1, MJ-6.3; Amends row KB-7.1, KB-7.5) D8 item 1's E18 condition (class 3/1/1) gains the class 3/1/2: a boot MOUSE is sent SET_PROTOCOL(boot) and driven only if it completes; a STALL is not retried; E17 (SET_IDLE) stays for 3/1/1 only. The text of D8 is not removed.

D9 - The control OUT data stage: three new functions beside the frozen ones (THE SESSION'S CHOICE [CONV]; KB-7.6-7.8, 7.10; xHCI Table 4-7 p.193, Tables 6-26 to 6-29 p.431-433)
  1. Today's encoders cannot send a control OUT with a data stage (usbh_trb_setup writes TRT IN whenever wLength != 0, usbh_trb_data writes DIR IN, usbh_ctl_begin cleans nothing before its doorbell).
     They and their frozen literal tests (T-ENC-U) are NOT changed. Added: usbh_trb_setup_out (Transfer Type 2 when wLength != 0, else 0), usbh_trb_data_imm (immediate data, DIR 0, IDT 1,
     Length 1..8, TD Size 0, no ISP, no IOC, no chain), usbh_ctl_begin_out (Setup, Data, Status DIR IN with IOC, one TD set on the slot's EP0 ring, one doorbell, no buffer, no civac; the data is in the
     TRB, which the ring commit cleans like every TRB, ADR-0090 D6.2; the op's fields wlen = 0, has_data = 1, dout = 1, dout being the op record's reserved byte rsv0 named under the macro) (KB-7.6).
  2. The literals (hand-derived in KB-7.7, typed into T-ENC-K without the encoders' constants): SET_IDLE Setup dw0 0x00000A21, dw3 0x00000840|cyc; SET_PROTOCOL(boot) Setup dw0 0x00000B21, dw3
     0x00000840|cyc; SET_REPORT(Output, 0x02) Setup dw0 0x02000921, dw1 0x00010000, dw3 0x00020840|cyc, Data dw0 0x00000002, dw2 0x00000001, dw3 0x00000C40|cyc, Status dw3 0x00011020|cyc.
  3. usb_host.h gains RT_H2D_CLS_IF 0x21, RQ_SET_REPORT 9, RQ_SET_IDLE 0x0A, RQ_SET_PROTOCOL 0x0B, TRB_TRT_OUT 2 (RQ_SET_CONFIGURATION is also 9: a different request type, no confusion) (KB-7.8).
  4. The step numbers: E17 = SET_IDLE, E18 = SET_PROTOCOL, E19 = SET_REPORT (the LED), as the err records' step field; E16 stays the arming (KB-7.9).
  5. SET_REPORT's wValue is the report type in the high byte (2 = Output) and the report ID in the low byte (0: the boot descriptor has no Report ID); wLength 1. HID does not say what a boot keyboard
     does with a Set_Report whose wLength is not 1; P4 sends only 1 (KB-7.10).
  6. The stale page citation of usb_host.h:161, :166 and usb_xhci.c:154 ("Table 6-26, p.441"; the table is at p.431-432) is a comment-only correction at Gate 3 (SPEC 19.2).
  7. THE DIRECTION INFERENCE (Gate 2 attempt 1, C4). usbh_enum_xfer_event's fail_dir (the direction of the failing stage, handed to Clear_TT_Buffer's wValue bit 15 behind a TT, USB 2.0 Table 11-18: 1 = IN, 0 = OUT) assumes an IN
     data stage; for SET_REPORT both its values would be inverted. It is corrected under the macro: setup 0; data stage (dout ? 0 : 1); status stage (has_data ? dout : 1); with dout == 0, every frozen op's value, the result is
     today's (T-ENUM goldens unchanged). The recovery path of a failing OUT request is the xfer op's own (Reset Endpoint, Clear_TT_Buffer, Set TR Dequeue; or Stop Endpoint, Set TR Dequeue); no recovery code is added (KB-7.6;
     the draft-2 statement "no new recovery code", which named J_HUBCHG's path as the precedent, is withdrawn).
  Grades: [PRIMARY] for the field positions, [INF] for the arithmetic, [CONV] for the placing.

D10 - The Caps Lock LED (THE SESSION'S CHOICE [CONV]; ADR-0034 A2.2 (3), his Q8 a; KB-8, KB-11.3, KB-11.5)
  1. The lock is am_kbd_mcu_t.caps_locked on core 3 (the virtual MCU owns it as the RP2040 does: AHRM node0175); the LED is a host-facing function of the virtual MCU and the guest sees nothing new.
     The AHRM documents no host-to-keyboard LED command (KB-8.1).
  2. After each report's feed (not each edge), and at mount, if the lock differs from led_want, led_want takes it and, for every mounted keyboard interface with no J_KBDLED queued or running, a
     J_KBDLED job is pushed. The job reads led_want WHEN IT STARTS, so a change while a request is in flight coalesces (the last wins) by construction (KB-8.2).
  3. The request: SET_REPORT, 0x21, 0x09, wValue 0x0200, wIndex the interface, wLength 1, one data byte 0x02 (Caps Lock on) or 0x00 (off); the other LEDs and the constant bits are 0 (absolute output
     items) [PRIMARY HID App. B p.69-70, 7.2.2, App. C p.72, F.3 p.84], through usbh_ctl_begin_out, step E19 (KB-8.3).
  4. It is sent once at every mount (after the class requests) with the unit's CURRENT lock: a replugged keyboard starts dark (AHRM node0177) and the unit's lock persists across a detach (KB-8.4).
  5. A STALL, a transaction error, a timeout or a halted EP0 is logged ONCE and NOT retried (the LED is cosmetic and host-facing): kb_led_stall or kb_led_fail, one note record USBH_NOTE_LED; the
     keyboard's interrupt pipes are not disarmed by an EP0 error on the LED. The recovery of the control endpoint is the xfer op's own (Reset Endpoint, Clear_TT_Buffer to the parent's TT with the direction of the failed
     stage, Set TR Dequeue; or Stop Endpoint and Set TR Dequeue), with fail_dir corrected for an OUT data stage (D9 item 7): no recovery code is added, its input is corrected (KB-8.5, KB-7.6).
  6. A device removed while the request is in flight is handled by the removal path first; the job purge gains J_KBDLED beside J_HUBCHG and J_EPRESET (KB-8.6).
  7. While the menu is open the lock keeps moving on core 3 and the LED follows; at close the guest's lock is pushed to agree with the MCU's (ADR-0086 D2.6 as A4.3 restates it) (KB-8.8).
  8. WHETHER THE LED LIGHTS is a property of the keyboard (and, for a wireless one, its receiver); the log cannot separate "acknowledged and lit" from "acknowledged and ignored" (R-USB-KBD-LEDDEV,
     F14, NOT SEPARABLE); HK2 is read by his answer (KB-8.7).

D11 - Hot-plug, removal, DEAD (THE SESSION'S CHOICE [CONV]; KB-9)
  1. UNMOUNT: usbh_kbd_unmount is called for each keyboard pipe where the removal path has stopped the slot's endpoints and before the slot is freed (children first, deepest first, ADR-0090 D12.4).
     If the mount table's remove returns true (the last keyboard interface): the report state is initialised and STATUS detached is published; the bridge's release_all then BREAKs every held code
     and sets present false, so a removal cannot strand a key (packet contract section 3). kbd and held are cleared and the pipe is not re-armed (KB-9.1).
  2. A Transfer Event for a gone slot is counted (stat.late) and dropped (ADR-0090 D12.4); no report is fed after the unmount (KB-9.2).
  3. A keyboard pipe DISARMED by the controller-error path (USBH_ACT_DISARM, the pipe reset limit) while the device stays enumerated is unmounted: the keyboard is from then on functionally gone,
     and keys must not stay down. A disarm is permanent for the device's life as P3 ships it (KB-9.3).
  4. Rule 1 of ADR-0090 A2.1 (a connection change on a live child whose port is no longer enabled is a detach then an attach) takes the same path: unmount, fresh enumeration, mount: STATUS detached,
     STATUS attached, the LED re-sent. A replugged keyboard: STATUS attached clears the bridge's held set, the unit's report state is reset, the MCU's lock persists (KB-9.4, KB-9.6).
  5. DEAD: before the worker idles for ever, usbh_kbd_dead (called BEFORE usbh_dead's own usbh_publish, so that the one DEAD snapshot holds the unmount frame's counts; KB-9.5, Gate 2 attempt 3, M2) unmounts every mounted keyboard pipe, best effort (a frame is published if the ring has room), so that keys do not stick while "the machine
     keeps running and only input is lost" (Roadmap, Core 3). A core 3 that hangs WITHOUT reaching DEAD writes nothing: keys held at that instant stay down in the guest (R-USB-KBD-STALL, registered,
     not fixable from core 0 without a second writer on the wire) (KB-9.5).
  6. J_EPRESET of a keyboard pipe is unchanged: the pipe is re-armed under D7's rule; the unit keeps its state (KB-9.7).

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A1.5; Amends row D11 and KB-9.5) The removal path, the disarm and rule 1 unmount a mouse or pad pipe as a keyboard pipe (usbh_ptr_unmount, DEV_STATUS 0x00 for the last mouse interface, 0x02 for the last pad interface, no SW_STATE(0)); DEAD calls usbh_kbd_dead, THEN usbh_ptr_dead (which first discards a parked mouse report), both before usbh_dead's own publication. D11's text is not removed.

D12 - Core 0's drain (THE SESSION'S CHOICE [CONV]; KB-10.2-10.6)
  1. kbd_input_poll, under AM_CORES_USB_KBD, replaces its UART loop by: w = ldar kbw.wr; r = kbr.rd (core 0's own word, plain load); n = w - r, capped at 16; for each of the n bytes
     am_input_bridge_byte(&g_bridge, kbw.data[(r + i) & 511]); then stlr kbr.rd = r + n; wire_rd += n. The loop is INLINE in kbd_input_poll (no new function, so the component-observation groups and the
     call sites keep their names); the menu's host-group step follows as today (KB-10.2).
  2. 16 = the PL011 FIFO's depth, so the worst cost per call equals today's; the remainder waits for the next call (28,300 calls a second against a few hundred bytes a second at most).
  3. Nothing else of core 0 changes: ks_drain (audio first, "ORDER IS NORMATIVE"), hal_wait_cb, ks_field, the four sinks, R0564's filter, the port, the boundary, the record sink, the bridge (src/hal/
     am_input_bridge.c is not edited) (KB-10.3). Core 0 calls no function of usb_*.c from the drain; its data access is g_usb_cells.kbw and .kbr only (KB-10.6).
  4. One counter, wire_rd, and its accessor kbd_input_wire_rd, used by the status line only (KB-10.4).
  5. The cost relative to today is one acquire load of a cache line core 3 writes only when a frame is produced, against a Device-memory read of the PL011 flag register per call: [INF], to be measured
     (HK6, the core-0 probe's "drain" slot) (KB-10.5).

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A1.6; Amends row D4, D12) Core 0 builds one more table before ctl.start (ptt: the Competition Pro's 123-byte descriptor walked once, with the named identity); the drain of D12 is unchanged and knows nothing of tenants. The text of D4 and D12 is not removed.

D13 - F12, the filter, Caps Lock, the reset combo: nothing new is decided (KB-11)
  F12 (usage 0x45) leaves the unit as one HOST frame {0x0A, 0x10} on a press only, crosses the wire like any frame and reaches the menu through the bridge's fourth sink; the order of the frames of one
  report is the unit's and the wire is a FIFO; Caps Lock and the reset combo are the unit's (one RESET frame per combo; the menu closes first, then the RESET passes; the qualifiers still transmit)
  (KB-11.1-11.4; ADR-0086 D1, D2.6, D2.7 as A4 restates them). The menu's code is not changed. KB-11.5 is NOT decided, only specified as unchanged: the sources do not state what an A500 keyboard does to
  its lock when the machine is reset (AHRM node0178, node0179), so the unit's behaviour is kept (the combo does not clear caps_locked) and its observable consequence (with the lock on, the combo leaves
  the LED lit and the next Caps Lock press toggles the unit's lock off, so two presses are needed) is registered as R-USB-KBD-LOCKRESET; the board reading is information, never a criterion.

D14 - Identity, the structure, rule L, the board-hash image (THE SESSION'S CHOICE [CONV]; KB-12; A3.2, A3.3)
  1. The OFF images are proved byte-identical by R0566's differential method with the new nm rows (no wire symbol, no usbh_kbd_ symbol, no kbt/kbw/kbr member reference in any default ELF) (KB-12.1).
  2. RULE L is the risk of P4 and is read on core 0's own code: R0568 SPEC 10.8 (a) and (b) as written (check_cck_structure.sh --verify and the strict comparison against B's F ELF, SC1 and SC2);
     whatever they read, boot 1's rule-L row is a CRITERION, because P4 changes core 0's per-line machine code by design and the script masks data addresses, so "SAME" is not read as "no cost"
     (KB-12.2, KB-17.3). Rule L is lead_min_us >= -5,000 us in every window (R0558); on the probe image it is never read (R-DM-PROBE-L) (KB-12.3).
  3. R0568 SPEC 10.8 (c) / T-STRUCT-U (g) is amended BY NAME for AMINDS_USB_KBD: the reachable set may name the DATA symbol g_usb_cells and no function symbol of the usbh_, usb0_ or smp_usb prefixes
     (text: A3.2 (5); KB-12.4).
  4. The drain's ELF check (new): in the candidate ELF kbd_input_poll references g_usb_cells and NOT uart0_getc_nb; in every OFF image the opposite; uart0_getc_nb is referenced elsewhere only by
     kbd_ingest_loop. The frozen drain checks are amended where they live ONLY if a name changes (none expected, D12 item 1); R0566's M6 is amended by name; R0568's refusal check gains the R0573 rows
     (KB-12.5-12.7).
  5. THE BOARD-HASH IMAGE IS NOT BUILT IN R0573 (his D3 a, "a: rinvio a P6 (Recommended)", 2026-11-26). R0568-4 and ADR-0090 D2.2's need of the flip core are NOT changed here. Facts [REPO]:
     R0568-2 (src/hal/rpi4/CMakeLists.txt:858-859) makes AMINDS_USB_HOST need AMINDS_FLIP_CORE; refusal (16) (src/hal/rpi4/CMakeLists.txt:733-734; ADR-0084 D15.3, docs/adr/0084-flip-core.md:335)
     refuses AMINDS_FLIP_CORE with AMINDS_BOARD_HASH; R0568-4 is :864-865. So lifting R0568-4 alone builds nothing. The hash image with the wire would have NO flip core, which is what D15.3 prescribes:
     D15.3 is kept (annotation at most); what P6 must change is ADR-0090 D2.2 (the need of the flip core, the refusal with the hash image) and U1's wording "AFTER the core-2 branch", plus a new
     CMake combination and a new justification that a live core 3 does not perturb the hash (HK10). The Oracle-with-typed-input row is P6's, on P6's hash image (not the shipped one; Roadmap v2.4
     :441); R0573 shows its equivalent on the HOST (T-WIRE: identical events, counters and port records from the same bytes through am_input_bridge_byte and through ring + wire body). That the [BI]
     records then agree follows from where ADR-0070 takes the record (after the bridge: D3, docs/adr/0070-board-hash-against-host-run.md:78-92) [INF; "transport-blind" is not a sentence of
     ADR-0070]. HK10 is NOT-REACHED on the board (KB-12.8). R-USB-HASHUSB (owner P6) carries it. The cost of the deferral: a configuration that does not build, or an Oracle FAIL, is found at the
     milestone's last release.
  6. The shipped image and the rollback are untouched; no default image changes before P6 (KB-12.9).

D15 - Reporting: the records, the counters, the identities (THE SESSION'S CHOICE [CONV]; KB-13)
  1. Log records: USBH_NOTE_* gains, APPENDED (existing values unchanged, so revision-5/6 captures stay readable): KBT, KBDPROTO, LED, KBSTAGE, and the DEAD why KBD. In a NOTE the field a (uint16) is the SUBJECT (what=), b is
     printed n=: KBT n = the value read (hex); KBDPROTO n = the interface; LED n = the completion code, printed with "byte=" (the byte sent) and "if=" (the interface) for this subject only; KBSTAGE n = the stage_n the overrun
     reached. The record printer and note_name / why_name are edited under the macro, every existing line byte for byte as today (usb_boot.c:444-446; Gate 2 attempt 1, C6). The err records of E17-E19 follow R0568 SPEC 7.2's
     grammar with step 17-19 (KB-13.1).
  2. stat.kb[21]: kb_rep, kb_short, kb_edge, kb_fr, kb_drop, kb_hold, kb_idle_{ok,stall,fail}, kb_prot_{ok,stall,fail}, kb_led_{sent,ok,stall,fail,last}, kb_mount, kb_unmount, kb_skip, kb_wr (the producer's own copy of wr, so that
     the identities compare values of one snapshot) (KB-13.2).
  3. The status line gains " kb: rep=... kbwr=<kb_wr> wr=<wr> rd=<rd>" (core 0, from the stat seqlock and two live words, snapshot first, then rd, then wr; ALL the words of the line, wire_rd and kbd_packets included, captured into locals once at the start of the status line, before its first uart0_puts, because the wait hook inside uart0_puts runs the drain and advances them (KB-13.3, Gate 2 attempt 3, M1); torn reads by the field's existing rule) and the input block gains " wire_rd=<n>" (KB-13.3,
     KB-13.4). A sitting that cannot diagnose itself spends a board session to learn nothing (main.c:2895-2915).
  4. The identities the reader checks on every status line, in three kinds (Gate 2 attempt 1, C5; usbh_publish runs at core 3's start and once a second, a period, so a live word and a published count are not of the same instant; the live identities are stated on the captures of KB-13.3): SNAPSHOT
     (exact): I1 kb_wr == 5 * kb_fr; I6's first half 0 <= kb_mount - kb_unmount <= 1; LIVE (exact, by the order of the reads): I2 0 <= wr - rd <= 512, rd read before wr; I3 (with no bad frame or sync) 0 <= wire_rd - 5 * kbd_packets
     <= 4 and wire_rd == rd; I4 kb_drop == 0 and kbd_seq_gaps == 0 on a healthy run; I5 kbd_bad_frame == 0 and kbd_bad_sync == 0; CROSS-CHECKS (inequalities, equality only after quiescence): I1b wr - kb_wr >= 0 as a signed 32-bit
     difference; I6's second half kb_mount - kb_unmount == (kbd_present ? 1 : 0) only on a line at least 2 s after the last change of the counts (KB-13.5). The reader's injections include a good log whose snapshot is one second old, which must read PASS.

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A1.7; Amends row D15) The counters gain stat.pt[29]; the identities I1, I4 and I6 are replaced by IP1, IP4 and IP6 and IP7-IP10b are new; the status line gains " pt:" and " pd:". D15's text is not removed.

> **[Annotated by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.6; SPEC OP-11; Amends row D7, D15) In an image built with AMINDS_USB_PAD stat gains px[16] after pt[29] and the status line gains " px:" after " pd:" (the record PADCLS is ADR-0090 A5.5's); the identities IPX1-IPX5 are new and IPX3 replaces IP7's first inequality under the option. D15's text is not removed.

> **[Annotated by ADR-0093 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (ADR-0090 A7.5; SPEC TP-7.6 (f), TP-7.12; A3 Amends row "ADR-0093 D15") Under AM_CORES_USB_PAD2 the counters gain stat.px's words 17-19 (PX_P2ON, PX_P2OFF, PX_P2SW) and the log the NOTE subject PLAYERS; the reassignment's player-1 frames count in PD_CHG; PT_MOUNT and PT_UNMOUNT stay the mouse's own frame's. The text above is not removed.

D16 - How it is verified: decided by the specification, not restated (KB-14, KB-15, KB-17)
  The host tests (T-ENC-K, T-CELLS, T-WIRE, T-KBD, T-ID, T-K-ELF, T-K-NAMES, T-DRAIN, T-READER) and the mutants (KB-14.2) go in R0573's own tests/; every one of the 39 foreseen failure modes (F1-F40, F25 reserved: KB-17.4's count) is
  injected on the PC with its signature, or declared NOT SEPARABLE in advance (KB-17.4's one list: F14, F33, F35, F37 when the loading line prints no hash, F39) before an image is delivered (his rule); the sitting S3a is two boots in one visit (the candidate F + USB_HOST
  + USB_KBD and the same with the core-0 probe), read by a reader written before the sitting (KB-17.3), with the hypotheses HK1-HK10 recorded CONFIRMED, REFUTED or NOT-REACHED (KB-16). Acceptance:
  AT-1..AT-9 of KB-15 (AT-1: this ADR, A3 and A4 ratified after a blind Gate 2, before any code). An INVALID boot is repeated once; a FAIL is the board's answer, a corrective release, not a retry (AT-8).

D17 - The register (KB-18)
  Closes R-USB-HID-CLASSREQ. Carries R-USB-RULEL-S2 (read again on the candidate), R-USB-LSFS-SPEED (an FS keyboard behind the TT, read by HK1-HK3). Opens: R-USB-KBD-LOCKRESET (D13), R-USB-KBD-MULTI
  (D1, D7), R-USB-KBD-LEDDEV (D10, informational), R-USB-KBD-STALL (D11; owner P6), R-USB-KBD-DROP (D7), R-USB-HASHUSB (D14; with A3.3). R-XD-USBXD (R0572's) owner P6 by his D2 a (A4.5).
  A3 adds R-USB-KBD-RANGE (owner P5).


D18 - Scanline determinism (Manifest 4.4): the wire does not change what the machine sees at a line (THE SESSION'S CHOICE [INF]; Gate 2 attempt 1, C9)
  1. The property to keep. Manifest v2.2 4.4 fixes determinism "given the same ... input sequence" at the scanline's published state (17.3), at every barrier, and never trades it. The machine's only entry for input is the port
     boundary at the line (ADR-0068 D3; kbd_input.c:10-20, 119-178): the bridge decodes bytes, the sinks only PUSH events to the port's queue (4,096 events), and the port's boundary, called between steps after every step that closes a
     line, takes them; the [BI] record keys each event by field and line.
  2. The argument that the wire keeps it. (a) The wire changes where the bytes come from, not what the machine does with them: a frame's arrival instant at core 0 is host-time input exactly as the UART's is (a person's typing, the
     PL011 FIFO); the input sequence in 4.4's sense is the events with the line at which the boundary took them, as [BI] fixes it, and replay from that record is what the Oracle with typed input (P6) tests. (b) Core 0 never waits on
     core 3: its whole share is one ldar of wr, bounded plain loads (at most 16 bytes per call) and one stlr of rd - no spin, no lock, no call into core 3's code (KB-10.6); core 3's pace never delays a scanline's barrier, and a
     stalled or dead core 3 only WITHHOLDS events (no frame is produced; KB-9.5). (c) Publication is one stlr per whole group, so core 0 sees whole frames in the order core 3 produced them, as the UART's order is the RP2040's. (d)
     The per-call WORK is bounded as today: 16 bytes a call is the PL011 FIFO's depth, so the number of operations of the drain call is no larger than the UART body's. Its TIME is not bounded by that depth: the first ldar after core 3 wrote the line is a coherence miss whose latency 16 does not bound; it does not touch the determinism of the published state (which depends on what the machine does, not on how long core 0 takes) but only rule L's time, which the text makes a criterion on the candidate (HK6 measures the average; HK7, KB-12.2). (e) The
     events reach the machine only through the bridge, the sinks, the queue and the boundary, all unchanged (KB-10.3).
  3. What it does not claim: that the arrival time of a given key relative to the machine is reproducible between two runs (for the UART it is not either; that is what [BI] is for). T-WIRE shows on the PC that the same bytes give the
     same events, counters and port records through am_input_bridge_byte directly and through the ring and the wire body (KB-14.1); the board Oracle with typed input is P6's (his D3 a), so no board reading of this argument is made in
     R0573. Grade [INF]; no constant is added.


WHAT THIS ADR DOES NOT DECIDE
-----------------------------

- The mouse, the joystick, DEV_STATUS and the 8 ms pointing sample, the report-descriptor walk, the Competition Pro's identities: P5, by his D1 a "a: solo tastiera (Recommended)" (KB-1.2).
  > **[Annotated by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (Amends row "WHAT THIS ADR DOES NOT DECIDE, first bullet") DISCHARGED by Amendment A1 (the mouse and joystick tenants of the wire) and ADR-0090 Amendment A4 (the named device, the K lists). The bullet above is not removed.
- The pair USB + DF1-DF3: P6, by his D2 a "a: rinvio a P6 (Recommended)" (KB-1.4; A4.5); R0572-1 and the computed default of AMINDS_EXT_DRIVES stand.
- The board-hash image with the wire: P6's, by his D3 a (D14 item 5); a change of that answer revises this ADR, it is not improvised.
- The typing diskette of the sitting (his D4 a: a diskette that boots to a Shell, his own or a prepared Workbench 1.3 copy for the card only, SPEC 17.2a): a sitting-plan fact, not an architectural decision.
- The rule set for the units on core 3: ADR-0090 A3 (D5).
- ADR-0086's wording of the producer and who reads rule L on the pair: ADR-0086 A4 (cited, not restated).
- The default input source, B the rollback and the removal of the RP2040 path: P6 and R-USB-RP2040-OUT (KB-1.3).
- The A500 keyboard's reset behaviour, a second keyboard's separate state, non-boot keyboards (report-protocol only, NKRO bitmaps), USB 3, interrupts, the GIC (KB-1.3).
- Whether the keyboard in use is ISO or ANSI (D4 item 4: informational, one line of the sitting sheet; no question to him).


HYPOTHESES (register; each with its signature and its reading in KB-16)
-----------------------------------------------------------------------

HK1 SET_IDLE and SET_PROTOCOL(boot) complete or STALL harmlessly through the TT. HK2 the OUT data stage completes through the TT and the LED lights (his yes/no). HK3 if0's reports after
SET_PROTOCOL(boot) are 8 bytes in the boot layout. HK4 with idle 0 the keyboard reports on change and no key sticks. HK5 the units' stack and time on core 3 fit U12 (stk <= 4,096). HK6 core 0's drain
with the wire costs no more than the UART's (information). HK7 rule L holds on Spooky Town with USB on and a keyboard attached. HK8 the receiver delivers every press and release when awake. HK9
hot-plug with a key held releases it. HK10 the Oracle on Workbench 1.3's board-hash form with typed input passes: NOT-REACHED on the board at R0573 (his D3 a: P6), shown on the host by T-WIRE.


CONVENTIONS (each constant with its reason; No Magic)
-----------------------------------------------------

| name | value | reason | where |
| kbt.magic | 0x4B425431 "KBT1" | a zeroed table types the grave key with no error | D4, KB-4.5 |
| wire size | 512 bytes (102 frames + 2) | a convention: the smallest power of two holding four worst reports (400); the derived minimum is one (100); the port queue is 4,096 events | D3, KB-4.2 |
| worst report | 20 frames = 100 bytes | 6 + 7 + 6 + one RESET, derived from the units' four steps | D7, KB-6.7 |
| arm threshold | free >= 100 | one worst report must fit | D7, KB-6.9 |
| stage | 128 bytes | 100 + a 5-byte STATUS never in the same call | D7, KB-6.7 |
| core 0's per-call bound | 16 bytes | the PL011 FIFO's depth | D12, KB-10.2 |
| SET_IDLE duration | 0 (indefinite) | the MCU never repeats; fewer periodic split transactions | D8, KB-7.4 |
| step numbers | E17 SET_IDLE, E18 SET_PROTOCOL, E19 SET_REPORT | E16 is the arming | D9, KB-7.9 |
| LED byte | 0x02 on, 0x00 off | HID App. B, absolute output items | D10, KB-8.3 |
| the macro | AM_CORES_USB_KBD | begins AM_CORES: the frozen-view check resolves it OFF | D2, KB-3.1 |
| the banner token | " usb-kbd=on" | after " usb-host=on", before " disk=" | D2, KB-3.7 |
| the refusal | R0573-1 | USB_KBD needs USB_HOST | D2, KB-3.2 |
| the table form | AM_KEYMAP_ISO | the RP2040's constant; a superset of ANSI (informational) | D4, KB-10.1 |
| the glue's worker calls | six names (usbh_log, usbh_job_push, usbh_job_queued, usbh_pipe_arm, usbh_buf8, usbh_dead) | the glue's own calls, A3.1 K1 | D5, KB-5.3 |
| the named exception | am_keymap_modifier, k_modifiers (8 bytes) | the unit calls it and cannot be edited | D5, KB-5.7, A3.1 |
| the stat.kb array | 21 words | 20 counters + kb_wr | D15, KB-13.2 |


AMENDS / ANNOTATES (dated notes placed in the amended texts at R0573's Gate 3, after ratification: "Amended by ADR-0093 (R0573), RATIFIED <date> (<his words>); placed <date>.")
-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

| ADR / text | clause | what changes | why | form |
| ADR-0034 A2.4 (table) | row "the packet contract section 1 (link layer), its title and preamble" | a third link: the in-memory wire (D3); the contract's reserved reverse channel stays unused | A2.4 names it P4's | annotation of the row; the words W1, W2 below |
| packet contract | section 1 (:16-29), title (:1), preamble (:9) | "Link layer": UART baseline, SPI alternative, AND the in-memory wire of D3 for variant D images; "Solution B" title read as the contract binding both producers | D3; A2.2 (4) | amendment (words W1, W2) |
| ADR-0034 A2.4 | row "the packet contract section 3 and its 'The RP2040 sends STATUS attached ...'; section 6's codec comment" | STATUS attached is sent by the virtual MCU at the first keyboard mount, detached at the last unmount, a pipe's disarm and (best effort) DEAD; "the RP2040 owns the lock" reads "the virtual keyboard MCU owns the lock" | D1 item 3, D11 | annotation of the row (words W3) |
| packet contract | section 3 (:44-76; :71-72) | the sentence of the previous row; the semantics of STATUS and release-all unchanged | D1, D11 | amendment |
| packet contract | section 6 (:120, "RP2040 side: fill a 5-byte frame") | reads "producer side" (the RP2040's glue; the Pi's usb_kbd.c through am_packetizer); the code is not changed | D1 | amendment of a comment (words W4) |
| ADR-0034 | D4 "over UART (baseline) or SPI" (:279) | names the link; adds the in-memory wire for D | D3; A2.2 (4) | annotation (words W5) |
| ADR-0034 A2.4 | row "the Caps Lock LED by SET_REPORT(Output)" | decided here (D10); A2.2 (3)'s "named here and decided at P4" is closed | his Q8 a | annotation |
| ADR-0034 A2.4 | row "A1.2 (13) and (16) and the other glue duties" | the keyboard's part: STATUS with the keyboard (D1, D11); DEV_STATUS keep-alive and the 8 ms sample are P5's (his D1 a) | A2.4 | annotation |
| ADR-0034 A2.4 | rows "the checks that pin the drain's shape" and "R0566's row M6" | amended where they live, only if a name changes (none expected); M6 amended by name (D14 item 4) | A2.4 | annotation |
| ADR-0068 | D4 (:277) "The decode may run wherever the board runs it today (ks_drain, hal_wait_cb, ks_field)" | the decode's source in a wire image is the wire's cells (D12); the bridge, the sinks and the queue are unchanged | A2.4 | annotation (words W7) |
| ADR-0068 | A1.D3 (:876), the host group's reach | ONE DATED LINE, no edit of the text (words W6): :876 describes the boundary's dispatch and names neither the UART nor the drain; the row is discharged because A2.4 names it | A2.4 | annotation |
| ADR-0075 / ADR-0079 | D5 / D2.3, the cell rule ("a cell is two 64-byte lines ... one (writer, reader) pair"; "one writer per cell") | applied to three more cells; kbw and kbt are multi-line; kbt's single writer writes before ctl.start (the ctl cell's pattern) | D3 | annotation (the note ADR-0090 D6.4 placed in each is extended) |
| ADR-0090 | D6.3 (usbh_state) | gains the glue's state, about 300 bytes; the % 128 rule holds | D1 | annotation |
| ADR-0090 | D6.4 (g_usb_cells) | the block gains kbw, kbr, kbt (8,960 to 10,368 bytes under the macro) and stat.kb[21]; ADR-0075 D5 amended again, for two more multi-line cells (Amends row 11's rule) | D3 | amendment (a change to a rule of his) |
| ADR-0090 | D11.2 "it decodes nothing" and H23 | a keyboard pipe's report is decoded by the glue between the count and the re-arm (D6); armed only with room (D7); the other pipes unchanged | D6, D7 | annotation |
| ADR-0090 | D11.4 (A2's note "No SET_IDLE and no SET_PROTOCOL in P3"; the idle-rate sentence) | SET_IDLE(0) and SET_PROTOCOL(boot) are sent in P4 (D8); A2.6's register row closes | D8 | annotation |
| ADR-0090 | D12.3, D12.4 (removal) | the removal path calls usbh_kbd_unmount; rule 1's detach-then-attach takes it (D11) | D11 | annotation |
| ADR-0090 | D13 (the pipe reset limit's disarm; DEAD) | a disarm unmounts the keyboard pipe; DEAD calls usbh_kbd_dead; J_KBDLED errors are logged and not retried (D10, D11) | D10, D11 | annotation |
| ADR-0090 | D14.1 (record types), D14.3 (the status line) | four NOTE types and one DEAD why appended, err steps 17-19; the " kb:" and " wire_rd=" tokens (D15) | D15 | annotation |
| ADR-0090 | D14.4 "Core 0 reads nothing of USB per line" | in a wire image core 0 reads g_usb_cells (D12), no host-stack register or function (D14 item 3, A3.2 (5)) | D12, D14 | annotation (in the specification's O1 list since revision 2; For the coordinator, item 3, resolved) |
| ADR-0090 | Register | rows of D17 | D17 | annotation |
| ADR-0090 | D2 item 2, D4 (the K range, the exception, U4's and U10's .rodata clauses), D16.1, D16.3, conventions table | by A3, not by this ADR (ratified with it: D5) | D5 | cited |
| ADR-0086 | D1.1, D1.6, D2.1, D2.5-D2.7, D2.9; A3.11 | by A4, not by this ADR (A2.4's row for them is closed by A4) | D13 | cited |
| ADR-0090 | D6.1 (the DMA block) | NOT amended: the OUT data stage uses immediate data and no buffer (D9 item 1) | D9 | cited (the specification's O1 cites it since revision 2, no longer lists it as amended; item 2, resolved) |
| ADR-0084 | D15.3 | cited, not amended (D14 item 5; his D3) | D14 | cited |
Not amended: ADR-0088, ADR-0089, ADR-0070 (cited for where the record is taken, an inference, D14 item 5), ADR-0081, ADR-0091, ADR-0092; the packet frame and codes; the Manifest; the Roadmap.


THE WORDS OF THE AMENDED TEXTS (what he ratifies; Gate 2 attempt 1, C11; the packet contract is a frozen HAL boundary, Manifest 6.3, and ADR-0034 A2.8 gave each note's wording in the ratified text)
-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Each is placed at R0573's Gate 3 as the note in the form the contract already uses ("> **[Amended by ... RATIFIED by Francesco <date> ("<his words>").]** ..."), the text below as its body, and no word outside the quotation is changed.

W1 (packet_contract_rp2040_pi.md, title line 1 and preamble line 9; annotation):
  "The title's '(Solution B, v1)' and the preamble's 'the boundary between the two codebases (RP2040 firmware, Pi HAL)' name the contract that binds BOTH producers of the packet - the RP2040 firmware (B) and the Pi's virtual
   keyboard MCU on core 3 (D) - and the one consumer, the Pi's bridge (ADR-0034 A2.2 (4)). The frame, its fields and its codes are unchanged."
W2 (packet contract section 1, 'Link layer'; amendment):
  "A THIRD LINK, for variant-D images (ADR-0093 D3). 'Baseline: UART' and 'SPI' describe the links of producer B. An image whose producer is the Pi's virtual keyboard MCU (build option AMINDS_USB_KBD) carries the same 5-byte frames,
   byte for byte, over an IN-MEMORY WIRE: a single-producer single-consumer byte ring in the shared cells, core 3 writing whole frames and core 0 draining them into the same bridge; one input source per image. 'No flow-control is
   needed' is the UART's rationale; on the wire the consumer's index (kbr.rd) is FLOW CONTROL for the producer (a keyboard pipe is armed only when a worst-case report fits). It is NOT the 'reverse channel' reserved above, which stays
   reserved and unused: under D a keyboard LED is a USB request issued by core 3 from its own state, and nothing travels from core 0 to the producer but the consumer's index."
W3 (packet contract section 3, the last paragraph; amendment):
  "'The RP2040 sends STATUS attached as its first packet on link bring-up' and 'the RP2040 owns the lock' read, for a variant-D image: the virtual keyboard MCU sends STATUS attached once, at the FIRST KEYBOARD MOUNT (not at link
   bring-up: with no keyboard no frame is produced and the Pi's keyboard stays absent); STATUS detached at the LAST keyboard unmount, at a keyboard pipe's disarm and, best effort (a frame is published only if the ring has room), when
   the USB worker dies; and the virtual keyboard MCU owns the lock: the lock moves on core 3 and the LED follows it. The semantics of STATUS, of release-all and of the SEQ-gap rule are unchanged."
W4 (packet contract section 6, the comment '// RP2040 side: fill a 5-byte frame'; annotation of a comment):
  "'// RP2040 side: fill a 5-byte frame' reads '// producer side: fill a 5-byte frame': the producer's glue is the RP2040's main.c or the Pi's usb_kbd.c, through am_packetizer. am_pkt_encode and the code are not changed."
W5 (ADR-0034 D4, ':279' 'over UART (baseline) or SPI'; annotation):
  "'over UART (baseline) or SPI' names the link of producer B; the link of a variant-D image is the in-memory wire of ADR-0093 D3. Nothing else of D4 changes."
W6 (ADR-0068 A1.D3, ':876'; ONE DATED LINE, no edit of the text):
  "In an image built with the virtual wire the drain that feeds the bridge reads the wire's cells (kbd_input_poll's wire body); the dispatch described here (the take loop, port_key / port_reset / port_pointing) is unchanged."
W7 (ADR-0068 D4, ':277'; annotation):
  "In an image built with the virtual wire the decode's source is the wire's cells (ADR-0093 D12); the bridge, the sinks and the queue are unchanged."



ALTERNATIVES CONSIDERED (Manifest 7.5; limited to those the specification and the Gate 0/1 records name)
--------------------------------------------------------------------------------------------------------

1. Relax U3, U4, U6, U10 in place for the whole worker range to admit the units: rejected (A3 Context 4 (i)); the K range is A3's, for the blind Gate 2.
2. Keep the units off core 3 and put the virtual MCU on core 0: rejected by ADR-0034 A2 itself (variant D, "decoded on core 3") and Roadmap v2.4 9B (A3 Context 4 (ii)).
3. Change the units to avoid function pointers: rejected, A2.2 (3) forbids editing them and the RP2040 firmware builds from the same sources (A3 Context 4 (iii)).
4. Tables as .rodata on core 3: rejected in favour of core 0 building them, to keep U4's ".rodata size 0" (D4 item 3; G0 4.2 (i)).
5. Overflow by dropping the frame first: rejected; a dropped frame's gap releases keys the user still holds; backpressure first, drop counted as the last resort (D7; G0 4.3).
6. Dropping a partial group (frames of one report cut): rejected; whole group or nothing (D7 item 2).
7. A new function for the drain's loop: rejected; the loop is inline in kbd_input_poll so no frozen check changes a name (D12 item 1).
8. The device's default idle (500 ms) instead of SET_IDLE(0): rejected, with its reason (D8 item 3); restored by a corrective release if HK4 reads a stuck key.
9. Retrying the LED request, or letting an LED failure disarm the pipes: rejected; cosmetic and host-facing (D10 item 5).
10. Lifting R0568-4 to build a hash image with the wire: not buildable as a lift (D14 item 5); deferred to P6 by his D3 a.
11. The pair USB + DF1-DF3 in R0573: rejected by his D2 a.
12. Core 0 builds the 8-byte modifier table too, so that no .rodata exception exists: rejected (A3.1 THE EXCEPTION, KB-5.7: the unit calls am_keymap_modifier by name; a second definition on core 3 plus a renamed original would be three
    build and naming exceptions to avoid one).
13. E17's failure abandons the device (drafts 1-2): replaced by "continue" (D8 item 4); SET_IDLE is not required of the host.
14. Store only cb_emit and cb_tx at init and pass cb_key and cb_host as arguments of every report (drafts 1-2): replaced by storing all four (D6 item 4); the alternative was to restate K3 as "formed in two named functions".
(Alternatives for the ring's size, the frame granularity of the ring and the placing of the glue's hooks other than those above are not recorded in the specification; the drafter did not invent them.)


CONSEQUENCES
------------

- The Pi gains a keyboard on its own USB behind one build option, off by default; every default image stays byte-identical until P6; the RP2040 is not reflashed and stays plugged and idle (KB-1.6).
- core 0's per-line machine code changes in the candidate image by design (the drain's body): rule L becomes a criterion at S3a boot 1 whatever the structure check reads (D14); if it fails, a corrective
  release, not a retry.
- The image grows by the glue and the units' text (a few kilobytes) and the cells (1,408 bytes of .bss), in the candidate only (A3).
- The ratified cell rule is amended again (two more multi-line cells), the contract's section 1 gains a third link, and ADR-0068 D4 and A1.D3 and ADR-0034 D4 are annotated: a change to rules of his (the words: W1-W7).
- D4's "no .rodata on core 3" gains ONE named exception: an 8-byte read-only table, read by one leaf function of am_keymap.o, through one adrp (D5; A3.1 THE EXCEPTION). He ratifies it with this ADR and A3.
- A keyboard behind the TT is the first periodic-split consumer whose reports reach the guest; HK1-HK4 and HK8-HK9 are read on the board only.
- A core-3 hang without DEAD strands keys (R-USB-KBD-STALL); the LED's lighting is the device's property (R-USB-KBD-LEDDEV); a drop with a Caps Lock edge desynchronises the two locks (R-USB-KBD-DROP);
  none is repaired here.
- If he refuses this ADR's D3 (the wire's shape) or D4 (the table protocol): the cells are a contract of the spec's sections 4 and 10 and the spec is revised before Gate 3. If A3.1 is refused, see D5.
- If a Gate 3 finding contradicts a KB statement, the spec is fixed first (Manifest 11.1); this ADR is revised if the finding changes a decision (SPEC 19.3).


QUESTIONS FOR FRANCESCO
-----------------------

1. Ratify ADR-0093 as written, D1-D18, with the Amends table, or name the decisions he changes. Recommended: yes, after the blind Gate 2.
2. His D3 (a: P6) and D4 (a: a diskette with a Shell) are answered (docs/gate1/risposte.md) and applied here and in the specification. D5 (ISO or ANSI) is NOT a question: it is an informational line of the sitting sheet (D4 item 4).
3. The decisions of this draft that he ratifies with the texts, and not as separate questions (the redraft's list, docs/gate1_record.md section 9): the named exception (D5); SET_IDLE(0) kept (D8 item 3); a failed SET_IDLE does not
   abandon the keyboard (D8 item 4); the worst report is 100 bytes (D7 item 3); kbr.rd is flow control (D3 item 5); the words W1-W7; the determinism argument (D18). Open point O-A = the board-hash image with the wire is closed by his D3 a (P6; D14 item 5).


For the coordinator
-------------------

Inconsistencies and gaps found between the specification, the amendment drafts, the Release Document and the record. Nothing was edited in the spec or the drafts.

1. Release Document R0573_USB_Keyboard.md, SCOPE item 1, is stale against the spec: it says ADR-0093 carries "R0568-4 and R0568-6 lifted" (the spec lifts R0568-6 only, via A3; R0568-4 is not lifted,
   KB-3.4), "the amendment of ADR-0090 D4's U3, U4, U12" (the spec's K range, A3.1), "the hypothesis register ... the conventions table" (kept here), and "ADR-0090 D2.2, D4, D6, D11, D12, D14" (D2.2 and D4
   are A3's). Item 5 ("three boots ... the hash image") and AT-4 ("its refusals fire (the wire with the UART path, ..., with the drives)") disagree with KB-3.5, KB-3.6, KB-17.2 (two boots; no such refusals).
   The Release Document's Gates row and Gate 1 note already say "revised"; Scope and AT-4/AT-8's bodies are the Gate 0 proposal. A one-line note was added at the Scope item (see below); the rewrite is yours.
2. D6.1 (the DMA block) is listed in the spec's O1 Amends list but nothing in sections 3-13 changes it (the OUT stage uses immediate data, KB-7.6; A3.4 says D6.1 "does not change"). Listed here as
   "cited, not amended". The spec's O1 should drop it, or name a change.
3. ADR-0090 D14.4 "Core 0 reads nothing of USB per line (D16.3)" is not in O1's list, but KB-10.2 makes core 0 read g_usb_cells per kbd_input_poll call (which A3.2 (5) admits for clause (c) of D16.3). It is
   added here as an annotation row; the spec's O1 and A3.4's "not amended" list ("D6.4, D6.3, D11.2-D11.4, D12, D13, D14.1, D14.3 receive their dated notes from ADR-0093's Amends table") omit it.
4. ADR-0068 A1.D3 (:876) defines the host group by the port's push functions; kbd_input_poll is not in it, and the text names no UART. Nothing in the spec says what changes in A1.D3 beyond A2.4's
   naming of it; here it is an annotation only. Gate 2 may find no edit needed there.
5. The A2.4 table also names "ADR-0034 D4's link text" and, under the first row, the contract's title and preamble: the spec's O1 lists them, but no KB statement gives the wording of the contract's
   amended sections (1, 3, 6). The Amends rows state the content from KB-3/KB-6/KB-9, as the sentences, not the final text; Gate 3 writes the notes.
6. Packet contract section 1's "reverse channel ... reserved, out of scope for v1" is not mentioned by the spec; D3 item 5 states that kbr.rd is flow control, not that channel. That reading is this
   draft's [INF]; confirm or strike.
7. Cross-reference slips in the spec: KB-4.2 says "sized from KB-6.8's worst report (105 bytes)" (the derivation is KB-6.7); KB-6.5 says the stage holds "at most 110 bytes: KB-6.7" while KB-6.7 derives 105
   and a stage of 128 (110 = 105 + a 5-byte STATUS, which KB-6.7 says never co-occurs). [Draft 3: the worst report is 100 bytes, KB-6.7; the slips are history.]
8. (withdrawn in drafting: A3.1's K1 list of worker calls is fixed by Gate 3 from the real calls, as A3 says; nothing to reconcile now.)
9. A4.2 and KB-13.5 agree on the identities; A4.3 says "with one keyboard a drop ... does not occur", which holds only under KB-6.8's arithmetic (one interface armed). Consistent, noted for the reader.
10. The record's O1 recommends this ADR be drafted; the A3 draft's header says ADR-0093 is "ADR-0093's (specs sections 3-13 are its content)". Here the content is sections 3-13 plus 1-2 for scope and 14-18 by citation; the Gate 2 should be given the spec's sections 14-17 too.
11. Number check: 0093 is free on branch r0573-gate0, origin/main and origin/r0572-gate0 (see Number above); the record's G0 4.11 says "no other branch claims 0093, checked at origin/*" and that still holds.


STATUS OF THESE ITEMS (draft 3, 2026-11-26)
  1. RESOLVED: the Release Document's Scope items 1 and 5, AT-4 and AT-8 are rewritten to match the specification (R0573_USB_Keyboard.md).
  2. RESOLVED: D6.1 is cited, not amended; the specification's O1 says so.
  3. RESOLVED: D14.4 is in the specification's O1 as an annotation.
  4. RESOLVED (draft 3; Gate 2 attempt 1 read :876): ADR-0068 A1.D3 describes the boundary's dispatch and names neither the UART nor the drain; ONE DATED LINE, no edit of the text, words W6; the row is discharged.
  5. RESOLVED (draft 3): the contract's amended sections 1, 3, 6, the preamble, ADR-0034 D4's link text and ADR-0068 D4 are written out as quoted text, W1-W7, which he ratifies.
  6. RESOLVED (draft 3): kbr.rd is flow control, not the reserved reverse channel, a DECISION (D3 item 5, words W2).
  7. RESOLVED: KB-4.2 now cites KB-6.7; KB-6.5 says the stage array is 128 bytes and holds at most one report's group, 105 bytes (110 = 105 + a 5-byte STATUS, which never shares a call with a report).
  8. withdrawn (as above).
  9-11. unchanged (notes).

REVISION LOG
------------

Draft 1 (2026-11-26): this text, derived from specs/usb_keyboard.md revision 1 sections 1-18; companions docs/adr_0090_a3_draft.txt, docs/adr_0086_a4_draft.txt, docs/gate1/domande.md (D3, D4),
docs/gate1_record.md. Not yet through a blind Gate 2 and not ratified.
Draft 2 (2026-11-26): his D3 a and D4 a applied (D14 item 5 rewritten with the corrected premise and the real file src/hal/rpi4/CMakeLists.txt:line; the typing diskette, SPEC 17.2a); D4 item 4 names the two-usage
difference of the form factors and his question D5; coordinator items 1-3 and 7 resolved, 4-6 left open for the blind Gate 2; the specification is revision 2.
Draft 3 (2026-11-26, after the blind Gate 2 attempt 1, docs/gate2/review_1.txt; dispositions docs/gate1_record.md section 9): B1 the named exception (D5, with A3.1); B2 the unsupported repeat clause deleted (D8 item 3); C1 callbacks stored at init (D6
  item 4); C2 -fno-optimize-sibling-calls (D2 item 7); C4 the direction inference and the recovery path (D9 item 7, D10 item 5); C5 the identities by snapshot (D15); C6 the note payloads and the printer (D15 item 1); C8 counts and lists
  (D16), D5 as information (D4 item 4); C9 D18 (determinism); C11 the words W1-W7 and D3 item 5 as a decision; C13 (b) the worst report 100 bytes (D7), (c) the stage guard (D6 item 4), (d) E17 continues (D8 item 4), (g) the ring's
  sizing (D3 item 2); review items 2 and 3 decided (D8). C3, C10, C12 are the specification's and A3's (K8, KB-12.5, K1). The specification is revision 5, A3 draft 5, this ADR draft 5.
Draft 5 (2026-11-26, after the blind Gate 2 attempt 3, docs/gate2/review_3.txt; dispositions docs/gate1_record.md section 11): M1 the status line captures rd, wr, wire_rd, kbd_packets once before its first puts and I2, I3 are stated on the captures (D16 item 3, item 4); M2 usbh_dead calls usbh_kbd_dead before its publish (D-DEAD item 5); M3, M4 the no-store clause is X3 and a mnemonic check (D5); M5 the publication is a period, the margin of I1c is less than 2 s. Nothing else changed.
Draft 4 (2026-11-26, after the blind Gate 2 attempt 2, docs/gate2/review_2.txt; dispositions docs/gate1_record.md section 10): N1 D5's exception carries its safety argument (static const, one load and no store, fixed address, core 3 on core 0's tables;
  not the linker's segment); N5 D18 (d) separates work from time; N6 D7 item 6 says "armed" and names the held-pipe exception; N7d D3 item 4 "(mod 2^32)"; N7e D6 item 4 "any report". The specification's I1b equality is replaced by I1c (N2); this ADR's list of identities (D16)
  names I1b as an inequality only and is unchanged.


AMENDMENT A1 (R0574; RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)", draft 3; the draft is releases/R0574_USB_Mouse_Joystick/docs/adr_0093_a1_draft.txt, placed at Gate 3) - the virtual wire's second and third tenants: the mouse's and the joystick's frames on the same ring, the same packetizer and the same SEQ stream
============================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)" (releases/R0574_USB_Mouse_Joystick/docs/gate2/ratifica.md), draft 3, after the blind Gate 2 (two attempts, each PASS WITH CHANGES); IMPLEMENTED and FROZEN 2026-12-01 (R0574: his "a: congela e unisci (Recommended)", releases/R0574_USB_Mouse_Joystick/docs/gate5/risposte.md); placed 2026-11-29 at Gate 3 of R0574 from releases/R0574_USB_Mouse_Joystick/docs/adr_0093_a1_draft.txt, unchanged below this status except the annotation N-3 placed after A1.2 (RATIFIED 2026-11-29, his "a: ratifico (Recommended)", docs/gate3/risposte.md); the dated notes of its table are applied inline above, in the project's form. R0573 is FROZEN and merged (merge b7e27f4c): ADR-0093 stands in main as drafted against. The draft's status line before the ratification read: "PROPOSED, draft 3 (2026-11-26; draft 1 went to the blind Gate 2 attempt 1, PASS WITH CHANGES, docs/gate2/review_1.txt; draft 2 to attempt 2, PASS WITH CHANGES, docs/gate2/review_2.txt; the changes of both are in the REVISION LOG), texts only: nothing was built, run or verified. Input of his ratification, BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3), after the blind Gate 2 attempt 2 (a fresh Sonnet, given draft 2, docs/adr_0090_a4_draft.txt draft 2, specs/usb_mouse_joystick.md revision 2, R0573's texts named below, and not the drafter's reasoning). Placed, once ratified, at the end of docs/adr/0093-*.md as the section "AMENDMENT A1", below ADR-0093's text (placed unchanged: ADR-0089 A1's, ADR-0090 A1-A3's form)."
DRAFTED AGAINST R0573's UNMERGED RATIFIED TEXTS at origin/r0573-gate0, head 85b390783b7120e3924d7a1cce171992d0514c18: ADR-0093 draft 5 (docs/adr_0093_draft.txt there: "D1".."D18" cite it), ADR-0090 A3 draft 5
  ("A3.n", "K1".."K9"), specs/usb_keyboard.md revision 5 ("KB-n.m"). ADR-0093 is NOT in main at drafting: if R0573's Gate 3 changes a D-number or the ADR is renumbered at placing, every citation is re-read (a header
  note; the number 0093 was checked free on 2026-11-26 on origin/main, origin/r0572-gate0 and origin/r0573-gate0 and R0574 takes no new ADR number). "SPEC" = specs/usb_mouse_joystick.md revision 3, "MJ-n.m" its statements.
Date: 2026-11-26.
Release: R0574 (P5 of Native USB Input).
Form: an amendment of ADR-0093 (the keyboard's ADR): its subject, the virtual keyboard MCU and the wire, GROWS by two tenants whose own subjects (the virtual pointing and switch MCU's halves) are the same MCU's
  (ADR-0034 A2.2 (3) lists them under one virtual MCU). A small ADR-0094 was weighed and rejected: the wire, the packetizer, the SEQ stream, the stage and the publisher are D3, D6 and D7's and are SHARED; a second ADR
  would split one design over two texts and make the shared publisher's one change (A1.3) cross-refer. The Gate 1 choice is Francesco's final authority.
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (Q10 a). NO DEVIATION. No subagent ran. No source outside the repository and the pinned text layers was read. No Circle, Linux or U-Boot line.
Grades: [PRIMARY], [AHRM], [REPO], [OBS], [INF], [CONV], [INHERITED] as the specification's; each item names the MJ statements it takes its grade from.
His decisions that bind it (premises, not reopened): ADR-0034 Amendment A2 (variant D; "the Pi decodes HID on core 3"); ADR-0093 and ADR-0090 A3 (RATIFIED 2026-11-26); ADR-0090 A4 (docs/adr_0090_a4_draft.txt, drafted with this
  text); his D1 "a: mai la richiesta (Recommended)" and D2 "a: una release (Recommended)" (docs/gate0/risposte.md); R0573's D1 a ("a: solo tastiera (Recommended)": mouse and joystick are P5); N4 a (the acceptance
  requires the joystick); "dobbiamo ridurre al minimo e all'essenziale i run sulla board"; his rule of 2026-11-25 (every foreseen failure injected on the PC before an image is delivered).
What is NOT yet his and is put to him with this text: every item below marked [CONV] or [INF] (the session's choices) and, above all, the NAMED DECISIONS of the section "DECISIONS PUT TO HIM BY NAME" (A1-N1 to A1-N5). His E1
  is ANSWERED (a: only the Competition Pro).


SCOPE
-----

All of it compiled only with AM_CORES_USB_PTR (the build option AMINDS_USB_PTR, OFF by default; it needs AMINDS_USB_KBD): every image built without it, the R0573 keyboard image included, is byte-identical to the same
image built from the base (SPEC MJ-3.6).
- src/hal/rpi4/usb_ptr.c (new): the glue of the mouse and the pad, the virtual MCU's pointing and switch halves (SPEC 6-8).
- the cell ptt, the stat words pt[29], the pipe kind pk, the log records of ADR-0090 A4.3; the kinds of the arm decision; the shared publisher's change in full and the mouse's pending slot (A1.2, A1.3).
- core 0: the pad table beside R0573's tables (SPEC 10.1); the drain is NOT edited.


DECISIONS
---------

A1.1 THE TENANTS (amends D1, D3 item 1, D6; SPEC MJ-4.1, MJ-8.1, MJ-8.3-8.4) [CONV]
 1. The virtual MCU's glue grows two halves: THE POINTING HALF (a boot mouse: am_mouse_report on core 3) and THE SWITCH HALF (the named joystick: am_pad_report on core 3, its map built by core 0), each a TENANT of the
    wire D3 defined. There is ONE producer (core 3), ONE consumer (core 0), ONE ring (kbw, 512 bytes), ONE consumer index (kbr.rd), ONE packetizer (one SEQ stream: A1.2 (7), (12): the bridge's gap rule counts packets
    of every family together), ONE stage (128 bytes) and ONE publisher; no wire cell is added (D3 item 1's three cells stand). The mouse and the pad are one more set of portable units each plus glue, as the keyboard's
    six are (ADR-0034 A2.2 (3)).
 2. The pipe record's kind field pk (0 none, 1 mouse, 2 pad) beside R0573's kbd flag; the held flag is shared. A pipe has ONE kind.
 3. Each tenant has its own mount tracker (a second and third instance of am_hid_mount_t: a mouse's unplug must never emit the keyboard's STATUS detached, which makes the Pi release every held key: firmware
    main.c:57-62 [REPO]).
 4. The tenants share one unit's worth of state each (one mouse converter, one pad map): a second mouse or pad is R-USB-PTR-MULTI, as the RP2040's single g_mouse and g_pad_map. [REPO]
 > **[Amended by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.1; Amends row "A1.1 item 4") In an image built with AMINDS_USB_PAD the pad is no longer one map: the glue holds a POOL of 8 pad slots (an am_pad_map_t, the pad's last word and a used flag, 52 bytes each), one slot per driven pipe, the named device's taken from the ptt template; the pad tracker stays one; a second pad is decoded separately and the guest sees the OR of the words. The mouse is unchanged (one converter: R-USB-PTR-MULTI stands for mice). The text above is not removed.
 Reason: the packet contract is one frame and one SEQ; the wire's cells exist; the Smallest Correct Change is to add producers, not rings (Manifest 6.5).

A1.2 THE ARM DECISION PER KIND AND THE ROOM TESTS THAT SPEND NO SEQ VALUE (amends D7 items 3-5; SPEC MJ-8.2, MJ-8.5, MJ-8.6, MJ-8.10) [CONV, INF]
 1. A pipe is armed when free >= need(kind): mouse 15 bytes (a mouse report stages at most THREE frames, BTN, DX, DY: am_mouse_report_feed's three emissions), pad 5 (ONE SW_STATE frame), keyboard 100 (D7 item 3). Otherwise
    held (the shared flag; pt_hold or pd_hold once per episode) and polled each step by usbh_ptr_hold_poll beside usbh_kbd_hold_poll. The three arm sites are D7 item 4's. A mouse pipe is not armed while the pending slot (item 2)
    is occupied, and that refusal is a HOLD like every refusal of the arm test: usbh_ptr_arm_ok sets the held flag (pt_hold once per episode) whether it refuses for free space or for the occupied slot (Gate 2 attempt 2, C-A).
 2. THE NEW INVARIANT AND THE MOUSE'S PENDING SLOT (Gate 2 attempt 1, C1; named decision A1-N3): BEFORE a unit is called to emit, the glue tests the room for what the call can stage and, if it does not fit, does NOT call it,
    so that no SEQ value is spent without room and no gap opens: a mouse report (15), a pad report (5), the floor (5), the repeat (5). What happens to what did not fit: the floor and the repeat are DEFERRED (pt_defer); a PAD
    report is discarded un-fed (pd_lost) because the named device restates its state 8 ms later (122 reports a second, whether or not it moves: S2b #42, #65-#95), the pipe being unarmed meanwhile; a MOUSE report is NOT
    discarded but PARKED whole (8 bytes and a length) in ONE slot of usbh_state and fed, in order, by usbh_ptr_hold_poll when 15 bytes are free, BEFORE any pipe is armed; the pipe stays unarmed while the slot is occupied, so the
    device's next report cannot overtake it, and it is HELD (the held flag is set by every refusal of the arm test, the occupied slot included: the room test and the arm test read the free space separately, core 0 can drain between the
    two reads, and a pipe refused without being marked held would never be armed again, a silently dead mouse: Gate 2 attempt 2, C-A, SPEC MJ-8.2); the slot is emptied unfed at an unmount, a disarm, rule 1 and DEAD (a parked report is never fed after DEV_STATUS 0x00). WHY: draft 1 said a discarded mouse report's button word "is
    restated by the floor within 8 ms"; that was FALSE (Gate 2 attempt 1, C1): the floor states the unit's PREVIOUS button word (am_mouse_report.c:132-139), a discarded report never reaches the unit, and a boot mouse reports on a
    change only (idle infinity, HID 7.2.4), so a discarded release would leave the guest's button held (a stuck button) and a discarded press would be a lost click. NOTHING THE GLUE HOLDS IS LOST: the button word and the displacement are fed whole, only later. What a held pipe lets the DEVICE fold is another matter and is lost (Gate 2 attempt 2, N-2): while the pipe is held the device NAKs and
    keeps only its newest report, so a press and its release that both fall inside ONE hold window reach the guest as no click (the same exposure as R0573's held keyboard pipe); bounded by the hold's duration, expected 0. Bound: one report, 9 bytes of state; the delay is the drain's (16 bytes a call, 28,300 calls a second). The ONLY frames that can still be dropped after their SEQ is spent are the EDGE groups (mount,
    unmount, DEAD: one 5-byte frame each; published when free >= 5, which the arm test keeps true for an ARMED pipe only: a held pipe, a parked mouse above all, can have free < 15 and < 5, and its unmount can drop DEV_STATUS(0x00) as R0573 KB-6.6 says of a held keyboard pipe, with the ring pre-filled to 5..14 in FP33: Gate 2 attempt 2, N-3); a dropped edge is a FAIL (pt_drop, pd_drop: the reader). FAILURE MODES AND INJECTION: the ring full with a button RELEASE in the parked report (FP10), the parked report fed after an
    unmount (FP33, a ghost press), the parked report never fed, fed twice or overtaken, or the pipe left neither armed nor held after the feed (FP34; "fed late" and "overtaken" are proved on the PC by the model's button word and the frame order, not by a log line: N-7); identities IP10 (the slot holds 0 or 1 reports; a DEAD snapshot taken inside the feed reads 1 with an empty slot, which is inside the bound and harmless: N-8) and IP10b (nothing parked at rest), pt_lost (a report found the slot occupied:
    impossible with one mouse interface) a FAIL; each injected on the PC (SPEC MJ-16.4).
 > **[Amended by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.3; Amends row "A1.2 item 2") In an image built with AMINDS_USB_PAD a pad report that finds no room is NOT discarded un-fed: its decoded word is always stored; if the combined word differs and fewer than 5 bytes are free, nothing is staged, no SEQ value is spent and a dirty flag is set (px_defer), and usbh_ptr_hold_poll sends the combined word when 5 bytes are free (px_flush). pd_lost stays and is expected 0. The text above is not removed.
 3. Stated, so that nobody reads more into the arm test: with three tenants armed the guarantee is not joint (D7 item 5 says the same for two keyboards); what makes the whole safe is item 2 for the new tenants. The
    keyboard's drop rule (D7) is unchanged: its group can drop with kb_drop > 0 if the others have eaten the room between its arm test and its report; a FAIL (I4/IP4). The ring is 512 bytes, four worst keyboard
    reports, against at most 2,130 bytes a second of P5 traffic while the mouse moves; with no drain at all it fills in about 0.8 s at rest or 0.24 s while the mouse moves (SPEC MJ-8.6; draft 1 said "tens of milliseconds"),
    which rule L already reports.

> **[Amended by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (N-3; his N-2 answer "a: riserva 10 byte (Recommended)", 2026-11-29, and his ratification of N-3, "a: ratifico (Recommended)", 2026-11-29: docs/gate3/risposte.md, specs/usb_mouse_joystick.md section 21, docs/gate3/n3_reserve_note.txt) A1.2 NOTE N-3 (2026-11-29; his N-2 answer 'a: riserva 10 byte (Recommended)'). The room needed by the floor and by the repeat is 15 bytes, not 5: 5 for the frame and PTR_EDGE_RESERVE = 10 kept for the edge groups (mount, unmount) of the keyboard and the pad while core 0 does not drain (before kbd_input_init: R0573 N-8; kbd_input.c g_wire_live). Reason: the floor writes 625 bytes a second into a 512-byte ring that nobody reads for the first seconds of a boot, and an edge group has no room test (it is dropped whole if it does not fit, with its SEQ value spent). With the rule the ring stalls at 12 free bytes (free is 2 mod 5 while the ring is unread), room for two 5-byte groups. It is a reserve against the TIMED duties only: a pad report (5), a keyboard group and a third edge group can still take it (SPEC N-3 section 3), the arm test's needs and the pending slot are unchanged, no cell and no core 0 duty are added. The pad's duty rows (A1.4 items 2-3) are unchanged.
A1.2's sentence "the floor (5), the repeat (5)" above reads "the floor (15), the repeat (15)". The text above is not removed.

A1.3 THE SHARED PUBLISHER'S CHANGE, IN FULL (amends D7 items 1-2 and the neighbourhood of KB-6.5, KB-6.6; SPEC MJ-8.3, MJ-18.2 (a); Gate 2 attempt 1, C2; named decision A1-N2) [CONV]
 D7's publisher (KB-6.6) does four things that belong to the KEYBOARD: it adds the group's frames to kb_fr, adds the dropped frames to kb_drop, calls am_hid_report_init(&rep) on a drop (the keyboard unit's resync), and the stage
 guard (KB-6.5) resets the stage together with that unit. With three tenants staging through the same stage none can stay in the publisher: the counters would count the mouse's frames as the keyboard's (IP1's disjoint sum), and a
 MOUSE or PAD edge group dropped by the publisher would reset the KEYBOARD's unit, so the next keyboard report would MAKE every key held. THE CHANGE, all under AM_CORES_USB_PTR in usb_kbd.c, the #else text being R0573's
 unchanged (so every image without the option, the keyboard image included, is cmp-identical, SPEC MJ-3.6), IS EXACTLY:
 1. usbh_kbd_publish (noinline, one stlr, at least one ldar: KB-12.5) becomes EXTERN and returns a two-word struct {published, dropped} (in x0): the frames of the group stored, or the frames of the group dropped; an empty stage
    returns {0, 0}; it still keeps kb_wr (the ring's copy, shared) and clears the stage; it no longer touches kb_fr, kb_drop or the keyboard's unit.
 2. The KEYBOARD's four entry points (usbh_kbd_mount, _unmount, _report, _dead) do from the return, after it, exactly what D7 did inside: kb_fr += published; if dropped: kb_drop += dropped and am_hid_report_init(&rep). The tenants'
    entry points do likewise with their own counters (every frame counter is incremented after the publisher's result: SPEC MJ-8.4).
 3. Two new extern helpers in usb_kbd.c, for usb_ptr.o: usbh_kbd_free() (the free bytes: one ldar, no stlr) and usbh_kbd_stage_guard() (when stage_over is set, resets the stage WITHOUT the keyboard's unit and returns the
    stage_n reached, else 0). KB-6.5's own guard is NOT edited: it keeps its reset including the keyboard's unit; the helper serves the P5 entry points only, so that a P5 overrun cannot reset the keyboard (the same defect as above
    through another door).
 4. All three functions are extern, in usb_kbd.o, in the K range, NOT entry points (the worker calls the sixteen entry points only; ADR-0090 A4.2 lists them). The ELF check (KB-12.5) finds usbh_kbd_publish by name as a global
    symbol with its instruction forms unchanged, and gains one row for usbh_kbd_free.
 5. THE KEYBOARD IS PROVED UNCHANGED BY TEST: R0573's T-KBD and T-CELLS are re-run on the candidate (macro ON) with their keyboard-only expectations unchanged; T-CELLS-P adds the three tenants' interleavings. "Re-run unchanged" means: R0573's test files are not edited and
    their assertions hold. R0573's text does not say that either test calls usbh_kbd_publish by name (its T-KBD drives the glue against the fake xHCI, KB-14.1) and its code and tests are not written; if Gate 3 finds that one does (the signature changes) or reads kb_fr
    through the publisher alone, the resolution is a thin test-local wrapper in R0574's own tests/ that adds what the keyboard's entry points now add after the call, never an edit of R0573's file, and a dated note he ratifies (SPEC MJ-13.1; Gate 2 attempt 2, N-6).
 6. The R0573 clauses changed, listed once: SPEC MJ-18.2 (a): KB-6.6's body, D7 items 1-2, KB-12.5's symbol linkage and one row, A3.1's "The K range" paragraph (three extern non-entry functions); KB-6.5, KB-13.2's words are not
    edited.

A1.4 THE DUTIES ON THE WIRE (amends D1 item 3's "pointing duties are P5's"; closes ADR-0034 A2.4's row "A1.2 (13) and (16)"; SPEC MJ-6.5, MJ-7.14) [CONV; THE ARGUABLE POINT]
 1. THE MOUSE carries both duties as ratified, because "the same events" (A2.2 (3)) and the guest's recovery depend on them: while a mouse interface is mounted, a PTR_BTN floor frame (the current button word, no
    motion) at least every 8 ms (A1.2 (16)) and DEV_STATUS(0x01) once a second (A1.2 (13)); each run by usbh_ptr_tick, called by the worker's step with the counter value (after usbh_ptr_hold_poll, under its own S.phase != USB_ST_DEAD test: SPEC MJ-8.4, N-1), NEVER from a report completion (the RP2040's
    rule, main.c:455-458); the glue calls no clock. Reason, stated because an in-memory wire cannot lose a byte: the floor is what repairs a button word after a SEQ gap and the repeat what restores a lost attach (A1.2 (12),
    (13)); the wire is loss-free only while core 0 drains; and Smallest Correct Change carries the ratified behaviour. THE QUESTION GATE 0 NAMED ("should an in-memory wire carry a keep-alive at all?") is answered:
    yes, for now; a later release may drop the duties with its own text. Cost: 126 frames and 630 bytes a second.
 2. THE PAD carries none: DEV_STATUS at mount (0x03), at unmount (0x02), once as a refusal (0x06) and SW_STATE on change only. NO floor, NO repeat, NO SW_STATE per report (122 reports a second would flood the wire).
 > **[Amended by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.4; Amends row "the named device's refusal frame (MJ-7.11, 0x06)") In an image built with AMINDS_USB_PAD the named device's refusal frame DEV_STATUS 0x06 is sent only while the pad tracker is empty: with a generic pad mounted it is not sent (it would clear that pad's state through the model) and is counted in px_mfull. The text above is not removed.
 3. THE DISCREPANCY, NAMED: A1.2 (13) and (16) read "while a device is attached" (docs/adr/0034-*.md:839-840, :860-861), A2.2 (3) and the RP2040's code read "pointing" (ptr_service counts the mouse tracker alone,
    main.c:463-466) and the pad's "today" (R0472 sitting 3, R0565 boot 1) was read with that code. P5 follows the code and A2.2 (3). Reasons: "the same events in the same order"; the repeat's purpose (a lost attach) costs
    nothing for a flag that "gates nothing"; the floor's purpose is repaired on this wire by the pad's next report (8 ms), a gap opening only through a dropped edge (a FAIL). The alternative (both duties for the pad, the
    ratified words read literally) costs 625 more bytes a second and changes the pad's "today". An ARGUABLE POINT for Gate 2 and for his ratification of this amendment.
 > **[Annotated by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.5; Amends row "A1.4 and A1-N4") Unchanged: the pad carries no floor and no repeat; in an image built with AMINDS_USB_PAD its frames are DEV_STATUS at the first pad's mount and the last pad's unmount, SW_STATE on a change of the combined word, and the flush of A2.3 item 2 (a deferred word sent when room returns); no re-send after a drop exists (C-5). The text above is not removed.

A1.5 HOT-PLUG, REMOVAL, DEAD (amends D11; SPEC MJ-6.9, MJ-7.10, MJ-8.8) [CONV; REPO]
 1. Unmount of the last mouse interface: am_mouse_report_init then DEV_STATUS(0x00); of the last pad interface: DEV_STATUS(0x02) with NO SW_STATE(0) frame (the RP2040's, main.c:371-374; the model clears the switch
    word on a detach: src/machine/am_pointing_model.c:323-326). A disarm and rule 1 take the same path.
 2. DEAD: usbh_dead calls usbh_kbd_dead, THEN usbh_ptr_dead (which first discards a parked mouse report), BOTH before its own usbh_publish() (R0573 review_3 M2: the one DEAD snapshot must contain every unmount frame, else IP1c fails every DEAD log).
 3. A core 3 that hangs without DEAD writes nothing: a button or a direction held stays down (R-USB-KBD-STALL widened).
 > **[Amended by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A2.4; Amends row "A1.5") In an image built with AMINDS_USB_PAD a pad pipe's unmount clears its word and frees its slot; if another pad remains, the combined word is recomputed and published under A2.3 (a held fire of the pad that left is released); the last pad's unmount is as written (DEV_STATUS 0x02, no SW_STATE(0)); DEAD stages only the one final DEV_STATUS 0x02, no recomputed SW_STATE per pad. The text above is not removed.

A1.6 CORE 0 (amends D4, D12; SPEC MJ-4.2-4.5, MJ-10) [CONV]
 1. Core 0 walks the stored 123-byte descriptor ONCE (the same call on the same bytes as the RP2040's init) and publishes the 48-byte map in the cell ptt, with the named VID:PID, a state word and the magic
    0x50545431, before ctl.start, beside R0573's tables (D4 item 1's place and order). Core 3 reads the cell behind its magic and disables the pad on a wrong magic or maplen (a note), never the mouse.
 2. The drain (D12) is NOT edited: it reads whatever the tenants wrote. P5 adds no per-line code on core 0.

A1.7 REPORTING (amends D15; SPEC MJ-12) [CONV]
 1. stat gains pt[29] (116 of the 208 reserved bytes left by kb[21]; three of the words are the pending slot's, A1.2 item 2); the status line prints " pt:" and " pd:" from the SAME snapshot R0573's capture already takes (no new live word; no main.c edit expected if R0573's capture block copies the whole 384-byte snapshot; if it copies the kb words one by one, main.c gains the pt and pd reads in the same block, under the macro, and Gate 3 reads which: SPEC MJ-12.3, MJ-18.3 (c); Gate 2 attempt 2, N-9).
 2. Identities (three kinds, as KB-13.5): IP1 replaces I1 (kb_wr == 5 x the sum of every tenant's published frames); IP1b, IP1c extend I1b, I1c to the sum; IP4 replaces I4 (no drop of any tenant, no report lost to an occupied slot, no SEQ gap); IP10 and IP10b the pending slot's occupancy and its emptiness at rest; IP6
    extends I6 (one mouse, one pad); IP7, IP7b the per-tenant bounds; IP8 the floor and repeat RATES between two lines (a conservative 100 a second against the nominal 125, derived with the snapshot age of
    review_3 M5); IP9 the reason IP1 is exact. R0573's I2, I3, I5 are unchanged.
 3. The note subjects PTT, PTRPROTO, PTSTAGE and the DEAD why PTR are appended; the descriptor dump is a record type of ADR-0090 A4.3.

A1.8 SCANLINE DETERMINISM (extends D18; Manifest 4.4; SPEC MJ-8.9) [INF]
 The tenants add WORK to core 0's drain of at most 630 bytes a second at rest (2,130 while the mouse moves) through the same bounded loop (16 bytes a call); the per-line machine code of core 0 does not change; the
 TIME of a drain call is a coherence miss on one cache line (D18 (d)), which touches rule L, a CRITERION (SPEC MJ-11.3), not the determinism of the published state. The pointing events reach the model at the same
 point of the same field loop as the UART's did.

A1.9 THE OPTION (amends D2; SPEC MJ-3) [CONV]
 AMINDS_USB_PTR (default OFF) defines AM_CORES_USB_PTR; refusal R0574-1 (needs AMINDS_USB_KBD, hence AMINDS_USB_HOST); banner token " usb-ptr=on"; one input source per image (D2 item 3 reads for all three families);
 the board-hash image and the Oracle with the wire stay P6's (D14 item 5).


WHAT THIS AMENDMENT DOES NOT DECIDE
-----------------------------------

- The rule set for the new units on core 3 and rule 2's named device: ADR-0090 A4 (cited).
- A joystick other than the Competition Pro, and non-boot pointing devices: not driven (his E1 a, answered; owed by a later Native USB release, R-USB-OTHERPAD; SPEC MJ-7.12); the receiver's interfaces if1 and if2.
- The default input source, B the rollback, the removal of the RP2040 path (P6, R-USB-RP2040-OUT); the board-hash image (P6); the USB+drives pair (P6).
- The mouse's resolution (a convention), the hat's origin (no primary source), the port pair: INHERITED, named in SPEC 19.


DECISIONS PUT TO HIM BY NAME (Gate 2 attempt 1's list D-1..D-9; each stated plainly with its reason, so that the ratification sheet can list them; the session's choice is shown, his to ratify or change)
------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
A1-N1  THE FLOOR AND THE REPEAT ON THE WIRE (A1.4 item 1; Gate 2's D-4): the mouse carries both duties of ADR-0034 A1.2 (13) and (16) on an in-memory wire that cannot lose a byte, as the RP2040 carries them on the UART (floor
       every 8 ms, DEV_STATUS once a second), 630 bytes a second against a drain of about 450 KB a second. Reason: A2.2 (3)'s "the same events" is ratified and the Smallest Correct Change carries it; the floor's real job
       here (repairing a button word after a SEQ gap) is only partly real, which is one more reason the pending slot exists (A1.2 item 2). A later release may drop the duties with its own text.
A1-N2  THE SHARED PUBLISHER'S CHANGE, in full (A1.3), and the packet-contract words W9 (a frozen HAL boundary, Manifest 6.3): the only change of R0573's keyboard text, behaviour-preserving, proved by re-running T-KBD and T-CELLS
       on the candidate. Reason: three tenants cannot share a publisher that counts and resyncs for one of them. (D-6)
A1-N3  THE MOUSE'S PENDING SLOT (A1.2 item 2; Gate 2's C1, D-7): a mouse report that finds no room is parked and fed later, not discarded, and the pipe is held whenever the slot is occupied (every refusal of the arm test is a hold). Reason: the floor does not restate a discarded report's buttons, so discarding can
       leave a button stuck. Price: while the pipe is held the device keeps only its newest report, so a press and its release inside one hold window fold into no click (as for the keyboard's held pipe). Alternative weighed and not taken: keep the discard, state the lost button edge, register a row.
A1-N4  THE PAD CARRIES NEITHER TIMED DUTY (A1.4 items 2-3; the words W8; Gate 2's D-5): no floor, no repeat, SW_STATE on change only. Reason: A2.2 (3) and the RP2040's code say "pointing" (ptr_service counts the mouse alone); A1.2
       (13) and (16) say "a device" (docs/adr/0034-*.md:839-840, :860-861): the discrepancy is named; the pad's "today" was read with that code; the alternative costs 625 bytes a second and changes it.
A1-N5  THE INHERITED CONVENTIONS the texts carry and he owns (SPEC MJ-19; Gate 2's D-8): the mouse's CPI (1000), the hat's origin, the quarter-travel threshold and the first-two-buttons rule, the port pair (AM_PTR_PORT 0, AM_SW_PORT 1).
       Nothing new is asked: none has a primary source, each is named [INHERITED] with its register row; P5 changes none of them (the units are unedited).
(The decisions of ADR-0090 A4 - the named device's conditional, the acceptance, the K lists - are listed in that amendment.)


AMENDS / ANNOTATES (dated notes placed in the amended texts at R0574's Gate 3, after ratification: "Amended by ADR-0093 A1 (R0574), RATIFIED <date> (<his words>); placed <date>.")
-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

| ADR / text | clause | what changes | why | form |
| ADR-0034 A2.4 (table) | row "A1.2 (13) and (16) and the other glue duties of A2.2 (3)" | CLOSED: the pointing and switch duties are carried by P5 (A1.4, A1.5); the pad carries neither timed duty | A2.4 names it P5's | annotation (words W8) |
| ADR-0034 A2.2 (3) | the duties list: "DEV_STATUS at a pointing or switch device's mount and unmount, and the unsupported-device signal"; "the Competition Pro's application driver" | realised on the Pi: DEV_STATUS 0x03/0x02/0x06 by usbh_ptr_mount/unmount (A1.5), the named device by ADR-0090 A4.1 | A2.2 (3) | annotation |
| ADR-0034 | A1.2 (13), (16) "while a device is attached" | read as the pointing device's duties (A1.4 item 3), an arguable point | A1.4 | annotation (words W8) |
| packet contract | section 3, the last paragraph, as ADR-0093 W3 amended it | gains the pointing and switch senders (words W9); the semantics of every type unchanged | A1.4, A1.5 | amendment (words W9) |
| ADR-0093 | "WHAT THIS ADR DOES NOT DECIDE", first bullet (the mouse, the joystick, DEV_STATUS, the 8 ms sample, the walk, the identities: P5) | DISCHARGED by this amendment and ADR-0090 A4 | A1 | annotation |
| ADR-0093 | D1, D3 item 1, D6, D7 items 1-5, D11, D12, D15, D16, D17 | extended by A1.1-A1.7 | the tenants | amendment |
| ADR-0093 | D7 items 1-2 (the publisher's counting and "am_hid_report_init is called", inside the publisher); KB-6.6; KB-12.5's linkage | move to the keyboard's entry points; the publisher returns {published, dropped}; extern (A1.3) | the shared publisher | amendment (behaviour-preserving, proved by T-KBD and T-CELLS re-run) |
| ADR-0093 D11 (R0573's KB-9.5, DEAD) | usbh_dead's order | usbh_dead calls usbh_kbd_dead, THEN usbh_ptr_dead (which first discards a parked mouse report), both before its own usbh_publish() (A1.5 item 2) | the tenants | amendment (behaviour of the keyboard unchanged) |
| ADR-0090 | D6.4, D6.3, D14.1, D14.3, U3, K1-K9 and rule 2 | by ADR-0090 A4, not by this amendment | A4 | cited |
| ADR-0075 / ADR-0079 | D5 / D2.3, the cell rule | applied to ptt (one more 128-byte cell, one writer, written before ctl.start) | A1.6 | annotation (the note ADR-0090 D6.4 placed is extended) |
| R0566's check row M6; R0568's check_usbh_refusals.sh; the drain checks | rows | amended where they live (SPEC MJ-11.6, MJ-11.7); the drain checks re-run, no edit expected | A2.4 | amendment of the checks |
Not amended: ADR-0034's frame, fields and codes; ADR-0068; ADR-0070; ADR-0084; ADR-0086 (the menu's pointing filter exists, kbd_input.c:112-120); ADR-0088; ADR-0089; ADR-0091; ADR-0092; the Manifest; the Roadmap.

THE WORDS OF THE AMENDED TEXTS (what he ratifies; the packet contract is a frozen HAL boundary, Manifest 6.3; each placed at R0574's Gate 3 as the note in the contract's own form, the text below as its body)
-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

W8 (ADR-0034 A2.4, the row "A1.2 (13) and (16) and the other glue duties"; annotation):
  "Under a variant-D image the virtual MCU's glue carries the pointing duties of A1.2 (13) and (16): while a mouse interface is mounted it publishes a PTR_BTN frame stating the current button word at least every 8 ms
   and DEV_STATUS attached once a second, from the USB worker's poll and never from a report completion. The SWITCH device (the joystick) carries neither: its frames are DEV_STATUS at mount, at unmount and for a
   refused device, and SW_STATE on change, as the RP2040's glue sends them. A1.2 (13) and (16) are read as the pointing device's duties, as A2.2 (3) and the RP2040's code read them."
W9 (packet contract section 3, the last paragraph, after ADR-0093's W3; amendment):
  "DEV_STATUS, for a variant-D image: the virtual MCU sends DEV_STATUS attached (ARG 0x01) at the FIRST MOUSE MOUNT, again once a second while a mouse is mounted, and detached (ARG 0x00) at the last mouse unmount, at a
   mouse pipe's disarm and, best effort, when the USB worker dies; it sends DEV_STATUS 0x03 at the first mount of the switch device and 0x02 at its last unmount, a disarm or, best effort, the worker's death, and 0x06
   (switch, refused: reserved bit 2, ignored on receipt) once for a refused switch device. The semantics of DEV_STATUS, of the SEQ-gap rule and of the reserved bits are unchanged."


CONVENTIONS (each constant with its reason; No Magic)
-----------------------------------------------------

| name | value | reason | where |
| mouse arm / report room | 15 bytes | three frames (BTN, DX, DY) | A1.2 item 1 |
| pad arm / report room | 5 bytes | one SW_STATE frame | A1.2 item 1 |
| floor / repeat room | 5 bytes each | one frame, tested before the unit is called | A1.2 item 2 |
| the floor period | 8 ms | A1.2 (16), the ratified words | A1.4 |
| the repeat period | 1 s | A1.2 (13) | A1.4 |
| the copy bounds | 8 (mouse), 64 (pad) | the largest low- and full-speed interrupt payloads, USB 2.0 5.7.3 | SPEC MJ-6.7, MJ-7.7 |
| IP8's rate bounds | 100 a second, 125 a second | the nominal 125 less 20 percent; separates running from not running | SPEC MJ-12.4 |
| pt words | 29 | counters of the two tenants, three of them the pending slot's | A1.7 |
| the pending slot | 8 bytes + a length byte | one mouse report whole: the largest low-speed payload | A1.2 item 2 |


ALTERNATIVES CONSIDERED (Manifest 7.5)
--------------------------------------

- A second ring for the pointing tenants: rejected: one SEQ stream means one stream; two rings need a merge on core 0, a second consumer index and an ordering rule the bridge does not have.
- A small ADR-0094 instead of an amendment: rejected (Form, above).
- Dropping a report group on a full ring, as the keyboard's D7 does: rejected for the new tenants: a drop spends the SEQ values and opens a gap. Discarding a report BEFORE its SEQ is spent (draft 1) was rejected for the MOUSE by Gate
  2 attempt 1 (C1): the floor does not restate a discarded report's buttons, so it can leave a button stuck; the mouse's report is parked instead (A1.2 item 2). For the PAD discarding is kept: the named device restates its
  state 8 ms later. D7's drop remains the rule for the keyboard, whose groups carry edges nothing restates.
- Keeping the mouse discard and stating the lost button edge with a register row and a reader line: weighed (the reviewer's (b)), not taken (A1-N3).
- Both timed duties for the pad: weighed, not taken (A1.4 item 3); an arguable point.
- No timed duties on the wire at all (the loss they guard against is not physical): rejected for Smallest Correct Change; a later release may drop them.


CONSEQUENCES
------------

- One wire, one packetizer, three tenants: the bridge sees what it saw from the RP2040; the SEQ gap rule's blast radius is unchanged (any gap clears both devices' state and the keyboard's held set).
- The mouse costs the wire 126 frames a second at rest; the pad costs frames only on a change.
- The shared publisher's change (A1.3) is the one change of R0573's keyboard code, behaviour-preserving and proved by re-running R0573's T-KBD and T-CELLS; it is the single place where the tenants meet.
- R-USB-PTR-DROP: a dropped edge group leaves the guest's button or switch word stale (mouse: until the bridge's gap rule or the next report; pad: until its next report change); expected 0; the reader FAILs on it.
- The mouse costs the wire nothing it cannot hold: a report that finds no room waits in the slot; a stuck button from a full ring cannot arise (SPEC MJ-8.10).


QUESTIONS FOR FRANCESCO
-----------------------

1. The tenants, the arm test per kind and the pending slot (A1.1-A1.3), including the shared publisher's change in full (A1-N2, A1-N3). 2. A1.4: the mouse carries both duties, the pad carries neither (A1-N1, A1-N4). 3. The inherited
conventions (A1-N5). 4. The words W8, W9. (His E1 is answered.)


REVISION LOG
------------

Draft 1 (2026-11-26): first Gate 1 draft, against R0573's texts at origin/r0573-gate0 85b39078.
Draft 2 (2026-11-26): redraft after the blind Gate 2 attempt 1 (PASS WITH CHANGES). Changes: A1.2 item 2 (the mouse's pending slot, its bound, identities, failure modes and injection; the false sentence withdrawn: C1); A1.2 item 3
(N6's figures); A1.3 rewritten (the publisher's whole change, the two helpers, the externs, the proof by T-KBD and T-CELLS re-run: C2, C3); A1.5 item 2, A1.7 (pt[29], IP10, IP10b, IP4); the DECISIONS section (A1-N1..N5: D-4, D-6,
D-7, D-5, D-8); the alternatives and consequences; the questions. Unchanged: the words W8 and W9, A1.1, A1.4, A1.6, A1.8, A1.9.
Draft 3 (2026-11-26): narrow redraft after the blind Gate 2 attempt 2 (PASS WITH CHANGES, docs/gate2/review_2.txt). Changes: A1.2 items 1-2 (C-A: every refusal of the arm test is a hold, the occupied slot included, with the race that makes it necessary; the
false sentence of the slot's first text withdrawn in SPEC MJ-8.10), the sentence "the slot loses nothing" corrected (N-2: the device folds a press and a release inside one hold window), the edge-group claim for armed pipes only and FP33's ring level 5..14 (N-3), FP34's host-only sub-cases and IP10's DEAD case
(N-7, N-8), A1.3 item 5 (what "re-run unchanged" means, N-6), A1.4 item 1 (the tick's place, N-1), A1.7 (the capture's dependency, N-9), the Amends row for KB-9.5 (N-5), A1-N3's price. Unchanged: A1.1, A1.4 items 2-3, A1.5, A1.6, A1.8, A1.9, the words W8 and W9.


AMENDMENT A2 (R0576; RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)", draft 5; the draft is releases/R0576_USB_Other_Pads/docs/adr_0093_a2_draft.txt, placed at Gate 3) - the switch half of the virtual wire grows from one named pad to every standard joystick: per-pad state, the OR onto one SW_STATE word, the pad as STATE with a deferral
===============================================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)" (releases/R0576_USB_Other_Pads/docs/gate2/ratifica.txt; releases/R0576_USB_Other_Pads/docs/gate2/risposte.md), draft 5 (the 5a text fixes changed nothing in A2), after the blind Gate 2 (four attempts, each PASS WITH CONDITIONS, no block); IMPLEMENTED and FROZEN 2026-12-01 (R0576: his "a: congela e unisci (Recommended)", releases/R0576_USB_Other_Pads/docs/gate5/risposte.md); implemented on the host at Gate 3 of R0576, the sitting S4 PASS 2026-12-01; placed 2026-12-01 at Gate 3 of R0576 from releases/R0576_USB_Other_Pads/docs/adr_0093_a2_draft.txt, unchanged below this status; the dated notes of its table are applied inline above, in the project's form. R0574 is FROZEN (2026-12-01) and merged (merge 365e22b7): ADR-0093 A1 and ADR-0090 A4 stand in main as drafted against, so the letter A2 holds and A1's numbering ("A1.n", "A1-N") stands. The text "UNMERGED" in the next paragraph is the draft's own history. The draft's status line before the ratification read: "PROPOSED, draft 5 (2026-11-30): draft 4 with his answer to Domanda 7 (b) applied as ONE REMOVAL and nothing added (SPEC revision 5, docs/gate2/removal_7b.md), on top of draft 4 (2026-11-30), the answer to the blind Gate 2 attempt 3 (docs/gate2/blind_review_3.md; dispositions in docs/gate2/response_3.md) on top of draft 3, the answer to the blind Gate 2 attempt 2 (docs/gate2/blind_review_2.md; dispositions in docs/gate2/response_2.md) on top of draft 2 (attempt 1: docs/gate2/response_1.md), for a coordinator check of the changed clauses (REVISION LOG). Texts only: nothing was built, run or verified. Input of the re-check and then of his ratification, BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3). Placed, once ratified, at the end of docs/adr/0093-*.md as "AMENDMENT A2", below Amendment A1 (ADR-0089 A1's, ADR-0090 A1-A5's form)."
DRAFTED AGAINST R0574's UNMERGED RATIFIED TEXTS (branch r0574-gate0 head 12d771b4): ADR-0093 Amendment A1 (docs/adr_0093_a1_draft.txt there; "A1.n", "A1-N"), ADR-0090 A4, specs/usb_mouse_joystick.md revision 3 plus notes N-1..N-4 ("MJ-n.m"); and ADR-0093 D1-D18 (R0573, merged). A1 is R0574's: this amendment takes the next letter, A2, correct only if A1 lands first; the letter was checked free on
  2026-11-30 on main and the r057* branches. If it is not, every "A1.n" is re-read (header note). "SPEC" = specs/usb_other_pads.md revision 5, "OP-n.m"; "A5" = docs/adr_0090_a5_draft.txt.
Date: 2026-11-30.
Release: R0576 (P5b of Native USB Input).
Form: an amendment of ADR-0093: its subject, the virtual MCU and the wire, keeps its third tenant (the switch half) and changes that tenant's shape. Not a new ADR (A1's reason: one wire, one SEQ stream, one stage, one publisher). The classifier and the K range are ADR-0090 A5's.
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision. NO DEVIATION. No subagent ran.
Grades: [PRIMARY], [REPO], [OBS], [INF], [CONV], [INHERITED] as the specification's.
His decisions that bind it (premises, not reopened): ADR-0093 D1-D18, A1 (R0574; unmerged); ADR-0090 A5 (drafted with this); his D1 b, D2 a, D3 a ("a: un giocatore ora, due giocatori in una release dopo (Recommended)": every joystick drives the second port, several OR-summed; two players are R-USB-TWOPLAYER), D4 a (the first two buttons) (docs/gate0/risposte.md).
His D5 a (the threshold as today) and D6 a (a Pi-only piece) are recorded (docs/gate1/risposte.md). What is NOT yet his and is put to him with this text: the NAMED DECISIONS below (A2-N1, A2-N2, A2-N4, A2-N5; A2-N3 is deleted) and his answers to Domande 7-10 (docs/gate2/risposte.md: 7 b, 8 a, 9 a, 10 a; A2 was touched by Domanda 7 only, and draft 5 applies it).


SCOPE
-----

All of it compiled only with AM_CORES_USB_PAD (the option AMINDS_USB_PAD, OFF by default; it needs AMINDS_USB_PTR): every image built without it, R0574's candidates included, is byte-identical to the same image built from the base (SPEC OP-3.5).
- src/hal/rpi4/usb_ptr.c: the pad pool, the per-pad word, the combined word, the deferral flag, the ninth entry point usbh_ptr_pad_walk (SPEC 6-7).
- the stat words px[16] and the PADCLS record (ADR-0090 A5.5). No wire cell, no new frame, no change of the packet contract, of the stage, of the publisher or of core 0's drain.


DECISIONS
---------

A2.1 THE SWITCH HALF HAS ONE SLOT PER PAD (amends A1.1 item 4 and MJ-7.6; SPEC OP-6.4, OP-7.1-7.3) [CONV]
 1. A1.1 item 4 said "the tenants share one unit's worth of state each (one mouse converter, one pad map): a second mouse or pad is R-USB-PTR-MULTI". For PADS that is replaced: the glue holds a POOL of 8 slots (the pad tracker's own bound, am_hid_mount.h:32), each an am_pad_map_t (48 bytes), the pad's last decoded switch word, and a used flag (52 bytes). The pipe record's field pm names the pipe's ONE slot (his Domanda 7 b: the first joystick collection only; SPEC OP-4.5). The NAMED device takes a slot at mount from the
    template copied once at init from ptt (A4.1 item 3: unchanged), so the report path has one shape. The mouse is unchanged (one converter).
 2. THE TRACKER stays ONE instance for pads (the third of A1.1 item 3): am_hid_mount_add returns true for the FIRST pad interface only, so DEV_STATUS(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED = 0x03) is sent once, when the first pad mounts, and DEV_STATUS(AM_PKT_DEV_SWITCH = 0x02) once, when the LAST pad goes. The guest sees one switch device (the contract has one: packet_contract_rp2040_pi.md:40; am_packet.h:49-50 [REPO]).
    > **[Annotated by ADR-0093 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.1, A3.3; SPEC TP-7.1-7.3; A3 Amends row "ADR-0093 A2.1 item 2") Still ONE tracker for pads and one switch device class: DEV_STATUS 0x03 at the first pad's mount and 0x02 at the last unmount, as written. Under AM_CORES_USB_PAD2 a player is a USB DEVICE (the worker slot), ranked by its first pad pipe's mount; the guest sees player 2 as a second WORD on the same device class (SW_STATE bit 6, DEV_STATUS 0x0B / 0x0A, ADR-0034 A3.2), sent by A3.4's reconcile. The text above is not removed.
 3. THE ID CHECK, which the unedited decoder does not do (am_pad_report.c:140-149 skips the first byte of a report with a Report ID without comparing it): the glue compares the report's first byte with the report_id of the pipe's slot, decodes the report if it matches, and counts a report that does not (px_rid) without decoding it. [REPO; SPEC W2]

A2.2 THE WORD THE GUEST SEES IS THE OR OF THE MOUNTED PADS' WORDS (his D3 a; SPEC OP-7.3-7.4) [CONV]
 Each report updates its pad's word; the combined word is the bitwise OR over the mounted pads; a frame is published when the combined word differs from the last one sent. Opposite directions of two pads close both switches: the same state a single pad's hat and axes already produce by OR (am_pad_report.c:151-192), the model holding four independent pins (am_pointing_model.c:151-170); no cancellation is invented.
 The first button of every pad is fire (SW bit 4), the second the Amiga's second button (bit 5); the others do nothing (his D4 a; am_hid_descriptor.c:141-147; am_pad_report.c:194-203). Two players are NOT served: they need a second switch word and a second port, a change of the packet contract (R-USB-TWOPLAYER).

 > **[Amended by ADR-0093 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.2; SPEC TP-7.4; A3 Amends row "ADR-0093 A2.2 (the OR)") Under AM_CORES_USB_PAD2 the OR is the case "a mouse is mounted": with a mouse, player 1's word is the OR of every mounted pad's word and there is no player 2, as written; with no mouse, player 1's word is the first device's, player 2 exists when there are two devices and its word is the second device's, and the third and later devices contribute nothing until one of the first two leaves. The text above is not removed.
 > **[Annotated by ADR-0093 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.2; A3 Amends row "A2.2's last sentence") DISCHARGED under AM_CORES_USB_PAD2: "Two players are NOT served: they need a second switch word and a second port, a change of the packet contract": the second word is SW_STATE bit 6 and the second port the first port, owned by player 2 when no mouse is mounted (ADR-0034 A3). R-USB-TWOPLAYER is R0578's. Without AM_CORES_USB_PAD2 (and on the RP2040 path), as written. The text above is not removed.

A2.3 THE PAD IS STATE, NOT EVENT: DEFERRAL INSTEAD OF DISCARD (amends A1.2 item 2's pad clause and MJ-7.7 (d), MJ-8.5 (b); SPEC OP-7.5) [CONV, INF]
 1. THE ARGUMENT R0574 USED, and where it stops: a pad report that finds no room is discarded un-fed (pd_lost) "because the named device restates its state 8 ms later" (A1.2 item 2; MJ-8.5 (b)); MJ-8.5 itself limits that to "the NAMED DEVICE ONLY (122 reports a second whether or not it moves)" [OBS S2b #42, #65-#95]. A generic pad may report on a change only (HID 7.2.4: the default idle rate is infinity for joysticks and mice, PDF p.63 [PRIMARY]),
    so a discarded report loses a direction or a fire for as long as the stick does not change: the class of defect the mouse's pending slot was written for (MJ-8.5, C1).
 2. THE RULE: the decoded word is ALWAYS stored; if the combined word differs from the last sent and there are 5 free bytes (usbh_kbd_free), ONE SW_STATE frame is staged and published; otherwise NOTHING is staged and no SEQ value is spent, and a DIRTY flag is set (px_defer, once per episode). usbh_ptr_hold_poll, on every step before it arms any pipe, sends the combined word when it differs and 5 bytes are free, and clears the flag (px_flush). A state needs no slot per report: only
    the NEWEST word matters, so the deferral costs one flag, not a parked report. The pad pipe stays armed (the arm test's need 5 is unchanged: a held pipe is still possible under it and still re-armed by hold_poll). R0574's pd_lost stays a word and is expected 0.
 3. THE ORDER AND THE INVARIANT: the room test precedes the unit's output as MJ-8.5's does (no SEQ value is spent without room; "a group tested to fit always fits", R0574 spec MJ-8.5, and the publisher drops only when n > room, usb_kbd.c:101-110: a pad's SW_STATE group never returns dropped); the deferral cannot reorder frames (there is one frame kind in play and the newest word is the only one sent); a dirty word is never discarded by an unmount (the unmount recomputes: A2.4).
 4. (Revision 1's item 4, THE RE-SEND AFTER A DROP, is DELETED: C-5. It set dirty and an "unknown" last-sent word when a pad publication returned dropped != 0, a path item 3 rules out; the gaps that clear the guest's switch state come from the keyboard's groups and the untested edge groups, which the pad's flag never sees, the bridge clearing BOTH families on any gap (am_input_bridge.c:90-99); and it set dirty without px_defer, so px_flush > px_defer became possible. R-USB-PTR-DROP stays as R0574 wrote it; a pad's dropped edge group is a FAIL (A1.8's IP4). If he wants the recovery for every tenant, the trigger must be "any tenant's publication returned dropped != 0", a change of R0573's and R0574's result handling: a named change of its own.)

 > **[Amended by ADR-0093 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.4, A3.6; SPEC TP-7.5, TP-7.6, TP-7.9; A3 Amends row "ADR-0093 A2.3") Under AM_CORES_USB_PAD2 the dirty flag covers three targets (player 1's word, player 2's presence, player 2's word): after every pad report, pad mount and unmount, mouse mount and unmount, core 3 compares the targets with what it has sent and stages one group, all or nothing against the ring's room (when player 2's presence changes: DEV 0x0A, SW player 1, DEV 0x0B, SW player 2; when it stays attached: SW player 2 before SW player 1); a refused group sets the flag and the flush completes it; the pad stays state, never discarded for room. Core 3's view of player 2 has a third value, UNKNOWN, which forces a resend; DEAD stages 0x0A when player 2 is on or unknown. The text above is not removed.

A2.4 HOT-PLUG, REMOVAL, DEAD (amends A1.5; SPEC OP-7.6) [CONV; REPO]
 A pad pipe's unmount (the removal path's point, a disarm, rule 1, DEAD): its word is cleared and its slot freed (a classified pipe that never mounted frees its slot at removal too); if it was the LAST pad: DEV_STATUS 0x02, last-sent and combined 0, dirty cleared, and NO SW_STATE(0) (the detach clears the model's switch state: am_pointing_model.c:323-326); otherwise the combined word is recomputed and published under A2.3 (a held fire of the pad that left is released). A refused or unclassified interface sends NOTHING (not even 0x06, which would clear the real pad's state: MJ-7.11, MJ-7.12). A non-last unmount whose group is dropped is a FAIL as any edge group. DEAD stages only the final DEV_STATUS 0x02 (no recomputed SW_STATE for each non-last pad: nothing is published between the unmounts of one DEAD; N-2). The named device's refusal frame 0x06 (MJ-7.11) is NOT sent while a generic pad is mounted (it would clear that pad's state through the model, am_pointing_model.c:323-326; N-3).

A2.5 THE DUTIES ON THE WIRE (restates A1.4; SPEC OP-9.1) [CONV; his A1-N4]
 The pad carries NO floor and NO repeat (A1-N4, unchanged): its frames are DEV_STATUS at the first mount and the last unmount, SW_STATE on a change of the combined word, and now the flush of A2.3 item 2. The ratified words of A1.2 (13) and (16) ("while a device is attached") and A2.2 (3)'s restatement ("pointing") are read as A1 read them.

A2.6 SCANLINE DETERMINISM (extends A1.8, D18; Manifest 4.4; SPEC OP-10.4) [INF]
 R0576 adds NO per-line code on core 0 and no work to the drain loop (D18): the frames core 0 drains are SW_STATE frames that change, at most one per changed report, a few a second, and two DEV_STATUS frames per plug. The state published to the guest depends on the order of frames in the ring, which one producer fixes; the selection (A5.4) runs on core 3 and is not on the guest's path until a frame is published. The time of a drain call is a coherence miss on one cache line (D18 (d)), unchanged; rule L is read on R0576's own image (a criterion at the sitting). [Manifest 4.4]

A2.7 THE OPTION (amends D2; SPEC OP-3) [CONV]
 AMINDS_USB_PAD (default OFF), AM_CORES_USB_PAD; needs AMINDS_USB_PTR (refusal R0576-1); the banner token " usb-pad=on" between " usb-ptr=on" and " disk=". With it OFF everything is as R0574 left it.


WHAT THIS AMENDMENT DOES NOT DECIDE
-----------------------------------

Two players or a second port (R-USB-TWOPLAYER); the analogue threshold's value beyond "as today" (his Domanda 5); the classifier and the K range (ADR-0090 A5); the receiver's verdicts ([PENDING S3b], SPEC 12); the default switch (P6); a floor or repeat for pads; a second mouse (R-USB-PTR-MULTI, mice).


DECISIONS PUT TO HIM BY NAME
----------------------------

A2-N1  THE PAD AS STATE WITH A DEFERRAL (A2.3): R0574's "discard, the device restates" argument is true of the Competition Pro only; for a generic pad the word is stored and the frame deferred. Amends a ratified clause's reasoning (MJ-8.5 (b)) and one text (A1.2 item 2's pad clause). Reason: a change-only pad would otherwise be stuck or lost.
A2-N2  ONE SWITCH DEVICE FOR THE GUEST, MANY PADS BEHIND IT (A2.1, A2.2): one tracker, 0x03 at the first pad and 0x02 at the last, the OR of the words, no cancellation of opposite directions. His D3 a.
A2-N3  (DELETED at Gate 2 attempt 1, C-5: the re-send of state after a dropped group; the number is kept so that the other decisions keep theirs.)
A2-N4  THE THRESHOLD AS HIS CONVENTION (SPEC OP-8): the quarter, "as today" (his Domanda 5, answered a); changing it edits a shared unit (the Pico's decode too) or adds a Pi-only copy of the axis rule: neither without a pad that needs it.
A2-N5  TWO PLAYERS EXCLUDED (A2.2): R-USB-TWOPLAYER, new architecture of its own release (the packet contract's one SW_STATE word, ADR-0034).


AMENDS / ANNOTATES (dated notes placed in the amended texts at R0576's Gate 3, after ratification: "Amended by ADR-0093 A2 (R0576), RATIFIED <date> (<his words>); placed <date>.")
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

| ADR / text | clause | what changes | why | form |
| ADR-0093 A1 | A1.1 item 4 ("one pad map ... R-USB-PTR-MULTI") | a pool of 8 pad slots for pads; the mouse unchanged | A2.1 | amendment (A1 is unmerged at drafting: the note is placed in A1 as it stands after R0574's merge) |
| ADR-0093 A1 | A1.2 item 2 (the pad's room test: "discarded un-fed (pd_lost)") | the word is stored and the frame deferred (dirty flag) | A2.3 | amendment |
| ADR-0093 A1 | A1.5 (unmount) | a non-last pad's unmount recomputes and publishes the combined word; DEAD stages one DEV_STATUS 0x02 | A2.4 | amendment |
| ADR-0093 A1 | the named device's refusal frame (MJ-7.11, 0x06) | not sent while a generic pad is mounted | A2.4 | amendment |
| ADR-0093 A1 | A1.4 and A1-N4 (no floor, no repeat for the pad) | unchanged; annotated: the flush of A2.3 item 2 (a deferred word is sent when room returns; no re-send after a drop exists: C-5) | A2.5 | annotation |
| ADR-0034 | A1.2 (13) and (16); A2.4 rows P5 | annotation: the switch device's frames as above | A2.5 | annotation |
| docs/adr/packet_contract_rp2040_pi.md | section 3 (DEV_STATUS, SW_STATE) | NOT changed; a note that several pads share the one switch word | A2.1 | annotation |
| ADR-0093 | D7 (the arm decision), D15 (reporting) | the pad's word list px[16] and the deferral counters | SPEC OP-11 | annotation |
Not amended: ADR-0093's D1-D6, D8-D14, D16-D18 except by A1; the frame, the codes, SEQ, the stage and the publisher.


CONVENTIONS (each constant with its reason; No Magic)
-----------------------------------------------------

| name | value | reason | where |
| the pad slots | 8 (52 bytes each) | the tracker's bound | A2.1 |
| the pad's need | 5 bytes | one SW_STATE frame (A1.2 item 1, unchanged) | A2.3 |
| the OR | bitwise | his D3 a | A2.2 |


REGISTER (rows)
---------------

R-USB-PTR-MULTI: pads closed here, a second mouse stands. R-USB-TWOPLAYER carried. R-USB-PTR-DROP (R0574's) carried as R0574 wrote it (the narrowing of revision 1 is deleted: C-5). R-USB-PAD-SILENT, R-USB-PAD-STICKS (SPEC 19).


CONSEQUENCES
------------

- The Competition Pro's frames are unchanged for one pad alone (T-WIRE-PAD shows the Pi's call order equals the RP2040's); what changes for it is that a report that finds no room is deferred, not discarded, a case expected absent.
- Two pads give one player: the same guest state as one pad whose buttons and directions are the union.
- A second switch port stays impossible without a change of the packet contract.
 > **[Annotated by ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.1-A3.4; A3 Amends row "ADR-0093 A2.2's last sentence, :885") Discharged by ADR-0034 A3 (R0578): the packet contract's SW_STATE bit 6 and DEV_STATUS bit 3 carry the second player, inside the frozen v1 frame. The text above is not removed.
- The pool is 416 bytes of usbh_state (8 x (48 + 4), SPEC OP-6.5); the deferral is one byte.


QUESTIONS FOR FRANCESCO
-----------------------

1. A2-N1, A2-N2 and A2-N5 as the session's choices he ratifies; Domande 7-10 are answered (docs/gate2/risposte.md: 7 b, 8 a, 9 a, 10 a; A2 was touched by Domanda 7 only, and draft 5 applies it). 2. The threshold (his D5 a; A2-N4) is answered. The wrapper-or-edit question (his D6 a) is ADR-0090 A5's.


REVISION LOG
------------

Draft 1 (2026-11-30): first Gate 1 draft, against R0574's texts at branch r0574-gate0 head 12d771b4.
Draft 2 (2026-11-30): the blind Gate 2 attempt 1 applied (docs/gate2/response_1.md). Changed: A2.1 items 1 and 3 (the slot chain and the dispatch by ID), A2.3 item 3 (the argument for why a pad group never drops) and item 4 DELETED with A2-N3 and the 0xFF convention (C-5), A2.4 (DEAD, the 0x06 skip: N-2, N-3), A2.5, the Amends table, the Conventions table. Not changed: A2.2, A2.3 items 1-2, A2.6, A2.7. Needs a narrow re-check of the clauses named.
Draft 3 (2026-11-30): the blind Gate 2 attempt 2 applied (docs/gate2/response_2.md). Changed: the Amends table row for A1.4 and A1-N4 (C2-10), A2-N4 (Domanda 5 is answered), the Consequences (416 bytes, N2-6), the questions. A2.3's item 2: SPEC OP-7.5's px_flush counts the clearings of the dirty flag, whether or not a frame was sent (N2-7); a report longer than the MPS never reaches the glue as a pad report (SPEC OP-5.2, C2-2), so A2.1's dispatch by Report ID never sees a continuation packet. Not changed: A2.1-A2.4 and A2.6 otherwise.
Draft 4 (2026-11-30): the blind Gate 2 attempt 3 applied (docs/gate2/response_3.md). Nothing in this amendment's own clauses changes: the wire, the per-pad state, the OR and the deferral are as in draft 3. If Domanda 7 is answered b (Recommended since draft 4), the per-pipe chain of slots of A2.1 (items 1 and 3) becomes one slot per pipe (SPEC OP-21.3 lists the removal); the OR over pads of different pipes is unchanged.
Draft 5a (2026-11-30, text fixes only, docs/gate2/response_4.md): no change to A2 (blind review 4 asked for none).
Draft 5 (2026-11-30): his Domanda 7 b applied as ONE REMOVAL (SPEC revision 5; docs/gate2/removal_7b.md). Changed: A2.1 items 1 and 3 (the per-pipe chain of slots and the dispatch over it become one slot per pipe and the Report ID check of the first byte; no `nx`). The OR over pads of different pipes, the tracker, the deferral and the wire are as in draft 4. Needs a narrow check of the two items named.


AMENDMENT A3 (R0578; RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)", draft 4; the draft is releases/R0578_USB_Two_Players/docs/gate1/adr_0093_a3_draft.txt, placed at Gate 3) - the pad pool's assignment: player 1, player 2, the mouse's precedence; the OR of A2.2 becomes the case "a mouse is mounted"
==========================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)", releases/R0578_USB_Two_Players/docs/gate2/risposte.md; the question releases/R0578_USB_Two_Players/docs/gate2/domanda_ratifica.md); placed 2026-12-03 at R0578's Gate 3; IMPLEMENTED on the host at Gate 3; NOT frozen (Gate 5). The text ratified is draft 4, placed from releases/R0578_USB_Two_Players/docs/gate1/adr_0093_a3_draft.txt, unchanged below this status; its paths docs/..., specs/... and tests/... are the release folder's (releases/R0578_USB_Two_Players/); the dated notes of its AMENDS / ANNOTATES rows are applied inline, in the project's form. The draft's own status line read: "PROPOSED, draft 4 (2026-12-03; Gate 2's narrow re-read applied: docs/gate2/revision4_record.txt), revision 3 after the blind Gate 2 round 2 (PASS WITH CHANGES; docs/gate2/round2_review.txt, answered in docs/gate2/revision3_record.txt); before it draft 2 (docs/gate2/revision2_record.txt); for the narrow re-read of R2-1's clauses and his ratification before code. Drafted against ADR-0093 D1-D18 and A1 (R0574), A2 (R0576, FROZEN 2026-12-01) as on main 5af848a1. Letter A3 checked free by a read (the file's last amendment is A2)."
SPEC = specs/usb_two_players.txt rev 4. His decisions: R0578 D2 a, D3 a, D4 b (docs/gate0/risposte.md). The wire side is ADR-0034 A3; core 3's state and counters are ADR-0090 A7.

DECISIONS
---------
A3.1 THE UNIT AND THE ORDER (amends A2.1 item 1 and 2; SPEC TP-7.1-7.3): a player is a USB DEVICE (the worker slot), not an interface; devices are ranked by the order of their first pad pipe's MOUNT (a per-slot `ord`); the receiver's interfaces never obtain a slot and are never ranked; a replugged pad ranks last.
A3.2 THE ASSIGNMENT (replaces A2.2's first paragraph; SPEC TP-7.4): with a mouse mounted, player 1's word is the OR of every mounted pad's word and there is no player 2 (A2.2 as ratified, now the mouse case); with no mouse, player 1's word is the first device's, player 2 exists when there are two devices and its word is the second device's; the third and later devices
     contribute nothing. When the first device leaves the second becomes player 1 and the third (if any) player 2 at once.
A3.3 THE SWITCH DEVICE'S PRESENCE (A2.1 item 2): DEV_STATUS 0x03 at the first pad's mount and 0x02 at the last unmount, as A2.1 says; player 2's presence is DEV_STATUS 0x0B / 0x0A (ADR-0034 A3.2), sent by the reconcile of A3.4.
A3.4 THE RECONCILE (amends A2.3's OP-7.4/7.5 text; SPEC TP-7.5, 7.6): after every pad report, pad mount and unmount, mouse mount and unmount, core 3 compares the targets (player 1's word, player 2's presence, player 2's word) with what it has sent and stages in one of two orders: when player 2's presence CHANGES, DEV 0x0A, SW player 1, DEV 0x0B, SW player 2 (case X); when player 2 STAYS attached, SW player 2 BEFORE SW player 1 (case Y: the shift of the second device to player 1 never shows a word on both ports). The group is all-or-nothing
     against the RING's room (AM_PKT_LEN = 5 bytes per frame, staged frames counted), a refused group sets the existing dirty flag and is completed by the flush; the pad stays STATE, never discarded for room (A2.3). It is NOT atomic for the guest: core 0's drain reads at most 16 bytes a call, so a group can straddle a field hook and the guest can see one field of a prefix; every prefix is acceptable (SPEC TP-7.5a, 9.1). The mouse's own frame at its mount and unmount stays unconditional (the edge reserve).
     CORE 3'S VIEW OF PLAYER 2 HAS A THIRD VALUE, UNKNOWN (round 2, R2-1; SPEC TP-5.4, 7.5, 7.6 (d)): the model releases player 2 at the mouse's attach EDGE with no 0x0A, and core 3 does not mirror that release, so when the mouse's mount leaves the 0x0A owed (the group did not fit) core 3 sets p2_on = UNKNOWN and p2_sent = an impossible word. UNKNOWN differs from "no player 2" and from "player 2", so the next reconcile RESENDS: 0x0A (A2 = 0) or 0x0B then player 2's word, even a zero one (A2 = 1); both idempotent in the model. Without it a mouse that mounts into a short ring and leaves before the flush leaves player 2 dead (the model NONE, core 3 "on") until a plug event. The same mark covers the port's recovery delivering the mouse's 0x01 after core 3's decision. I-DIRTY gains "UNKNOWN implies the flag".
     THE DIRTY INVARIANT (SPEC TP-7.5): whatever is owed (player 1's word, the player-2 presence or word) implies the flag; the flag is cleared only by a reconcile that finds nothing owed, by the first pad's mount and the last pad's unmount (each followed by a reconcile call) and by DEAD. THE LAST PAD'S UNMOUNT (kind 2) settles player 2 (the 0x0A staged after the 0x02, or flagged and flushed): rev 1's claim that the player-2 state was already off was false when the previous reconcile had been deferred (G2-2; SPEC TP-7.7).
A3.5 NO OWNER REPEAT (SPEC TP-7.8; rev 1 proposed one, Gate 2 round 1 DECLINED it): the native image has no loss path for a published owner frame (SPEC TP-5.11), and the repeat would have zeroed player 2's held word once a second. A1.5's mouse repeat is unchanged and never runs with no mouse.
A3.6 DEAD (A1's best-effort group): stages 0x0A when p2_on != 0 (1 or UNKNOWN; SPEC TP-7.9); the pool, the orders and the state (p2_on, p2_sent) are cleared with the slots.
A3.7 WHAT DOES NOT CHANGE: the classifier, the selection, the projection, the named device's path, the tracker, the one SEQ stream, the packetizer, A1.5's mouse DEV_STATUS floor and usbh_ptr_tick, the keyboard. A3.8 COUNTERS BY FRAME (G2-15): PT_MOUNT and PT_UNMOUNT stay the mouse's own frame's; the reassignment's frames count in PD_CHG (player 1's word), PX_P2ON, PX_P2OFF, PX_P2SW (SPEC TP-7.6 (f)).

AMENDS / ANNOTATES (dated notes at Gate 3)
| ADR-0093 A2.1 item 2 ("THE TRACKER stays ONE instance for pads"; "The guest sees one switch device") | annotated: still one tracker; the guest sees one switch device with a second player word on the same device class (ADR-0034 A3) |
| ADR-0093 A2.2 (the OR) | the OR is the mouse-mounted case; the rest is A3.2 |
| ADR-0093 A2.2's last sentence "Two players are NOT served ... (R-USB-TWOPLAYER)" | discharged (annotation, the text is not removed) |
| ADR-0093 A2.3 | the deferral's flag now covers the three targets (A3.4) |
| ADR-0093 D15 (the keyboard glue's counters; R0574 and R0576 appended theirs) | the four words of ADR-0090 A7.5 |
Not amended: D1-D16, A1, A2.4-A2.6.
REGISTER: R-USB-TWOPAD-REAL (D5 b), R-TP-ORDER (with the classifier's exposure, G2-19), R-TP-THIRD (rows 6 and 8: his answer "a: prende subito il posto (Recommended)", docs/gate2/risposte.md); R-TP-REPEAT closed at birth, declined. QUESTIONS FOR FRANCESCO: none (rows 6 and 8 are answered: docs/gate2/risposte.md).
