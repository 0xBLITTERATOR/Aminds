# ADR-0033 — Controller Ports and Potentiometers

- **Status:** **Proposed** (2026-08-28). R0418 — the Paula phase's
  LAST release.
- **Ground truth:** R0418's record F-PT1…F-PT6 (48-node union + the
  two decoded figures; POTGOR's read picture from Figure 8-6
  itself).

## Context

The last Paula surface: four pot counters driven by a per-line
analog comparison the model renders as a target-count seam, four
quadrature mouse/joystick counters (Denise-housed, display-free —
the chip-column argument in F-PT2), and the 4-bit bidirectional
pot-pin I/O port. No interrupts, no DMA, no arbiter surface.

## Decisions

1. **State (in `am_chipset_t`, all reset 0, lines explicit):**
   `pot_cnt[4]` u8 (the counters: 0=P0X,1=P0Y,2=P1X,3=P1Y),
   `pot_target[4]` u8 (the SEAM value: the count at which the
   charge crosses the preset — resistance-derived, harness-set;
   255 = never crosses this frame), `pot_running` u8 (bitmask),
   `pot_resetline` u8 (the reset-interval countdown), `potgo` u16
   (the raw written register), `joy_cnt[4]` u8 (0=M0X,1=M0Y,
   2=M1X,3=M1Y), `joy_pins` u8 (the live pin levels: X/XQ/Y/YQ ×2
   ports, idle 1 — but stored as raw seam byte reset $FF? NO:
   reset 0 with the SEAM setting levels; the READ of bits 1/0
   composes from the pins per F-PT3), `joy_prev` u8 (quadrature
   memory). TEN scalars/arrays. *(Gate 2 verifies the closure.)*
2. **The pot machine (F-PT4):** POTGO write stores `potgo`; if
   START (bit 0): counters := 0, `pot_running` := all,
   `pot_resetline` := **CC-30 — the reset interval PINNED at 8
   lines** (the source says "seven or eight": the upper figure
   chosen so no count can begin early; convention, row, trigger
   hardware evidence). Per horizontal line (the engine hooks the
   existing per-line point in the tick): if resetline > 0,
   decrement it; else per running counter: if `pot_cnt[i]` has
   not reached `pot_target[i]`, increment (WRAPPING at 255→0 —
   node0186's own overflow note); else clear its running bit
   (held until the next START). A pot pin whose OUT bit is set is
   DISCONNECTED from the counter (F-PT5): its running bit clears
   immediately.
3. **The JOY counters (F-PT3):** `am_chipset_joy_pins(chipset,
   port, x, xq, y, yq)` — the seam sets the four levels; the
   engine decodes quadrature per CCK (a transition on X/XQ steps
   the X counter ±1 by the Gray order; same for Y). JOYxDAT
   composes: counter bits 7-2 live in `joy_cnt`, **bits 1-0 READ
   THE LIVE PINS** (the switch-input doubling, node0038's own
   sentence). JOYTEST writes bits 7-2 of all four counters, low
   two untouched.
4. **The I/O port (F-PT5):** POTGOR composes per Figure 8-6's own
   picture: the DAT/pin levels at bits 14/12/10/8 (a pin with OUT
   set reads its driven DAT; a pin with OUT clear reads the seam
   level), ZEROS everywhere else — **including bits 7-1, the
   Paula revision ID, modelled 0 ("presently 0" + the figure's
   zeros; the I-8 shape — row, trigger: hardware evidence or a
   source giving a nonzero revision)**. The ~300 µs settle is
   analog/drive-side: recorded, not modeled (the R0416 bug-note
   shape).
5. **Registers:** 7 rows in the one table — JOY0DAT/JOY1DAT/
   POT0DAT/POT1DAT/POTGOR as READ selects (all plain — no side
   effects anywhere in the sources), JOYTEST/POTGO as writes.
6. **No interrupts, no DMA, no arbiter/trace/bus change**
   (structural: no INTREQ bit exists for any of this — verified
   against node0036's table; no pointer; no slot). The engine
   rides the existing tick (per-CCK for quadrature, per-line for
   pots at the tick's line boundary); ordering free of everything
   (disjoint state, no INTREQ writes at all — the first engine
   that touches NO interrupt state; stated per §16.4).
7. **The Denise-housing note (F-PT2, for the record):** JOYxDAT/
   JOYTEST are Denise-column registers modelled here as INPUT
   state with no display semantics; the Denise release inherits a
   POINTER to this decision (its Gate 0 re-judges nothing unless
   it finds display coupling — none is documented).

## Alternatives rejected

- **(A) Modelling the analog charge** (RC curve per Figure 8-5) —
  rejected: §6.4; the observable is the per-line comparison
  outcome, which the target-count seam renders exactly; the curve
  is drive-side physics.
- **(B) Deferring JOYxDAT to Denise** — rejected (F-PT2): input
  counters with no display function; DiagROM's porttest and any
  input-driven guest needs them; the chip-column rule's spirit
  (no second owner for DISPLAY state) is not engaged.
- **(C) A pots-per-frame convenience API** — rejected: the
  per-line machine is the source's own presentation (one
  comparison per scan line) and the wrap observable depends on it.

## Consequences

- Blast radius: the ten fields, 7 decode rows, the two seam
  entries, the per-line hook. THIRTEEN+1 machine_state_equal
  definitions cover it; test_ports' becomes the fifteenth. No
  existing suite touches the seven selects (to be verified by the
  executed probe sweep at Gate 2 — the R0417 shape).
- Rows at freeze: CC-30 (the 8-line reset pin), the Paula-ID zero
  (the I-8 shape), the 300 µs settle recorded-not-modeled, the
  Denise-pointer note.
- Gate 2 before freeze; Gate 3 per rule 13 (Opus — a new counter
  machine class, modest but new).

## Future implications

- The Denise release inherits the F-PT2 pointer; the light-pen
  row (owner Francesco) is adjacent but untouched here.
- A future input bridge (host keyboard/mouse → the seams) is
  tools-side, the R0417 D5 shape.
