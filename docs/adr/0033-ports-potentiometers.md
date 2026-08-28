# ADR-0033 — Controller Ports and Potentiometers

- **Status:** **Proposed — revision 3** (2026-08-29). Revisions 1
  and 2 were both rejected at Gate 2 (attempt 1: FAIL / UNSOUND;
  attempt 2: FAIL / UNSOUND on a single blocking finding both
  reviewers reached independently). Superseded in place; see
  "Revision history" at the end.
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
| 2 | `pot_target[4]` | u8 | 0 | the SEAM: the count at which this channel's charge crosses the preset. **Fully in-band, 0…255 all meaning real crossings** — 255 is the NTSC full-scale reading and must stay representable (node0188). Meaningful only where `pot_open` is clear, and **canonicalised to 0 whenever that channel's `pot_open` bit is set**, so two behaviourally identical machines never differ under the whole-struct `memcmp`. |
| 3 | `pot_open` | u8 | **$0F** | bitmask, "this input never crosses" — the absent posture (nothing connected). **CC-36 — a convention:** the corpus states no default population, and the choice is guest-visible (after the first START all four counters free-run and wrap). $0F is chosen because it is coherent with CC-32 under node010D's "An opened switch corresponds to high resistance": an unconnected pin reads high AND never crosses, which is one physical fact expressed in both views. |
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
time"). **Honest scope of that envelope:** 16.6 ms is the NTSC frame
time, so node0188 demonstrates the bound for NTSC and leaves PAL
(20 ms) asserted rather than sourced. The model is unharmed — a u8
`pot_target` cannot express a crossing above 255 at all — but the
gap is rowed rather than papered over.

**The reference instant, pinned (the criterion revision 2 left
placement-dependent):** the window consumes the first 7 (NTSC) or 8
(PAL) **line boundaries after the write lands**, and the count then
advances once per boundary. Full scale on NTSC is therefore reached
262 boundaries after the write — *exactly one frame later*, which is
precisely when the guest reads: "Counts are normally read one frame
after the scan circuitry is enabled" (node0187), "issue POTGO at the
beginning of a video screen, then read the values ... during the
next vertical blanking period" (node0186). Stated this way the
262 − 7 = 255 closure is a property of the machine rather than of
where in a line the test happens to write. The open input is out of that envelope by construction, and
on PAL (312 − 8 = 304 countable lines) it does wrap in-screen —
a disclosed consequence of an out-of-spec input, not a violation of
node0186.

**CC-31 (convention, rowed):** node018B says OUT=1 "disconnects the
potentiometer control circuitry from the port" but never says what
becomes of that channel's counter. Modelled: setting OUT clears the
channel's running bit immediately (the count holds); clearing OUT
does **not** resume it — it counts again only from the next START.
Trigger: hardware evidence, or a source stating the counter's fate.

**CC-33 (convention, rowed), scoped to its real extent:** what
POTGOR returns for a pin that is connected to a potentiometer and
sensed with OUT clear is documented nowhere — not during the
discharge window, and not during the charge either, where the pin's
level is a rising analog voltage in hardware and a constant digital
one in the model. The model composes such a pin exactly as any other
(D4). Trigger: a source or measurement giving the digital level of a
charging pot pin.

### D3 — The JOY quadrature counters

Each of the four is a **full 8-bit counter whose low two bits ARE
the live decode of its pin pair** — not a cached copy of it. The
corpus says so twice, and both sentences are load-bearing:

> "Bits 1 and 0 of each counter may be read to determine the state
> of these two clock pins. This allows these pins to double as
> joystick switch inputs." (node0038)

> "The LEFT and RIGHT joystick functions (active high) are
> **directly available** on the Y1 and X1 bits of each counter."
> (node0038)

The decode is **Figure 8-2's truth table** (node017F):

```
        V   VQ  :  D1  D0            D1 = NOT VQ
        0   0   :   1   0            D0 = V XOR VQ
        0   1   :   0   1            p  = (D1 << 1) | D0
        1   0   :   1   1
        1   1   :   0   0
```

**The step happens in the seam, not in a per-CCK sampler.** The
pins can change only when `am_chipset_joy_pins` is called, so that
call *is* the pin-change event; sampling an unchanged input every
colour clock would be a convention invented to model nothing.
Making the seam the step has three consequences, all of them
improvements: node010B's "The JOY[0/1]DAT registers are always
valid and may be read at any time" becomes literally true with no
staleness between a seam call and the next tick; the invariant
"low two bits = live phase" holds at *every* instant rather than
at tick boundaries; and **the per-CCK sampling convention of
revision 2 (CC-34) disappears entirely** rather than needing a
row. *(CC-34 is retired unused and not reassigned.)*

For each of the four counters, with `p` the new phase, `q =
joy_cnt[i] & 3`, and `d = (p - q) & 3`:

