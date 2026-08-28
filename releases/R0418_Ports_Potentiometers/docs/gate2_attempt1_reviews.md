# R0418 — Gate 2, attempt 1 — the two review verdicts (2026-08-29)

Both reviewers ran with fresh context, independently and in
parallel, on Opus 5 (the `gate-architecture-review` frontmatter
default; the Machine Timing design-phase override is closed). Their
findings are preserved below in full; the connecting prose is
condensed by the orchestrating session, and the pasted source
evidence has been re-verified independently before acting on it.

## Verdicts

- **Primary Architecture Review: FAIL** — six blocking findings.
- **Blind independent second review: UNSOUND** — recommended the
  release go *backward to Gate 0*, not merely be edited.

The two agreed, without contact, on all three substantive model
errors and on the Gate 0 cause behind them. That convergence is why
the release was re-run from Gate 0 rather than patched.

## Primary review — blocking findings

1. **F-1 — POTGOR composition inverted.** ADR D4 read the driven DAT
   bit for a pin with OUT set; node018B's pull-up idiom ("set both
   OUT and DAT to 1 ... POTGOR will produce a 0 if the button is
   pressed") is the ONLY documented way to read the right and middle
   mouse buttons, and under D4 it could never return 0. Corroborated
   by Figure 8-6, whose POTINP **read** row labels its four live
   cells RY/RX/LY/LX — the pin names — while the write row above it
   is labelled DATRY/DATRX/DATLY/DATLX. Kickstart 1.3, the ratified
   Historical Boot target, reads the right mouse button this way.
2. **F-2 — JOYxDAT low bits wrong.** ADR D3 read bits 1-0 raw from
   the pins. node017F's Figure 8-2 truth table gives the actual
   function (D1 = NOT VQ, D0 = V XOR VQ); node0183's Table 8-3 and
   node010B corroborate. With raw pins and an idle-high reset, an
   untouched joystick would read $0303 = "Left and Right pressed".
3. **F-3 — Family A, A-i.** The Gate 0 sweep pattern never searched
   the mechanism's own name: `quadrature`, `trackball`, `mouse`,
   `POTGOR` were all absent, so node017F (the definitional source)
   and node0181 (counter wrap) never entered the union. The
   completeness family's sixth recorded occurrence.
4. **F-4 — Family A, A-ii / mechanism A3.** Sixteen titled, on-topic
   chapter-8 and Appendix-E nodes were dispositioned "CONSULTED -
   front matter/untitled" without being read. Four cost the release
   directly: node010D, node0183, node0182/018B, node0188.
5. **F-5 — CC-30 fabricated over a source that discriminates.**
   node010D states "7 (NTSC) or 8 (PAL)"; Figure 8-5's caption says
   "starts eight horizontal lines after POTGO is written"; and the
   project's own frozen NTSC line count closes it (262 − 7 = 255 =
   the 8-bit full range, which is why node0186 can guarantee no
   in-screen overflow). §6.4: a convention over an unread source.
6. **F-6 — the blast-radius claim was false.**
   `tests/machine/test_serial_uart.c:513` asserts $034 (POTGO)
   decodes CLASS_NONE. The ADR had deferred the probe sweep to Gate
   2 while asserting its result.

## Primary review — conditions (F-7…F-15, condensed)

- **F-7:** ADR-0028 **C-13 must be amended**, not reasoned around —
  its admission test does not admit JOYxDAT/JOYTEST. The conclusion
  (they belong here) is right, and the positive case is stronger
  than rev 1 made it: node017E's functional roster, node0038's
  "for reference only" self-description, no display coupling
  anywhere. Also: scope rev 1's "no display coupling" claim to
  JOYxDAT/JOYTEST, because node010E puts the light-pen press switch
  on a pot pin.
- **F-8:** the `$FF` never-crosses sentinel steals count 255, which
  is the NTSC full-scale reading (node0188's 528K/0.047µF/16.6ms
  spec). Encode out of band.
- **F-9:** ADR D2 and design suite 2 contradicted each other, and
  the suite was unsatisfiable in PAL. Split into legal-target and
  open-input cases.
- **F-10:** `pot_pin`'s $0F reset is a convention (node018B makes
  the pull-up software's act), not a transcription; row it. And
  `pot_pin` is required for *every* pin under the corrected read,
  not only undriven ones.
