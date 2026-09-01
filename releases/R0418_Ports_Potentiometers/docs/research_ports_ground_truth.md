# R0418 — Ports/Potentiometers — Gate 0 Research Record

**Revision 2 (2026-08-29).** Revision 1 (2026-08-28) is SUPERSEDED —
see the erratum below. Configured session model: Fable 5 (user
settings; no project pin — the Machine Timing override is closed).
Corpus: the 745-node AHRM cache in the session scratchpad
(`ahrm_full/`), ISO-8859-1; all searches `LC_ALL=C /bin/grep -a`
(A-iv-bis), phrase-absence claims flattened first (A-iv-ter).

## Gate 0 erratum (rev 1 → rev 2)

Revision 1 failed Family A twice, and both failures were caught by
Gate 2 attempt 1 (primary review: FAIL, F-3/F-4; blind independent
review: UNSOUND, A-4), not by the record's own checks:

1. **A-i pattern gap.** The sweep pattern omitted the mechanism's own
   names — `quadrature`, `trackball`, bare `mouse`, and `POTGOR` —
   and so never returned **node017F** (Figure 8-2, the quadrature
   truth table that DEFINES the JOYxDAT low-bit function) or
   **node0181** (counter wrap semantics), plus six lesser nodes.
2. **A-ii/A3 mislabelling.** Sixteen titled, on-topic chapter-8 and
   Appendix-E nodes were dispositioned `CONSULTED - front
   matter/untitled` without being read — mechanism A3 exactly ("a
   node in cache counted as consulted without being read"), the
   protocol's SIXTH completeness occurrence. Among them node010D
   (the 7-NTSC/8-PAL reset interval), node0183 (Table 8-3),
   node018B-adjacent button sources, and node0188 (the pot
   electrical spec).

Consequences in rev 1's findings: a fabricated convention (8-line
window over a source that discriminates by profile), an inverted
POTGOR read rule, a wrong JOYxDAT low-bit rule, and a missed test
casualty. Every disposition below was re-done from scratch against
the opened node.

## The sweep (A-i), executed

```
$ cd ahrm_full && LC_ALL=C /bin/grep -la -iE \
  "JOY0DAT|JOY1DAT|JOYTEST|POT0DAT|POT1DAT|POTGO|POTGOR|POTINP|potentiometer|proportional|joystick|paddle|quadrature|trackball|mouse" \
  *.html | wc -l
56
```

56 nodes. Diff against rev 1's 48-node union: the corrected pattern
ADDS node010C, node017F, node0181, node0207, node023C, node0272,
node0285, node0286 and drops nothing.

## Pattern closure (A-i residual) — all 20 nodes dispositioned

Gate 2 attempt 2 observed that the 56-node pattern omits names
ADJACENT to what this ADR decides. Re-run with `light pen`,
`fire button`, `controller port` and `gameport` added, the sweep
returns **76 nodes — twenty more, not two**. Revision 2 named two of
them and dismissed eighteen without dispositions, which is mechanism
A3 again in the release A3 has already bitten twice. All twenty are
opened and dispositioned here. **No decision changes**, which is the
finding, not an excuse for the omission.

