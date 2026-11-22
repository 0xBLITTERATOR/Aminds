ADR-0034 AMENDMENT A2 - FIRST-DRAFT OUTLINE (R0566 Gate 0)
==========================================================

Status of this text: an OUTLINE, written at Gate 0 so that Gate 1 drafts against
a stated shape. NOT a draft for ratification. The Roadmap's sequence (section
9B, "ADR-0034 Amendment A2 (Q2 a)"): drafted at P1's Gate 1, put to a blind
Gate 2 (on Opus, Q10 a), ratified by Francesco before any code. Its direction
is his already: Q2 a, "ADR-0034 Amendment A2, a variant D: the Pi decodes HID
on core 3 and emits the same event stream over a memory link; the packet
contract stays binding; its text ratified at the first release's Gate 2"
(decisione.md).

Working title: "Amendment A2 - variant D: the HID decode on the Pi, the same
event stream over an in-memory link; the virtual keyboard MCU; one set of
portable units for two producers".

-------------------------------------------------------------------------------
0. WHAT A2 MUST SETTLE AT P1, AND WHAT IT ONLY ANNOUNCES (N2 a)
-------------------------------------------------------------------------------
N2 a puts the virtual wire in P4. So A2, ratified at P1, has two kinds of
clause:
- SETTLED at P1 (the move needs them, and D1's variant needs saying once):
  D1's fourth variant; D3's placement rule restated; D4's "two codebases"
  restated as two producers of one set of portable units; D5's and A1's
  "on the RP2040" sides; where the units live (src/hal/usbhid/, move_plan.md).
- ANNOUNCED, decided at the release that first needs it (each its own text,
  blind Gate 2, his ratification before code, Manifest 6.3; Roadmap 9B lists
  them): the packet contract's section 1 (a third link, the in-memory ring)
  and section 3 (STATUS attached sent by the worker) and ADR-0068 D4 / A1.D3
  with the wire (P4); ADR-0079 D1.3, ADR-0084 row 1 and the third worker rule
  set with the worker (P3); ADR-0084 D3.5 (the notify, an initialisation-time
  mailbox caller on core 0) and the memory map (mmu.c, R0374, no ADR) with the
  probe (P2); ADR-0086 D1.1 and D2.5's wording with the move (here, if it is
  only wording) or the wire. A2 names each, with the release, and decides none
  of them.

-------------------------------------------------------------------------------
1. CONTEXT (what the draft will cite; each already in the research)
-------------------------------------------------------------------------------
- D1 (ADR-0034:115-125, RATIFIED 2026-08-29) adopted variant B; its
  Alternatives (:80-111) are A and C only; D1's "B is the only candidate that
  natively solves USB" was true of the three weighed (findings F3.1).
- The only texts that weighed a Pi-native stack are non-normative annexes:
  ANNEX_Reactivity_Mechanisms.md:137-141 ("moves entirely off the Pi") and
  ANNEX_Latency_Budget_Platform_Output.md:92-93 (F3.1).
- His decisions: "decisione b" (Circle consult-only), Q1-Q10 "tutte
  raccomandate", Roadmap v2.3 approved ("a: approvo (Recommended)"), N1-N7
  "a: tutte raccomandate (Recommended)".
- The sources this text rests on: HID 1.11 (E5, E6), HUT 1.7 (re-checked,
  ev_hut_keyboard_recheck.md), USB 2.0 ch. 9 and 11 (ev_usb2_ch9_ch11.md),
  xHCI 1.2c; graded by the source ruling ADR-0088 (proposed, P1).
- The facts that make D the same stream: F3.3 (the units are portable C, X3),
  F3.4 (the bridge and its sinks), A2, A6, A7 (the record is transport-blind,
  ADR-0070:203).

-------------------------------------------------------------------------------
2. THE DECISION, CLAUSE BY CLAUSE (outline)
-------------------------------------------------------------------------------
A2.1  D1 gains variant D. Text to draft: "D - the Pi decodes HID itself (the
      VL805 xHCI behind the BCM2711's PCIe, a worker on core 3) and emits the
      same fixed-format event stream into an in-memory link that core 0
      drains where it drains the UART." The Alternatives gain D, weighed on
      D1's own criterion ("indistinguishability is decided at the CIA-A
      model"): D feeds the model exactly as B does (same frames, same
      bridge), so D1's argument for B over A and C holds for D too; what D
      changes is where the decode runs, and its cost is new platform work
      (PCIe, xHCI, hub; Roadmap 9B). D1's prohibition ("no release may
      reintroduce wire-level sampling on the Pi without reopening this ADR")
      STAYS: D samples no wire. B STAYS ratified and buildable (Q5 a): one
      source per image, chosen at build time; the default is B until P6,
      then D, with B the rollback until the closure of the first milestone
      opened after P6's freeze (N3 a).
A2.2  D2's path text gains the D path beside B's:
      "USB device -> [VL805 xHCI, PCIe] -> [core 3: HID decode + keymap +
      packetizer] -> in-memory ring -> Pi Platform Driver (core 0) -> HAL ->
      ..." with everything from the platform driver on unchanged. D2's
      invariant ("No physical input driver directly changes CIA state") is
      restated as holding for both paths, word for word.
