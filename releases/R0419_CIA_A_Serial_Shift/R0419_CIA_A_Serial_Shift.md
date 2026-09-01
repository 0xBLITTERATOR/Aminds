# R0419 — CIA-A Serial Shift (SDR / CNT / SP)

**Status:** implemented, suites green, **awaiting Gate 2** —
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
- **Gate 4 (2026-08-29):** full `verify` green — **27,183 checks**,
  up from 27,136 at R0417's freeze. Both new suites run inside it.
- **Gate 2:** **pending.** Not yet run: the session's two review
  subagents both terminated on an account weekly limit before this
  release was opened. Gate 2 is owed before freeze, and this document
  will not claim a verdict it does not have.
- **Gate 5:** not reached.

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

## Bare-metal validation

**None, and none is owed.** R-a is host-verifiable by construction —
the brief says "No hardware." The Input milestone's bare-metal steps
are R-c, R-d and R-e, and each is Francesco's alone. This release
reaches no such step, so there is nothing to hand off yet.