| Node | Title | Disposition |
|---|---|---|
| node0001 | Preface | CONSULTED, irrelevant — "controller port" in the manual's own overview. |
| node0022 | A / BPLCON0-3 | CONSULTED — matched on BPLCON0 bit 3, the LIGHT PEN ENABLE. Deferred with the light-pen trigger (D9). |
| node0068 | 3 / Selecting the Number of Bitplanes | CONSULTED, irrelevant — BPLCON0 prose. |
| node0069 | 3 / Horizontal and Vertical Resolution | CONSULTED, irrelevant — BPLCON0 prose. |
| node0092 | 3 / Summary of Playfield Registers | CONSULTED, irrelevant — BPLCON0 in a register list. |
| node0117 | E / Port Signal Assignments for 8520 CIAS | USED (adjacency) — `PA7..game port 1, pin 6 (fire button*)`, `PA6..game port 0, pin 6`. CIA-A, ADR-0022's; the tiebreaker in the Family B row below. |
| node014A | F / Port Signal Assignments | CONSULTED (adjacency) — node0117's parent, same CIA-A table. |
| node015E | 7 / Beam Position Detection | CONSULTED — the light-pen TRIGGER mechanism (VPOSR/VHPOSR latch). Deferred by D9. |
| node015F | 7 / Using the Beam Position Counter | CONSULTED — same, deferred. |
| node018A | 8 / Reading the Light Pen Registers | CONSULTED — the trigger half in full (VPOSR latch, the two-read detection method). Deferred by D9; the PRESS half is this release's pot pin (F-PT9). |
| node01A7 | 8 / Display Output Connections | CONSULTED, irrelevant — monitor connectors. |
| node01FA | Glossary / light pen | CONSULTED, irrelevant. |
| node023B | J / Original Agnus Pin Assignment | CONSULTED, irrelevant — no port pins on Agnus. |
| node023E | J / Fat Agnus Pin Assignment | CONSULTED, irrelevant — same. |
| node0251, node0253, node0266, node0273, node0287, node0289 | index pages | CONSULTED — index pages, no content. |

## The four figures (A-iv residual) — a gap no text sweep can close

Revision 2 claimed "the two figures". This chapter's port sections
carry **four**, and figure nodes contain nothing but a filename
(`Hard_Pics/8-3.pic`), so **no text pattern can ever return them**:
they are reachable only by following links out of nodes already in
the union. Three Gate 0 passes therefore missed the figure that
draws the mechanism two review rounds had failed on. All four are
now decoded and read as images.

| Figure | Node | Linked from | Disposition |
|---|---|---|---|
| 8-1 Controller Plug and Computer Connector | node02E4 | node017D | CONSULTED — face views of the plug and connector with pin numbering (1-5 top, 6-9 bottom). Mechanical only; no register content. |
| 8-2 Mouse Quadrature | (inline in node017F) | — | USED — the truth table; the definitional decode source. |
| **8-3 Joystick to Counter Connections** | **node02E5** | **node0183** | **USED — never opened before revision 3.** Draws PORT 1's pins 1-4 (FORWARD/MOUSE V, BACK/MOUSE H, LEFT/MOUSE VQ, RIGHT/MOUSE HQ) into, per axis, an **inverter** and an **XOR gate**, whose outputs feed the two low cells of "MOUSE 0 Y counter" / "MOUSE 0 X counter, JOY0DAT DFF00A read only"; "JOY1DAT DFF00C is wired similarly". Independent STRUCTURAL confirmation of D1 = NOT VQ, D0 = V XOR VQ, and of D3's claim that the low two bits are combinational from the pins rather than a stored sample. |
| 8-5 Effects of Resistance on Charging Rate | node02E6 | node0186 | USED — see the row below. |
| 8-6 Potentiometer Charging Circuit | node02E7 | node0188 | USED — see the row below. |

**Method correction, applied here and proposed for the protocol:**
a completeness sweep must follow the links out of every USED node
and disposition the figure nodes it reaches. Text-pattern
completeness cannot reach an image.

## Dispositions (all 56 swept nodes, each opened; node023D carried
over from rev 1 and re-verified, plus the two figures)

