# ADR-0033 — Controller Ports and Potentiometers

- **Status:** **Proposed — revision 2** (2026-08-29). Revision 1
  (2026-08-28) was rejected at Gate 2 attempt 1 (primary review:
  FAIL, six blockers; blind independent review: UNSOUND) and is
  superseded in place; see "Revision history" at the end.
- **Release:** R0418 — the Paula phase's LAST release.
- **Ground truth:** R0418's Gate 0 record **revision 2** (56-node
  swept union, every node opened; F-PT1…F-PT11; Family B section
  with SRC-10). Revision 1's record is superseded by its own
  erratum.
- **Model/effort, stated not assumed (§7.2):** drafted on Fable 5
  (repository `.claude/settings.json` carries no model pin; user
  settings supply the model and effort). Gate 2 review ran on Opus
  via the `gate-architecture-review` subagent's frontmatter.

## Context

The last Paula surface, and the model's first *input* surface. Four
pot counters advanced once per horizontal video line and stopped by
an analog comparison; four quadrature mouse/joystick counters whose
low two bits are a live function of the input pins (housed in
Denise, display-free); a four-bit bidirectional I/O port sharing the
pot pins, on which the right and middle mouse buttons, the paddle
fire buttons and the light-pen press switch are all read. No
interrupts, no DMA, no arbiter surface.

Three things here have no precedent in this codebase: a counter
clocked by the video LINE rather than the CCK grid or a DMA slot; an
analog stop condition, which the model must render as something
else; and a pin that is driven and sensed at once, with the external
device able to override the drive.

## Decisions

### D1 — State: nine members in `am_chipset_t`

Index convention, used by every array and every seam, pinned once:
**`i = port*2 + axis`, axis 0 = X, 1 = Y** — so 0 = P0X, 1 = P0Y,
2 = P1X, 3 = P1Y. Port 0 is the manual's "port 1" (LEFT, J12,
JOY0DAT/POT0DAT); port 1 is its "port 2" (RIGHT, J11) — F-PT11. The
POTGO/POTGOR bit for channel `i` is then **arithmetic, not a
table**: DAT at bit `8 + 2i`, OUT enable at bit `9 + 2i` (i=0 → DATLX
bit 8 = port 1 pin 5 = middle mouse button; i=3 → DATRY bit 14 —
checked against Table 8-4 row by row).

| # | Field | Type | Reset | Sourcing of the reset |
|---|---|---|---|---|
| 1 | `pot_cnt[4]` | u8 | 0 | node0187: "All counts are reset to zero when POTGO is written with bit zero high"; power-on likewise 0. |
| 2 | `pot_target[4]` | u8 | 0 | the SEAM: the count at which this channel's charge crosses the preset. **Fully in-band, 0…255 all meaning real crossings** — 255 is the NTSC full-scale reading and must stay representable (node0188). Meaningful only where `pot_open` is clear. |
| 3 | `pot_open` | u8 | **$0F** | bitmask, "this input never crosses" — the absent posture (nothing connected). Reset = all four open, which is what an unconfigured machine has. |
| 4 | `pot_running` | u8 | 0 | bitmask; no channel counts before the first POTGO START. |
| 5 | `pot_resetline` | u8 | 0 | the discharge-window countdown; 0 = not in a window. |
| 6 | `potgo` | u16 | 0 | the raw last-written POTGO word (OUT/DAT/START as written). |
| 7 | `pot_pin` | u8 | **$0F** | bits 3-0 = the EXTERNAL device's drive on each pot pin (0 = pulling low / button pressed), same index order. **CC-32 — a convention:** node018B documents the pull-up as software's act, not an intrinsic idle level, so the corpus states no level for an undriven pot pin; $0F ("no button pressed") is chosen and rowed, not transcribed. |
| 8 | `joy_cnt[4]` | u8 | 0 | the FULL 8-bit quadrature counters (node0180: 8 bits each, y in 15-8, x in 7-0). Reset 0 is *self-consistent* with `joy_pins` $FF: idle pins (1,1) decode to phase 0 by D3's function, and the counter's low two bits ARE the phase. |
| 9 | `joy_pins` | u8 | **$FF** | the eight live input pin levels; bit `port*4 + axis*2 + q`, q=0 direct (H/V), q=1 quadrature (HQ/VQ). Transcribed: node0183, "An open switch reads as '1', a closed switch as '0'". |

