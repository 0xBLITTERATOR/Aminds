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

---

# Gate 2, attempt 2 — the two verdicts (2026-08-29)

Same protocol: two fresh-context Opus reviewers, run in parallel,
no contact. Findings preserved; connecting prose condensed by the
orchestrating session; every source claim re-verified independently
before being acted on.

## Verdicts

- **Primary Architecture Review: FAIL** — one blocking finding,
  seven majors, twelve minors.
- **Blind independent second review: UNSOUND** — one blocking, three
  majors.

Both reached the *same* blocking finding independently, and both
explicitly said the release should **not** return to Gate 0: the
Gate 0 record rev 2 was verified sound (the 56-node union
reproduced byte-exactly; twenty-three dispositions spot-checked
against node text; Family B reasoning correct), and all three of
attempt 1's model errors were confirmed genuinely repaired.

## The blocking finding (B-1 / D-1)

CC-35 specified that a phase delta of 2 — both pins of a pair
changing between samples — leaves the counter unchanged, on the
grounds that the corpus states no behaviour for it. Two of the four
joystick diagonals close both pins of ONE pair (forward+left on the
Y pair; back+right on the X pair — node00FF's and node010A's pin
tables), so a held diagonal read as no direction pressed, and the
desynchronisation persisted because releasing it is also a delta-2
event. node0183: "When the stick is pressed diagonally, two
adjacent switches are activated. The total number of possible
directions from a digital joystick is 8."