| Node | Title | Disposition |
|---|---|---|
| node0003 | 1 / Components of the Amiga | CONSULTED, irrelevant — "opto-mechanical mouse" in the product overview; no register content. |
| node0006 | 1 / Peripherals | CONSULTED, irrelevant — same overview sentence. |
| node000A | 1 / About the Examples | CONSULTED, irrelevant — names `potgo.resource`/`gameport.device` (OS layer, out of scope). |
| node0011 | A Register Summary (alphabetical list) | CONSULTED — index of the summary pages; the pages themselves dispositioned individually. |
| node0038 | A / JOY0DAT, JOY1DAT | USED — offsets $00A/$00C, chip column D; y15-8/x7-0; the detection table (Forward=9⊕8, Left=9, Back=1⊕0, Right=1); "active high" for LEFT/RIGHT on Y1/X1; the Denise CCK/CCK* sampling multiplex table, self-described "for reference only". |
| node0039 | A / JOYTEST | USED — offset $036, write, both ports' counters at once, bits 7-2 of each counter writable, low two not. |
| node003A | A / POT0DAT, POT1DAT | USED — offsets $012/$014, chip column P(E); y15-8/x7-0; the Paula pin table (pins 36/35/33/32); **and "The counters are STOPPED by signals from two controller connectors (left-right) with two pins each"** — SRC-10's third witness for the stop reading, missed by rev 2. |
| node003B | A / POTGO, POTGOR | USED — $034 W / $016 R; "Bits 7-1 ... presently 0" (chip revision); START bit 0. |
| node0060 | (register summary legend) | USED — the chip-column letters; the "(E) = changed in ECS" legend; **and the `*` column, "Address not writable by the Copper", which ALL SEVEN of this release's offsets carry** (rev 2 extracted the first two and stopped — an extraction miss inside a node correctly marked USED; it produced a false clause in ADR-0033 rev 2's D7). |
| node00AC | C / ECS Interpretational Differences | USED (row only) — with ECS programmable scan rates "the values read from these registers will differ": confirms the count quantum is the scan line; OCS scope unaffected. |
| node00AD | C / ECS Registers | CONSULTED — lists "012 POT0DAT chg R P"; ECS out of Roadmap §12 scope; feeds the (E) row only. |
| node00DD | 5 / Data Output Rate | CONSULTED, irrelevant — "inversely proportional" (audio prose). |
| node00EC | 5 / Noise Reduction | CONSULTED, irrelevant — "Proportionally" (audio prose). |
| node00FF | E / Joy Sticks (pin table) | USED — DB9 pins: 1 FORWARD/V, 2 BACK/H, 3 LEFT/VQ, 4 RIGHT/HQ, 5 POTX/button3, 6 FIRE/button1, 9 POTY/button2. |
| node0109 | E / Game Controller Interface Spec | USED — J11 = right port (JOY1DAT/POT1DAT), J12 = left port (JOY0DAT/POT0DAT); the four device families. |
| node010A | E / Mouse/Trackball | USED — sign conventions verbatim ("Up: y decrements / Down: y increments / Right: x increments / Left: x decrements"); modulo-128 displacement arithmetic; 200 counts/inch, 38 in/s bound; "always valid and may be read at any time"; pin/register map V→15:8, H→7:0. |
| node010B | E / Digital Joysticks | USED — the encoded switch map verbatim (Forward bit9⊕8, Left bit9, Back bit1⊕0, Right bit1); "Data is encoded to facilitate the mouse/trackball operating mode"; NOTE: right/left direction lines double as right/left BUTTONS for proportional devices. |
| node010C | E / Fire Buttons | USED (adjacency) — fire buttons route to CIA-A PRA bits 7/6 via DDRA: ADR-0022 territory, NOT this release's; the port's only interrupt reach is through CIA-A (INTREQ bit 3 PORTS). |
| node010D | E / Proportional Controllers | USED, heavily — "For the first 7 (NTSC) or 8 (PAL) horizontal display lines, the analog input capacitors are discharged and the positions counters ... are held reset"; the 4-step conversion (discharge/hold → per-line compare → LATCH counter value at crossing → software reads in VBL); "A higher count value indicates a higher external resistance"; 528K max / 470K ±10%; NOTE: POTY/POTX = right/unused mouse buttons, "An opened switch corresponds to high resistance, a closed switch to a low resistance"; POTX→7:0, POTY→15:8 (from this node's own PIN TABLE — its prose
sentence says "The JOY[0/1]DAT registers contain digital translation
values for y in the high byte", an AHRM slip inside a pot section
where it plainly means POT[0/1]DAT; the byte order's clean citation
is node0187); "typically read during video blanking, but MAY be available prior to that". |
| node010E | E / Light Pen | USED (adjacency) — "PEN PRESS = POT0X"; trigger via VPOSR/VHPOSR + BPLCON0 bit 3. The press half rides this release's pot pin; the trigger half stays deferred (Francesco's light-pen row). |
| node017C | 8 Interface Hardware (opener) | CONSULTED — chapter roster only. |
| node017D | 8 / Controller Port Interface | USED — Table 8-1 (per-device pin meanings); pins 5/6/9 "may also be configured as outputs". |
| node017E | 8 / Registers Used with Controller Port | USED — the manual's own functional roster: JOY0DAT/JOY1DAT listed WITH POT0DAT/POT1DAT/POTGO/POTGOR (and CIAAPRA, BPLCON0/VPOSR/VHPOSR for the light pen) as "the Amiga chip registers that handle the controller port I/O". |
| node017F | 8 / Reading Mouse/Trackball Controllers | **USED — DEFINITIONAL (missed by rev 1).** Figure 8-2: quadrature truth table `(V,VQ)→(D1,D0): 00→10, 01→01, 10→11, 11→00`, i.e. **D1 = NOT VQ, D0 = V XOR VQ**; 8-bit counters, no processor intervention; "counters increment when the mouse is moved to the right or 'down' ... decrement ... left or 'up'". |
| node0180 | 8 / Reading the Counters | USED — JOYxDAT: bits 15-8 vertical count, 7-0 horizontal count. |
| node0181 | 8 / Counter Limitations | **USED (missed by rev 1)** — counters "wrap around in either the positive or negative direction"; read once per VBL and subtract; 200 counts/inch; Table 8-2's four worked direction examples (acceptance vectors). |
| node0182 | 8 / Mouse Buttons | USED — left button → CIAAPRA bits 6/7 (CIA, out of scope); button 2 (right) → pin 9, button 3 (middle) → pin 5, the proportional pins → POTGOR. |
| node0183 | 8 / Reading Digital Joystick Controllers | USED — "An open switch reads as '1', a closed switch as '0'" (at the pin); "The true logic state of the switch data in these registers is '1 = switch closed'" (in the register — the inversion); Table 8-3 verbatim (bit1 right, bit9 left, 1⊕0 back, 9⊕8 forward); fire buttons → CIAAPRA. |
| node0184 | 8 / Reading Proportional Controllers | USED — paddle pair wiring (Figure 8-4); X-Y proportional joystick. |
| node0185 | 8 / Reading Proportional Controller Buttons | USED — "For the paddle controllers, the left and right joystick direction lines serve as the fire buttons for the left and right paddles" (rides the JOY pins/decode). |
| node0186 | 8 / Interpreting Controller Position | USED — POTGO in VBL ($0001); "reset state for the first seven or eight horizontal video scan lines" (resolved by node010D's 7/8 profile split — Family B below); per-line compare: below → increment, above → "held until the next POTGO"; overflow: wrap past 255 possible, "the system is designed to insure that the counter cannot overflow within the span of a single screen" (scoped by node0188 to in-spec resistances). |
| node0187 | 8 / Proportional Controller Registers | USED — POT0DAT port 1 / POT1DAT port 2; Y 15-8, X 7-0; "All counts are reset to zero when POTGO is written with bit zero high"; "Counts are normally read one frame after the scan circuitry is enabled". |
| node0188 | 8 / Potentiometer Specifications | **USED (mislabelled in rev 1)** — linear taper; 528K max (470K ±10%); 0.047 µF ±10%; "a maximum time of 16.6 milliseconds for charge to full value, ie. one video frame time" — the electrical basis of node0186's no-in-screen-overflow guarantee; jitter → averaging is software's. |
| node0189 | 8 / Reading A Light Pen | USED (adjacency) — pen-pressed switch "is connected to one of the potentiometer inputs and must be read as same as the right or middle mouse button" (rides pot_pin); port defaults A1000/A500; trigger mechanics deferred with the light-pen row. |
| node018B | 8 / Digital I/O On The Controller Port | USED, heavily — Table 8-4 verbatim (15 OUTRY, 14 DATRY "port 2, pin 9", 13 OUTRX, 12 DATRX "port 2, pin 5", 11 OUTLY, 10 DATLY "port 1, pin 9 (right mouse button)", 9 OUTLX, 8 DATLX "port 1, pin 5 (middle mouse button)", 7-1 chip revision ID, 0 START); OUT set → "the Amiga disconnects the potentiometer control circuitry from the port" (counter fate NOT stated — convention needed); "large capacitors ... up to 300 microseconds for the line to change state"; input sensing: "write all 0s to POTGO ... read the current state" and "bits set as inputs will be connected to the proportional counters"; **the pull-up button idiom: "set the proper pin to output, and drive the line high (set both OUT... and DAT... to 1). Reading POTGOR will produce a 0 if the button is pressed, a 1 if it is not"** — POTGOR reads the PIN, not the driven DAT bit. |
| node01AC | Hard_examples/hw_examples.i | CONSULTED — register equates corroborate all seven offsets. |
| node01AD | List of Figures | CONSULTED — figure titles only (8-2, 8-5, 8-6 located from here). |
| node01AE | Glossary opener | CONSULTED, irrelevant. |
| node01D6 | Glossary / controller | CONSULTED, irrelevant — definition prose. |
| node01F9 | Glossary / joystick | CONSULTED, irrelevant. |
| node0207 | Glossary / mouse | CONSULTED, irrelevant. |
| node020F | Glossary / paddle controller | CONSULTED, irrelevant. |
| node021A | Glossary / potentiometer | CONSULTED, irrelevant. |
| node023C | J / Denise Pin Assignment | USED (housing) — Denise pins 8/9 M1H/M0H, 38/39 M0V/M1V: the quadrature inputs physically enter DENISE (the chip-column corroboration for F-PT2). |
| node023D | J / Paula Pin Assignment | USED (via node003A's table) — pot pins on Paula. *(In rev 1's union and unchanged.)* |
| node023F | List of Tables | CONSULTED — table titles only (8-2/8-3/8-4 located from here). |
| node025B | Controller Port Index | CONSULTED — index page. |
| node025C | Controllers Index | CONSULTED — index page. |
| node025F | D Index | CONSULTED — index page. |
| node026B | I,J,K Index | CONSULTED — index page (the only "interrupt-adjacent" hit for the port registers in the corpus is this index adjacency — see F-PT8). |
| node026F | JOY0DAT/JOY1DAT Index | CONSULTED — index page. |
| node0270 | Joystick Index | CONSULTED — index page. |
| node0272 | L,M,N,O Index | CONSULTED — index page. |
| node0278 | P Index | CONSULTED — index page. |
| node027D | POTGO/POTINP Index | CONSULTED — index page. |
| node0285 | T,U,V,W,Z Index | CONSULTED — index page. |
| node0286 | Trackball Index | CONSULTED — index page (empty stub). |
| fig8_5 (node02E6 gif) | Figure 8-5: Effects of Resistance on Charging Rate | USED — decoded to PNG and read: three charge curves vs the internal reference; caption text "starts eight horizontal lines after POTGO is written" — the figure carries NO video standard anywhere on it, so it corroborates node010D's *eight* without discriminating which profile it draws, and calling it "the PAL figure" would assume what it is cited to prove — and "each pot counter stops when voltage reaches this value" (feeds SRC-10). |
| fig8_6 (node02E7 gif) | Figure 8-6: Potentiometer Charging Circuit | USED — decoded and read: the charging circuit (470K/47nF) WITH the register pictures embedded; the POTGO write row carries DATRY/DATRX/DATLY/DATLX + OUT bits + START; **the POTINP read row's four live cells are labelled RY/RX/LY/LX — the PIN names — fed from the pin buffers, zeros in every other position including 7-1**. Rev 1 mis-framed this figure as "the POTGO/POTGOR bit picture" and its disposition ("POTINP reads the DAT bits") contradicted its own F-PT5; the read row shows PINS. |

*(node023D appears above for continuity; it and the seven summary/legend
nodes were correctly dispositioned in rev 1 and re-verified.)*

## Findings

**F-PT1 — The seven selects.** JOY0DAT $00A R (D), JOY1DAT $00C R
(D), POT0DAT $012 R (P(E)), POT1DAT $014 R (P(E)), POTGOR $016 R (P),
POTGO $034 W (P), JOYTEST $036 W (D). No side effects on any read
documented anywhere in the 56-node union → CLASS_READ for the five
reads. Corroborated by hw_examples.i's equates.

**F-PT2 — Chip housing and the C-13 question.** JOY0DAT/JOY1DAT/
JOYTEST sit in Denise's column (node0060) and the quadrature pins
physically enter Denise (node023C: M0H/M0V/M1H/M1V). They carry NO
display semantics: no node ties them to any display function, and the
manual's own functional roster (node017E) groups them with the Paula
port registers as "the registers that handle the controller port
I/O". ADR-0028 C-13's admission test ("modelled in the chipset when
Agnus's own DMA writes it") does not admit them — no Agnus writer —
so modelling them here requires an **explicit amendment of C-13**
(a second admission clause), declared in ADR-0033 and annotated
in-place in ADR-0028, pending ratification. Rev 1's "the spirit is
not violated" route is retired: recorded rules are amended, not
reasoned past.

**F-PT3 — The JOY counter function (rewritten from node017F).**
Each JOYxDAT half is a full 8-bit counter (y 15-8, x 7-0; node0180).
The counter's low two bits are a function of the two live pins,
Figure 8-2's table: **D1 = NOT Q, D0 = direct XOR Q** (Gray→binary;
verbatim `(V,VQ)→(D1,D0): 00→10, 01→01, 10→11, 11→00`). Single-phase
steps move the count ±1; the upper six bits advance on low-pair
wraps. Directions: increment = right/down, decrement = left/up
(node017F, node010A agree verbatim). Wrap in both directions
(node0181; Table 8-2's four worked examples are ready acceptance
vectors). Switch reads: pins active-low at the connector ("open reads
1"), registers active-HIGH ("1 = switch closed" — the composition
inverts): idle JOYxDAT = $0000. Table 8-3/node010B decode: Right =
bit1, Left = bit9, Back = 1⊕0, Forward = 9⊕8 — consistent with the
D1/D0 function (Right on the Q pin: bit1 = NOT XQ; Back on the direct
pin: 1⊕0 = NOT X). JOYTEST writes bits 7-2 of all four counters at
once (word bits 15-10 → y counters' 7-2, word bits 7-2 → x counters'
7-2); the low two are not writable — they are pin-derived. Sampling:
Denise samples the pins on alternating CCK phases (node0038's
"reference only" multiplex table); the model does not sample on a clock at all (ADR-0033 D3); revision 2's per-CCK convention is retired unused and its number is NOT reassigned.

