# R0418 — Ports/Potentiometers — Gate 0 Research Record

**Under `GATE0_RESEARCH_PROTOCOL.md`** (corrected tools; A-iv
discharged on the two on-topic figures).

## The sweep (A-i)

`LC_ALL=C /bin/grep -la -iE "JOY0DAT|JOY1DAT|JOYTEST|POT0DAT|
POT1DAT|POTGO|POTINP|potentiometer|joystick|paddle|mouse counter|
proportional"`: **48 nodes**, all dispositioned below — PLUS the
two on-topic image-only figures (node02E6 = Fig 8-5, node02E7 =
Fig 8-6), fetched at R0414, DECODED AND READ this session (their
rows appended; the text sweep cannot see them — A-iv's standing
lesson).

## Disposition (48 text nodes + 2 figures)

| node | disposition |
|---|---|
| node0003 | CONSULTED - front matter/untitled |
| node0006 | CONSULTED - front matter/untitled |
| node000A | CONSULTED - front matter/untitled |
| node0011 | CONSULTED - front matter/untitled |
| node0038 | USED - App A JOY0DAT $00A/JOY1DAT $00C R, DENISE column: four 8-bit quadrature counters (Y hi, X lo); bits 1/0 double as switch inputs; the Denise sampling table (reference only) |
| node0039 | USED - App A JOYTEST $036 W D: writes all four counters, bits 7-2 of each (low two not writable) |
| node003A | USED - App A POT0DAT $012/POT1DAT $014 R, Paula: Y hi/X lo per pair; counters stopped by the connector pins |
| node003B | USED - App A POTGO $034 W/POTGOR $016 R (ex POTINP): the 4-bit bidirectional port (OUT/DAT pairs at 15-8), bits 7-1 "reserved for chip ID code (presently 0)", START bit 0 |
| node0060 | USED - App B address order for the seven selects (re-read) |
| node00AC | CONSULTED - front matter/untitled |
| node00AD | CONSULTED - front matter/untitled |
| node00DD | CONSULTED - front matter/untitled |
| node00EC | CONSULTED - front matter/untitled |
| node00FF | CONSULTED - front matter/untitled |
| node0109 | CONSULTED - front matter/untitled |
| node010A | CONSULTED - front matter/untitled |
| node010B | CONSULTED - front matter/untitled |
| node010D | CONSULTED - front matter/untitled |
| node010E | CONSULTED - front matter/untitled |
| node017C | CONSULTED - front matter/untitled |
| node017D | CONSULTED - front matter/untitled |
| node017E | USED - ch.8 the controller-port register roster (incl. the CIA fire-button and light-pen pointers - other owners) |
| node0180 | CONSULTED - front matter/untitled |
| node0182 | CONSULTED - front matter/untitled |
| node0183 | CONSULTED - front matter/untitled |
| node0184 | CONSULTED - front matter/untitled |
| node0185 | CONSULTED - front matter/untitled |
| node0186 | USED - the pot MACHINE: POTGO write starts; 7-8 line reset interval; one comparison per scan line, increment while below preset, hold when above; wrap possible past 255 but never within one screen |
| node0187 | USED - POTxDAT bit positions (Y 15-8, X 7-0); counts reset on START; read one frame later |
| node0188 | CONSULTED - front matter/untitled |
| node0189 | CONSULTED - front matter/untitled |
| node018B | USED - Table 8-4: the I/O port semantics (output enable disconnects the pot circuitry; ~300us line settle; all-0s = input sensing; button pull-up idiom); bits 7-1 "chip revision identification number" |
| node01AC | CONSULTED - example listing |
| node01AD | CONSULTED - front matter/untitled |
| node01AE | CONSULTED - front matter/untitled |
| node01D6 | CONSULTED, irrelevant - glossary entry |
| node01F9 | CONSULTED, irrelevant - glossary entry |
| node020F | CONSULTED, irrelevant - glossary entry |
| node021A | CONSULTED, irrelevant - glossary entry |
| node023F | CONSULTED - front matter/untitled |
| node025B | CONSULTED, irrelevant - index page |
| node025C | CONSULTED, irrelevant - index page |
| node025F | CONSULTED, irrelevant - index page |
| node026B | CONSULTED, irrelevant - index page |
| node026F | CONSULTED, irrelevant - index page |
| node0270 | CONSULTED, irrelevant - index page |
| node0278 | CONSULTED, irrelevant - index page |
| node027D | CONSULTED, irrelevant - index page || node02E6 | USED - Figure 8-5 (image, decoded): the charge-rate curve — analog, no register content beyond node0186's prose |
| node02E7 | USED - Figure 8-6 (image, decoded): the pot circuit — 470K max ±10%, 47nF; the POTGO bit layout with X's on 7-1; **POTINP reads the DAT bits at 14/12/10/8 with ZEROS elsewhere — bits 7-1 read 0, corroborating node003B's "presently 0"** |

