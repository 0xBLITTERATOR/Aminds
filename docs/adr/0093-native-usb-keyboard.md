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