A2.3  D3's placement principle: "Everything a real A500 keyboard MCU owns ...
      lives on the RP2040" becomes "... lives in the virtual keyboard MCU":
      the units of src/hal/usbhid/, wherever they run (the RP2040 under B,
      core 3 under D). The dividing line stays the D4 packet. The list of
      what the MCU owns is restated whole: the keymap, Caps Lock locking and
      its LED (the LED's SET_REPORT is new under D, his Q8 a; HID 1.11 F.3;
      HUT 1.7 footnote 6: Caps Lock is a non-locking key the host latches),
      the reset combo, F12's host map (ADR-0086 D1.1), the mouse's CPI
      conversion (A1), the pad mapping and the Competition Pro's stored
      descriptor (R0472 C-PAD3).
A2.4  D4: "The Pi HAL and the RP2040 firmware are separate codebases with
      separate provenance and versioning" becomes: two PRODUCERS (the RP2040
      firmware, the Pi's core-3 worker) built from ONE set of portable units
      in src/hal/usbhid/, plus each producer's own glue (firmware/rp2040/
      src/main.c; the Pi's driver, from P3); the frozen packet contract
      binds both producers and the one consumer (the bridge). The fields
      {ver, seq, type, arg, chk}, the version nibble's rule (A1.6 (5) and
      ADR-0086's annotation) and "post-keymap values, never a HID usage"
      are unchanged. The RP2040 keeps its separate build and its own
      versioning of main.c; the units' versioning becomes the repository's.
      Reason recorded: two copies of the keymap would be the drift D4's
      single contract exists to prevent.
A2.5  D5's "the keymap ... wholesale on the RP2040 side" and its list of what
      the RP2040 owns: "on the RP2040 side" becomes "in the virtual keyboard
      MCU (A2.3)". ADR-0086's annotation of D5 (the usage-to-host-function
      table) reads the same way.
A2.6  A1's side: the CPI conversion "on the RP2040, beside the keymap"
      (packet contract section 2, the PTR_DX row) becomes "in the virtual
      keyboard MCU, beside the keymap". No unit, no constant changes
      (AM_MOUSE_DEFAULT_CPI 1000, am_mouse_report.h:46-62).
A2.7  Where the units live and how the move is proved: move_plan.md sections
      1-4 by reference (src/hal/usbhid/, tests/hal/usbhid/, the differential
      byte-identity proof P-1..P-4, the check M1-M7). The repository-structure
      side is his Q9 a; the exact layout his question D1.
A2.8  What A2 announces and does not decide: section 0's list, each with its
      release (P2, P3, P4), so that a reader of ADR-0034 finds every text
      that will move with it.
A2.9  The annex: Annex A.4's "moves entirely off the Pi" gets a dated
      annotation (not a rewrite), pointing here.

-------------------------------------------------------------------------------
3. WHAT DOES NOT CHANGE (the draft states it, so Gate 2 can check it)
-------------------------------------------------------------------------------
D2-D4's invariants (events, not wires; the packet after the keymap; the CIA
model the one point of entry); D3's whole CIA-A side (SDR, SP, handshake, the
special codes generated in the model); D6-D9; A1's five types and the v1 frame;
ADR-0086's HOST type; ADR-0068's port, ADR-0070's record and the board hash;
src/machine/ (nothing), the Frozen Reference, the Oracle (Roadmap v2.3 section
12: no device added).

-------------------------------------------------------------------------------
4. AMENDS / ANNOTATES TABLE (to draft at Gate 1, each row checked against its
   text, in ADR-0086's form "> [Amended by ADR-0034 A2 (R0566), RATIFIED ...]")
-------------------------------------------------------------------------------
  1 ADR-0034 D1 ...................... amended (A2.1)
  2 ADR-0034 Alternatives ............ amended (variant D added)
  3 ADR-0034 D2 ...................... amended (the D path), invariant unchanged
  4 ADR-0034 D3 placement principle .. amended (A2.3)
  5 ADR-0034 D4 ...................... amended (A2.4)
  6 ADR-0034 D5 and ADR-0086's annotation of it ... amended (A2.5)
  7 ADR-0034 A1 (the PTR_DX side) and the packet contract section 2's PTR_DX
    row ............................. annotated (A2.6); the contract's sections
    1 and 3: NOT here (P4)
  8 ADR-0086 D1.1 ("The RP2040 also owns the usage-to-host-function table")
    ... annotated (wording, A2.3); D2.5 ("the RP2040's lock moved"): annotated
    if wording only, else P4
  9 ANNEX_Reactivity_Mechanisms.md A.4 ... annotated (A2.9)
 10 ADR-0008 ......................... unchanged, stated (findings A8)
 11 the Manifest ...................... unchanged (Q4 a), stated

-------------------------------------------------------------------------------
5. QUESTIONS THE DRAFT WILL CARRY (Gate 1; not asked now unless his)
-------------------------------------------------------------------------------
- None of A2's own content needs his answer before Gate 1: the direction is
  Q2 a, the layout is question D1 of this Gate 0, the sources question D2.
- Gate 2's checks to invite (blind reviewer): that every "on the RP2040" in
  ADR-0034, the packet contract and ADR-0086 is dispositioned (a sweep, as
  ev_repo_sweep X2, re-run on the base); that A2.1's weighing does not
  re-weigh B against its own evidence (protocol B-iv); that the announced
  texts (section 0) are only announced.
