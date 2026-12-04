ADR-0090 - Native USB Input's host stack on core 3: the USB worker and its rule set, the event stream, the xHCI host, the hub driver, enumeration, hot-plug and error recovery
=====================================================================================================================================================================

Status: RATIFIED by Francesco 2026-11-23, his words as received: "a: ratifico (Recommended)" (releases/R0568_USB_Enumeration/
  docs/gate0/risposte.md), the text ratified being revision 4 at 48c9159a (Gate 2 PASSED: docs/gate2/mechanical_check_3.md).
  AMENDMENT A1 (the section "AMENDMENT A1" at the end of this file) RATIFIED by Francesco 2026-11-24, "a: ratifico
  (Recommended)" (draft 3 at 1aeed184), with two dated changes since, his N-9 "b: tollerare 14h (Recommended)" and the
  N-9 change's mechanical check (C-7 fix (a), C-8, N-9, N-10) with his "a: confermo le due letture (Recommended)"
  (releases/R0568_USB_Enumeration/docs/gate3/risposte_a1_impact.md, a1_mechanical_check.md). Placed here at R0568's
  Gate 3, 2026-11-24, from releases/R0568_USB_Enumeration/docs/adr_0090_draft.md (unchanged below this paragraph) and
  docs/adr_0090_a1_draft.txt (at 1091acc2). Where ADR-0090's text and Amendment A1 disagree, A1 wins (it amends D10.4,
  D13.7 (b), the S2 log grammar, AT-4's reading, the hypothesis register, the conventions table and the Register);
  the dated notes A1's table "RATIFIED TEXT THAT CHANGES" names are carried by A1 itself and by the notes placed at
  each line. (2026-11-24: the paragraph below said PROPOSED, true only until his ratification. Fixed, not worked around.)
  AMENDMENT A2 (the section "AMENDMENT A2" at the end of this file) RATIFIED by Francesco 2026-11-25, "a: ratifico
  (Recommended)", the text ratified being draft 3 at e8ff0e39 (two path-only renames of its references at 3ea36988),
  with the spec's revision 6 (releases/R0568_USB_Enumeration/specs/usb_host_rev6_delta.txt) and the S2b sheet; his
  answers to its two open points, as received: (A2-vi) "a: no, niente richiesta in P3 (Recommended)" (no HID class
  request in P3, the text as written; the delta's A25, N50 and K101 not applied) and (A2-v) "c: T3 sempre sui tre
  (Recommended)" (T3 on the three devices whatever his keyboard statement, the text as written)
  (releases/R0568_USB_Enumeration/docs/gate4/risposte_s2.md). Placed here at R0568's Gate 3, 2026-11-25. Where
  ADR-0090's text, A1 and A2 disagree, A2 wins for the clauses its table "RATIFIED TEXT THAT CHANGES" names; the dated
  notes that table names are carried by A2 itself and by the notes placed at each line.
  > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** Amendment A3 (R0573) is RATIFIED (the section "AMENDMENT A3" at the end of this file; RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)" (releases/R0573_USB_Keyboard/docs/gate2/ratifica.md; docs/gate1_record.md section 11), draft 5; placed 2026-11-28 at R0573's Gate 3). Where ADR-0090's text, A1, A2 and A3 disagree, A3 wins for the clauses its table "RATIFIED TEXT THAT CHANGES" names; the dated notes that table names are placed at each line.
Before it: Status: PROPOSED, revision 4 (2026-11-23, after Gate 2 attempt 3). Gate 2 attempt 3 (narrow, blind, Opus) returned
  BLOCKED on B3-1 with conditions C3-1..C3-6 and notes N3-1..N3-6 (docs/gate2/blind_review_3.md); revision 4 applies every
  fix exactly as the review specifies it (docs/gate2/response_3.md); the review: a mechanical check of exactly those
  lines then suffices. Before it, Gate 2 attempt 2 (narrow, blind, Opus) returned
  BLOCKED on B2-1 and B2-2 with conditions C2-1..C2-7 and notes N2-1..N2-8, the design unchanged
  (docs/gate2/blind_review_2.md); revision 3 applied every finding (docs/gate2/response_2.md). Before it, Gate 2 attempt
  1 (blind, Opus) returned BLOCKED on
  four citations, B-1 (a)-(d), with conditions C-1..C-15 and notes N-1..N-13, and found the architecture's shape sound
  (docs/gate2/blind_review_1.md); revision 2 applied every finding (docs/gate2/response_1.md). It goes next to a third
  narrow blind re-review on Opus (gate-architecture-review; his Q10 a), together with specs/usb_host.md, the sitting plan and
  the Release Document, and then to Francesco for ratification, BEFORE ANY CODE (Roadmap v2.3 §9B; ADR-0034 A2.4: each companion text
  "drafted at the release that first needs it, put to a blind Gate 2 and ratified by him before code", Manifest §6.3). It
  is placed in docs/adr/0090-*.md at R0568's Gate 3 from this file, unchanged below its status line (R0566's practice for
  ADR-0088, R0567's for ADR-0089).
  - What is his already, and stands as written (premises, not reopened): "decisione b" (Circle consult-only); Q1-Q10
    "tutte raccomandate" (2026-11-21), in particular Q7 a (core 3 to the USB stack), Q10 a (Opus at Gates 2-3 of P1-P3);
    Roadmap v2.3 "a: approvo (Recommended)" and N1-N7 "a: tutte raccomandate (Recommended)" (2026-11-22), in particular
    N2 a (the virtual wire is P4's); R0566's "a: D1 a, D2 a (Recommended)"; ADR-0088 and ADR-0034 Amendment A2 RATIFIED
    2026-11-22; ADR-0089 RATIFIED 2026-11-23 with D1 a ("a: ratifico (D1 a) (Recommended)", texts at 3d080566); R0568's D1
    "A" (USB 3.2 r1.1 admitted as primary for section 8.9 only, by ADR-0088 Addendum A1) and D2 "a: sì, una visita sola
    (Recommended)" (releases/R0568_USB_Enumeration/docs/gate0/risposte.md); his standing rules "dobbiamo ridurre al
    minimo e all'essenziale i run sulla board", "ok avvia automaticamente e non chiedermi conferma", "Ok parallelizza
    tutto il possibile".
  - What the session chose under "ok avvia automaticamente e non chiedermi conferma", each marked THE SESSION'S CHOICE
    where it stands, ratified with this ADR, and each changeable by him at ratification (the text says what changes):
      (i)    the split of work: core 0 keeps PCIe, the notify and BAR0; core 3 owns the xHCI from CNR (D3);
      (ii)   the pace: WFE on core 3's own generic-timer event stream, EVNTI 11, about one poll per 75.85 us; the
             counter spin of ADR-0084 D1.3 as the fallback (D5);
      (iii)  the memory: ADR-0089 D4 (D1 a) carried to the contexts and the transfer buffers; MaxSlotsEn 8; the page map
             (D6);
      (iv)   the hub order: SET_CONFIGURATION, then GetHubDescriptor, then the first Configure Endpoint (D9.3);
      (v)    single TT: a multiple-TT hub left in alternate 0 (D9.6);
      (vi)   one outstanding interrupt-IN transfer per HID interface, counted and not decoded, and the report descriptor
             requested once per HID interface for U7 (D11);
      (vii)  the removal order and the error-recovery budgets (D12, D13);
      (viii) the bounded log drain on core 0 at the status line (D14);
      (ix)   the rule set U1-U12 and its runtime guard (D4);
      (x)    the build option and its refusals (D2);
      (xi)   every value of the conventions table;
    and, at revision 2, under the same instruction (each recorded where it stands):
      (xii)  B-1 (a): EVNTIS (CNTKCTL_EL1 bit 17) cleared explicitly, so EVNTI 11 means counter bit 11 whatever FEAT_ECV
             says (D5.2);
      (xiii) B-1 (b): the hub request timeout 50 ms PER STAGE, as USB 2.0 §11.24.1 states it (D13.5);
      (xiv)  B-1 (d): the four USB cells are an AMENDMENT of ADR-0075 D5 (as ADR-0084 row 3a amended it for one cell),
             a change to a ratified rule of his (D6.4, Amends row 11);
      (xv)   C-3: after a failed hub Configure Endpoint no request is sent: Disable Slot, then abandon (D9.3 (4));
      (xvi)  C-7: the four worker units compiled with -fno-jump-tables and holding no const table, so U10 stays strict
             (D1.1, D4 U4, U10);
      (xvii) C-14: interrupt IN is kept in P3 although Roadmap v2.3 §9B lists "interrupt IN" in P4's row - a SCOPE MOVE
             from P4, disclosed here and in his sheet, because it is the only way S2 can read the periodic path through
             the internal hub's TT (U5) before P4 builds the keyboard on it (D11.2);
      (xviii) C-10 and C-11, the two safety rules the review asked for: core 0 also turns the VL805's bus mastering off
             when core 3 faults or stops polling (D13.7), and the stacked case of his D2 (a) has its own build-time
             tolerance rule with a VOID verdict (D15.5);
    and, at revision 3 (Gate 2 attempt 2), under the same instruction:
      (xix)  B2-2: every control-transfer bound counted per data packet, as the sources count it: a hub request's Data
             TRB 50 ms x ceil(wLength / MPS), then 50 ms to the Status TRB (USB 2.0 §11.24.1 p.447); a standard request's
             Data TRB 500 ms x ceil(wLength / MPS), then 50 ms to the Status TRB (§9.2.6.4 p.274) (D13.5);
      (xx)   C2-2: H17 dropped from P3's dependencies; how INFO, NOT SEPARABLE and pre = 1 count; VOID narrowed to the
             refuted part the failing row uses, its line printing P3's failure detail (D15.4, D15.5);
      (xxi)  C2-3: -fno-tree-switch-conversion added, constant-initialised automatic aggregates and zero-initialised ones
             above 16 bytes forbidden, the four objects' .rodata* sections required empty, Gate 3 proving it on the real
             units (D1.1, U4);
      (xxii) C2-4: U5 written against the disassembled AND forms, U2's sequence match narrowed so the system-register
             block is U5's alone (D4);
      (xxiii) C2-5: an abandoned device's port disabled before the default-address token is released (D8.1, D13.3);
      (xxiv) C2-7: ClearTTBuffer on a control STALL too, harmless by p.452 and the simpler rule (D9.7, D13.2);
      (xxv)  N2-1: a hub of more than 14 ports is configured but nothing below it is enumerated, so P3 agrees with xHCI
             footnote 106 under either reading of it (D8.4).
  - What is the session's proposal otherwise, marked PROPOSED below: the rest of D1-D16, the hypothesis register and the
    Amends table.
Date: 2026-11-23.
Release: R0568 (P3 of Native USB Input, NATIVE_USB_INPUT_MILESTONE_STATE.md). Serves P3; P4 and P5 build on D3-D14 by their
  own text.
Satisfies: Roadmap v2.3 §9B, P3's row ("The worker on core 3; port power, reset and status change; Address Device;
  descriptors; the internal hub enumerated first, alone, then the devices behind it through the TT; configuration; plug and
  unplug; the device tree printed"); ADR-0034 A2.4's P3 row (docs/adr/0034-keyboard-serial-input-and-external-input-
  offload.md:1124): "ADR-0079 D1.3 and its R0546 annotation (0079:131), ADR-0084 D1.1 (0084:101) and Amends row 1
  (0084:376): 'core 3 stays idle' | core 3's USB worker and its worker rule set | P3"; ADR-0088's Register row "the four
  USB 2.0 package files on chapter 9/11 subjects ... owed ... P3's Gate 2" (0088:148).
Amends (the AMENDMENT rows of the table at the end; revision 3, Gate 2 N2-3: revision 2 listed annotations here too):
  ADR-0079 D1.3 (row 1), ADR-0084 D1.1 (row 2), ADR-0074 D8.1-D8.2 (row 4), D3 step 9 and D8.3's wake-source list (row
  4a), ADR-0081 D2.2 (row 4b; revision 4, Gate 2 N3-3), ADR-0084 D3.5 as amended by ADR-0089 row 1 (row 5), ADR-0089 D3
  (row 7) and D6.3 (row 9), ADR-0075 D5 as amended by ADR-0084 row 3a (row 11). Annotates: ADR-0084 Amends row 1 (row 2),
  ADR-0079 D3 W1 (row 3), ADR-0081 D10.7 (row 4b), ADR-0089
  D1.2 (row 6), D4 (row 8) and D8.4 (row 9a), ADR-0034 A2.4 (P3 row, row 10), ADR-0088 S1 and its Register (row 12),
  ADR-0074 D4.5
  (R-SMP-MAPCOUPLE), SIMD Paths' R-PRES-CORE3. Not amended: ADR-0008, ADR-0057, ADR-0068, ADR-0070.
Form: a new decision record (R0568 Gate 0 §4.1). The repository's precedent (ADR-0088 Form; ADR-0089 Form): a new subject
  gets a new ADR, the widening of an existing decision an amendment through the new ADR's Amends table (ADR-0089 amended
  ADR-0084 D3.5 that way; ADR-0084 amended ADR-0074 D8 that way). The source admission is ADR-0088 Addendum A1, a separate
  one-line text (ADR-0073 A1's precedent).
Model in force: Opus 5.5 (claude-opus-5-5). .claude/settings.json carries no model key. The Gate Model Policy puts Gate 1
  on Sonnet even in an escalated release (docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rule 13): this Gate 1 ran on Opus,
  the session in force, a recorded deviation (rule 14; CLAUDE.md, "Model changes are never a reason to stop").
Manifest §6.3: a new worker on a new core, a new HAL device class (an xHCI host and a hub driver), a change of a
  secondary's system-register state (the event stream) and a widened mailbox caller list are architecture and HAL
  boundary; he ratifies them.

Citation forms. "G0 n.m" = R0568's Gate 0 record, releases/R0568_USB_Enumeration/docs/gate0_research.md §n.m; "E<n.m>" its
  numbered facts; "X<n>" = docs/gate0/ev_extracts.txt; "SPEC <n>" = specs/usb_host.md §<n>; "P2 SPEC <n>" = R0567's
  specs/usb_probe.md §<n> (branch r0567-gate0, revision 4). xHCI = Intel 868295 rev 1.2c (ADR-0088 S1), page numbers of
  the document (printed = PDF page for this file). USB 2.0 = the usb.org package of 2025-06-03 (ADR-0088 S1), PDF pages
  (printed folio = PDF page minus 28). USB3 §8.9 = USB 3.2 Revision 1.1 (June 2022) §8.9, admitted by ADR-0088 A1 for the
  Route String format only. DDI 0487 = Issue M.d at its pin (80d589a4...). Repository lines at main 09a66ad7 unless named.
  Grades as ADR-0089: [PRIMARY], [VENDOR], [HYP] (ADR-0088 S2; one witness on PCIe and the VL805 quirks), [REPO], [OBS],
  [INF] (this text's inference), [CONV] (a convention this text declares, Manifest §7.2: a chosen value with its reason,
  not a fact). New here: [P2:Hn] marks a P3 choice that rests on ADR-0089's hypothesis Hn, NOT YET READ AT S1 (S1 has not
  run): if S1 refutes Hn, the choice is revisited before the S2 image is built (D15.4).
  > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.7
  > I-1) For B1-B4, "P2 SPEC <n>" is revision 5 as merged to main. The text above is not removed.


CONTEXT
-------

1. What P3 is (Roadmap v2.3 §9B, P3's row, quoted under Satisfies). The proof on the host is "the enumeration state machine
   against a scripted controller model; the board: U5, U6, U7"; the risk "high: hub and TT, VL805 quirks". Sitting S2: one
   boot. The HID decode, the virtual wire and the guest's input are P4 and P5 (N2 a): in P3 the guest's input stays the
   RP2040 over UART0, in every image.

2. What P2 gives P3 (ADR-0089, ratified; not yet sat). The PCIe path (D5, pcie_rpi4), the two Device descriptors of the
   probe image (D3), the DMA policy (D4, D1 a: cacheable, explicitly maintained), the notify and its evidence rule (D6.2),
   the stop-and-disable (D8.4), the mailbox caller amendment (ADR-0084 D3.5 via ADR-0089 row 1). ADR-0089 D1.2: "P3 may
   keep pcie_rpi4 by its own ratified text; usb_probe is research and P3 decides whether to keep, change or remove it."
   Every one of these rests on hypotheses H1-H17, read at S1, which has not run.

3. The cores today [REPO]. Core 0 runs the bus process, presentation, Paula's output and the HAL halves (ADR-0079 D1.2);
   core 1 Denise's replay (ADR-0079 D1.1, ADR-0081); core 2 the flip worker (ADR-0084 D1); core 3 the assembly idle loop
   (smp_entry.S:241-262: the core-1 branch under AM_CORES, the core-2 branch under AM_CORES_FLIP, then
   "wfe; ldr; add; str; b smp_idle"). Every secondary clears the event streams at its EL2 entry (ADR-0074 D3 step 9;
   smp_entry.S:99-107: CNTHCTL_EL2.EVNTEN and CNTKCTL_EL1.EVNTEN cleared, CNTVOFF_EL2 = 0). DAIF is all 1 on every core;
   G-GIC is trigger-only; R-SMP-ASYNC's trigger is the first unmask. R-PRES-CORE3 (SIMD Paths) is HELD, core 3 promised to
   USB (Q7 a).

4. The rule set pattern [REPO]. ADR-0079 D3 (W1-W9, Denise) and ADR-0084 D2 (F1-F10, the flip worker) each permit one C
   worker on one secondary, with an assembly entry holding exactly one bl, a closed call graph, a neutral include set and
   an instruction scan of the linked ELF with --selftest mutants (tests/den_worker_scan.py, tests/flip_worker_scan.py).
   ADR-0079 D3 W1 as annotated by ADR-0084: "One worker per secondary core".

5. The controller's programming model is xHCI 1.2c [PRIMARY], read with the VL805 an xHCI 1.0 controller (ADR-0088 S1: "a
   1.1 or 1.2 feature is used only behind the capability bit that announces it"; HCIVERSION 0x0100 is H10). The bus and
   the hub are USB 2.0 chapters 7.1.7, 9 and 11 with both errata [PRIMARY]; the four package files owed before this Gate 2
   are read whole and dispositioned (docs/gate0/sources_r0568.md §2: one parser rule, IAD; nothing else changes). The
   Route String's format is USB3 §8.9 [PRIMARY by ADR-0088 A1, once he ratifies it]. The VL805's quirks are [HYP]
   (rpi-6.12.y dcc3a57b, ADR-0088 S2).

6. The architecture of waiting [PRIMARY]. "An implementation that includes the Generic Timer can use the system counter to
   generate one or more event streams, to generate periodic wakeup events as part of the mechanism described in Wait for
   Event" (DDI 0487 D12.2.3, X8). CNTKCTL_EL1: EVNTI, bits [7:4], "Selects which bit of CNTVCT_EL0, as seen from EL1, is the
   trigger for the event stream"; without FEAT_ECV's EVNTIS "this field selects a trigger bit in the range 0 to 15";
   EVNTDIR, bit [3], 0b0 "A 0 to 1 transition of the trigger bit triggers an event"; EVNTEN, bit [2], "enables the
   generation of an event stream from CNTVCT_EL0 as seen from EL1" (DDI 0487 D24.10, printed D24-11286/11287;
   EVNTIS, bit [17], "When FEAT_ECV is implemented: Controls the scale of the generation of the event stream", 0b0 "The
   CNTKCTL_EL1.EVNTI field applies to CNTVCT_EL0[15:0]", 0b1 "... applies to CNTVCT_EL0[23:8]", "Otherwise: Reserved,
   RES0", reset UNKNOWN (D24.10.15, printed D24-11284) (docs/gate1/ddi0487_md_cntkctl_evnti.txt; EVNTEN also R0535's
   extract). A WFE wake source: "An event from a Generic Timer
   event stream" (D1.7.1.2, quoted in ADR-0074 D8.3 [read]); spurious wakeups must be tolerated (same place). CNTFRQ is
   54,000,000 on this board [OBS: "cntfrq=54000000", releases/R0454_Audio_DMA_Delivery/tests/target/
   07-R0454a3_boot1_ks_target.log:58] and CNTVOFF_EL2 = 0 on every secondary [REPO, smp_entry.S:104].


DECISIONS
---------

D1 - The HAL units (PROPOSED)

1. New files under src/hal/rpi4/ (ADR-0008's confinement; nothing in src/machine/, include/aminds/, reference/), all built
   only with the option of D2:
   - usb_boot.c, usb_boot.h: CORE 0's part. At initialisation: the PCIe bring-up through pcie_rpi4 (kept, ADR-0089 D1.2),
     the device identity, the notify with ADR-0089 D6.2's evidence rule, BAR0 placed, the VL805's Command register (memory
     space, bus master) on, the start word (D3). At run time on core 0, at the status line only: the " usb:" status field,
     the bounded log drain (D14), and on DEAD the configuration half of the stop-and-disable (D13.7). Prefix usb0_. Its one
     mailbox binding is usb0_prop (D3.5).
   - smp_usb_ctx.c, smp_usb_ctx.h: the descriptor word g_usb_ctx and the shared block g_usb_cells (D6.3), as
     smp_flip_ctx.{c,h} hold the flip core's (ADR-0084 D1.2).
   - usb_cells.h: the layout of the shared block (types and _Static_assert'ed offsets), included by both cores' units.
   - smp_usb_worker.S: core 3's assembly entry (D4 U2, D5).
   - usb_worker.c: usbh_worker_step, the one C function the assembly calls; the step's scheduler and timers; the stat cell
     and the log producer.
   - usb_xhci.c: the controller: start (CNR onwards), rings, commands, events, contexts, doorbells, the maintenance, the
     VL805 quirks.
   - usb_enum.c: USB 2.0 chapter 9: the per-device enumeration state machine, the descriptor walk.
   - usb_hub.c: USB 2.0 chapter 11: the hub class driver, ports, change reporting, the TT duties.
   - usb_host.h: the worker's internal types and declarations (no HAL header included).
   - usb_host_hw.h: the ONE seam between the worker's units and the hardware: 32-bit MMIO read and write, the counter and
     its frequency, the two cache-maintenance forms, the physical address of a pointer. On the board each is a static
     inline function on the instruction or register; on the host (SPEC 11, T-ENUM) the same names are bound to a scripted
     fake controller, so the state machines the board runs are the ones the host proves (ADR-0089 D1.1's shape).
   Every C identifier of the worker's units begins usbh_ (functions, objects, macros USBH_); every one of core 0's begins
   usb0_ (USB0_). The worker's units are compiled -fno-lto, -mgeneral-regs-only, -mno-outline-atomics, the flip worker's
   flags (ADR-0084 D1.2), and -fno-jump-tables -fno-tree-switch-conversion (THE SESSION'S CHOICES (xvi) and (xxi), Gate
   2 C-7 and C2-3). REVISION 3 CORRECTS REVISION 2'S CLAIM that -fno-jump-tables alone keeps .rodata empty: the
   reviewer's GCC 15.2 probe at these flags (docs/gate2/blind_review_2.md, C2-3) found three other sources - a
   value-returning switch becomes a CSWTCH table by switch conversion, which -fno-jump-tables does not cover (hence
   -fno-tree-switch-conversion); a local array with a constant initialiser becomes an anonymous .LC blob in .rodata even
   with that flag; and `= {0}` on a larger struct becomes a memset call. So the units also hold no automatic aggregate
   with a non-zero constant initialiser and no zero-initialised automatic aggregate above 16 bytes [CONV: the 16 is a
   bound written down, not GCC's documented threshold; such objects are filled field by field or by a volatile loop],
   and the proof is mechanical, not argued: U4 requires every .rodata* section of the four objects to be of size 0
   (objdump -h), U3 forbids memset and memcpy, and Gate 3 shows both on the real units (SPEC 13, AT-4). The units are
   built as the image is, at -O3 -mcpu=cortex-a72 (src/hal/rpi4/CMakeLists.txt:76), and attempt 3's probe at those flags
   (docs/gate2/blind_review_3.md, N3-1) named three more sources, all caught by U4's objdump clause, U10 or U3: a
   never-written NON-const `static uint8_t tab[8] = {...}` promoted to .rodata; a compound-literal store `*p = (struct
   ctx){1, ..., 8}` emitted as a .rodata blob; and `(struct s){0}` of 64 bytes as a memset call. The source clause of U4 is
   therefore a GUARD, and the object and ELF checks are the proof (revision 4, N3-1). So the linked ELF shows their call graph and the LTO input set of the image gains only the main.c
   hunks of D3.2 [CONV: the per-colour-clock function's layout, which LTO decides, is the thing check_cck_structure guards,
   D16.3].
2. Kept: pcie_rpi4.c/.h (ADR-0089 D1.2), called from usb_boot.c only, unchanged. NOT built in a P3 image: usb_probe.c/.h and
   usb_probe_hw.h (one instrument per image; they stay in the tree as R0567 leaves them, and the probe image builds as
   before, D2.4).
3. ADR-0008 is not amended. The abstract HAL interface it defers stays deferred: usb_host_hw.h is internal to the worker's
   units, not a HAL interface.

D2 - The build option (THE SESSION'S CHOICE (x); PROPOSED)

1. AMINDS_USB_HOST (CMake option, default OFF) defines AM_CORES_USB=1. The macro begins AM_CORES because
   tests/r0542_frozen_view.py resolves exactly the AM_CORES\w* conditionals OFF in the files it views (ADR-0084 D8.1's
   reason, the same mechanism): the hunk of smp_entry.S needs no declared patch; the files with declared layers (mmu.c,
   main.c, the board CMakeLists, am_fb_rpi4.c if a check views it) gain R0568's layer (SPEC 10.1).
   > **[Annotated by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (SPEC MJ-3; ADR-0093 A1.9; Amends row D2, D2.4, D5) AMINDS_USB_PTR (macro AM_CORES_USB_PTR, default OFF) needs AMINDS_USB_KBD and therefore AMINDS_USB_HOST (refusal R0574-1); the banner token " usb-ptr=on" follows " usb-kbd=on" and precedes " disk=". Cited here, decided there.
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (SPEC OP-3; ADR-0093 A2.7; Amends row D2, D2.4) AMINDS_USB_PAD (macro AM_CORES_USB_PAD, default OFF) needs AMINDS_USB_PTR (refusal R0576-1); the banner token " usb-pad=on" follows " usb-ptr=on" and precedes " disk=". Cited here, decided there.
   > **[Amended by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A6.1; SPEC DS-3.1..3.4; SPEC 18 row 1) "Default OFF" no longer holds: the defaults of AMINDS_USB_HOST, AMINDS_USB_KBD, AMINDS_USB_PTR and AMINDS_USB_PAD are COMPUTED once, at the first configure. AMINDS_USB_HOST is ON iff the eighteen terms of the predicate S hold (the drives' thirteen, AMINDS_FLIP_CORE, AMINDS_FLIP_CUT, NOT AMINDS_BOARD_HASH, NOT AMINDS_CORE0_PROBE, NOT AMINDS_USB_PROBE); each dependent is ON iff S holds and its parent is effectively ON, so `-DAMINDS_USB_HOST=OFF` alone builds the RP2040 image. A build directory configured before P6 keeps the value it first computed. The text above is not removed.
   > **[Amended by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.1; SPEC TP-3.1-3.3, TP-3.5; A7 Amends row "D2.1/A6.1") A fifth option, AMINDS_USB_PAD2 (macro AM_CORES_USB_PAD2, defined on every unit of an image built with it): its default is COMPUTED once, at the first configure, ON iff A6.1's predicate S and the effective AMINDS_USB_PAD; it needs AMINDS_USB_PAD (refusal R0578-1). `-DAMINDS_USB_HOST=OFF` still gives the RP2040 image (== kernel8-r0575-shipped.img when named r0575-f); `-DAMINDS_USB_PAD2=OFF` gives R0577's image (== kernel8-r0577-shipped.img when named r0577-f). A6.1's identity statement holds for every image the new option's predicate excludes. The text above is not removed.
2. It NEEDS AMINDS_FLIP_CORE=ON (which brings AMINDS_SMP and AMINDS_SMP_CORES: the image is the shipped configuration plus
   the option, the flip core, the cut, the cores and the disk menu as shipped, so the same boot reads the machine
   undisturbed) and AMINDS_KICKSTART_ROM. It is REFUSED with AMINDS_USB_PROBE (one instrument per image; and both claim the
   init-time slot after the secondary release), AMINDS_BOARD_HASH (the hash image must not be perturbed), AMINDS_CORES_K and
   AMINDS_CORE0_PROBE (one research instrument per image). Every other research option is refused already by
   AMINDS_FLIP_CORE. Each refusal a FATAL_ERROR in the file's form, naming the fix, R0568-1..R0568-6 (SPEC 2).
   > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.2 (2)) R0568-6 is lifted for AMINDS_USB_KBD only: the refusal reads "AMINDS_USB_HOST with AMINDS_CORE0_PROBE and not AMINDS_USB_KBD"; R0568-4 stays (A3.3). The text above is not removed.
   > **[Amended by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A6.2; SPEC DS-5.1..5.3; SPEC 18 row 2) R0568-2 refuses `AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE AND NOT (AMINDS_BOARD_HASH AND AMINDS_SMP_CORES)`; R0568-4 refuses `AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND (NOT AMINDS_USB_KBD OR AMINDS_CORES_FORCE_WAIT)`. The hash image with the host is therefore a cores hash image with the four options and NO flip core; the hash image without the cores, the host with the hash but no keyboard, and the forced-wait image W with the host stay refused. Every other refusal of D2.2 stands. The text above is not removed.
3. With the option OFF every image is byte-identical to the same image built from R0568's base: F (shipped), H
   (board-hash), the bootstrap default, AND R0567's probe image (-DAMINDS_USB_PROBE=ON), kernel8.img and the ELF, cmp,
   R0566's differential method (SPEC 9). The milestone's rule "Default images byte-identical until P6" (U8; the ADR-0086 D8
   precedent).
   > **[Amended by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A6.1 item 3; SPEC DS-4; SPEC 18 row 1) D2.3 reads from P6: "every image the predicate excludes, and the RP2040 image (the four options OFF), is byte-identical to the base's"; the default image is no longer F: it is the pair (the native USB host and the external drives). The milestone's rule "default images byte-identical until P6" ends here. The text above is not removed.
4. The banner token " usb-host=on", at the place R0567 gives " usb-probe=on" (after " disk-menu=on", before " disk="; the
   two options are mutually refused, so the slot is never shared).
   > **[Amended by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.1; SPEC TP-3.4; A7 Amends row "D2.4 (the banner)") With AMINDS_USB_PAD2 the banner gains the token " usb-pad2=on", directly after " usb-pad=on". The text above is not removed.
5. IF HE REFUSES the option's shape: nothing of D3-D14 changes; only the names and refusals of SPEC 2.

D3 - The split of work between core 0 and core 3, and the handover (THE SESSION'S CHOICE (i); PROPOSED)

1. Core 0, at initialisation only, at R0567's point (kernel_main, after smp_rpi4_release_all() and before marker 5,
   main.c:3577-3597, long before the Kickstart stage's fc_start closes core 0's mailbox): pcie_rpi4's bring-up (ADR-0089
   D5; P2 SPEC 6 S0-S5) [P2:H1-H5, H7, H13; resting on S1's RESULT PASS, D15.4; H17 printed only]; the device's identity 1106:3483 [P2:H6]; the notify with the evidence
   rule unchanged (ADR-0089 D6.2: form A, form B only if A is unrecognised or leaves no evidence; no read of the controller
   without evidence) [P2:H8, H9a, H9b]; the post-notify re-read of the root complex's registers (ADR-0089 D6.4); BAR0 placed
   at PCIe 0xF800_0000 = CPU 0x6_0000_0000 and refused above 64 MB (ADR-0089 conventions); the VL805's Command register
   memory space and bus master on - P2 SPEC 6's S0-S8 configuration half, through pcie_rpi4. Core 0 NEVER reads or writes
   the xHCI's memory space in a P3 image (no CNR poll, no capability read): the first access through the outbound window is
   core 3's. Every step is bounded as ADR-0089's conventions bound it, and printed by core 0 as "[USBH] boot ..." lines
   (D14.2).
   > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.1,
   > A1.2) The notify-sent flag is set before the first usb0_prop (A1.1); cmd= on the notify line (A1.2); the Command
   > register written 0 before BAR0 is sized, cmd0= on the bar0 line (A1.2). The text above is not removed.
2. The handover [CONV, ADR-0084 D1.2's shape]: one descriptor word g_usb_ctx, the address of g_usb_cells, filled by core 0
   IMMEDIATELY before smp_rpi4_release_all by an address-of expression only (ADR-0081 D2.4's rule); core 3's assembly
   reloads it on every pass of its wait and never dereferences zero; it then waits, with yield, for ctl.start (ldar). Core 0
   fills ctl {xhci_cpu_base, w50, evidence form, link status} and release-stores ctl.start = 1, or ctl.start = 2 ("no
   controller") on any FAIL of the S0-S8 part, after which core 3 goes to its idle loop and never touches the outbound
   window. Core 0's start store is the last thing usb_boot_run does; it never waits for core 3.
3. Core 3, from start = 1: everything of the xHCI from CNR onwards (D7.1: CNR, HCH, HCRST, MaxSlotsEn, DCBAA, scratchpad,
   command ring, ERST, interrupter registers, Run), then the steady state (D7-D13). Core 3 is the controller's only owner
   from its first access to the end of the boot: no ring, command state or dequeue pointer ever changes hands between
   cores [INF: that is the reason for the split].
4. Why the split here [INF]. The mailbox and configuration space must be core 0's (ADR-0084 D3: core 2 owns the mailbox
   after the handover; the notify must precede it, ADR-0089 D6.4); the controller has one owner from Run to the end; core
   0's added boot time is the probe's own, bounded; its per-line work gains nothing (D16.3). Rejected, recorded: core 0
   runs the probe's S8-S11 too and hands a running controller to core 3 - it reuses what S1 sat but moves the rings, the
   command state and the event ring's dequeue across cores at the handover and puts xHCI MMIO on core 0 again.
   IF HE CHOOSES that alternative: D3.1 gains S8-S11 (P2 SPEC 6), D3.2's ctl gains the rings' states, and D7.1 starts at
   Run; the spec's T-ENUM gains a handover scenario.
5. The mailbox caller (Amends row 5). In an image built with AMINDS_USB_HOST, ADR-0084 D3.5's closed list gains one
   init-time caller on core 0 before the handover: usb_boot.c's usb0_prop, reached only from kernel_main through
   usb_boot_run, after smp_rpi4_release_all and before marker 5, through ADR-0089 D6.3's one function
   am_fb_rpi4_probe_property (compiled in a USB-host image too: its #ifdef widened, Amends row 9), for tag 0x00030058 only
   (the notify; no board or firmware revision is asked: S1 reads them). usb0_prop is the function's only caller in a
   USB-host image, as usbp_prop is in a probe image; the two are never in one image (R0568-1). The check is amended where
   it lives (tests/check_flip_mbox.sh M1, M2, M3, M9; SPEC 10.3).

D4 - The core-3 worker and its rule set U1-U12 (THE SESSION'S CHOICE (ix); PROPOSED; ADR-0079 D3's shape)

The USB worker is a third C worker on a third secondary, under ADR-0079 D3 W1 as annotated by ADR-0084 ("one worker per
secondary core"); ADR-0074 D8.1-D8.2 are amended for it as they were for Denise's and the flip worker (Amends rows 3, 4).
Its rules are checked by tests/check_usb_worker.sh (with tests/usb_worker_scan.py and --selftest) on the LINKED ELF of
every image that contains it, over the code reachable from usbh_worker_step by direct branches (clone suffixes resolved),
plus smp_usb_worker.S. One fixed list, one line per rule, [PASS]/[FAIL]; exit 1 on a failure, 2 on a usage error;
--selftest plants each rule's mutant and requires its named rule AND NO OTHER to fail (SPEC 5).
  > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1) "The code reachable from usbh_worker_step by direct branches" ends, for an image built with AMINDS_USB_KBD, at the usbh_kbd_ entry points of usb_kbd.c, whose closure is the K range, checked by the rules K1-K9 and THE EXCEPTION of A3.1; U1-U12 keep their text for the worker's range. The text above is not removed.

  U1  ONE WORKER ON CORE 3. smp_idle gains, under #ifdef AM_CORES_USB, "cmp x21, #3; b.eq smp_usb_worker" AFTER the core-2
      branch and before the idle loop, which is unchanged; no other branch out of smp_entry.S is added.
      > **[Amended by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A6.3; SPEC DS-5.4; SPEC 18 row 3) U1 reads: "smp_idle gains, under #ifdef AM_CORES_USB, `cmp x21, #3; b.eq smp_usb_worker` after the core-1 branch and, in an image that has one, after the core-2 branch, and before the idle loop, which is unchanged". The two instructions, the order of the source file and the check (check_usb_worker.sh U1) are unchanged; in an image without the flip core (the hash image with the host, A6.2) there is no core-2 branch to follow. The text above is not removed.
  U2  THE ENTRY IS ASSEMBLY, ITS FORM FIXED. smp_usb_worker.S: the stack painted above the canary as smp_den_worker.S does;
      the descriptor wait "ldr x19, [x9]; cbz x19, pause; ldar w0, [x19]; cbnz w0, go; pause: yield; b wait" - ctl.start
      is the first word of the shared block, offset 0, because LDAR takes a base register only, [Xn] (Gate 2 C-8);
      at go: start != 1 -> uw_idle; then the event-stream set-up of D5 (one mrs, TWO masking instructions - bic of bits
      [7:2] and bic of bit 17 - the value, one orr, one msr cntkctl_el1, one isb; revision 3, Gate 2 C2-4); then uw_loop: "mov x0, x19; bl usbh_worker_step; cbnz w0, uw_idle; wfe; b uw_loop"; uw_idle: "wfe; b
      uw_idle". Exactly one bl, to usbh_worker_step; wfe only at uw_loop and uw_idle; every other branch target a label of
      the file. U2 checks the CONTROL-FLOW SKELETON (the labels, the wait, the start test, the loop, the idle); the
      instructions between uw_go's b.ne and uw_loop are U5's alone, so a mutant there fails U5 and not U2 (C2-4). U2's
      FILE-WIDE counts - exactly one bl, to usbh_worker_step, and every branch target a label of the file - apply to the
      WHOLE file, that block included (revision 4, Gate 2 C3-2).
  U3  CLOSED CALL GRAPH. Every direct branch target that leaves its function, in the range, is a function whose name begins
      usbh_ and which is defined in one of the four worker units; no memset, memcpy or compiler helper is reached (zeroing
      and copies are volatile 32-bit loops, as R0567's units do; tests/check_audio_lazy_structure.sh (d) lists every
      memset/memcpy in src/ and stays as it is); -mno-outline-atomics is in the units' flags.
      > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1) "A function whose name begins usbh_ and which is defined in one of the four worker units" holds for the worker's range; the usbh_kbd_ entry points of usb_kbd.c end it, and their closure is the K range (A3.1). The text above is not removed.
      > **[Amended by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.2; Amends row D4 U3) The worker's range also ends at a direct call to any function named usbh_ptr_ and defined in usb_ptr.c, as it ends at the usbh_kbd_ entry points of A3.1: the K range is the closure of SIXTEEN entry points (A3's eight and P5's eight). The text above is not removed.
      > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.3; Amends row D4 U3) In an image built with AMINDS_USB_PAD the worker's range also ends at a direct call to usbh_ptr_pad_walk (the ninth usbh_ptr_ entry point of usb_ptr.c, called at E15's completion): the K range is the closure of SEVENTEEN entry points (A3's eight, A4's eight and usbh_ptr_pad_walk). The text above is not removed.
  U4  NEUTRAL INCLUDES. The four units include only <stdint.h>, <stddef.h>, <stdbool.h>, <stdatomic.h>, usb_host.h,
      usb_host_hw.h and usb_cells.h; none of them names uart0_, am_fb_, am_audio_, am_storage_, am_sd_, mmu_, am_pmu_,
      am_machine, pcie_rpi4, usb0_, smp_rpi4, aminds/, mbox or g_mbox; and none defines a const-qualified object of static
      storage (no lookup table, no string literal), an automatic aggregate with a non-zero constant initialiser, or a
      zero-initialised automatic aggregate above 16 bytes (Gate 2 C-7, C2-3); and every section named .rodata* in the four
      objects has size 0 (objdump -h; revision 3, C2-3: nm sees symbols, not the anonymous .LC blobs).
      > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1) "Every section named .rodata* in the four objects has size 0" holds for the worker's range and for the K range's five objects but for THE EXCEPTION of A3.1: am_keymap_modifier's one 8-byte object. The text above is not removed.
  U5  SYSTEM REGISTERS. In the range: mrs of cntpct_el0 and cntfrq_el0 only, no msr. In smp_usb_worker.S: exactly one mrs
      cntkctl_el1 and exactly one msr
      cntkctl_el1, the value written being the value read with bits [7:2] replaced by
      EVNTI = 11, EVNTDIR = 0, EVNTEN = 1 and bit 17 (EVNTIS) cleared (D5.2), and no other mrs/msr. The check reads the
      DISASSEMBLY, where each bic of an immediate prints as an and of its complement (`and x0, x0, #0xffffffffffffff03`,
      `and x0, x0, #0xfffffffffffdffff`, the reviewer's assembly of the sequence, Gate 2 C2-4); the two masks and the value
      0xb4 come from usb_cells.h's shared constants (N2-4). U5 reads the WHOLE block from uw_go's b.ne to the uw_loop
      label as EXACTLY SEVEN instructions - mrs, and, and, mov, orr, msr, isb - nothing before the mrs, nothing after the
      isb (revision 4, Gate 2 C3-2: a deleted isb, an inserted bl or branch, or a wfe there then fails U5); it compares
      against FIXED LITERALS written in the check, not against the header (C3-3), tolerating objdump's trailing comment
      such as `// #180` (N3-6). (Under the fallback of D5.5: no mrs or msr at all in the assembly, and the block is
      EMPTY.)
  U6  NO TRAPS, NO SIGNALLING. No svc, hvc, smc, sev, sevl, wfi in the range or the assembly; no wfe in the range; wfe in the
      assembly only at uw_loop and uw_idle; no br and no blr in the range (the reachable set is closed).
  U7  CACHE MAINTENANCE. In the range: dc cvac and dc civac only, and only inside the two maintenance helpers
      (usbh_hw_clean, usbh_hw_civac); no ic, tlbi, at, no other dc; in the assembly none.
  U8  NO EXCLUSIVES, NO LSE. No exclusive-pair or LSE instruction in the range or the assembly; the cells use ldar/stlr and
      plain loads and stores only (seqlock increments by a plain load and a plain store, ADR-0084 D4.2). The whole-image
      censuses of the Denise and flip scans (rule 7, F7) are therefore unchanged.
  U9  NO PERIPHERAL ADDRESS. No literal and no adrp page in 0xFC00_0000-0xFFFF_FFFF in the range or the assembly (no UART,
      mailbox, GIC, no root-complex block 0xFD50_0000): the controller's address arrives in ctl only.
  U10 ADDRESSES FORMED. Every address the range forms with adrp (plus add, or as a load or store base) lies inside an
      allow-listed data symbol {usbh_dma, usbh_state} (one past the end allowed), addresses in U9's window excepted (U9
      owns them, so its mutant fails U9 alone; Gate 2 C-9); no adrp page lies in .rodata (none exists for these units,
      U4; no allow-list for it); usbh_dma is 64 KiB-aligned (nm); the shared block is reached only through the argument
      pointer (as the flip worker's, F10).
      > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1) "No adrp page lies in .rodata" holds for the worker's range and for the K range but for THE EXCEPTION of A3.1: am_keymap_modifier's one 8-byte object (the one .rodata adrp of the K range, K7). The text above is not removed.
  U11 NEVER PRINTS, NEVER CONFIGURES - A SUMMARY RULE (Gate 2 C-9). No uart0_ name; no write of DAIF; no .bss clear; no
      mmu_enable; nothing of the machine. Its ELF clause is carried by U3, U5 and U10, so the check states it as its own
      line, and its self-test mutant (a bl uart0_putc in the range) is expected to fail exactly {U3, U11} - the one
      mutant whose named set has two members.
  U12 THE STACK. The static chain from usbh_worker_step (the largest sub sp frames along the reachable call tree) at most
      4,096 bytes [CONV], against SMP_STACK_SIZE 16,384 (smp_layout.h:17); the painted high-water mark, printed as stk= in
      the status field (D14.3), at most 4,096 bytes at S2 (a reader row).
      > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1, K8) The static chain is measured over the union of the worker's range and the K range, at most 4,096 bytes. The text above is not removed.
  Runtime guard [CONV]: usbh_hw_clean, usbh_hw_civac and every MMIO accessor check their address against usbh_dma and the
  controller's window [xhci_cpu_base, +BAR size) and, outside, set DEAD ("guard") instead of touching it.
  > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1) After U12: the new rules K1-K9 and THE EXCEPTION (am_keymap_modifier and k_modifiers) for the K range are the section "AMENDMENT A3" at the end of this file.

  The frozen checks that see the worker are amended where they live (SPEC 10): check_cores_board_structure.sh S1's WFE_OK
  gains uw_loop and uw_idle (core 3's, entered only from smp_entry.S, never reachable from the stage); check_smp_release.sh
  R13 and R15 also read smp_usb_worker.S (as they read smp_den_worker.S); R4 and R14 are unchanged (their variants define
  AM_CORES alone, so the AM_CORES_USB branch is outside them; U1 holds it). check_den_worker.sh and check_flip_worker.sh
  pass UNCHANGED on the USB-host ELF.

D5 - The pace: WFE on core 3's own event stream (THE SESSION'S CHOICE (ii); PROPOSED); the counter-spin fallback

1. The posture: polling only, no interrupt. "Interrupts are optional. The xHC may be managed by polling Event Rings."
   (xHCI §4.2, p.69 note 7) [PRIMARY]. USBCMD.INTE = 0, IMAN.IE = 0; nothing unmasked on any core; G-GIC stays
   trigger-only; R-SMP-ASYNC does not fire (an event stream is not an interrupt: DAIF stays all 1, and ADR-0074 D8.3 lists
   "any generated-timer event stream" as a WFE wake source apart from the interrupts).
2. The event stream, core 3 only, USB-host images only. smp_usb_worker.S, after start = 1 and before the loop, reads
   CNTKCTL_EL1, sets EVNTI (bits [7:4]) = 11, EVNTDIR (bit [3]) = 0, EVNTEN (bit [2]) = 1, keeps every other bit as read, and
   writes it back, then isb (DDI 0487 D24.10; Context 6) [PRIMARY for the fields]. The stream is generated from CNTVCT_EL0
   "as seen from EL1"; CNTVOFF_EL2 is 0 on core 3 (step 9 writes it), so CNTVCT = CNTPCT [INF from the step]. A 0-to-1
   transition of counter bit 11 occurs once every 2^12 = 4,096 ticks, 75.85 us at 54 MHz [INF, arithmetic; Context 6's
   CNTFRQ]: "one poll per line period or slower" (the line is 64 us, Roadmap A1). EVNTIS (bit 17) IS CLEARED in the same
   write (THE SESSION'S CHOICE (xii), Gate 2 B-1 (a)): with FEAT_ECV implemented and EVNTIS = 1 the field would select
   from CNTVCT_EL0[23:8], and EVNTI 11 would mean bit 19, about 19 ms; its reset value is UNKNOWN; with EVNTIS = 0 the
   field "applies to CNTVCT_EL0[15:0]", and without FEAT_ECV the bit is RES0, for which writing 0 is the RES0 value
   [PRIMARY, Context 6]. So EVNTI 11 means bit 11 whatever FEAT_ECV is, and no claim about the A72's features is needed
   (the A72 TRM is not cited for it). CNTKCTL_EL1 is core 3's own register: cores 0-2 see no stream.
3. THIS REVERSES ADR-0074 D3 step 9's "no event streams" FOR CORE 3, IN USB-HOST IMAGES ONLY (Amends row 4). Step 9 itself
   is unchanged: every secondary still clears both enables at its EL2 entry, so core 3 runs without a stream until its
   worker starts, and in every image without AM_CORES_USB nothing changes (tests/check_smp_release.sh R12 reads
   smp_entry.S and stays as it is). Step 9's reason - "a generated-timer event would wake wfe" - is exactly the effect
   wanted, and only on core 3: core 3's idle wfe is replaced by the worker's loop.
4. The loop: "bl usbh_worker_step; wfe" (D4 U2). usbh_worker_step returns at once, doing nothing, if fewer than 64 us of
   counter have passed since its last executed poll [CONV: spurious wakeups are allowed, D1.7.1.2; the floor bounds the
   rate at one poll per line period whatever wakes the core]; otherwise it does one poll (D7.3) and the due timers, and
   returns 0, or 1 once the worker is DEAD (the assembly then goes to uw_idle). Latency: at most one period, 75.85 us,
   against 434 us per packet on today's UART [INF, arithmetic; Roadmap A1].
5. THE FALLBACK, the counter spin (ADR-0084 D1.3, the flip worker's pace), if he or Gate 2 refuses the msr: no event
   stream; U5's assembly clause becomes "no mrs or msr"; the loop becomes "bl usbh_worker_step; yield; b uw_loop" and
   uw_idle "yield; b uw_idle"; usbh_worker_step polls when 64 us have passed (the same floor), otherwise returns at once.
   The core then runs flat out between polls, as core 2 already does; ADR-0074 D3 step 9 is not amended; U6's wfe clause
   becomes "no wfe anywhere"; check_cores_board_structure's S1 is not amended. Nothing else of this ADR changes.
6. Why (2) over (5) [INF]: core 3 sleeps between polls instead of spinning, and every sitting reads throttled = 0 and
   temp_mC (ADR-0084 D3.6) while the shipped image already spins core 2 (a spinning A72 draws more than one in WFE: not
   measured on this board, recorded as such); the cost is one msr in one assembly file, under one option.

D6 - The memory core 3 owns: the DMA block under D1 a, the private state, the shared cells and the log ring (THE SESSION'S
     CHOICE (iii); PROPOSED)

1. The DMA block usbh_dma: one static array in usb_xhci.c's .bss, 64 KiB-aligned, of 4 KiB pages, ONE STRUCTURE PER PAGE,
   so none crosses PAGESIZE or 64 KB (xHCI Table 6-1, p.403-404) and no cache line holds anything else (ADR-0084 D2 F10's
   lesson). Pages (SPEC 4): 0 DCBAA (MaxSlotsEn + 1 entries); 1 Scratchpad Buffer Array; 2 ERST; 3 the command ring; 4 the
   event ring; then six pages per slot for MaxSlotsEn = 8 slots - the Output Device Context, the Input Context, the EP0
   ring, two interrupt-IN rings, one buffer page; then the scratchpad reserve of 128 pages (ADR-0089 D7.5's reserve,
   refused above it) [P2:H11]. 5 + 48 + 128 = 181 pages, 741,376 bytes, in the USB-host image's .bss only [INF,
   arithmetic]. Below 0xC000_0000 (ADR-0089 D4.4's check, kept) [P2:H13]. ONLY CORE 3 AND THE VL805 TOUCH IT.
   - MaxSlotsEn 8 [CONV]: the internal hub, three HID devices, one external hub and margin; it needs HCSPARAMS1.MaxSlots
     >= 8 [P2:H11]; a lower MaxSlots is a DEAD "slots" at start.
   - Two interrupt-IN rings per slot [CONV]: a keyboard with a second HID interface (media keys) is common; a third HID
     interface is logged and not armed.
   - Rings of 128 TRBs (2 KiB) with a Link TRB at index 127 (Toggle Cycle 1, Table 6-86 p.464), alone in a zeroed page
     whose upper half is never written (TRB_OVERFETCH, D7.6) [CONV].
   - The buffer page: [0, 2048) control data (descriptors; a configuration longer than 2,048 bytes is refused and logged
     [CONV: every HID and hub configuration of today is under 200 bytes, G0 E1.5]), [2048, 3072) interrupt ring A's report
     buffer, [3072, 4096) ring B's, each 1,024 bytes (the largest high-speed interrupt packet, USB 2.0 §5.7.3) [CONV].
     > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.3; its
     > table row D6.1) Eight pages per slot: the Output Device Context, the Input Context, the EP0 ring, FOUR interrupt-IN rings
     > (A, B, C, D; a hub uses A) and the buffer page, whose [2048, 4096) is four 512-byte report areas (ring k's at 2048 +
     > 512k); 5 + 64 + 128 = 197 pages, 806,912 bytes, in the USB-host image's .bss only. An interrupt-IN endpoint above 512
     > bytes is not armed (note mpsmax; A2.3). The text above is not removed.
2. THE HAND-OVER RULES, ADR-0089 D4.3 carried and extended to contexts and buffers (H26) [CONV, each a primary rule's
   application, DDI 0487 B2.11 as ADR-0089 Context 6 quotes it]:
   - CPU -> controller (Input Contexts, DCBAA entries, TRBs): the CPU writes, "dc cvac" over every 64-byte line written,
     "dsb sy", then the command or the doorbell that hands it over.
   - controller -> CPU (event TRBs, Output Device Contexts, IN buffers): "dc civac" over the line, "dsb sy", then the load,
     before every read of a line the controller may have written. An event is accepted only after two such reads in a row
     agree on all sixteen bytes (ADR-0089 D4.3's convention), EACH read preceded by its own dc civac and dsb sy of the
     line (Gate 2 C-5: two loads from one cached copy would always agree, so without the second civac the rule tests
     nothing).
   - An IN buffer is cleaned and invalidated (dc civac) before the doorbell that hands it over, and the CPU never writes
     it while the controller owns it, so no dirty line can later be written back over the controller's data [INF].
   - A slot's pages are zeroed by volatile stores and cleaned and invalidated (dc civac) at slot set-up and after Disable
     Slot; the Output Device Context is never written by the CPU after that.
   - No other line of usbh_dma is ever written by the CPU while the controller may read or write it.
   D1 a was tested by S1 for the command and event rings only (ADR-0089 H14); its extension to contexts and buffers is H26,
   read at S2. IF HE CHOOSES (b) here (a non-cacheable region): ADR-0089 D4.6 says what changes (the RAM map of every USB
   image, R-SMP-MAPCOUPLE's spin-line clause, a rule-L reading); this ADR's maintenance rules then fall away, and the spec
   is revised before Gate 2. Not recommended, for ADR-0089 D4.6's reasons.
3. usbh_state: core 3's private Normal memory in usb_worker.c's .bss (the device tree, every ring's producer and consumer
   state and cycle, the timers, the per-slot state machines). Only core 3 touches it. It is _Alignas(128) and padded to a
   multiple of 128 bytes (a _Static_assert; an nm row of T-ID2), so no 64-byte line or adjacent-line pair it occupies
   holds another core's data (Gate 2 C-6; ADR-0075 D5's reason).
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D1 item 1; Amends row D6.3) In an image built with AMINDS_USB_KBD usbh_state gains the glue's state (one am_hid_report_t, am_hid_mount_t, am_kbd_mcu_t, am_packetizer_t, a 128-byte stage, the LED fields and the pointers to the cells; about 340 bytes by D1 item 1, "about 300" in the Amends row); the "multiple of 128 bytes" rule holds. The text above is not removed.
   > **[Annotated by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4; SPEC MJ-4.8; Amends row D6.3) In an image built with AMINDS_USB_PTR usbh_state gains the pointing glue's state (one mouse converter, two mount trackers, the pad's map and last switch word, the tick's deadlines, the stored callback, the mouse's pending slot), about 210 bytes; the size stays a multiple of 128 bytes.
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (SPEC OP-6.5; Amends row D6.3) In an image built with AMINDS_USB_PAD usbh_state gains the source buffer and the projection buffer (1,024 bytes each), the pad pool (8 slots of 52 bytes, 416 bytes) and the glue's words (combined word, last sent, dirty flag, pad count), about 2.5 KB; the size stays a multiple of 128 bytes.
   > **[Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.3; SPEC TP-7.10; A7 Amends row "D6.3") Under AM_CORES_USB_PAD2 usbh_state.ptr gains, all in usbh_state and none static (K4): in each pad slot `dev` (the device's worker slot, one of the slot's two rsv bytes) and `ord` (the order of its mount); in the pool pd_ord, p2_on (0, 1 or UNKNOWN = 2), p2_sent (a six-bit word or 0xFF = unknown) and the last NOTE players tuple (pl_m, pl_on, pl_d0, pl_d1); all zeroed by usbh_ptr_init and by DEAD; the sizeof assertions and the % 128 rule re-pinned. The text above is not removed.
4. g_usb_cells: the shared block, Normal Write-Back Inner Shareable, coherent between the cores (ADR-0074 D4.3), no cache
   maintenance (cores, not DMA). ADR-0075 D5 says "a cell is two 64-byte lines, 128-byte aligned, and both lines belong
   to one (writer, reader) pair"; ADR-0084 row 3a amended it "for one cell", the flip worker's stat (ADR-0075:110). THIS
   ADR AMENDS IT AGAIN, FOR FOUR CELLS (THE SESSION'S CHOICE (xiv), Gate 2 B-1 (d); Amends row 11; a change to a
   ratified rule of his): ctl (128 bytes), stat (384 bytes), logw (8,320 bytes) and logr (128 bytes) are each one cell of
   one or several 64-byte lines, 128-byte aligned, a multiple of 128 bytes, ONE (writer, reader) pair, no other object on
   its lines, its size _Static_assert'ed:
     ctl   writer core 0 (before start, then never), reader core 3: start FIRST (offset 0, U2), then w50, evidence form,
           xhci_cpu_base, bar_size;
     stat  writer core 3, reader core 0: a seqlock (sequence word incremented by a plain load and a plain store, ADR-0084
           D4.2): state (START, RUN, DEAD), dead_why, polls, events, commands, transfers per slot (8 x u32), errors, lost
           log records, late events, the stack's high-water mark, devices and hubs in the tree;
     logw  writer core 3, reader core 0: the log ring of 256 fixed 32-byte records (8 KiB) and its head;
     logr  writer core 0, reader core 3: the ring's tail.
   The log ring is SPSC: core 3 writes a record, then stlr head; core 0 ldar head, reads, then stlr tail. When the ring is
   full core 3 drops the NEW record and counts it in stat.lost [CONV: the earliest records, the device tree, are the ones
   S2 needs].
   > **[Amended by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D3; Amends row D6.4) In an image built with AMINDS_USB_KBD g_usb_cells gains three cells after logr: kbw (at 8,960, 640 bytes, writer core 3, reader core 0), kbr (at 9,600, 128 bytes, writer core 0, reader core 3) and kbt (at 9,728, 640 bytes, the tables, writer core 0 before ctl.start, reader core 3); the block grows from 8,960 to 10,368 bytes under the macro, and stat gains kb[21]. ADR-0075 D5's rule is amended again, in the same way, for two more multi-line cells (kbw and kbt; Amends row 11's rule). The text above is not removed.
   > **[Amended by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.1 item 3; SPEC MJ-4.2, MJ-4.7; Amends row D6.4) In an image built with AMINDS_USB_PTR g_usb_cells gains ONE more multi-line cell after kbt: ptt (128 bytes at 10,368, writer core 0 before ctl.start, reader core 3: the pad table and the named identity), the block becoming 10,496 bytes, and stat gains pt[29] (116 of the 208 reserved bytes); ADR-0075 D5, as this section amends it, applies to ptt (Amends row 11's rule); the text above is not removed.
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.5; SPEC OP-11.2; Amends row D6.4) In an image built with AMINDS_USB_PAD stat gains px[16] after pt[29] (64 of the 92 bytes left of the 208 reserved, inside the 384 bytes); g_usb_cells gains no cell and the block's size is unchanged.

   > **[Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.5; SPEC TP-7.12; A7 Amends row "D6.4") Under AM_CORES_USB_PAD2 stat.px grows from 16 to 19 words (PX_P2ON, PX_P2OFF, PX_P2SW: the 0x0B, the 0x0A and the player-2 SW_STATE frames staged); px ends at byte 368, the stat cell stays 384 bytes. The text above is not removed.

D7 - The controller in steady state (PROPOSED)

1. The start, core 3, at its first poll after start = 1 [PRIMARY for each rule; P2 SPEC 6 S8-S11's order, carried]: USBSTS
   polled until CNR = 0, bounded 2,000 ms ("Software shall not write any Doorbell or Operational register of the xHC,
   other than the USBSTS register, until CNR = '0'", p.365); HCH = 1 required before HCRST (p.360; if HCH = 0, R/S = 0 and
   up to 100 ms for HCH = 1); HCRST, then HCRST = 0 and CNR = 0, bounded 1,000 ms each; the capability registers read
   (caplen's validity test first, ADR-0089 conventions: caplen >= 0x20, caplen % 4 == 0, hciver not 0x0000/0xFFFF);
   PAGESIZE bit 0 required [P2:H11]; MaxSlots >= 8 [P2:H11]; the scratchpad count <= 128 [P2:H11]; CSZ read and both
   context sizes handled [P2:H11]; the Supported Protocol capabilities walked (at most 32 entries) for the USB 2 ports'
   range and Protocol Slot Type [P2:H12]; CONFIG.MaxSlotsEn = 8; DCBAAP; CRCR (ring start | RCS 1); the primary
   interrupter's ERSTSZ = 1, ERDP, ERSTBA (P2 SPEC 6 S11's order); IMAN.IE = 0; USBCMD R/S = 1 with INTE = 0; HCH = 0 within
   100 ms. Any failure: DEAD with its why (D13.6). HCIVERSION other than 0x0100 is logged, not refused [P2:H10]; nothing of
   1.1 or 1.2 is used.
   > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.3)
   > And, with PSIC != 0, the USB 2 capability's PSI dwords read and logged (A1.3). The text above is not removed.
2. Commands: ONE AT A TIME [CONV], each with its own timeout (D13.5); the command doorbell is DB 0 target 0 (§4.6.1, p.92;
   Table 5-43, p.396); "The xHC shall generate a Command Completion Event for every command"; "Software shall be
   responsible for all command timeouts"; "Software shall not ring the doorbell of an endpoint that has a state modifying
   command pending" (p.91-93). The command ring wraps through its Link TRB, the producer cycle toggling; CRCR is written once,
   at start.
3. Events: one poll reads ONE 64-byte line at the dequeue pointer (D6.2's maintenance) and, if valid, consumes events in a
   batch of at most 32 [CONV]; an event is valid when its cycle bit equals the consumer cycle state (§4.9.4, p.162); ERDP
   is written once per non-empty batch, with EHB written 1 (p.394-395), and never twice with the same value (p.166); the
   consumer cycle toggles at the segment's end (one segment of 128 TRBs, D6.1). No MMIO read in an idle poll; USBSTS is
   read once a second (D13.6). Event types handled: Transfer (32), Command Completion (33), Port Status Change (34), Host
   Controller (37; Event Ring Full, D13.8) (Table 6-91, p.470-471); others counted and ignored.
4. Transfer rings: the producer writes TRBs with the ring's producer cycle, advances past the Link TRB toggling the cycle,
   and never lets the enqueue reach the dequeue (127 usable TRBs). Doorbell target = DCI (§4.5.1, p.84; p.396), rung only
   after the Configure Endpoint (or Address Device for EP0) that enables the endpoint has completed.
5. Control transfers, xHCI §4.3's recipe (p.73-74) and Table 4-7 (p.193) [PRIMARY]: a Setup Stage TRB (IDT = 1, TRT = 3 IN
   data or 0 no data, the eight request bytes inline); a Data Stage TRB (DIR = 1, the buffer page's control area, length =
   wLength) when wLength > 0; a Status Stage TRB with DIR = 0 after an IN data stage, DIR = 1 when there is none, IOC = 1.
   P3 sends no OUT data stage (every request it makes is IN or has no data) [CONV, checked by T-ENUM]. One control transfer
   per device at a time.
6. The VL805 quirks [HYP: rpi-6.12.y dcc3a57b, drivers/usb/host/xhci-pci.c:464-473 (blob 0757c969), xhci-ring.c (blob
   dee30221), read at the pin; ADR-0088 S2; never copied]:
   - TRB_OVERFETCH (the controller reads past a segment's end): every ring alone in its zeroed page, upper half never
     written (D6.1).
   - EP_CTX_BROKEN_DCS (the DCS the controller writes back in an endpoint context is wrong): the worker never takes a cycle
     state from an Output Endpoint Context; it keeps each ring's producer cycle and uses it in every Set TR Dequeue Pointer.
   - AVOID_DQ_ON_LINK (the controller misparses a Link TRB named as a dequeue pointer): no dequeue pointer is ever set to a
     Link TRB; the worker advances past it, toggling the cycle when the Link toggles.
   - VLI_HUB_TT_QUIRK, re-read at the pin at this Gate (xhci-ring.c:3696-3736, called at :3891-3892 for bulk and
     :4041-4042 for control; enabled at xhci-pci.c:471-472 when the firmware word is below 0x0138C0, :30): the lineage's
     comment says a TD added to an IDLE ring of a FULL-speed non-periodic endpoint behind the internal hub's TT risks a
     downstream babble if submitted late in microframe 7; its condition is a full-speed device whose route has no field
     above the lowest (directly on an internal-hub port) and a ring holding that one TD; it waits, in steps of 10 us, at
     most 20 steps, while MFINDEX's low three bits are 0 ("MFINDEX references the next SOF to be transmitted"). P3, in its
     own words and code: when ctl.w50 < 0x0138C0 [P2:H9a], before the doorbell of EVERY control TD to a full-speed device
     whose Route String is a single non-zero field (P3 sends one control TD at a time, so EP0's ring always holds that
     one), the worker reads MFINDEX (Runtime offset 0, §5.5.1, p.390) [PRIMARY for the register] and waits while its low
     three bits are 0, at most 200 us, counting each wait that reaches the bound (stat). Interrupt (periodic) endpoints
     are outside the lineage's condition and outside P3's. rpi-eeprom's notes name 138C0 "fix for handling of split
     transactions", the default from 2023-01-18 [VENDOR]. H27.
7. What the controller is never asked to do in P3: LPM (PORTPMSC untouched; no BOS request; sources_r0568.md §2.1), test
   modes (no SetFeature(TEST_MODE), no PORT_TEST, no Port Test Control write; §2.4), interrupts, MSI, a second interrupter,
   isochronous or bulk endpoints, streams, SuperSpeed (D12.6).

D8 - Enumeration (USB 2.0 ch. 9; xHCI §4.3) (PROPOSED)

1. ONE DEVICE AT THE DEFAULT ADDRESS AT A TIME: "Software shall not transition more than one Device Slot to the Default
   State at a time" (p.86) [PRIMARY]; tier by tier: "software shall fully initialize the hubs and TTs of each tier of the
   USB topology before proceeding to the next tier, starting at the Root Hub" (p.74) [PRIMARY]. The worker keeps one queue
   of ports awaiting enumeration (a root port or a hub port), served in order, the internal hub's port first and alone
   [CONV]. The "default-address" token is taken BEFORE the port's reset and released after Address Device's SET_ADDRESS
   recovery (E8): a device answers at address 0 from the end of its port reset, so no second port is reset while one
   device is at the default address (Gate 2 C-2; USB 2.0 §9.1.2, p.271-272). If the device is ABANDONED while it holds the
   token (a full slot table at E4, Address Device failing after its retry at E6, a bad Output Slot Context at E7) it is
   still at address 0 on an enabled port, so its PORT IS DISABLED FIRST, then the token released (THE SESSION'S CHOICE
   (xxiii), Gate 2 C2-5): a root port by PORTSC PED written 1 ("A port may be disabled by software writing a '1' to this
   flag", xHCI p.372) under D12.2's PRESERVE rule; a hub port by ClearPortFeature(PORT_ENABLE) ("Clearing the
   PORT_ENABLE feature causes the port to be placed in the Disabled state", USB 2.0 §11.24.2.2, p.451) [PRIMARY]. The
   port stays disabled until its next connection change. IF THE DISABLE ITSELF FAILS (revision 4, Gate 2 C3-5): for a
   hub port - ClearPortFeature(PORT_ENABLE) failing after its one retry, or a hub abandoned while a child of it holds the
   token - the hub and its whole subtree are abandoned and the HUB'S OWN UPSTREAM PORT is disabled by the same rule,
   recursively up the path, ending at most at a root port's PED write; only then is the token released. For a root port,
   PED is read back after the write: if it stays 1 the controller is DEAD (why "ped"), so the token is never released
   with a device left at address 0 on an enabled port, and the queue never deadlocks.
2. The sequence, each step bounded (D13.5) and its source in G0 1.1:
   port: (root) PP only if HCCPARAMS1.PPC = 1 and PP = 0, then 20 ms (p.371) [P2: S1's PORTSC after Run]; debounce at
   least 100 ms after the connection, restarted by a disconnect (TATTDB, USB 2.0 §7.1.7.3, p.178, X10); reset (root: PR =
   1 and the Port Status Change Event with PRC, p.72, "USB2 protocol ports never fail the bus reset sequence", p.300;
   hub: D9.4); then 10 ms reset recovery (TRSTRCY, §9.2.6.2, p.274; xHCI p.118: software times it); the speed (root:
   PORTSC bits 13:10 after PR falls; hub: D9.5); the token of D8.1 is held from before the reset;
   slot: Enable Slot (Slot Type = the USB 2 Supported Protocol's Protocol Slot Type [P2:H12]) and its completion before any
   other command to the slot (p.75); the slot's pages zeroed and cleaned; the Input Context with A0 = A1 = 1, the Slot
   Context of D10, EP0's context (Control, CErr 3, Max Packet Size 8 for LS and FS, 64 for HS, p.72, §6.2.3.1 p.417; TR
   Dequeue = the EP0 ring | DCS 1; Average TRB Length 8, p.417); DCBAA[slot] = the Output Device Context; Address Device
   with BSR = 0 [CONV: one command; BSR = 1 adds a state P3 does not need]; 2 ms SetAddress recovery (§9.2.6.3, p.274;
   xHCI p.102: software times it);
   descriptors: GET_DESCRIPTOR(device, 8) (§5.5.3 p.67: "The device always responds with at least these initial bytes in
   a single packet"); for an FS device whose bMaxPacketSize0 is not 8: Evaluate Context with A1 (p.74; only 8, 16, 32, 64
   valid, Table 9-8, else the device is abandoned); GET_DESCRIPTOR(device, 18); GET_DESCRIPTOR(configuration 0, 9), then
   wTotalLength (capped, D6.1); the walk (D8.3);
   configuration: a hub by D9.3; any other device: Configure Endpoint (D11) then SET_CONFIGURATION(the first
   configuration's bConfigurationValue) [CONV: every HID device of today has one configuration] ("If the Configure
   Endpoint Command is not successful, undefined behavior will result if software issues a SET_CONFIGURATION request",
   p.78, X7: so a failed Configure Endpoint is followed by no SET_CONFIGURATION, and the device is abandoned); the HID
   report descriptors (D11.4); the device enters the tree and its "dev" record is logged (D14.1).
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.1 rule 1;
   > its table row D8.2 / D8 E1) A connection change on a port that reads connected and NOT enabled, with a live child, is a
   > detach then an attach: the child's removal (reason detach), then E1's debounce; at the free of a slot WHOSE REMOVAL RULE 1
   > QUEUED, a port with connection 1, its debounce over, not queued and without a child gets its enumeration queued (an
   > abandon's, a parent's or a disconnect's removal queues nothing). The text above is not removed.
3. The descriptor walk (§9.5, p.288-289) [PRIMARY]: by bLength; a descriptor shorter than its defined length is invalid and
   the device is abandoned; a longer one is walked by "the length returned"; types 9, 10, 11 (OTG, debug, IAD: the IAD ECN,
   sources_r0568.md §2.3) and every unknown type are skipped; a bLength of 0 or a walk past wTotalLength ends the walk as
   invalid. A device whose bDeviceClass is neither 0 nor 9 is still bound per interface descriptor. bcdUSB 0201h/0210h is
   read as 0200h; no BOS descriptor is requested (§2.1).
4. Depth: at most five hubs in a path ("five non-root hubs maximum", USB 2.0 §4.1.1, p.44); a sixth is logged and not
   enumerated [CONV]. Ports above 15 on a hub: the device is logged and not enumerated [CONV, Gate 2 B-1 (c)], because
   the Route String's port field is 4 bits ("The Route String Port field width is fixed at 4 bits, limiting the maximum
   number of ports a hub may support to 15", USB3 §8.9.2) [PRIMARY by A1]. xHCI footnote 106 does not forbid such a
   port; it gives a routing rule for one: "If HS or FS hub in the path supports more than 14 ports the associated Route
   String Port field shall be set to 15" (p.408). The footnote reads two ways (Gate 2 N2-1): (i) every port of a hub with
   more than 14 ports gets field 15, or (ii) a port numbered 15 or above gets 15. P3's "the real port number" agrees with
   it only under (ii). So P3 does not enumerate anything behind a hub that reports more than 14 ports (THE SESSION'S
   CHOICE (xxv) [CONV]): such a hub is configured and logged (a port16 note), its ports are not powered, and P3 agrees
   with the footnote under either reading; no hub of today's set has more than 4 ports (the internal hub, H18).
5. Nothing is decoded: the device's identity (VID, PID, class triples, bMaxPacketSize0, the configuration's interfaces and
   endpoints) is logged; HID reports are counted (D11). No SET_PROTOCOL, SET_IDLE, SET_REPORT (P4, P5).

D9 - The hub driver (USB 2.0 ch. 11) (PROPOSED)

1. Identity: bDeviceClass 09h; bDeviceProtocol 0 FS hub, 1 HS single TT, 2 HS multiple TT (§11.23.1, p.435-443) [PRIMARY].
   The internal hub [P2:H15; H18]: on the first USB 2 root port, high speed.
   > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.7
   > I-4) High speed after P3's port reset (89A1.6). The text above is not removed.
2. The status change endpoint: the configuration's one interrupt-IN endpoint (p.445); its bInterval FFh for a high-speed
   hub is read as 0Ch, the 12/07/2000 erratum's value ("compliance testing will accept values in the range of 0CH to 10H
   ... or FFH for some time", errata p.15, X11; FFh is illegal at high speed by §9.6.6) [CONV from the erratum's own rule];
   H25.
3. THE ORDER, AND WHY (THE SESSION'S CHOICE (iv)). xHCI: the hub fields (Hub, Number of Ports = bNbrPorts, TTT, MTT) "shall
   be initialized by the xHC by the first Configure Endpoint Command to transition the Slot from the Addressed to the
   Configured state. To change the Output Slot Context hub related fields, a Slot must first be transitioned through the
   Enabled or Default state" (p.85, X3), and Evaluate Context cannot set them (§6.2.2.3, p.412); so the first Configure
   Endpoint must carry bNbrPorts and TTT, which are in the hub descriptor. USB 2.0: "If the hub is not configured, the
   hub's response to this request is undefined" (GetHubDescriptor, §11.24.2.5, p.452, X9). xHCI's one ordering sentence
   speaks only of a FAILED Configure Endpoint before SET_CONFIGURATION (p.78, X7). The one order that obeys all three
   [INF]: (1) SET_CONFIGURATION(1) to the hub, with the slot Addressed and EP0 alone; (2) GetHubDescriptor (now defined);
   (3) Configure Endpoint with A0 (Hub = 1, Number of Ports, TTT, MTT = 0) and the status change endpoint; (4) if (3)
   fails, NO REQUEST of any kind is sent to the hub: Disable Slot, and the hub is logged and abandoned (THE SESSION'S
   CHOICE (xv), Gate 2 C-3: revision 1 sent SET_CONFIGURATION(0), which is itself a SET_CONFIGURATION after a failed
   Configure Endpoint, the case X7 calls undefined). H21. Recorded,
   not followed (ADR-0088 S2's subjects exclude it): one implementation was seen in R0566's notes to set the hub fields by
   Evaluate Context; the primary text says otherwise.
4. Ports: SetPortFeature(PORT_POWER) to every port whatever the switching mode (§11.11, §11.13; G0 E2.5), then
   bPwrOn2PwrGood x 2 ms; the status change endpoint armed (one outstanding Normal TRB, D11.2); on its completion, the
   bitmap (bit 0 the hub, bit n port n) -> GetPortStatus(n) -> ClearPortFeature for every C_ bit set (C_PORT_CONNECTION
   16, C_PORT_ENABLE 17, C_PORT_SUSPEND 18, C_PORT_OVER_CURRENT 19, C_PORT_RESET 20) -> the port's state machine; a hub
   change (bit 0) -> GetHubStatus, its change bits cleared (C_HUB_LOCAL_POWER, C_HUB_OVER_CURRENT) and logged. Change bits
   "remain set until cleared ... While a change bit is set, the hub continues to report a status change when polled"
   (§11.12.1-11.12.4, p.364-367) [PRIMARY]. The codes are Tables 11-15/11-16/11-17 (p.448-450) as re-issued by the LPM
   errata (unchanged for these) [PRIMARY].
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.1 rule 1;
   > its table row D9.4) A C_PORT_CONNECTION read with PORT_CONNECTION 1 and PORT_ENABLE 0 on a port whose child is live is rule
   > 1 (spec H9r): the child removed, the attach debounced; with PORT_ENABLE 1 the change predates the port's last reset:
   > cleared, a note what=cconn, the child kept. Applied on the hub's change path and at E15's wait's port read. The text above
   > is not removed.
5. Reset and speed: SetPortFeature(PORT_RESET); C_PORT_RESET awaited through the status change endpoint, bounded 500 ms
   [CONV, above the hub's own "nominally 10 ms to 20 ms", §11.5.1.5 p.341]; ClearPortFeature(C_PORT_RESET); PORT_ENABLE
   must then read 1 (it "may be set only as a result of a SetPortFeature(PORT_RESET)", p.456); TRSTRCY 10 ms; the speed
   read after the reset (wPortStatus bit 9 LS; else bit 10 HS; else FS; §11.12.6 p.368, as the erratum words bit 10)
   [CONV: the two texts disagree on when bit 9 is meaningful, p.455 vs p.457; after reset both hold]. wPortStatus and
   wPortChange bit 5 (PORT_L1) are masked (LPM ECN, sources_r0568.md §2.1).
6. Single TT (THE SESSION'S CHOICE (v)): a multiple-TT hub (protocol 2) is left in alternate 0 (single TT, its default:
   USB 2.0 §11.23.1, p.435, the multiple-TT hub's interface 0 with alternate 0 the single-TT setting, as G0 E2.1 reads it),
   MTT = 0 in its slot and in every child, no SET_INTERFACE; the xHCI rule "Software shall issue a Set Interface request
   to select the Multi-TT interface of the hub prior to issuing any transactions" (p.85) applies only when MTT = 1 is
   chosen. Three low-bandwidth HID devices need no per-port TT [INF].
7. The TT's duties left to software (§11.14.1, p.370-372; xHCI p.66, X2: "Hub TT Split transactions are automatically
   managed by the xHC without software intervention"): the Slot Context fields (D10); ClearTTBuffer after a halted control
   pipe of a LS/FS device behind the TT ("as part of endpoint halt processing for full-/low-speed endpoints connected via
   a TT, the host software must use the Clear_TT_Buffer request to the TT", §11.17.5 p.400; "only defined for
   non-periodic endpoints"; wIndex 1 for a single TT; wValue per Table 11-18: endpoint number 3:0, device address 10:4,
   endpoint type 12:11, bits 14:13 zero, direction 15 "1 = IN, 0 = OUT"; §11.24.2.3 p.451-452) [PRIMARY]. For EP0 the
   fields are those "of the full-/low-speed endpoint (as specified in the corresponding split transaction)" (p.452):
   endpoint number 0, type 0 (control), and the direction of the stage whose transaction failed, as the Transfer Event's
   TRB names it - 0 for a Setup or OUT stage, 1 for an IN data stage or an IN status stage [INF from p.452] (Gate 2
   C-4). It is sent after EVERY control-pipe halt of a LS/FS device behind the TT, a STALL (code 6) included (THE
   SESSION'S CHOICE (xxiv), Gate 2 C2-7): §11.17.5 concerns a failed split, and a STALL completes its split [INF], but the
   hub treats a clear of an unbuffered transaction as "a functional no-operation" ("It is not an error for this request
   to try to clear a buffer for a transaction that is not buffered by the TT", p.452) [PRIMARY], so one rule for every
   halt is the simpler and costs nothing; no Soft
   Retry behind a TT (xHCI p.118). TT think time is applied by the xHC from TTT [INF from p.66 and p.410].
8. Over-current (§11.12.5, p.367-368): the hub powers the port off; P3 logs it and does not re-power [CONV: no admitted
   source gives a policy for a Pi socket].

D10 - The Slot Context fields (xHCI §6.2.2, p.408-413) (PROPOSED)

1. Layout [PRIMARY]: dword 0 Route String 19:0, Speed 23:20, MTT 25, Hub 26, Context Entries 31:27; dword 1 Max Exit
   Latency 15:0 (0), Root Hub Port Number 23:16, Number of Ports 31:24; dword 2 Parent Hub Slot ID 7:0, Parent Port Number
   15:8, TTT 17:16, Interrupter Target 31:22 (0); dword 3 USB Device Address 7:0 and Slot State 31:27 (the xHC's,
   read-only to software). 32 bytes, or 64 with CSZ = 1 (p.352).
2. The Route String [PRIMARY: USB3 §8.9 by ADR-0088 A1 for the format; xHCI p.408 for the field]: "a concatenation of the
   downstream port numbers (4 bits per hub) for each hub traversed to reach a device"; the field of the hub on the root
   port is the least significant (Figure 8-32's Tier1, "the downstream port number of the hub connected directly to one of
   the root ports"); 0 for a device on a root port (xHCI footnote 8); "the Route String does not include the Root Hub Port
   Number" (p.75). So a device on internal-hub port p has Route String p; one on port q of an external hub on internal-hub
   port p has (q << 4) | p. Required "for all USB devices, irrespective of their speed" (p.408) and "accurate for all
   devices, including USB 2 devices" (p.305, X4); never changed after the first Address Device (p.85 note). Whether the
   VL805 routes by it as specified is H20.
3. Root Hub Port Number (p.409): the root port the path starts at; every device behind the internal hub inherits it
   [P2:H12].
4. Speed: "Defined by downstream facing port attached to the device" (§4.5.2, p.84): the root port's PORTSC speed, or the
   hub port's LS/HS bits; the IDs 1 FS, 2 LS, 3 HS when the USB 2 protocol's PSIC = 0 (Table 7-13, p.485) [PRIMARY]
   [P2:H12: if S1 shows PSIC != 0 for the USB 2 protocol, Gate 3 maps the speeds from S1's PSI values before the S2 image is
   built, D15.4].
   > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.]
   > (A1.3.6) D10.4 is REPLACED by A1.3.6's text. The text above is not removed.
5. Parent Hub Slot ID and Parent Port Number (p.409-410, footnote 108): for a LS/FS device behind a HS hub, the slot of
   "the hub whose downstream facing port isolates the High-speed signaling environment from the Low-/Full-speed signaling
   environment" and that hub's port; 0 and 0 for a HS device and for a device on a root port. On this board every LS/FS
   device has the internal hub as its parent HS hub and its internal-hub port as Parent Port Number, also behind an
   external FS hub [P2:H15; H18].
6. Hub, Number of Ports, TTT, MTT: for a hub only, by its first Configure Endpoint (D9.3); TTT = wHubCharacteristics D6:D5
   for a HS hub, 0 otherwise (p.410); MTT 0 (D9.6).
7. Context Entries: 1 at Address Device; the largest DCI enabled at Configure Endpoint.

D11 - Interrupt endpoints, and the HID report descriptor for U7 (THE SESSION'S CHOICE (vi); PROPOSED)

1. The Endpoint Context (§6.2.3, p.413-420) [PRIMARY]: EP Type 7 Interrupt IN (Table 6-9, p.415); Max Packet Size =
   wMaxPacketSize 10:0; Max Burst 0 for every LS/FS endpoint (p.418) and the bits 12:11 for HS; Mult 0; CErr 3 (and "not
   ... '0'" for FS/LS, p.184); Max ESIT Payload = Max Packet Size x (Max Burst + 1) (p.236); Average TRB Length = Max
   Packet Size (> 0, p.416) [CONV]; TR Dequeue = ring | DCS 1; DCI = 2 x number + 1 (p.84). Interval: for FS/LS
   floor(log2(bInterval x 8)) clamped to 3..10 ("software shall round the computed value ... down to the nearest base 2
   multiple of bInterval * 8", footnote 113, p.420, X6); for HS bInterval - 1 (0..15). bInterval 1..255 accepted from any
   LS/FS device [CONV: the tolerant reading of the §5.7.4 / Table 9-13 inconsistency, G0 E4.1]. 1.1+ fields left 0.
2. What is scheduled: one outstanding Normal TRB (IOC, ISP, Length = Max Packet Size, the buffer page's ring area) on each
   hub's status change endpoint (the hot-plug path) and on the first interrupt-IN endpoint of each of the first two HID
   interfaces (class 3) of each device; re-armed on each completion. The worker counts completions per slot and keeps the
   last length and completion code; it decodes nothing. This puts the periodic split path through the internal hub's TT
   (U5) on the board at S2, two releases before the keyboard needs it, at one ring and 1 KiB of buffer per HID interface.
   H23. A SCOPE MOVE, DISCLOSED (THE SESSION'S CHOICE (xvii), Gate 2 C-14): Roadmap v2.3 §9B lists "interrupt IN" in
   P4's row, not P3's. P3 takes the transport half of it - arming, counting and re-arming the endpoints, no decode, no
   report reaching the guest - because S2 is the only board reading before P4, and without it the periodic TT path (U5)
   would first be read at P4's sitting with the keyboard already built on it. P4 keeps the decode, the boot protocol and
   the virtual wire. He ratifies the move with this ADR (his sheet, line 9); if he refuses it, D11.2-D11.3 drop the HID
   endpoints (the hubs' status endpoints stay: hot-plug needs them), read_s2.py's T3 and T5's report clauses become
   INFO, and H23 is NOT-REACHED at S2.
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.3; its table
   > row D11.2) "... of each of the first FOUR HID interfaces"; a fifth or later: not armed, one note what=ifmax; an endpoint
   > above 512 bytes: not armed, note what=mpsmax; every alternate-0 interface of a non-hub device that is not armed has an ifx
   > record (A2.4). The text above is not removed.
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D6, D7; Amends row D11.2) In an image built with AMINDS_USB_KBD a keyboard pipe's report is decoded by the glue, after the count and before the re-arm (D6 item 3), and the pipe is armed only when a worst-case report fits the wire (D7); the other pipes are unchanged: "it decodes nothing" is true of them, and H23's "P4 keeps the decode, the boot protocol and the virtual wire" is discharged there.
3. Before arming, Configure Endpoint (A0 = 1 with Context Entries, the endpoints' A bits; Drops before Adds; p.102-113,
   p.412).
4. U7 (the Competition Pro, which on the Pico "DROPS OFF THE BUS the moment the host asks for its HID report descriptor",
   src/hal/usbhid/am_pad_quirk.h:5-7 [REPO]): after SET_CONFIGURATION, for each armed HID interface, one GET_DESCRIPTOR
   (bmRequestType 81h, wValue 0x22 << 8, wIndex = the interface number, wLength = the HID descriptor's wDescriptorLength
   capped at 2,048) (HID 1.11 §7.1.1, p.59, X13) [PRIMARY]; its length and a 32-bit sum are logged ("hid ... rdlen= rdsum=")
   [CONV]. If the device disconnects within 1 s of the request, the worker records "rd=dropped" against its VID:PID and
   never asks that VID:PID again in that boot (it re-enumerates without the request on its next connect). H24. The
   recommended idle rates (keyboards 500 ms, mice and joysticks infinite, HID 1.11 §7.2.4 p.63, X12) mean that at S2 a
   keyboard may report while untouched, a mouse or joystick only when used [PRIMARY for the recommendation; the devices'
   behaviour HYP].
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.1 rule 2;
   > its table row D11.4; and the annotation of the idle rates) Behind a TT (the Slot Context's Parent Hub Slot ID != 0) a STALL
   > on the report-descriptor request takes the same wait of up to 1 s for the disconnect: "rd=dropped cc=6" if it comes,
   > "rd=stall cc=6" and the device kept if not; on a root-port device a STALL is "rd=stall cc=6" at once. A rule-1 detach of a
   > device whose enumeration ended rd=stall on some interface and whose pipes counted zero reports puts its VID:PID on the
   > dropped list (the late drop, A2-vii). The idle rates are read beside HID 1.11 Appendix F.3 (PDF p.84): the Boot Keyboard
   > "shall send data reports when the interrupt in pipe is polled, even when there are no new key events". No SET_IDLE and no
   > SET_PROTOCOL in P3 (A2.6; his "a: no, niente richiesta in P3 (Recommended)"). The text above is not removed.
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D8; Amends row D11.4) In an image built with AMINDS_USB_KBD SET_IDLE(0) and SET_PROTOCOL(boot) are sent in P4, before any pipe is armed (D8); A2's note "No SET_IDLE and no SET_PROTOCOL in P3" is true of P3 and of every image without the option; A2.6's register row (R-USB-HID-CLASSREQ) closes.
   > **[Annotated by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.1 item 1; Amends row D11.4 and U7) "the Competition Pro" of this item is realised by the NAMED DEVICE of A2.1 rule 2 as A4.1 amends it: for 0x0079:0x181C the request is never made (rd=named), so the device never reaches the 1 s wait; every other device does, as written. The text above is not removed.
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.4; Amends row D11 and A2.1 rule 2) Unchanged: the report descriptor is requested at E15 as written (rule 2, the learned list, the late drop and the 1 s wait unchanged); in an image built with AMINDS_USB_PAD it is now also walked on core 3 (usbh_ptr_pad_walk, once per interface) for every class 3/0/0 interface of a non-named device whose request completed. The text above is not removed.

D12 - Hot-plug and removal (THE SESSION'S CHOICE (vii); PROPOSED)

1. Root ports: a Port Status Change Event (type 34, Port ID dword 0 bits 31:24, p.443) on a 0 -> 1 of the ORed change bits;
   "Port Status Change Events for a port are blocked until all status change bits are cleared" and "System software shall
   acknowledge status change(s) by clearing the respective PORTSC status change bit(s)" (§4.19.2, p.292-294) [PRIMARY].
   After Run the worker reads every USB 2 root port's PORTSC once and treats CCS = 1 as a connection (the event may have
   preceded the ring) [CONV].
2. PORTSC writes [CONV, from p.370-380's field types]: every write is (read & PRESERVE) | intended, PRESERVE keeping PP and
   the RWS fields and dropping PED and every RW1C/RW1S bit; "when software writes this bit [PED] to a '1', it shall also
   write a '0' to the PR bit" (p.372); PORTSC is written only with HCH = 0 (p.371).
3. Hub ports: D9.4; a connection change starts the debounce of D8.2.
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.1 rule 1;
   > its table row D12.3) Except under rule 1: a change reading connected and not enabled on a port with a live child is a
   > detach then an attach; a root port likewise on a Port Status Change Event with CSC 1, CCS 1, PED 0 (xHCI Table 5-27, p.372,
   > p.376). No J_REMOVE is queued for a child whose removal is queued or running (idempotence). The text above is not removed.
4. Removal, on a disconnect (the port "is disabled", §9.1.2 p.272; "After the detection of a detach, system software shall
   disable the Device Slot ... by issuing a Disable Slot Command", xHCI §4.4, p.82): for a hub, every device below it
   first, deepest first; for each slot, Stop Endpoint on each running endpoint (a Context State Error answer accepted),
   then Disable Slot ("endpoints Stopped or idle", p.97), then DCBAA[slot] = 0 and the slot's pages zeroed and cleaned
   (p.98); its "gone" record logged. Transfer Events naming a gone slot "may arrive after the change" (p.293): each is
   counted (stat.late) and dropped. The xHCI text does not say whether Stop Endpoint must precede Disable Slot for a
   vanished device [silent]; the order is a convention.
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D11 items 1 and 4; Amends row D12.3, D12.4) In an image built with AMINDS_USB_KBD the removal path calls usbh_kbd_unmount for each keyboard pipe, after the slot's endpoints are stopped and before the slot is freed (children first, deepest first); rule 1's detach-then-attach (D12.3, A2.1) takes the same path: unmount, fresh enumeration, mount.
5. The internal hub's own disconnect (not expected [INF]): the whole tree is removed and root port 1 re-enumerated on its
   next connection.
6. USB 3 root ports [P2:H12: 2-5]: out of scope (Roadmap §9B); a change there is logged ("ss port"), its change bits
   cleared, nothing else.

D13 - Error recovery and DEAD (THE SESSION'S CHOICE (vii); PROPOSED)

1. "All Transfer Ring error conditions force the state of the associated endpoint to Halted" (§4.10.2, p.176); CErr counts
   transaction errors, reloaded on success; Stall, Babble and Data Buffer Error do not decrement it (§4.10.2.7, p.183-184).
   Completion codes (Table 6-90, p.466-469): 1 Success, 3 Babble, 4 USB Transaction, 5 TRB, 6 Stall, 13 Short Packet, 19
   Context State, 21 Event Ring Full, 23 Missed Service, 26 Stopped, 27 Stopped - Length Invalid, 36 Split Transaction.
   [PRIMARY] Short Packet on an IN transfer is a success with a residual.
2. Reset a pipe, xHCI p.116's sequence [PRIMARY]: "Reset Endpoint Command (TSP = '0'). If the device was behind a TT and
   it is a Control or Bulk endpoint: Issue a ClearFeature(CLEAR_TT_BUFFER) request to the hub. If not a Control endpoint:
   Issue a ClearFeature(ENDPOINT_HALT) request to device. Issue a Set TR Dequeue Pointer Command ... Ring Doorbell". So
   after EVERY TSP-0 Reset Endpoint of a non-control endpoint, whatever its completion code, ClearFeature(ENDPOINT_HALT)
   goes to the device, which resets the device's data toggle as TSP 0 resets the host's ("Undefined behavior may occur if
   this command is executed with TSP = '0' and the associated device endpoint is not successfully reset by system
   software", p.116; the toggle example, p.117) (Gate 2 C-1: revision 1 sent it after a STALL only); Set TR Dequeue
   Pointer to the next TD (past a Link TRB, the cycle from the worker's own state, D7.6); doorbell. No Soft Retry behind
   a TT (p.118). ClearTTBuffer only for control (and bulk, which P3 has none of) behind a TT, after every control-pipe
   halt, a STALL included (D9.7, Gate 2 C2-7). A control STALL is a Request Error, not a
   halt of the device's EP0 ("does NOT cause the optional Halt feature on the control pipe to be set", USB 2.0 p.280): no
   ClearFeature there [PRIMARY].
3. Enumeration steps: one retry of the step, then the device is abandoned and logged ("err ... step= cc="), its port
   disabled first if it still holds the default-address token (D8.1, Gate 2 C2-5); it re-enumerates
   only on a new connection. An Address Device failure: Disable Slot, Enable Slot, one retry (xHCI p.102: "Software should
   issue a Disable Slot Command ... then an Enable Slot Command"; ClearTTBuffer to the TT for a device behind one, p.102).
4. Interrupt endpoints: on a transaction, split, babble or stall error, the pipe is reset by (2), ClearFeature
   (ENDPOINT_HALT) included, and re-armed; at most 3 resets of one endpoint in 10 s [CONV], after which the interface is
   disarmed and logged.
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D10, D11 item 3; Amends row D13) In an image built with AMINDS_USB_KBD a keyboard pipe disarmed by this limit is unmounted (usbh_kbd_unmount); a J_KBDLED error is logged and not retried.
5. Timeouts [CONV, inside USB 2.0 §9.2.6.4 (p.274) and §11.24.1 (p.447), and xHCI p.91, p.93-94]: each command 1 s
   [CONV, Gate 2 N-6: above Address Device's own wait for the device's SET_ADDRESS, the one command xHCI names as able to
   hang, p.94; Gate 3 may lower it to ten times the largest command latency S1 prints], after which the command is
   aborted (CRCR.CA); the aborted command's state machine takes it as failed (its step's retry, D13.3); the "Command Ring
   Stopped" completion (p.93) is awaited and the ring restarted by ringing DB 0, the xHC resuming "at the current Dequeue
   Pointer value, i.e. the TRB following the last command executed (or aborted)" (p.93); the controller is DEAD ("cmd")
   if CRR does not fall within 5 s (p.94: "longer than 5 seconds ... assert HCRST", which P3 does not do,
   R-USB-REINIT). CONTROL TRANSFERS ARE BOUNDED PER DATA PACKET, as the sources count (THE SESSION'S CHOICES (xiii) and
   (xix), Gate 2 B-1 (b) and B2-2; revision 2 bounded a whole Data TRB at one stage's figure, which a Data TRB of n packets
   exceeds, and gave standard requests a 5 s overall limit that §9.2.6.4 states only for data sent TO the device, which P3
   never sends). With MPS = EP0's Max Packet Size and n = ceil(wLength / MPS) [INF: the number of data packets of a full
   IN data stage]:
   - to a hub (standard or class): no data stage, 50 ms ("Completion time for requests with no data stage: 50 ms"); with
     one, the Data TRB 50 ms x n ("Time from setup packet to first data stage: 50 ms", "Time between each subsequent data
     stage: 50 ms"), then the Status TRB 50 ms ("Time between last data stage and status stage: 50 ms") (§11.24.1, p.447)
     [PRIMARY] - "data stage" there read as one data packet, as §9.2.6.4 uses "data packet" in the same structure [INF];
   - to any other device: no data stage, 50 ms ("within 50 ms of receipt of the request"); with one, the Data TRB 500 ms x
     n ("the first data packet to the host within 500 ms of receipt of the request. For subsequent data packets ... within
     500 ms of successful completion of the transmission of the previous packet"), then the Status TRB 50 ms ("within 50
     ms after returning the last data packet") (§9.2.6.4, p.274) [PRIMARY].
   Each bound is the source's own figure, not shorter; a short packet ends the data stage early and the clock moves to
   the Status bound. E.g. a 9-byte configuration header from an FS hub with an 8-byte EP0: n = 2, 100 ms, then 50 ms.
   THE 5 s LIMIT, READ (revision 4, Gate 2 C3-1): §9.2.6.1 (p.274) says "USB sets an upper limit of 5 seconds as the
   upper limit for any command to be processed. This limit is not applicable in all instances. The limitations are
   described in the following sections." [PRIMARY]; P3 reads §9.2.6.4's per-packet figures for IN data as among those
   "following sections" that replace it, and its "the 5-second limit applies" for data to the device as the case where
   it is kept [INF: a reading, not a statement of the text]. THE WORST CASE, disclosed: a 2,048-byte configuration at an
   8-byte EP0 is n = 256, so 128 s by the per-packet figure, doubled by D13.3's one retry, while D8.1's queue is served in
   order. THEREFORE A CAP [CONV] (revision 4, C3-1): each control transfer's bound is the LOWER of the per-packet figure
   above (50 ms x n to a hub, 500 ms x n to any other device, each then + 50 ms for the Status TRB) and 10 s. The cap's
   reason: 10 s is twice §9.2.6.1's 5 s, so a device meeting the 5 s general limit is never cut by it, while a stuck
   device holds the queue at most 10 s a try, 20 s with the retry. The clock of every bound starts at the transfer's
   doorbell, and the host's own scheduling (the xHC's service of the ring, the TT's splits, any Interval) falls inside
   the bound. A timed-out transfer: Stop Endpoint, Set TR Dequeue Pointer, the
   step's retry of (3).
6. DEAD: any 0xFFFFFFFF from an MMIO read; USBSTS read once a second with HSE (bit 2) or HCE (bit 12) set, or HCH (bit 0)
   set while running (p.363-365) [PRIMARY for the bits]; a command abort that does not complete; the runtime guard of D4;
   a start check of D7.1. The worker then sets R/S = 0 only under ADR-0089 D8.4's guard (the link cannot be read by core 3,
   so: caplen valid, USBSTS read now not all-ones and CNR = 0, USBCMD read now not all-ones and HCRST = 0, in this order),
   publishes stat.state = DEAD with its why, and returns 1 for ever (uw_idle). No re-initialisation (R-USB-REINIT).
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D11 item 5; Amends row D13) In an image built with AMINDS_USB_KBD DEAD calls usbh_kbd_dead, before usbh_dead's own publish, which unmounts every mounted keyboard pipe, best effort; DEAD gains the why "kbd" (ADR-0093 D6 item 4, D15 item 1).
7. Core 0 takes the VL805 off the bus - the configuration half of ADR-0089 D8.4, the VL805's Command register written 0
   through configuration space (memory space and bus master off), the link checked first - which ADR-0089 D8.4 requires
   "ALWAYS once S8 has written it". Core 0 does it, once, in each of these cases (Gate 2 C-10: a fault halts core 3
   before it can publish DEAD, so DEAD alone does not cover it):
   (a) at its next status line after it reads stat.state = DEAD;
   (b) on start = 2 after B7's Command write: at once in usb_boot_run if the link is up, else pending as below (C2-1);
       > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.]
       > (A1.1) The lead's "ALWAYS once S8 has written it" reads as amended by 89A1.11 (a.1): on every FAIL after the
       > first notify was sent; (b) reads "on start = 2 after the notify was sent (A1.1)". The text above is not
       > removed.
   (c) at its next status line after core 3's fault is latched in the smp status (ADR-0074 D6: a fault halts core 3 only
       and records it in core 3's late area, which core 0 already reads for the " smp=" field, ADR-0074 D10);
   (d) ONLY WHEN ctl.start == 1 (Gate 2 C2-1: with start = 2 core 3 never polls, and (b) already covers it): at the
       status line where stat.polls has not changed over two consecutive status windows while stat.state is not DEAD
       (core 3 stopped polling: a hang, or a fault the late area did not record) [CONV]. Core 3 publishes stat.polls
       once a second in RUN (with each second's USBSTS read, D13.6) and at each state change; during START it publishes
       at START's entry and at its end only, START being one step of up to about 4.2 s (W0-W14) (revision 4, Gate 2 N3-2:
       revision 3 said "at least once a second", which START is not). A torn stat read (" usb: torn")
       counts as neither equal nor different: the comparison skips that status line. Why two windows is safe: core 3's
       longest legitimate step is START, about 4.2 s at its bounds (W2's 2,000 ms + W3's 2,100 ms + W11's 100 ms), and every
       later wait (the 5 s CRR wait included) is timer-driven inside polls, which keep counting; two windows are 10 s of
       Amiga time, more in wall time under load, so a slow but live core 3 does not trip it.
   In (c) and (d) core 3 may still be running or hung inside the outbound window; core 0 does not touch the xHCI's
   registers in any case (only configuration space), and records "[USBH] boot disable cmd=... why=<dead|start2|fault|
   stalled>". LINK LOSS, disclosed: core 3 cannot read the link; a lost link shows to core 3 as all-ones reads (DEAD
   "unreadable", then (a)); core 0's configuration write is made only with the link up (ADR-0089 D8.4), so while the link
   is down the disable stays pending and core 0 re-checks the link at each status line, writing Command = 0 at the first
   status line that finds it up [CONV], printing the pending line only when the pending state changes (entered, or the
   link's reading changes), not at every status line (C2-1). Once written, never again. EXPOSURE, disclosed (Gate 2
   N2-7): if the link comes back up, the device can master the bus from that moment until core 0's next status line
   writes Command = 0, up to one status window (5 s of Amiga time). The marker "[USBH] > D disable" and uart0_tx_flush
   (ADR-0089 D8.1's form, N2-8) are placed AFTER the link reads up and IMMEDIATELY BEFORE the Command write (revision 4,
   Gate 2 C3-6: not at every pending status line, so no per-line print and no flush every 5 s while the link is down),
   so a hang at the write is named by the log's last line; that flush is synchronous, and happens once, on this rare
   path. The DEAD handover itself is already ordered
   (the review's own reading): core 3 writes R/S = 0 and polls HCH before its stat stores; core 0 acts after the
   seqlock's acquire.
8. Event Ring Full (code 21 in a Host Controller Event, p.167-169): counted and logged; the next ERDP write empties it.

D14 - Reporting: the log, the status field, the bounded drain (THE SESSION'S CHOICE (viii); PROPOSED)

1. Core 3 never prints (U11). It writes 32-byte records into logw (D6.4): {seq, t_ms (counter, ms since start), type,
   slot, and a type-specific payload}; types: up (the controller's parameters), port (a root-port or hub-port change),
   dev (a device in the tree), hub (a hub's descriptor and its configuration result), if (an interface and its armed
   endpoint), hid (a report descriptor's length and sum, or dropped), gone, err, dead, ss (a USB 3 port change), note
   (bounded waits that reached their bound: the TT quirk, the debounce restarts). The grammar is fixed in SPEC 7 before the
   sitting.
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.4, A2.1,
   > A2.3, A2.7 H32; its table row D14.1) New records "ifx" (an alternate-0 interface not armed) and "epst" (an armed interrupt
   > pipe's Output Endpoint Context, at core 3's 60 s, 120 s, ... 600 s); notes ifmax, mpsmax, cconn (if3 kept in the grammar
   > for revision-5 captures, never written); the hid record's rd=dropped and rd=stall carry cc=<the request's completion code>.
   > The text above is not removed.
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D15 item 1; Amends row D14.1) In an image built with AMINDS_USB_KBD four NOTE types (KBT, KBDPROTO, LED, KBSTAGE) and one DEAD why (KBD) are appended, existing values unchanged, and the err records gain steps 17-19; every existing line is byte for byte as today.
   > **[Annotated by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.3; SPEC MJ-12.1; Amends row D14.1) In an image built with AMINDS_USB_PTR the record type RDESC (the descriptor dump of every other class 3/0/0 interface), the HID kind NAMED, the notes PTT, PTRPROTO, PTSTAGE and the DEAD why PTR are APPENDED to their enums, existing values unchanged; the err records gain no new step grammar (step 18 for a mouse).
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.5; SPEC OP-11.1; Amends row D14.1) In an image built with AMINDS_USB_PAD the record type PADCLS (after RDESC: one record per walked class 3/0/0 interface, written by usb_enum.c, with the verdict, the selected collection, the Report ID, the lengths and dt) is APPENDED to its enum, existing values unchanged.
   > **[Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.5; SPEC TP-7.12; A7 Amends row "D14.1") Under AM_CORES_USB_PAD2 one NOTE subject is APPENDED after USBH_NOTE_PTSTAGE (existing values unchanged): PLAYERS, written at every change of the tuple (M, p2_on, D0's device, D1's device) and printed "[USBH] note t= what=players n=<devices> m=<M> d0=<ws+1> d1=<ws+1> p2=<p2_on>". The text above is not removed.
2. Core 0 prints, at initialisation, its own "[USBH] boot ..." lines (the PCIe path, the identity, the notify, BAR0, the
   start word) through uart0 as R0567's probe does (core 0 at initialisation may print; markers flushed before each risky
   access, ADR-0089 D8.1's form).
3. At each status line (every 5 s of Amiga time, guest.c:758), core 0: reads stat under its seqlock (bounded retries,
   "usb: torn" on exhaustion, ADR-0084 D7.2's form) and prints " usb: st=<start|run|dead|none> dev=<n> hub=<n> ev=<n>
   cmd=<n> err=<n> lost=<n> late=<n> polls=<n> stk=<n> x=<slot>:<n>,..." after the flip block (fc_status), so every
   reader that stops before it is untouched; then drains logw into the UART as "[USBH] <type> ..." lines, ONLY while
   uart0_tx_room() leaves a reserve of 1,024 bytes, at most 512 bytes a status line [CONV]: the UART's 4,096-byte ring
   drains synchronously when full (uart0.c:112-117, :189-200, g_uart0_tx_stalls), which would stall core 0, so the drain
   never fills it. A tree of ten records drains in about three status lines. Core 0's cost is bounded per status line
   (Gate 2 N-5): at most 16 records formatted, at most 512 bytes queued into the UART's ring (never a synchronous drain,
   because of the room check), and one seqlock read of at most 8 tries; no loop of core 0's waits on core 3.
   > [Dated correction (R0568 Gate 3), 2026-11-24, by Francesco's answer as received to Gate 3 finding G3-F1: "a: subito dopo la
   > riga di stato (Recommended)" - "Un nuovo punto di chiamata appena dopo l'a capo della riga di stato (in guest.c). Lì si fanno
   > sia la scrittura nel log delle righe USB sia lo spegnimento del controller, con il segnale "> D disable" stampato prima della
   > scrittura, come richiede C3-6. Stessa cadenza, nessuna riga spezzata." (releases/R0568_USB_Enumeration/docs/gate3/
   > risposte_a1_impact.md).] At the status line core 0 prints only the " usb:" field and latches D13.7's triggers; the log drain
   > ("then drains logw ...", above), the lost line and D13.7's disable (its "> D disable" marker flushed before the Command write,
   > its lines) run in a second call, usb0_after_status, in guest.c just after the status line's newline - inside the line they
   > would split it (ADR-0059 D3). The bounds above are unchanged. Spec revision 5, 3.3 (d), (e). The text above is not removed.
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D15 items 3 and 4; Amends row D14.3) In an image built with AMINDS_USB_KBD the status line gains the tokens " kb:" and " wire_rd=" (core 0, from the stat seqlock and two live words, all captured once before the line's first uart0_puts); the identities I1-I6 are read on every status line.
   > **[Annotated by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.3; SPEC MJ-12.3; Amends row D14.3) In an image built with AMINDS_USB_PTR the status line gains the tokens " pt:" and " pd:" after " kb:", from the same stat snapshot, with no new live word.
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.5; SPEC OP-11.3; Amends row D14.3) In an image built with AMINDS_USB_PAD the status line gains the token " px:" after " pd:", from the same stat snapshot, with no new live word.
   > **[Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.5; SPEC TP-7.12; A7 Amends row "D14.3") Under AM_CORES_USB_PAD2 the status line's " px:" token grows by three words, " p2on= p2off= p2sw=", after mfull=. The text above is not removed.
4. Core 0 reads nothing of USB per line (D16.3).
   > **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D12, D14 item 3; A3.2 (5); Amends row D14.4) In an image built with AMINDS_USB_KBD core 0 reads g_usb_cells (kbw and kbr) in kbd_input_poll's inline drain; it reads no host-stack register and calls no host-stack function, which is what "reads nothing of USB" now means per line.

D15 - The sitting S2 (PROPOSED; docs/gate1/sitting_plan.md)

1. ONE boot of the USB-host image (the F recipe plus -DAMINDS_USB_HOST=ON): Spooky Town in DF0 (a copy of the ADF); the
   keyboard in the upper black socket, the mouse in the upper blue socket, the joystick in the lower black socket at power
   on; the lower blue socket free; nothing on the Pico. During the demo he moves the mouse, presses keys, moves and fires
   the joystick; then unplugs the joystick, counts to ten, plugs it into the lower blue socket, moves and fires it again;
   he lets Spooky Town run as in its earlier sittings, and reports "demo come sempre si/no".
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.5; its table
   > row D15) S2 read 2026-11-25, FAIL (T3, T5) (releases/R0568_USB_Enumeration/docs/gate4/s2_record.md). S2b: one boot with the
   > same three devices, the wireless keyboard switched on and paired before power-on (docs/gate4/sitting_plan_s2b.txt);
   > read_s2.py requires --kbd si|no beside --demo; T3 stays on the three devices whatever his keyboard statement (his "c: T3
   > sempre sui tre (Recommended)"). The text above is not removed.
2. The reader (SPEC 8, read_s2.py) prints the device tree and the verdict from rules fixed before the sitting. Rule L on
   Spooky Town with core 3 live is read as INFORMATION (R-USB-RULEL-S2; R-DM-PROBE-L's spirit), unless D16.3's structure
   check reads DIFFERS, in which case it is a criterion (lead_min_us >= -5,000 us in every window), the form of his
   D-A3.8 answer "b: avviso + riga Spooky (Recommended)"; no boot is added either way.
3. Batching (his rule, and his R0568 D2 (a)): if S1 PASSES, S2 is one visit of its own, or joins a visit already planned.
   IF S1 FAILS and a corrective P2 release follows, P3 is built STACKED on that corrective release and its sitting carries
   two boots in one visit: (1) the corrected probe, (2) the S2 image, the second ONLY if the first capture ends with
   "[USBP] RESULT PASS" (he sees it in the capture, without waiting for the session) - his "a: sì, una visita sola
   (Recommended)". If the correction changes a fact P3 rests on ([P2:Hn] here), the second boot is not made and P3 is
   rebuilt first.
4. Before the S2 image is built, Gate 3 re-reads every [P2:Hn] of this ADR against S1's reading (read_s1.py's rows) and
   records each: CONFIRMED (the choice stands), REFUTED (the choice is revised: a text change goes back to him with the
   reason; a value change inside a declared convention is Gate 3's, recorded), or NOT-REACHED (S1 did not get there: the
   image is not built on it). How R0567's reader's OTHER outcomes count (revision 3, Gate 2 C2-2):
   - P3's B steps (D3.1: core 0's path, R0567's code called unchanged) rest on ONE fact, "S1 printed RESULT PASS and
     P2's code is unchanged" - not on the per-row readings of H1-H9b, H13: RESULT PASS is that path working on this
     board. So for the B steps, H9a INFO, "H8/H9b NOT SEPARABLE" and H9b NOT-REACHED with pre = 1 do not block: P3 runs the
     same evidence rule and inherits the same accepted costs (R-USBP-FWEVID; pre = 1's read without a proven load);
   - H17 (link speed and width, Link Status at the root complex's capability 0xAC + 0x12) is NOT a P3 dependency: P3 only
     prints it (revision 2 mislabelled it "the inbound reach"; Gate 2 C2-2);
   - for the W-step hypotheses the dependency is by PART (the table after the register), and an INFO row counts as the
     value it prints: the part stands if that value meets P3's condition, and is REFUTED for P3 if it does not;
   - NOT-REACHED: the part is not built on (item 4's rule), except in the stacked case (item 5). This rule is for the case where S1 has been read (S1 PASSED, or FAILED and a corrective
   release sat before P3 is built); the stacked case of his D2 (a) is item 5.
5. THE STACKED CASE, ITS OWN RULE (THE SESSION'S CHOICE (xviii), Gate 2 C-11). If S1 FAILS, the [P2:Hn] past its failure
   point are NOT-REACHED, and item 4 would forbid the build his D2 (a) asks for. So, in that case only:
   (a) the build-time tolerance rule: P3 is rebuilt on the corrective release C (P2's successor) and its S2 image may be
       built when every [P2:Hn] part is either CONFIRMED by S1 (counted by item 4's rules), or CHANGED by C's ratified
       text (P3's dependent choice then re-cut on C at Gate 3 and re-proved on the host, T-ENUM and T-BOOT on C's base -
       with item 4's split: a change of P3's text goes back to him, a value change inside a declared convention is Gate
       3's, recorded), or NOT-REACHED by S1 and expected to be read by C's boot 1. No part may be REFUTED by S1 and left
       unchanged by C. The hypotheses DO NOT GATE "[USBP] RESULT PASS": R0567's RESULT rests on its own steps only and
       its reader states that the hypotheses do not enter the verdict (ADR-0089 D8.6) (revision 3, Gate 2 B2-1: revision
       2 said a refutation at boot 1 stops boot 2 by the RESULT gate, which is false). A part refuted or not reached at
       boot 1 is therefore caught by (c)'s VOID, not by the RESULT gate - which (c)'s closure rule makes true also when
       the refuted part makes the controller DEAD (revision 4, Gate 2 B3-1);
   (b) boot 2 runs only after boot 1's "[USBP] RESULT PASS" (his D2 (a));
   (c) read_s2.py --s1 <boot 1's capture> runs C's read_s1.py on boot 1 and maps every S2 row to the [P2:Hn] it rests on
       (SPEC 8's table, BY PART); an S2 row that FAILS is VOID only if a part it USES is REFUTED or NOT-REACHED at boot 1
       (e.g. C1 uses H11's MaxSlots >= 8, spb <= 128 and PAGESIZE 4 KiB, not MaxPorts, so a MaxPorts of 4 VOIDs nothing:
       Gate 2 C2-2); every failing row VOID makes the verdict VOID - not a reading of P3, neither PASS nor FAIL - and P3 is
       rebuilt on that reading before another visit; a failing row that uses only standing parts stays a FAIL of P3. The
       VOID line also prints P3's failure detail (the row's own FAIL text), so a P3 fault under a VOID is not hidden;
       Gate 3 records, per row, the parts it uses. THE TABLE IS CLOSED OVER CONSEQUENCES (revision 4, Gate 2 B3-1: with
       MaxSlots = 4 the controller goes DEAD, polls stop and nothing is enumerated, so rows resting on "none" or on
       standing parts would fail and turn a P2 fact into a P3 FAIL): A ROW THAT NEEDS THE CONTROLLER RUNNING USES C1's
       PARTS, AND A ROW THAT NEEDS THE HUB USES T1's. So C2 counts only while st=run and uses C1's parts; T1 uses C1's
       parts plus its own; T2-T6 use T1's parts plus their own (SPEC 8 V);
   (d) a VOID boot is not repeated in that visit (the image is wrong for the board, not the capture).
   > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.7
   > I-6) D15.3's stacked case and D15.5 did not arise at R0568: S1 FAILED, the corrective was R0567 itself returned
   > to Gate 1, S1b sat and PASSED before P3 is built; S2 is one boot of its own. The text above is not removed.

D16 - What does not change; rule L on core 0 (PROPOSED)

1. src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference; the guest's input (UART0 from the RP2040);
   the virtual wire (P4); the RP2040 and its firmware; src/hal/usbhid/ (no Pi image links a unit before P4, ADR-0034
   A2.3); cores 1 and 2's code; core 0's code outside D3.1, D3.2's descriptor fill, the status-field call and the log
   drain; every default image (D2.3); the shipped image (kernel8-r0565-shipped.img); G-GIC; the Manifest and the Roadmap.
   > [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.7
   > I-8) The shipped image is kernel8-r0569-shipped.img since R0569's freeze. The text above is not removed.
    > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.2 (4)) "The guest's input (UART0 from the RP2040); the virtual wire (P4); ... no Pi image links a unit before P4" is true of every image built without AMINDS_USB_KBD; with it the guest's input is the wire (one source per image) and exactly the units and files of the specification's 3.10 are linked. The text above is not removed.
   > **[Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A6.4; SPEC 18 row 4) "Every default image (D2.3); the shipped image (kernel8-r0565-shipped.img)" is a statement of R0568's time: from P6 the shipped image is the pair (kernel8-r0577-shipped) and the RP2040 image the rollback, the existing file kernel8-r0575-shipped.img, delivered unchanged in its own folder; D16.2 and D16.3's reasoning stand. The text above is not removed.
2. Shared state: core 3 reads no machine state and publishes nothing at the barrier (Roadmap A7); it touches no cell of
   Denise's or the flip's.
3. RULE L ON CORE 0 MUST NOT MOVE, and how it is shown [CONV for the method; the check is ADR-0023 A3's D-A3.8]: core 0's
   per-line work is unchanged by construction (no USB name is reachable from the field loop's per-line functions; SPEC
   10.8 (c)'s ELF row); (a) the shipped F image, built with the option OFF, is cmp-identical to the base's (D2.3), so
   check_cck_structure.sh --verify reads "check_cck_structure: PASS" (SAME STRUCTURE) against the base the script pins AT
   GATE 3's BASE COMMIT (today R0565's sat c3 F Spooky image 8d83b210, BASE_COMMIT 836a7801, the script's :88-90; a later
   freeze may have moved it by D-A3.8 item 4 (g), and the pin read then is the one used) (Gate 2 C-13), Gate 3 reading
   the line itself (--verify is report-only); (b) the USB-host image's ELF, compared in the script's strict mode against
   B's OWN F ELF (built by T-ID2 at B, the F image the shipped image is at Gate 3) rather than a pinned hash that may be
   stale (Gate 2 C-13), must read SAME STRUCTURE at SC1 (enter_one_cck.part.0) and SC2 (the hot functions), a function
   missing from either counting as DIFFERS: the USB code moves no instruction of core 0's per-colour-clock path. WHAT
   THIS DOES NOT COVER, disclosed (Gate 2 N-4): the four A72 cores share the L2 cache and DRAM, and core 3's dc cvac and
   dc civac are broadcast in the Inner Shareable domain; the structure check shows that no instruction of core 0 moved,
   not that core 3's memory traffic and maintenance cost core 0 nothing. That cost is what S2's rule-L reading on Spooky
   Town observes (information, R-USB-RULEL-S2), and what S3 judges. A DIFFERS at (b) does not stop the release: it makes S2's rule-L
   row a criterion (D15.2), as D-A3.8's rule does for a shipped image. A DIFFERS at (a) means D2.3 has failed, and the
   release stops there.
   > **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.2 (5)) Clause (c), "no usbh_, usb0_ or smp_usb symbol", is amended by name for AMINDS_USB_KBD: the data symbol g_usb_cells is admitted (the wire's cells read by kbd_input_poll's inline body), no function symbol of those prefixes; on the candidate image the rule-L row of the sitting (boot 1) is a criterion. The text above is not removed.


HYPOTHESIS REGISTER (P3's, beside ADR-0089's H1-H17; each read at S2, CONFIRMED, REFUTED or NOT-REACHED, never deciding
the verdict by itself except where SPEC 8 says so)
-----------------------------------------------------------------------------------------------------------------

| id | fact | witness | S2 check (SPEC 8 row) | rests on |
| H18 | the internal hub: bDeviceClass 9, bDeviceProtocol 1 or 2, bNbrPorts 4, high speed on the first USB 2 root port | [VENDOR] usb-bus-on-raspberry-pi.adoc:34 (X14: "a single USB 2.0 hub within the VL805"; four ports) | the hub's dev and hub records | H12, H15 |
| H19 | its wHubCharacteristics (power switching, TTT) and bPwrOn2PwrGood | none | printed (INFO) | H18 |
| H20 | the VL805 routes by the Route String as USB3 §8.9 defines it (the FORMAT is PRIMARY by ADR-0088 A1; the controller honouring it for USB 2 hubs is the hypothesis) | xHCI p.305 (X4) [PRIMARY] that it must; the controller [HYP] | Address Device succeeds for each device behind the hub and its descriptors are read | H12 |
| H21 | the xHC accepts SET_CONFIGURATION before the hub's first Configure Endpoint (D9.3) | [INF] from xHCI p.85, p.78 and USB 2.0 p.452 | the hub record's cfg cc=1 and its status endpoint's first completion | - |
| H22 | the four sockets map to internal-hub ports 1-4, black and blue alike, each to its own port | [VENDOR] X14 | each device's hub port, read against where he plugged it; the joystick on a DIFFERENT port after the replug (this row, not a PASS rule: Gate 2 C-12) | H18 |
| H23 | the periodic split path through the internal hub's TT works for LS and FS interrupt IN | xHCI p.66 (X2) [PRIMARY]; the VL805's TT [HYP] | per-slot completion counts > 0 for the devices he used | H18, H20 |
| H24 | the Competition Pro (0079:181C) enumerates on the VL805; whether it drops on GET_DESCRIPTOR(report) | src/hal/usbhid/am_pad_quirk.h:5-7 [REPO], on the Pico only | its dev record; "rd=dropped" or a rdlen (U7); its reports counted | H23 |
| H25 | the hub's status endpoint bInterval is 0Ch, 0Ch-10h or FFh | the erratum's range (X11) | printed (INFO) | H18 |
| H26 | D1 a's maintenance suffices for Output Device Contexts and transfer buffers, not only for the rings S1 tests | ADR-0089 D4 (the design, not a source fact) | every context read back sane (slot states, addresses); every descriptor valid; no all-zero descriptor | H14 |
| H27 | VLI_HUB_TT_QUIRK is needed iff w50 < 0x0138C0 | [HYP] rpi-6.12.y xhci-pci.c:30, :471-472, xhci-ring.c:3696-3736; [VENDOR] rpi-eeprom notes | w50 printed at boot; babble (cc 3) and split-error (cc 36) counts; the quirk's waits counted | H9a |
| H28 | events arrive with IMAN.IE = 0 and USBCMD.INTE = 0, and IP/EINT latch harmlessly | xHCI p.69 note 7 [PRIMARY]; the latching [INF] from §4.17.5 | the up record's IMAN and USBSTS, printed once | H14 |
| H29 | power: three HID devices within the board's 1,200 mA budget across the ports | [VENDOR] usb-bus-on-raspberry-pi.adoc, the power table | no over-current change on any port | - |
> [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.6)
> The register continues with H30 and H31 (A1.6); ADR-0089 A1's own H18 is written [P2:H18] in this ADR (A1.7 I-7).
> The table above is not changed.
> [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2.7; its table
> row "hypothesis register") H22 and H23 changed; H32-H35 new, each with its S2b signature (A2.7). The table above is not
> changed.

The P2 hypotheses P3 rests on (ADR-0089's H1-H17; S1 has NOT run, so each P3 choice marked [P2:Hn] above is
hypothesis-grade until S1 is read, D15.4):

| P2 hypothesis | what of P3 rests on it | if S1 refutes it |
| H1-H5, H7, H13 (the root complex, its windows, configuration access, the inbound reach) | all of D3.1 (core 0's part is R0567's path), resting on "S1 RESULT PASS with P2's code unchanged" (D15.4) | fixed in P2's corrective release, not in P3; P3 stacks on it (D15.3) |
| H17 (link speed and width) | NOTHING: P3 prints it only (revision 3, Gate 2 C2-2) | - |
| H6 (1106:3483) | D3.1's identity check before start | as above |
| H8, H9a, H9b (the notify's form, the w50 evidence) | D3.1's notify rule, unchanged, resting on "S1 RESULT PASS with P2's code unchanged" (D15.4); H9a also selects the TT quirk (D7.6, H27), a part "H9a.w50-is-version" used by T2, T3 and T5 (SPEC 8 V; revision 4, Gate 2 C3-4) | if S1 ends FAIL S7, the corrective release, and P3 waits for it; "H8/H9b NOT SEPARABLE", H9a INFO and H9b NOT-REACHED with pre = 1 do NOT block the B steps (D15.4; revision 4, C3-4: revision 3 said P3 waits on NOT SEPARABLE) |
| H10 (HCIVERSION 0x0100) | D7.1: written to 1.0, nothing of 1.1+ used | another value is logged, not refused |
| H11 (MaxPorts, MaxSlots, CSZ, scratchpad count, PAGESIZE), BY PART: MaxSlots >= 8, spb <= 128, PAGESIZE bit 0 used; CSZ and MaxPorts any value | MaxSlotsEn 8 (MaxSlots >= 8), both context sizes, the 128-page reserve, the 4 KiB page layout | a value outside them: a value change inside a convention (Gate 3), or a text change back to him (D15.4) |
| H12 (USB 2 root port 1, IHI, HSO; USB 3 ports 2-5; slot type 0; PSIC), BY PART: a USB 2 protocol present and PSIC = 0 used; the port numbers and the slot type any value | Root Hub Port Number (D10.3), the topology of D10.5, the slot type (D8.2), the speed IDs (D10.4), D12.6 | the values change, not the design (the code is generic over USB 2 root ports); a PSIC != 0 adds S1's PSI mapping (D10.4) |
| H14 (D4's maintenance suffices for the two rings) | D6.2, extended as H26 | (b) is reopened with him (ADR-0089 D4.7) |
| H15 (the internal hub on port 1 at high speed after Run) | P3's first enumeration | the values change |
| H16 (board revision) | nothing | - |
| S1's PORTSC after Run (PP, HCCPARAMS1.PPC) | whether D8.2 writes PP | either branch is built and host-tested |
> [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1.7
> I-4, I-5) H12: S1b read PSIC = 1 on the USB 2 protocol, the PSI dwords unread; A1.3 replaces H12's part "PSIC = 0".
> H15: after Run, without a port reset, port 1 reports the internal hub's connection: CCS 1, PED 0, PR 0, PLS 7, PP 1
> (89A1.6); P3 resets the port before it reads the speed (E2). The last row: S1b read PPC 1, PP 1 on port 1. The table
> above is not changed.


CONVENTIONS DECLARED (Manifest §7.2: chosen values, each with its reason)
------------------------------------------------------------------------

| value | where | reason |
| AMINDS_USB_HOST -> AM_CORES_USB; refusals R0568-1..6; banner " usb-host=on" | D2 | the frozen view's AM_CORES\w* mechanism (ADR-0084 D8.1); one instrument per image |
| core 0 to S8's configuration half; core 3 from CNR | D3 | D3.4 |
| one descriptor word, filled immediately before the release; start = 1 or 2 | D3.2 | ADR-0081 D2.4, ADR-0084 D1.2 |
| event stream EVNTI 11, EVNTDIR 0, about 75.85 us | D5.2 | one poll per line period or slower (Roadmap A1); 2^12 ticks at 54 MHz |
| a 64 us floor between executed polls | D5.4 | spurious wakeups tolerated; the line period |
| at most 32 events a batch; ERDP once a batch | D7.3 | xHCI p.166; a full ring needs 128 events between polls |
| one command at a time; one control transfer per device at a time; one device at the default address at a time | D7.2, D7.5, D8.1 | xHCI p.86, p.91-93; the simplest state machine |
| MaxSlotsEn 8; 2 interrupt rings per slot; rings 128 TRBs; 181 pages | D6.1 | D6.1 |
| configuration capped at 2,048 bytes; report buffers 1,024 bytes | D6.1 | D6.1 |
| BSR = 0 | D8.2 | one command |
| PP then 20 ms; debounce 100 ms restarted by a disconnect; reset recovery 10 ms; SetAddress recovery 2 ms | D8.2 | xHCI p.371; USB 2.0 §7.1.7.3, §9.2.6.2, §9.2.6.3 (minimums) |
| nothing enumerated behind a hub of more than 14 ports | D8.4 | agrees with footnote 106 under either reading (N2-1) |
| control bounds per data packet: hub 50 ms x n then 50 ms; other devices 500 ms x n then 50 ms; no data stage 50 ms | D13.5 | the sources' own figures (B2-2) |
| -fno-tree-switch-conversion; no constant-initialised automatic aggregate; no zero-initialised one above 16 bytes; .rodata* empty | D1.1, U4 | C2-3 |
| an abandoned device's port disabled before the token is released | D8.1 | C2-5 |
| ClearTTBuffer after every control-pipe halt behind a TT, STALL included | D9.7 | C2-7 |
| core 0's stall trigger only with start = 1; a torn read skipped; polls published once a second in RUN and at each state change (START: at its entry and end) | D13.7 | C2-1, N3-2 |
| each control transfer capped at the lower of its per-packet bound and 10 s; the clock from the doorbell | D13.5 | C3-1: twice §9.2.6.1's 5 s |
| a failed hub-port disable abandons the hub and disables its upstream port, recursively; a root port's PED read back, DEAD "ped" if it stays 1 | D8.1 | C3-5 |
| the hub order SET_CONFIGURATION, GetHubDescriptor, Configure Endpoint | D9.3 | the one order that obeys xHCI p.85, p.78 and USB 2.0 p.452 |
| FFh read as 0Ch for a HS hub's status endpoint | D9.2 | the erratum's transition rule |
| hub reset bounded 500 ms | D9.5 | above the hub's own 10-20 ms |
| single TT, MTT 0 | D9.6 | three low-bandwidth devices |
| speed read after C_PORT_RESET | D9.5 | the two texts agree there |
| at most five hubs | D8.4 | USB 2.0 §4.1.1 |
| bInterval 1..255 from any LS/FS device | D11.1 | the tolerant reading |
| Average TRB Length = Max Packet Size for interrupt; 8 for control | D11.1, D8.2 | p.416, p.417 |
| two HID interfaces armed per device; the report descriptor asked once per armed interface; "dropped" if detached within 1 s, never asked again | D11.2, D11.4 | U7 on the board two releases early |
| the removal order: Stop Endpoint, Disable Slot, DCBAA 0, pages zeroed | D12.4 | xHCI silent on the order |
| PORTSC written (read & PRESERVE) | intended | D12.2 | p.370-380's field types |
| one retry a step; 3 resets of an interrupt endpoint in 10 s | D13.3, D13.4 | bounded recovery |
| command 1 s, abort, restart by DB 0, then 5 s for CRR | D13.5 | xHCI p.93-94 |
| EVNTIS cleared with EVNTI | D5.2 | EVNTI 11 means bit 11 whatever FEAT_ECV is |
| -fno-jump-tables; no const tables in the worker units | D1.1, D4 | U6 and U10 strict (and see the C2-3 row) |
| the default-address token from before the reset to E8 | D8.1 | the device answers at address 0 from the end of its reset |
| core 0's disable on DEAD, start 2, a latched core-3 fault, or polls unchanged over two windows; pending while the link is down | D13.7 | ADR-0089 D8.4's "ALWAYS"; a fault cannot publish DEAD |
| the stacked-case tolerance rule; VOID | D15.5 | his D2 (a) made executable |
| USBSTS once a second | D13.6 | no MMIO read per idle poll |
| the TT quirk: at most 200 us, only when w50 < 0x0138C0, full-speed devices on an internal-hub port, control TDs | D7.6 | the lineage's bound and condition, read at the pin; [HYP] |
| log ring 256 x 32 bytes; new records dropped when full | D6.4 | the tree first |
| drain at most 512 bytes a status line, 1,024 bytes of UART room reserved | D14.3 | uart0's synchronous drain when full |
| stack chain and high-water mark at most 4,096 bytes | D4 U12 | a quarter of SMP_STACK_SIZE |
| the worker's units -fno-lto | D1.1 | the LTO input set changes by main.c's hunks only |
> [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] New
> conventions (A1): the notify-sent flag (A1.1); the pre-sizing Command write and the bar0 line (A1.2); the PSI bound
> and witness (A1.3.2); the 480 Mb/s requirement and its guards (A1.3.3); the root-port speed check (A1.3.4); FS 1 /
> LS 2, and HS behind a hub, under PSIC != 0 (A1.3.5); the addr record (A1.5). The table above is not changed.
> [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2; its table rows
> "conventions table" and "two HID interfaces armed per device") New conventions: the bound of four HID interfaces and the
> 512-byte report areas (A2.3, A2-i); the ifx and epst records and the snapshot times (A2.4, A2-iii); his keyboard statement
> (A2.5); the late drop (A2.1, A2-vii); rule 2 behind a TT only (A2-iv); no parent-port read on cc 36 / cc 4 (A2.2, A2-ii). The
> row "two HID interfaces armed per device; ... 'dropped' if detached within 1 s" reads "four ...; and behind a TT a STALL waits
> the same 1 s (A2.1, A2.3)". The table above is not changed.
> **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3.1) New rows: the K range and its five objects; the callbacks (K3); the flag (K5). The table above is not changed.


ALTERNATIVES CONSIDERED
-----------------------

- Core 0 hands over a running controller (D3.4). Rejected: rings and dequeue state cross cores; xHCI MMIO on core 0.
- The counter spin as the pace (D5.5). Kept as the fallback; rejected as the first choice for the heat and power cost.
- Interrupts through the GIC. Out of scope (G-GIC trigger-only; Roadmap A1: polled, paced, no interrupt).
- A non-cacheable DMA region (ADR-0089 D4.6). Rejected there, for the same reasons; D4.7 keeps it open to a release that
  finds the maintenance costly on core 3.
- The hub fields by Evaluate Context. Rejected: xHCI p.85 and p.412 forbid it (D9.3).
- Multi-TT operation. Not needed for three HID devices (D9.6); a later release may choose it.
- Address Device with BSR = 1 first. Not needed; xHCI allows both.
- The HID decode in P3. Rejected by N2 a (P4).
- No report-descriptor request in P3 (leaving U7 to P5). Rejected: S2 is the only board reading before P4, and the
  Competition Pro's behaviour on the VL805 is a P3 board row (Roadmap §9B, S2's list).


CONSEQUENCES
------------

- P4 and P5 inherit a host stack proved on the host against a scripted controller and hub, and read on the board at S2.
- Harder: the stack's correctness on the VL805 is hypothesis-grade until S2; a FAIL costs a corrective release and a
  sitting (the Roadmap's contingency); every [P2:Hn] waits for S1.
- Core 3 is no longer idle in USB-host images; R-PRES-CORE3 stays HELD and, if its trigger fires, the presentation worker
  looks elsewhere (Q7 a).
- The USB-host image carries a 724 KiB DMA block, about 9 KiB of cells and a third worker; no default image changes.


AMENDS / ANNOTATES (dated notes applied at ratification, in the project's form, "> **[Amended by ADR-0090 (R0568),
RATIFIED by Francesco <date> ("<his words>").]** ..." or "[Annotated by ...]"; each row to be checked against the text it
cites at Gate 3's base, which is main after R0567's merge; the line numbers here are main 09a66ad7's)
---------------------------------------------------------------------------------------------------------------------

| # | text | kind | change |
| 1 | ADR-0079 D1.3 (docs/adr/0079-...:129) "Cores 2 and 3 stay in R0535's idle loop: no worker, no record, no cell.", and its R0546 annotation (:131) "Core 2 runs the flip worker; core 3 stays idle" | AMENDMENT | in images built with AMINDS_USB_HOST core 3 runs the USB worker (ADR-0090 D3, D4) with its cells (ctl, stat, logw, logr, D6.4); "core 3 stays idle" holds in every other image |
| 2 | ADR-0084 D1.1 (docs/adr/0084-flip-core.md:101) "core 3 stays idle", and ADR-0084 Amends row 1 (:376) | AMENDMENT (D1.1) / annotation (row 1) | as row 1: core 3 runs the USB worker in USB-host images, after the core-2 branch in smp_idle (D4 U1) |
| 3 | ADR-0079 D3 W1 as annotated by ADR-0084 ("One worker per secondary core") and D3's lead "any other C on a secondary needs its own amendment" | annotation | met by ADR-0090 D4: the USB worker on core 3 has its own rule set U1-U12 and checker; W1-W9 and F1-F10 unchanged; the Denise and flip scans pass unchanged on an image holding all three workers |
| 4 | ADR-0074 D8.1-D8.2 (docs/adr/0074-secondary-core-release.md:152, :162) "No C, no bl ... on a secondary", "never print, never call uart0_*" (as amended by ADR-0079 and ADR-0084) | AMENDMENT, for the USB worker as ADR-0079 and ADR-0084 did for theirs | C on core 3 in AM_CORES_USB images; D8.2 stands for it whole (it never prints, never calls uart0_* or am_pmu_rpi4_*, never clears .bss, never runs mmu_enable, never sev); its exception is xHCI MMIO through the outbound window, never the mailbox |
| 4a | ADR-0074 D3 step 9 (:91) "CNTHCTL_EL2 \|= EL1PCTEN\|EL1PCEN and EVNTEN cleared; CNTVOFF_EL2 <- 0; CNTKCTL_EL1.EVNTEN cleared", and D8.3's wake-source list (:163) | AMENDMENT, core 3 in USB-host images only | step 9 is unchanged and still runs on every secondary; in AM_CORES_USB images core 3's worker then enables CNTKCTL_EL1's event stream, EVNTI 11, EVNTDIR 0 (ADR-0090 D5.2); "no event streams" holds for cores 1 and 2 and for core 3 in every other image; D8.3's list gains core 3's own stream as its worker's intended wake source |
| 4b | ADR-0081 D2.2 (docs/adr/0081-...:60) "smp_den_worker.S ... the only wfe outside the existing park, halt and idle routines" and D10.7 (:171) as checked by tests/check_cores_board_structure.sh S1 | AMENDMENT of D2.2 (revision 4, Gate 2 N3-3: its "only wfe outside ..." becomes untrue in USB images; revision 3 called it an annotation) / D10.7 annotated, its check amended where it lives (S1) | in AM_CORES_USB images smp_usb_worker.S's uw_loop and uw_idle hold wfe too (core 3's, entered only from smp_entry.S); S1's WFE_OK gains the two labels; "no wfe on core 0 in a counted interval" is unchanged |
| 5 | ADR-0084 D3.5 (:132) as amended by ADR-0089 row 1 | AMENDMENT | in an image built with AMINDS_USB_HOST the list gains one init-time caller on core 0 before the handover: usb_boot.c's usb0_prop (tag 0x00030058 only), reached only from kernel_main through usb_boot_run, after smp_rpi4_release_all and before marker 5, through am_fb_rpi4_probe_property; tests/check_flip_mbox.sh amended where it lives: M2's callers and M3's BOOT gain usb0_prop, M9's clauses read for both images (SPEC 10.3) |
| 6 | ADR-0089 D1.2 "P3 may keep pcie_rpi4 by its own ratified text; usb_probe is research and P3 decides whether to keep, change or remove it" | annotation | decided: pcie_rpi4 kept unchanged, called from usb_boot.c; usb_probe kept unchanged, not built in a USB-host image (ADR-0090 D1.2) |
| 7 | ADR-0089 D3 "The memory map, probe image only" (its two descriptors) | AMENDMENT | the two descriptors are also built in USB-host images (mmu.c's condition widened to AM_USB_PROBE or AM_CORES_USB); nothing else of mmu.c changes |
| 8 | ADR-0089 D4 (the DMA memory, D1 a) and D4.3 (the hand-over rules) | annotation (extension) | carried to core 3 and extended to Output Device Contexts, Input Contexts, transfer rings and IN buffers (ADR-0090 D6.2; H26); D4.4's 0xC000_0000 check kept for usbh_dma; D4.7's opening for (b) unchanged |
| 9 | ADR-0089 D6.3 (am_fb_rpi4_probe_property, "compiled only with the option") | AMENDMENT | compiled with AMINDS_USB_PROBE or AMINDS_USB_HOST (never both: R0568-1) |
| 9a | ADR-0089 D8.4 (the stop-and-disable; its configuration half "ALWAYS once S8 has written it") | annotation | carried to the USB-host image by ADR-0090 D13.6-D13.7: the MMIO half on core 3 under the same guard; the configuration half on core 0 on DEAD, start 2, a latched core-3 fault or a stalled poll counter, pending while the link is down (Gate 2 C-10) |
| 10 | ADR-0034 A2.4, its P3 row (0034:1124) | annotation | "decided by ADR-0090: core 3's USB worker (D3, D4), its rule set U1-U12 (D4), in USB-host images only; ADR-0079 D1.3 and ADR-0084 D1.1 amended by its rows 1-2" |
| 11 | ADR-0075 D5 (docs/adr/0075-...:105) "a cell is two 64-byte lines, 128-byte aligned, and both lines belong to one (writer, reader) pair", as amended by ADR-0084 row 3a (:110) "for one cell" (the flip worker's stat); the rule as restated in ADR-0079 D2.3 (N2-2) | AMENDMENT of a ratified rule (Gate 2 B-1 (d); revision 1 called it an annotation) | in AM_CORES_USB images four more cells may be of several 64-byte lines: ctl (128 bytes), stat (384), logw (8,320), logr (128), each 128-byte aligned, a multiple of 128 bytes, one (writer, reader) pair, no other object on its lines, its size _Static_assert'ed (D6.4); every other cell keeps D5's two-line rule |
| 12 | ADR-0088 S1's USB 2.0 row ("Owed before P3's Gate 2 ...") and its Register row (0088:148) | annotation | discharged at R0568's Gate 0 (docs/gate0/sources_r0568.md §2), accepted by R0568's Gate 2 [to be confirmed by the reviewer]; the dispositions: one parser rule (IAD), nothing else |
| 13 | ADR-0074 D4.5 (:109) and R-SMP-MAPCOUPLE (:269; SIMD_PATHS_MILESTONE_STATE.md:117) | annotation | P3's mmu.c edit (the widened condition) FIRES the row again; re-checked mechanically (SPEC 10.7): the tables of a USB-host image equal the probe image's; the row stays OPEN |
| 14 | SIMD Paths' R-PRES-CORE3 | annotation | core 3 runs the USB worker in USB-host images from R0568; the row stays HELD (Q7 a) |
| 15 | ADR-0008, ADR-0057, ADR-0068, ADR-0070 | not amended | D1.3; no link.ld change; the guest's input unchanged |
| - | Manifest, Roadmap | not edited | |
> [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] Row 9a
> reads "... the configuration half on core 0 on DEAD, start 2 after the notify (A1.1), ..."; a new row 12a: "ADR-0088
> Addendum A2 (88A2): one S2 subject added, for A1.3.5". The table above is not changed.


REGISTER
--------

| row | class | owner | trigger |
| H18-H29 | hypothesis -> observation | S2 | S2's reading (SPEC 8) |
| [P2:Hn] dependencies (the second table above) | dependency | R0568 Gate 3 | S1's reading (D15.4) |
| R-USB-RULEL-S2 (new) | rule L on Spooky Town with core 3 live, read at S2 as information (a criterion only if D16.3 (b) reads DIFFERS); a failure is owed before P4's Gate 2 | P4 | S2's reading |
| R-USB-ROUTE (Gate 0's provisional row) | CLOSED by his D1 "A" and ADR-0088 A1 at ratification: the format is primary | - | - |
| R-USB-PSIC (new) | the USB 2 protocol's PSI mapping if S1 shows PSIC != 0 (D10.4) | R0568 Gate 3 | S1's L14 |
| R-USB-MTT (new) | multi-TT operation, not used (D9.6) | the first release that needs per-port TT bandwidth | that release's Gate 0 |
| R-USB-OVERCURRENT (new) | no re-power policy after an over-current (D9.8) | the milestone | an over-current seen on the board |
| R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET | unchanged | as recorded | as recorded |
| R-USBP-FWEVID (ADR-0089) | its outcome sets P3's start rule (D3.1 carries D6.2 unchanged) | P2's corrective release, if any | S1 |
| R-MMU-LOWPERI (ADR-0089) | carried: P3 maps the same one block | as recorded | as recorded |
| R-SMP-MAPCOUPLE | FIRES at R0568, re-checked, stays OPEN | any release that edits mmu.c | the next mmu.c edit |
| G-GIC, R-SMP-ASYNC | do not fire (nothing unmasked; an event stream is not an interrupt). Disclosed (Gate 2 N-11): an SError pending on core 3 is invisible - DAIF masks it, and U5 forbids core 3 the ISR_EL1 read the probe made on core 0 (ADR-0089 D8.3); R-SMP-ASYNC's text is unchanged; a fault that IS taken is caught by D13.7 (c) | as recorded | as recorded |
> [Amendment A1 (R0568), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-24.] (A1's
> Register) R-USB-PSIC is CLOSED by A1.3 (the PSI dwords read and the speeds mapped at W5); R-USB-LSFS-SPEED and
> R-USB-XHCI-ERRATA are new (A1's REGISTER). The table above is not changed.
> [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2's Register)
> R-USB-KBD-SILENT, R-USB-HID-CLASSREQ, R-USB-FS-PERIODIC and R-USB-PIPE-PARENT (trigger-only) are new; R-USB-LSFS-SPEED (H31
> CONFIRMED at S2) and R-USB-RULEL-S2 (rule L held in all 109 windows at S2) annotated; G3-F5 closed by his answer. The table
> above is not changed.
> **[Amended by ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (A3 REGISTER) R-USB-KBD-RANGE (new; owner P5) and R-USB-HASHUSB (new; owner P6) are opened; R-DM-PROBE-L is unchanged. The table above is not changed.
> **[Amended by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D17; Amends row "Register") ADR-0093's rows: R-USB-HID-CLASSREQ is closed; R-USB-RULEL-S2 and R-USB-LSFS-SPEED are carried; R-USB-KBD-LOCKRESET, R-USB-KBD-MULTI, R-USB-KBD-LEDDEV (informational), R-USB-KBD-STALL (owner P6) and R-USB-KBD-DROP are opened; R-XD-USBXD (ADR-0086 A3.11) has owner P6 (ADR-0086 A4.5). The table above is not changed.


QUESTIONS FOR FRANCESCO (docs/gate1/ratifica.md, in Italian)
-------------------------------------------------------------

1. Ratify ADR-0090 as written, D1-D16, with the session's choices (i)-(xxv) as they stand, or name the ones he changes;
   among them (xiv), a change to his ratified ADR-0075 D5, (xvii), a scope move from P4's row, and (ii), which changes
   ADR-0074 D3 step 9 for core 3. Recommended: yes.
2. Ratify ADR-0088 Addendum A1 (docs/adr_0088_a1_draft.md), the one line his D1 "A" asks for. Recommended: yes.
Nothing else is his to decide in this release (DA DECIDERE: niente).


REVISION LOG
------------

- Revision 4 (2026-11-23, after Gate 2 attempt 3, BLOCKED on B3-1; docs/gate2/blind_review_3.md, dispositions in
  docs/gate2/response_3.md; every fix as the review specifies it): B3-1 the VOID table closed over consequences (D15.5
  (a), (c)); C3-1 §9.2.6.1 quoted, the reading [INF], the worst case, the 10 s cap, the clock (D13.5, conventions);
  C3-2 U5 the whole seven-instruction block, U2's file-wide counts (U2, U5); C3-3 U5 against fixed literals (U5); C3-4
  the P2 table's H8/H9 row aligned with D15.4, the H9a.w50-is-version part (P2 table); C3-5 the failed disable (D8.1,
  conventions); C3-6 the marker before the Command write (D13.7); N3-1 the -O3 sources, the source clause a guard (D1.1);
  N3-2 the publication rate during START (D13.7 (d), conventions); N3-3 row 4b an amendment, row 4a's D8.3 named (the
  Amends header, row 4b); N3-6 the objdump comment (U5); C3-1's sheet clause, N3-4, N3-5 in the spec, the sheet and the
  Release Document.

- Revision 3 (2026-11-23, after Gate 2 attempt 2, BLOCKED on B2-1 and B2-2; docs/gate2/blind_review_2.md, dispositions
  in docs/gate2/response_2.md): B2-1 the false RESULT-gate claim removed, the hypotheses do not gate RESULT (D15.5 (a));
  B2-2 every control bound per data packet at the sources' figures (D13.5; choice (xix)); C2-1 the stall trigger only
  with start = 1, the torn read, the publication rate, the 4.2 s vs 10 s argument, (b) pending, the pending line on change
  (D13.7); C2-2 H17 dropped, INFO / NOT SEPARABLE / pre = 1 counted, VOID by part with P3's detail (D15.4, D15.5, the P2
  table; choice (xx)); C2-3 -fno-tree-switch-conversion, the aggregate rules, .rodata* empty, D1.1's claim corrected
  (D1.1, U4; choice (xxi)); C2-4 U5 against the and forms, U2 two masks and a narrowed match (U2, U5; choice (xxii)); C2-5
  the port disabled before the token is released (D8.1, D13.3; choice (xxiii)); C2-6 in his sheet; C2-7 ClearTTBuffer on a
  STALL too (D9.7, D13.2; choice (xxiv)); N2-1 the hub of more than 14 ports (D8.4; choice (xxv)); N2-2 row 11; N2-3 the
  Amends header; N2-7, N2-8 (D13.7); N2-4, N2-5, N2-6 in the spec. No design change beyond the named choices.

- Revision 2 (2026-11-23, after Gate 2 attempt 1, BLOCKED on B-1 (a)-(d); docs/gate2/blind_review_1.md, dispositions in
  docs/gate2/response_1.md): B-1 (a) EVNTIS cleared (Context 6, D4 U5, D5.2; choice (xii)); B-1 (b) 50 ms per stage
  (D13.5; choice (xiii)); B-1 (c) ports above 15 a convention, footnote 106 quoted for what it says (D8.4); B-1 (d) Amends
  row 11 an amendment naming the four cells (D6.4; choice (xiv)); C-1 ClearFeature after every TSP-0 reset of a
  non-control endpoint (D13.2, D13.4); C-2 the token from before the reset (D8.1, D8.2); C-3 no request after a failed
  hub Configure Endpoint (D9.3; choice (xv)); C-4 ClearTTBuffer's fields for EP0 (D9.7); C-5 a civac before each of the
  two reads (D6.2); C-6 usbh_state aligned and padded (D6.3); C-7 -fno-jump-tables, no const tables (D1.1, U4, U10;
  choice (xvi)); C-8 ctl.start at offset 0, LDAR's [Xn] (U2, D6.4); C-9 U10's window exemption, U11 a summary rule (U10,
  U11); C-10 core 0's disable on a core-3 fault or a stalled poll counter, link loss disclosed (D13.7); C-11 the stacked
  case's tolerance rule and VOID (D15.4, D15.5); C-12 H22's row holds the port difference (register); C-13 the rule-L
  pins (D16.3); C-14 the scope move disclosed (D11.2; choice (xvii)); N-1 (D9.6); N-4 (D16.3); N-5 (D14.3); N-6 (D13.5);
  N-11 (Register); the rest in the spec, the sitting plan, the sheet and the state file. No design change except where
  a choice above is named.

- Revision 1 (2026-11-23, R0568 Gate 1): drafted from R0568 Gate 0's outline (gate0_research.md §4.2) with his D1 "A" and
  D2 (a). Gate 1's changes to Gate 0's design: core 0's boot part is a new unit usb_boot.c, not usb_probe.c (D1.1, D1.2:
  one instrument per image); the mailbox caller is usb0_prop, tag 0x00030058 only (D3.5); the cells follow ADR-0075 D5 as
  extended by ADR-0084 (Gate 0 said one writer per line) (D6.4); two interrupt rings per slot and a 2,048-byte
  configuration cap (Gate 0: one ring, a 4 KiB cap), 181 pages (D6.1); the VLI_HUB_TT_QUIRK condition re-read at the pin
  (the wait is while MFINDEX's low bits are 0, Gate 0 had "the last microframe"; control TDs only) (D7.6); the event
  stream's fields cited from DDI 0487 D24.10, extracted here (D5.2); the uw_idle loop and the exact assembly form (D4 U2);
  a frozen check Gate 0 did not name, tests/check_cores_board_structure.sh S1 (its whole-image wfe list), amended where it
  lives (Amends row 4b); check_smp_release.sh R4 and R14 not amended, R13 and R15 read the new file (D4); the rule-L proof
  in two parts, strict mode on the USB-host ELF added (D16.3); H20 re-graded (the format primary by A1); R-USB-ROUTE
  closed, R-USB-PSIC, R-USB-MTT, R-USB-OVERCURRENT opened.


AMENDMENT A1 (R0568) - the VL805 taken off the bus after any FAIL once the notify was sent, and kept off it while its
BAR is sized; the USB 2 Speed IDs under PSIC != 0 (the PSI dwords read and logged, HS from them, FS 1 and LS 2 behind the
hub by a declared convention); AT-4's reading; the class (i) items of Gate 3's impact record
=====================================================================================================================

Status: RATIFIED by Francesco 2026-11-24, his answer as received to D1 "a: ratifico (Recommended)" (docs/gate3/
  risposte_a1_impact.md, "The ratification"), the text ratified being draft 3 at 1aeed184, together with the spec's
  revision 5, the S2 sheet and ADR-0088 Addendum A2; after the mechanical check (PASS WITH CONDITIONS, C-6, N-8;
  docs/gate3/a1_mechanical_check.md). ONE DATED CHANGE SINCE, HIS: N-9 revisited at the ratification on a corrected
  premise, "b: tollerare 14h (Recommended)", replacing his earlier "a: fermare il controller (Recommended)" (A1.3.2's
  dated change below; it goes to the reviewer's mechanical check before anything is placed or coded). Before it:
  PROPOSED, draft 3 (2026-11-24, after the narrow blind Gate 2 attempt 2). Attempt 2 (Opus) returned
  BLOCKED on B-3 alone (textual; fixed by the coordinating session at 80c8f687) with C-1..C-5 and N-1..N-7
  (docs/gate3/a1_blind_review_2.md); draft 3 disposes every one by id (docs/gate3/a1_response_2.md). Attempt 1 returned
  BLOCKED on B-1 and B-2 with C-1..C-7 and N-1..N-12 (docs/gate3/a1_blind_review_1.md); draft 2 disposed them
  (docs/gate3/a1_response_1.md). Next: the coordinator's mechanical check of draft 3's lines, then Francesco's ratification,
  BEFORE ANY CODE (ADR-0090's own rule; Manifest §6.3). Placed, once ratified, at the end of docs/adr/0090-*.md as the
  section "AMENDMENT A1", below ADR-0090's text, which is placed unchanged (ADR-0089 A1's form).
  Companions: specs/usb_host_rev5_delta.txt (the spec's revision 5 as a delta, "SPEC5 Ann" below); docs/adr_0088_a2_draft.txt
  (ADR-0088 Addendum A2, the source ruling A1.3.5 needs, "88A2"); docs/gate3/sitting_plan_a1.txt (the S2 sheet, revised);
  docs/gate3/ratifica_a1.txt (his sheet, in Italian).
  - What is his already (premises, not reopened): ADR-0090 and ADR-0088 Addendum A1 RATIFIED 2026-11-23 ("a: ratifico
    (Recommended)", texts at 48c9159a); ADR-0089 and its Amendment A1 RATIFIED 2026-11-23 (A1.11 (a), "a: spegni sempre
    (Recommended)"); every premise ADR-0090's status lists. His answers, as received (docs/gate3/risposte_a1_impact.md,
    where each question and its options are recorded verbatim: those of the impact record as put, and those of the
    attempt-1 follow-up - B-2, C-4, N-9, C-1 - in Italian as put, at 80c8f687; with two defects of the X-3 question and
    two of the N-9 question recorded there):
      to Gate 3's impact record (2026-11-24): X-1 and X-2 "a: sì, come in R0567 (Recommended)"; F-1 (AT-4's reading) "a:
        sì, come R0567 (Recommended)"; X-3 "a: convenzione dichiarata (Recommended)" - at start R0568 reads and logs the
        controller's speed description and checks that high speed is in it; behind the hub it uses 1 and 2, written in
        the ADR as the project's convention taken from the three drivers, because the specification does not give them;
        S2 confirms it; no extra boot;
      to the blind Gate 2 attempt 1 (2026-11-24): B-2 "a: aggiunta all'ADR-0088 (Recommended)" (88A2); C-4 "a: fermare
        il controller (Recommended)" (DEAD "psic" when a PSI defines PSIV 1 or 2); N-9 "a: fermare il controller
        (Recommended)" (the PSIs at 10h, strictly) - REPLACED at the ratification by his N-9 "b: tollerare 14h
        (Recommended)", given on the corrected premise (the option's cost, "legge un indirizzo che la specifica non indica
        per quel dato", was the question's third defect, the mechanical check's C-6); C-1 "a: no, si scrive NON SEPARABILE (Recommended)" (no separator for
        H31). C-5 was not put to him: the flip scan keeps its ratified "passes".
  - What the session chose inside those answers, each marked THE SESSION'S CHOICE where it stands, ratified with this
    amendment and changeable by him (the text says what changes): (A1-i) the notify flag's exact place (A1.1); (A1-ii)
    the notify line's cmd= token (A1.2); (A1-iii) the PSI read bounded by the capability's extent, with one witness dword
    (A1.3.2); (A1-iv) DEAD "psic" also when a PSI defines the LS or FS bit rate (A1.3.3); (A1-v) a root-port device whose
    speed is not the HS PSIV abandoned, not DEAD (A1.3.4); (A1-vi) the addr record and H31's reading rule (A1.5, A1.6);
    (A1-vii) core 0's boot lines not carrying the probe's isr_a samples (A1.7, I-1).
Date: 2026-11-24.
Release: R0568 (P3 of Native USB Input), at Gate 3 step 1, after main (405589f7) merged in at 13b013fe.
Form: an amendment of ADR-0090, in ADR-0089 A1's and ADR-0023 A3's shape: a ratified decision corrected before its code,
  by facts a later sitting established (S1, S1b) and an amendment of a ratified rule it rests on (ADR-0089 A1). Not a new
  ADR: the subject (core 0's part of the USB host, D3, D13.7; the controller's start, D7.1; the Slot Context, D10) is
  ADR-0090's. The source admission it needs is a separate addendum of ADR-0088 (88A2), as ADR-0090 needed ADR-0088 A1.
Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent at the coordinator's request;
  .claude/settings.json carries no model key; ~/.claude/settings.json sets effortLevel "high". Drafting an amendment is
  Gate 1 work: a recorded deviation (CONCURRENT_RELEASE_PROTOCOL.md rule 14). The X-3 investigation ran on Fable 5.2
  (gate-deep-investigation), recorded in docs/gate3/x3_psic_investigation.md.

Citation forms are ADR-0090's. "IMP" = docs/gate3/a1_impact.md (its items X-n, I-n, F-1). "INV" = docs/gate3/
x3_psic_investigation.md (its numbered items). "REV" = docs/gate3/a1_blind_review_1.md; "REV2" = docs/gate3/a1_blind_review_2.md. "S1b" = releases/
R0567_USB_Board_Probe/docs/gate4/s1b_reader_output.txt and the capture logs/r0567_s1b_usbprobe.log, sha256 8f1f3473...
over its recorded 59,748 bytes (IMP, the note on its growth). "89A1" = ADR-0089 AMENDMENT A1 (docs/adr/0089-native-usb-
board-probe.md:681-1162). "P2 SPEC5" = R0567's specs/usb_probe.md revision 5. xHCI = Intel 868295 rev 1.2c, document
pages (ADR-0088 S1). Grades as ADR-0090's.


CONTEXT
-------

1. D-6, seen twice [OBS]. After the notify the VL805's Command register reads 0x00100146 - Memory Space (bit 1), Bus
   Master (bit 2), bits 6 and 8 set by the firmware's handler [the change OBS, its author INF] - at S1 (C2 L8 0x00100000,
   L9 0x00100146) and at S1b (L8 "vl805 pre ... cmd=0x00100000", then the notify line's cmd=0x00100146, E2). 89A1 Context
   3 records that this refutes ratified ADR-0089 D8.4's premise "Before S8 the device cannot master the bus", and 89A1.11
   (a) (his D-B1 "a: spegni sempre (Recommended)") runs the configuration half of DISABLE on every FAIL after the notify
   was sent, and writes Command 0 before the BAR is sized (S1b CMD0: readback 0x00100000, bits 1-2 clear).
2. ADR-0090 rests on the refuted premise in two places (IMP X-1, X-2): D13.7 (b) latches core 0's disable at "start = 2
   after B7's Command write" (spec 6.12: "With start = 2 before B7's Command write there is nothing to disable"; his
   sheet's "se il controller non e' mai stato acceso non c'e' niente da spegnere"); and B7 sizes BAR0 with the handler's
   decode on. Under ADR-0090 as ratified, a FAIL at B6 ("no firmware evidence") or at B7 before its memory-and-bus-master
   write ("bar size", "bar type") leaves the VL805 bus-master enabled behind the 4 GiB inbound window for the boot.
3. PSIC = 1 on the USB 2 protocol [OBS, S1b L14]: capability n=2 at 0xB0, d0=0x02000802 (ID 2, Next 8 dwords, major 2),
   d2=0x10060101 (port 1, count 1, HSO 1, IHI 1, PSIC 1), d3=0x00000000 (slot type 0); the USB 3 capability at 0xD0 has
   PSIC 1 too. The probe printed d0-d3 only: the PSI dwords were never read (IMP X-3). ADR-0090's W5 makes PSIC != 0 a
   DEAD "psic" at start (spec 6.2) - on this board the controller would be DEAD before Run - and D10.4's remedy ("Gate 3
   maps the speeds from S1's PSI values") has no values to map.
4. What the primary source states and does not (INV, items 1-13; REV N-1, N-2) [PRIMARY unless named]:
   - p.481 (PSIC): "If this field is non-zero, then all speeds supported by the protocol shall be defined using PSI
     Dwords, that is, no implied Speed ID mappings apply."; p.485 footnote 120: the default Speed IDs are "presented in
     PORTSC Port Speed field only if no PSI Dwords are defined (PSIC = '0')";
   - p.482 (Table 7-10): a PSI dword's PSIV 3:0 ("shall be reported in the Port Speed field of PORTSC ... of a compatible
     port"; 0 reserved), PSIE 5:4, "the base 10 exponent times 3, that shall be applied to the Protocol Speed ID
     Mantissa when calculating the maximum bit rate" (0 b/s, 1 Kb/s, 2 Mb/s, 3 Gb/s), PLT 7:6 (0 symmetric), PFD 8, LP
     15:14 (0 for major revision 2), PSIM 31:16; so the bit rate is PSIM x 1000^PSIE b/s [PRIMARY, Table 7-10's own text];
   - p.482-483, the note under Table 7-10: an xHC with an Integrated Hub and only a USB 2.0 High-speed BI "may define a
     USB2 xHCI Supported Protocol Capability data structure with a single PSI Dword (PSIC = 1), where the PSI Dword at
     offset 0Ch would define PSIV = 3, PLT = 0, PFD = 0, PSIE = 2, and PSIM = 480" - the VL805's form (IHI 1, count 1,
     PSIC 1); it gives no Speed ID for the LS/FS devices behind that hub;
   - p.408 (Table 6-4, Slot Context Speed): "Refer to the PORTSC Port Speed field in Table 5-27 for the definition of the
     valid values"; p.376 (Table 5-27): "1-15 Protocol Speed ID (PSI)"; p.411 (§6.2.2.1): the xHC must recognise LS/FS
     from Speed (Parent Hub Slot ID, MTT, Parent Port Number) but no encoding is given; p.85: "If the device Speed =
     High-Speed ('3')", the only literal Speed left in the normative body;
   - p.597 (Appendix I.4.8, the changes in 1.2, removed text struck through): the pre-1.2 MTT text read "Low-/Full-speed
     device (Speed = '1' or '2', and Hub = '0')", and nothing stands in its place in 1.2 for a hub-attached device. That
     the text existed is [PRIMARY]; that it is MARKED REMOVED is [INF], read from the PDF's geometry (INV item 10: the
     strikethrough is rectangles at y 533, 523 and 512), not from a rendered page; that the xHCI 1.0 text the VL805
     reports (HCIVERSION 0x0100) carried it is [INF] (REV2 C-1);
   - WHERE THE PSI DWORDS SIT - THE TEXT IS CONTESTED (REV2 N-7): Figure 7-1 (p.480) labels its first PSI row "13-10H"
     (a start at 10h) but its last row "(PSIC*4)+10H", which, with p.481's "immediately follow the Dword at offset 10h",
     agrees with a start at 14h; Table 7-10's title "Offset 10h to (PSIC*4)+10h" covers either; the p.483 note says
     "at offset 0Ch". On this board 0Ch holds the Protocol Slot Type dword, 0x00000000 [OBS], which no PSI with PSIV 3 can
     be (PSIV 0 is reserved): the note's 0Ch is excluded. 10h vs 14h is not settled by the text.
   CONCLUSION (INV, Answer): NO PRIMARY SOURCE STATES THE SLOT CONTEXT SPEED FOR A LOW- OR FULL-SPEED DEVICE BEHIND A
   HIGH-SPEED HUB WHEN THE USB 2 CAPABILITY HAS PSIC = 1 AND DEFINES ONLY PSIV 3. xHCI 1.2c leaves it unspecified in the
   parts read (INV) [INF over the parts read, REV2 N-4]. No xHCI
   errata document is held, and none was searched for (INV, Sources).
5. What the lineage does [HYP; admitted for this subject by 88A2, at ADR-0088 S2's pins and terms; not independent
   witnesses]: Linux v6.12 adc21867 writes the slot speed from the USB core's device speed alone, fixed 3/1/2 for
   HS/FS/LS (drivers/usb/host/xhci-mem.c:1096-1106; xhci-port.h:43-45, :58-60), the speed behind a hub from the hub's port
   status (drivers/usb/core/hub.c:2994-2999), and reads the PSI dwords from 10h on (xhci-mem.c:2043-2074), using them only
   for USB 3 (xhci-hub.c:72-211); the rpi tree (ADR-0088's pin rpi-6.12.y dcc3a57b; the held extract's commit not
   verified, so cited by blob: xhci-mem.c 3613d9b6, xhci-pci.c 0757c969; REV N-3) the same (xhci-mem.c:1085-1104,
   :2074-2105); U-Boot 55084065 the same fixed values (drivers/usb/host/xhci-mem.c:795-806; include/usb/xhci.h:286-298),
   no PSI read found; Circle 7a81e1b4, RASPPI 4, consult only, FULL 1, LOW 2, HIGH 3 outside every RASPPI branch
   (include/circle/usb/xhciconfig.h:95-104; lib/usb/xhciusbdevice.cpp:228). Every file hash is INV's (Sources); no line is
   copied ("decisione b"; ADR-0088 S2, S7). Circle's comment on the VL805's capability content (xhciconfig.h:78) is
   outside 88A2's subject and is NOT used (REV B-2).
6. F-1 (IMP; R0567 gate3_a1_record.txt:168, :228): tests/check_den_worker.sh W9-4 fails on the SHIPPED F ELF itself
   ("am_denise_replay: bl to den_load_words ..."), a finding older than R0567 and not R0568's; ADR-0090's AT-4 and spec
   10.7 say the den scan passes "unchanged" on the USB-host ELF, which it cannot. The flip scan passed outright at R0567
   (gate3_a1_record.txt:228).


DECISIONS
---------

A1.1 X-1: core 0 takes the VL805 off the bus on every start = 2 once the notify was sent (his "a: sì, come in R0567
   (Recommended)"; 89A1.11 (a.1) carried).
   ADR-0090 D13.7 (b) becomes: "(b) on start = 2 AFTER THE NOTIFY WAS SENT: at once in usb_boot_run if the link is up,
   else pending as below". THE "NOTIFY SENT" FLAG [CONV, 89A1.11's rule; the place THE SESSION'S CHOICE (A1-i)]: set by
   usb_boot_run immediately BEFORE the first usb0_prop call of tag 0x00030058 (form A), after the marker "[USBH] > B6
   notify A" and before the mailbox message - so a refused or failed transport, or two unrecognised forms, also lead to
   the disable on their FAIL (harmless: the link is checked first; host-tested, SPEC5 B5, K69). The configuration half is
   unchanged in form (Command = 0 through configuration space, the link read first, read back; pending while the link is
   down; written once): D13.7's wording for (b) stands but for its boundary. With start = 2 BEFORE the flag is set (the
   FAILs of B1-B5, B1's new "bridge reset" included, A1.7) nothing is written and the flag of D13.7 is never set: before
   the notify the device's Command reads 0x00100000, memory space and bus master clear [OBS, S1 C2 L8 and S1b L8; REV N-5].
   The FAILs this covers, beyond revision 4's: B6 "no firmware evidence" (and a link lost during the notify's watch); B7
   "bar size" (BAR0 above 64 MB) and "bar type", before B7's memory-and-bus-master write. The token why=start2 is kept.
   Consequence for (a), (c), (d): none (they are start = 1's, after B7's memory-and-bus-master write).
   Grade: [CONV] for the rule (89A1.11's, ratified for the probe); [OBS] D-6 for its reason.

A1.2 X-2: B7 writes Command 0 before it sizes BAR0 (his "a: sì, come in R0567 (Recommended)"; 89A1.11 (a.2) carried).
   B7 begins: the device's Command register (configuration offset 0x04) written 0x00000000, the link read first, read
   back; then BAR0/BAR1 sized and BAR0 placed as ratified; then Command written to memory space and bus master (B7's
   ratified write), B7a's readback unchanged. A readback of the pre-sizing write with bits 1-2 not clear is PRINTED, NOT a
   FAIL (sizing proceeds; 89A1.11 (a.2)'s rule). A FAIL of B7 at any point after the pre-sizing write runs A1.1's disable
   (the flag is set).
   THE bar0 LINE (REV C-7): printed once the pre-sizing write was made, after B7 ends or FAILs, every value not reached
   "-": "[USBH] boot bar0 cmd0=<w/r> pcie=<0x%08x|-> size=<0x%08x|-> cmd=<0x%08x|->"; with the link down at B7's first
   access, FAIL B7 "link lost" and no bar0 line.
   Its form [CONV], beyond Linux as 89A1.11 (a.2) states (Linux clears only memory and I/O decode while sizing and
   restores the old value, drivers/pci/probe.c at adc21867 :188-194, :250-251 [S4-HYP]): the whole dword written 0, and
   B7 later writes memory space and bus master, not the handler's 0x146.
   THE SESSION'S CHOICE (A1-ii): the notify line "[USBH] boot notify" gains cmd=<0x%08x|none>, the device's Command read
   (configuration space, link checked; none with the link down) after the evidence reads, so S2 re-observes D-6 on its
   own image at the cost of one configuration read core 0 already makes beside it (id, w50). INFO only, never a verdict
   term (the reader's row CMDN). IF HE REFUSES IT: the token and the row are dropped; nothing else changes.
   Grade: [CONV]; [OBS] S1b CMD0 for its expected readback.

A1.3 X-3: the USB 2 Speed IDs, the PSI dwords read and logged (his "a: convenzione dichiarata (Recommended)").
   1. PSIC = 0 for the USB 2 capability: Table 7-13's default IDs, FS 1, LS 2, HS 3, as ratified [PRIMARY, p.485].
   2. PSIC != 0: W5 reads the USB 2 capability's PSI dwords - PSIC of them, from offset 10h STRICTLY - a [CONV] on
      contested text (Context 4; REV2 N-7): Figure 7-1's first row [PRIMARY for that row only], the lineage (Linux
      xhci-mem.c:2043-2074) [HYP], and his N-9 "a: fermare il controller (Recommended)"; p.481 and Figure 7-1's last row
      read 14h, which the witness below keeps observable; the p.483 note's 0Ch excluded by the board [OBS] - before any other use of the capability, and logs them in a new
      record "psi" (A1.5) written AFTER THE SELECTION, BEFORE DEAD IS DECLARED, so a DEAD "psic" carries them (wording
      corrected 2026-11-24, the N-9 change's check N-10). THE SESSION'S CHOICE (A1-iii): when
      the capability's Next pointer (d0 15:8, in dwords; 8 for the VL805's USB 2 capability, so 32 bytes) is non-zero,
      the read is bounded by it - PSIC dwords crossing it are a DEAD "xecp" (the capability is malformed) - and the record
      also carries the ONE dword after the last PSI when it lies inside that extent (for PSIC 1, offset 14h), a witness
      only, never used: a 480 Mb/s PSI at 14h with none at 10h is DEAD "psic" (his N-9 a), and the psi record shows it.
      With Next = 0 the extent is unknown: the PSIC dwords are read as the field gives them, and NO witness is read (REV
      N-7). IF HE REFUSES the witness: one record field less; a PSI at 14h then shows only as "no 480 Mb/s PSI at 10h".
      DATED CHANGE, 2026-11-24, HIS N-9 "b: tollerare 14h (Recommended)" (risposte_a1_impact.md, "N-9, revisited"; the
      option as put: "Se a 10h non c'è ma a 14h c'è l'alta velocità a 480 Mb/s, si va avanti con quella e lo si registra
      come osservazione. La lettura a 14h ha lo stesso appoggio nella specifica di quella a 10h"). It REPLACES the
      sentence "a 480 Mb/s PSI at 14h with none at 10h is DEAD "psic" (his N-9 a)" above. The rule:
      (a) the SELECTION: if the PSIC dwords from 10h hold exactly one symmetric 480 Mb/s dword (item 3 (i)), the 10h
          reading is the one used; if they hold more than one, DEAD "psic" (his condition, "a 10h non c'è", is not met);
      (b) if they hold NO symmetric 480 Mb/s dword, the 14h READING is tried: the PSIC dwords from 14h; if it holds
          exactly one symmetric 480 Mb/s dword, it is the one used, the psi record says at=14 and a note what=psi14 is
          logged - the observation his option names;
      (c) the guards (ii) and (iii) of item 3 then judge ONLY THE READING USED; a guard that fires, or no reading
          selected, is DEAD "psic".
      SECOND DATED CHANGE, 2026-11-24 (the N-9 change's mechanical check, C-7, fix (a); docs/gate3/a1_mechanical_check.md,
      "The N-9 change, checked"): draft-3-plus-N-9's "(and a 10h set that fails (ii) or (iii), or holds more than one 480
      Mb/s dword, is DEAD "psic" at once ...)" is WITHDRAWN for the guards: it went beyond his words ("Se a 10h non c'è
      ma a 14h c'è l'alta velocità a 480 Mb/s, si va avanti con quella"); "more than one 480 at 10h" stays DEAD.
      THE SESSION'S TWO READINGS OF HIS RULE, CONFIRMED BY HIM 2026-11-24 ("a: confermo le due letture (Recommended)",
      risposte_a1_impact.md, "The session's readings of N-9 b"): "14h" is the 14h reading of the whole PSI set
      (dwords 14h .. 10h + 4 x PSIC), so (ii) and (iii) apply to it as to the 10h set; for PSIC 1, as on this board, it is
      the one dword at 14h. The 14h reading is judged ONLY where it is fully observed: when its dwords lie inside the
      extent (Next != 0) and all are logged in the psi record (PSIC <= 3, the record holding four dwords: the 10h set
      plus the witness). With Next = 0, or PSIC >= 4, there is no 14h reading and (c) applies. Grade: [CONV] on
      contested text (Context 4), his N-9 b. On this board (PSIC 1, Next 8) the reading is possible.
   3. The requirement: among the PSI dwords, exactly one is symmetric (PLT 0) with a bit rate of 480 Mb/s (PSIM x
      1000^PSIE = 480,000,000 b/s), its PSIV not 0; that PSIV is the HS Speed ID ("HS = that PSIV"). DEAD "psic" when:
      (i) none, or more than one; (ii) HIS C-4 "a: fermare il controller (Recommended)": any PSI dword defines PSIV 1 or 2
      (the convention's values; p.481 makes the controller's IDs binding, so the convention would collide with them);
      (iii) THE SESSION'S CHOICE (A1-iv): any PSI dword defines a bit rate of 12 Mb/s or 1.5 Mb/s - the controller then
      defines LS or FS itself, p.481 says those dwords are the speeds, and the convention would contradict them; P3 does
      not build that general mapping (Smallest Correct Change; S1b's PSIC is 1). IF HE REFUSES (iii): such a controller's
      LS/FS PSIVs would be used instead of the convention, a mapping built and host-tested at Gate 3, never sat.
      THE ACCEPTED COST of (ii) and (iii), stated (REV2 N-5): a controller whose PSIs state exactly Table 7-13's values
      (FS PSIV 1 at 12 Mb/s, LS PSIV 2 at 1.5 Mb/s) is DEAD "psic", although the convention would agree with it; this
      board is not such a controller (S1b: PSIC 1, one PSI).
   4. HS on the root port. A device on a USB 2 root port is the integrated hub on this board (IHI 1). After its port
      reset (E2) the PORTSC speed field must equal the HS PSIV. THE SESSION'S CHOICE (A1-v): otherwise the device is
      abandoned by ADR-0090 D8.1's rule (its port disabled first, PED written 1, as it still holds the default-address
      token), an err record step=E2 and a note what=speed - not a DEAD: one port's device, not the controller, is in doubt
      (D13.3's treatment). IF HE PREFERS DEAD "psic": the same check, the why "psic". Under PSIC = 0 the ratified rule
      holds (any of 1, 2, 3).
   5. FS AND LS BEHIND THE HUB - THE CONVENTION [CONV]. A full-speed device behind the hub takes Slot Context Speed 1, a
      low-speed device 2, when PSIC != 0 and no PSI defines them (item 3's guards). STATED IN WORDS: xHCI 1.2c DOES NOT
      DEFINE THESE VALUES WHEN PSIC IS NON-ZERO, in the parts read [INF over the parts read] (Context 4: p.481 forbids
      implied mappings, the p.482-483 note defines only PSIV 3, Table 6-4 refers to PSIVs, and 1.2's Appendix I.4.8 shows
      the literal "Speed = '1' or '2'" [PRIMARY that the text existed] as removed [INF: read from the PDF's geometry];
      that the VL805's 1.0 carried it [INF]). The
      convention's grounds are two, and neither is a statement of 1.2c: that pre-1.2 text, and the lineage - Linux
      v6.12, rpi-6.12.y, U-Boot and Circle write 1 and 2 unconditionally (Context 5) [HYP, admitted for this subject by
      88A2 (his B-2 "a: aggiunta all'ADR-0088 (Recommended)"), counted as ONE witness]. S2 is its confirmation (H31).
      The speed CLASS of a hub-attached device stays the hub's (wPortStatus bits 9, 10, USB 2.0 Table 11-21 [PRIMARY]);
      only its encoding is the convention. A HS device behind a hub takes the HS PSIV [CONV: the same unspecified case,
      REV N-4; S2 does not exercise it, no HS device behind the hub in the plan].
      Unaffected [PRIMARY, INV item 12]: Parent Hub Slot ID, Parent Port Number, MTT, Route String (D10.2, D10.5, D10.6).
   6. ADR-0090 D10.4 becomes: "Speed: 'Defined by downstream facing port attached to the device' (§4.5.2, p.84): with the
      USB 2 capability's PSIC = 0, the IDs 1 FS, 2 LS, 3 HS (Table 7-13, p.485) [PRIMARY]; with PSIC != 0, HS = the PSIV
      of the one symmetric 480 Mb/s PSI dword (p.481-482) [PRIMARY], read from 10h onwards [CONV on contested text, A1.3.2], and FS 1, LS 2 for devices behind the
      hub by A1.3.5's convention [CONV; xHCI 1.2c does not define them; the pre-1.2 text and the lineage its grounds,
      88A2], H31." W5's DEAD list keeps "psic" with A1.3.3's meaning; R-USB-PSIC closes (Register).
   Grade: [PRIMARY] for the PSI fields and the HS rule; [CONV] for the 10h offset (on contested text), the bound, the
   witness, the guards and LS/FS; [OBS] for PSIC 1, d3 0; [HYP] the lineage.

A1.4 The reading of AT-4 (his F-1 "a: sì, come R0567 (Recommended)").
   For tests/check_den_worker.sh ONLY: AT-4's "the den ... scan(s) ... pass on U's ELF" and spec 10.7's "check_den_worker.sh
   ... on U's ELF (unchanged ...)" are read as: R0568 ADDS NO NEW REJECTION - the scan's per-rule results on U's ELF equal
   its results on the shipped F ELF built at B (today 8 PASS, 1 FAIL, W9-4, on both, as R0567's Gate 3 read them). The
   W9-4 failure is recorded separately as F-1, carried, not R0568's (R0567 gate5_freeze.md:68); it is not fixed here.
   check_flip_worker.sh keeps the ratified wording: it passes on U's ELF (REV C-5; his answer named the den scan only).

A1.5 The S2 log grammar and the reader (SPEC5 A14-A23).
   New records, written by core 3:
     psi   psic=<n> d=<0x%08x[,0x%08x...]> past=<0x%08x|-> hs=<n|-> fs=<n|-> ls=<n|-> at=<10|14|->
       at W5 when the USB 2 capability's PSIC != 0, after the selection, before DEAD is declared (N-10). d: the PSI dwords from 10h, at most four logged,
       the rest counted by psic; past: the witness of A1.3.2, logged only when fewer than four PSI dwords are (it takes the
       next field) and it lies inside the extent, else "-"; hs: the HS PSIV found, "-" when none; fs, ls: 1 and 2 by the
       convention, "-" when a guard of A1.3.3 fires. Packing: a psic | nlogged << 4 | haspast << 7 | hs << 8 | fs << 12;
       b..e the logged dwords, then past; f ls | at14 << 4. On this board, expected: psic=1 d=<the dword at 10h>
       past=<the dword at 14h> at=10. (Dated change, his N-9 b: the record gains at=<10|14>, the reading the HS PSIV
       came from, "-" when none; and the note's what= gains "psi14", written when at=14.)
     addr  slot=<s> addr=<n> speed=<ls|fs|hs> sctx=<n> port=<root=<p>|hub=<s>.<p>>
       at E7, when the Output Slot Context reads Addressed with a non-zero USB Device Address (THE SESSION'S CHOICE
       (A1-vi), REV C-2: the dev record comes only at E16, after configuration, and a device that is addressed and then
       drops before E16 - the Competition Pro's expected rd=dropped path, H24 - has none). sctx: the Slot Context Speed
       written. Packing: a addr; b sctx | class << 4 (1 FS, 2 LS, 3 HS); c the port (hub slot | port << 8 | hub-flag << 15).
   The note's what= gains "speed" (A1.3.4). Core 0's boot lines gain (A1.2, A1.7): "boot rc pre", "boot rc reset", "boot
   rc released" (P2 SPEC5's L2, L3, L3r keys, without isr_a); the notify line's cmd=; the bar0 line's cmd0= and its "-"
   values. read_s2.py's G1 parses them; its new INFO rows: CMDN (the notify's effect, bits 1-2 of cmd=), CMD0 (the
   pre-sizing readback, bits 1-2), PSI (the psi record); new hypothesis rows H30, H31 (A1.6). No PASS rule changes: a
   DEAD "psic" fails C1 as any DEAD does; an LS/FS Address Device failure fails T2/T3 as any abandonment does.

A1.6 The hypotheses read at S2 (P3's register continues after H29; ADR-0089 A1's own H18 is written [P2:H18] here, I-7).
   Neither is a PASS rule; each is CONFIRMED, REFUTED, NOT SEPARABLE, INFO or NOT-REACHED, with the values.
   H30 THE USB 2 CAPABILITY'S PSI. Fact: its one PSI dword is at 10h and defines PSIV 3, symmetric, 480 Mb/s (PSIE 2, PSIM
       480). Witness: xHCI p.482-483's note ("may define") [PRIMARY for the form, not for this controller]. S2 check (row
       H30): the psi record: CONFIRMED when psic=1 and the dword at 10h is symmetric (PLT 0), 480 Mb/s, PSIV 3, so hs=3
       (the note's dword would read 0x01E00023; other fields, e.g. PFD, printed, not judged); REFUTED otherwise, the
       values printed. TWO SIGNATURES, NAMED BEFORE THE SITTING (the first by the dated change, his N-9 b):
       - REFUTED, TOLERATED: the psi record with at=14 and a note what=psi14 (the PSI found at 14h, not 10h: p.481's
         reading); the controller runs, C1 is judged as usual, and the row prints "REFUTED (at 14h, tolerated by N-9 b)";
       - REFUTED, DEAD: "[USBH] dead why=psic" at start with a psi record before it (no usable PSI at 10h nor at 14h);
         then C1 FAILS and nothing is enumerated; the record's d= and past= show the dwords read.
       Rests on [P2:H12] (the USB 2 protocol present).
   H31 THE LS/FS SPEED CONVENTION. Fact: the VL805 accepts Slot Context Speed 1 for a full-speed and 2 for a low-speed
       device behind its integrated hub, with PSIC = 1 (A1.3.5). Witness: the pre-1.2 text [PRIMARY that it existed,
       INF for the VL805] and the lineage [HYP, 88A2]; xHCI 1.2c silent. S2 check (row H31; the rule fixed here, THE
       SESSION'S CHOICE (A1-vi) but for NOT SEPARABLE, which is his C-1):
       - each LS/FS device is a hub-port reset record "port hub=<s>.<p> ev=reset speed=ls|fs"; the records up to the next
         reset record belong to it (ADR-0090 D8.1: one device holds the default-address token from before its reset to
         E8);
       - CONFIRMED when every LS/FS device seen has its addr record (sctx 1 for FS, 2 for LS);
       - "H20/H31 NOT SEPARABLE" (his C-1 "a: no, si scrive NON SEPARABILE (Recommended)", after R0567's "H8/H9b NOT
         SEPARABLE") when NO LS/FS device has an addr record, at least one was abandoned at E6 after its retry (err
         step=E6 try=2 act=abandon, then gone reason=abandon), and the hub's own addr and hub records are present. THIS
         IS THE SIGNATURE, NAMED BEFORE THE SITTING: one cause among several the observation cannot separate - the VL805
         refusing the convention (H31), the VL805 not routing by the Route String (H20), the TT path (H23), or the TT
         parent fields (D10.5); every one of them fails SET_ADDRESS through the TT the same way, and neither cc 17 nor cc
         4 tells them apart (REV C-1). T2 then FAILS ("fewer than three"). H20's row prints the same words;
       - INFO "mixed" otherwise, each LS/FS device listed with its outcome (addressed, abandoned at E<n>, or detached).
       Rests on H18.
   > [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] (A2, its
   > "Annotates" line) H30 and H31 read CONFIRMED at S2, 2026-11-25
   > (releases/R0568_USB_Enumeration/docs/gate4/s2_reader_output.txt); R-USB-LSFS-SPEED stays OPEN (a convention confirmed on
   > one board). The text above is not removed.

A1.7 The class (i) items of IMP (each a dated note at placement, or a mechanical change of the spec in SPEC5):
   I-1  B1-B4 follow P2 SPEC5's S0-S5 (89A1.1-A1.5), not revision 4 (ADR-0090's citation form "P2 SPEC <n> ... revision
        4", :104-105, gains a dated note): S0 reads SW_INIT_1 alone; S1's release guarded by its readback (pcie_rpi4_reset's
        released) - a stuck bit 1 is a new FAIL "B1 reason=bridge reset", start = 2, nothing disabled (no notify); S1r's
        seven reads after the release, INFO; S5's comparison on the Command half. 89A1.2's rule binds P3 (R-USBP-RCRESET:
        "P3's driver inherits the rule"). THE SESSION'S CHOICE (A1-vii): core 0's boot lines do not carry the probe's
        isr_a samples (89A1.7 is the probe's SError instrument; ADR-0090 never had it); IF HE WANTS THEM, each boot rc
        line gains isr_a=<b> read from ISR_EL1 on core 0, as the probe's.
   I-2  The boot rc keys are P2 SPEC5's (A1.5).
   I-3  H7 (89A1.5): nothing of R0568 changes; it rests on RESULT PASS.
   I-4  H15 as 89A1.6 corrects it. Notes at placement: the P2 table's H15 row (:936) reads "after Run, without a port
        reset, port 1 reports the internal hub's connection: CCS 1, PED 0, PR 0, PLS 7, PP 1 (89A1.6); P3 resets the port
        before it reads the speed (E2)"; D9.1 (:559) "high speed after P3's port reset". T-ENUM's fake gives port 1
        0x400202E1 after Run with one type-34 event (S1b L22, L19).
   I-5  PPC 1, PP 1 on port 1 at S1b: W12's PP write is not taken on this board; both branches stay host-tested (N7). Note
        on the P2 table's last row (:938).
   I-6  The stacked case does not arise: S1 FAILED, the corrective was R0567 itself returned to Gate 1 (89A1), S1b sat and
        PASSED, and R0567 froze before P3 is built - D15.4's case "FAILED and a corrective release sat before P3 is
        built". D15.3's second paragraph and D15.5 do not apply to R0568's sitting; S2 is one boot of its own. Notes at
        D15.3 and D15.5; spec 14.0 and the sitting plan revised (SPEC5 A33; docs/gate3/sitting_plan_a1.txt). A note also
        at spec 8 V's C1 row ("H12.PSIC=0", usb_host.md:700): not applied, V being the stacked case's; A1.3 replaces the
        part (REV N-6).
   I-7  ADR-0089 A1 added an H18 beside ADR-0090's H18: in this ADR P2's is [P2:H18], P3's bare; read_s2.py's V reads
        read_s1.py's H1-H16 rows only. A note at the hypothesis register.
   I-8  The shipped image is kernel8-r0569-shipped.img (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a),
        not kernel8-r0565-shipped.img: a note at D16.1 (:885). build_identity_r0568.sh's F = build_shipped_r0569.sh's
        recipe (F name r0569-f), and F cmp-equals the delivered file too.
   I-9  The sitting plan's rollback is kernel8-r0569-shipped (applied 95ef10d5).
   I-10 AT-3's rule-L pin is unmoved at the merged base (BASE_COMMIT 836a7801, BASE_IMG 8d83b210, BASE_ELF cf3d89b7).
   I-11..I-13 [P2:H11], [P2:H9a] w50-is-version, [P2:H13] stand (IMP §4); the TT quirk (D7.6) is not selected on this
        board's firmware (w50 0x000138c0), and N8 still proves it on the host.
   I-14 R-USBP-RCRESET: its trigger ("P3's Gate 0") preceded 89A1; P3 inherits the rule by I-1; no source found; OPEN.
   I-15 The S2 image is built into /home/francesco/aminds-build/r0568-images/kernel8-r0568-s2-usbhost/ (the coordinator
        delivers it), not spec 14.7's /home/francesco/aminds-target-images/ (SPEC5 A35).
   I-16 Spec 14.1's re-read of every cited line at the base stands as Gate 3's first act after this amendment.
   AT-12 (IMP §4, carried): every [P2:Hn] stands against S1b but [P2:H12]'s part "PSIC = 0", which A1.3 replaces; the
   P2 table's H12 row gains a note: "S1b: PSIC = 1; A1.3".


ALTERNATIVES CONSIDERED (Manifest §7.5)
---------------------------------------

- X-1/X-2 (b), keep D13.7 (b) and B7 as ratified, the risk recorded: refused by his "a: sì, come in R0567".
- X-3 (b), drop W5's check and use Table 7-13's defaults without reading the PSIs: p.481 forbids implied mappings with
  PSIC != 0; and the one observation still missing, the PSI dword itself, would not be taken. Rejected (INV, (b)).
- X-3 (c), a probe boot to read the PSI dwords first: by the p.482-483 note the dword defines only PSIV 3, so it cannot
  answer the LS/FS question; one more sitting against "dobbiamo ridurre al minimo e all'essenziale i run sulla board".
  Refused by his X-3 a; S2 logs the dword under (a).
- B-2 (b), ground the convention on xHCI alone (Appendix I.4.8 and Table 7-13), the lineage sentence removed: refused by
  his B-2 a; the pre-1.2 text is cited beside the lineage instead.
- C-4 (b), use the convention even when a PSI defines PSIV 1 or 2: refused by his C-4 a.
- N-9 (a), DEAD "psic" whenever 10h holds no HS PSI, the 14h dword shown only: his first answer, REPLACED at the
  ratification by his N-9 "b: tollerare 14h (Recommended)" (the earlier option (b)'s stated cost was the question's
  defect, C-6 of the mechanical check). Its cost, stated in the revisited question: in that case S2 reads nothing of
  the enumeration and another boot is needed.
- C-1 (b), a separator for H31 (a BSR = 1 retry at E6): refused by his C-1 a; whether it would separate the causes was
  unproven (REV C-1).
- A general PSI mapping (LS and FS from PSI dwords when a controller defines them): not built (A1.3.3 (iii)).
- DEAD "psic" on a root-port speed mismatch (A1.3.4): the stricter form; offered to him as the variant.
- A deliberate LS/FS speed probe (try 2 then 3 on failure): it would change the device's address sequence on a refusal
  and complicate E6's one retry for a value S2 reads anyway. Rejected; the refutation is read, not worked around.


WHAT DOES NOT CHANGE
--------------------

D1-D9, D11, D12, D14, D16 (but D16.1's note); D3.1-D3.5 except B6's flag and cmd= token and B7's pre-sizing write; D7
except W5's PSI read; D10 except D10.4; D13 except D13.7 (b)'s boundary; D15 except the notes of I-6; U1-U12 and their
check; the option and its refusals; the memory map and the DMA block; core 0's per-line work (no line function gains a
call: the PSI read is core 3's, the flag and the writes are usb_boot_run's at initialisation); every default image (D2.3);
the S2 sitting's single boot and its devices; the Manifest and the Roadmap; ADR-0089 and its A1 (carried, not amended).


RATIFIED TEXT THAT CHANGES (dated notes placed in docs/adr/0090-*.md at R0568's Gate 3, after ratification, with ADR-0090's
own text; line numbers are adr_0090_draft.md's at 48c9159a)
----------------------------------------------------------------------------------------------------------------------

| where | ratified text | change |
| status | "PROPOSED, revision 4" (as placed: RATIFIED 2026-11-23) | a dated note: "Amendment A1 RATIFIED <date> (<his words>)", text at <commit> |
| citation forms :104-105 | "P2 SPEC <n> = ... revision 4" | note: "for B1-B4, revision 5 (A1.7 I-1)" |
| D3.1 :238-247 | the notify; "BAR0 placed ...; the VL805's Command register memory space and bus master on" | note: "the notify-sent flag before the first usb0_prop (A1.1); cmd= on the notify line (A1.2); Command 0 before BAR0 is sized, cmd0= (A1.2)" |
| D7.1 :443-453 | "the Supported Protocol capabilities walked ... for the USB 2 ports' range and Protocol Slot Type [P2:H12]" | note: "and, with PSIC != 0, the USB 2 capability's PSI dwords read and logged, A1.3" |
| D9.1 :559 | "The internal hub [P2:H15; H18]: on the first USB 2 root port, high speed." | note: "high speed after P3's port reset (89A1.6; A1.7 I-4)" |
| D10.4 :631-634 | "the IDs 1 FS, 2 LS, 3 HS when the USB 2 protocol's PSIC = 0 ... [P2:H12: if S1 shows PSIC != 0 ... Gate 3 maps the speeds from S1's PSI values ...]" | REPLACED by A1.3.6's text |
| D13.7 (b) :771 | "on start = 2 after B7's Command write" | "on start = 2 after the notify was sent (A1.1)" |
| D13.7 lead :766-768 | "which ADR-0089 D8.4 requires 'ALWAYS once S8 has written it'" | note: "as amended by 89A1.11 (a.1): on every FAIL after the first notify was sent" |
| D15.3, D15.5 :834-878 | the stacked case | note: "did not arise at R0568 (A1.7 I-6)" |
| D16.1 :885 | "the shipped image (kernel8-r0565-shipped.img)" | note: "kernel8-r0569-shipped.img since R0569's freeze (A1.7 I-8)" |
| hypothesis register :910-922 | H18-H29 | gains H30, H31 (A1.6); a note: "ADR-0089 A1's H18 is [P2:H18] here (I-7)" |
| P2 table H12 :934 | "PSIC = 0 used ... a PSIC != 0 adds S1's PSI mapping (D10.4)" | note: "S1b: PSIC = 1, the PSI dwords unread; A1.3" |
| P2 table H15 :936 | "the internal hub on port 1 at high speed after Run" | A1.7 I-4's text |
| P2 table last row :938 | "S1's PORTSC after Run (PP, HCCPARAMS1.PPC)" | note: "S1b: PPC 1, PP 1 (A1.7 I-5)" |
| conventions table | - | new rows: the notify flag (A1.1); the pre-sizing write and the bar0 line (A1.2); the PSI bound and witness (A1.3.2); the 480 Mb/s requirement and its guards (A1.3.3); the root-port speed check (A1.3.4); FS 1 / LS 2 and HS behind a hub under PSIC != 0 (A1.3.5); the addr record (A1.5) |
| Amends row 9a :1034 | "the configuration half on core 0 on DEAD, start 2, ..." | "... start 2 after the notify (A1.1) ..." |
| Amends row 12 :1037 | ADR-0088 S1 and its Register (annotation) | a new row 12a: "ADR-0088 Addendum A2 (88A2): one S2 subject added, for A1.3.5" |
| Register :1052 | R-USB-PSIC open | CLOSED by A1.3; R-USB-LSFS-SPEED and R-USB-XHCI-ERRATA new (below) |
| spec (usb_host.md revision 4 -> 5) | - | SPEC5 (specs/usb_host_rev5_delta.txt), applied after ratification |
| AT-1, AT-4 | - | AT-1b (A1 and 88A2 ratified after a blind Gate 2, before any code); AT-4 read by A1.4 (the den scan only) |


AMENDS / ANNOTATES
------------------

Amends ADR-0090: D10.4 (A1.3.6); D13.7 (b) (A1.1); the S2 log grammar of spec 7 (A1.5); AT-4's reading for the den scan
  (A1.4); the hypothesis register (H30, H31); the conventions table; the Register (R-USB-PSIC closed, two rows new).
Annotates ADR-0090: D3.1, D7.1, D9.1, D15.3, D15.5, D16.1, the citation forms, the P2 table's H12, H15 and PORTSC rows,
  Amends rows 9a and 12a (the dated notes above).
Amends ADR-0088: by its Addendum A2 (docs/adr_0088_a2_draft.txt), a separate text ratified with this amendment: one S2
  subject added (the Slot Context Speed a driver writes for an LS/FS device behind a HS hub), at the existing pins and
  S2's terms (REV B-2; his B-2 a).
Annotates ADR-0089: D8.4 as amended by A1.11 (a.1) and (a.2) - "carried to the USB-host image by ADR-0090 A1.1, A1.2";
  R-USBP-RCRESET - "inherited by R0568's B1 (ADR-0090 A1.7 I-1)".
Not amended: ADR-0089 and its A1; ADR-0074, ADR-0075, ADR-0079, ADR-0081, ADR-0084 beyond ADR-0090's own Amends rows; the
  Manifest; the Roadmap.


REGISTER (rows this amendment opens, changes or closes)
-------------------------------------------------------

| row | class | owner | trigger |
| R-USB-PSIC | CLOSED at A1's ratification: S1b read PSIC = 1; the mapping is A1.3 (the PSI read and logged, HS from it, LS/FS by the convention) | - | - |
| R-USB-LSFS-SPEED (new) | the Slot Context Speed 1 (FS) and 2 (LS) for devices behind the integrated hub under PSIC != 0 is a [CONV] grounded on the pre-1.2 text and the lineage (88A2); xHCI 1.2c does not define it (A1.3.5); H31 reads it at S2 | P3 (S2), then P4 | S2's H31: "H20/H31 NOT SEPARABLE" -> a corrective release whose first step separates the causes (his decision then); "mixed" -> read before P4's Gate 0; CONFIRMED -> the row stays open as a convention confirmed on one board, closed by a primary source if one is found |
| R-USB-XHCI-ERRATA (new) | no xHCI errata document is held and none has been searched for (INV, Sources); one may settle the PSI offset (p.480-483) or the LS/FS Speed under PSIC != 0 | the milestone | H30 REFUTED or H31 NOT SEPARABLE at S2, or any later release that rests on either |
| R-USBP-RCRESET | annotated (A1.7 I-14): inherited by B1; OPEN | P3 | as recorded |
| F-1 (carried, not R0568's) | tests/check_den_worker.sh W9-4 fails on the shipped F ELF; AT-4 read by A1.4 for the den scan | as R0567 carried it | as recorded |
| H30, H31 | hypothesis -> observation | S2 | S2's reading |


CONSEQUENCES
------------

- No boot is added: S2 stays one boot; it also reads the PSI dword (H30) and the LS/FS convention (H31), with their
  signatures written in the sheet before the sitting; the H31 signature names a cause it cannot separate from three others.
- Core 0's initialisation gains one configuration write and readback (B7's pre-sizing), one configuration read (the
  notify's cmd=), three boot lines and two tokens; on a FAIL after the notify, one more configuration write. Nothing per
  line.
- Core 3's start gains at most PSIC + 1 MMIO reads of the capability space (2 on this board) and one record; each device
  one addr record.
- The host proof grows: T-BOOT's disable scenarios on the notify boundary (the two-unrecognised-forms case included), the
  pre-sizing violation and the bar0 line on B7's FAILs, T-ENUM's PSI scenarios (N33 (a)-(o), each with fixed literals), the root-port speed check
  (N34), the convention's fake model (N35), T-ENC-U's PSI decoder, T-READ2's signatures and N2's CONFIRMED case, and the
  mutants K55-K76 (SPEC5 B7).
- If S2 reads "H20/H31 NOT SEPARABLE", that is the board's answer, not a P3 bug to be guessed around: a corrective release
  that separates the causes first, with a source if one is found (R-USB-XHCI-ERRATA), his to decide.


QUESTIONS FOR FRANCESCO (docs/gate3/ratifica_a1.txt, in Italian)
---------------------------------------------------------------

1. Ratify ADR-0090 Amendment A1 as written (A1.1-A1.7), with the spec's revision 5 (specs/usb_host_rev5_delta.txt), the
   revised S2 sheet and ADR-0088 Addendum A2 (docs/adr_0088_a2_draft.txt), and with the session's choices (A1-i)-(A1-vii)
   as they stand, or name those he changes; each says above what changes if he does.
Nothing else is open: X-1, X-2, X-3, F-1, B-2, C-1, C-4 and N-9 are his answers; the choices (A1-i)-(A1-vii) are inside
them.


REVISION LOG
------------

- RATIFIED 2026-11-24 (draft 3 at 1aeed184), then ONE DATED CHANGE, his N-9 "b: tollerare 14h (Recommended)": A1.3.2's
  dated change, the psi record's at= and the note psi14 (A1.5), H30's two signatures (A1.6), Alternatives; the spec delta
  A7, A18, A20, A23, A30 (N33 (a), (b), (c), (k)-(m)), B6 (l), B7 (K71-K74); the S2 sheet and his sheet. N-8 of the mechanical
  check: the delta's B5 states w50_pre. SECOND DATED CHANGE (the N-9 change's mechanical check, C-7 fix (a), C-8,
  N-9, N-10; his "a: confermo le due letture (Recommended)"): A1.3.2 (a)-(c) rewritten (the 14h reading tried whenever
  10h holds no symmetric 480 Mb/s dword, the guards judging only the reading used; the "DEAD at once" reading
  withdrawn), the psi record's wording (N-10); the delta's A7, A18, N33 (n), (o), K75, K76; the sheets' trigger.
- Draft 3 (2026-11-24, after the narrow blind Gate 2 attempt 2, BLOCKED on B-3, fixed at 80c8f687; docs/gate3/
  a1_blind_review_2.md, dispositions in docs/gate3/a1_response_2.md): B-3 the status's verbatim claim; C-1 the p.597
  grades (Context 4, A1.3.5); N-1 the Consequences' N33 range; N-4 "in the parts read"; N-5 A1.3.3's accepted cost; N-7
  the 10h basis regraded (Context 4, A1.3.2, A1.3.6); C-2 in 88A2; C-3, C-5, N-1, N-6 in the delta; C-4, N-2, N-3 in the
  sheets.
- Draft 2 (2026-11-24, after the blind Gate 2 attempt 1, BLOCKED; docs/gate3/a1_blind_review_1.md, dispositions in
  docs/gate3/a1_response_1.md): B-1 his answers cited (status); B-2 88A2, the grounds of A1.3.5, Context 5, H30's
  witness, Amends; C-1 NOT SEPARABLE (A1.6, Register); C-2 the addr record (A1.5, A1.6); C-3 in the sheet; C-4 A1.3.3
  (ii); C-5 A1.4; C-6 A1.1; C-7 A1.1, A1.2; N-1, N-2 Context 4, A1.3.2; N-3 Context 5; N-4, N-9 A1.3.2, A1.3.5; N-5
  A1.1; N-6 A1.7 I-6; N-7 A1.3.2; N-8, N-12 in the delta; N-10, N-11 in his sheet.
- Draft 1 (2026-11-24): from docs/gate3/a1_impact.md (X-1..X-3, I-1..I-16, F-1), his answers (docs/gate3/
  risposte_a1_impact.md; X-3 "a: convenzione dichiarata (Recommended)") and docs/gate3/x3_psic_investigation.md.


AMENDMENT A2 (R0568) - after sitting S2: two enumeration rules (a connection change on a live child whose port is no
longer enabled is a detach then an attach; behind a TT a STALL on the report descriptor waits for the disconnect); every HID
interface armed up to four; two diagnostic records; the wireless receiver; FS periodic delivery through the TT left open
by S2 and read at S2b; sitting S2b
===================================================================================================================

Status: RATIFIED by Francesco 2026-11-25, his answers as received (docs/gate4/risposte_s2.md, "The ratification of
  ADR-0090 Amendment A2"): to "Domanda 1. Ratifichi l'emendamento A2 dell'ADR-0090 (bozza 3), con le scelte della
  sessione come sono?" "a: ratifico (Recommended)"; to Domanda 2 (A2-vi, SET_PROTOCOL in P3) "a: no, niente richiesta
  in P3 (Recommended)"; to Domanda 3 (A2-v, his keyboard statement and T3) "c: T3 sempre sui tre (Recommended)". The
  text ratified is draft 3 at e8ff0e39 (two path-only renames of its references at 3ea36988), together with the spec's
  revision 6 (specs/usb_host_rev6_delta.txt) and the S2b sheet (docs/gate4/sitting_plan_s2b.txt). Both open points
  were answered with the option the text is written with, so no clause below changes: A2.5's (c) and A2.6's (a) stand;
  the delta's A25 (SET_PROTOCOL, N50, K101) is not applied. Placed here at R0568's Gate 3, 2026-11-25, from
  releases/R0568_USB_Enumeration/docs/adr_0090_a2_draft.txt, unchanged below this paragraph but for this status.
Before it: Status: PROPOSED, draft 3 (2026-11-25), texts only, no code. Draft 1 (ee453a7f, with 079af466's dated correction) was
  BLOCKED by its blind Gate 2, attempt 1 (docs/gate4/a2_blind_review_1.md, c417f4fa); every finding is disposed by id in
  docs/gate4/a2_response_1.md and applied in draft 2 (0d5abbd3). The narrow attempt 2 (docs/gate4/a2_blind_review_2.md,
  d6ac8d6f) read draft 2 PASS WITH CONDITIONS; its C-1..C-5 and N-1..N-8 are disposed in docs/gate4/a2_response_2.md
  and applied here. Next: Francesco's ratification
  (docs/gate4/ratifica_a2.txt, in Italian), BEFORE ANY CODE (ADR-0090's own rule; Manifest §6.3). Placed, once ratified,
  at the end of docs/adr/0090-*.md as the section "AMENDMENT A2", below Amendment A1 (A1's form).
  Companions: specs/usb_host_rev6_delta.txt (the spec's revision 6 as a delta, "SPEC6 Bn" below); docs/gate4/
  sitting_plan_s2b.txt (the S2b sheet); docs/gate4/ratifica_a2.txt (his sheet).
  - What is his already (premises, not reopened): ADR-0090 RATIFIED 2026-11-23 and its Amendment A1 RATIFIED 2026-11-24
    (with the dated corrections of G3-F1 a and G3-F3 a); ADR-0088 with Addenda A1 and A2. His answers after S2, as received
    (docs/gate4/risposte_s2.md, the questions and options verbatim there): to "La tastiera ... è con filo o con un
    ricevitore senza fili?" "senza fili (ricevitore)"; to "Come correggiamo R0568?" "a: torna al Gate 1 (Recommended)" -
    whose option text names this amendment's content: "le due regole del joystick, l'attivazione della terza interfaccia
    HID e due righe di log in più per capire la tastiera ... un solo avvio S2b con gli stessi tre dispositivi".
  - What the session chose inside those answers, each marked THE SESSION'S CHOICE where it stands, ratified with this
    amendment and changeable by him (the text says what changes): (A2-i) the bound of four HID interfaces and its 512-byte
    report areas (A2.3); (A2-ii) the parent-port read on cc 36 / cc 4 NOT taken (A2.2); (A2-iii) the epst snapshots' times
    (A2.4); (A2-iv) rule 2 only behind a TT (A2.1); (A2-vii) a late drop's VID:PID put on the dropped list (A2.1, the
    re-enumeration bound).
  - Put to him as genuinely open, neutrally, with no option recommended: (A2-v) what his keyboard statement does to T3
    (A2.5; his sheet's question 3; this text is written with option (c), T3 unchanged, because that leaves D15's ratified
    T3 as it is - the reason for writing it so, not a recommendation); (A2-vi) a HID class request (A2.6; his sheet's
    question 2; this text is written without one, for the same reason: no new request in the path S2b reads).
  - Not open, not this amendment's: Gate 3 finding G3-F5 (M9 (e)'s exception list, docs/gate3_record.md section 4) was
    answered by his "a: sì, si aggiunge alla lista (Recommended)" (2026-11-25, recorded verbatim at f5c3d5d5 in
    docs/gate3/risposte_a1_impact.md): M9 (e)'s list gains usb0_after_status and clause (f) applies to it; nothing in the
    image changes (spec 10.3 carries it as confirmed). [DATED CORRECTION, 2026-11-25, draft 1: this item said G3-F5 was
    carried open and put to him again as the sheet's question 2; he had already answered it. Fixed, not worked around.]
Date: 2026-11-25.
Release: R0568 (P3 of Native USB Input), returned to Gate 1 after S2 (verdict FAIL (T3, T5)), as R0567 returned with ADR-0089
  A1 after S1.
Form: an amendment of ADR-0090 in A1's shape: a ratified decision corrected by facts a sitting established. Not a new ADR:
  the subjects (enumeration D8, the hub D9, interrupt endpoints D11, hot-plug D12, reporting D14, the sitting D15) are
  ADR-0090's. No source admission is needed: every new rule rests on USB 2.0, xHCI 1.2c and HID 1.11, admitted by ADR-0088
  S1 (ADR-0088:40-42; HID 1.11 for "the boot keyboard (Appendix F), the class requests"), and on S2's observations; the
  one secondary witness (N-11's) is Linux's VL805 quirk list, admitted by ADR-0088 S2 for "VL805 quirks".
Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent at the coordinator's request;
  drafting an amendment is Gate 1 work: a recorded deviation (CONCURRENT_RELEASE_PROTOCOL.md rule 14). The investigation
  ran on Fable 5.2 (gate-deep-investigation), docs/gate4/s2_investigation.md ("INV" below).

Citation forms are ADR-0090's. "S2" = docs/gate4/s2_record.md, s2_usbh_records.txt (the [USBH] records, "#n" their sequence
numbers) and s2_reader_output.txt; the capture logs/r0568_s2_usbhost.log, sha256 c264a478...3885, 149,677 bytes. "INV" =
docs/gate4/s2_investigation.md (its sections). Line numbers of the code are at the code commit aed77d0c (src/ = 386c38fa's).
USB 2.0 = the usb.org package's usb_20.txt, PDF PAGES (ADR-0090:117-118: the printed folio = the PDF page minus 28); INV
cites some USB 2.0 pages by folio, and they are converted here [DATED CORRECTION, 2026-11-25, draft 2, review B-1: draft 1
said "PDF pages, as INV cites them" and then cited folios; every USB 2.0 page below is now a PDF page. Fixed, not worked
around.]. xHCI = Intel 868295 rev 1.2c, document pages (= the PDF page for this file). HID 1.11 = spectxt/hid1_11.pdf.txt
(the held PDF, 206272da...), PDF pages.
Grades as ADR-0090's: [OBS] observed at S2 on the board; [PRIMARY] a primary text; [INF] inferred; [HYP] a hypothesis;
[CONV] a convention of this project.


CONTEXT
-------

What S2 established (one boot, 2026-11-25; every row of read_s2.py with its values in s2_reader_output.txt):
- [OBS] PASSED: core 0's boot B1-B8 as R0567 revision 5 orders it; the worker on core 3 at st=run to t = 545 s (13,184 polls
  per Amiga second, stack 512 bytes, no DEAD, no fault); the PSI dword at 10h, 0x01E00023 (H30 CONFIRMED); the internal hub
  2109:3431 at HS, 4 ports, wHubCharacteristics 0x00E0, TTT 3, its status endpoint completing (H18, H21 CONFIRMED); the three
  devices addressed under the LS/FS convention - the mouse 046d:c05a LS sctx 2 on hub port 1, the receiver 3151:4011 FS
  sctx 1 on hub port 3, the joystick 0079:181C FS sctx 1 on hub port 4 (H31, H20, H24-H26, H28, H29 CONFIRMED); control
  transfers to both FS devices through the TT (#21-#23, #29); the LS mouse's 2,444 interrupt reports through the TT (LS,
  bInterval 10, Interval 6); the joystick's unplug at t = 86,776 ms and its re-enumeration after the replug; rule L on
  Spooky Town in all 109 windows; his "demo come sempre".
- [OBS] FAILED, T3: the receiver and the joystick delivered no interrupt report. The receiver: two interfaces armed, if0
  3/1/1 (ep 0x81, mps 8, bInterval 1, Interval 3) and if1 3/0/0 (ep 0x82, mps 16, bInterval 1, Interval 3), both ce=1; a
  third HID interface not armed (#20 note if3 n=3); no err record, late 0, no port event on port 3, for 545 s. The
  joystick: rd=stall at its report-descriptor request (#28, t = 1,021), then cc 36 (Split Transaction Error) four times on
  its interrupt IN, three resets and a disarm (#31-#34, t = 1,047-1,111), then at t = 1,258 a port record on hub port 4
  st=0x0101 ch=0x0001 - connected, NOT enabled, C_PORT_CONNECTION alone (#35) - and nothing after it until his unplug.
- [OBS] FAILED, T5: after the replug the joystick repeats the same sequence exactly (#39-#48: rd=stall, four cc 36, a
  connected-not-enabled change at t = 90,360).
- [OBS] H22 REFUTED as information (the devices on hub ports 1, 3, 4, and the replug on port 4, not the plan's reading;
  which socket he used for the replug is not recorded - the plan asked the lower blue: N-5); H23 REFUTED (counts mouse 2,444,
  receiver 0, joystick 0).
- [OBS, his answer] The keyboard is "senza fili (ricevitore)": the device on hub port 3 is a receiver, not the keyboard.
  Whether the keyboard itself was switched on, paired and used during S2 was NOT observed. [DATED CORRECTION, 2026-11-25,
  draft 2, review N-1: draft 1 said "a 2.4 GHz receiver"; his answer does not say so. Dropped.]
- [INF, arithmetic] The receiver's configuration descriptor is 84 bytes (#23) = 9 + 3 x (9 + 9 + 7): three interfaces,
  each with one HID descriptor and one endpoint (review N-2).

What the investigation read (INV; nothing built), with this amendment's grades:
- [PRIMARY + OBS] Every Slot and Endpoint Context field of the FS and LS devices conforms to xHCI 1.2c (INV 1, a table of
  eight fields); control transfers to both FS devices succeed through the TT. Not an FS/TT programming fault of the
  contexts. (Comparing the fields with Linux's generic code is outside ADR-0088 S2's subjects: it would need his ruling, if
  wanted; INV section 1, review N-9.)
- [OBS + PRIMARY] At #35 the joystick's hub port reads PORT_CONNECTION 1, PORT_ENABLE 0 and C_PORT_CONNECTION 1 alone.
  C_PORT_CONNECTION "is set when the PORT_CONNECTION bit changes because of an attach or detach detect event" (USB 2.0
  §11.24.2.7.2.1, PDF p.459); PORT_ENABLE "may be set only as a result of a SetPortFeature(PORT_RESET) request" and is
  cleared by, among others, "Disconnect detection" (§11.24.2.7.1.2, PDF p.456); C_PORT_ENABLE, set on a Port Error
  (§11.24.2.7.2.2, PDF p.459), was not set. So a detach was detected on the port after its reset, and the port reads
  connected again: a detach and an attach FOLDED INTO ONE STATUS PERIOD of the hub (its Interval 11, 256 ms) [INF from
  PRIMARY + OBS].
- [INF] WHEN the joystick left, and why, is inferred, not observed (review B-3, the coordinator's note): behind a TT a
  control transaction's three errors are reflected "as a stall status result" (§11.17.1, PDF p.392) [PRIMARY for the
  form], so the report-descriptor request the departing device never answered can come back as a STALL (#28) [INF]; this
  matches the Competition Pro's known drop at that request on the Pico (src/hal/usbhid/am_pad_quirk.h:5-7, U7) [REPO, on
  another host]. A weaker alternative cause, recorded: the drop provoked by ClearFeature(ENDPOINT_HALT) [INF].
- [PRIMARY for the code, INF for the cause] cc 36 on the joystick's interrupt IN is a Split Transaction Error (xHCI Table
  6-90, p.469; §4.14.3.1, p.244); in Interrupt IN sequencing the TT saves "trans_err" and returns an ERR handshake for a
  failed full-/low-speed transaction (USB 2.0 §11.20.4, PDF p.421) [PRIMARY]; that the xHC reports such an ERR as cc 36
  [INF]. Its cause at S2 - the device absent from its address, OR an FS periodic fault - is NOT established (below).
  [DATED CORRECTION, 2026-11-25, draft 2, review B-1: draft 1 cited §11.20.4 for "as a stall status result", which is
  §11.17.1's; §11.20.4 is moved here. Fixed, not worked around.]
- [OBS + code] The worker's port-change path takes a connection change that reads connected as an attach only: on a port
  whose child is still live it starts the debounce (usb_enum.c:310-314), and the debounce's end enumerates only a port with
  no child (usb_hub.c:133; usb_enum.c:288 for a root port), so the re-attached device was never enumerated and the dead
  child never removed.
- [OBS + PRIMARY] FS PERIODIC DELIVERY THROUGH THE TT IS NOT SHOWN BY S2, AND INV 3's CANDIDATE (c) IS NOT EXCLUDED
  (review B-3; the coordinator's note). [DATED CORRECTION, 2026-11-25, draft 2: draft 1 said (c) "is explained without"
  and graded the receiver's silence as the NAK of an idle or unpaired keyboard. Fixed, not worked around.] The facts:
  - no FS interrupt pipe delivered at S2: the joystick's gave cc 36 four times, the receiver's two gave nothing for 545 s;
    the one periodic pipe that delivered through the TT is the LS mouse's [OBS];
  - the receiver's if0 is 3/1/1, a boot keyboard (#24). HID 1.11 Appendix F.3 (PDF p.84), which opens "In order to be a USB Boot Keyboard, a keyboard should meet the
    following requirements" (review attempt 2 N-5): "The Boot Keyboard shall send
    data reports when the interrupt in pipe is polled, even when there are no new key events. The Set_Idle request shall
    override this behavior"; and §7.2.4 (PDF p.63): "The recommended default idle rate (rate when the device is
    initialized) is 500 milliseconds for keyboards" [PRIMARY]. P3 sends no Set_Idle (A2.6). So a conforming boot
    keyboard interface answers polls with reports whatever its keys - and, the receiver being the USB device, whatever the
    state of the keyboard it serves [INF from PRIMARY]. 545 s of silence on if0 is therefore evidence AGAINST the polls
    reaching it [INF], unless the receiver does not conform to F.3 [HYP];
  - HID 1.11 §7.2.4's Set_Idle text, "this request causes the endpoint to NAK any polls on an interrupt in endpoint while
    its current report remains unchanged" (PDF p.63), describes what Set_Idle causes; P3 sends none, so it does not
    explain the silence [PRIMARY]. [DATED CORRECTION, 2026-11-25, draft 2, review B-3: draft 1 quoted it at "PDF p.62"
    and concluded "an untouched keyboard NAKing is normal HID behaviour", contradicting F.3 and the ratified D11.4
    (ADR-0090:694-697, "a keyboard may report while untouched"). Fixed, not worked around.];
  - INV 3's candidates, regraded: (a) the keys travel on the third interface, never armed [HYP] - it does not explain if0's
    silence; (b) the receiver NAKs every IN - because it waits for a HID class request [HYP], or does not conform to F.3
    [HYP], or (draft 1's "a receiver whose keyboard is off or unpaired sends nothing") because its keyboard is off or
    unpaired [HYP, against F.3 for if0]; (c) an FS periodic fault on this controller and TT - TDs on FS interrupt
    endpoints behind the TT never completed, or completed with errors [HYP: no admitted source describes one; the review
    found none in Linux's VL805 quirk list either (INV section 1: XHCI_VLI_HUB_TT_QUIRK covers FS non-periodic endpoints
    only)] - which would explain BOTH FS devices' S2 at once, and the joystick's cc 36 with it.
  S2 cannot separate (b) from (c). S2b's signatures do (A2.7, H34 and H35).
- [OBS] What the host fake did not model (INV 4): an unanswered FS/LS control transfer behind a TT completing as STALL; a
  detach and an attach folded into one hub status change; cc 36 for an interrupt IN to an absent device; an FS receiver with
  three HID interfaces.


DECISIONS
---------

A2.1 THE TWO ENUMERATION RULES (INV 2's fix 1 and 2; his "a").
   RULE 1 (D12.3, D9 H9/H10, D8 E1): A CONNECTION CHANGE THAT READS CONNECTED, ON A PORT WITH A LIVE CHILD AND NO LONGER
   ENABLED, IS A DETACH FOLLOWED BY AN ATTACH. Precisely: when a hub port's C_PORT_CONNECTION, or a root port's CSC, is
   among the change bits read, the port reads connected (PORT_CONNECTION / CCS = 1) and NOT enabled (PORT_ENABLE / PED =
   0), and the port has a child slot, the worker (1) treats the child as detached - its removal queued as on a disconnect
   (D12.4, reason detach), and an enumeration in progress on that port aborted as on a disconnect (so the U7 wait of rule
   2 ends with rd=dropped) - then (2) treats the port as newly attached: connection 1 and the debounce of D8.2 started,
   the enumeration queued at its end once the child is gone (the mechanism below). Ground: C_PORT_CONNECTION "is set ...
   because of an attach or detach detect event" (USB 2.0 §11.24.2.7.2.1, PDF p.459) [PRIMARY]; PORT_ENABLE is set only by
   a reset and cleared by "Disconnect detection" (§11.24.2.7.1.2, PDF p.456) [PRIMARY]; on a root port PED "shall
   automatically be cleared to '0' by a disconnect event or other fault condition" (xHCI Table 5-27, p.372) [PRIMARY] and
   CSC is "Change in CCS" (Table 5-27, p.376) [PRIMARY]. So a change reading connected on a not-enabled port that held an
   enabled device is a detach and an attach [INF]. [DATED CORRECTION, 2026-11-25, draft 2, review C-1: draft 1 had no
   enable condition and graded this "[INF, necessary]"; the grade is [INF]. Fixed, not worked around.]
   - WITH THE PORT STILL ENABLED (PORT_ENABLE / PED = 1): the change cannot follow a disconnect since the port's last
     reset (above), so it is a change left from before that reset (HR_GPS, usb_hub.c:305-326, clears only C_PORT_RESET;
     review C-1): the change is cleared as H7 clears every C_ bit, a note what=cconn n=<port> is logged, the child is
     kept [INF from PRIMARY].
   - WITH NO CHILD: today's attach, unchanged.
   - A change bit not among those read (PEC, OCC, PRC, the C_ bits of D9 H7 other than C_PORT_CONNECTION) is not a
     connection change and rule 1 does not apply.
   - THE SITES (review C-1): the hub's change path (usb_hub.c:237, through usbh_port_change, usb_enum.c:304-326); the U7
     wait's port read, HB_W_CLR (usb_hub.c:464-475), which today calls usbh_port_change only for connected = 0 and gains
     the rule-1 case; the root ports' Port Status Change path (usb_xhci.c:745, :876).
   - THE ENUMERATION AFTER THE REMOVAL (review C-1): the debounce's end is one-shot (usb_enum.c:284-291, usb_hub.c:129-137),
     and a slot's free (usbh_ws_free, usb_enum.c:466-494) clears the port's child without queuing the port again. So: at
     the free of a slot WHOSE REMOVAL RULE 1 QUEUED (reason detach, set by rule 1), a port with connection 1, its debounce
     over, not queued and now without a child gets its J_ENUM queued (as the debounce's end would). Without it, a removal
     that runs after the 100 ms debounce (behind a J_ENUM that waits 1 s under U7, for instance) would leave the
     re-attached device never enumerated. ONLY RULE 1's REMOVAL (review attempt 2, C-1): an abandoned slot reaches the same
     port state - usbh_abandon -> usbh_enum_finish -> usbh_job_to_remove(ws, GONE_ABANDON) (usb_enum.c:520-555), the
     port's conn left 1 (:311, :316), queued cleared (:509) - and re-enumerating it at its free would abandon it again
     without end, against T6 and the ratified meaning of "abandoned" (the port left as it is until its next connection
     change); an abandon's, a parent's or a disconnect's removal therefore queues nothing (scenario N49, mutant K100).
     [DATED CORRECTION, 2026-11-25, draft 3, review attempt 2 C-1: draft 2 queued the J_ENUM at any slot's free. Fixed,
     not worked around.]
   - IDEMPOTENCE (review C-1): the guard at usb_enum.c:323 (no second J_REMOVE queued for a child) is extended to the
     running job: no J_REMOVE is queued for a child whose J_REMOVE is the job running.
   RULE 2 (D11.4, spec E15): BEHIND A TT, A STALL ON GET_DESCRIPTOR(HID REPORT) TAKES THE WAIT-FOR-DISCONNECT PATH. When the
   device is LS or FS behind a HS hub (its Slot Context's Parent Hub Slot ID != 0: the transaction went through a TT) and
   the report-descriptor request completes with STALL (cc 6, after 6.11's control-pipe reset, ClearTTBuffer included), the
   worker waits as it does today for a failed request: up to USBH_DROP_MS = 1 s from the request for a disconnect of the
   device - a disconnect, or by rule 1 a connection change on its port. If one comes: "rd=dropped cc=6", the VID:PID added
   to the dropped list (never asked again in that boot), the slot removed (reason detach), the port re-enumerated at its
   next attach without the request ("rd=skip"). If none comes by the bound: "rd=stall cc=6", the device kept (today's
   rule), the next interface asked. Ground: §11.17.1 (PDF p.392) "as a stall status result" [PRIMARY]: behind a TT a STALL
   is a form a departure can take, so it cannot be read as a Request Error alone; on a root-port device (no TT) a STALL is
   the device's answer to a request it does not support ("If an unsupported or invalid request is made to a USB device,
   the device responds by returning STALL in the Data or Status stage of the request", §9.4, PDF p.280; the Request Error,
   §9.2.7, PDF p.275) [PRIMARY], the wait not needed [INF]. [DATED CORRECTION, 2026-11-25, draft 2, review B-1: draft 1
   cited "§9.2.7, p.280"; p.280 is the PDF page of §9.4's sentence, §9.2.7 is on PDF p.275. Fixed, not worked around.]
   THE SESSION'S CHOICE (A2-iv): the TT condition; if he removes it, every device's report STALL waits 1 s (N41 then
   changes, K80 is dropped).
   > **[Amended by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.1; his D1 a, "a: mai la richiesta (Recommended)", 2026-11-26) Rule 2 gains the NAMED DEVICE paragraph of A4.1: the Speedlink Competition Pro Extra USB, VID:PID 0x0079:0x181C (the identity of am_pad_quirk.h, published to the worker by core 0 in the cell ptt), is NEVER asked for the report descriptor of any interface, at any enumeration of any boot, the first included; the HID record reads "rd=named"; the device is not added to the learned list; the named identity is consulted only when ptt carries its magic. The learned list, the late drop and the 1 s wait are UNCHANGED for every other device. The text above is not removed.
   > **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.4; Amends row D11 and A2.1 rule 2) Rule 2 is unchanged (the request, the learned list, the late drop, the 1 s wait and the NAMED DEVICE paragraph of A4.1); in an image built with AMINDS_USB_PAD the descriptor of a class 3/0/0 interface of a non-named device whose request completed is now also walked on core 3, once per interface; a device that leaves at the request is not helped (R-USB-PAD-IDENT). The text above is not removed.
   THE COST OF A GENUINE STALL BEHIND THE TT (review C-2): a device that STALLs the request and never disconnects costs 1 s
   per armed interface, up to 4 s per device (A2.3's bound), the job engine serialised meanwhile (one job at a time, D8):
   other ports' enumerations wait behind it [INF from D8].
   THE RE-ENUMERATION BOUND (review C-2; THE SESSION'S CHOICE (A2-vii)): a drop detected later than 1 s after the request
   (at S2 the folded change was read 237 ms after the STALL record, #28 -> #35, against a hub status Interval of 256 ms)
   would give rd=stall, the pipe armed, cc 36 and its resets, then a rule-1 removal and a re-enumeration that asks the
   request again - a cycle. So: a rule-1 detach of a device whose enumeration ended with rd=stall on some interface and
   whose pipes counted zero reports puts its VID:PID on the dropped list (the "late drop"), so the re-enumeration skips
   the request (rd=skip). Its cost: a device that genuinely STALLs and is later unplugged and replugged by hand within ONE
   hub status period (256 ms; a slower replug reads as a disconnect, H10, not rule 1, and puts nothing on the list) is
   re-enumerated without the request, which P3 only logs (length and sum, D11.4). [DATED CORRECTION, 2026-11-25, draft 3,
   review attempt 2 N-2: draft 2 said any replug by hand within the boot. Fixed, not worked around.] The alternative, a
   per-port limit on re-enumerations, offered inside (A2-vii): it needs a counter and a window to choose, for no case S2
   shows.

A2.2 THE PARENT-PORT READ ON cc 36 / cc 4 BEFORE THE RESET LOOP: NOT TAKEN (THE SESSION'S CHOICE (A2-ii); INV 2's fix 3,
   optional). The reason: (1) the two rules already end S2's joystick sequence if it is a departure: with rule 2 the
   departing joystick is never configured with its interrupt pipe armed (the wait follows the report request, before
   E16), and with rule 1 the folded re-attach removes the dead child, whose queued pipe reset is then dropped with the slot
   (usbh_job_purge, G3-F7); (2) the reset loop it would shorten is bounded (three resets, then disarm, within 10 s: D13.1)
   and harmless - a reset of a pipe whose device is gone fails and is counted; (3) under candidate (c) the parent port
   reads enabled with no change and the read would change nothing; (4) the read is a new hub class request on an error
   path (GetPortStatus to the parent while the hub's own status endpoint may report the same change), a new interleaving
   with D9 H7 to model, test and mutate, for a case no S2 observation needs; (5) S2b reads whether it is needed
   (R-USB-PIPE-PARENT below). If he chooses it: on an interrupt IN's cc 36 or cc 4 for a device behind a hub,
   GetPortStatus(parent port) first; a port showing C_PORT_CONNECTION or not enabled skips the reset (the hub's change path
   removes or re-enumerates), else the reset as today; spec 6.11, N39, two mutants.

A2.3 EVERY HID INTERFACE ARMED, UP TO FOUR (D11.2; INV 3 (a); his "l'attivazione della terza interfaccia HID").
   The first interrupt-IN endpoint of each of the first FOUR HID interfaces (class 3, alternate 0) of a device is armed,
   instead of the first two; a hub keeps its one status endpoint. A fifth or later HID interface is not armed and is
   logged (note what=ifmax n=<the HID interface count>, replacing note if3). THE SESSION'S CHOICE (A2-i): the bound 4 - the
   S2 receiver has three, two- and three-interface combination receivers are the common case [INF from S2 and the
   devices at hand], and 4 leaves one spare without a fifth ring page. At S2b all three of the receiver's interfaces are
   armed, so no ifx record is written for it; the if record of if2 carries its class triple, endpoint, mps and bInterval,
   which is what INV section 5 asked (review N-2).
   The ring budget changes (D6.1): per slot the EP0 ring, FOUR interrupt-IN rings (A, B, C, D; a hub uses A) and the buffer
   page, so EIGHT pages per slot instead of six: 5 + 8 x 8 + 128 = 197 pages, 806,912 bytes (was 181, 741,376) [INF,
   arithmetic], 64 KiB more .bss in the USB-host image only (the USB-host ELF's .bss 11,099,640 + 65,536 = 11,165,176 bytes,
   below check_rpi4_boot_image.sh's bound 11,963,248 at the code commit [INF, arithmetic]); still below 0xC000_0000 (D6.1's
   check). The buffer page keeps the control area [0, 2048) and splits [2048, 4096) into four 512-byte report areas (was
   two of 1,024), so an armed endpoint's Max Packet Size is capped at 512 (the TRB Length = Max Packet Size, D11.2): an
   interrupt-IN endpoint above 512 bytes is not armed and is logged (note what=mpsmax n=<its MPS>, and its ifx record) - FS
   and LS interrupt endpoints are at most 64 bytes ("64 bytes or less for full-speed", USB 2.0 §5.7.3, PDF p.76) [PRIMARY],
   so only a HS HID device with a large endpoint is affected, none of S2's; the case has its scenario (N46) and mutant
   (K94) (review N-7). Each ring stays one 128-TRB segment with its upper half zero (TRB_OVERFETCH, D7.6). Why pages, not
   smaller rings packed two to a page: the upper-half-zero rule of every ring page (spec 4.1) is the TRB_OVERFETCH model,
   and a page shared by two rings breaks it. The Input Context already holds 32 endpoint contexts; Context Entries = the
   largest DCI armed (spec E13), unchanged. U10's ranges (usbh_dma, usbh_state) contain the larger block; usbh_state grows
   by two pipe records per slot (its size stays a multiple of 128, _Static_assert'ed).

A2.4 TWO DIAGNOSTIC RECORDS (his "due righe di log in più per capire la tastiera"; INV 5).
   (1) "ifx": for every interface of alternate 0 of a non-hub device that is NOT armed - a non-HID class, a HID interface
       beyond the bound, an endpoint above 512 bytes, or no interrupt-IN endpoint - one record: slot, interface number,
       class triple, bNumEndpoints, and its first endpoint's address, bmAttributes, wMaxPacketSize and bInterval. The
       endpoint fields read "-" when bNumEndpoints is 0 or the endpoint address is 0 - never from mps = 0 or bInterval =
       0, both legal values (review N-3). With the armed interfaces' "if" records (unchanged), every interface's class
       triple and endpoint is logged. [CONV]
   (2) "epst": the Output Endpoint Context of every armed interrupt pipe, read by core 3 after usbh_hw_civac of the context
       (D6.2's rule for controller-written memory): its EP State (dword 0 bits 2:0, Table 6-8, p.413) [PRIMARY], with the
       ring's enqueue index, the pipe's completion count n since its arming and its last completion code, and the TR
       Dequeue Pointer's low dword (dword 2 & ~0xF, p.416) AS INFORMATION ONLY: as Output, the field "shall be undefined
       when the endpoint is not in the Halted or Stopped states" (Table 6-10, p.416) [PRIMARY], and EP State 1 (Running)
       also covers an endpoint waiting for a doorbell (Table 6-8, p.413) [PRIMARY]; Linux sets XHCI_EP_CTX_BROKEN_DCS for
       the VL805 ("xHC write-back of the DCS field in the hardware dequeue pointer is wrong"; rpi xhci-pci.c:468,
       xhci-ring.c:678-684, blobs 0757c969..., dee30221...) [HYP, admitted "VL805 quirks"] - the DCS bit is masked, and no
       reading rests on deq unless the state is 2 (Halted) or 3 (Stopped) (review B-2, N-11). [DATED CORRECTION,
       2026-11-25, draft 2, review B-2: draft 1 read "a TR Dequeue that does not move" as a pending TD; undefined while
       Running. Fixed, not worked around.] Written at core 3's own times 60 s, 120 s, ..., 600 s from its start (ten
       snapshots), every armed pipe of every slot each time (at most 8 x 4 = 32 records a snapshot) [CONV]. THE SESSION'S
       CHOICE (A2-iii): the times. They follow the S2b sheet's instruction to press keys after the demo starts (about a
       minute in) and again a minute later, and leave snapshots after both. The reading (A2.7, H35): a pipe with EP State 1,
       n = 0 in two successive snapshots, its enqueue index showing its one TD posted (enq one past the arming position, 1 for
       the fresh ring of an enumeration: the TRB written at arming, none since), and no err record for its slot, has had no TD completed: NOT SEPARABLE among a device NAKing every IN
       (xHCI §4.14.3.1, p.244, a NAKed IN retried in the next service interval) [PRIMARY for the controller's behaviour] and
       a TD never scheduled; a Halted state (2) or an Error state (4) shows a fault the err records may not have named; n
       > 0 names the interface that delivers. Core 3 only: no MMIO read (the context is DMA memory), no per-line cost on
       core 0 beyond the drain.
   THE DRAIN (review C-7): D14.3 drains at most 512 bytes and 16 records per status line (usb_boot.c:483-484, :1185). An
   epst line is about 73 bytes ("[USBH] epst t=60000 slot=2 dci=3 st=1 enq=1 n=0 cc=0 deq=0x00b7f010 #61", CR LF, in 7.2's
   order: review attempt 2 N-1) and 96 at
   most, so 5 to 7 fit a status line and the byte budget, not the record count, binds: a snapshot of 32 records takes 5 to
   7 status lines; S2b's six pipes (the hub's status endpoint, the mouse's one, the receiver's three, the joystick's one)
   take one, two at most [INF, arithmetic]. [DATED CORRECTION, 2026-11-25, draft 2, review C-7: draft 1 said 32 records
   drain "in two status lines". Fixed, not worked around.] The worst case against the 256-record ring (usb_cells.h:32):
   S2's whole tree enumeration wrote 30 records (#1-#30); for a full tree of 8 slots whose devices have at most 8
   interfaces each, at most 8 x (3 port/addr + 4 hid + 1 dev + 8 if/ifx + 2 notes) = 144 records, plus one snapshot's 32,
   is 176, and with the boot's global and hub records (psi, up, up2 and the hub's own port, addr, hub, dev and if
   records: 9 at S2, #1-#9; about 11 at most) about 187 < 256 even with nothing drained in between [INF, arithmetic;
   review attempt 2 N-8: draft 2 left them out]. Beyond it (a device with more interfaces), the
   ring's loss is counted (stat.lost; 7.2's lost line; G1 explains the gap): no record is lost unrecorded.

A2.5 THE WIRELESS RECEIVER (his answer).
   Fact [OBS, his answer]: the FS device 3151:4011 is a receiver; its keyboard's power, pairing and use during S2 are
   unobserved. Consequence, after review B-3: under HID 1.11 F.3 the receiver's boot-keyboard interface (if0) reports when
   polled whatever the keyboard does [INF from PRIMARY]; the keyboard's state can matter only to a receiver that does not
   conform (it NAKs until its keyboard sends) [HYP] and to the non-boot interfaces. So his statement does not decide T3 by
   itself; it decides how a zero count is read (review C-4). Therefore: (1) the S2b sheet asks him, BEFORE power-on, to
   switch the keyboard on and make sure it is paired with its receiver (a key that works on his PC with the same receiver
   is enough), and to press keys during the run; after the run he states "tastiera accesa, associata e usata: si/no" (one
   wording throughout: review C-4); (2) read_s2.py gains the REQUIRED input --kbd si|no, as --demo is (review N-8), and the
   row KBD INFO printing it; the reading of H35's zero counts uses it (A2.7).
   WHAT HIS STATEMENT DOES TO T3 (A2-v), PUT TO HIM NEUTRALLY (his sheet's question 3; review C-4):
   (a) with --kbd no, the keyboard's clauses of T3 (and H23) are NOT-REACHED and T3 is judged on the mouse and the joystick
       (draft 1's text). Consequence: T3 and AT-10 can PASS on two devices, and R0568 could freeze without the keyboard
       having delivered on the Pi; it changes ADR-0090 D15's T3 ("for each of the three devices") and moves the keyboard's
       part of the acceptance to P4's sitting.
   (b) with --kbd no, S2b is INVALID and repeated once, with the keyboard on, paired and used. Consequence: a possible
       second boot; D15's T3 unchanged.
   (c) T3 stays "for each of the three devices" whatever his statement; --kbd changes only how H35 reads a zero count.
       Consequence: with --kbd no and a silent receiver, S2b FAILS on T3 and a further boot follows the correction; D15's
       T3 unchanged.
   THIS TEXT IS WRITTEN WITH (c), because it leaves D15's ratified T3 as it is (the smallest change to ratified text); with
   (a) or (b) the spec delta's A14 and the S2b sheet's outcome table change as each says.

A2.6 NO HID CLASS REQUEST IS ADDED IN THIS TEXT (A2-vi; A GENUINELY OPEN POINT, his sheet's question 2, put neutrally).
   The texts, as held (HID 1.11; review B-3): Set_Idle "causes the endpoint to NAK any polls on an interrupt in endpoint
   while its current report remains unchanged" and "The recommended default idle rate (rate when the device is initialized)
   is 500 milliseconds for keyboards" (§7.2.4, PDF p.63) [PRIMARY]; Set_Protocol: "When initialized, all devices default to
   report protocol. However the host should not make any assumptions about the device's state and should set the desired
   protocol whenever initializing a device" (§7.2.6, PDF p.64) [PRIMARY: a SHOULD]; F.3 (PDF p.84): "The Boot Keyboard
   shall send data reports when the interrupt in pipe is polled, even when there are no new key events" [PRIMARY]; F.4
   (PDF p.85), under "Keyboard: Non-USB Aware System Design Requirements": "The system shall issue a Set_Protocol request to
   the keyboard after configuring the keyboard device" [PRIMARY, its scope the non-USB-aware (BIOS) system, not a host such
   as this one]. [DATED CORRECTION, 2026-11-25, draft 2, review B-3: draft 1 quoted Set_Idle at "PDF p.62", read it as
   making an idle keyboard's NAK normal, and did not cite F.3 or F.4. Fixed, not worked around.]
   (a) NO REQUEST IN P3 (this text). Reason: P3 counts transfers without decoding them (D11.2; the decode is P4's, which
       will set the protocol it decodes); that the protocol changes the reports' format and not whether they are sent is
       an INFERENCE from §7.2.6 [INF]; a request added now would be a second change in the very path S2b reads, and its
       effect could not be separated from the arming of the third interface. Cost: if the receiver waits for the request
       [HYP], S2b fails on the keyboard and the request is the next release's first candidate (R-USB-HID-CLASSREQ), with a
       further boot.
   (b) SET_PROTOCOL(report) NOW: to every armed boot-subclass HID interface after E15 (bmRequestType 21h, bRequest 0Bh,
       wValue 1, wIndex the interface), its STALL accepted and logged, no SET_IDLE (the device's default rate applies,
       D11.4's note); spec E15a, one scenario, one mutant. THE MOUSE IS INCLUDED (review attempt 2 C-5): its interface is
       3/1/2, boot subclass, and §7.2.6 says the request "is supported by devices in the boot subclass" and that the host
       "should set the desired protocol whenever initializing a device" (PDF p.64) [PRIMARY], with no distinction between
       keyboards and mice; excluding it would follow the SHOULD for one boot device and not the other. Benefit: §7.2.6's
       SHOULD is followed, and if the receiver waits for the request [HYP], the keyboard could pass at S2b without a
       further boot. Cost: a second change in the path S2b reads; the request also reaches the mouse, the only device that
       delivered at S2, so a mouse that answered it badly could fail S2b on a device that passed [HYP]; H35's "no TD
       completed" signature then no longer includes "a class request it waits for".
   Under candidate (c) (an FS periodic fault), neither option changes S2b's FS pipes [INF].

A2.7 THE HYPOTHESES (P3's register continues after H31), each with its S2b signature written before the sitting.
   H22 CHANGED: the sockets-to-ports map, information only. S2 read mouse 1, receiver 3, joystick 4 and the replug on 4
       (the plan said 1/2/3 and 4); which socket he used for the replug is asked after S2b (review N-5). S2b check: INFO,
       the ports printed beside the sockets the sheet names and his answer; no verdict.
   H23 CHANGED: per-device counts > 0 for the three devices (as T3 under A2-v (c); under (a), the keyboard NOT-REACHED with
       --kbd no).
   H32 THE DROP BEHIND THE TT SHOWS AS A STALL. Fact: the Competition Pro's departure at its report-descriptor request
       completes, behind the VL805's TT, as STALL. Witness: USB 2.0 §11.17.1, PDF p.392 [PRIMARY for the form], S2's
       #28/#35 [OBS, one boot; the timing INF]. S2b check (review C-3, C-2): CONFIRMED when 0079:181C's first enumeration
       logs "hid ... rd=dropped cc=6" within 1 s of its request, then its gone reason=detach, a reset of the same port and
       an enumeration with "rd=skip"; INFO "drop not as STALL" when rd=dropped carries another cc (revision 5's path);
       REFUTED "late drop" when rd=stall cc=6 is followed, within 10 s of the request, by a rule-1 detach on its port
       (then A2-vii's dropped-list entry and the re-enumeration with rd=skip); REFUTED "genuine STALL" when rd=stall cc=6
       is logged and no connection change on its port follows within 10 s of the request (the device kept); the two
       branches are exclusive by the one window (review attempt 2 N-3): a change after 10 s is read by H33, not H32;
       NOT-REACHED without a Competition Pro.
   H33 THE FOLDED CHANGE IS A DETACH AND AN ATTACH, AND RULE 1 ACTS ON IT. Fact: a hub port's C_PORT_CONNECTION with
       PORT_CONNECTION 1 and PORT_ENABLE 0 on a port whose child is live means the device left and came back. Witness:
       §11.24.2.7.2.1 and §11.24.2.7.1.2 (PDF p.459, p.456) [PRIMARY]; #35 [OBS]. That the device left and came back rests
       on those texts and on PORT_ENABLE 0, not on S2b: S2b's check reads the RULE's effect (review attempt 2 N-4).
       S2b check (review C-3): CONFIRMED when such a port record is
       followed by the child's gone reason=detach, a reset of the same port, a NEW addr record and then a dev record with
       the same VID:PID on the same port; REFUTED when, after it, the reset or the address fails (an err record at H8 or
       E3-E7 on that port, or no addr record); INFO "not seen" when no such change occurs; INFO "enabled, kept" for a
       C_PORT_CONNECTION read with PORT_ENABLE 1 (note what=cconn).
   H34 FS PERIODIC DELIVERY THROUGH THE VL805's TT (CHANGED from draft 1; the coordinator's note, review B-3). Fact: FS
       interrupt-IN TDs behind the internal hub's TT complete with data. Witness: the LS mouse at S2 [OBS] and xHCI's
       periodic split model [PRIMARY]; for FS, S2 is evidence AGAINST, not for: no FS pipe delivered (CONTEXT) [OBS +
       INF]; so candidate (c) is NOT excluded by S2. S2b has two FS periodic witnesses, independent of the joystick's drop
       and of the keyboard's state: (W1) the joystick's pipe after a correct enumeration (rd=skip after rule 2, or rd=stall
       with the device kept), present (no connection change on its port for 10 s after its arming); (W2) the receiver's
       if0, a boot keyboard that under HID 1.11 F.3 reports when polled. S2b check: CONFIRMED when any FS pipe behind the
       TT (the receiver's or the joystick's) counts n > 0 with no cc 36; REFUTED - pointing to (c) [INF] - ONLY FROM THE
       cc 36 BRANCH: W1's pipe gives cc 36 at least twice, each with no connection change on its port within the
       following second, AND W2's pipes show EP State 1 with n = 0 in two successive snapshots, while the LS mouse counts
       > 0 (that both at zero point to (c) is an inference [INF], not an observation of a fault); NOT SEPARABLE when W1's
       pipe shows EP State 1 with n = 0 and no cc 36: HID 1.11 §7.2.4 (PDF p.63) recommends a default idle rate of
       "infinity for joysticks and mice", so a correctly enumerated joystick that was not moved legitimately sends nothing,
       and the reader cannot see whether he moved it; NOT SEPARABLE also when only one witness is reached (W1 not
       reached: no correct joystick enumeration; W2: an epst state 2 or above on if0) - read with H32 and H35.
       THE COORDINATING SESSION'S CHOICE (review attempt 2 C-4, its first option): REFUTED from the cc 36 branch only,
       rather than a new after-question "joystick mosso dopo il riattacco si/no", because it adds no question for him and
       no board row. Its cost: an FS fault that shows only as silence on the joystick (no cc 36) reads NOT SEPARABLE at
       S2b, not REFUTED. [DATED CORRECTION, 2026-11-25, draft 3, review attempt 2 C-4: draft 2 also took EP State 1 with
       n = 0 on the joystick as REFUTED. Fixed, not worked around.]
       WHAT FOLLOWS IF H34 IS REFUTED: S2b FAILS T3 (and T5); R0568 does not pass; the correction is not designed in this
       amendment, because no admitted primary source describes an FS periodic fault on this controller or TT: the next
       step is an investigation (gate-deep-investigation) of FS interrupt-IN through the VL805's TT against xHCI 1.2c's
       periodic and split rules, USB 2.0 §11.18-11.20 and the admitted VL805 quirk source, its findings brought to him
       before any design (R-USB-FS-PERIODIC). If H34 is CONFIRMED, (c) is excluded for that boot and the remaining zeros
       are device-specific (H32, H35).
   H35 THE RECEIVER'S PIPES (CHANGED from draft 1; review B-2, B-3). Fact: the receiver delivers reports on its armed
       interfaces when polled - on if0 whatever its keyboard does (F.3), on the others when the keyboard is used [HYP for
       this receiver]. Witness: HID 1.11 F.3 (PDF p.84) [PRIMARY for the class], his answer [OBS], the device [HYP]. S2b
       check, read from the counts WHATEVER --kbd says: CONFIRMED when some armed pipe of 3151:4011 counts n > 0 (its epst
       or if record names the DCI, hence the interface; n > 0 on any of its pipes also confirms FS periodic delivery
       through the TT: H34); REFUTED "no TD completed" when every armed pipe of it shows, in the capture's last two epst
       snapshots (both at t >= 120 s), EP State 1, n = 0, enq one past its arming (its one TD posted) and no err record for its slot -
       NOT SEPARABLE among: a class request it waits for (A2.6) [HYP], a receiver not conforming to F.3 [HYP], a keyboard
       off or unpaired (only with --kbd no) [HYP], and a TD never scheduled, i.e. candidate (c) (read with H34) [HYP]; deq
       printed, not used; REFUTED "halted" when an epst state of one of its pipes is 2 or above; NOT-REACHED "capture
       short" when the capture holds fewer than two epst snapshots at t >= 120 s (the capture is still VALID by section
       8's INVALID rules, which end at 120 s; review C-6).
       [DATED CORRECTION, 2026-11-25, draft 2, review B-2: draft 1's "NAK" signature rested on an unmoved TR Dequeue,
       undefined while Running. Fixed, not worked around.]

A2.8 THE HOST PROOF (SPEC6 B5-B9): the fake gains five models (INV 4, and the review) - (F1) an LS/FS control transfer
   behind a TT that the device does not answer (it departs) completes with STALL, cc 6, after the TT's three errors
   (§11.17.1); (F2) a detach and an attach folded into one hub status period: the port reads connected, not enabled,
   C_PORT_CONNECTION (st 0x0101, ch 0x0001), the device in the Default state; (F3) an interrupt IN to an absent device
   behind a TT completes cc 36, not cc 4 [CONV, from S2's one boot: an observation whose cause is INF, candidate (c) not
   excluded]; (F4) an FS receiver with three HID interfaces (3/1/1 ep 0x81 mps 8, 3/0/0 ep 0x82 mps 16, 3/0/0 ep 0x83 mps
   8, the last triple the fake's own [CONV]: S2 did not log it), conforming to F.3 by default (if0 reports every Interval
   when polled), the interface carrying the keys a scenario field, and a variant that NAKs every IN; (F5) FS periodic TDs
   behind the TT never completed (the fake's controller never schedules them; LS and control unaffected) [CONV: NOT a
   model of a mechanism]. F5 only produces an input for T-READ2 (p3): both FS witnesses at EP State 1 with n = 0, the
   mouse delivering, read NOT SEPARABLE under H34's C-4 form; it is never in a T-ENUM golden and never a mutant's killer
   (review attempt 2 C-2). The fake's Output Endpoint Context
   write-back for interrupt endpoints writes EP State on every change and TR Dequeue only on entering Halted or Stopped;
   while Running the field holds a value that changes at every write-back, unrelated to progress [CONV], so no reading
   can rest on it (review B-2). T-ENUM gains N36-N49 (SPEC6 B6); the mutants K77-K100 (SPEC6 B8). The models are built from
   the primary texts and S2's observations; no ADR-0088 S2 (secondary) source is used for them (review N-6).


ALTERNATIVES CONSIDERED (Manifest §7.5)
---------------------------------------

- His Question 2 (b), only the joystick's two rules now, the keyboard left open: refused by his "a" (its cost: S2b could
  fail again on the keyboard).
- His Question 2 (c), a read-only boot first with the diagnostic records: refused by his "a" ("una seduta in più, contro la
  regola di ridurre i run sulla scheda").
- Rule 1 WITHOUT the enable condition (draft 1): it would remove a fresh child on a C_PORT_CONNECTION left from before its
  reset (review C-1); replaced by the condition, which §11.24.2.7.1.2 grounds. [DATED CORRECTION, 2026-11-25, draft 2:
  draft 1 rejected the enable condition as "weaker evidence than the change bit itself". Fixed, not worked around.]
- Rule 2 for every device (no TT condition): possible (A2-iv), at a 1 s wait on a root-port device's genuine STALL.
- The re-enumeration bound as a per-port limit, not the dropped list (A2-vii): offered.
- The parent-port read on cc 36 / cc 4 (A2.2): not taken, its form written for him to choose.
- Arming every HID interface without a bound: the DMA block and usbh_state would have no fixed size (ADR-0090 D6's
  rule); rejected. A bound of 3 (S2's receiver exactly): no spare; a bound of 4 with 1,024-byte report areas: ten pages
  per slot (a second buffer page), 64 KiB more again for a HS large-endpoint HID device no sitting has; both offered
  inside (A2-i).
- The epst record on every status line, or on every completion: a log volume the 256-record ring and D14.3's drain bound
  would not carry for three devices; snapshots instead (A2-iii).
- SET_PROTOCOL now (A2.6 (b)): put to him neutrally. SET_IDLE: not offered (its effect is the reporting rate, D11.4; with
  F.3, sending it could only reduce if0's reports).
- A design for candidate (c) now: none, because no admitted primary source describes such a fault; an investigation
  first if S2b points to it (H34).
- Comparing the endpoint fields with Linux's generic code: outside ADR-0088 S2's subjects; it needs his ruling, if wanted
  (his sheet says so in one line; review N-9); the primary text settled every field (INV 1).
- A test boot on the RP2040 path with the same receiver: not a P3 question, and a further sitting.


WHAT DOES NOT CHANGE
--------------------

ADR-0090 and its A1 but for the clauses below; core 0's part entirely (D3, D13.7, D14.3 as corrected, no new core-0 line
work: the new records are drained like the others); the option, its refusals and every default image (D2.3: off is
byte-identical); U1-U12 and their check (no new instruction class; the epst read is a DMA read after civac through the
seam); the event stream, the poll and its pace; the LS/FS convention (A1.3.5, now H31 CONFIRMED); the PSI rules (A1.3, H30
CONFIRMED); the hub order (D9.3); the token (D8.1); 6.11's pipe reset; the TT quirk; section 8's INVALID rules; D15's T3
(under A2-v (c)); S2b's devices (the same three); the Manifest and the Roadmap.


RATIFIED TEXT THAT CHANGES (dated notes placed in docs/adr/0090-*.md at R0568's Gate 3, after ratification)
--------------------------------------------------------------------------------------------------------

| where | ratified text | change |
| status | Amendment A1 RATIFIED 2026-11-24 | a dated note: "Amendment A2 RATIFIED <date> (<his words>), text at <commit>" |
| D6.1 | "six pages per slot ... two interrupt-IN rings, one buffer page ... 5 + 48 + 128 = 181 pages, 741,376 bytes" | "eight pages per slot, four interrupt-IN rings ...; 5 + 64 + 128 = 197 pages, 806,912 bytes (A2.3)" |
| D8.2 / D8 E1 | the debounce on a connection | note: "a connection change on a not-enabled port with a live child is a detach then an attach; at a slot's free, a connected port past its debounce is enumerated (A2.1 rule 1)" |
| D9.4 / H9-H10 (spec) | "a connection (bit 0 set, C_PORT_CONNECTION seen): E1's debounce ..."; "a disconnect (bit 0 clear ...)" | note: rule 1 (A2.1) |
| D11.2 | "the first interrupt-IN endpoint of each of the first two HID interfaces" | "... of the first four HID interfaces (A2.3); a fifth: note ifmax; an endpoint above 512 bytes: note mpsmax" |
| D11.4 | "If the device disconnects within 1 s of the request, the worker records 'rd=dropped' ..." | note: "and behind a TT a STALL on the request takes the same wait; a late drop puts the VID:PID on the dropped list (A2.1 rule 2)" |
| D12.3 | "Hub ports: D9.4; a connection change starts the debounce of D8.2." | note: rule 1 (A2.1) |
| D14.1 | the record types | note: "ifx and epst (A2.4); notes ifmax, mpsmax, cconn (A2.1, A2.3); hid's cc (A2.7 H32)" |
| D15 | the sitting S2 | note: "S2 read 2026-11-25, FAIL (T3, T5); S2b (A2.5, docs/gate4/sitting_plan_s2b.txt); T3 as his A2-v answer" |
| hypothesis register | H18-H31 | H22, H23 changed; H32-H35 new (A2.7) |
| conventions table | - | new rows: the bound four and the 512-byte areas (A2.3); the ifx and epst records and the snapshot times (A2.4); his keyboard statement (A2.5); the late drop (A2.1) |
| Register | - | the rows below |
| conventions "two HID interfaces armed per device" row | "two HID interfaces armed per device; ... 'dropped' if detached within 1 s" | "four ...; and behind a TT a STALL waits the same 1 s (A2.1, A2.3)" |
| spec (usb_host.md revision 5 -> 6) | - | SPEC6 (specs/usb_host_rev6_delta.txt), applied after ratification |
| AT | - | AT-1c (A2 ratified after a blind Gate 2, before its code); AT-10 read at S2b |


AMENDS / ANNOTATES
------------------

Amends ADR-0090: D6.1 (the slot's pages and the block's size, A2.3); D11.2 (the bound, A2.3); D11.4 (rule 2, A2.1); D9.4 and
  D12.3 (rule 1, A2.1); D14.1 (the records, A2.4); D15 (S2b, A2.5); the hypothesis register (H22, H23 changed; H32-H35
  new); the conventions table; the Register.
Annotates ADR-0090: D8.2 (rule 1); its Amendment A1's A1.6 (H30, H31 read CONFIRMED at S2, 2026-11-25); D11.4's note on
  the idle rates (HID 1.11 F.3 now cited beside §7.2.4).
Annotates ADR-0088: none needed: no subject is added. USB 2.0, xHCI 1.2c and HID 1.11 are S1's admitted texts, HID 1.11
  for "the boot keyboard (Appendix F), the class requests (SET_PROTOCOL, SET_IDLE, SET_REPORT)" (ADR-0088:42); Linux's
  VL805 quirk list is S2's admitted subject. [DATED CORRECTION, 2026-11-25, draft 2, review B-3: draft 1 said HID 1.11 was
  cited "only for what ADR-0090 D11.4 already cites it for", which was false; the conclusion stands on ADR-0088:42. Fixed,
  not worked around.]
Not amended: ADR-0089 and its A1; ADR-0074, 0075, 0079, 0081, 0084 (no core, cell, wake or flip rule changes); the
  Manifest; the Roadmap.


REGISTER (rows this amendment opens, changes or closes)
-------------------------------------------------------

| row | class | owner | trigger |
| R-USB-LSFS-SPEED | annotated: H31 CONFIRMED at S2 on one board (2026-11-25); stays OPEN as A1 says (a convention confirmed on one board) | P4 | as recorded |
| R-USB-KBD-SILENT (new) | the receiver 3151:4011 delivered nothing at S2 on two armed pipes for 545 s, its keyboard's power, pairing and use unobserved, if0 a boot keyboard that F.3 says reports when polled; read at S2b by H34 and H35 | P3 (S2b) | H35's reading |
| R-USB-HID-CLASSREQ (new) | no SET_IDLE / SET_PROTOCOL sent (A2.6 (a)) | P3, then P4 | H35 REFUTED "no TD completed" with H34 CONFIRMED |
| R-USB-FS-PERIODIC (new) | INV 3 (c): an FS periodic fault on this controller and TT, NOT excluded by S2 (no FS pipe delivered); no admitted source describes one | P3 | H34 REFUTED: an investigation first, no design before it |
| R-USB-PIPE-PARENT (new, trigger-only) | the parent-port read on cc 36 / cc 4 not taken (A2.2) | P3, then P4 | an S2b capture in which a pipe-reset loop disarms a present device or delays a re-enumeration past its port's change |
| R-USB-RULEL-S2 | annotated: rule L held in all 109 windows at S2 | as recorded | S2b reads it again (information unless 10.8 (b) reads DIFFERS) |
| H22, H23 | changed (A2.7) | S2b | S2b's reading |
| H32-H35 | hypothesis -> observation | S2b | S2b's reading |
| G3-F5 (closed) | M9 (e)'s list gains usb0_after_status, (f) applies to it: his "a: sì, si aggiunge alla lista (Recommended)" (2026-11-25, recorded verbatim at f5c3d5d5 in docs/gate3/risposte_a1_impact.md) | P3 | closed by his answer |
| F-1 (carried) | as recorded | as recorded | as recorded |


CONSEQUENCES
------------

- The image grows by 64 KiB of .bss (the USB-host image only) and core 3's code by the two rules, the slot-free
  re-enumeration, the late-drop entry, the two arming slots and the two records; core 0 by nothing but the records'
  formatting (two new types and the hid record's cc in usb0_format_rec).
- One boot, S2b, with the same three devices, the wireless keyboard switched on and paired before power-on; rule L read
  again as information (unless the structure check reads DIFFERS).
- S2b can end three ways the text names before it: the FS pipes deliver (H34 CONFIRMED) and the rules are judged; the FS
  pipes fail while the mouse delivers (H34 REFUTED: the joystick's cc 36 with no port change, the receiver at zero):
  an investigation of FS periodic delivery, no fix designed here; the FS pipes silent with no cc 36 (H34 NOT
  SEPARABLE): read with H32 and H35; or the receiver alone stays silent (H35 "no TD completed" with H34 CONFIRMED by the joystick): the class request or
  its own investigation, his to decide.
- The host proof grows: the five fake models, N36-N49, the reader's KBD, H32-H35 rows and its required --kbd input, the
  mutants K77-K100; the identity, the verify and the S2b image as at Gate 3.


QUESTIONS FOR FRANCESCO (docs/gate4/ratifica_a2.txt, in Italian)
---------------------------------------------------------------

1. Ratify ADR-0090 Amendment A2 (draft 2) with the spec's revision 6 (specs/usb_host_rev6_delta.txt) and the S2b sheet,
   with the session's choices (A2-i)-(A2-iv) and (A2-vii) as they stand, or name those he changes (each says above what
   changes).
2. (A2-vi) a HID class request: (a) none in P3, or (b) SET_PROTOCOL(report) to every armed boot-subclass interface now -
   A2.6's texts, reasons, benefit and costs, F.3 and F.4 with their scope.
3. (A2-v) what his keyboard statement does to T3: (a), (b) or (c) of A2.5, each with its consequence.


REVISION LOG
------------

- Draft 1 (2026-11-25): from S2 (docs/gate4/s2_record.md), the investigation (docs/gate4/s2_investigation.md) and his
  answers (docs/gate4/risposte_s2.md). Next: a blind Gate 2.
- Draft 1, dated correction (2026-11-25, before the blind review): G3-F5 is not open - his "a: sì, si aggiunge alla lista
  (Recommended)" (2026-11-25, recorded verbatim at f5c3d5d5 in docs/gate3/risposte_a1_impact.md); its question removed
  from the sheet (question 3 is now question 2), its register row closed, the Status item corrected.
- Draft 2 (2026-11-25): the blind Gate 2, attempt 1 (docs/gate4/a2_blind_review_1.md, c417f4fa) BLOCKED; every finding
  disposed in docs/gate4/a2_response_1.md and applied: the USB 2.0 pages in PDF numbering and §11.20.4 moved (B-1); epst's
  deq information only, the signature on EP State, n, enq and err (B-2); HID 1.11 F.3/F.4 read, the receiver's silence
  regraded, candidate (c) NOT excluded by S2 and separated by H34's two witnesses (B-3, the coordinator's note); the spec
  delta re-anchored (B-4); rule 1's enable condition, sites, slot-free re-enumeration, idempotence and root-port test
  (C-1); the late-drop bound, H32's two REFUTED branches, the STALL's cost (C-2); hid's cc and H33's new-device check
  (C-3); A2-v put to him with its consequence (C-4); his sheet neutral (C-5); H35's short-capture case (C-6); the drain
  arithmetic (C-7); N-1..N-11. Next: a narrow re-review.
- Draft 3 (2026-11-25): the narrow attempt 2 (docs/gate4/a2_blind_review_2.md, d6ac8d6f) PASS WITH CONDITIONS; disposed in
  docs/gate4/a2_response_2.md and applied: the slot-free J_ENUM only after rule 1's removal, N49/K100 (C-1); F5's one
  consumer, T-READ2 (p3), never a golden or a killer (C-2); T-READ2 (q) on S2's records reads H34 NOT SEPARABLE (C-3);
  H34 REFUTED from the cc 36 branch only, the joystick's silence NOT SEPARABLE under §7.2.4, "both at zero" [INF], the
  coordinating session's choice with its reason (C-4); option (b) includes the mouse, its reason and cost (C-5); the epst
  example's order (N-1); A2-vii's cost (N-2); H32's one window (N-3); H33 reads the rule's effect (N-4); F.3's opening
  sentence (N-5); the late-drop bit on the slot (N-6, delta); question 3's fact (N-7, sheet); the ring's worst case 187
  (N-8). Next: his ratification.


AMENDMENT A3 (R0573; RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)", draft 5; the draft is releases/R0573_USB_Keyboard/docs/adr_0090_a3_draft.txt, placed at Gate 3) - the keyboard's six units on core 3 under a second rule set (the K range); R0568-6 lifted for the keyboard option; rule L's clause (c) amended by name
===========================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)" (releases/R0573_USB_Keyboard/docs/gate2/ratifica.md; docs/gate1_record.md section 11), draft 5, after the blind Gate 2 (three attempts); placed 2026-11-28 at Gate 3 of R0573 from releases/R0573_USB_Keyboard/docs/adr_0090_a3_draft.txt, unchanged below this status; the dated notes of its table are applied inline above, in the project's form. The draft's status line before the ratification read: "PROPOSED, draft 5 (2026-11-26, the narrow redraft after the blind Gate 2 attempt 3, PASS WITH CHANGES: docs/gate2/review_3.txt; dispositions in docs/gate1_record.md section 11: M3 the no-store clause has its own check id X3 and MK7d is tagged {X3}, M4 its mnemonic check; the status-line captures and the DEAD order (M1, M2) are the specification's, KB-13.3 and KB-9.5, and change no clause here); draft 4 (2026-11-26, the narrow redraft after the blind Gate 2 attempt 2, BLOCKED on N1: docs/gate2/review_2.txt; dispositions in docs/gate1_record.md section 10: N1 the safety argument of the exception, N2 I1b/I1c, N3-N7); draft 3 (2026-11-26, the redraft after the blind Gate 2 attempt 1, BLOCKED: docs/gate2/review_1.txt; dispositions in docs/gate1_record.md section 9), texts only, no code. Input of the blind Gate 2 attempt 2 (a fresh Sonnet, the changed clauses: the exception, K1, K2, K3, K5, K7, K8; given this file, specs/usb_keyboard.md revision 5 and the ratified ADR-0090 with A1 and A2, and not the drafter's reasoning), then of his ratification, BEFORE ANY CODE (ADR-0034 A2.4's sentence; Manifest 6.3)."
  What is his already (premises, not reopened): ADR-0090 RATIFIED 2026-11-23, A1 2026-11-24, A2 2026-11-25 ("a: ratifico (Recommended)"); ADR-0034 Amendment A2 (variant D; "the Pi decodes
  HID on core 3"); his D1 "a: solo tastiera (Recommended)" and D2 "a: rinvio a P6 (Recommended)" of 2026-11-26 (docs/gate0/risposte.md) and his D3 "a: rinvio a P6 (Recommended)" of 2026-11-26 (docs/gate1/risposte.md); "Default images byte-identical until P6" (U8).
  What the session chose inside those, each marked THE SESSION'S CHOICE where it stands: (A3-i) a SECOND RANGE and rule set instead of relaxing U3, U4, U6, U10 (A3.1); (A3-ii) the glue's four
  callbacks as the only function addresses (K3); (A3-iv) ONE NAMED EXCEPTION to K1, K4 and K7 and to D4's "no .rodata on core 3": the function am_keymap_modifier and its 8-byte table k_modifiers (A3.1 "THE EXCEPTION"; Gate 2 attempt 1, B1); (A3-iii) R0568-4 and ADR-0090 D2.2's need of the flip core left as ratified in R0573 (A3.3; his D3 a).
  His D3 (the board Oracle with the USB keyboard: R0573 or P6) is ANSWERED "a: rinvio a P6 (Recommended)": A3.3 is written under it. His D4 (the typing diskette) does not touch this amendment.
Date: 2026-11-26.
Release: R0573 (P4 of Native USB Input).
Form: an amendment of ADR-0090 in A1's and A2's shape: ratified text (D2.2's refusals, D4's rule set, D16's "does not change" and its rule-L clause) corrected by the fact that P4 puts code on core 3
  and one line on core 0 that the ratified text did not foresee. Not a new ADR: the subjects are ADR-0090's. The new subject (the virtual keyboard MCU and the wire) is ADR-0093's (specs/
  usb_keyboard.md sections 3-13 are its content; its text is the open point O1 of the specification).
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (docs/gate0_research.md section 6; Q10 a: "P4, P5 and P6 run Sonnet, with Opus only if their own Gate 0 finds new architecture
  or state"). NO DEVIATION. The one place this text marks as arguable (A3-i: whether a second range is a change of the rule set's CONTRACT rather than of its list) was stated to the blind Gate 2 in advance; attempt 1 judged it a change of the LIST (review_1, NEW-1/O4), on
  condition that the rules be satisfiable by the unmodified units (B1, C2, C3: repaired here); the judgement is his to ratify; if he reads it as a change of contract the release returns to Gate 1 and the model for the redraft is the coordinator's recorded decision (G0 6).

Citation forms are ADR-0090's. "SPEC" = specs/usb_keyboard.md (R0573), "KB-n.m" its statements; "R0568 SPEC n" = releases/R0568_USB_Enumeration/specs/usb_host.md revision 7. Line numbers of the code
are at 309cece5. Grades: [PRIMARY], [REPO], [INF], [CONV], [OBS] as ADR-0090's.


CONTEXT
-------

1. WHAT D4 SAYS. The worker's range is "the code reachable from usbh_worker_step by direct branches (clone suffixes resolved), plus smp_usb_worker.S", checked on the linked ELF. U3: every direct branch
   target that leaves its function is a function whose name begins usbh_ and which is defined in one of the four worker units; no memset, memcpy or compiler helper. U4: the four units include only
   <stdint.h>, <stddef.h>, <stdbool.h>, <stdatomic.h>, usb_host.h, usb_host_hw.h and usb_cells.h; none names aminds/ ...; and every section named .rodata* in the four objects has size 0. U6: no br
   and no blr in the range. U10: every adrp lies in usbh_dma or usbh_state, none in .rodata. U12: the static stack chain at most 4,096 bytes. [REPO docs/adr/0090-*.md D4]
2. WHAT P4 ADDS. ADR-0034 Amendment A2 (variant D) puts the keyboard's six portable units on core 3: am_hid_report, am_kbd_state, am_packetizer, am_hid_mount (the per-report units) and am_keymap,
   am_hostmap (the tables), unchanged ("No unit, no constant, no type changes", A2.2 (3)). [REPO src/hal/usbhid/]
3. WHAT BREAKS (Gate 0 found three clauses; Gate 1 reading the units' objects' source finds the fourth and the fifth; Gate 2 attempt 1 finds the sixth, (f)):
   (a) U3: the units' functions and their statics are not named usbh_;
   (b) U4: they include aminds/am_packet.h and their own headers;
   (c) U4's .rodata clause: am_keymap.c holds two static const tables (k_common, k_iso_only) and uses memset (am_keymap.c:16, 113, 119, 125, 151) [REPO];
   (d) U6: the units call THROUGH FUNCTION POINTERS by construction - am_hid_report_feed calls on_key and on_host, am_kbd_state's emit calls the emit callback, am_packetizer_send calls tx
       (am_hid_report.h:36-44, am_kbd_state.h:41-46, am_packetizer.c:23-25) [REPO]; each is a blr, or a br where the call is in tail position (am_kbd_state.c:5-13, am_hid_report.c:71, 76) and sibling-call optimisation is on; U6 forbids both;
   (e) U10: the glue must hand the units four callbacks, so it forms four function addresses (adrp into .text), which U10 forbids (its allow-list is usbh_dma and usbh_state);
   (f) the units call ONE FUNCTION OF THE TABLES' FILE: am_hid_report.c:112 (diff_modifiers, from am_hid_report_feed on every report) calls am_keymap_modifier, defined at am_keymap.c:145-147, which reads the 8-byte
       static const table k_modifiers (am_keymap.c:119-122) - a .rodata object of am_keymap.o, formed by an adrp into .rodata, in a function outside the units' objects [REPO].
   Gate 0 settled (c) for the two 256-byte tables alone: core 0 builds them (am_keymap_build, am_hostmap_build) at initialisation, before core 3 starts, into a cell core 3 reads (SPEC 4.1, 10.1), so the
   per-report units contain no table and no memset and U4's ".rodata size 0" stays word for word for the units' objects. (a), (b), (d), (e), (f) remain.
4. THE ALTERNATIVES CONSIDERED [CONV, B-i]:
   (i) relax U3, U4, U6, U10 in place for the whole range: rejected. It removes "closed call graph" and "no indirect call" from the code that talks to the controller, to admit about 300 bytes of
       keyboard logic, and the rule set's value is that it is uniform.
   (ii) keep the units off core 3 and put the virtual MCU on core 0: rejected by ADR-0034 A2 itself (variant D: "decoded on core 3") and by Roadmap v2.4 9B ("core 3 to the USB stack").
   (iii) change the units to avoid function pointers: rejected: A2.2 (3) forbids editing them, and the RP2040 firmware builds from the same sources.
   (iv) THE CHOICE: a second range and a second rule set, additive: the worker's U1-U12 are untouched for the worker's code; a closed list of eight entry points ends the worker's range; the units and the
        glue are checked by their own rules K1-K9, which are stricter than U3, U4, U6, U10 in the places the units can be (every indirect call is located and counted; every callback target is one of
        four named functions), and equal to U5, U7, U8, U9, U11, U12 elsewhere (they apply to the union); with ONE NAMED EXCEPTION for (f), below.
   (v)  for (f), the alternative of core 0 building the 8-byte table too: weighed in "THE EXCEPTION" and rejected.


DECISIONS
---------

A3.1 THE K RANGE AND ITS RULES K1-K9 (THE SESSION'S CHOICE (A3-i); D4)

 The K range. The glue file usb_kbd.c (SPEC 2) defines extern functions all named usbh_kbd_*; EIGHT of them are the K range's ENTRY POINTS: usbh_kbd_init, usbh_kbd_mount, usbh_kbd_unmount, usbh_kbd_report,
 usbh_kbd_dead, usbh_kbd_arm_ok, usbh_kbd_hold_poll, usbh_kbd_led_byte (SPEC 5.3); the worker's range ENDS at a direct call to any of them (U3's sentence gains the clause: "or a function whose name begins usbh_kbd_ and which is
 defined in usb_kbd.c, whose closure is the K range of A3.1"). The K range is the closure of the entry points over direct branches AND over the targets K3 names for indirect transfers. Objects: usb_kbd.o, am_hid_report.o,
 am_kbd_state.o, am_packetizer.o, am_hid_mount.o, and ONE FUNCTION of am_keymap.o, am_keymap_modifier (THE EXCEPTION, below). The rest of am_keymap.o and all of am_hostmap.o are linked but are core 0's (SPEC 10.1) and lie in no
 range: any other function of theirs reachable from either range is a K1/U3 failure. [CONV]
 tests/check_usb_worker.sh (with tests/usb_worker_scan.py and --selftest) gains the K rows beside U1-U12; one fixed list, one line per rule, [PASS]/[FAIL]; the exit codes are unchanged.

 > **[Amended by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.2; Amends row "A3.1 K1, K2, K3, K4, K5, K8, K9 and The K range paragraph") The K range's rule set keeps every K rule's meaning; its LISTS grow by the second tenant (a LIST change, not a contract change: A4.2's own test of itself): the entry points are sixteen (R0573's usbh_kbd_ eight and the usbh_ptr_ eight of usb_ptr.c); the K range's objects gain usb_ptr.o, am_mouse_report.o and am_pad_report.o; usb_kbd.o's three extern non-entry helpers (usbh_kbd_publish, usbh_kbd_free, usbh_kbd_stage_guard) are in the range and are not entry points; K1 gains "a function of am_hid_descriptor.o or of am_pad_quirk.o" among the calls that fail; K2's literal counts gain am_mouse_report_feed (3) and am_mouse_report_floor (1); K4, K5 and K8 extend to the three new objects; K9 gains fourteen planted mutants. The text of the rules below is not removed.
  K1  CLOSED CALL GRAPH. Every direct branch target (bl, or a b to another function) that leaves its function, in the K range, is a function defined in usb_kbd.o or in one of the four unit objects, or THE ONE FUNCTION
      am_keymap_modifier of am_keymap.o (THE EXCEPTION), or one of a CLOSED list of six worker functions named LITERALLY in the check, from the glue as SPEC 6 specifies it, each with its reason: usbh_log (the KBT and KBSTAGE
      notes), usbh_job_push and usbh_job_queued (the LED job, SPEC 8.2), usbh_pipe_arm (the arm, SPEC 6.9), usbh_buf8 (the report copy, SPEC 6.4 (b)), usbh_dead (the stage guard, SPEC 6.5). The glue calls no clock and no usbh_hw_
      accessor. A name outside the list is a failure; a name that Gate 3's reading finds missing is a DATED NOTE he ratifies, never an edit made inside the check. usbh_dead is called only from usbh_kbd_mount,
      usbh_kbd_unmount and usbh_kbd_report, never from a callback and never from usbh_kbd_dead's closure (which unmounts through a static helper without the guard; the premise of K8's acyclicity: usbh_dead -> usbh_kbd_dead, called by the worker's DEAD, is then the only edge between
      them). No memset, memcpy or compiler helper is reached (-fno-tree-loop-distribute-patterns and -mno-outline-atomics are in the objects' flags, K5).
  K2  INDIRECT TRANSFERS. blr xN, and br xN (a br through a register other than x30: a call through a pointer in tail position), appear only inside the four unit objects, at a fixed LITERAL total per function
      (am_hid_report_feed and its statics; the emit function of am_kbd_state; am_packetizer_send), the counts being read from the unit sources at Gate 3 (one per call site through a pointer) and written into the check as
      U5's constants are; usb_kbd.o contains none, and neither does am_keymap_modifier. The rule is "calls through pointers", not "blr": K5's -fno-optimize-sibling-calls is expected to make them all blr (the last statements
      of emit and emit_usage are calls through pointers in tail position and GCC turns them into br at -O3 otherwise, Gate 2 attempt 1, C2), and the rule does not depend on it. A br in a function that has no budget is a
      failure (-fno-jump-tables, -fno-tree-switch-conversion: no jump table).
 > **[Amended by ADR-0090 A4 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29; IMPLEMENTED and FROZEN 2026-12-01 (R0574).]** (A4.2; K3's sentence, the one K rule whose WORDS change) "EXACTLY FOUR ... formed in usbh_kbd_init and nowhere else" reads "EXACTLY FIVE: the four usbh_kbd_cb_* statics formed in usbh_kbd_init and usbh_ptr_cb_mout formed in usbh_ptr_init, and nowhere else"; the property it proves is unchanged. The text below is not removed.
  K3  CALLBACK CLOSURE. The function addresses formed in the K range (an adrp of a .text page with its add, or an adr) are EXACTLY the four static functions usbh_kbd_cb_key, usbh_kbd_cb_host,
      usbh_kbd_cb_emit and usbh_kbd_cb_tx, formed in usbh_kbd_init and nowhere else: the glue stores the key callback and the host sink (map, on_host, ctx) in usbh_state at init (SPEC 6.1, 6.2) and every later call LOADS
      them, so SPEC 6.4 (d) forms no address (Gate 2 attempt 1, C1); the unit objects form none. Consequence: the target of every indirect transfer counted by K2 is one of the four, by construction (no static storage
      exists in which another code pointer could live, K4, and no other address is formed), and the K range's call graph is closed over them.
  K4  NO STATIC STORAGE, NEUTRAL INCLUDES. Every section named .rodata*, .data* or .bss* of usb_kbd.o and of the four unit objects has size 0 (objdump -h; all state lives in usbh_state, SPEC 4.7-4.8);
      usb_kbd.c includes only U4's list, aminds/am_packet.h and the four unit headers, and names none of U4's forbidden names (uart0_, am_fb_, am_audio_, am_storage_, am_sd_, mmu_, am_pmu_,
      am_machine, pcie_rpi4, usb0_, smp_rpi4, mbox, g_mbox, and aminds/ other than am_packet.h). The unit objects' own includes (am_packet.h, am_keymap.h, the unit headers) are the same list by their source
      (T-STRUCT-K). am_keymap.o is not in this rule's list: what core 3 may read of it is THE EXCEPTION's alone.
  K5  FLAGS. The five objects of the K range were compiled with -fno-lto, -mno-outline-atomics, -fno-jump-tables, -fno-tree-switch-conversion, -fno-tree-loop-distribute-patterns and -fno-optimize-sibling-calls (read from
      the build's command lines); am_keymap.c with -fno-lto (so that THE EXCEPTION's two names are the source's and not an LTO clone's). [CONV: -fno-tree-loop-distribute-patterns stops a clear or copy loop of a unit from
      becoming a memset or memcpy call, which K1 would then fail; -fno-optimize-sibling-calls keeps a call through a pointer in tail position a blr (K2 counts both forms in any case); a K1 or K2 finding is resolved by a flag or
      a ratified clause, never by an edit of a unit]
  K6  THE UNION. U5 (system registers), U7 (cache maintenance), U8 (no exclusives, no LSE), U9 (no peripheral address) and U11 (never prints, never configures) hold over the UNION of the worker's range
      and the K range, unchanged; U2 is the assembly's and unchanged.
  K7  ADDRESSES FORMED. Every adrp of the K range that K3 does not own lies in usbh_state or usbh_dma (one past the end allowed) and none in .rodata, EXCEPT the one of THE EXCEPTION (the K range's only .rodata adrp, in
      am_keymap_modifier, into k_modifiers). HOW THE ADDRESS IS READ (attempt 2, N3): the check resolves adrp page + the lo12 of the consuming add or ldr within the leaf and requires the result in [k_modifiers, k_modifiers + 8]; a section-anchor form (-fsection-anchors) still resolves to k_modifiers; an anchor or immediate-folding that makes the count of adrps differ is a Gate 3 reading resolved by a flag (-fno-section-anchors for am_keymap.c) or a clause he ratifies, never by an edit of a unit; the cells (kbw, kbr, kbt) are reached through a pointer held in usbh_state, as the worker reaches the shared block through its argument pointer (U10's last clause).
  K8  THE STACK. U12's bound (4,096 bytes) over the call graph of the UNION, which the check BUILDS: nodes = functions; edges = direct branches, plus, for each function that holds an indirect transfer (K2), edges to the
      callbacks of ITS literal target set - a table written in the check: am_hid_report_feed -> {usbh_kbd_cb_key, usbh_kbd_cb_host}; the emit function of am_kbd_state -> {usbh_kbd_cb_emit}; am_packetizer_send ->
      {usbh_kbd_cb_tx} (the table is the glue's source read once at Gate 3 and pinned by T-KBD's tagging fakes; key and host share one C type, so the types do not separate them). The graph must be ACYCLIC (a cycle is a K8
      failure); the bound is the heaviest path of "sub sp" frames from usbh_worker_step to a leaf. The nested chain it covers, written out: am_hid_report_feed -> cb_key -> am_kbd_mcu_key -> emit -> cb_emit ->
      am_packetizer_send -> cb_tx (each callback's own subtree is in the path, which "the largest frame per site" of draft 2 did not count: Gate 2 attempt 1, C3); the cb_host variant (am_kbd_mcu_host); the mount, unmount and
      dead variants (am_kbd_mcu_attached / detached -> emit -> ...). DEAD's cycle is cut by K1's restriction on usbh_dead. The painted high-water mark stk= is a reader row (SPEC 17.3, HK5).
  K9  SELF-TEST. --selftest plants, in an in-memory copy of the inputs, one mutant per rule and per clause of the exception and requires its named rule AND NO OTHER to fail (except where the set is named): MK1 a bl to a function
      outside K1's list (expected {K1}); MK1b a bl uart0_putc in the K range (expected {K1, K6}: U11, like U11's own mutant); MK1c a second am_keymap.o function called from the K range ({K1}); MK1d usbh_dead called from usbh_kbd_dead's
      closure (expected {K1, K8}: the restriction and the cycle); MK2 a blr in usb_kbd.o (K2); MK2b a unit's indirect-transfer count changed (K2); MK2c a br xN in a function with no budget (K2); MK3 an adrp+add of a .text symbol outside
      usbh_kbd_init (K3); MK3b a fifth function address formed (K3); MK4 a .rodata section in a unit object (K4); MK5 a missing flag, one mutant per flag including -fno-optimize-sibling-calls and am_keymap.c's -fno-lto (K5); MK6 an
      msr in the K range (K6); MK7 an adrp of g_mbox (K7); MK7b an adrp from am_keymap_modifier into another .rodata object (K7); MK7c a second function of the K range forming an adrp into k_modifiers (K7); MK7d a store instruction planted in am_keymap_modifier (X3, the no-store clause: its own check id, not K1's); MK8 an inflated frame (K8);
      MK8b a cycle in the graph, a callback calling the function that holds its site (K8). The retained U1-U12 mutants (MU1-MU12 ...) are unchanged and run as before.

  THE EXCEPTION (THE SESSION'S CHOICE (A3-iv); Gate 2 attempt 1, B1; it needs his ratification as K1, K4 and K7 and D4's "no .rodata on core 3" are his rules).
   WHAT IS ADMITTED, exactly: (X1) one function of am_keymap.o, am_keymap_modifier, reached on core 3 by the direct call in am_hid_report.o's diff_modifiers; it is a LEAF (no bl, no b to another function, no indirect
   transfer; its frame counted in K8); (X2) one read-only object, am_keymap.c's static const uint8_t k_modifiers[8] (8 bytes of the .rodata of am_keymap.o), read by that function with plain loads through ONE adrp (+ add, or
   the load's offset) whose RESOLVED address (the adrp's page plus the lo12 of the consuming add or load within the leaf: an adrp alone is a 4 KiB page) lies in [k_modifiers, k_modifiers + 8] (one past the end allowed); and (X3, no store) the function holds no store of any kind: no instruction whose mnemonic begins with "st" (whatever the form: str*, stp, stur*, stnp, stlr*, stlur*, stxr*, SIMD st1-st4) and no atomic (ld<op>, cas*, swp*) (the check is the prefix and the names, not a list of forms; plain loads, ldar and ldxr are not refused). No other function of am_keymap.o or am_hostmap.o, and no other .rodata address, is admitted anywhere in the K range.
   WHY IT IS ADMITTED AND NOT REMOVED: the unit calls the function by name and no unit may be edited (SPEC 5.4; ADR-0034 A2.2 (3)).
   WHY IT IS SAFE ON CORE 3, point by point against what D4's rules exist to keep (every instruction core 3 executes belongs to an enumerated, ELF-checked set; it forms only allow-listed addresses; it touches no peripheral, no machine
   state and no other core's state but the cells; its stack is bounded): the object is CONSTANT BY THE CODE, not by the hardware: it is `static const uint8_t k_modifiers[8]` in am_keymap.c, the only function that names it is am_keymap_modifier, and that function's one memory access is one load
   (am_keymap.c:145-147) with NO store instruction (checked on the ELF, X3, MK7d), so no instruction of the K range can write it and no core-0 code names it. Nothing enforces this at run time: link.ld gives .rodata a
   PT_LOAD with FLAGS(4) (:20-34, :78) but says in its own words that the segments "carry no behaviour; they carry the linker's diagnostic" (:20-28), and mmu.c maps flat identity (mmu.c:10), so a store would succeed on either
   core: the property is the code's, not the MMU's. The read therefore touches no machine state and no other core's state and creates no sharing; the image is linked at a fixed address (link.ld:38, 0x80000) and nothing is relocated at run time, so the position-dependent adrp is the same
   form every .text address of the K range uses (K3); core 3 runs with core 0's own MAIR, TCR and TTBR0, MMU and caches on (smp_entry.S:154-175, the values core 0 cleaned into g_smp_param), so the load is an ordinary cacheable
   read of the image, in the regime in which core 3 already fetches its own code; the function forms no peripheral address (K6) and no .data or .bss address (K7). [REPO]
   THE ELF CHECK THAT PROVES NO OTHER EXCEPTION EXISTS: K1's closed list (the am_keymap.o member is exactly that one name, and it is a leaf); K7 (the K range's .rodata adrps are exactly one, inside am_keymap_modifier, resolving into the
   symbol k_modifiers, whose size in nm -S is 8); X3, the no-store clause (no store instruction in am_keymap_modifier); K4 (every .rodata*, .data* and .bss* of usb_kbd.o and of the four unit objects has size 0); K2 (the function holds no indirect transfer); K5 (am_keymap.c is -fno-lto). The mutants
   MK1c, MK7b, MK7c, MK7d (a store planted in am_keymap_modifier) of K9 each fail one rule.
   THE ALTERNATIVE WEIGHED AND REJECTED: core 0 builds the 8-byte table too, like the two 256-byte ones, and no exception exists. It cannot remove the dependency: the unit calls am_keymap_modifier by name, so a table in the cell needs a
   SECOND definition of that function on core 3 (a function of usb_kbd.o not named usbh_kbd_*, with a body the RP2040 does not run) AND the real one renamed out of am_keymap.o by a -D on that file's compile line (a duplicate
   symbol otherwise): three build and naming exceptions to avoid one, and the code core 3 runs for the unit's call would no longer be the unit's. The named exception is the smaller correct change, keeps the six units unedited, and
   leaves the function the RP2040 also runs as the function core 3 runs.

  U3, U4, U6 and U10 keep their text for the worker's range; their "range" is, from A3 on, the worker's range as defined above (it ends at the usbh_kbd_ entry points). U12's "the static chain from
  usbh_worker_step" reads over the union (K8). The frozen checks that see the worker are amended where they live: check_usb_worker.sh and usb_worker_scan.py (the K rows and mutants); the den and flip
  scans and check_cores_board_structure.sh pass UNCHANGED on the candidate's ELF.

A3.2 D2.2'S REFUSALS: R0568-6 LIFTED FOR AMINDS_USB_KBD (THE SESSION'S CHOICE (x); D2.2 item 2); RULE L'S CLAUSE (c) AMENDED BY NAME (D16.3)

 1. AMINDS_USB_KBD (SPEC 3) is a build option of ADR-0093, default OFF, defining AM_CORES_USB_KBD=1; it needs AMINDS_USB_HOST (R0573-1). Everything D2.2 says of AMINDS_USB_HOST stands for the image.
 2. R0568-6 (AMINDS_USB_HOST with AMINDS_CORE0_PROBE) reads from A3 on: "refused unless AMINDS_USB_KBD is ON": the condition is AMINDS_USB_HOST AND AMINDS_CORE0_PROBE AND NOT AMINDS_USB_KBD. The
    USB-host-only image keeps the refusal. Reason: the probe's "drain" slot is the instrument that measures what the wire costs core 0 (SPEC 10.5, HK6); it needs the probe and the wire in one image;
    the probe image is "the shipped configuration plus the probe" (CMakeLists.txt:316) and so remains one research instrument per image (the wire is not an instrument).
 3. R0568-1, -2, -3, -4, -5 and R0572-1 (EXT_DRIVES with USB_HOST) are not changed. R0568-4 (the board-hash image) is NOT lifted (his D3 a): see A3.3.
 4. D16.1's "the guest's input (UART0 from the RP2040); the virtual wire (P4); ... src/hal/usbhid/ (no Pi image links a unit before P4)" reads, from A3 on: true of every image built without
    AMINDS_USB_KBD; with it the guest's input is the wire (one source per image, ADR-0034 A5) and exactly the units and files of SPEC 3.10 are linked (R0566's M6 amended by name, SPEC 12.6).
 5. D16.3's clause (c), as R0568 SPEC 10.8 (c) writes it ("the functions reachable from enter_one_cck.part.0 and from the field loop's per-line hand-overs name no usbh_, usb0_ or smp_usb symbol"), is
    AMENDED BY NAME for AMINDS_USB_KBD: the reachable set may name the DATA symbol g_usb_cells (the wire's cells read by kbd_input_poll's inline body) and no function symbol of those prefixes. The
    amended form must hold on the candidate's ELF (SPEC 12.4). Clauses (a) and (b) of D16.3 are read on the candidate as R0568 reads them (SPEC 12.2): check_cck_structure.sh --verify and the strict
    comparison against B's F ELF, recorded; and whatever they read, the sitting's rule-L row on the candidate (boot 1) is a CRITERION (SPEC 12.2's reason: P4 changes core 0's per-line machine code by
    design, the script masks data addresses, so "SAME" is not read as "no cost"). D16.3's "WHAT THIS DOES NOT COVER" (the shared L2 and DRAM, core 3's broadcast maintenance) is the question the
    criterion asks; for the wire it adds one load of a cache line core 3 writes only per report. [CONV]

A3.3 THE BOARD-HASH IMAGE: NOTHING CHANGES IN R0573 (his D3 a, "a: rinvio a P6 (Recommended)", 2026-11-26; THE SESSION'S CHOICE (A3-iii) is only the wording of what stays)

 R0568-4 stays, and ADR-0090 D2.2's need of the flip core (R0568-2) stays: this amendment changes neither, and no board-hash image carries the wire in R0573. The facts [REPO]: R0568-2
 (src/hal/rpi4/CMakeLists.txt:858-859) makes AMINDS_USB_HOST need AMINDS_FLIP_CORE; refusal (16) of the same file (:733-734, "the hash image is built with the flip core off, so the board hash
 covers the machine R0544's Oracle boots compare", ADR-0084 D15.3, docs/adr/0084-flip-core.md:335) refuses AMINDS_FLIP_CORE with AMINDS_BOARD_HASH; R0568-4 is :864-865 ("the hash image must not be
 perturbed (ADR-0090 D2.2)"). A hash image with the USB host and core 3's worker is therefore a configuration WITHOUT a flip core, which exists nowhere.
 CORRECTION of revision 1 of this draft, found by the Gate 1 question check (docs/gate1/question_check_gate1.txt, D3 item 4): revision 1 said that image "needs two ratified decisions amended
 (D2.2 and ADR-0084 D15.3)". That was wrong. D15.3 PRESCRIBES a hash image without the flip core, which is what this configuration is, so D15.3 is KEPT and is not amended (annotated at most, because "the
 board hash covers the same machine as before" would be re-argued with a live core 3). The text that has to change, and at P6 rather than here, is ADR-0090 D2.2 only: its need of the flip core and its
 refusal with the hash image; and U1's wording "AFTER the core-2 branch" (docs/adr/0090-native-usb-host-stack.md:307), which in an image without a core-2 branch has nothing to follow. The code does not
 obstruct it: smp_entry.S:248-258 places core 3's branch under its own #ifdef AM_CORES_USB, independent of the #ifdef AM_CORES_FLIP branch before it.
 The Oracle-with-typed-input row of the milestone's acceptance (Roadmap v2.4 :441, "on Workbench 1.3's board-hash form") is read at P6, on P6's hash image (not on the image P6 ships); at R0573 the
 equivalent is shown on the host: the wire against the UART path on recorded frame streams yields identical events, counters and port records (SPEC 12.8); that the [BI] records are then those of the UART
 path is an inference from where ADR-0070 takes the record (after the bridge, D3, docs/adr/0070-board-hash-against-host-run.md:78-92), not a sentence of ADR-0070 [INF]. R-USB-HASHUSB (new) carries it,
 owner P6. The cost of the deferral: the configuration's failure to build, or an Oracle FAIL, is found at the milestone's last release.

A3.4 WHAT DOES NOT CHANGE

 ADR-0090 and A1, A2 but for the clauses above; U1-U12 for the worker's range (the wording of "the range" aside); D3 (the split and the handover; core 0's tables are a new step before B8, ADR-0093); D5 (the pace);
 D6.1 (the DMA block), D6.2 (the hand-over rules); D7-D9; D10; D11.1, D11.3; D13; D15's S2/S2b; the option's refusals not named above; every default image (D2.3: off is byte-identical, SPEC 3.8);
 the machine, the Oracle, the Frozen Reference; the Manifest and the Roadmap. D6.4's cell rule is applied (not amended) to the three new cells; D6.4, D6.3, D11.2-D11.4, D12, D13, D14.1, D14.3 receive
 their dated notes from ADR-0093's Amends table (SPEC 20 O1), not from this amendment.


RATIFIED TEXT THAT CHANGES (dated notes placed in docs/adr/0090-*.md at R0573's Gate 3, after ratification)
------------------------------------------------------------------------------------------------------------

| where | ratified text | change |
| status | Amendment A2 RATIFIED 2026-11-25 | a dated note: "Amendment A3 RATIFIED <date> (<his words>), text at <commit>" |
| D2 item 2 | "It is REFUSED with AMINDS_USB_PROBE, AMINDS_BOARD_HASH, AMINDS_CORES_K and AMINDS_CORE0_PROBE" ... "R0568-1..R0568-6" | note: "R0568-6 is lifted for AMINDS_USB_KBD only (A3.2 (2)); R0568-4 stays (A3.3)" |
| D4, the sentence introducing U1-U12 and U3's text | "over the code reachable from usbh_worker_step by direct branches"; "a function whose name begins usbh_ and which is defined in one of the four worker units" | note: "ends at the usbh_kbd_ entry points of usb_kbd.c, whose closure is the K range (A3.1)" |
| D4, after U12 | - | new rules K1-K9 and THE EXCEPTION (A3.1) |
| D4, U4's ".rodata size 0" and U10's "no adrp page lies in .rodata" | "every section named .rodata* in the four objects has size 0"; "no adrp page lies in .rodata" | note: "holds for the worker's range and for the K range's five objects but for THE EXCEPTION of A3.1: am_keymap_modifier's one 8-byte object" |
| D4, U12 | "the static chain from usbh_worker_step ... at most 4,096 bytes" | note: "over the union of the worker's range and the K range (K8)" |
| D16.1 | "the guest's input (UART0 from the RP2040); the virtual wire (P4); ... no Pi image links a unit before P4" | note: A3.2 (4) |
| D16.3 (c) / R0568 SPEC 10.8 (c) | "no usbh_, usb0_ or smp_usb symbol" | note: "g_usb_cells (data) is admitted by name for AMINDS_USB_KBD (A3.2 (5))" |
| conventions table | - | new rows: the K range and its five objects (A3.1); the callbacks (K3); the flag (K5) |
| Register | - | the rows below |
| spec (usb_host.md revision 7) | - | no revision: R0573's specs/usb_keyboard.md is its own text; the checks are amended where they live |
| AT | - | AT-1c (A3 ratified after a blind Gate 2, before its code) |


AMENDS / ANNOTATES
------------------

Amends ADR-0090: D2 item 2 (R0568-6, A3.2); D4 (the K range, K1-K9 and the exception, U3's clause, U4's and U10's .rodata clauses, U12's chain, A3.1); D16.1 and D16.3 (A3.2); the conventions table; the Register.
Annotates ADR-0090: D6.4 (the cell rule applied to kbw, kbr, kbt by ADR-0093); D11.4's note on "No SET_IDLE and no SET_PROTOCOL in P3" (they are sent in P4, ADR-0093; A2.6's register row closes).
Annotates ADR-0088: none needed (no subject added: HID 1.11 is admitted for "the boot keyboard (Appendix F), the class requests (SET_PROTOCOL, SET_IDLE, SET_REPORT)", ADR-0088:42; xHCI 1.2c for the
  OUT data stage).
Annotates ADR-0084: D15.3 is cited, not amended (A3.3).
Not amended: ADR-0089 and A1; ADR-0074, 0075, 0079, 0081; the Manifest; the Roadmap. (ADR-0075 D5 and ADR-0079 D2.3 are applied to three more cells; ADR-0090 D6.4 already amends the cell rule for four
  cells and ADR-0093 states the three it adds.)


REGISTER (rows this amendment opens, changes or closes)
-------------------------------------------------------

| row | class | owner | trigger |
| R-USB-KBD-RANGE (new) | the K range is a second range checked by additive rules; a unit that grows a call outside K1's closed list, or whose object gains storage, fails the check (the fix is a flag or a ratified clause, never an edit of a unit) | P5 (the mouse and joystick units join, or a third range) | P5's Gate 1 |
| R-USB-HASHUSB (new) | A3.3 (a): the board-hash image with the wire | P6 | the acceptance's Oracle row planned on P6's board-hash image (not the shipped one); ADR-0090 D2.2 and U1's wording amended there |
| R-DM-PROBE-L | unchanged: no rule-L criterion on the probe image (boot 2) | as recorded | as recorded |


CONSEQUENCES
------------

- The worker's rule set gains nine rules and one named exception and keeps twelve, with seventeen mutants more; the checker's cost is one more pass over five objects and one function.
- D4's "no .rodata on core 3" gains ONE named exception: an 8-byte read-only table read by one leaf function (A3.1 THE EXCEPTION). If he refuses it, the release returns to Gate 1 with the alternative he names (the rejected one is weighed there).
- The image grows by the glue and the units' text (a few kilobytes), by the cells (1,408 bytes of .bss) and nothing else, in the candidate image only.
- If he refuses A3.1 (A3-i): nothing of the SPEC's sections 3, 4, 7-13 changes; the units cannot run on core 3 under the unamended rule set, so the release returns to Gate 1 with the alternative he names
  (the relaxation (i) above, or another).
- If he refuses A3.2 (2): the probe row of S3a (boot 2) is dropped and HK6 is NOT-REACHED; rule L is read on the candidate alone.


REVISION LOG
------------

Draft 1 (2026-11-26): this text. Companions: specs/usb_keyboard.md (R0573), docs/adr_0086_a4_draft.txt, docs/gate1/domande.md (D3, D4), docs/gate1_record.md.
Draft 2 (2026-11-26): his D3 a applied; A3.3 rewritten (the false premise "two ratified texts must change" corrected: D15.3 untouched, the change P6 needs is ADR-0090 D2.2 and U1; refusals cited at
  src/hal/rpi4/CMakeLists.txt with their lines; "transport-blind" marked as an inference); A3.3 (b) removed (D3 b not chosen).
Draft 3 (2026-11-26, after the blind Gate 2 attempt 1, docs/gate2/review_1.txt): B1 the named exception for am_keymap_modifier and k_modifiers written into K1, K4, K7 and "THE EXCEPTION" with its ELF check and the
  alternative weighed; C1 K3 (callbacks stored at init); C2 K2 counts br as well as blr and K5 gains -fno-optimize-sibling-calls; C3 K8 builds the graph with per-function target sets and checks it acyclic; C12 K1's closed list of six
  worker functions and the usbh_dead restriction; mutants MK1c, MK1d, MK2c, MK7b, MK7c, MK8b added (seventeen in all). Dispositions: docs/gate1_record.md section 9.
Draft 4 (2026-11-26, after the blind Gate 2 attempt 2, docs/gate2/review_2.txt): N1 the safety argument of THE EXCEPTION no longer rests on the read-only PT_LOAD (link.ld:20-28 says the segments carry no behaviour; mmu.c maps flat): it
  rests on static const, one leaf with one load and no store (X1's no-store clause, new mutant MK7d, eighteen in all; draft 5 renames the clause X3), the fixed link address, core 3 on core 0's tables with MMU and caches on, and says the property is the code's, not the MMU's;
  N3 K7 states how the address is read (adrp page + lo12 within the leaf). Dispositions: docs/gate1_record.md section 10.
Draft 5 (2026-11-26, after the blind Gate 2 attempt 3, docs/gate2/review_3.txt): M3 X3 is the no-store clause's own check id and MK7d is tagged {X3}; M4 the check is any mnemonic beginning with "st" or any atomic (ld<op>, cas*, swp*), not a list. M1 and M2 (the status line's captures, the order of usbh_dead's publish) are in the specification and change no word of A3. Dispositions: docs/gate1_record.md section 11.


AMENDMENT A4 (R0574; RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)", draft 3; the draft is releases/R0574_USB_Mouse_Joystick/docs/adr_0090_a4_draft.txt, placed at Gate 3) - rule 2 gains a NAMED DEVICE (the Competition Pro is never asked for its report descriptor); the K range's second tenant (the mouse and the pad), by additions to its lists
======================================================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)" (releases/R0574_USB_Mouse_Joystick/docs/gate2/ratifica.md), draft 3, after the blind Gate 2 (two attempts, each PASS WITH CHANGES); IMPLEMENTED and FROZEN 2026-12-01 (R0574: his "a: congela e unisci (Recommended)", releases/R0574_USB_Mouse_Joystick/docs/gate5/risposte.md); placed 2026-11-29 at Gate 3 of R0574 from releases/R0574_USB_Mouse_Joystick/docs/adr_0090_a4_draft.txt, unchanged below this status; the dated notes of its table are applied inline above, in the project's form. R0573 is FROZEN and merged (merge b7e27f4c): A3 and ADR-0093 stand in main as drafted against, so the letter A4 holds and "A3.n", "K1".."K9", "D1".."D18" keep their numbers. The text "UNMERGED" in the next paragraph is the draft's own history. The draft's status line before the ratification read: "PROPOSED, draft 3 (2026-11-26; draft 1 went to the blind Gate 2 attempt 1, PASS WITH CHANGES, docs/gate2/review_1.txt; draft 2 to attempt 2, PASS WITH CHANGES, docs/gate2/review_2.txt; the changes of both are in the REVISION LOG), texts only: nothing was built, run or verified. Input of his ratification, BEFORE ANY CODE (ADR-0034 A2.4's sentence; Manifest 6.3), after the blind Gate 2 attempt 2 (a fresh Sonnet, given draft 2, specs/usb_mouse_joystick.md revision 2, R0573's texts named below, the ratified ADR-0090 with A1 and A2, ADR-0034 with A2, and not the drafter's reasoning). Placed, once ratified, at the end of docs/adr/0090-*.md as the section "AMENDMENT A4", below Amendment A3 (A1's, A2's and A3's form), with the dated notes of the table below placed inline at R0574's Gate 3."
DRAFTED AGAINST R0573's UNMERGED RATIFIED TEXTS at origin/r0573-gate0, head 85b390783b7120e3924d7a1cce171992d0514c18: ADR-0090 Amendment A3 draft 5 (docs/adr_0090_a3_draft.txt there; "A3.n", "K1".."K9", "X1".."X3" cite it),
  ADR-0093 draft 5, specs/usb_keyboard.md revision 5 ("KB-n.m"). A3 is R0573's: this amendment takes the next letter, A4, which is correct only if A3 lands first (R0572 -> R0573 -> R0574, serial, CONCURRENT_RELEASE_PROTOCOL
  rule 4). If R0573 is not merged first, or another ADR-0090 amendment lands, the letter changes and every "A3.n" is re-read (header note). "SPEC" = specs/usb_mouse_joystick.md revision 3, "MJ-n.m" its statements.
Date: 2026-11-26.
Release: R0574 (P5 of Native USB Input).
Form: an amendment of ADR-0090 in A1's, A2's and A3's shape: ratified text (A2.1 rule 2; D4's rule set as A3 extended it with the K range) corrected by the fact that P5 puts a second tenant's code on core 3 and names
  one device in a rule. Not a new ADR: the subjects are ADR-0090's. The new subject (the pointing and switch tenants of the virtual wire) is ADR-0093 Amendment A1's (docs/adr_0093_a1_draft.txt).
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (docs/gate0_research.md 5.5; Q10 a). NO DEVIATION. No subagent ran. The one place this text marks as arguable (A4-ii: whether the second tenant is a
  change of the rule set's LIST or of its CONTRACT) is stated in A4.2 with the test the text applies to itself; the milestone's named escalation (a third range, or a changed K rule meaning) was NOT hit.
Grades: [PRIMARY], [REPO], [OBS], [INF], [CONV], [INHERITED] as the specification's.
His decisions that bind it (premises, not reopened): ADR-0090 RATIFIED 2026-11-23, A1 2026-11-24, A2 2026-11-25; ADR-0034 Amendment A2; R0573's A3 and ADR-0093 (RATIFIED 2026-11-26, not merged);
  his D1 a, THE AUTHORITY OF A4.1: "a: mai la richiesta (Recommended)" (2026-11-26, docs/gate0/risposte.md), with the option's text as put to him: "Il Pi non chiede mai il descrittore a quel joystick, nemmeno al primo
  avvio: resta 0079:181C con il descrittore salvato, come fa oggi il Pico (C-PAD3, e la tua Q6 a ...). Cambia una regola ratificata (ADR-0090 A2.1 regola 2) con un dispositivo nominato; gli altri joystick come oggi, piu'
  i byte del descrittore scritti nel log. Prezzo: un clone con lo stesso codice ma un altro descrittore sarebbe letto male; il primo avvio a freddo si prova nella seduta."; his D2 a "a: una release (Recommended)".
What is NOT yet his and is put to him with this text: the NAMED DECISIONS of the section "DECISIONS PUT TO HIM BY NAME" below (A4-N1 to A4-N6), A4-ii (the K range's second tenant as additions to lists, A4.2), the mechanism of the named
  skip (A4.1's cell and magic), the records of A4.3. His question E1 is ANSWERED: "a: solo Competition Pro (Recommended)" (docs/gate1/risposte.md, 2026-11-26), with the price he accepted ("gli altri joystick arrivano in una release
  prima della fine della milestone", registered as R-USB-OTHERPAD); A4 is written under it (A4.2 notes what b would have added).


CONTEXT
-------

1. WHAT RULE 2 SAYS TODAY (ratified, A2.1): behind a TT a STALL on GET_DESCRIPTOR(HID report) takes the wait-for-disconnect path (up to USBH_DROP_MS = 1 s); if the device leaves, "rd=dropped cc=6", its VID:PID is added
   to the DROPPED LIST (never asked again in that boot), the slot is removed and the port re-enumerated at its next attach "without the request (rd=skip)". The list is RAM, learned at runtime, empty at every boot
   (usb_enum.c: usbh_drop_add at :573, :1226, :1266; the list S.dropped, usb_host.h). [REPO]
2. WHAT S2b SHOWED [OBS releases/R0568_USB_Enumeration/docs/gate4/s2b_usbh_records.txt]: the Competition Pro (0079:181C, 123-byte report descriptor on a PC, R0472) left the bus at its report-descriptor request
   (#29-#31) and returned by itself as 0738:2217 with a 49-byte descriptor of which only the length and a byte sum are on record (#34-#35); on the replug, with the learned list holding 0079:181C, the request was skipped
   (#57) and the device stayed 0079:181C for 355 s (#57-#95). Four enumerations that made the request ended in the switch, four that did not stayed on the bus. THE CAUSE IS NOT ESTABLISHED (association, not cause).
3. WHAT THE RP2040 DOES [REPO firmware/rp2040/src/main.c:128-274, 513-514; src/hal/usbhid/am_pad_quirk.c]: for this one VID:PID it never asks for the report descriptor (C-PAD3, R0472, ratified 2026-10-03), claims the
   interface with its own driver and walks the stored descriptor. ADR-0034 A2.2 (3) carries that duty to the Pi's glue by name: "the Competition Pro's application driver, which claims its VID:PID and walks the stored
   descriptor (R0472 C-PAD3; main.c:156-274, the driver and its registration hook)".
4. WHAT P5 ADDS TO CORE 3: the mouse converter and the pad's decoder (am_mouse_report, am_pad_report: unedited units) and one glue file, usb_ptr.c, with eight entry points; all of it is code R0573's K range
   (A3.1) was built to hold and does not yet list.


DECISIONS
---------

A4.1 RULE 2'S NAMED DEVICE (HIS D1 a; SPEC MJ-7.2-7.4, MJ-4.2-4.5)
 A2.1 RULE 2 gains ONE PARAGRAPH, placed after the rule's last sentence ("THE SESSION'S CHOICE (A2-iv): the TT condition; if he removes it, every device's report STALL waits 1 s (N41 then changes, K80 is dropped)."):
   "NAMED DEVICE (A4, R0574; his D1 a, 'a: mai la richiesta (Recommended)', 2026-11-26). The Speedlink Competition Pro Extra USB, VID:PID 0x0079:0x181C - the identity of am_pad_quirk.h's
    AM_PAD_QUIRK_CPRO_VID and AM_PAD_QUIRK_CPRO_PID, which core 0 publishes to the worker in the cell ptt - is NEVER asked for the report descriptor of any interface, at any enumeration of any boot, the first
    included: at E15 the request is not made for an interface of a device whose VID:PID is the named one; the HID record reads 'rd=named' where a learned skip reads 'rd=skip'; the device is not added to the learned
    list (it needs no entry). The named device's interface is driven from the stored descriptor (ADR-0034 A2.2 (3): 'the Competition Pro's application driver, which claims its VID:PID and walks the stored
    descriptor'). The learned list, the late drop and the one-second wait are UNCHANGED for every other device. The named identity is consulted only when ptt carries its magic (A4.1 item 3)."
 1. WHERE IT ACTS: usbh_enum_e15_next's test `if (usbh_dropped(vidpid))` (usb_enum.c:909) becomes `if (usbh_dropped(vidpid) || usbh_named(vidpid))` under AM_CORES_USB_PTR (the OFF text unchanged: R0574's T-ID). The branch taken is the
    existing one (the HID record, the interface counter), with the new record kind USBH_HID_NAMED for the log (A4.3). U7's text ("the Competition Pro's case", the wait of up to 1 s for a disconnect) is ANNOTATED, not
    changed: the named device never reaches it; every other device does, as ratified.
 2. WHAT MAKES THE RULE A SINGLE-SOURCE RULE: the worker's range includes no project header (U4) and spells no VID:PID literal; usbh_named reads ptt.vid and ptt.pid, which core 0 writes from am_pad_quirk.h's two macros
    (MJ-4.4): the identity has ONE source. usbh_named is a static of usb_enum.c in the worker's range and reads the cell through S.cells, the pointer the worker already holds (U10's last clause: "the shared block only
    through its argument pointer"); it forms no .rodata address and adds no worker function to K1's list.
 3. THE CELL AND ITS MAGIC (SPEC MJ-4.2-4.5): usb_cells_t gains ptt (128 bytes at 10,368 under AM_CORES_USB_PTR): magic 0x50545431 "PTT1" (stored by core 0 with stlr AFTER the table and BEFORE ctl.start), state (1 ok,
    2 the walk of the stored descriptor failed), vid, pid, maplen, map[64] (the bytes of the am_pad_map_t). If the magic is wrong or the maplen differs from core 3's sizeof, the pad is DISABLED, the named skip is NOT
    consulted (the device is then asked, as before this amendment: FP15), and one note what=ptt records it. Reason: an unwritten cell reads zero, and the visible state is better than a silent one (kbt's reason,
    R0573 KB-4.5). The cell is written by core 0 because the walk and the stored 123-byte descriptor are core 0's: am_pad_quirk.c's table is a .rodata object that K4 keeps off core 3 (A4.2).
 4. THE EVIDENCE THE RULE RESTS ON [OBS; the question check, docs/gate0/question_check_gate0.txt, items 1-9]: 355 s stable under rd=skip (S2b #57-#95); 215 s of play under the RP2040 (R0472 sitting 3) and the Shinobi
    session (R0565 boot 1) with the request never made; four requests, four switches. The rule is therefore a WORKAROUND of an unexplained association, by the route the RP2040 took, and says so: R-USB-CPRO-CAUSE.
 5. THE PRICE HE ACCEPTED (his D1 a text): "un clone con lo stesso codice ma un altro descrittore sarebbe letto male": a device with this VID:PID and another descriptor would be decoded with the stored one. And the
    cold first boot of the named device without the request is proved only at the sitting (HP2; S2b's skip was a replug).
 6. ALTERNATIVES CONSIDERED [G0 4.4]: (b) the rule as it is (his option b): the first enumeration of every boot asks, loses the device for about 270 ms and returns it as 0738:2217, whose descriptor is not on record and
    which the project cannot read: a further sitting to print it and a release to map it, with a replug returning the device to a working identity meanwhile; (c) reading 0738:2217's descriptor first (D-B): needed anyway for
    any generic pad, not for this device if (a) is taken; (d) doing nothing: the joystick dead on the first enumeration of every boot, WORSE than the RP2040 today, against "the same devices as today" (Q6 a).
 7. OTHER JOYSTICKS (his D1 a: "gli altri joystick come oggi, piu' i byte del descrittore scritti nel log"): every other class 3/0/0 interface is requested as P3 requests it (rule 2 and the late drop unchanged), its report descriptor's bytes are WRITTEN TO THE LOG (SPEC MJ-9: record type RDESC, 16 bytes a record, at most 16 records an interface, the first 256 bytes, the total length in every record, a sum identity with the
    existing HID LEN record), and it is not driven (his E1 a, answered; R-USB-OTHERPAD).
 8. THE CONDITIONAL IN THE PARAGRAPH (named decision A4-N1; Gate 2 attempt 1's D-2). The paragraph he ratifies says "NEVER asked ... consulted only when ptt carries its magic": a "never" with ONE exception, a defect of the build:
    if the cell ptt does not carry its magic (or its maplen disagrees with core 3's sizeof), usbh_named is false and the device IS asked and leaves (FP14, FP15). REASON: the identity has ONE source, am_pad_quirk.h, which the
    worker's range may not include or spell (U4, U10), so it reaches the worker only through the cell; with no valid cell the rule has no name to consult, exactly as kbt's keymap has no table; the alternative (a VID:PID
    literal in the worker's range) is the duplication the cell exists to avoid. THE EXCEPTION CANNOT REACH A DELIVERED IMAGE UNNOTICED: the cell's absence is a note (what=ptt) and pd_map 0, and the sitting's reader FAILs on no
    "rd=named" at the Competition Pro's first enumeration (SPEC MJ-16.3). He ratifies the "never" with this exception, or asks for the unconditional form (and the literal).
 9. THE ACCEPTANCE THIS RULE IS HELD TO (named decision A4-N2; Gate 2 attempt 1's C4 and D-3; SPEC AT-8, MJ-16.6). The rule exists so that the joystick works on the FIRST enumeration of every boot (item 6 (d) rejects the
    alternative of a joystick dead there as worse than the RP2040 today). It is therefore held to that: a cold boot in which the Competition Pro SWITCHES IDENTITY ANYWAY (a dev record with vid 0x0738: HP2 REFUTED, FP21) is a
    FAIL of P5, even if replugging restores the joystick; the refutation is recorded as the finding and the next release decides (R-USB-CPRO-CAUSE). The first draft passed that case "for the joystick's reading", which
    contradicted item 6 (d); the alternative (a ratified carve-out, "the joystick may need a replug on a cold boot; P6 does not freeze the default until it is closed") is NOT taken and is his to choose instead.

A4.2 THE K RANGE'S SECOND TENANT: ADDITIONS TO LISTS, NOTHING ELSE (THE SESSION'S CHOICE (A4-ii); D4, A3.1; SPEC MJ-5)
 THE TEST THIS TEXT APPLIES TO ITSELF: A3.1's rules K1-K9 and the exception X1-X3 are kept word for word. Each rule's LIST is extended by the entries below. A change of CONTRACT would be: a new rule, a rule relaxed, a
 new exception, a third range, a K rule whose meaning (what it proves) changes. None is needed; the milestone's named escalation ("a third worker range or a changed K rule meaning" goes alone to the escalation agent) is
 NOT hit; if the blind Gate 2 reads one of the deltas below as a change of contract the release returns to Gate 1 with that finding alone. The units were READ in full for this test (the lesson of R0573's review_1 B1,
 which found its first rules failed by the unmodified units): am_mouse_report.c (140 lines), am_pad_report.c (206 lines) and am_hid_mount.c (as R0573) hold no static or global object, no table, no string, no jump
 table, and no indirect call but the four through am_mouse_report's `out` pointer (SPEC MJ-5.4, MJ-5.8).
 The entry points: the worker's range ENDS at a direct call to any function named usbh_ptr_* and defined in usb_ptr.c (A3.1's sentence gains "or usbh_ptr_"): usbh_ptr_init, usbh_ptr_mount, usbh_ptr_unmount,
 usbh_ptr_report, usbh_ptr_dead, usbh_ptr_arm_ok, usbh_ptr_hold_poll, usbh_ptr_tick (eight; SIXTEEN with A3's). Objects of the K range: A3's (usb_kbd.o, am_hid_report.o, am_kbd_state.o, am_packetizer.o,
 am_hid_mount.o and the one function am_keymap_modifier) plus usb_ptr.o, am_mouse_report.o, am_pad_report.o. am_hid_descriptor.o, am_pad_quirk.o and the rest of am_keymap.o and am_hostmap.o are CORE 0's.
 > **[Amended by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.3, A5.2; Amends row "A4.2 K1's explicit refusal and the sentence ... are CORE 0's") In an image built with AMINDS_USB_PAD am_hid_descriptor.o and am_hid_select.o (the Pi-only piece in src/hal/rpi4/) join the K range: the sentence above and K1's explicit refusal below no longer name am_hid_descriptor.o and name am_pad_quirk.o alone (the one reversed sentence of A5; the property K1 proves, a closed call graph, is unchanged); for every other image, the PTR-only one included, both stand word for word. The text below is not removed.
 > **[Amended by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01; IMPLEMENTED and FROZEN 2026-12-01 (R0576).]** (A5.3; Amends row "A4.2 K1, K2, K4, K5, K8, K9") The lists below grow, for an image built with AMINDS_USB_PAD only (the checker selects them by the option; every other image keeps A4.2's lists word for word): K1's targets gain the functions of am_hid_descriptor.o and am_hid_select.o (the closed list of six worker functions unchanged); K2: the two new objects hold no indirect call and usb_ptr.o's literal total is unchanged; K4 and K5 extend to am_hid_select.o and am_hid_descriptor.o; K8's graph gains usbh_ptr_pad_walk -> {am_hid_select, am_hid_select_project, am_hid_descriptor_walk}; K9 gains MK1h, MK2f, MK4c, MK4d, MK5c, MK8f, MK8g and MK1e INVERTED (an expected empty set) for the PAD image; the entry points are seventeen. Every K rule keeps its meaning. The text below is not removed.
  K1  the targets gain: the functions of usb_ptr.o, am_mouse_report.o, am_pad_report.o. The closed list of six worker functions is UNCHANGED (usb_ptr.o uses a subset). K1 gains the explicit refusal of a function of
      am_hid_descriptor.o or am_pad_quirk.o. The restriction on usbh_dead gains the entry points usbh_ptr_mount, usbh_ptr_unmount, usbh_ptr_report, usbh_ptr_tick, usbh_ptr_hold_poll (it feeds the mouse's parked report, SPEC MJ-8.10) as the only callers beside A3's three (their place in usbh_worker_step, each under its own S.phase != USB_ST_DEAD test: SPEC MJ-8.4), never a callback
      and never usbh_ptr_dead's or usbh_kbd_dead's closure. The glue calls no clock: the tick receives `now` and the two periods from the worker (SPEC MJ-6.5).
  K2  the unit objects with budgets gain: am_mouse_report_feed (three calls through the pointer `out`), am_mouse_report_floor (one); am_pad_report_to_sw and usb_ptr.o have none. The counts are read from the compiled
      objects at Gate 3 and written into the check as A3's are; the rule stays "calls through pointers", counted whether blr or br.
  K3  the function addresses formed are exactly FIVE: A3's four in usbh_kbd_init and usbh_ptr_cb_mout in usbh_ptr_init; the glue stores it in usbh_state and later calls LOAD it (A3's C1 lesson). THE ONE RULE WHOSE SENTENCE
      CHANGES (Gate 2 attempt 1, 1.1): A3.1's K3 reads "EXACTLY FOUR ... formed in usbh_kbd_init and nowhere else"; it becomes "EXACTLY FIVE ...: the four usbh_kbd_cb_* statics formed in usbh_kbd_init and usbh_ptr_cb_mout formed in
      usbh_ptr_init, and nowhere else". What the rule proves (every indirect target is a glue static, formed once at init, loaded elsewhere) is unchanged: a list of locations grows.
  K4  the objects whose .rodata*, .data*, .bss* have size 0 gain usb_ptr.o, am_mouse_report.o, am_pad_report.o; usb_ptr.c includes U4's list, aminds/am_packet.h and the unit headers of its units (am_mouse_report.h,
      am_pad_report.h, am_hid_descriptor.h for the type am_pad_map_t only, am_hid_mount.h, am_packetizer.h, am_kbd_state.h for am_kbd_out_t). The 123-byte stored descriptor stays in am_pad_quirk.o, core 0's, and the
      map crosses to core 3 by the cell (A4.1 item 3): R0573's method for the keymap, applied to a second table; NO NEW EXCEPTION.
  K5  the three new objects carry A3's flag list; am_hid_descriptor.c and am_pad_quirk.c (core 0's) carry the default flags.
  K6  the union rule extends to the three objects, unchanged.
  K7  addresses formed: usb_ptr.c reaches the cells and the state through pointers held in usbh_state; the exception's one .rodata adrp is unchanged and not extended.
  K8  the stack graph gains usbh_ptr_report -> am_mouse_report_feed -> {usbh_ptr_cb_mout} -> am_packetizer_send -> {usbh_kbd_cb_tx}; usbh_ptr_tick -> am_mouse_report_floor -> {usbh_ptr_cb_mout}; usbh_ptr_hold_poll -> am_mouse_report_feed -> {usbh_ptr_cb_mout}; usbh_ptr_report -> am_pad_report_to_sw (a leaf) and -> am_packetizer_send; every usb_ptr.o entry point -> usbh_kbd_publish, usbh_kbd_free, usbh_kbd_stage_guard (leaves); the table of literal targets gains am_mouse_report_feed -> {usbh_ptr_cb_mout} and am_mouse_report_floor -> {usbh_ptr_cb_mout}; the graph stays acyclic (the
      callback calls only am_packetizer_send); the bound is U12's 4,096 and the heaviest path is expected to remain the keyboard's; Gate 3 reads the frames.
  K9  the self-test gains one mutant per delta (FOURTEEN): MK1e (a call to am_hid_descriptor_walk from usb_ptr.o), MK1f (a call to am_pad_quirk_cpro), MK1g (usbh_dead from usbh_ptr_dead's closure: {K1, K8}), MK2d (a blr in
      usb_ptr.o), MK2e (feed's count changed), MK3c (a sixth address), MK3d (the callback's address formed in a report path), MK4b (a .rodata in am_pad_report.o), MK5b (one per flag and object), MK6b (an msr), MK7e (an adrp
      of g_mbox), MK8c (an inflated frame), MK8d (a cycle), MK8e (a cycle through usbh_ptr_hold_poll: the callback calling it): each failing its named rule and no other unless named.
 THE THREE EXTERN HELPERS OF usb_kbd.c (Gate 2 attempt 1, C2; SPEC MJ-8.3, MJ-5.2): usbh_kbd_publish (made extern; still noinline and still found by name by KB-12.5), usbh_kbd_free and usbh_kbd_stage_guard (new) are extern
 functions of usb_kbd.o named usbh_kbd_*, in the K range (callees of the keyboard's entry points and of usb_ptr.o) and NOT entry points: the worker's range calls the sixteen entry points only. A3.1's sentence "defines extern
 functions all named usbh_kbd_*; EIGHT of them are the K range's ENTRY POINTS" already admits non-entry extern functions; this amendment lists the three. No K rule changes by their linkage; KB-12.5's ELF check gains one row
 (usbh_kbd_free: an ldar, no stlr, no exclusive or LSE) and reads usbh_kbd_publish as a global symbol.
 (His E1 was answered a. Had it been b:) am_hid_descriptor.o would join the K range (K1's list, K4, K5, K8's frames; the walk has loops and switch statements, no function pointer), the K list stays a list change and its tests are
 heavier (SPEC MJ-20.2); Gate 2 is redone for those clauses.
 CONSEQUENCE STATED: the amended check_usb_worker.sh and usb_worker_scan.py (and their --selftest) are the only edits of the frozen checks; the den and flip scans and check_cores_board_structure.sh pass UNCHANGED on the
 candidate's ELF, as for A3.

 > **[Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.2; SPEC TP-7.11; A7 Amends row "A5.3 (K lists), A4.2") NOT amended: R0578 adds no entry point, no call, no function address and no static or global object to the K range (the new code is inside usb_ptr.o's existing static always_inline helpers); the candidate's ELF checks are run unchanged and their result is in releases/R0578_USB_Two_Players/docs/gate3_record.txt. The text above is not removed.

A4.3 THE LOG: RECORDS APPENDED (SPEC MJ-12.1, MJ-9)
 USBH_REC_RDESC (after USBH_REC_EPST): the descriptor bytes of a class 3/0/0 interface whose request was made: a = (interface << 8) | chunk, b = total length, c..f = 16 bytes little-endian; at most 16 records an
 interface; printed `[USBH] rdesc slot=<n> if=<i> off=<o> len=<L> hex=<digits>`. USBH_HID_NAMED (after USBH_HID_SKIP), printed "rd=named". USBH_NOTE_PTT, USBH_NOTE_PTRPROTO, USBH_NOTE_PTSTAGE (after R0573's KBT,
 KBDPROTO, LED, KBSTAGE); USBH_WHY_PTR (after USBH_WHY_KBD, before USBH_WHY_N). Existing values unchanged, so earlier captures stay readable. ADR-0090 D14.1's list of record types is annotated.

A4.4 WHAT A4 DOES NOT CHANGE
 U1-U12 for the worker's range; A3.1's exception X1-X3; D2.2 (the flip core, the hash image: P6's); R0568-4; D6.1 (the DMA block); D12; D13 (a disarm unmounts a mouse or pad pipe like a keyboard's: R0573's KB-9.3 text
 read for the new kinds, SPEC MJ-6.9); D16.3's clause (c) as A3.2 amended it; the Frozen Reference and the Oracle.

A4.5 THE MOUSE'S SET_PROTOCOL (named decision A4-N6; Gate 2 attempt 2, N-5; SPEC MJ-6.1, MJ-6.3, MJ-18.2 (c))
 R0573's E18 (KB-7.1, KB-7.5: the request SET_PROTOCOL(boot) before the keyboard is driven) gains the condition cls == {3, 1, 2}: a boot MOUSE interface is also sent SET_PROTOCOL(boot) and is driven only if it completes. The outcome
 rules are R0573's word for word with the mouse's names (SPEC MJ-6.3): a completion drives the mouse; any other completion code takes the existing rule (one retry, then the device is abandoned); a STALL is NOT retried: the interface
 is not driven as a boot mouse, the device is kept, the note what=ptrproto and a HID skip record say so. REASON FOR THE STALL RULE: it is what usbh_ctl_result_retry does for every STALL (its test `cc != CC_STALL && C.try_ == 0u`,
 usb_enum.c:652, inside :644-659 [REPO]), R0573's E18 does the same for the keyboard, and HID 1.11 (Appendix G, 7.2.6) says nothing of what a host does after a STALL. THE PRICE, stated: behind the transaction translator a
 transaction error is reflected as a STALL, so one transient fault at this one request can leave the board's one mouse silent for the whole session. If the sitting shows that (HP1 REFUTED), the answer is a corrective release that
 may add ONE retry on STALL to BOTH E18s (the keyboard's and the mouse's); this amendment does not add it, because R0573's E18 is ratified without it. It is a decision of the session, not a rule of the specification he can read off,
 and it is a single point of failure, so it is his to ratify or change.


DECISIONS PUT TO HIM BY NAME (Gate 2 attempt 1's list D-1..D-9; each stated plainly with its reason, so that the ratification sheet can list them; the session's choice is shown, his to ratify or change)
------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
A4-N1  The paragraph of rule 2 as drafted, INCLUDING its one conditional ("consulted only when ptt carries its magic": a "never" with a build-defect exception). Reason: A4.1 item 8. (D-2)
A4-N2  The acceptance: a cold boot in which the Competition Pro switches identity anyway is a FAIL of P5 (AT-8; no carve-out). Reason: A4.1 item 9, item 6 (d). (D-3)
A4-N3  The K range's second tenant as additions to LISTS (A4.2), with the one K3 sentence re-worded and the three extern helpers of usb_kbd.c; the milestone's escalation (a third range or a changed K rule meaning) is not hit.
       Reason: every rule keeps its meaning word for word; the units were read in full (SPEC MJ-5.8). (D-9, 1.1)
A4-N4  The conventions the texts inherit and he owns (SPEC MJ-19): the mouse's CPI 1000 (AM_MOUSE_DEFAULT_CPI), the hat's value-to-direction origin, the quarter-travel threshold (C-PAD2) and "the first two buttons in descriptor
       order" (C-PAD1), the port pair (AM_PTR_PORT 0 = J12 mouse, AM_SW_PORT 1 = J11 joystick). Nothing new is asked of him: none has a primary source; each is named [INHERITED] with its owner and its register row
       (R-USB-PTR-CPI, R-USB-HATORIGIN). Reason: P5 changes none of them (the units are unedited) and says so rather than let them read as sourced. (D-8)
A4-N5  The price of his E1 a, which this amendment carries: only the Competition Pro is driven; every other class 3/0/0 interface is counted and its descriptor bytes are written to the log; the other joysticks are owed by a later
       Native USB release before the milestone closes (R-USB-OTHERPAD). (D-1, answered)
A4-N6  The mouse's SET_PROTOCOL: the mouse is driven only if its SET_PROTOCOL(boot) completes; a STALL is not retried; one transient fault behind the transaction translator can silence the mouse for the session; a corrective release
       may add one retry on STALL to both E18s (the keyboard's and the mouse's). Reason: A4.5; R0573's E18 does the same for the keyboard. (Gate 2 attempt 2, N-5)
(The decisions of ADR-0093 A1 - the duties on the wire, the pad's lack of them, the shared publisher, the pending slot - are listed in that amendment.)


AMENDS / ANNOTATES (dated notes placed in the amended texts at R0574's Gate 3, after ratification: "Amended by ADR-0090 A4 (R0574), RATIFIED <date> (<his words>); placed <date>.")
-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

| ADR / text | clause | what changes | why | form |
| ADR-0090 A2.1 | RULE 2 (D11.4, E15) | one paragraph: the NAMED DEVICE, quoted whole in A4.1 | his D1 a | amendment (a change to a rule of his) |
| ADR-0090 | D11.4 and U7 ("the Competition Pro's case") | the named device never reaches the 1 s wait; every other device does | A4.1 item 1 | annotation |
| ADR-0090 | D4 U3 (the worker's range ends at the usbh_kbd_ entry points, A3) | gains "or usbh_ptr_" | A4.2 | amendment (A3's sentence extended) |
| ADR-0090 A3.1 | K1, K2, K3 (its sentence), K4, K5, K8, K9 and "The K range" paragraph (three extern non-entry functions of usb_kbd.c) | the lists of A4.2 | A4.2 | amendment (A3 is unmerged at drafting: the dated note is placed in A3 as A3 stands after R0573's merge) |
| ADR-0090 | D6.4 (g_usb_cells) | the block gains ptt (10,368 -> 10,496 bytes under AM_CORES_USB_PTR) and stat.pt[29] | A4.1 item 3 | amendment (ADR-0075 D5 amended again, for one more multi-line cell: Amends row 11's rule) |
| ADR-0090 | D14.1 (record types), D14.3 (the status line) | A4.3's appended values; the " pt:" and " pd:" tokens | SPEC MJ-12 | annotation |
| ADR-0090 | D6.3 (usbh_state) | gains the pointing glue's state, about 200 bytes; % 128 holds | SPEC MJ-4.8 | annotation |
| ADR-0034 | A2.4 row "A1.2 (13) and (16) and the other glue duties" | the pointing and switch duties of A2.2 (3) are CARRIED by P5's glue (SPEC MJ-6.5, MJ-7); the row is closed | A2.4 names it P5's | annotation (words in ADR-0093 A1's table) |
| ADR-0034 | A2.2 (3), "the Competition Pro's application driver" | realised on the Pi by A4.1 (the named skip, the cell, the stored descriptor walked on core 0) | A2.2 (3) | annotation |
| ADR-0034 | A1.2 (13) and (16) ("while a device is attached") | read as the pointing device's duties (the code's and A2.2 (3)'s reading); the pad carries neither: ADR-0093 A1 item 4, an ARGUABLE POINT | SPEC MJ-7.14 | annotation |
| ADR-0090 | D2 (options), D2.4 (the banner), D5 | the option AMINDS_USB_PTR, refusal R0574-1, the token " usb-ptr=on" (by ADR-0093 A1) | SPEC MJ-3 | cited |
| ADR-0090 A3 (R0573's KB-7.1, KB-7.5) | E18's condition | gains cls {3, 1, 2}: the mouse is sent SET_PROTOCOL(boot) and driven only if it completes; a STALL is not retried (A4.5, A4-N6) | SPEC MJ-6.1, MJ-6.3 | amendment (A3 is unmerged at drafting: the dated note is placed in A3 as A3 stands after R0573's merge) |
| R0566's M6, R0568's check_usbh_refusals.sh | rows | amended where they live (SPEC MJ-11.6, MJ-11.7) | A2.4 | amendment of the checks |
Not amended: ADR-0088, ADR-0089, ADR-0070, ADR-0084, ADR-0086, ADR-0091, ADR-0092, ADR-0093's D1-D18 (by ADR-0093 A1), the packet frame and codes, the Manifest, the Roadmap.


CONVENTIONS (each constant with its reason; No Magic)
-----------------------------------------------------

| name | value | reason | where |
| ptt.magic | 0x50545431 "PTT1" | an unwritten cell reads zero; the state is visible | A4.1, MJ-4.3 |
| the named identity | 0x0079:0x181C | am_pad_quirk.h's macros, the Speedlink Competition Pro Extra USB; his D1 a | A4.1, MJ-4.4 |
| ptt size | 128 bytes, at 10,368 | one multi-line cell after kbt; the map is 48 bytes by hand count | MJ-4.2, MJ-4.5 |
| stat.pt | 29 words | 116 of the 208 bytes left by kb[21] | MJ-4.7 |
| the dump | 16 bytes a record, at most 16 records an interface | the 49-, 123- and 177-byte descriptors in question fit; the ring has 256 records | MJ-9.1 |
| the macro / the option | AM_CORES_USB_PTR / AMINDS_USB_PTR | begins AM_CORES: the frozen-view check resolves it OFF | MJ-3.1 |
| the refusal | R0574-1 | USB_PTR needs USB_KBD (and so USB_HOST) | MJ-3.2 |
| the banner token | " usb-ptr=on" | after " usb-kbd=on", before " disk=" | MJ-3.5 |
| the entry points | eight usbh_ptr_* | the worker's range ends at them | A4.2 |
| the one callback | usbh_ptr_cb_mout | the mouse converter's `out` | MJ-5.5 |


REGISTER (rows)
---------------

R-USB-KBD-RANGE (R0573's): CLOSED by A4.2. R-USB-CPRO-CAUSE (new): why the device changes identity is not established; the named skip works around it; trigger FP21's signature or a primary source. R-USB-OTHERPAD (new, from his E1 a): joysticks other than the named one are not driven on the Pi; their descriptors are in the log; owed by a later Native USB release before the milestone closes (his price); trigger that release or a second joystick wanted. R-USB-HATORIGIN, R-USB-PTR-CPI, R-USB-PTR-MULTI, R-USB-PTR-DROP: SPEC 17.


CONSEQUENCES
------------

- Rule 2 is no longer one rule for every device: it carries one name. The named device is a CONSTANT of am_pad_quirk.h, published to the worker by a cell: adding a second named device is a new amendment, not an edit.
- A clone with the named VID:PID and another descriptor would be decoded wrongly (his stated price). A device that is NOT the named one but switches identity at the request (the problem the rule solves for one device)
  is not helped; its descriptor is at least printed in the log.
- The K checker gains rows and mutants and nothing else; R0573's rules keep their meaning.
- If the sitting shows the named device switching anyway (FP21), HP2 is REFUTED, the boot is a FAIL of P5 and the rule does not decide the question; the next release must (SPEC AT-8, MJ-16.6; A4.1 item 9).


QUESTIONS FOR FRANCESCO
-----------------------

1. A4.1 as drafted from his D1 a: the paragraph (with its conditional, A4-N1), the cell and its magic, the log kind rd=named; and the acceptance it is held to (A4-N2). 2. A4.2: the second tenant as additions to lists (A4-N3); if he
reads it as a change of contract, the release returns to Gate 1. 3. A4-N4 and A4-N5: the inherited conventions and the price of E1 a (answered). 4. A4.5 (A4-N6): the mouse's SET_PROTOCOL, a STALL not retried, and its price.


REVISION LOG
------------

Draft 1 (2026-11-26): first Gate 1 draft, against R0573's texts at origin/r0573-gate0 85b39078.
Draft 2 (2026-11-26): redraft after the blind Gate 2 attempt 1 (PASS WITH CHANGES). Changes: A4.1 items 8 and 9 (the conditional, the acceptance: C4, D-2, D-3); A4.2 K1 (hold_poll joins the callers of usbh_dead), K3 (the sentence
re-worded), K8, K9 (MK8e; fourteen), the three extern helpers (C2); the DECISIONS section (A4-N1..N5); stat.pt[29] (the slot's counters, C1); R-USB-PADS-OTHER renamed R-USB-OTHERPAD (E1 answered); the questions section; the
consequences' FP21 line. Unchanged: the paragraph of rule 2 (his words), the cell, the records.
Draft 3 (2026-11-26): narrow redraft after the blind Gate 2 attempt 2 (PASS WITH CHANGES, docs/gate2/review_2.txt). Changes: A4.1 items 7-9 restored in order (C-B: item 7 had been cut in two by items 8 and 9; its text is whole
again and items 8 and 9 follow it, words unchanged); A4.5 and the named decision A4-N6 and the Amends row for KB-7.1's E18 (N-5); A4.2 K1's sentence names the place of hold_poll and the tick (N-1). C-A (the slot's refusal sets held) is
in SPEC MJ-8.2 and MJ-8.10 and in ADR-0093 A1.2. Unchanged: the paragraph of rule 2 (his words), the cell, the records, the K lists.


AMENDMENT A5 (R0576; RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)", draft 5 (5a); the draft is releases/R0576_USB_Other_Pads/docs/adr_0090_a5_draft.txt, placed at Gate 3) - the HID report-descriptor walk joins the K range; the selection of a standard joystick on core 3 (a new pure unit, the shared walk unedited); the log's PADCLS record; additions to lists, nothing else
====================================================================================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)" (releases/R0576_USB_Other_Pads/docs/gate2/ratifica.txt; releases/R0576_USB_Other_Pads/docs/gate2/risposte.md), draft 5 with the 5a text fixes, after the blind Gate 2 (four attempts, each PASS WITH CONDITIONS, no block); IMPLEMENTED and FROZEN 2026-12-01 (R0576: his "a: congela e unisci (Recommended)", releases/R0576_USB_Other_Pads/docs/gate5/risposte.md); implemented on the host at Gate 3 of R0576, the sitting S4 PASS 2026-12-01; placed 2026-12-01 at Gate 3 of R0576 from releases/R0576_USB_Other_Pads/docs/adr_0090_a5_draft.txt, unchanged below this status; the dated notes of its table are applied inline above, in the project's form. R0574 is FROZEN (2026-12-01) and merged (merge 365e22b7): A4 and ADR-0093 A1 stand in main as drafted against, so the letter A5 holds and A4's numbering ("A4.n", "A4-N", "K1".."K9" as A4.2 extended them) stands. The text "UNMERGED" in the next paragraph is the draft's own history. The draft's status line before the ratification read: "PROPOSED, draft 5 (2026-11-30): draft 4 with his answer to Domanda 7 (b) applied as ONE REMOVAL and nothing added (SPEC revision 5, docs/gate2/removal_7b.md; his answers docs/gate2/risposte.md), on top of draft 4 (2026-11-30), the answer to the blind Gate 2 attempt 3 (docs/gate2/blind_review_3.md, PASS WITH CONDITIONS, C3-1..C3-3; dispositions in docs/gate2/response_3.md) on top of draft 3, the answer to the blind Gate 2 attempt 2 (docs/gate2/blind_review_2.md, PASS WITH CONDITIONS, C2-1..C2-10; dispositions in docs/gate2/response_2.md) on top of draft 2 (attempt 1: docs/gate2/blind_review_1.md; docs/gate2/response_1.md); the change list is in the REVISION LOG below), for a coordinator check of the changed clauses (draft 4's list is in the REVISION LOG). Texts only: nothing was built, run or verified (host runs: the reviewer's two probes re-run, rdesc_check.py's self-test). Input of the re-check and then of his ratification, BEFORE ANY CODE (ADR-0034 A2.4's sentence; Manifest 6.3). Placed, once ratified, at the end of docs/adr/0090-*.md as the section "AMENDMENT A5", below Amendment A4 (A1's, A2's, A3's and A4's form), with the dated notes of the table below placed inline at R0576's Gate 3."
DRAFTED AGAINST R0574's UNMERGED RATIFIED TEXTS at branch r0574-gate0 head 12d771b4: ADR-0090 Amendment A4 (docs/adr_0090_a4_draft.txt there; "A4.n", "A4-N", the K lists "K1".."K9" as A4.2 extended them), specs/usb_mouse_joystick.md revision 3 plus notes N-1..N-4 ("MJ-n.m"), ADR-0093 A1 ("A1.n"); and R0573's, merged to main (ADR-0090 A3,
  "A3.n"; ADR-0093 "D1".."D18"). A4 is R0574's: this amendment takes the next letter, A5, which is correct only if A4 lands first (R0574 -> R0576, serial, CONCURRENT_RELEASE_PROTOCOL rule 4); the letter was checked free on 2026-11-30 on main and on the r057* branches (a git grep for "ADR-0090 A5" and "ADR-0093 A2" finds only
  R0576's Gate 0 research, as a guess). If R0574 is not merged first or another ADR-0090 amendment lands, the letter changes and every "A4.n" is re-read (header note). "SPEC" = specs/usb_other_pads.md revision 5, "OP-n.m" its statements.
Date: 2026-11-30.
Release: R0576 (P5b of Native USB Input).
Form: an amendment of ADR-0090 in A1-A4's shape: ratified text (D4's rule set as A3 and A4 extended it with the K range) corrected by the fact that the walk of a report descriptor, which A4.2 kept on core 0 ("had E1 been b, am_hid_descriptor.o would join the K range ... the K list stays a list change"), now runs on core 3 for devices the Pi has not met. Not a new ADR: the subject is ADR-0090's.
  The pad's wire side is ADR-0093 Amendment A2 (docs/adr_0093_a2_draft.txt).
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision. NO DEVIATION. No subagent ran. No source outside the repository and the pinned text layers (HID 1.11, HUT 1.7) was read. No Circle, Linux or U-Boot line. NEW ARCHITECTURE is marked in SPEC 21 and the Gate 2 reviewer is the coordinator's decision.
Grades: [PRIMARY], [REPO], [OBS], [INF], [CONV], [INHERITED], [PENDING S3b] as the specification's.
His decisions that bind it (premises, not reopened): ADR-0090 RATIFIED 2026-11-23, A1 2026-11-24, A2 2026-11-25; A3 (R0573) and ADR-0093 2026-11-26; A4 and ADR-0093 A1 2026-11-26 (R0574, unmerged); ADR-0034 Amendment A2; his R0576 answers (docs/gate0/risposte.md): D1 "b: non ho altri pad adesso: basta provare con le carte d'identita' registrate", D2 "a: joystick e gamepad HID, senza Xbox/XInput (Recommended)",
  D3 "a: un giocatore ora, due giocatori in una release dopo (Recommended)", D4 "a: come oggi, i primi due pulsanti (Recommended)"; and his A4-N5 (R0574's E1 a, "gli altri joystick arrivano in una release prima della fine della milestone"), which this release pays.
His answers D5 "a: come oggi, a meta' strada fra il centro e il bordo (Recommended)" and D6 "a: un pezzo nuovo solo per il Pi; il codice condiviso e il Pico non cambiano (Recommended)" (docs/gate1/risposte.md, 2026-11-30) are premises too. What is NOT yet his and is put to him with this text: the NAMED DECISIONS below (A5-N1 to A5-N7). His answers to Domande 7-10 (docs/gate2/risposte.md, 2026-11-30: 7 b, 8 a, 9 a, 10 a) are premises too. THE RECEIVER'S CLASSIFICATION IS OPEN ([PENDING S3b]); the rule is fixed (A5.1) and the check is in SPEC 12.


CONTEXT
-------

1. WHAT A4 SAYS TODAY: only the Competition Pro (VID:PID 0x0079:0x181C, named by rule 2's paragraph) is driven as a pad; its stored 123-byte descriptor is walked ONCE on core 0 and the map crosses to core 3 by the cell ptt; every other class 3/0/0 interface is counted (pd_other), armed and dropped, and its descriptor bytes go to the log (A4.1 item 7, A4.2: am_hid_descriptor.o and
   am_pad_quirk.o are CORE 0's, K1 refuses a call to either). [A4]
2. WHAT THE LOG HOLDS: the RDESC records (A4.3), the bytes of every descriptor whose request completed (at most 256), against the existing HID LEN record's byte sum. [REPO R0574 usb_boot.c, usb_enum.c:1475]
3. WHAT THE RP2040 DOES [REPO firmware/rp2040/src/main.c:338-358]: the descriptor TinyUSB hands to the mount callback is walked straight into the LIVE map (`am_hid_descriptor_walk(desc, len, &g_pad_map)`, :347), accepted when the structure is found, whatever the interface is. Gate 0, Gate 1 and Gate 2 of R0576 found eight facts about the shared walk (SPEC 5, W1-W8): it ignores the collection (a mouse descriptor is accepted, [PROBE]),
   keeps one Report ID and mixes the fields of two reports, ignores Push/Pop, restarts its cursor at every Report ID item, and skips a long item as a 2-byte item; (Gate 2:) it keeps Report Size and Count in one byte and its cursor in sixteen bits, queues the alternatives of a Delimiter set as separate fields, and reads a one-byte Logical Maximum of 0xFF as -1 (W8: repaired in the projection by the item's width, and only when that value fits the Report Size, SPEC OP-5.3 (4); C3-1). And the live-map overwrite: a later non-pad interface walked while a pad is mounted silences the pad.
4. WHAT R0576 ADDS TO CORE 3: one new pure Pi-only piece (src/hal/rpi4/am_hid_select, NOT in src/hal/usbhid/: A5.2), the walk itself (unedited) and one more entry point of usb_ptr.o. All of it is code the K range was built to hold; it needs list entries and one reversed refusal, no new rule.


DECISIONS
---------

A5.1 THE CLASSIFIER IS TWO LAYERS, AND LAYER 1 IS THE RULE THAT DECIDES THE RECEIVER (HIS D2 a; SPEC OP-4, OP-12) [PRIMARY HUT 3.5.3; CONV]
 1. LAYER 1: the interface's report descriptor is searched for its TOP-LEVEL APPLICATION collections; each with Usage Page Generic Desktop (0x01) and Usage Joystick (0x04) or Game Pad (0x05) is a joystick collection; the FIRST one is the selected collection and the others are only counted (his Domanda 7 b; SPEC OP-4.5), the page being the one in force AT THE COLLECTION ITEM (HID l.2114-2116: the parser concatenates the last declared page with the usage at the main item); none: NOTJOY, nothing is driven. A Mouse, Keyboard, Keypad, Consumer or vendor-page collection is not a joystick whatever its fields. [HUT 3.5.3, PDF p.29: "Typical system software will search for
    application collections tagged with either a Joystick or a Game Pad Usage"]
 2. LAYER 2: the Pico's structural rule (a hat or an X/Y pair, and two buttons: am_hid_descriptor.c:281-285), run by the UNEDITED shared walk on the projection of A5.2. The mapping, the quarter threshold (C-PAD2), the hat's origin and the first-two-buttons rule are INHERITED and unchanged (SPEC 7.7, 8; his Domanda 5 asks only whether the threshold stays).
 3. THE RECEIVER 3151:4011's interfaces if1 (177 bytes) and if2 (20 bytes) are classified by this rule and by nothing else; what they declare is [PENDING S3b] (R0574's S3b writes their bytes to logs/r0574_s3b_f.log); the table of verdicts the rule gives for each possible declaration and the exact check on the log are in SPEC 12.2.
 4. EVERY REFUSAL IS VISIBLE: the verdicts of SPEC OP-4.6 (NOTJOY, STRUCT, LONG, MALFORMED, PUSHDEEP, EXTUSAGE, FIELDBIG, MULTIPKT, POOLFULL, TOORID; revision 1's USAGEQ and FIELDFAR are gone: the walk's 17th usage is dropped silently as on the Pico, and the report-length bound MULTIPKT contains every field) are written to the log by the PADCLS record (A5.5); there is ONE record per interface, and the record's fields after each verdict are SPEC OP-11.1's table (C2-5); a refusal never sends a frame (not even DEV_STATUS 0x06, which would clear the real pad's switch state through the model: R0574 MJ-7.11, MJ-7.12). Reason: the alternative to a refusal is a misread, the defect of W1-W8.

A5.2 THE SHARED WALK IS NOT EDITED: A Pi-ONLY PIECE, am_hid_select, IN src/hal/rpi4/ (HIS D6 a, 2026-11-30; SPEC OP-1.3, OP-5)
 1. WHAT, AND WHERE (C-1): a new pure piece src/hal/rpi4/am_hid_select.{c,h} (beside the Pi's other glue, NOT in src/hal/usbhid/), freestanding, no static object, no table, no string, no function pointer, no call to any other unit. It is Pi-only BY ITS PLACE, as his D6 a says ("un pezzo nuovo solo per il Pi; il codice condiviso e il Pico non cambiano"): ADR-0034 A2.3 (1) ("The ten units and their ten headers ... in src/hal/usbhid/") and A2.2 (4) ("one copy, built by both producers") are NOT amended, and check_usbhid_move.sh M2, M3 and M7 stand untouched; only M6 (amended by name since R0573) is amended again by name (SPEC OP-3.7). A copy in src/hal/usbhid/ would have been an eleventh member of a folder defined as the ten shared units, a change of repository structure (Manifest 6.3) that the first draft did not name. It does the PRE-PASS the walk cannot (layer 1; the Report ID candidates and their true lengths; Push/Pop shadow; long, truncated, extended and over-long refusals), the PROJECTION (W6-W7 repaired by refusal and by keeping the first usage of a Delimiter set) and the repair of a Logical Maximum the walk reads negative (W8): for one candidate Report ID, a byte string in which the selected collection's items appear
    with explicit globals, ONE Report ID item, Push/Pop expanded, and every Input item of another Report ID rewritten as a Feature item of the same length (so no foreign field moves the walk's cursor); every Global item it emits in 4-byte data, so that a signed Logical Maximum is read as the int32 it is (C-4). The glue runs am_hid_descriptor_walk UNEDITED on each projection, in order of candidate, into a SCRATCH map, and takes the first that passes. SPEC OP-5.2-5.4.
 2. THE IDENTITY PROPERTY (SPEC OP-5.5, T-PROJ): for a descriptor with one application collection, at most one Report ID and no Push/Pop, the map of the projection equals the map of the bare walk, field for field; so the Pi is the Pico wherever the Pico is right.
 3. WHY NOT EDIT THE WALK (his decision, D6 a, because the other option changes the Pico's units): am_hid_descriptor.c and am_pad_report.c are compiled into the RP2040 firmware (firmware/rp2040/CMakeLists.txt:37-38 [REPO]); ADR-0034 A2.3 (3) states "The RP2040 is not reflashed" and that the move changes no behaviour (0034:1117); R0574's MJ-1.3 kept all ten units unedited; editing would change the walk's output or signature (a new field of am_pad_map_t, the RP2040's struct too, or a new parameter of the function the firmware calls at main.c:347), the firmware's compiled units and the Pico's behaviour for pads that work today. The wrapper costs a divergence the one-copy rule (A2.3, "Why one copy and not two") was meant to prevent, BOUNDED to one new Pi-only piece and to the COMPLETE list of SPEC OP-1.5 (every difference, not three), and leaves the Pico its defects until a reflash (R-USB-PAD-PICO). He chose it (D6 a).
 4. THE RECOMMENDATION'S REASON: Smallest Correct Change (Manifest 6.5) and the ratified stance of the milestone; "the Pico is never reflashed in this milestone" (NATIVE_USB_INPUT_MILESTONE_STATE.md:60) means a fix to the units would not reach any device in it.

A5.3 THE K RANGE: ADDITIONS TO LISTS, NOTHING ELSE (THE SESSION'S CHOICE (A5-ii); D4, A3.1, A4.2; SPEC OP-14)
 THE TEST THIS TEXT APPLIES TO ITSELF is A4.2's: every K rule keeps its meaning word for word; each rule's LIST gains the entries below; a new rule, a relaxed rule, a new exception, a third range or a changed meaning would be a change of CONTRACT and the milestone's named escalation. The walk was READ in full (am_hid_descriptor.c, 286 lines): no static or global object, no const table, no string,
 no function pointer, six static helpers (item_data_len, item_data, item_data_signed, clear_local, field_usage, take_input), `switch` statements on the item type and tag (compare chains under -fno-jump-tables), a zeroing loop by hand (:165-191), `usage[16]` and a state struct (about 100 bytes) on the stack. [REPO]
  K1  THE LISTS ARE SELECTED BY THE IMAGE'S OPTION (C-7): a build directory with am_hid_select.c.obj (the trigger enable_ptr() uses for usb_ptr.c.obj, usb_worker_scan.py:711; for an ELF alone, the symbol usbh_ptr_pad_walk) gets A5's lists; every other image, the PTR-only candidate and its fixture FX4 included, keeps A4.2's lists word for word, K1's refusal of am_hid_descriptor.o too, so K1's meaning is unchanged PER IMAGE. On a PAD image the targets gain the functions of am_hid_descriptor.o and am_hid_select.o (one of the glue's objects, in src/hal/rpi4/); A4.2's explicit refusal "a function of am_hid_descriptor.o" is REMOVED for the PAD lists (the one reversed sentence of this amendment; the property K1 proves, a closed call graph, is unchanged) and stays for am_pad_quirk.o; the closed list of six worker functions is unchanged; usb_ptr.o's new code calls usbh_buf8 and usbh_log (listed); no clock is
      called from the range (usb_enum.c reads usbh_hw_now() around the call and logs it).
  K2  no indirect call in the two new objects; usb_ptr.o's literal total is unchanged.   K3  no new function address.   K4  usb_ptr.o, am_hid_select.o and am_hid_descriptor.o define no .data, .bss or .rodata; the glue's buffers (the source and the projection, 1,024 bytes each; the pool, 8 slots of 52 bytes) live in usbh_state (SPEC OP-6.5).   K5  both new K objects carry A3's flags (-fno-jump-tables and the rest).   K6, K7  extended unchanged.
  K8  the stack graph gains usbh_ptr_pad_walk -> {am_hid_select, am_hid_select_project, am_hid_descriptor_walk} (leaves); acyclic; the bound stays 4,096; the new chain is expected to be far below the keyboard's (about 450 bytes [INF]: the report-length table of SPEC OP-5.2 is the caller's scratch, the projection buffer's first half, not the stack); Gate 3 reads the frames.
  K9  one mutant per delta: MK1h (am_pad_quirk_cpro called from am_hid_select.o; revision 1's MK1h duplicated R0574's MK1f), MK1e (R0574's "a bl am_hid_descriptor_walk in usb_ptr.o") KEPT for the PTR-only fixture and INVERTED for the PAD image (no finding: it pins the list selection; the self-test entry is an EXPECTED EMPTY set and the harness FAILS if any rule fires on it, where R0574's MU entries each expect a non-empty set, usb_worker_scan.py:900-915: N2-1), MK2f (a blr in am_hid_select.o), MK4c (a .rodata in am_hid_select.o), MK4d (a static in am_hid_descriptor.o), MK5c (a flag missing on a new object), MK8f (an inflated frame), MK8g (a cycle through the new node); R0573's and R0574's mutants run unchanged on their own images.
 The entry points: SEVENTEEN (R0573's eight, R0574's eight and usbh_ptr_pad_walk). The worker's range ends at it as at the others (the prefix usbh_ptr_ is A4's).
 The core-0 call of the walk on the stored descriptor (R0574 MJ-10.1) now runs the same object compiled with the K flags: a flag, not an edit; the walk is a pure function and T-PTT, re-run on the candidate, shows the Competition Pro's map unchanged.
 CONSEQUENCE STATED: the amended check_usb_worker.sh and usb_worker_scan.py (and their --selftest) are the only edits of the frozen checks; the den and flip scans and check_cores_board_structure.sh pass UNCHANGED on the candidate's ELF.

 > **[Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A7.2; SPEC TP-7.11; A7 Amends row "A5.3 (K lists), A4.2") NOT amended: R0578 adds no entry point, no call, no function address and no static or global object to the K range (the new code is inside usb_ptr.o's existing static always_inline helpers); the candidate's ELF checks are run unchanged and their result is in releases/R0578_USB_Two_Players/docs/gate3_record.txt. The text above is not removed.

A5.4 WHERE THE SELECTION RUNS AND WHAT IT COSTS ON CORE 3 (SPEC OP-6, OP-10) [CONV; INF]
 1. At E15's completion for a class 3/0/0 interface of a non-named device, after the HID LEN record and the RDESC dump (so the log has the bytes whatever follows) and before the next interface: usb_enum.c calls usbh_ptr_pad_walk(ws, ifi, len, &res) ONCE per interface, for its first joystick collection, reading usbh_hw_now() before and after the call, writes the PADCLS record with its dt and updates the walk counters and px_dt_max (SPEC OP-6.2, OP-11.2): usbh_ptr_pad_walk returns the verdict and an info struct and writes no record and calls no clock (C-6: ONE owner, in the worker's range). Rule 2 (the late drop, the learned list, the one-second wait) and the named device's paragraph are UNCHANGED: the request is made as before; a device
    that leaves at the request is recovered on its next enumeration without a descriptor and is not driven (A2.1 rule 2; R-USB-PAD-IDENT).
 2. The call runs ONCE PER ENUMERATION of such an interface (one call), never in a poll or a report path. Bounds: the descriptor at most 1,024 bytes (LONG beyond), 4 Push levels, 4 candidate Report IDs, 16 usages (the walk's queue), the report bounds: EVERY Input report of the descriptor at most the MPS (one packet a completion, MULTIPKT: C2-2) and the selected one at most min(MPS, 64) bytes (C-3; revision 1's "bit 512" was off by the ID byte), Report Size and Count at most 255 (FIELDBIG: W6), 8 pads. Work: the walk loops report_count times per Input item (a device-supplied number: revision 1's "nothing loops on a device-supplied count" was false); the bound above makes it at most 512 iterations per walk and, with at most 4 candidates, at most 2,048 per CALL; the estimate for the worst call is about 0.3 million instructions, about 0.2 ms (plausible 0.2-0.6 ms) [INF, an estimate, derived term by term in SPEC OP-10.2; the reviewer measured 73-85 us on the host for the descriptor the bound refuses]; revisions 1's 0.12 ms and 2's 0.3-0.8 ms are withdrawn, and 4's 0.5-1.4 ms (8 collections) went with them by Domanda 7 b; the criterion at the sitting is the measured dt of the interface's record <= 2,000 us, a detector (a quarter of the mouse floor's 8 ms period, above the top of the range) [CONV]. The worker's polls (about 76 us apart) are delayed once per enumeration, by up to about 8 intervals. No per-line code on core 0; rule L is
    read on R0576's own image (SPEC OP-10.4, OP-10.5).
 3. The walk's target is always a SCRATCH map on the worker's stack; the live slot is written once, whole, after a pass (the Pico's defect, main.c:347, cannot occur here).
 4. WHAT A5 DOES NOT DO: it does not change when the request is made, which devices are asked, the learned list's size (8) or the late-drop path; a pad that leaves at the request is NOT helped (SPEC 17 HP1: "asking an unknown pad does not change its identity" is not proven for pads; R-USB-PAD-IDENT).

A5.5 THE LOG: ONE RECORD AND ONE STAT BLOCK APPENDED (SPEC OP-11) [CONV]
 USBH_REC_PADCLS (after USBH_REC_RDESC), written by usb_enum.c (C-6): per walked interface: the verdict, the selected collection's page and usage, the Report ID, the candidates, the collection index (always 0) and count, the source and projection lengths, the MPS used, dt in counter ticks and microseconds, the fields found; printed `[USBH] padcls t= slot= if= coll=<k>/<n> verdict=<name> app=<page:usage> rid= cand= extra= len=<src>/<proj> mps= dt=<ticks>/<us> f=`; the log's dump carries 256 bytes, so a descriptor above 256 bytes cannot be checked from the log (SPEC OP-11.5). stat.px[16] after pt[29] (64 of the 92 bytes left of the 208
 reserved; offsets _Static_assert'ed), printed as " px:" from the one seqlock snapshot (no new live word). ADR-0090 D14.1's list of record types is annotated.

A5.6 WHAT A5 DOES NOT CHANGE
 U1-U12 for the worker's range; A3.1's exception X1-X3; A4.1's NAMED DEVICE paragraph and its cell; D2.2; R0568-4; D6.1; D12; D13 (a disarm unmounts a pad pipe: R0573's KB-9.3 text read for pads, R0574 MJ-6.9); D16.3's clause (c) as A3.2 and A4 amended it; the Frozen Reference and the Oracle; the packet contract (ADR-0093 A2's frames are existing frames).


DECISIONS PUT TO HIM BY NAME
----------------------------

A5-N1  THE WRAPPER, NOT THE EDIT (A5.2): the Pi-only piece am_hid_select, in src/hal/rpi4/, over the unedited shared walk. HIS D6 a (answered). Reason: the shared units are the milestone's one copy and the RP2040 is not reflashed; the piece keeps both and leaves the Pico its defects. Its place outside src/hal/usbhid/ keeps ADR-0034 A2.3 (1) and check_usbhid_move.sh M2/M3/M7 as ratified.
A5-N2  THE K RANGE GAINS THE WALK, as additions to LISTS (A5.3), with one reversed sentence (K1's refusal of am_hid_descriptor.o) and a ninth entry point; the milestone's escalation (a third range or a changed K rule meaning) is not hit. If the blind Gate 2 reads a delta as a change of contract the release returns to Gate 1 with that finding alone.
A5-N3  EVERY REFUSAL IS VISIBLE AND SENDS NOTHING (A5.1 item 4): ten verdicts, a log record each, no DEV_STATUS 0x06 for a non-named interface. Reason: a silent misread (W1-W8) is worse than a counted refusal.
A5-N4  THE BOUNDS (A5.4 item 2): 1,024 bytes, 4 Push levels (96 bytes of the stack bound), 4 Report IDs (the time each accepted candidate costs), every report at most the MPS and the selected one at most min(MPS, 64) bytes, Report Size and Count 255, 8 pads, and the criterion dt of an interface's record <= 2,000 us (a detector: a quarter of the 8 ms floor). Each is a convention with its reason (SPEC OP-10.3); a pad refused for a bound is a registered row (R-USB-PAD-LONG, -EXTUSAGE), not a defect.
A5-N5  THE PRICE OF HIS D1 b, carried: no pad other than the Competition Pro is on the board; "tutti i joystick standard" is shown on the PC (standard example descriptors, synthetic ones built from the standard's rules, the logged ones) and stays NOT PROVEN on real third-party pads (R-USB-PAD-REAL); closing the milestone with that gap is his decision at the closure.
A5-N6  THE PICO KEEPS ITS DEFECTS (R-USB-PAD-PICO): the Pi differs from the Pico in the cases of SPEC OP-1.5's COMPLETE list (A: what the Pi refuses where the Pico drives or misreads: NOTJOY, MALFORMED, PUSHDEEP, EXTUSAGE, FIELDBIG, MULTIPKT, TOORID, LONG, POOLFULL; B: what it reads right where the Pico misreads; C: several pads OR-summed and the live map never overwritten; D: what is the same; E: several joystick collections in one interface, where the Pi selects the first and the Pico walks them as one mixed map, so the Pi may refuse STRUCT where the Pico drives). No behaviour of the Pico changes in this milestone.
A5-N7  FOUR LIMITS PUT TO HIM (the blind Gate 2, C-10 a, C-3, C2-9 and the fresh question check's undeclared Pi-only refusals): his Domanda 7 b (several joystick collections in one interface: the first only), Domanda 10 (the Pi-only limits the Pico does not have: more than 4 Report IDs, a descriptor over 1,024 bytes, more than 8 joysticks in all), Domanda 8 (a report longer than one USB packet, ANY report of the device) and Domanda 9 (a pad whose cross is four buttons or the D-pad usages). ANSWERED 2026-11-30 (docs/gate2/risposte.md, verbatim): 7 b (first joystick only, the others counted), 8 a (refused visibly, R-USB-PAD-MULTIPKT), 9 a (a cross is a hat or two axes; the others refused, R-USB-PAD-DPAD), 10 a (the limits accepted and registered: R-USB-PAD-LONG, -TOORID, -POOLFULL). docs/gate2/domande.md.


AMENDS / ANNOTATES (dated notes placed in the amended texts at R0576's Gate 3, after ratification: "Amended by ADR-0090 A5 (R0576), RATIFIED <date> (<his words>); placed <date>.")
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

| ADR / text | clause | what changes | why | form |
| ADR-0090 A4.2 | K1's "explicit refusal of a function of am_hid_descriptor.o or am_pad_quirk.o" and the sentence "am_hid_descriptor.o, am_pad_quirk.o ... are CORE 0's" | the refusal and the sentence name am_pad_quirk.o alone; am_hid_descriptor.o and am_hid_select.o join the K range | A5.3 | amendment (A4 is unmerged at drafting: the note is placed in A4 as it stands after R0574's merge) |
| ADR-0090 A4.2 | K1, K2, K4, K5, K8, K9 | the lists of A5.3, selected by the image's option (PTR-only images keep A4.2's lists) | A5.3 | amendment (lists) |
| ADR-0090 D4 U3 (the worker's range ends at the usbh_kbd_/usbh_ptr_ entry points) | the count | seventeen entry points | A5.3 | annotation |
| ADR-0090 | D6.3 (usbh_state) | gains the source and projection buffers (1,024 bytes each), the pad pool, the glue's words; % 128 holds | SPEC OP-6.5 | annotation |
| ADR-0090 | D6.4 (g_usb_cells) | the block's stat gains px[16] (inside the 384 bytes; the block's size is unchanged) | A5.5 | annotation |
| ADR-0090 | D14.1 (record types), D14.3 (the status line) | USBH_REC_PADCLS; the " px:" token | A5.5 | annotation |
| ADR-0090 | D11 (the HID report descriptor for U7), A2.1 rule 2 | unchanged; annotated: the descriptor requested at E15 is now also walked on core 3 for non-named 3/0/0 interfaces | A5.4 | annotation |
| ADR-0090 | D2 (options), D2.4 (the banner) | the option AMINDS_USB_PAD, refusal R0576-1, the token " usb-pad=on" (by ADR-0093 A2) | SPEC OP-3 | cited |
| ADR-0034 | A2.3 (1) (the ten units and their ten headers), A2.2 (4) (one copy) | NOT AMENDED: the new piece is in src/hal/rpi4/, the folder of the ten is untouched (C-1) | A5.2 | none |
| ADR-0034 | A2.4 rows P5 / "the other joysticks" | the row's other joysticks are driven by R0576 | his E1 a price | annotation |
| R0566's M6, R0568's check_usbh_refusals.sh | rows | M6 amended again by name, the row R0576-1 added (SPEC OP-3.7, OP-3.2); M2, M3, M7 NOT amended; tools/check_rpi4_driver_syntax.sh gains one compile line | A2.4 | amendment of the checks |
Not amended: ADR-0088, ADR-0089, ADR-0070, ADR-0084, ADR-0086, ADR-0091, ADR-0092, ADR-0093's D1-D18 (by A2), the packet frame and codes, the Manifest, the Roadmap.


CONVENTIONS (each constant with its reason; No Magic)
-----------------------------------------------------

| name | value | reason | where |
| the selected usages | 0x01:0x04 and 0x01:0x05 | his D2 a; HUT Table 4.1 | A5.1 |
| OP_DESC_MAX | 1,024 bytes | descriptors on record are 49-177 bytes; the HID D.1 example under 100; refused visibly above | SPEC OP-10.3 |
| OP_PUSH_MAX, OP_RID_MAX | 4, 4 | 4 shadows = 96 bytes of the 4,096-byte chain; each accepted candidate costs one projection and one walk of at most 512 iterations; deeper and more are refused visibly | OP-10.3 |
| the report bound B | min(MPS, 64) bytes, the ID byte included | one completion holds MPS bytes (R0574 usb_enum.c:454) and the copy is 64 (MJ-7.7 (b)); with an ID the data is 63 bytes, 504 bits | OP-5.2 |
| Report Size / Count limit | 255 | the walk keeps one byte (am_hid_descriptor.c:217, :220) | OP-5.2 |
| the pad pool | 8 | the tracker's bound (am_hid_mount.h:32) | OP-6.4 |
| the dt criterion | the interface's record <= 2,000 us | a detector: a quarter of the mouse floor's 8 ms period (MJ-6.5), above the top of the range for the worst call (0.6 ms) | OP-10.2 |
| the macro / the option | AM_CORES_USB_PAD / AMINDS_USB_PAD | begins AM_CORES: the frozen-view check resolves it OFF | OP-3.1 |
| the refusal | R0576-1 | USB_PAD needs USB_PTR | OP-3.2 |
| the banner token | " usb-pad=on" | after " usb-ptr=on", before " disk=" | OP-3.4 |
| the entry point | usbh_ptr_pad_walk | the ninth of usb_ptr.o | A5.3 |
| the piece | am_hid_select, src/hal/rpi4/ | the pre-pass and the projection, with the W8 repair | A5.2 |


REGISTER (rows)
---------------

R-USB-OTHERPAD: carried, closed at freeze as far as D1 b allows. New: R-USB-PAD-REAL, R-USB-PAD-IDENT, R-USB-PAD-MULTIPKT (his Domanda 8 a), R-USB-PAD-FIELDBIG, R-USB-PAD-LONG, R-USB-PAD-EXTUSAGE, R-USB-PAD-SILENT, R-USB-PAD-STICKS, R-USB-PAD-PICO (SPEC 19); R-USB-PAD-MULTICOLL (his Domanda 7 b), R-USB-PAD-TOORID, R-USB-PAD-POOLFULL (his Domanda 10 a); R-USB-PAD-DPAD (his Domanda 9 a). R-USB-PTR-MULTI split: pads closed. R-USB-TWOPLAYER carried.


CONSEQUENCES
------------

- The K range holds the walk: the checker gains rows and mutants and nothing else; R0573's and R0574's rules keep their meaning.
- The Pi and the Pico decode the same descriptor identically wherever it needs no repair (T-PROJ's identity property) and differ, visibly and on purpose, where the Pico is wrong.
- A pad that leaves the bus at the descriptor request is not driven (no other source of its descriptor exists); the receiver's classification waits for the S3b log.
- The Pi-only piece is in src/hal/rpi4/: src/hal/usbhid/ is not touched and the standing check's M2, M3 and M7 stand.


QUESTIONS FOR FRANCESCO
-----------------------

1. Domande 7-10: ANSWERED (docs/gate2/risposte.md: 7 b, 8 a, 9 a, 10 a; A5-N7). 2. A5-N1 to A5-N6 as ratified texts: the wrapper (his D6 a), the K range's lists, the visible refusals, the bounds, the price of D1 b, the Pico's defects. (Domande 5 and 6 are answered a and a.)


REVISION LOG
------------

Draft 1 (2026-11-30): first Gate 1 draft, against R0574's texts at branch r0574-gate0 head 12d771b4 and R0573's on main 7b1616e4.
Draft 2 (2026-11-30): the blind Gate 2 attempt 1 applied (docs/gate2/response_1.md). Changed: A5.1 (the page at the Collection item; every joystick collection), A5.2 (placement in src/hal/rpi4/, C-1; the conditional on Domanda 6 deleted: answered a), A5.3 (K1's lists selected by the image's option and MK1e/MK1h, C-7), A5.4 (the bounds, the time, C-8; the call per collection and the owner of PADCLS, C-6),
A5.5 (PADCLS fields), A5-N1, A5-N4, A5-N6, A5-N7 (new), the Amends table (ADR-0034 A2.3 NOT amended), the Conventions table. Not changed: A5.6, the rest of A5.3's lists. Needs a narrow re-check of the clauses named, not a new Gate 2.
Draft 3 (2026-11-30): the blind Gate 2 attempt 2 applied (docs/gate2/response_2.md; every probe before and after: docs/gate2/response_2_probes.txt). Changed: A5.1 item 4 (the two classes of refusal, the PADCLS table), A5.3 K8 (the figure, 450) and K9 (MK1e's expected empty set, N2-1), A5.4 items 1 and 2 (the per-call brackets and the interface's sum of dt; the bounds with every report at most the MPS and the budget of 8 projections; the time redone per interface), A5-N3, A5-N4, A5-N7 (Domanda 9), the Conventions table (the dt criterion, OP_WALK_MAX, the piece), the register and the questions. A5.1 item 3's W8 sentence (the repair is in the projection).
Not changed: A5.2, A5.6, the lists of A5.3 other than K8 and K9's text. Needs a narrow re-check of the clauses named (C2-1..C2-6, C2-8), not a new Gate 2.
Draft 4 (2026-11-30): the blind Gate 2 attempt 3 applied (docs/gate2/response_3.md; probes: docs/gate2/response_3_probes.txt). Changed: A5.1's W8 clause (the repair only when the Logical Maximum fits the Report Size: C3-1), the report-length table zeroed at every call and typed as a union member (C3-2; SPEC OP-5.2, OP-6.5), Domanda 7's Recommended answer (b; SPEC OP-21.3 lists the removal), Domanda 10 (A5-N7), TIME-E's shape, px_prj's definition, the PADCLS usage of a collection with no Usage item (0xFFFF). Not changed: A5.2, A5.3's lists, A5.6. Needs a coordinator check of the clauses named, not a new Gate 2.
Draft 5a (2026-11-30, text fixes only, docs/gate2/response_4.md): Conventions row the dt criterion (worst call 0.6 ms: C4-2), A5-N6 (E) (C4-3), A5-N7 and the register sentence (answers 7 b, 8 a, 9 a, 10 a: N4-2), `toorid` (C4-4).
Draft 5 (2026-11-30): his answers to Domande 7-10 applied (docs/gate2/risposte.md: 7 b, 8 a, 9 a, 10 a): ONE REMOVAL for Domanda 7 b and nothing added (SPEC revision 5; docs/gate2/removal_7b.md; probes docs/gate2/response_7b_probes.txt). Changed: A5.1 items 1 and 4 (the first joystick collection; the two classes of refusal gone), A5.4 items 1 and 2 (ONE call per interface; no budget; the time bound 0.2-0.6 ms), A5.5 (one record per interface), A5-N3, A5-N4, A5-N7, the Conventions table (OP_WALK_MAX removed, the dt criterion), the register sentence and the questions. Not changed: A5.2, A5.3's lists, A5.6. Needs a narrow check of the clauses named (docs/gate2/removal_7b.md), not a new Gate 2.


AMENDMENT A6 (R0577; RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)", draft 2b; the draft is releases/R0577_USB_Default_Switch/docs/adr_0090_a6_draft.txt, placed at Gate 3) - the four USB options take a computed default (the shipped image switches to USB); the board-hash image with the USB host and no flip core (D2.2's need of the flip core and its refusal with the hash image; U1's wording); annotations
====================================================================================================================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)", releases/R0577_USB_Default_Switch/docs/gate2/risposte.md); placed 2026-12-02 at R0577's Gate 3; IMPLEMENTED on the host at Gate 3 and FROZEN 2026-12-02 (R0577: his "a: congela e unisci (Recommended)", releases/R0577_USB_Default_Switch/docs/gate5/risposte.md); the sitting S3 PASS 2026-12-02 (docs/gate4/gate4_record.md). (2026-12-02: this said "NOT frozen (Gate 5)", true only until the freeze. Fixed, not worked around.) The text ratified is draft 2b (draft 2 of 2026-12-01, the answer to the blind Gate 2 attempt 1 (docs/gate2/blind_review_1.md; dispositions docs/gate2/response_1.md), with the text fixes of drafts 2a and 2b named below); placed from releases/R0577_USB_Default_Switch/docs/adr_0090_a6_draft.txt, unchanged below this status but for the draft's PROPOSED sentence; its paths docs/..., specs/... and tests/... are the release folder's (releases/R0577_USB_Default_Switch/); the dated notes of its table (SPEC section 18 rows 1-4 here; rows 7-10 in ADR-0084, ADR-0070, ADR-0034 and ADR-0089) are applied inline, in the project's form. R0576 is FROZEN (2026-12-01) and merged: A5 stands in main as the last amendment, so the letter A6 holds. "SPEC" =
releases/R0577_USB_Default_Switch/specs/usb_default_switch.md revision 2, "DS-n.m" its statements; "[PROBE]" = docs/gate1/host_probe/ (and docs/gate2/response_1_probes/ where marked "response_1"). Draft 1 is in the git history (b588e276).
Draft 2 changes A6.1 (items 1, 3, 5), A6.2 (item 1, item 4), A6.3, A6.4, A6.6 (F) and its decision, A6.7, the register rows and the revision log; the rest is draft 1's.
Draft 2a (2026-12-01, TEXT FIXES ONLY, after the narrow re-review 2, docs/gate2/blind_review_2.md; dispositions docs/gate2/response_2.md): A6.4's reasons (N2-3), A6.6 (F) (C2-1, C2-2), the revision log. Draft 2a MISSED A6.1 item 3 (C3-3).
Draft 2b (2026-12-01, TEXT FIXES ONLY, after the narrow re-review 3, docs/gate2/blind_review_3.md; dispositions docs/gate2/response_3.md): A6.1 item 3's label (C3-3), A6.6 (F) (C3-2), the revision log.
Letter: A6 follows A5 (R0576, RATIFIED 2026-11-30, FROZEN and merged 2026-12-01), the last amendment in docs/adr/0090-native-usb-host-stack.md (the heading at line 2809); checked free on main 68bfb0a5 and on every branch (git grep "ADR-0090 A6" finds only this release's own files).
Date: 2026-12-01. Release: R0577 (P6 of Native USB Input).
Form: an amendment of ADR-0090 in A1-A5's shape: ratified text (D2.1's "default OFF", D2.2's refusals, D4's U1 wording, D16.1's list of what does not change) corrected by two facts of P6: the shipped configuration now carries the host, and the Oracle's board row needs a hash image that carries it.
Model in force: draft 1 Sonnet 5.5, draft 2 Opus 5.5 (the Gate 2 author), the Gate 0 decision. NO DEVIATION. No subagent ran. NEW ARCHITECTURE is marked in SPEC 19.1 (one configuration that exists nowhere, with one argument that the host cannot complete).
His decisions that bind it (premises, not reopened; docs/gate0/risposte.md): D1 a (two boots), D2 a (the RP2040 image not booted if byte-identical), D3 b (no mouse-unplug step), D4 a (R-MMU-LOWPERI stays), D5 a (the pad rows at the freeze); and his "a" of 2026-11-28 (the shipped image switches to USB; an RP2040 image beside it), R0573's D2 a and D3 a.
What is NOT yet his and is put to him with this text: the NAMED DECISIONS below (A6-N1..N5), by his ratification.


CONTEXT
-------

1. WHAT D2 SAYS TODAY: AMINDS_USB_HOST and its three dependents are options, default OFF, "never set ON by any computed default"; "with the option OFF every image is byte-identical to the same image built from R0568's base" (D2.3); D2.2 refuses the host with the board hash (R0568-4) and needs the flip core (R0568-2); D16.1 lists "every default image (D2.3)" among what does not change. [REPO CMakeLists.txt:334-344, :900, :906; ADR-0090 D2.1-D2.3, D16.1]
2. WHAT P6 IS: the milestone's row P6, "USB becomes the default input; the RP2040 path stays buildable" (Roadmap v2.4:405-409), and his "a" of 2026-11-28: two images from one tree, the shipped image on USB and an RP2040 image beside it.
3. WHAT THE PROBE SHOWED [PROBE; docs/gate1/host_probe/]: a scratch edit of the board CMakeLists (DS-3 and DS-5.2/5.3) and one call in a scratch main.c make (a) the default configure build the pair (the four options and the drives), 1,132,396 bytes; (b) `-DAMINDS_USB_HOST=OFF` named r0575-f build a kernel8.img cmp-identical to kernel8-r0575-shipped.img (854bb47b...; the same build named r0577-f differs in ONE byte); (c) the hash image with the host (R0575's H recipe plus the four options) configure and build, 1,138,992 bytes,
   with check_usb_worker.sh 23 [PASS], 0 [FAIL] and check_rpi4_boot_image.sh 43 [PASS], 0 [FAIL] on its ELF, the strict structure check of H against it PASS, and H without USB built from the scratch tree cmp-identical (kernel8.img and ELF) to H from the unmodified tree.
4. THE CODE'S POSITION [REPO; SPEC 5]: nothing of the host's code or the K range names the flip core; smp_entry.S:255-258 branches core 3 to smp_usb_worker under #ifdef AM_CORES_USB alone; only the status line's " usb:" field is compiled inside the flip branch (main.c:2864-2870).


DECISIONS
---------

A6.1 THE DEFAULTS OF THE FOUR OPTIONS ARE COMPUTED (Amends row D2.1, D2.3; SPEC DS-3.1..3.5; THE SESSION'S CHOICE (A6-i))
 1. AMINDS_USB_HOST takes ${_aminds_usb_default}: ON iff the EIGHTEEN terms of DS-3.1 hold (the drives' thirteen, AMINDS_FLIP_CORE, AMINDS_FLIP_CUT (draft 2, C-2: the M image, a measurement image without the cut, stays what it was), and NOT
    AMINDS_BOARD_HASH, NOT AMINDS_CORE0_PROBE, NOT AMINDS_USB_PROBE), computed once at the first configure (a build directory configured before P6 keeps AMINDS_USB_HOST=OFF: the fresh-directory rule, said in the block's comment, N-6). AMINDS_USB_KBD takes ON iff that variable and the effective AMINDS_USB_HOST; AMINDS_USB_PTR iff it and the effective AMINDS_USB_KBD; AMINDS_USB_PAD iff it and the effective AMINDS_USB_PTR.
 2. Reasons: the shipped configuration is the one predicate the project already defines (ADR-0082 D1, ADR-0091 A1.2); the three added terms keep the hash image, the core-0-probe images and the USB probe what they were (SPEC DS-3.2); the chain makes `-DAMINDS_USB_HOST=OFF` alone the RP2040 image with no refusal and keeps every R0573-1/R0574-1/R0576-1 refusal for a typed dependent without its parent.
 3. D2.3 READS FROM P6: "every image the predicate excludes, and the RP2040 image (the four options OFF), is byte-identical to the base's"; the default image is no longer F: it is the pair. The milestone's rule "default images byte-identical until P6" ENDS here (T-ID re-pins it, SPEC 7, 8.2).
    Draft 2 (C-2): the predicate INCLUDES the shipped configuration's feature deltas, so `-DAMINDS_DISK_MENU=OFF` and `-DAMINDS_EXT_DRIVES=OFF` now build USB images (the shipped image without the menu, without the drives), and the default spelled
    out (`-DAMINDS_SMP_CORES=ON`, `-DAMINDS_FLIP_CORE=ON`, `-DAMINDS_FLIP_CUT=ON`) is the pair. Their UART forms add `-DAMINDS_USB_HOST=OFF`; the base's drive-less UART image is `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` (ADR-0091 A2.3; not R0569's file since R0575, ADR-0086 A5.8; draft 2b, C3-3: drafts 2 and 2a said "R0569's image"). SPEC DS-3.5 lists them.
 4. No new option, macro, banner token or configure message: the options, AM_CORES_USB..AM_CORES_USB_PAD, their tokens (usb-host=on ... after disk-menu=on, ext-drives=on, before disk=) and their witnesses are R0568-R0576's, unchanged.
 5. THE CLOSED WORLD OF S (draft 2, C-2): every AMINDS_* configuration input of the board CMakeLists is a term of S or a named exemption with its reason (SPEC DS-3.9: the four options and their chain; AMINDS_SMP and AMINDS_SMP_CORES through
    the term AMINDS_FLIP_CORE; AMINDS_DISK_MENU and AMINDS_EXT_DRIVES as feature options of the shipped configuration; the K image's dependents; the name strings; the parameters of a term that forces OFF), checked by T-DEFAULT's row S-CW in
    check_cores_default.sh CD7's form; a new input fails it until it is classified.

A6.2 D2.2's NEED OF THE FLIP CORE (R0568-2) AND ITS REFUSAL WITH THE HASH IMAGE (R0568-4) (Amends row D2.2; SPEC DS-5.1..5.3; THE SESSION'S CHOICE (A6-ii))
 1. R0568-2 refuses `AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE AND NOT (AMINDS_BOARD_HASH AND AMINDS_SMP_CORES)`; the message names both ways out. R0568-4 refuses `AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND (NOT AMINDS_USB_KBD OR
    AMINDS_CORES_FORCE_WAIT)` (draft 2, C-10): lifted for the keyboard (and so the wire) only, as R0568-6 was (A3.2), and NOT for the forced-wait image W. Every other refusal of D2.2 stands.
 2. The hash image with the host is therefore a cores hash image (H: AMINDS_BOARD_HASH + AMINDS_SMP_CORES), the four options typed, NO flip core (refusal (16) of ADR-0084 D15.3 still refuses the flip core with the hash image), the drives as H's computed default. Its banner has no `flip-core=on` and carries `board-hash=on id=...`.
 3. The hash image WITHOUT the cores (R0522's) and the host with the hash but no keyboard stay refused. [PROBE m_hash_usb_nocores, m_hash_host_only]
 4. W WITH THE HOST IS REFUSED (draft 2, C-10; draft 1 admitted it without a word: W+U configured on the draft-1 tree [PROBE response_1]). W is the instrument that read the cores machine's insensitivity to core 1's delays (R0542's sitting (b),
    boots 3-4; ADR-0081 D13, D18-D19); with core 3 live it would carry two causes of timing at once, and no sitting reads it (his D1 a): R0536's rule, "a combination nobody sits is not offered". A question that wants core 3 under the forced wait
    is a later amendment with its own sitting. THE SESSION'S CHOICE, part of (A6-ii).

A6.3 U1's WORDING (Amends row D4 U1; SPEC DS-5.4; THE SESSION'S CHOICE (A6-iii))
 U1 reads: "smp_idle gains, under #ifdef AM_CORES_USB, `cmp x21, #3; b.eq smp_usb_worker` after the core-1 branch and, in an image that has one, after the core-2 branch, and before the idle loop, which is unchanged". The two instructions, the order of the source file and the check (check_usb_worker.sh U1) are unchanged; in an image without the flip core there is no core-2 hunk to follow. [PROBE: U1 PASS on the hash+USB ELF]
 Recorded (draft 2, N-5), the file not edited: the comment at smp_entry.S:256-257 (the review cited :252-253), "AMINDS_SMP_BARRIER is refused with AMINDS_FLIP_CORE, so never with this", rests on a false premise in H+U (no flip core); its conclusion holds there through
 refusal (2) of ADR-0081 D6 (AMINDS_SMP_CORES with AMINDS_SMP_BARRIER is refused).

A6.4 D16.1 (annotation; SPEC 18 row 4): "every default image (D2.3); the shipped image (kernel8-r0565-shipped.img)" is a statement of R0568's time. From P6 the shipped image is the pair (kernel8-r0577-shipped) and the RP2040 image the rollback: the
 existing file kernel8-r0575-shipped.img, delivered unchanged in its own folder (draft 2, C-9: no new folder or file name carries those bytes; draft 2a, N2-3: the reason is his D2 a and "no NEW name for these bytes", the overstated
 reasons of draft 2, "one sha256, one name" and "the banner name matches the file's name", withdrawn; the P6 tree rebuilds it byte for byte, T-RP); D16.2 and D16.3's reasoning (core 3 reads no machine state; rule L's structure check; the disclosure of the shared L2) stand and are the premises of A6.6.

A6.5 ADR-0084 D15.3 (annotation; SPEC 18 row 7): "so the board hash covers the same machine as before and R0544's board Oracle boots are the same machine" is NOT amended: the hash image has no flip core, which is what it prescribes. It is RE-ARGUED for a hash image with a live core 3 by A6.6.

A6.6 THE HASH IS NOT PERTURBED BY A LIVE CORE 3 (HK10; SPEC DS-5.5..5.15; THE SESSION'S CHOICE (A6-iv))
 The argument has six parts and says where each is decided:
  (A) core 3 touches no machine state (D16.2; U3, U9, U10, K1, K7 on the linked ELF of the image under test) - HOST, shown on the H+U ELF: 23 [PASS];
  (B) the only data that crosses is the wire, entering above the record: kbd_input_poll's wire body calls am_input_bridge_byte where the UART body does, the record sink fires after the bridge (ADR-0070 D3) - HOST (T-WIRE, T-WIRE-H);
  (C) the hash is a function of (ROM, ADF, the recorded script), not of timing: the W boots of R0542's sitting (b) read equal to the host under delays of core 1 (138,175 full-queue waits) - an argument from a board result about the machine's design, not about core 3's load;
  (D) no instruction of core 0's tick moved (strict structure check H vs H+U: PASS) and the one edit of main.c is a status-line call - HOST;
  (E) the capture parser ignores every line but the banner, `[BM]`, `[BI]`, `[BK]`, `[BH]`, `[BF]`, `[XD]` - HOST (T-HU-CAP);
  (F) THE RESIDUE: that the physical controller's DMA stays in its block and that core 3's traffic changes only timing - NOT decidable on the PC; decided by the sitting's boot 2 (Oracle), one sample of about ten minutes, with the verdict table of
      SPEC 5.13 fixed before the boot. Draft 2 (B-1, C-5), corrected at draft 2a (C2-1, C2-2): its quiet phase Q runs from the first field to the first USER-KIND `[BI]` line (a key, a motion, a pressed button or switch); Q is not free of `[BI]` lines: the three mount status
      lines (each the FIRST occurrence of its text; the mouse's `pad status 1` before its first `mouse btn` line) and the mouse's two timed duties (the floor every 8 ms, the repeat every second, carried from the RP2040, MJ-6.5) are in the
      record, expected and checked (SPEC DS-5.12), and the same idle lines went through the Oracle by the UART in Spooky Town's S2 (PASS over 17,612 fields). Q is NOT free of report traffic either: draft 2 said that report DMA happens "only
      when reports arrive", i.e. in T, M and J, which is FALSE for the Competition Pro: on the board it reports about 122 times a second while untouched (R0576's S4 log: `pd: rep=609 chg=0` at t=5 s ... 2442 at t=20 s, the xHCI's slot-3 event
      counter the same; R0574's S3b log likewise), its unchanged reports making no `[BI]` line (the switch word is published only on a change). So Q contains core 3's presence, enumeration's DMA, the idle events AND the pad's continuous
      report DMA and transfer events; it does not contain the keyboard's and the mouse's report DMA (NAKed while idle) or the input's effect. A divergence in Q points first at core 3 (its presence, its enumeration DMA, the pad's report DMA,
      its traffic, the idle events it publishes). A clean Q rules out ONLY a perturbation that diverges within Q's length (about 60-90 s; the boot is one sample; draft 2b, C3-2: draft 2a said the pad's traffic was "already" separated).
      A divergence after the first user event is one of three causes NOT SEPARATED by this boot: the input path; a perturbation coupled to the keyboard's or the mouse's report traffic; or a rare or late-showing perturbation of what Q
      already contains (core 3's presence and traffic, the pad's report DMA) whose first divergence falls after the first user event. NEITHER FAIL ROW CLEARS CORE 3. H+U hashes core 3 without core 2 (D15.3's
      design): the shipped mix of two workers is never hashed (N-10).
 THE DECISION: the acceptance's Oracle row is read on H+U (not on the shipped image, which has the flip core); a FAIL of either kind stops the switch (SPEC 5.13); the alternative on a FAIL (the Oracle on the RP2040 hash image and the USB path's
 equivalence recorded as host-only) is HIS decision at that moment, not made here, and would record HK10 as NOT READ, never as cleared (R-HU-DMA stays open with the failing log).

A6.7 THE ONE EDIT OF main.c (Amends row 9 of A3.2's list is unchanged; SPEC DS-5.9; THE SESSION'S CHOICE (A6-v))
 The status line's " usb:" field (usb0_status_field) is printed also in the no-flip branch of the status line, under #ifdef AM_CORES_USB; usb0_after_status and usb0_kb_capture are already outside the flip block. With AMINDS_USB_HOST off the line is not compiled. [PROBE: the H+U image builds with it]
 Draft 2 (C-3): the hunk is DECLARED (R0577_DECLARED carries main.c beside the CMakeLists; tests/r0542_frozen_view.py's twentieth layer covers both): the declared-patch chain is pinned with zero fuzz and the call sits next to R0568's own hunk,
 so check_smp_barrier.sh B11 fails on main.c without the layer [PROBE response_1]. On core 0's side, check_usbh_structure.sh (g) on the H+U ELF shows usb0_status_field reached only from ks_on_status and no USB function reachable from the
 per-line roots [PROBE response_1, on the Gate 1 probe's ELF: "OK 46 functions reachable from the 11 per-line roots"].

A6.8 ANNOTATIONS (no change of the annotated text): ADR-0070 D2/D3 (the hash image may carry the wire as its input source; the record is after the bridge; the capture may hold `[USBH]` lines); ADR-0034 A2/A5 (one input source per image: the shipped image's source is the wire since P6, the RP2040 image's UART0); ADR-0089 D3.3 and R-MMU-LOWPERI (stays registered, his D4 a: no MMU change; the USB images' one extra Device block is the only difference, as D3 says).


AMENDS (the table)
------------------

| # | text amended | kind | what it says after |
|---|---|---|---|
| 1 | D2.1 "default OFF", D2.3 identity | AMENDMENT | A6.1 |
| 2 | D2.2 R0568-2, R0568-4 | AMENDMENT | A6.2 |
| 3 | D4 U1 "AFTER the core-2 branch" | AMENDMENT of wording | A6.3 |
| 4 | D16.1 "every default image; the shipped image" | annotation | A6.4 |
| 5 | ADR-0084 D15.3's last sentence | annotation | A6.5 (re-argued, A6.6) |
| 6 | ADR-0070 D2/D3; ADR-0034 A2/A5; ADR-0089 D3.3 | annotations | A6.8 |
| 7 | ADR-0091 A1.2 (the drives' deny term) | by ITS OWN amendment (docs/adr_0091_a2_draft.txt) | - |
| 8 | ADR-0086 A3.11, A4.5 | by ITS OWN amendment (docs/adr_0086_a6_draft.txt) | - |
Unchanged: D3-D15 (the split, the handover, the worker's rules U2-U12, the K range, the pace, the log, the enumeration); A1-A5 but for the clauses above; the packet contract and ADR-0093; the Frozen Reference, the Oracle, the machine.


ALTERNATIVES CONSIDERED
-----------------------

(a) A new CMake option AMINDS_INPUT={USB,RP2040} selecting the whole set. Rejected: a fifth option and a new banner or witness for what the existing four spell; the chain makes `-DAMINDS_USB_HOST=OFF` the one switch (Smallest Correct Change).
(b) The four defaults ON with only the drives' deny terms (no BOARD_HASH, CORE0_PROBE, USB_PROBE, FLIP_CORE). Rejected by the probe's own reading of G0 1.5: every existing H recipe would stop configuring or gain core 3's worker.
(c) A hash image with the keyboard alone. Rejected as the sat image: the worker the shipped image runs is the four-option worker, and the Oracle then records three kinds of event; the keyboard-alone combination is allowed by the refusals (A6.2) and may be built.
(d) Reading the Oracle on the shipped image. Impossible by construction: the shipped image has the flip core and refusal (16) refuses it with the hash.
(e) Amending ADR-0084 D15.3 instead of annotating it. Rejected (R0573 KB-3.4's correction): the configuration has no flip core, which is what D15.3 prescribes.
(f) Not editing main.c and reading the hash boot without the usb field. Rejected: the reader's U-IDLE precondition and the TORN rule need the counters (SPEC DS-5.12).


CONSEQUENCES
------------

The default image changes (the pair); the RP2040 image and every excluded image are what they were; one new image kind (H+U) exists for research and the sitting; four frozen checks are amended by name (SPEC 7); the records of earlier releases are not edited. The cost is the sitting's two boots and the Oracle's residue. The rollback is the delivered RP2040 image.


ACCEPTANCE OBLIGATIONS (host; the sitting's rows are the sitting plan's)
-------------------------------------------------------------------------

AT-1..AT-5 of the SPEC (T-DEFAULT, T-RP, T-ID, T-HU-REFUSALS, T-HU-ELF, T-WIRE-H, T-HU-CAP, T-DELIVER); the strict structure checks; the verify on a clean clone at Gate 3 (not run at Gate 1).


REGISTER ROWS IT TOUCHES
------------------------

Closes: R-USB-HASHUSB (when boot 2 reads), R-XD-USBXD (by ADR-0086 A6). Opens: R-HU-DMA (the residue A6.6 (F); trigger: an Oracle FAIL of either kind; a watch after a PASS), R-HU-UART (the capture's transport), R-RP-IMAGE (draft 2,
replacing draft 1's R-RP-NAME: the RP2040 image is the file kernel8-r0575-shipped.img; trigger: the first release whose tree no longer rebuilds those bytes, which then delivers a new RP2040 image under its own name and asks him D2 a's boot
question). Stays: R-MMU-LOWPERI, R-USB-PTR-UNPLUG-BOARD, R-USB-PAD-REAL/-IDENT (decided at the freeze).


QUESTIONS FOR FRANCESCO
-----------------------

None at Gate 1 (his five answers cover D1-D5), none at Gate 2 (draft 2: every finding answered within his answers and the texts he ratifies). The named decisions A6-i..A6-v are for his ratification with the text; draft 2 adds to them the
eighteenth term (A6.1, part of A6-i) and the refusal of W with the host (A6.2 item 4, part of A6-ii).


REVISION LOG
------------

| item | disposition | where |
|---|---|---|
| draft 1, 2026-12-01 | Gate 1 draft from Gate 0, his answers D1-D5 and the host probe | this file |
| draft 2b, 2026-12-01 | narrow re-review 3 (C3-2, C3-3): A6.1 item 3's label; A6.6 (F)'s three unseparated causes | docs/gate2/response_3.md |
| draft 2a, 2026-12-01 | narrow re-review 2 (C2-1, C2-2, N2-3): A6.4's reasons; A6.6 (F)'s mount lines and the pad's report traffic in Q | docs/gate2/response_2.md |
| draft 2, 2026-12-01 | Gate 2 attempt 1 (B-1, C-2, C-3, C-5, C-9, C-10, N-5, N-6, N-10): A6.1 items 1, 3, 5; A6.2 items 1, 4; A6.3's recorded comment; A6.4's delivery; A6.6 (F) and its decision; A6.7's declared hunk and (g); the register rows | docs/gate2/response_1.md |


AMENDMENT A7 (R0578; RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)", draft 4; the draft is releases/R0578_USB_Two_Players/docs/gate1/adr_0090_a7_draft.txt, placed at Gate 3) - the option AMINDS_USB_PAD2 and its computed default; the assignment state on core 3; three counters and one note; the K range UNCHANGED
======================================================================================================================================================================================================================================================================================================================================

Status: RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)", releases/R0578_USB_Two_Players/docs/gate2/risposte.md; the question releases/R0578_USB_Two_Players/docs/gate2/domanda_ratifica.md); placed 2026-12-03 at R0578's Gate 3; IMPLEMENTED on the host at Gate 3; NOT frozen (Gate 5). The text ratified is draft 4, placed from releases/R0578_USB_Two_Players/docs/gate1/adr_0090_a7_draft.txt, unchanged below this status; its paths docs/..., specs/... and tests/... are the release folder's (releases/R0578_USB_Two_Players/); the dated notes of its AMENDS / ANNOTATES rows are applied inline, in the project's form. The draft's own status line read: "PROPOSED, draft 4 (2026-12-03; Gate 2's narrow re-read applied: docs/gate2/revision4_record.txt), revision 3 after the blind Gate 2 round 2 (PASS WITH CHANGES; docs/gate2/round2_review.txt, answered in docs/gate2/revision3_record.txt); before it draft 2 (docs/gate2/revision2_record.txt); for a narrow round 2 and his ratification before code. Drafted against ADR-0090 D1-D16 with A1-A6 (A6 = R0577, FROZEN 2026-12-02) as on main 5af848a1. Letter A7 follows A6 (checked free by a read on 2026-12-03)."
SPEC = specs/usb_two_players.txt rev 4 ("TP-n.m"). His decisions that bind it: R0578 D1 a, D2 a, D3 a, D4 b, D5 b. Companion texts: ADR-0034 A3 (the wire, the model), ADR-0093 A3 (the assignment), ADR-0068 A3, ADR-0086 A7, ADR-0069 A2.
Model in force: Sonnet 5.5. Texts only.

DECISIONS
---------
A7.1 THE OPTION (amends D2.1 and A6.1; SPEC TP-3.1-3.4): AMINDS_USB_PAD2, macro AM_CORES_USB_PAD2 (the AM_CORES_ prefix of every USB option's macro since R0573, so that tests/r0542_frozen_view.py resolves it OFF; G2-5 (c); rev 1 said AM_TWO_PLAYERS) defined on EVERY unit of an image built with it (the layout of three structs depends on it: the AM_EXT_DRIVES precedent); needs AMINDS_USB_PAD (refusal R0578-1, hence needs the whole chain and the wire); its default is COMPUTED as A6.1's:
     ON iff S and the effective AMINDS_USB_PAD; banner token " usb-pad2=on" after " usb-pad=on". `-DAMINDS_USB_HOST=OFF` therefore still gives the RP2040 image through the chain, byte-identical to kernel8-r0575-shipped.img when named r0575-f (T-RP); `-DAMINDS_USB_PAD2=OFF` gives R0577's image (== kernel8-r0577-shipped.img when named r0577-f).
     WHICH IMAGES CHANGE BYTES: the shipped default F, the two typed-OFF USB images (-DAMINDS_DISK_MENU=OFF, -DAMINDS_EXT_DRIVES=OFF: S reads neither; G2-9) and, if typed, the hash image H+U; no other (SPEC TP-3.5, the matrix of DS-8.2 re-run). The host's identity is shown by the R0541 method and by the exporter's output, not by Debug-object cmp (G2-4).
A7.2 THE K RANGE IS NOT AMENDED (A5.3's test applied to itself: every rule keeps its meaning and its lists): no new entry point (the seventeen stay), no new call (usbh_kbd_free, usbh_ptr_send, usbh_ptr_finish, usbh_log, am_hid_mount_count are on the lists), no new function address, no static or global object; the new code is inside usb_ptr.o's
     existing static always_inline helpers (usb_ptr.c:78-83's rule is unchanged). check_usb_worker.sh, the den and flip scans and check_cores_board_structure.sh pass UNCHANGED on the candidate's ELF (T-ELF); if one does not, the release returns to Gate 1 with that finding alone (A5-N2's escalation clause). [SPEC TP-7.11]
A7.3 THE STATE (annotates D6.3; SPEC TP-7.10): under AM_CORES_USB_PAD2 the pad slot gains `ord` (uint32) and `dev` (uint8, taking one of the slot's two rsv bytes: 52 -> 56 bytes [G3]) and the pool gains pd_ord, p2_on (0, 1 or UNKNOWN = 2: no new storage, R2-1), p2_sent (a six-bit word or 0xFF = unknown) and the note's stored tuple pl_m, pl_on, pl_d0, pl_d1 (R2-6: TP-7.12 writes the note when the tuple changes, so the last one written is state; all zeroed by usbh_ptr_init and by DEAD) (no p2_first: the repeat is declined); every datum in usbh_state.ptr, none static (K4); the sizeof assertions and the % 128 rule are re-pinned at Gate 3.
A7.4 THE ASSIGNMENT RUNS ON CORE 3 at the call sites of R0576's usbh_pad_publish (the reconcile of ADR-0093 A3.4), and the mouse's mount and unmount reach it in the same publication group; no call is made from the K range to any unit it did not call before. Bounded: a loop over 8 slots and an 8 x 8 comparison; never in a poll's critical path beyond a pad report.
A7.5 EVIDENCE (annotates D6.4 and D14; SPEC TP-7.12): stat.px grows from 16 to 19 words under the macro (PX_P2ON, PX_P2OFF, PX_P2SW; 368 of the 384 bytes, the block's size unchanged); one note subject USBH_NOTE_PLAYERS (APPENDED after USBH_NOTE_PTSTAGE: existing values unchanged), written at every change of the tuple (M, p2_on, D0's device, D1's device); the status line's " px:" token grows by three words. PT_MOUNT and PT_UNMOUNT stay the mouse's own frame's (SPEC TP-7.6 (f)).
A7.6 NO REPEAT (SPEC TP-7.8; rev 1 proposed one and Gate 2 round 1 DECLINED it): usbh_ptr_tick is NOT edited; its early return for "no mouse" stands, so the mouse's stat block never runs with no mouse (a test and a mutant pin it: SPEC row 23, M26). The native image has no loss path for a published owner frame (SPEC TP-5.11).
A7.7 THE FROZEN VIEW (G2-5; SPEC TP-3.8): R0578 edits src/hal/rpi4/CMakeLists.txt, which tests/r0542_frozen_view.py pins through a chain of declared patches: a TWENTY-FIRST LAYER (R0578_DECLARED, undo_r0578, the declared patch cut by recut_declared_r0578.sh, its pin), the chain's consumers (check_cores_default.sh CD1, check_usbh_structure.sh (a), check_usbp_structure.sh (a)) amended by name, check_smp_barrier.sh B12's pins moved (R0549_PINS and R0541_CCO_PIN, the sha256 of check_component_observation.sh itself, R2-5), check_component_observation.sh (18)'s two-players view; the C files need no layer (the macro begins AM_CORES); the checks that read every AM_CORES* macro ON (check_cores_structure.sh CS1-CS9, check_component_observation.sh row (7c)) are READ with the macro defined and expected to pass unchanged (SPEC TP-3.8 (f)); the host libraries are not named aminds_machine_cores*.
A7.8 WHAT A7 DOES NOT CHANGE: U1-U12; A3.1's exception X1-X3; the named device; D2.2, R0568-4; D6.1; D12; D13; D16.3(c); A5's classifier; A6's defaults for every other option; the Frozen Reference and the Oracle.

AMENDS / ANNOTATES (dated notes at Gate 3, after ratification)
| ADR-0090 D2.1/A6.1 (the options and their defaults) | the fifth computed default and the refusal R0578-1; the identity statement of A6.1 holds for every image the new option's predicate excludes |
| ADR-0090 D6.3, D6.4, D14.1, D14.3 | A7.3, A7.5 |
| ADR-0090 A5.3 (K lists), A4.2 | NOT amended: an annotation records that the candidate's checks pass unchanged |
| ADR-0090 D2.4 (the banner) | the token |
REGISTER: R-USB-TWOPAD-REAL (R-TP-REPEAT closed at birth, declined). QUESTIONS FOR FRANCESCO: none new (the default ON follows his D1 a: "quella che usi").
