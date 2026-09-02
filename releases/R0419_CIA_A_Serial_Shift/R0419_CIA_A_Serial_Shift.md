# R0419 — CIA-A Serial Shift (SDR / CNT / SP)

**Status:** **FROZEN — Gate 5, 2026-09-02, on Francesco's approval.**
Per §11.2 its artifacts are never edited again. Its Gate 2 passed with
nine conditions all applied; it froze together with R0420 (which
extended its `am_cia` serial surface with `am_cia_serial_phase` and
`am_cia_sp_pulse_take` before this freeze — both are in §4 of its
spec, present at freeze). — all nine applied**; awaiting Francesco's approval and
Gate 5 freeze —
**Date:** 2026-08-29 — **ADR:** ADR-0034 rev 2 (Proposed, at Gate 2;
D1 awaits Francesco's ratification) — the **first release of the
Input milestone**, and R-a of `release_plan_input.md` §2.

## Scope

**IN:** the CIA-A serial receiver — a shift register distinct from
SDR, shifting the SP pin on CNT rising edges in input mode; the
eighth-pulse transfer into SDR with the SP interrupt (ICR bit 3); the
guest's SPMODE toggle as the handshake, driving the open-drain SP line
low. Discharges ADR-0022's deferred "SDR shifting" for the **input**
direction.

**OUT:** every keyboard behaviour — power-up stream, `$F9`, `$FA`,
serialization, `/KBRST` (that is **R-b**); any HAL or host wiring
(**R-c**); the RP2040 firmware (**R-d**). **OUT** also: SDR **output**
mode, which needs Timer A as a baud generator and drives CNT as an
output (node0140) — a separate mechanism with no consumer yet, and it
stays deferred with its own note in the SDR write handler.

## Gate history

- **Gate 0 (2026-08-29):** `docs/research_keyboard_serial_ground_truth.md`
  — Appendix G's ten keyboard nodes, chapter 8's keyboard section and
  the Appendix F serial/ICR/control leaves, all opened; findings
  **F-KB1…F-KB11**; A-iv-quater discharged (no figure node is linked
  from any USED node — verified by extracting outbound links, not
  assumed). Family B: DiagROM, the R0415-approved cross-check.
- **Gate 1 (2026-08-29):** ADR-0034 rev 2 (the Gate 0 record folded
  in), `specs/cia_serial_receiver.md`, this document.
- **Gate 3 (2026-08-29):** implemented in `am_cia.c`/`.h`;
  `tests/machine/test_cia_serial.c` written and green.
- **Gate 4 (2026-08-29):** full `verify` green — **27,187 checks**
  after the Gate 2 repairs, up from 27,136 at R0417's freeze. Both new
  suites run inside it.
- **Gate 2 (2026-08-29): PASS WITH CONDITIONS** — one fresh-context
  Opus reviewer, which independently re-derived every load-bearing
  claim and ran `verify` itself. It confirmed the model correct
  throughout: shift semantics, the eighth-pulse transfer, the
  separation of shift register from SDR, MSB-first, rising-edge-only,
  ICR bit 3 with its mask gate and read-to-clear, the open-drain
  wired AND, and the encoding knob — which it judged **better sourced
  than the record claimed, not worse**. No finding overturned a
  modelled behaviour. Nine conditions, **all applied**:

  1. **F-1** — the `am_cia_e_tick` INMODE comment still said "no CNT
     driver exists this milestone ... no edge ever arrives". R0419 is
     what made that false. Rewritten to state the divergence it
     created; ADR-0022's deferred list amended in place (SDR shifting
     and the SP interrupt source **discharged for the input
     direction**, CNT edge input **restated, not discharged**); the
     pull-up re-attributed to node0172, which states it outright
     where the code had recorded an inference.
  2. **F-2** — the Gate 0 record's own sweep returns **35** nodes, not
     34, and node019A-node019D were undispositioned. Record → rev 2:
     all four dispositioned, node0117 promoted (it is the node chapter
     8 hyperlinks under "the CNT line" and "the SP line"), the false
     blanket "none carries keyboard-serial content" retracted, node0172
     and node0153 added. **node019C now sources `0x62`/`0x63`/`0x66`/
     `0x67`** — codes three artifacts asserted with no citation.
  3. **F-3** — the A-iv-quater discharge was stated more broadly than
     verified. Restated with the command pasted, including the
     case-sensitivity trap (`href`, not `HREF`). One hop out,
     **Figure 8-10 was reachable and unopened**; it is now opened and
     read (it cross-checks node0174's worked example: the B key is
     printed `35`). Figure 8-11's GIF is not in the cache — named as
     owed at R-d, where a key layout is load-bearing.
  4. **F-4** — CC-37 claimed a silence that is not there. node0140
     *does* address output-mode SP: "SP will remain at the level of
     the last data bit transmitted". Rewritten in the code, the spec
     and this document, narrowed to the handshake case both families
     document, and stating that the model makes SP's level
     SDR-independent.
  5. **F-7** — the assertion named for MSB-first used `0x81`, which
     is its own bit-reverse and could not test the property. Replaced
     with `0xB2` and re-mutation-tested: under an LSB-first
     implementation the assertion now fails **on its own**.
  6. **F-5** — `am_kbd_model.h` contradicted ADR-0034 D2 (it carried
     an `AM_KBD_EV_SPECIAL` transport for `$78`, the one code D3.6
     refuses to model, and no `STATUS`) and hardcoded the 16-slot
     buffer Gate 0 had already found wrong. Conformed: kinds are now
     `{MAKE, BREAK, RESET, STATUS}`, and `AM_KBD_FIFO_DEPTH` is
     **ten**, node0198's sourced figure. Scoped IN by this document.
  7. **F-9/F-10/F-11** — ADR-0034 → rev 3: the seam-call contract and
     the output-mode inversion added to D2; D3.6 re-worded to rest on
     deferring the mechanism rather than on `/KBRST` being sourced
     (it is not); the oracle's reset conventions rowed for R-b.
  8. **F-8** — the unreachable `sp_drive_low` term kept deliberately,
     now with the ADR-0033 D3 invariant-naming comment saying why;
     the two pin accessors aligned with `am_cia_port_a_pin`'s
     `initialized` check.
  9. **F-11** — the AHRM's **own worked example** added to the suite:
     node0174's B key, `$35` → transmitted `01101010`, and its
     release `$B5` → `01101011`, clocked through this receiver.