Nine members, 19 bytes, all scalars/arrays — no pointer (the
standing constraint), and every existing `machine_state_equal`
memcmps `&a->chipset` whole, so the fourteen existing definitions
cover them for free.

**No `joy_prev`.** The previous quadrature phase is not stored
separately because the counter's own low two bits already are it —
which is what the hardware does, and what makes JOYTEST's "bits 7-2
only" write coherent (D3).

### D2 — The pot machine

**POTGO write** (landing at N+1, D7): store `potgo`. If START (bit
0) is set — node0186's `$0001` in the vertical blank — then
`pot_cnt[*] := 0` (node0187, verbatim), `pot_running := ` all four
channels whose OUT bit is clear, and `pot_resetline := ` **the
discharge window** below.

**The discharge window is SOURCED and PROFILE-KEYED, not a
convention:** **7 lines on NTSC, 8 on PAL** — node010D, "For the
first 7 (NTSC) or 8 (PAL) horizontal display lines, the analog input
capacitors are discharged and the positions counters ... are held
reset." Corroborated twice: Figure 8-5 (a PAL figure) annotates its
own curve "starts eight horizontal lines after POTGO is written";
and the arithmetic closes node0186's guarantee exactly — NTSC
262 − 7 = **255**, the full 8-bit range, which is *why* the manual
can promise the counter "cannot overflow within the span of a single
screen". `am_chipset.c` already reads `timing->standard` (the VPOSR
chip-ID precedent), so keying on the profile costs nothing.
*Revision 1's CC-30 — "the source says seven or eight, pin 8 as a
convention" — is **retired as a fabrication over an unread source**
(§6.4); node010D was in the corpus and had been dispositioned
without being read. The number CC-30 is retired with it and not
reused.*