## Findings

- **F-PT1 — the seven selects** (node0060/App A): JOY0DAT $00A R,
  JOY1DAT $00C R, JOYTEST $036 W — **DENISE column**; POT0DAT
  $012 R, POT1DAT $014 R (P(E)), POTGO $034 W, POTGOR $016 R —
  Paula. Y in bits 15-8, X in 7-0, all four data registers.
- **F-PT2 — the chip-column question, addressed head-on:** the
  JOY counters are sampled into Denise physically, but they are
  INPUT state with NO display semantics — quadrature counters
  clocked by pin transitions, CPU-read, and needed by any
  input-driven guest (DiagROM's porttest among them). ADR-0028
  C-13's rule was about Agnus-DMA-written registers; its SPIRIT
  (no second owner for display state) is not violated by
  modelling input counters here. Scoped IN, with this argument on
  the record for Gate 2 to judge; CLXCON/CLXDAT (display
  collision) remain the Denise release's.
- **F-PT3 — the JOY counters** (node0038/0039): four 8-bit
  quadrature counters; bits 1/0 of each READ THE LIVE CLOCK PINS
  (doubling as joystick switches); JOYTEST writes bits 7-2 of all
  four at once (low two not writable). The quadrature decode
  (Y/YQ, X/XQ) clocks the counters ±1 per transition pattern.
- **F-PT4 — the pot machine** (node0186/0187): POTGO.START dumps
  the caps and ZEROES all four counters; the circuit holds reset
  for 7-8 scan lines ("seven or eight" — the source's own
  indeterminacy, a convention to pin); then ONE comparison per
  horizontal line: charge below preset → counter increments;
  above → held until the next START. Nothing prevents wrap past
  255, but never within one screen. Reads one frame later.
- **F-PT5 — the I/O port** (node003B/018B + Fig 8-6): OUT/DAT
  pairs at bits 15-8; output-enable disconnects the pot circuit
  and drives the pin; all-zeros = input sensing; ~300 µs line
  settle (analog, drive-side); the button pull-up idiom; POTGOR
  reads the pin levels at 14/12/10/8, ZEROS elsewhere (the
  figure's own picture). **Bits 7-1: "reserved for chip ID code
  (presently 0)" / "chip revision identification number" — the
  Paula revision ID, the I-8 Agnus-ID shape: model reads 0, row.**
- **F-PT6 — the seams:** the pot lines need an external-world
  value (the charge target per pot — resistance-derived); the JOY
  pins need quadrature/switch levels. The R0417 seam shape
  (setter functions, state-owned by the chipset, raising nothing).
  Absent posture: pots never cross the preset → increment every
  line and WRAP (faithful: node0186's own overflow note); JOY
  pins idle high (active-low switches open).

## Scope handed to Gate 1

The seven selects, the four pot counters with the per-line
machine, the four JOY quadrature counters with pin seams, the I/O
port with POTGOR's exact read picture, the Paula-ID zero row, the
7-8-line reset convention to pin. NO interrupts (none exist for
ports), no DMA, no arbiter surface. NEW ADR (ADR-0033); Gate 2
before freeze; Gate 3 per rule 13 (a per-line analog-derived
counter machine — new, though modest).