```
d == 1  ->  joy_cnt[i]++          /* wraps; node0181 */
d == 3  ->  joy_cnt[i]--          /* wraps; node0181 */
d == 0  ->  unchanged
d == 2  ->  joy_cnt[i] = (joy_cnt[i] & 0xFC) | p     /* CC-35 */
```

The ±1 branches carry into the upper six bits naturally, which is
why the counter needs no stored previous phase: `q` *is* the
previous phase. Directions: increment for right/down, decrement
for left/up — node017F and node010A agree verbatim.

**CC-35, scoped to the silence that actually exists.** A diagonal
joystick press closes two adjacent switches (node0183: "When the
stick is pressed diagonally, two adjacent switches are activated.
The total number of possible directions from a digital joystick is
8"), and two of the four diagonals — forward+left, back+right —
change **both pins of one pair at once**, a phase delta of 2. What
the sources state for that case is the low two bits' value (the
truth table has no illegal row, and node0038 says the bits report
the pins). What they do not state is which way, if at all, the
upper six-bit field carries. So the low bits follow the pins
always, and **only the upper six holding still is the convention**.
Owner Francesco; trigger: hardware evidence for the carry.

*Revision 2 had this backwards — it left the whole counter
unchanged on a delta-2 sample, which made a held forward-left or
back-right read as no direction pressed at all, and falsified D1's
own reason for having no previous-phase field. Both Gate 2
reviewers found it independently. It was the same error shape as
revision 1's CC-30: a convention declared over a source that
speaks.*

**The composition inverts, and the inversion is already inside the
decode.** At the pin an open switch reads 1; in the register "1 =
switch closed" (node0183). Because D1 = NOT VQ, no separate
negation exists anywhere in the model. Idle (all pins high) reads
**JOYxDAT = $0000**, and Table 8-3's decodes fall out — Right =
bit1, Left = bit9, Back = bit1 ⊕ bit0, Forward = bit9 ⊕ bit8
(node0183, node010B). Worked both ways: RIGHT\* is pin 4 = HQ,
pulled low → (H,HQ) = (1,0) → (D1,D0) = (1,1) → bit1 = 1 and
bit1⊕bit0 = 0 ✓; BACK\* is pin 2 = H, pulled low → (0,1) → (0,1)
→ bit1 = 0, bit1⊕bit0 = 1 ✓. And the two same-pair diagonals now
work: forward+left → (V,VQ) = (0,0) → (D1,D0) = (1,0) → Left =
bit9 = 1 and Forward = bit9⊕bit8 = 1 ✓.