**Per line** (at the tick's existing line boundary, D6): if
`pot_resetline > 0`, decrement it and count nothing. Otherwise, for
each running channel: if `pot_open` is set for it, increment
(wrapping 255→0); else if `pot_cnt[i] < pot_target[i]`, increment;
else clear its running bit — "If the charge is below the preset, the
POT counter is incremented. If the charge is above the preset, the
counter value will be held until the next POTGO" (node0186,
verbatim). Wrapping is faithful for a legal input too, but cannot
happen within one screen for one: an in-spec resistance crosses at
or before full scale (node0188 — 528K max, 0.047 µF, "a maximum time
of 16.6 milliseconds for charge to full value, ie. one video frame
time"). The open input is out of that envelope by construction, and
on PAL (312 − 8 = 304 countable lines) it does wrap in-screen —
a disclosed consequence of an out-of-spec input, not a violation of
node0186.

**CC-31 (convention, rowed):** node018B says OUT=1 "disconnects the
potentiometer control circuitry from the port" but never says what
becomes of that channel's counter. Modelled: setting OUT clears the
channel's running bit immediately (the count holds); clearing OUT
does **not** resume it — it counts again only from the next START.
Trigger: hardware evidence, or a source stating the counter's fate.

**CC-33 (convention, rowed):** what POTGOR returns for a pin during
the discharge window is documented nowhere; the model composes it
exactly as at any other time (D4). Trigger: a source or measurement
showing the discharge drives a digital level.

### D3 — The JOY quadrature counters

Each of the four is a **full 8-bit counter** whose low two bits are
the live decode of its pin pair, per **Figure 8-2's truth table**
(node017F, the definitional source revision 1 never opened):

```
        V   VQ  :  D1  D0            D1 = NOT VQ
        0   0   :   1   0            D0 = V XOR VQ
        0   1   :   0   1
        1   0   :   1   1
        1   1   :   0   0
```

A single-phase transition steps the counter by ±1 — increment for
right/down, decrement for left/up (node017F and node010A agree
verbatim) — which is the same as saying the low two bits track the
phase and carry into the upper six. Counters wrap in both directions
(node0181). **CC-35 (convention, rowed):** an illegal transition
(both pins of a pair changing between two samples, phase delta 2)
leaves the counter unchanged; the corpus states no behaviour for it.
**CC-34 (convention, rowed):** the model samples both phases every
CCK; node0038's CCK/CCK\* multiplex table is self-described "for
reference only and should not be needed by the programmer".

**The composition is the whole point, and it is inverting.** At the
pin an open switch reads 1; in the register "1 = switch closed"
(node0183). Because D1 = NOT VQ, that inversion is *already* in the
decode — no separate negation exists anywhere in the model. Idle
(all pins high) therefore reads **JOYxDAT = $0000**, and Table 8-3's
decodes fall out: Right = bit 1, Left = bit 9, Back = bit1 ⊕ bit0,
Forward = bit9 ⊕ bit8 (node0183, node010B). Worked, both ways:
RIGHT\* is pin 4 = HQ, pulled low → (H,HQ) = (1,0) → (D1,D0) = (1,1)
→ bit1 = 1 (Right) and bit1⊕bit0 = 0 (not Back) ✓; BACK\* is pin 2 =
H, pulled low → (0,1) → (0,1) → bit1 = 0, bit1⊕bit0 = 1 ✓.

**JOYTEST** ($036, write, both ports at once): writes bits 7-2 of
all four counters — word bits 15-10 into the Y counters' bits 7-2,
word bits 7-2 into the X counters' — and leaves each counter's low
two bits untouched, because those are the pin phase, not storage
(node0039).

### D4 — The I/O port: a wired AND, read at the pin

The four pot pins are shared between the analog machine and a
four-bit bidirectional port. The pin's level is the **wired AND** of
the chip's drive and the external device:

```
pin(i)  =  pot_pin(i)  AND  ( OUT(i) ? DAT(i) : 1 )
```

and **POTGOR reads that pin, never the driven DAT bit** — the
correction that revision 1 got backwards. All three documented uses
fall out of the one rule:

- **OUT=0** — whole-port input sensing: "To use the entire register
  as an input, sensing the current state of the pot pins, write all
  0s to POTGO" (node018B).
- **OUT=1, DAT=1** — the pull-up button idiom, and the ONLY
  documented way to read the right and middle mouse buttons: "set
  the proper pin to output, and drive the line high (set both OUT...
  and DAT... to 1). Reading POTGOR will produce a 0 if the button is
  pressed, a 1 if it is not" (node018B). Under revision 1's rule
  this read was pinned at 1 and the buttons were unreadable —
  including for Kickstart 1.3, the ratified Historical Boot target.
- **OUT=1, DAT=0** — driven low.

Figure 8-6 corroborates the direction structurally: its POTGO write
row is labelled DATRY/DATRX/DATLY/DATLX, while its POTINP **read**
row's four live cells are labelled **RY/RX/LY/LX — the pin names**,
fed from the pin buffers.

**POTGOR's full read picture** (Figure 8-6's POTINP row, read
directly): pin levels at bits 14/12/10/8 and **zeros everywhere
else** — including the OUT enables at 15/13/11/9, START at 0, and
bits 7-1, the chip revision identification number, "presently 0"
(node003B; node018B Table 8-4). The natural implementation — mask
`potgo` and return it — would wrongly echo the OUT bits back; the
zeros are stated here so it does not. The 7-1 zero row keeps the I-8
shape: owner Francesco, trigger a source or hardware giving a
nonzero Paula revision.

**Settle time, recorded and not modelled:** "There are large
capacitors on these lines, and it can take up to 300 microseconds
for the line to change state" (node018B — *up to*, not ~). The
model's driven change is immediate. The observable, named: a guest
that writes DAT, then OUT, then reads POTGOR back sees the new level
at once, where hardware may take ~5 lines. Row: owner Francesco,
trigger a guest or test that depends on the settle delay.

### D5 — Registers: seven rows in the one decode table

JOY0DAT $00A, JOY1DAT $00C, POT0DAT $012, POT1DAT $014, POTGOR $016
— all `CLASS_READ` (no read side effect is documented for any of
them anywhere in the 56-node union); POTGO $034 and JOYTEST $036 —
writes. POT/JOY data compose Y in bits 15-8, X in 7-0 (node0180,
node0187, node010D).

### D6 — No interrupt surface; placement; and the adjacency stated