- **F-11:** the "first engine that touches no interrupt state" claim
  is false (`bpl_tick` and `spr_tick` precede it, with that exact
  comment at am_chipset.c:4474-4479); the A-v adjacency (INTREQ bit
  3 PORTS via CIA-A's fire buttons) must be stated; and the tick
  placement was never actually specified. The *conclusion* —
  ordering-free, ADR-0023 D3 intact — was verified sound.
- **F-12:** `specs/` was empty. Manifest §11.1 ranks Approved
  Specifications as their own authority; the design document was
  under half the size of its two predecessors' and deferred its
  binding spellings to the ADR.
- **F-13:** the record contradicted itself on the very point D4 got
  wrong (node02E7's disposition said POTINP reads the DAT bits;
  F-PT5 four lines later said pin levels), and mis-framed Figure
  8-5 as carrying nothing beyond node0186's prose.
- **F-14:** eight missing acceptance surfaces (the pull-up idiom;
  Figure 8-2 as four rows; Table 8-3 decodes and the $0000 idle
  read; node010A's direction signs; POTGOR's OUT bits reading 0; the
  $034 probe amendment; the NTSC 7-line window; the illegal
  transition).
- **F-15:** precision items — the two index orderings inside one
  ADR; "THIRTEEN+1" should read FOURTEEN; OUT-clear resume
  unspecified; the two pot seams' coherence (node010D's "opened
  switch = high resistance") undisclosed; **SRC-10**, the
  stop-vs-latch divergence between node0186 and node010D step 3,
  undiscovered; POTxDAT's "(E)" ECS note unexplained; "~300 µs"
  should read "up to 300 µs".

Boundary verdicts: §14.2/§14.3/§14.4/§16.2 PASS; §15.6, §16.3,
§16.4, §17.6, §7.7 CONDITIONAL. The reviewer explicitly declined to
draft a replacement ADR (the decisions are the author's and
Francesco's), and deferred the Gate 3 model decision to the Gate 2
pass that actually approves a design.

## Blind second review — findings by dimension

- **A-1/A-2/A-3 (BLOCKING)** — independently the same three model
  errors as F-1/F-2/F-5, with the same sources, plus the derivation
  that bit1 = the Q line and bit0 = Q XOR direct.
- **A-4 (MAJOR)** — the disposition table is materially false;
  fourteen named nodes swept in and dismissed unread. "Worse than a
  chapter-exclusion: there the node was never swept, here it was
  swept and mislabelled."
- **A-5 (MAJOR)** — F-PT6 cited node0186's overflow note as
  authority for a posture that note says the hardware prevents.
- **A-6/A-7 (NOTE)** — what was verified correct: all seven offsets
  and chip columns, the Y/X byte order, JOYTEST's effect, the
  Paula-pin mapping, Figure 8-6's zeros, "presently 0", the 300 µs,
  the `machine_state_equal` count, the per-line hook's existence,
  and the no-interrupt claim (structurally, against node0036).
- **B-1 (MAJOR)** — the field count was NINE, not the ELEVEN stated
  three times; eleven was R0417's number, carried over with the
  shape.
- **B-2/B-3 (MAJOR)** — D1's sentinel contradicted D2's rule; design
  suite 2 was arithmetically unsatisfiable on the PAL reference
  machine (312 − 8 = 304 countable lines; wrap at line 264).
- **B-4 (MAJOR)** — the same $034 casualty, with the observation
  that deleting the assertion would silently destroy R0417's own
  no-mirrors evidence.
- **B-6/B-7 (MINOR)** — `joy_cnt`'s encoding and step granularity
  unpinned (a 4× resolution error waiting to happen), `joy_pins`'
  bit map and polarity never stated.
- **C-1…C-7** — the per-line hook verified present; the N+1 contract
  missing where all three predecessors state it; the false novelty
  claim; ordering freedom verified sound.
- **D-1…D-10** — CC-30 misclassified and wrong for NTSC; the
  sentinel unsound; the `pot_pin` seam sound but revealing a Gate 0
  gap; `joy_pins` $FF wrong because JOYxDAT is post-inversion; the
  chip-column case sound but "silent, not excepted" under C-13; the
  three rejected alternatives sound, one of them (A) better sourced
  than the ADR knew (node010D steps 2-3 *are* the target seam).
- **E-1…E-7** — START-while-running defined and sourced; POTGOR
  during the reset window a silence to name; JOYTEST-then-transition
  undefined; the 300 µs observable unnamed; light pen clean;
  **paddle fire buttons on the JOY direction lines omitted
  entirely** (node0185); **mouse motion sign convention omitted**
  (node010A).

## Disposition

Every blocking finding and every condition above is addressed in
Gate 0 rev 2, ADR-0033 rev 2, `specs/ports_implementation.md`, and
design rev 2 — with one deliberate difference: rev 2 uses an
in-band `pot_target` plus a separate `pot_open` bitmask (rather than
widening the field), which satisfies F-8/D-2 while keeping the array
byte-sized.