**JOYTEST** ($036, write, both ports at once): writes bits 7-2 of
all four counters — word bits 15-10 into the Y counters' 7-2, word
bits 7-2 into the X counters' — and leaves each counter's low two
bits untouched, because those are the pin phase, not storage
(node0039's own `xx xx`). The phase invariant therefore survives a
JOYTEST write by construction.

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
(R0410) and `spr_tick` (R0412) precede it — and the first in the
Paula phase. `cop_tick` is correctly not in that list: a Copper
MOVE can reach INTREQ at $09C.

**Placement, specified, both halves (§16.4).** After D3's seam-driven
step, the engine has exactly **one stage inside the tick**: the pot
stage, at the existing per-line boundary — post-tick `hpos == 0`,
true exactly once per line — placed **after** the CIA-B TOD tick and
after the `vpos == 0` sub-block (CIA-A TOD + VERTB), so that a line
which is also a frame boundary has done its CIA work first. The
quadrature step is not in the tick at all; it happens in
`am_chipset_joy_pins`, which is the pin-change event.

*Why the placement is free, not merely chosen:* the pot stage reads
only its own state plus `timing->standard`, writes only its own
state, writes no INTREQ bit, takes no bus cycle and claims no slot.
No other engine reads or writes any of the nine fields. Both
orderings — within the `hpos == 0` block, and of the block relative
to the Paula engine family — are therefore unobservable, and this
is stated rather than left implicit.

### D7 — The N+1 register-write contract (CPU only)

A **CPU** write to POTGO or JOYTEST lands later in the colour clock,
through the write path after the engines, so the engine first sees
it at **N+1** — the contract ADR-0029 D7, ADR-0031 D7 and ADR-0032
D6 each pin for their own registers.

**Neither register is Copper-writable, and this ADR says so rather
than inheriting its predecessors' "CPU or Copper" phrasing.**
node0060 marks all seven of this release's offsets with `*` =
"Address not writable by the Copper"; node00AC puts the CDANG range
at $03E-$07E, above $034/$036; and the model already enforces it —
`cop_move_allowed` (`src/machine/am_chipset.c`) returns 0 for every
offset below $040. This matters beyond pedantry: an acceptance test
written with a Copper MOVE would be silently suppressed and would
pass while testing nothing.

The contract is load-bearing here because the pot stage fires at the
line boundary: a START whose write lands *at* that boundary is first
seen on the next line, deterministically. Guests write POTGO once
per frame in the vertical blank — near a line boundary by
construction — so this is stated and tested, not left to be
discovered.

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
> display semantics**, whose state is authored **solely by an
> external input pin**, is modelled with the port it serves rather
> than with the chip that houses it — together with any write-only
> register whose sole effect is to write that same state.

The clause is worded to pass a negative test as well as a positive
one. *"Solely by an external input pin"* excludes **DENISEID**
($07C, Denise column, no Agnus writer, no display semantics) —
which has no author at all and would slip past a weaker phrasing —
and the trailing clause admits **JOYTEST** literally: JOYTEST has
no state of its own and is authored by the CPU, so the input-pin
test alone would not have admitted the very register the amendment
exists to admit. Applied to the rest of Denise's column, the clause
excludes BPLCON1/2/3, COLOR00-31, DIWHIGH, CLXCON and CLXDAT
(display semantics) and BPLxDAT/SPRxDATA/SPRxDATB/STRxxx (Agnus's
own DMA writes them — C-13's first clause).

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
- **(D) A widened `pot_target` (u16, 256 = never crosses)** —
  proposed by Gate 2 attempt 1 and declined, recorded here because
  §7.5 asks for the alternatives actually considered and a
  reviewer's proposal is one. Rejected because the distinction
  node010D draws is *categorical* ("An opened switch corresponds to
  high resistance") rather than extremal: an absent device is
  outside node0188's envelope altogether, not a large value inside
  it, and a bitmask models a categorical fact as one. It also costs
  four bytes and would make the POTxDAT composition a narrowing
  conversion. The coherence question the two-field split creates
  (target meaningless while open) is answered by canonicalising the
  target to 0 whenever the open bit is set — D1 row 2.
- **(E) Storing only the upper six bits and deriving bits 1-0 at
  read time** — proposed by Gate 2 attempt 2 as the stronger repair
  for the diagonal defect, and declined for a narrower reason than
  it may appear: it is the same model. With the step moved into the
  seam (D3), the stored low two bits already equal the live phase at
  every instant, so read-time derivation would compute the same
  value from the same input, while splitting one 8-bit counter into
  a six-bit field plus a derivation — and JOYTEST, which writes bits
  7-2 of "the counter", would then write a differently shaped
  object than the one the manual describes (node0039's map is
  8 bits wide with `xx` in the low two). Same observable, one more
  concept.

## Consequences

- Blast radius: nine fields, seven decode rows, three seams — all
  three returning `am_status_t` and validating their indices, the
  shape every predecessor seam uses (`am_chipset_serial_rx`,
  `am_chipset_disk_input/output`); a single per-line stage in the
  tick, the quadrature step living in `am_chipset_joy_pins` itself.
  **Both `am_chipset_init` and `am_chipset_reset` must set the three
  nonzero fields explicitly** — init memsets the struct and then
  restores them, exactly as R0417 does for `ser_tsr`/`ser_rxd`/
  `ser_rx_prev`; `am_machine_init` reaches an initialised-not-reset
  machine, so a field set only by reset would be wrong there.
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
  CC-32 (`pot_pin` idle-high reset), CC-33 (POTGOR's digital level
  for a pot-connected pin, at any time), CC-35 (the upper six bits
  on a delta-2 quadrature sample), CC-36 (`pot_open` reset
  population), SRC-10 (stop-vs-latch, resolved for stop — three
  sources to one), the Paula-ID zero row, the "up to 300 µs" settle
  row, the (E)/ECS row, the NTSC-framed envelope row (D2), and the
  light-pen/paddle pointers. **Two numbers are retired unused and
  not reassigned: CC-30** (revision 1's fabricated discharge window)
  **and CC-34** (revision 2's per-CCK sampling convention, which
  revision 3's seam-driven step removes the need for rather than
  answers).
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
- **rev 2, 2026-08-29** — rejected at Gate 2 attempt 2, again by
  both reviewers independently, on ONE blocking finding: CC-35 left
  the whole counter unchanged on a delta-2 pin sample, so a held
  forward-left or back-right — two of node0183's eight documented
  joystick directions — read as no direction pressed, and D1's own
  justification for having no previous-phase field was falsified.
  Both reviewers confirmed rev 2 had genuinely fixed all three of
  rev 1's model errors and that the Gate 0 record was now sound; the
  new defect was introduced by the repair itself, in the same
  register as the second error it repaired.
- **rev 3, 2026-08-29** — this document. D3 rewritten (the step
  moves into the seam; the low two bits track the pins at every
  instant; CC-35 re-scoped to the upper six bits alone; CC-34
  retired as unnecessary); D7 corrected (neither register is
  Copper-writable); D6's placement restated for a single in-tick
  stage with both halves of the ordering argument; D8's clause
  tightened to pass its negative test and to admit JOYTEST
  literally; the discharge window's reference instant pinned;
  `pot_target` canonicalised when open; CC-36 added for
  `pot_open`'s reset; the seams given `am_status_t`; the §7.7
  witness offset named ($DFF1F8); alternatives (D) and (E) recorded
  with their reasons.
