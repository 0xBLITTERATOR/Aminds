# R0408 — Gate 0 research record: the E-synchronized peripheral cycle

Sources consulted this release (the standing correctives applied:
adjacent statements checked, not just the direct question):

## From the M68000 UM (cached PDF + its text layer, this session)

- **§4.1.1/§4.1.2 (prose, verbatim):** "During an active bus cycle,
  VPA and BERR are sampled on every falling edge of the clock
  beginning with S4"; "When VPA is asserted during S4, the cycle
  becomes a peripheral cycle." A normal cycle is S0-S7 — 8
  half-states, 4 CPU clocks (Figure 4-2's own axis, present in the
  text layer).
- **§3.7 (VMA, verbatim):** VMA "indicates to the M6800 peripheral
  devices that the address on the address bus is valid and that the
  processor **is synchronized to the E signal**."
- **F-ES1 — Figure 10-6's state axis, extracted from the PDF text
  layer** (the figure is otherwise a drawing; the axis is text):
  `S0S1S2S3S4 wwwwwwwwwwww S5S6S7` — S0-S4 (5 half-states) + **12
  wait half-states** + S5-S7 (3) = **20 half-states = 10 CPU clocks
  = 5 CCK = exactly one E period**, in the figure's own declared
  BEST case ("MC68000 to M6800 Peripheral Timing Diagram (Best
  Case)"). The numeric annotations in the figure are AC
  specification numbers (#23, #18, #41, #47, #49…), not durations —
  they cross-reference §10.11's table (note 2 there covers spec #49,
  E-strobe skew).
- **Already sourced at R0404 (F-CC2):** E = 10 CPU clocks, 6 low / 4
  high; power-on phase undefined by specification; the
  bounded-variable structure — "a just-missed E window costs up to
  one E period of wait".

## From the AHRM (cached)

- **node014E (CS), corrected quotation (Gate 2 F-12):** "A low level
  on CS while 02 is high causes the device to respond to signals on
  the R/W and address (RS) lines" — the device responds while Φ2 (=E)
  is HIGH.
- **UM §3.7 (previously misattributed to node014D):** "The E signal
  is a free-running clock that runs regardless of the state of the
  MPU bus" — E free-runs; the cycle aligns to it, never the reverse.
  node014D's own contribution stands separately: the 8520's Φ2 IS the
  system E at CLK/10.

## What this yields

- **Best case = 10 clocks = 5 CCK** (F-ES1, extracted, not
  recalled). **Worst case = best + up-to-one-E-period-minus-one-clock
  of wait = 19 clocks** (the R0404-recorded structure applied to the
  extracted best case).
- **The machine's granularity bound, stated:** the model ticks in
  CCK (1 CCK = 2 CPU clocks). E phase is observable at 5 positions
  (`cck % 5`), not 10; per-phase durations are therefore expressible
  in the model as **5..9 CCK in 1-CCK steps (10..18 clocks in 2-clock
  steps)** against hardware's 10..19 in 1-clock steps. The lost
  half-resolution is a disclosed approximation at the machine's own
  resolution — not closable without sub-CCK machine time, which no
  ADR has authorized.

## The residual, honestly

Which E phase the completion anchors to (equivalently: the phase
alignment between the S-states and E in Figure 10-6's drawing) is in
the DRAWING, not the text layer — unreadable here. The anchor is
therefore a numbered convention; everything else above is sourced or
arithmetic on sourced figures.


## F-ES2…F-ES6 — Appendix B, READ (added at the Gate 2 condition pass)

The first Gate 2 attempt found Appendix B ("M6800 Peripheral
Interface") unconsulted — five scanned CCITT-G4 pages in the cached
PDF, invisible to the text layer. This session decoded them with a
pure-Python G4 decoder (`scratchpad/g4dec.py`; self-checking — every
row must close at exactly 2144 px, and all ~13,500 rows did) and READ
all five pages. Findings, from the page images:

- **F-ES2 (B-1, Figure B-1's flowchart, verbatim):** "SYNCHRONIZE
  WITH ENABLE: the processor monitors ENABLE (E) until it is low
  (phase 1); the processor asserts VMA" … "TRANSFER THE DATA: the
  peripheral waits until E is active and then transfers the data" …
  "TERMINATE THE CYCLE: the processor negates AS, UDS, LDS, and
  drives the E clock low (**on a read cycle, the data is latched as E
  goes low internally**)."
- **F-ES3 (B-4 prose, verbatim):** "Once selected, the peripheral
  runs its cycle during the high portion of the E signal. … **The
  cycle length is entirely dependent on the relationship of the
  assertion of VPA to the E clock.** … The synchronization delay is
  an integral number of system clock cycles within the following
  extremes: 1. Best Case — the assertion of VPA is recognized on the
  falling edge three clock cycles before E rises (or three clock
  cycles after E falls). 2. Worst Case — the assertion of VPA is
  recognized on the falling edge two clock cycles before E rises (or
  four clock cycles after E falls)." And: "The processor latches the
  peripheral data in state 6 (S6) during a read cycle. For all
  cycles, the processor negates the address and data strobes one-half
  clock cycle later in state 7 (S7), **and E goes low at this
  time**."
- **F-ES4 (Figure B-4, axis read from the page):** `S0 S2 S4` + **6
  wait clocks** + `S6` = **10 clocks best case** — corroborating
  F-ES1's independent extraction from Figure 10-6's text layer.
- **F-ES5 (Figure B-5, axis read at full resolution):** `S0 S2 S4` +
  **15 wait clocks** + `S6` = **19 clocks worst case** — the number
  rev 1 could only infer is PRINTED.
- **F-ES6 (B.2 + Figure B-6, verbatim):** "During an interrupt
  acknowledge cycle while the processor is fetching the vector, VPA
  is asserted, and the processor … **completes a normal M6800 read
  cycle as shown in Figure B-6**. … The seven autovectors are decimal
  vector numbers 25-31." Figure B-6 shows the autovector operation as
  an E-synchronized cycle (a normal cycle, then `S0 S2 S4` + waits +
  `S6`). **The IACK's vector fetch is E-synchronized, by the
  source** — the evidence class rev 1's D4 declared unavailable.

## The residual, corrected (rev 1's version overstated)

Rev 1 said the S-state/E alignment lives only in the drawing. False
twice over: §10.11's Note 2 states it in text ("The falling edge of
S6 triggers both the negation of the strobes (AS and DS) and the
falling edge of E"), and F-ES3 now states the latch instant (S6) and
E's fall (S7) in prose. The anchor is therefore SOURCED (see ADR
I-5); what remains conventional is only the E-to-CPU-grid parity
(CC-11) and the model's CCK rounding of the half-clock instants.