**F-PT4 — The pot machine (rewritten from node010D + node0186).**
POTGO with START: dump capacitors, zero all four counts (node0187),
hold reset for **7 (NTSC) or 8 (PAL) lines** (node010D — profile
discrimination, NOT a hedge; corroborated by Figure 8-5's "eight
horizontal lines" (a figure naming no standard, so it corroborates
the EIGHT without discriminating the profile) and by the full-scale
arithmetic:
NTSC 262 − 7 = 255 = exactly the 8-bit range, which is WHY node0186
can guarantee no in-screen overflow for in-spec resistances). Then
one comparison per line: charge below preset → counter increments;
above → held until the next POTGO. Crossing count is
resistance-derived (higher count = higher resistance; 528K/0.047µF/
16.6ms full-scale, node0188). An OPEN input (nothing connected)
never crosses: it counts all remaining lines and — on PAL, with
312 − 8 = 304 countable lines — wraps in-screen; that is out of
node0188's spec envelope, not a violation of node0186's guarantee.
**SRC-10 (Family B), three sources to one:** node0186 ("held until
the next POTGO"), Figure 8-5 ("each pot counter stops when voltage
reaches this value") and node003A ("The counters are stopped by
signals from two controller connectors") all describe counters that
STOP at crossing; node010D step 3 alone describes a count LATCHED at
crossing. Observationally identical at POTxDAT for every documented
read; resolved for the stop reading (the chapter's own presentation),
recorded so the divergence is never rediscovered.

**F-PT5 — The I/O port (rewritten from node018B + fig8_6).** POTGO
bits: OUT enables at 15/13/11/9, DAT at 14/12/10/8, ID 7-1, START 0.
Pin resolution is a wired interaction: OUT=1,DAT=0 drives low;
OUT=1,DAT=1 is the PULL-UP idiom — the external device can still pull
the line low, and **POTGOR reads the resulting PIN level** ("0 if the
button is pressed, 1 if it is not" — the only documented way to read
the right/middle mouse buttons, Table 8-4's own bit names); OUT=0
senses the external level ("write all 0s to POTGO" for whole-port
input). POTGOR's read picture (fig8_6's POTINP row): pin levels at
14/12/10/8, ZEROS everywhere else — OUT positions, START and the ID
bits 7-1 all read 0 ("presently 0", node003B). OUT=1 additionally
disconnects the pot control circuitry from that pin (counter fate
unstated → convention **CC-31**); OUT=0 reconnects ("bits set as inputs
will be connected to the proportional counters"). Line settle after a
driven change: "up to 300 microseconds" (recorded, not modeled — the
model's read is immediate; disclosed with the observable named).
Coherence: a button IS a resistance on the same pin (node010D's
NOTE) — the digital-level and crossing-count views must be kept
coherent by the harness (disclosure, §16.3).

**F-PT6 — Seams and absent postures.** Three seams: per-channel pot
crossing count (analog view), per-channel pot pin digital level
(node018B/0182/0189 observables — REQUIRED, the rev 1 record's own
gap), per-port JOY pin levels (4 pins/port). Absent postures: pot
targets = never-cross (open input: PAL wraps in-screen, NTSC reads
exactly 255); pot pins high (buttons unpressed — a CONVENTION, the
corpus states no intrinsic idle level for an undriven pot pin);
JOY pins high (open switches) → JOYxDAT $0000 via the composition.

**F-PT7 — Paddle fire buttons ride the JOY direction lines**
(node0185, node010B's NOTE): left/right direction lines double as
the paddle fire buttons. No new state — the JOY pin seam and Table
8-3 decode carry it; named so the observable is on record.

**F-PT8 — No interrupt surface (A-v adjacency stated).** INTENA/
INTREQ's sixteen bits (node0036/0037) contain no pot/joystick source.
What the sources DO state adjacent: bit 3 PORTS is the CIA-A/INT2
path, and the controller port reaches the interrupt system only
through CIA-A PRA (fire buttons, left mouse button — node010C/0182/
0183), which is ADR-0022/0023 territory, untouched here. The only
corpus hit tying the port registers to "interrupt" is an index page
adjacency (node026B).

**F-PT9 — Light-pen adjacency.** The pen-pressed switch is a pot-pin
observable ("read as same as the right or middle mouse button",
node0189) and will ride this release's pot pin seam when the
light-pen row (owner Francesco) ever opens; the trigger half
(VPOSR/VHPOSR latch, BPLCON0 bit 3) stays deferred. F-PT2's rev-1
"no display coupling is documented" claim is hereby scoped to
JOYxDAT/JOYTEST only.

**F-PT10 — The (E) row.** POT0DAT/POT1DAT are "(E) changed in ECS"
(node0060 legend; node00AD "chg"): ECS programmable scan rates change
the read values (node00AC) — which independently confirms the count
quantum is the scan line. OCS scope (Roadmap §12): row only.

**F-PT11 — Port naming, pinned once.** The manual uses BOTH
conventions and the wiring is unambiguous either way: 1-based prose
in node0187/node018B ("port 1"/"port 2"), 0-based in node0038
("0=left controller pair, 1=right controller pair (four counters
total)" — the cleanest single statement), node0183 ("the fire
buttons for ports 0 and 1"), node0117 and Figure 8-6's own
connector label. The mapping: port 1 = LEFT = J12 =
JOY0DAT/POT0DAT = our index 0; port 2 = RIGHT = J11 = JOY1DAT/
POT1DAT = our index 1. Table 8-4's L bits (10/8) are therefore our
port 0, R bits (14/12) our port 1.

## Family B (weighting) — the record's conflicts, resolved per-claim

1. **Reset window:** node0186 "seven or eight" (hedged prose) vs
   node010D "7 (NTSC) or 8 (PAL)" (discriminating). Not a vote — the
   discriminating source subsumes the hedge; corroborated by fig8_5's
   caption and the NTSC full-scale arithmetic. Profile-keyed value
   adopted. Rev 1's CC-30 "convention = 8" is RETIRED as fabrication
   over an unread source.
2. **SRC-10 stop-vs-latch:** see F-PT4. Resolved (stop reading), both
   sources recorded.
3. **node0038's sampling table** is self-described "for reference
   only and should not be needed by the programmer" — used for
   context only; the programmer-facing decode authority is
   node017F/node0183/node010B, which agree exactly.
4. **The light-pen port default — recorded UNRESOLVED, for the
   release that owns it.** node010E's Figure E-3 says "PEN PRESS =
   POT0X", i.e. port 0 / LEFT; node0189 says "On the A500, A2000 and
   A3000 the default is port 2" with an internal jumper for port 1.
   R0418 models the pot pins generically, so both are reachable and
   nothing here depends on the answer; rowed with its evidence so
   the light-pen release inherits a decided question. Owner
   Francesco; trigger: the light-pen release.
5. **The CIA-A fire-button bit assignment — recorded UNRESOLVED,
   for the release that owns it.** node010C says `PRA0 bit 7 =
   Fire* left controller port` / `bit 6 = ... right`; node0182
   ("Port 1 uses bit 6 and port 2 uses bit 7"), node0183 ("the fire
   buttons for ports 0 and 1 are connected to bits 6 and 7") and
   node0117 (`PA7..game port 1`, `PA6..game port 0`) all put the
   LEFT/first port on bit 6. Three sources to one, and node010C is
   the outlier. R0418 models none of this — the fire buttons are
   ADR-0022's CIA-A PRA — so the conflict is rowed here rather
   than resolved here, with its evidence, so the CIA/ports release
   inherits a decided question instead of rediscovering it.

## Scope handed to Gate 1 (rev 2)

The seven selects; nine state members (three of them 4-element
arrays); the pot per-line machine with profile-keyed 7/8 window; the
full-8-bit JOY quadrature counters with the Figure 8-2 composition;
the wired-AND I/O port with the pull-up button idiom; the paddle/
mouse-button observables; the C-13 amendment (declared in ADR-0033,
annotated in ADR-0028); conventions **CC-31, CC-32, CC-33, CC-35 and CC-36** rowed with
owners and triggers (CC-30 and CC-34 retired unused and never
reassigned — see ADR-0033); SRC-10 rowed. NO interrupts (F-PT8), no DMA, no
arbiter surface, no CIA content, no light-pen trigger. NEW ADR
(ADR-0033 rev 2); `specs/ports_implementation.md` REQUIRED at Gate 1
(rev 1 shipped none — a §11.1 gap); Gate 2 re-attempt with fresh
reviewers; Gate 3 per rule 13. One known casualty:
`tests/machine/test_serial_uart.c:513` asserts $034 CLASS_NONE and
is amended by this release with §7.7 justification.