No pot or joystick source exists among INTENA/INTREQ's sixteen bits
(node0036/0037, swept). **What the sources do state adjacent to
that**, per the protocol's A-v: bit 3 PORTS is the CIA-A/INT2 path,
and the controller port *does* reach the interrupt system — through
CIA-A PRA bits 6/7, the fire buttons and left mouse button
(node010C, node0182, node0183). That path is ADR-0022/0023's and is
untouched here.

The engine therefore adds no third derivation point and **ADR-0023
D3's "exactly two derivation points" stays true unamended**. It is
the **third** engine to touch no interrupt input — `bpl_tick`
(R0410) and `spr_tick` (R0411) precede it — and the first in the
Paula phase. *(Revision 1 claimed it was the first absolutely; that
was false, and the way it was false mattered: the placement analysis
had been written against memory of the codebase rather than against
`am_chipset.c`.)*

**Placement, specified:** the engine is two stages at two
granularities. The quadrature stage runs every CCK, beside the other
Paula engines and before the derive block (it feeds nothing into
`changed`, but sits with its family). The pot stage runs at the
existing per-line boundary — post-tick `hpos == 0`, true exactly
once per line, the point CIA-B's TOD already uses — and inside it,
after the TOD work. Both orderings are free in the strong sense: the
engine reads only its own state plus `timing->standard`, writes only
its own state, and writes no INTREQ bit at all.

### D7 — The N+1 register-write contract

A CPU or Copper write to POTGO or JOYTEST lands later in the colour
clock, through the write path after the engines, so the engine first
sees it at **N+1** — the contract ADR-0029 D7, ADR-0031 D7 and
ADR-0032 D6 each pin for their own registers. It is load-bearing
here: the pot stage fires at the line boundary, so a START whose
write lands *at* that boundary is first seen on the next line and
the frame's counts shift by one line, deterministically. Guests
write POTGO once per frame in the vertical blank — near a line
boundary by construction — so this is stated, tested, and not left
to be discovered.

### D8 — ADR-0028's C-13 is AMENDED, not reasoned around

C-13 (ADR-0028, ratified) reads: *"a register is modelled in the
chipset when AGNUS'S OWN DMA WRITES IT ...; a pure-Denise CONTROL
register with no Agnus writer (BPLCON1/2, CLXCON/CLXDAT) stays
deferred."* JOY0DAT/JOY1DAT/JOYTEST are Denise-column registers
(node0060) whose pins physically enter Denise (node023C:
M0H/M0V/M1H/M1V) — and **no Agnus DMA writes them**, so C-13's
positive test does not admit them. Modelling them here is a
departure from a recorded rule, and this project amends recorded
rules explicitly rather than arguing that their spirit survives.