The claimed silence does not exist. node0038 twice states that the
low bits report the pins ("may be read to determine the state of
these two clock pins"; the LEFT/RIGHT functions are "directly
available on the Y1 and X1 bits"); node017F's Figure 8-2 is a truth
table with no illegal row; node010B says the registers are "always
valid and may be read at any time". The real silence is narrower —
whether the *upper six bits* carry on a simultaneous change — and
that is what CC-35 now covers.

Both reviewers noted the finding falsified the ADR's own D1/D3
invariant, and the primary added that it was the same shape as
revision 1's CC-30 defect: a convention declared over a source that
speaks (§6.4).

## Majors

- **M-1 / C-3** — D7's "CPU **or Copper** write" is false for both
  registers. node0060 marks all seven offsets `*` ("Address not
  writable by the Copper"); node00AC puts the CDANG range at
  $03E-$07E; `cop_move_allowed` returns 0 below $040. Lineage: the
  record marked node0060 USED but extracted only two of its three
  columns. Consequence: a suite-12 test written with a MOVE would
  have passed while testing nothing.
- **M-2** — the §7.7 witness re-point named no replacement offset,
  a verbatim repeat of R0416's own Gate 2 finding B-9 ("a binding
  specification that instructs Gate 3 to choose an address is Gate
  3 inventing a decision").
- **M-3 / B-1(blind)** — the Gate 0 record still carried revision
  1's convention numbers in three places, including re-assigning
  the retired CC-30 to a live convention. The record is what the
  milestone register is transcribed from at freeze.
- **M-4 / B-2(blind)** — `specs/ports_implementation.md` carried an
  unimplementable draft fragment beside the real rule, in the
  artifact §11.1 ranks above the acceptance tests.
- **M-5** — the spec bound `am_chipset_reset` and not
  `am_chipset_init`; `am_machine_init` reaches an
  initialised-not-reset machine, where the three nonzero fields
  would have been wrong.
- **M-6 / E-11(blind)** — design suite 7 made Table 8-2 an
  acceptance vector. It is software direction guidance and carries
  the manual's own modulo-**255** arithmetic ("255 − (200−45) =
  100"), where an 8-bit counter wraps modulo 256; transcribing it
  would have encoded the AHRM's off-by-one into the model.
- **M-7** — six missing acceptance surfaces: the nine-field reset
  enumeration (the project's own standing discipline), init without
  reset, the two diagonals, the seams' error contracts,
  wrong-direction access on the five read rows, and CC-33 left
  unwitnessed.
- **C-1(blind)** — the three seams returned `void` where every
  other chipset entry point returns `am_status_t`, making
  `AM_ERROR_NOT_INITIALIZED` unreportable and leaving indices
  unvalidated.
- **C-2(blind)** — the "255 at the last countable line" criterion
  was placement-dependent and unsatisfiable for the POTGO placement
  node0186 itself recommends.

## What both reviewers affirmed, and revision 3 did not reopen

The Gate 0 record's union, dispositions and Family B reasoning;
D4's read composition (verified against node018B and Figure 8-6 as
an image); D2's profile-keyed window and the 262 − 7 = 255 closure;
the in-band target plus open-bitmask repair — which the primary
judged **better than the widening it had itself proposed at attempt
1**, because node010D's distinction is categorical rather than
extremal; D8's amendment and its positive case, tested by the
primary against every register in Denise's column; the D6 placement
argument and the ADR-0023 D3 conclusion; the blast radius, swept
independently by both.

## Gate 3 model, recorded for the attempt that passes

The primary noted that rule 13 puts Gate 3 on **Opus** by default
for this release (escalated by Gate 0's own finding), and that
nothing found argues for Fable — the two hard questions (the
quadrature algebra and the read direction) are now settled against
primary sources. It also asked that any state-shape change in the
repair be stated to Gate 3 explicitly rather than discovered.
**Revision 3 contains one: the quadrature step moved out of the
tick and into `am_chipset_joy_pins`.**

---

# Gate 2, attempt 3 — the two verdicts (2026-08-29)

Two fresh-context Opus reviewers, parallel, no contact. **For the
first time they diverged on severity** — and agreed on substance.

## Verdicts

- **Primary Architecture Review: FAIL** — one blocking, ten majors.
- **Blind independent second review: SOUND WITH CONDITIONS** — eight
  conditions, none requiring a model change.

Both stated explicitly that the release should **not** return to
Gate 0, and both verified the quadrature model correct: the blind
reviewer walked all 16 `(q,p)` transitions and all eight of
node0183's directions, pressed and released, and confirmed the
invariant holds after every branch including the 3→0 wrap.

## The blocking finding (primary B-1)

The spec put the profile read in the POTGO write handler:
`pot_resetline = (timing->standard == NTSC) ? 7 : 8`.
`am_chipset_custom_write(am_chipset_t *, uint8_t reg, uint16_t value)`
has **no `timing` in scope and can be given none** — the chipset
holds no pointer, `init`/`reset` take no timing, and the write path
is shared with the Copper under one signature. The two places in the
chipset that see `timing->standard` are the tick and
`am_chipset_beam_read`. And the tempting fix — caching the standard
in `am_chipset_t` — is already forbidden by this file's own recorded
reasoning for VPOSR ("no second place for the machine profile to be
recorded (§15.6 — one owner)").

Repair adopted (the reviewer's own recommendation (f), the smallest
of three): the write stores `potgo` including START; the per-line
stage consumes it, where `timing` is in scope. Side benefit: the
consumed bit removes dead state that would otherwise have split two
behaviourally identical machines under the determinism `memcmp`.

## Where the two reviewers converged independently

**CC-35's basis was wider than the real silence.** node0038's table
shows a pair's two pins entering Denise on opposite clock phases
(`M0V at CCK` / `M0V at CCK*`), so hardware *cannot* observe a
simultaneous change: a delta-2 event always decomposes into two
single-pin steps, net ±2, never 0. Both reviewers then worked the
arithmetic and found that the chosen rule always equals one of the
two physically realisable outcomes — so the convention narrows to
*which pin was sampled first*, and the joystick observable is exact
either way. Both flagged that the ADR was repeating the §6.4
error-shape (a convention stated over a source that speaks) while
having the stronger argument available and unused.

**The C-13 amendment existed in two disagreeing copies.** ADR-0028's
in-place annotation still carried revision 2's clause ("whose only
author is an input pin") while ADR-0033 D8 carried a tightened one —
and the tightened one was self-contradictory, since its own trailing
clause admits JOYTEST, a CPU write, which falsifies "solely". Both
reviewers independently ran the negative test against the entire
Denise column (65 registers) and confirmed the *boundary* is right:
only JOY0DAT/JOY1DAT/JOYTEST are admitted, DENISEID excluded for
having no continuous author. The defect was the wording.

**The Gate 0 record still reassigned a live convention number**
(CC-33 naming the retired per-CCK sampling convention) — attempt 2's
M-3, repeating because revision 3 fixed the instances it had been
shown rather than sweeping the document. The blast-radius lesson,
applied to a document instead of a codebase.

## The finding neither attempt could have reached by sweeping

**Figure 8-3 had never been opened.** `node0183` — a node marked
USED through three Gate 0 passes — links Figure 8-3, "Joystick to
Counter Connections", the gate-level schematic of the exact decode
two Gate 2 rounds had failed on. Figure nodes contain nothing but a
filename, so no text pattern can return them; they are reachable
only by following links. The blind reviewer decoded it and found it
**confirms** the model: an inverter and an XOR per axis, feeding the
counter's two low cells directly. Vindication by luck, not method —
so `A-iv-quater` was installed in the research protocol.

## Other majors, all closed in rev 4

Reset obligation stated for three fields where it must cover nine;
suite 12 vacuous (with no seam calls and `pot_open` = $0F, nothing
changed, so the memcmp proved 0 == 0); suite 14 named a placement
pair that a correct implementation makes identical (a CPU write
settles *after* the tick, so a boundary write and a mid-line write
on the same line meet the same next boundary — the discriminator is
the boundary clock versus the last clock of the previous line);
SRC-10's "observationally identical" false in the default posture;
no §17.6 row for the seam-driven step itself; the seam's four level
arguments with no stated domain (the `serial_rx` "any nonzero stores
1" convention applies); five residuals without owners or triggers;
the fig8_5 "PAL figure" overclaim contradicting the record's own
correction; the pattern closure dispositioning 2 of 20; NTSC 263 not
264; the witness spelled as an address where the call site takes a
12-bit offset; blast radius omitting `CMakeLists.txt` and the header.

## One correction to a reviewer, recorded

The primary framed the seam-driven step as unprecedented ("every
other input seam sets a level the tick consumes"). That is false:
`am_chipset_disk_input` performs a full state transition in the seam
— WORDSYNC rule, four fields, an INTREQ bit, a re-derivation —
because "its caller is the drive". The codebase carries both shapes;
the blind reviewer identified the correct discriminator
(`am_chipset_serial_rx`'s own comment: a model-side timebase must
own consumption) and confirmed it selects the `disk_input` shape
here, because the quadrature counter has no model timebase — the
pins are its clock. Revision 4 argues it that way.
