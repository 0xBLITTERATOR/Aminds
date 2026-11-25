R0568 - NATIVE USB INPUT, P3: ENUMERATION ON CORE 3 (the worker, the xHCI host, the hub and its TT, plug and unplug)
====================================================================================================================

Status (2026-11-25, Gate 3 on A2 DONE at the host layer): docs/gate3_a2_record.md. The S2b image delivered 2026-11-25; next S2b (his), then Gate 4. Tests first (the fake's F1-F5,
N36-N49 and N38u, T-ENC-U's records, read_s2.py with --kbd and H32-H35), the code at ef6613bc, T-ENUM 90 of 90, 106 mutants (103
killed, K4, K10, K96 equivalent argued), the identity PASS (F = kernel8-r0569-shipped.img, 10.8 (b) SAME), the full verify
VERIFY_EXIT=0 (35,107 PASS, first attempt), the S2b image built twice, cmp-identical, sha256 98069226...dde3b, its strict structure
check SAME (rule L information at S2b), the run sheet docs/gate4/run_sheet_s2b.txt. Next: Gate 4, the coordinator's delivery, then
S2b (his). (2026-11-25: the status below said Gate 3 on A2 was next, true only until it ran. Fixed, not worked around.)
Status (2026-11-25, A2 RATIFIED and placed): ADR-0090 Amendment A2 RATIFIED by Francesco 2026-11-25, "a: ratifico
(Recommended)" (draft 3 at e8ff0e39), with his Q2 "a: no, niente richiesta in P3 (Recommended)" and Q3 "c: T3 sempre sui
tre (Recommended)" (docs/gate4/risposte_s2.md). Placed: A2 at the end of docs/adr/0090-native-usb-host-stack.md, its
dated notes at D6.1, D8.2, D9.4, D11.2, D11.4, D12.3, D14.1, D15, the hypothesis register, the conventions table, the
Register and A1.6; specs/usb_host.md at revision 6 (A1-A24, B5-B9 as dated notes; A25 not applied, his Q2 a). AT-1c
(spec 13, A20): A2 ratified after a blind Gate 2, before any code of A2's. Next: Gate 3 on A2, then S2b. (2026-11-25: the
status below said his ratification was next, true only until he gave it. Fixed, not worked around.)
Status (2026-11-25, A2 draft 3): the narrow attempt 2 read draft 2 PASS WITH CONDITIONS (docs/gate4/a2_blind_review_2.md,
d6ac8d6f); C-1..C-5 and N-1..N-8 disposed in docs/gate4/a2_response_2.md and applied in draft 3 (texts only); H34 REFUTED
from the joystick's cc 36 branch only (the coordinating session's choice). Next: his ratification on
docs/gate4/ratifica_a2.txt. (2026-11-25: the status below said a narrow re-review was next, true only until it ran.
Fixed, not worked around.)
Status (2026-11-25, A2 draft 2): A2's blind Gate 2, attempt 1, BLOCKED (docs/gate4/a2_blind_review_1.md, c417f4fa: B-1..B-4,
C-1..C-7, N-1..N-11); every finding disposed in docs/gate4/a2_response_1.md and applied in draft 2 of the amendment, the
spec delta, the S2b plan and his sheet (texts only, no code). Among them: candidate (c), an FS periodic fault through the
TT, is NOT excluded by S2 and S2b's H34 separates it; his sheet carries three neutral questions (ratification; a HID class
request; what his keyboard statement does to T3). Next: a narrow re-review, then his ratification. (2026-11-25: the status
below said the blind Gate 2 was next, true only until it ran. Fixed, not worked around.)
Status (2026-11-25, back to Gate 1): Gate 3 DONE (verify PASS, VERIFY_EXIT=0, 35,055 PASS at aed77d0c; the S2 image
a60f5041...6ab8; docs/gate3_record.md). Sitting S2 sat 2026-11-25 and read FAIL (T3, T5): the mouse delivered (2,444
reports), the keyboard (a wireless receiver, 3151:4011, his "senza fili (ricevitore)") and the joystick did not, nor the
replugged joystick; rule L held in all 109 windows (information); docs/gate4/s2_record.md, s2_investigation.md,
risposte_s2.md. His correction "a: torna al Gate 1 (Recommended)": R0568 returns to Gate 1 with ADR-0090 Amendment A2,
DRAFT 1, PROPOSED, texts only, no code (docs/adr_0090_a2_draft.txt; specs/usb_host_rev6_delta.txt; the S2b plan
docs/gate4/sitting_plan_s2b.txt; his sheet docs/gate4/ratifica_a2.txt). Next: A2's blind Gate 2, then his ratification,
then placement and Gate 3 on A2, then sitting S2b (one boot). (2026-11-25: the status below said Gate 3 was part done,
true only until Gate 3 was completed, S2 sat and his correction. Fixed, not worked around.)
Status (2026-11-24, Gate 3 part done): the worker, core 0's unit, the fake and T-ENUM (32 of 32), T-ENC-U, T-INTV committed
(b32cfabc), not built by any image yet; check_flip_mbox.sh amended (part 1). Finding G3-F1 blocks the S2 image and is his (the log
drain inside the status line); G3-F2 and G3-F3 recorded. What remains is listed in docs/gate3_record.md section 5. (2026-11-24: the
status below said Gate 3 proper was next, true only until it began. Fixed, not worked around.)
Status (2026-11-24, placement done): Gate 1 placement DONE. The dated notes of ADR-0090's Amends table (rows 1-14)
and of A1's tables placed in ADR-0074, 0075, 0079, 0081, 0084, 0088, 0089, 0034, in ADR-0090's own lines (A1's "RATIFIED
TEXT THAT CHANGES") and in SIMD_PATHS_MILESTONE_STATE.md's R-SMP-MAPCOUPLE and R-PRES-CORE3 rows; spec revision 5 applied
to specs/usb_host.md (A0-A37, Part B carried as 11.1a, 11.2a and section 12's K55-K76; the scripts, every anchor checked:
docs/gate3/apply_rev5_script.py.txt, docs/gate3/place_notes_script.py.txt). Next: Gate 3 proper (spec 14 steps 3-7).
(2026-11-24: the status below said placement was part done, true only until this commit. Fixed, not worked around.)
Status (2026-11-24, placement begun): the N-9 change's mechanical check applied as a second dated change (1091acc2: C-7
fix (a), C-8, N-9, N-10; his "a: confermo le due letture (Recommended)"). Gate 1 placement, PART DONE: ADR-0090 with
Amendment A1 placed as RATIFIED (docs/adr/0090-native-usb-host-stack.md, to be converted to .md); ADR-0088 Addenda A1
and A2 appended as RATIFIED. NOT YET DONE: the dated notes of ADR-0090's Amends table and of A1's table in the other
ADRs and state files; spec revision 5 applied to specs/usb_host.md; then Gate 3 proper (tests, code, mutants, identity,
verify, the S2 image, the run sheet). (2026-11-24: the status below said placement was next, true only until it began.
Fixed, not worked around.)
Status (2026-11-24, ratified): ADR-0090 AMENDMENT A1, the spec's revision 5, the S2 sheet and ADR-0088 ADDENDUM A2
RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)" (A1 draft 3 at 1aeed184; the mechanical check PASS WITH
CONDITIONS, C-6, N-8: docs/gate3/a1_mechanical_check.md). N-9 revisited on the corrected premise: "b: tollerare 14h
(Recommended)", replacing his earlier (a); applied as one dated change (the 14h reading, at=14 and note psi14, N33 (c)
and (k)-(m), K71-K74) with N-8 (w50_pre stated), texts only; next the reviewer's mechanical check of that change, then
placement and Gate 3 step 2. (2026-11-24: the status below said a mechanical check and his ratification were next, true
only until them. Fixed, not worked around.)
Status (2026-11-24, after A1's Gate 2 attempt 2): ADR-0090 A1 AT DRAFT 3, ADR-0088 A2 AT DRAFT 2, the spec delta at draft 3,
texts only. The narrow blind attempt 2 returned BLOCKED on B-3 alone (textual; the questions recorded verbatim in
Italian by the coordinating session at 80c8f687) with C-1..C-5 and N-1..N-7 (docs/gate3/a1_blind_review_2.md), every
one disposed (docs/gate3/a1_response_2.md). Next: the coordinator's mechanical check, then his ratification.
(2026-11-24: the status below said a narrow re-review was next, true only until attempt 2. Fixed, not worked around.)
Status (2026-11-24, after A1's Gate 2 attempt 1): ADR-0090 AMENDMENT A1 AT DRAFT 2, with ADR-0088 ADDENDUM A2 (draft 1),
texts only, no code. The blind Gate 2 attempt 1 on draft 1 returned BLOCKED (B-1, B-2, C-1..C-7, N-1..N-12;
docs/gate3/a1_blind_review_1.md); every finding disposed by id (docs/gate3/a1_response_1.md), with his answers B-2 "a:
aggiunta all'ADR-0088 (Recommended)", C-4 and N-9 "a: fermare il controller (Recommended)", C-1 "a: no, si scrive NON
SEPARABILE (Recommended)", C-5 kept as ratified (docs/gate3/risposte_a1_impact.md). Revised: the A1 draft, the spec delta
(draft 2), the S2 sheet, his sheet (one question, neutral). Next: the coordinator's narrow blind re-review, then his
ratification. (2026-11-24: the status below said draft 1 was next to a blind Gate 2, true only until attempt 1. Fixed,
not worked around.)
Status (2026-11-24, later): ADR-0090 AMENDMENT A1 DRAFTED, texts only, no code (docs/adr_0090_a1_draft.txt; the spec's
revision 5 as a delta, specs/usb_host_rev5_delta.txt; the S2 sheet revised, docs/gate3/sitting_plan_a1.txt; his sheet
docs/gate3/ratifica_a1.txt, one question). It carries his answers of 2026-11-24 (docs/gate3/risposte_a1_impact.md): X-1
and X-2 "a: sì, come in R0567 (Recommended)" (the disable on every FAIL after the notify; Command 0 before BAR0 is
sized), F-1 "a: sì, come R0567 (Recommended)" (AT-4: no new rejection), X-3 "a: convenzione dichiarata (Recommended)"
(the PSI dwords read and logged, HS from them, FS 1 and LS 2 behind the hub as a declared convention; H30, H31 read at
S2, their refutation signatures named before the sitting; docs/gate3/x3_psic_investigation.md), and the sixteen class
(i) items of docs/gate3/a1_impact.md. Next: the coordinator's blind Gate 2, then his ratification, then Gate 3 step 2.
(2026-11-24: the status below said Gate 3 stopped with three items with him, true only until his answers. Fixed, not
worked around.)
Status (2026-11-24): GATE 3 STOPPED AT ITS STEP 1 (the impact of ADR-0089 Amendment A1 and of S1/S1b;
docs/gate3/a1_impact.md). main (405589f7: R0569 and R0567 FROZEN) merged in at 13b013fe. Three items are changes to
ratified text, his to decide: X-1 core 0's disable after a start = 2 is latched at B7's Command write, but the notify
itself sets the VL805's bus master (D-6, S1 and S1b; A1.11 (a.1)); X-2 B7 sizes BAR0 with decode on (A1.11 (a.2)); X-3
S1b reads PSIC = 1 on the USB 2 protocol, which W5 makes DEAD, and the PSI dwords were never read (R-USB-PSIC). No test,
no code, no image. Before it: ADR-0090 and ADR-0088 Addendum A1 RATIFIED 2026-11-23, his words as received "a: ratifico
(Recommended)", texts at 48c9159a (docs/gate0/risposte.md); Gate 2 PASSED (docs/gate2/mechanical_check_3.md).
(2026-11-24: the status below stood at Gate 2 attempt 3, true only until the mechanical check and his ratification.
Fixed, not worked around.)
Status (2026-11-23): Gate 2 attempt 3 (narrow, blind, Opus) BLOCKED on B3-1 with C3-1..C3-6 and N3-1..N3-6
(docs/gate2/blind_review_3.md); every fix applied exactly as the review specifies it (docs/gate2/response_3.md); next
the coordinator's mechanical check of those lines, then his ratification. Before it: Gate 2 attempt 2 (narrow, blind,
Opus) BLOCKED on B2-1 and B2-2 with C2-1..C2-7 and N2-1..N2-8, the
design unchanged (docs/gate2/blind_review_2.md); all applied in revision 3 (docs/gate2/response_2.md); next a third
narrow blind re-review, then his ratification. Before it: Gate 2 attempt 1 (blind, Opus) BLOCKED on four citations (B-1 a-d), with conditions C-1..C-15 and
notes N-1..N-13, the architecture's shape judged sound (docs/gate2/blind_review_1.md); all applied in revision 2 of
ADR-0090 and the spec, the sitting plan, his sheet and the state file (docs/gate2/response_1.md); next a narrow blind
re-review, then his ratification, BEFORE ANY CODE. (2026-11-23: this status said "Gate 1 DONE ... Next: the blind Gate 2",
true until attempt 1. Fixed, not worked around.) Before it: Gate 1 DONE (texts only). ADR-0090 written in full, PROPOSED (docs/adr_0090_draft.md); ADR-0088
Addendum A1 written, PROPOSED (docs/adr_0088_a1_draft.md, the one line his D1 "A" asks for); the spec (specs/usb_host.md);
the S2 sitting plan, final (docs/gate1/sitting_plan.md); his Italian sheet (docs/gate1/ratifica.md, "DA DECIDERE:
niente"). Next: the blind Gate 2 on Opus (gate-architecture-review), then his ratification, BEFORE ANY CODE; Gate 3 follows
R0567's merge to main and the S1 reading (DEPENDENCIES). Branch r0568-gate0 from origin/main 09a66ad7. No src/ change;
nothing built; nothing on the board.
(2026-11-23: this status said "DRAFT. Gate 0 DONE ... Two questions for Francesco, D1 and D2 ... Next: Gate 1", true until
his answers ("A"; "a: sì, una visita sola (Recommended)") and this Gate 1. Fixed, not worked around.)

Milestone. Native USB Input (NATIVE_USB_INPUT_MILESTONE_STATE.md), P3 of six (Roadmap v2.3 §9B). Release numbers are one
sequence across the open milestones; R0566 is P1, R0567 is P2.

Model. Decided once at Gate 0 (rule 10; his Q10 a): Opus at Gates 2, 3 and 4, Gate 2 blind through
gate-architecture-review, Gate 3 through gate-new-mechanism-implementation; Sonnet at Gates 0, 1 and 5. Gates 0 and 1 ran
on Opus 5.5, the session in force: recorded deviations (rule 14; CLAUDE.md, "Model changes are never a reason to stop").

WHAT OPENS IT
- Roadmap v2.3 §9B, P3's row, approved by him 2026-11-22 ("a: approvo (Recommended)"; N1-N7 "a: tutte raccomandate
  (Recommended)").
- ADR-0089 (P2's path, map, DMA policy and notify) RATIFIED 2026-11-23, "a: ratifico (D1 a) (Recommended)"; its D1.2 lets
  P3 keep pcie_rpi4 by its own ratified text.
- His answers to Gate 0, as received (docs/gate0/risposte.md): D1 "A" (USB 3.2 r1.1 admitted as primary for section 8.9,
  the Route String's format, only, by a one-line ADR-0088 Addendum A1); D2 "a: sì, una visita sola (Recommended)" (if S1
  fails, P3 is built stacked on the corrective P2 release and its sitting carries S2 as a second boot, made only after
  "[USBP] RESULT PASS").
- His instructions, verbatim: "ok avvia automaticamente e non chiedermi conferma"; "Ok parallelizza tutto il possibile";
  "dobbiamo ridurre al minimo e all'essenziale i run sulla board". Ratifications of new ADR text and the board sitting
  remain his.

SCOPE (ADR-0090; specs/usb_host.md)
1. ADR-0090 (D1-D16): the units (D1); the option AMINDS_USB_HOST -> AM_CORES_USB, OFF by default, refusals R0568-1..6
   (D2); the split: core 0 keeps PCIe, the notify (ADR-0089 D6.2 unchanged) and BAR0 and hands the controller's address to
   core 3 by one release-store, core 3 owns the xHCI from CNR (D3); the core-3 worker and its rule set U1-U12 with an ELF
   checker and self-test mutants (D4); the pace, WFE on core 3's own generic-timer event stream (EVNTI 11, about one poll
   per 75.85 us; this reverses ADR-0074 D3 step 9's "no event streams" for core 3 in USB-host images only), with the
   counter spin as the fallback (D5); the memory: ADR-0089 D4 (D1 a) carried to contexts and buffers, a 181-page DMA
   block, the private state, the shared cells and the log ring (D6); the controller in steady state and the VL805 quirks
   (D7); enumeration (D8); the hub driver and its TT, the hub order SET_CONFIGURATION / GetHubDescriptor / Configure
   Endpoint (D9); the Slot Context fields, the Route String by USB3 §8.9 (D10); interrupt endpoints and the U7 report
   descriptor (D11); hot-plug and removal (D12); error recovery and DEAD (D13); reporting (D14); the sitting (D15); what
   does not change and rule L on core 0 (D16); the hypothesis register H18-H29 and its dependencies on P2's H1-H17; the
   conventions table; the Amends table (ADR-0079 D1.3, ADR-0084 D1.1/D3.5, ADR-0074 D8 and D3 step 9, ADR-0081 D2.2,
   ADR-0089 D1.2/D3/D4/D6.3, and annotations).
2. ADR-0088 Addendum A1: USB 3.2 r1.1 primary for section 8.9 only, pinned (sha256 26e025a5...).
3. The code (Gate 3, behind the option): src/hal/rpi4/usb_boot.{c,h} (core 0), smp_usb_ctx.{c,h}, usb_cells.h,
   smp_usb_worker.S, usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c, usb_host.h, usb_host_hw.h (core 3); smp_entry.S's
   core-3 branch; main.c's four hunks; R0567's mmu.c and am_fb_rpi4 directives widened; the board CMakeLists.
4. Host proofs: T-ENC-U, T-INTV, T-ENUM (a scripted, non-coherent fake xHCI with a hub model, its TT and the parent-hub
   fields, the VL805 quirk models, the device models, 32 scenarios, golden transcripts), T-MMU-U, T-CELLS, T-BOOT,
   T-WORKER, T-READ2, T-REF2, T-STRUCT-U, T-ID2 (the F, H, bootstrap and probe images byte-identical), the frozen checks
   amended where they live, the mutants K1-K54 (with K45b and K46b-K46d), rule L's structure check (spec 10.8).
5. Sitting S2: one boot of the USB-host image (docs/gate1/sitting_plan.md), read by tests/target/read_s2.py (spec 8).

OUT OF SCOPE
- The HID decode, SET_PROTOCOL, SET_IDLE, the Caps Lock LED, the portable units on core 3, the virtual wire (P4, P5; N2
  a); the guest's input stays UART0 in every P3 image.
- USB 3 SuperSpeed ports and devices (logged and ignored), isochronous and bulk, LPM, test modes, MSI, more than one
  interrupter, multi-TT operation (R-USB-MTT); interrupts and the GIC; re-initialising the VL805 at runtime
  (R-USB-REINIT); a re-power policy after an over-current (R-USB-OVERCURRENT).
- Any change to src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference, src/hal/usbhid/; any default
  image; R0567's units (pcie_rpi4, usb_probe) beyond the two widened directives of spec 3.

DESIGN DECISIONS (the session's, under his instruction; each for him to ratify or change with ADR-0090; listed in
ADR-0090's status as (i)-(xi))
- (i) the split; (ii) the pace and its fallback; (iii) the memory, MaxSlotsEn 8, the page map; (iv) the hub order; (v)
  single TT; (vi) the outstanding HID transfer and the report-descriptor request; (vii) the removal order and the recovery
  budgets; (viii) the bounded drain; (ix) U1-U12 and the runtime guard; (x) the option and its refusals; (xi) the
  conventions table.

ACCEPTANCE (final; spec 13)
- AT-1  ADR-0090 and ADR-0088 Addendum A1 RATIFIED after a blind Gate 2, before any code; placed at Gate 3 unchanged below
        their status lines.
- AT-2  With AMINDS_USB_HOST=OFF the F, H, bootstrap and probe images cmp-identical to B's (kernel8.img and ELF); no
        default ELF holds a USB-host symbol (T-ID2).
- AT-3  Rule L on core 0 does not move: check_cck_structure.sh --verify prints "check_cck_structure: PASS" against
        8d83b210 (BASE_COMMIT 836a7801); the strict comparison of the USB-host ELF against the base ELF (cf3d89b7) reads
        SAME at SC1 and SC2, or its DIFFERS is recorded and S2's rule-L row becomes a criterion; no USB name reachable from
        core 0's per-line functions.
- AT-4  The USB-host image builds; R0568-1..6 fire; check_rpi4_boot_image.sh, check_usb_worker.sh, the den and flip scans
        and the amended check_cores_board_structure.sh pass on its ELF.
- AT-5  T-ENC-U, T-INTV, T-CELLS, T-BOOT pass.
- AT-6  T-ENUM passes: every scenario's transcript equals its pinned golden lines; no violation recorded.
- AT-7  T-MMU-U passes (R-SMP-MAPCOUPLE's re-check).
- AT-8  T-STRUCT-U, T-WORKER, the amended and still-holding frozen checks; every mutant killed; T-READ2.
- AT-9  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock.
- AT-10 S2 (his): read_s2.py, given his "demo come sempre si/no", prints "S2 VERDICT PASS" on r0568_s2_usbhost.log; every
        H18-H29 row recorded CONFIRMED, REFUTED or NOT-REACHED. An INVALID boot is repeated once. A FAIL is the board's
        answer: the release records it and a corrective release follows (Roadmap §9B, Contingency).
- AT-11 ADR-0088's owed row (the four USB 2.0 package files) discharged, the Gate 2 reviewer accepting
        docs/gate0/sources_r0568.md §2.
- AT-1b (ADR-0090 A1, draft 2) ADR-0090 Amendment A1 and ADR-0088 Addendum A2 RATIFIED after a blind Gate 2, before any code
        of A1's. AT-4 read by A1.4: the den scan adds no new rejection on U's ELF (F-1, W9-4 on the shipped ELF,
        recorded separately); the flip scan passes, as ratified. AT-10's
        rows run to H31 (A1.6).
- AT-1c (ADR-0090 A2, RATIFIED 2026-11-25; spec 13 as revision 6's A20 reads it) ADR-0090 Amendment A2 RATIFIED after a
        blind Gate 2, before any code of A2's. AT-6 reads N1-N49; AT-8's mutants run to K100 (K101 not applied, his Q2
        a); AT-10 reads S2b: read_s2.py on r0568_s2b_usbhost.log with his --demo and --kbd answers prints "S2 VERDICT
        PASS"; every H18-H35 row recorded.
- AT-12 Every [P2:Hn] of ADR-0090 re-read against S1's reading and recorded before the S2 image is built; in the
        stacked case of his D2 (a), ADR-0090 D15.5's tolerance rule applied instead, and read_s2.py run with --s1 on boot
        1's capture (a VOID verdict is not a reading of P3).

SITTING. (2026-11-24, ADR-0090 A1 draft: one boot of its own, not stacked - S1b passed and R0567 froze before P3; the
sheet is docs/gate3/sitting_plan_a1.txt, rollback kernel8-r0569-shipped; the text below is the ratified Gate 1 form.)
S2, one boot (docs/gate1/sitting_plan.md): the USB-host image, Spooky Town (a copy), the keyboard in the upper
black socket, the mouse in the upper blue, the joystick in the lower black, replugged into the lower blue during the
demo; he reports "demo come sempre si/no". Batching: joins any visit already scheduled; if S1 fails, by his D2 (a), the
corrective P2 release's visit, as its second boot, made only after "[USBP] RESULT PASS" on the first.

DEPENDENCIES (G0 3; ADR-0090 D15.4, the [P2:Hn] table)
- R0567 (P2), IN GATE 3 NOW, NOT MERGED: P3's Gate 3 FOLLOWS R0567's MERGE TO MAIN (rule 4; Roadmap §10, "Freeze Before
  Progress") AND THE S1 READING. R0567 merges only after its sitting S1 and its Gate 4. P3 builds on pcie_rpi4, the map's
  two descriptors, the DMA policy, the notify and its evidence rule, the stop-and-disable and the mailbox caller amendment,
  each resting on ADR-0089's H1-H17, which S1 has not yet read: every P3 choice resting on one is labelled [P2:Hn] in
  ADR-0090 and re-read at Gate 3's step 2 (AT-12). If S1 FAILS: a corrective P2 release follows; P3 is rebuilt stacked on
  it (his D2 (a)) and its S2 boot rides that release's visit.
  Shared regions with R0567 (the second integrator, R0568, re-amends): src/hal/rpi4/CMakeLists.txt, mmu.c and
  am_fb_rpi4.{c,h} (two directive lines each, widened), main.c, tests/check_flip_mbox.sh (M2, M3, M9), the frozen view,
  check_cores_default.sh CD1, the driver syntax check, R0567's check_usbp_structure.sh.
- R0561 (held, SIMD Paths): machine-side, disjoint in src/; shares the root CMakeLists.txt (host test registration,
  different regions) and, through the frozen view, check_smp_barrier.sh B12: the second integrator re-checks. Rule L: if
  R0561 merges first, S2's rule-L information is read on that base (recorded, so readings are not compared across bases).
- R0569 (Disk Menu long names, Gate 3 running): disjoint in src/ by its own record; src/hal/rpi4/CMakeLists.txt in
  different regions; main.c re-checked at Gate 3 if R0569 edits it.

GATES
| Gate | state | model | record |
| 0 research | DONE 2026-11-23 | Opus 5.5 (rule-14 deviation) | docs/gate0_research.md, docs/gate0/ |
| 1 specification | DONE 2026-11-23 | Opus 5.5 (rule-14 deviation) | docs/adr_0090_draft.md, docs/adr_0088_a1_draft.md, specs/usb_host.md, docs/gate1/ |
| 2 blind review, ratification | PASSED (attempts 1-3 BLOCKED, applied, revisions 2-4; the mechanical check of attempt 3's lines); RATIFIED 2026-11-23 | Opus (gate-architecture-review) | docs/gate2/, docs/gate0/risposte.md |
| 3 tests and implementation | STOPPED AT STEP 1, 2026-11-24; ADR-0090 A1 at draft 2 and ADR-0088 A2 drafted after A1's Gate 2 attempt 1 (BLOCKED, disposed); a narrow re-review and his ratification before step 2 | Opus (gate-new-mechanism-implementation) | docs/gate3/a1_impact.md, docs/adr_0090_a1_draft.txt |
| 4 acceptance (host + S2) | - | Opus; the sitting is his | - |
| 5 freeze | - | Sonnet | - |

ROLLBACK
Revert R0568's merge. The default images are unchanged by construction (AT-2).

REGISTER (rows this release opens or carries; ADR-0090 Register)
- H18-H29: hypothesis -> observation at S2.
- The [P2:Hn] dependencies: re-read at Gate 3 against S1 (AT-12).
- R-USB-RULEL-S2 (new): rule L on Spooky Town with core 3 live, read at S2 as information (a criterion if the structure
  check reads DIFFERS); a failure is owed before P4's Gate 2. Owner P4; trigger S2's reading.
- R-USB-ROUTE (Gate 0's provisional row): CLOSED at ratification by his D1 "A" and ADR-0088 A1.
- R-USB-PSIC (new): S1's PSI mapping if PSIC != 0 for the USB 2 protocol. Owner R0568 Gate 3; trigger S1's L14.
- R-USB-MTT (new), R-USB-OVERCURRENT (new): recorded, not scheduled.
- R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET (the milestone's): unchanged. R-USBP-FWEVID (ADR-0089): its outcome sets
  P3's start rule. R-MMU-LOWPERI: carried. R-SMP-MAPCOUPLE: FIRES again, re-checked, stays open. R-PRES-CORE3 (SIMD Paths):
  annotated, stays HELD. G-GIC, R-SMP-ASYNC: do not fire.

GATE NOTES
- Gate 0 (2026-11-23, Opus): DONE. The four owed USB 2.0 files read and dispositioned; USB 3.2 r1.1 fetched and pinned for
  D1; DDI 0487 D12.2.3 extracted; the subagents' citations spot-checked. His answers D1 "A", D2 (a).
- Gate 1 (2026-11-23, Opus): DONE. Texts only; no build, no verify (R0567's and R0569's Gate 3 hold the host). New sources
  read: DDI 0487 D24.10 CNTKCTL_EL1's EVNTI and EVNTDIR (docs/gate1/ddi0487_md_cntkctl_evnti.txt); the VLI_HUB_TT_QUIRK
  condition re-read at its pin (rpi-6.12.y dcc3a57b, xhci-ring.c blob dee30221, xhci-pci.c blob 0757c969, both checked by
  git hash-object); xHCI 1.2c p.73-74 (the control-transfer recipe), Table 4-7 p.193, Table 6-91 p.470-471, the CRCR
  and PORTSC field types p.367-379. Gate 1's changes to Gate 0's design are listed in ADR-0090's revision log; one frozen
  check Gate 0 did not name is amended (tests/check_cores_board_structure.sh S1's whole-image wfe list).
- Gate 2: next.