**The amendment** (to be annotated in place in ADR-0028, pending
Francesco's ratification): a second admission clause —

> A register housed in Denise with **no Agnus writer** and **no
> display semantics**, whose only author is an input pin, is
> modelled with the port it serves rather than with the chip that
> houses it.

The positive case, which is stronger than revision 1's: the manual's
own functional roster (node017E) lists JOY0DAT/JOY1DAT *with*
POT0DAT/POT1DAT/POTGO/POTGOR as "the Amiga chip registers that
handle the controller port I/O"; node0038's Denise sampling table is
self-described "for reference only and should not be needed by the
programmer", i.e. the housing is stated not to be a
programmer-visible semantic; and nothing in the corpus makes any
display function read or write them. §15.6 still gets exactly one
owner, and Denise — when it arrives — is a READER, never a second
owner, exactly as C-13's own last sentence requires.

### D9 — Scope boundaries, and what rides this release's seams later

Out: interrupts (D6), DMA, arbiter surface, CIA content (the fire
buttons and left mouse button are ADR-0022's), and the light-pen
trigger (VPOSR/VHPOSR latch + BPLCON0 bit 3 — deferred, owner
Francesco). In, and named so they are not rediscovered: the **paddle
fire buttons** ride the JOY direction lines and Table 8-3's decode
(node0185, node010B's NOTE) — no new state; the **light-pen press
switch** is a pot-pin observable, "read as same as the right or
middle mouse button" (node0189), so half of a future light-pen
release is already built here. *(Revision 1's blanket "no display
coupling is documented" is scoped to JOYxDAT/JOYTEST only.)*

**Harness coherence, disclosed (§16.3):** `pot_pin` and
`pot_target`/`pot_open` are two views of one physical pin — "An
opened switch corresponds to high resistance, a closed switch to a
low resistance" (node010D). Nothing in the model prevents a harness
from setting an incoherent pair (button pressed digitally, open
analogically); keeping them coherent is the harness's obligation,
stated rather than enforced.

## Alternatives rejected

- **(A) Model the analog charge** (Figure 8-5's RC curve) —
  rejected, and on the sources rather than on §6.4 alone: node010D's
  own steps 2-3 describe exactly the target-count seam ("continuously
  compared to an internal reference level while counter keeps track
  of the number of lines since the end of the reset interval" → "the
  current counter value is latched"). The observable IS the per-line
  comparison outcome; the curve is drive-side physics.
- **(B) Defer JOYxDAT/JOYTEST to Denise** — rejected; see D8.
  Deferring would leave the port half-modelled, with no input
  counters for DiagROM's porttest or any guest, and would put the
  registers with the chip that houses them rather than the port that
  authors them.
- **(C) A per-frame convenience API for the pots** — rejected: the
  per-line machine is the sources' own presentation (node0186 "For
  each horizontal scan line"; node010D step 2), and the per-line
  granularity is what makes the discharge window, the hold-on-cross
  and the open-input wrap observable at all.

## Consequences

- Blast radius: nine fields, seven decode rows, three seams
  (`am_chipset_pot_target`, `am_chipset_pot_pins`,
  `am_chipset_joy_pins`), a per-CCK stage and a per-line stage.
  Fourteen existing `machine_state_equal` definitions cover the new
  state by whole-struct memcmp; `test_ports`' becomes the fifteenth.
- **One existing casualty, swept and named** (revision 1 claimed
  there was none): `tests/machine/test_serial_uart.c:513` asserts
  that $034 decodes `CLASS_NONE` — R0417's evidence that it claimed
  three registers rather than a range. $034 is POTGO. This release
  amends that assertion **under §7.7 with justification**, re-pointing
  it at an offset still unclaimed after R0418 so R0417's no-mirrors
  evidence survives rather than being deleted. Full sweep executed:
  no other site in `tests/` or `src/` references any of the seven
  offsets or their `$DFFxxx` forms.
- Register rows at freeze: CC-31 (OUT-disconnect, no resume),
  CC-32 (`pot_pin` idle-high reset), CC-33 (POTGOR during the
  discharge window), CC-34 (per-CCK phase sampling), CC-35 (illegal
  quadrature transition), SRC-10 (stop-vs-latch, resolved for stop),
  the Paula-ID zero row, the "up to 300 µs" settle row, the (E)/ECS
  row, and the light-pen/paddle pointers. **CC-30 is retired unused**
  (revision 1's fabricated window) and is not reassigned.
- Gate 1 owes `specs/ports_implementation.md` — revision 1 shipped
  an empty `specs/`, a §11.1 gap, and its design document deferred
  its binding spellings to an ADR that had three of them wrong.
- Gate 2 re-attempt with fresh reviewers before freeze; Gate 3 per
  rule 13, the model decision belonging to the Gate 2 pass that
  actually approves this design.

## Future implications

- The Denise release inherits D8's pointer: it reads JOYxDAT, it
  never owns it.
- A light-pen release inherits half its mechanism from D9's pot-pin
  seam; only the trigger latch remains to build.
- A host-input bridge (real mouse/joystick → the three seams) is
  tools-side, the R0417 D5 shape, and needs nothing from the model
  that this release does not already expose.

## Revision history

- **rev 1, 2026-08-28** — rejected at Gate 2 attempt 1. Six blocking
  findings, of which three were substantive model errors (POTGOR
  composed from the driven DAT bit, making the right and middle
  mouse buttons unreadable; JOYxDAT's low bits taken raw from the
  pins, making an idle joystick read as Left+Right pressed; the
  discharge window pinned at 8 lines as a convention over
  node010D's sourced 7-NTSC/8-PAL), two Gate 0 completeness failures
  that caused them, and one false blast-radius claim. Both reviews
  ran independently and agreed on all three model errors.
- **rev 2, 2026-08-29** — this document, drafted against the Gate 0
  record's revision 2 (56 nodes, every one opened).