- **Gate 5:** not reached — the freeze is Francesco's to approve.

## The one thing the user asked to be certain of

`am_kbd_wire_encode` was **confirmed against the sources before any
SDR value was relied on**, which is finding **F-KB2**:

- **Rotation — transcribed.** node0173: "All codes transmitted to the
  computer are rotated one bit before transmission. The transmitted
  order is therefore 6-5-4-3-2-1-0-7."
- **Framing — transcribed.** node0140: "SDR data is shifted out MSB
  first. **Serial input data should appear in this same format.**" So
  the first bit received lands in SDR bit 7, and the two compose to
  exactly rotate-left-by-one.
- **Polarity — derived, with the chain written out.** node0173's
  active-low KDAT + node0197's KDAT→SP wiring + node013F's "data on
  the SP pin is shifted into the shift register" ⇒ SDR holds the
  one's complement. The corpus never writes "the complement", so this
  is labelled a derivation, not a transcription.
- **Family B — DiagROM** recovers with `~ror(SDR,1)`; complement and
  rotation commute, so that inverts to `~rol(code,1)`, **identical**.

**Gate 2 strengthened this further.** node0174 — which rev 1 of the
record mis-dispositioned — contains the manual's **own worked
example**: "The keycode for 'B' is $35 = 00110101; due to the rotation
of the byte, the bits transmitted are 01101010", and the release "$B5
= 10110101. After rotating, the transmission will be 01101011". Both
check. The same node states the polarity a *second* time, binding bit
values to levels: "a 0 (high level) means that the key was pushed
down, and a 1 (low level) means the key was released". So leg 3 now
rests on two independent statements plus a worked example — still
labelled a derivation, honestly, because the corpus never writes "SDR
holds the complement".

Verdict: **the delivered knob is correct and unchanged.** Its `[G0]`
comment in `am_kbd_model.h` is rewritten to record the discharge, and
the oracle now asserts the **absolute** SDR values rather than only
the round trip — a strengthening the round-trip test could not make.
That strengthening was mutation-tested: a rotation-direction change
that keeps encode/decode mutual inverses passes the old round-trip
assertions and **fails the new absolute ones**.

## Acceptance

`tests/machine/test_cia_serial.c`, in `verify`:

1. the seam's contract — NULL, uninitialised, nonzero-stores-1, and
   the idle-high pins;
2. **eight** pulses, and SDR holding the *previous* byte throughout
   the first seven (the shift register is separate — node013F);
3. the SP interrupt at ICR bit 3, the mask gate, and the ICR
   read-to-clear releasing /IRQ;
4. MSB-first order; rising edge only, with falling edges and held
   levels shifting nothing;
5. SPMODE as the handshake — pulling SP low, the open-drain wired AND
   beating an external high, input shifting gated off in output mode,
   and a partial byte surviving a mode toggle (no invented clear);
6. composition with the confirmed encoding knob for a make, a break, a
   Caps Lock code and a **special** code, plus the proof that the
   up/down flag really is the last bit on the wire;
7. determinism — two instances, one script, bit-identical.

Plus `tests/machine/test_am_kbd_model.c` (ADR-0034 D6's oracle, the
conformance contract R-b must pass) now registered in `verify` so the
contract cannot drift while R-b is built against it.

## Conventions rowed

**CC-37** — SP's level in output mode with no transmission started.
node0140 describes output only for a Timer-A-driven transmission; what
the pin does when SPMODE is set merely to handshake is stated nowhere.
Both sources agree on the *observable* (node0198: the processor
"pulses the SP line low"; DiagROM sets CRA6 to do it), so the model
drives low on SPMODE=1 and releases on SPMODE=0. Owner: the milestone
release flow. Trigger: a source or measurement for the idle output
level.

Also recorded, not conventions but decisions with sources:
the partial shift count is **not** cleared by an SPMODE change
(nothing says the shift register clears, so nothing clears it); and
the rising-edge-only rule resolves node0198's loose "on each
transition" against its own next sentence and node013F (F-KB4).

## Surface extended by R0420, before this release's freeze

R0420 (the keyboard model) added two accessors to this module:
`am_cia_serial_phase` and `am_cia_sp_pulse_take` — both ask-the-owner
reads serving ADR-0034 D9's alignment and handshake-latch clauses.
Recorded here because R0419 was not yet frozen when they landed, and a
frozen release whose spec silently under-describes its module's
surface is the hazard §11.2 exists to prevent. The spec's §4 carries
both, attributed.

## Bare-metal validation

**None, and none is owed.** R-a is host-verifiable by construction —
the brief says "No hardware." The Input milestone's bare-metal steps
are R-c, R-d and R-e, and each is Francesco's alone. This release
reaches no such step, so there is nothing to hand off yet.
