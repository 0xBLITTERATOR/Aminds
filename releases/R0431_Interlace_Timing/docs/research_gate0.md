# R0431 (Interlace timing) — Gate 0 research record

**Status:** COMPLETE 2026-09-04. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Custom Chipset —
the element left after the component order closed at R0429 ("the
interlace-timing release remains"), and the discharge trigger of
interpretation I-6 (LOF = 0), open since R0409.

**Model in force for this step, read from the settings files
(*Gate 2 attempt 1, B-4* corrected this paragraph, which had wrongly
said the user file carries no `model` key):** `.claude/settings.json`
carries a `permissions` block and nothing else — no project pin;
`~/.claude/settings.json` carries `"model": "opus"` and no
`fallbackModel` or `effortLevel` key. Gates 0 and 1 were therefore
CONFIGURED to run on Opus, where rule 13 keeps them on Sonnet: a
rule-13 deviation, recorded per rule 14 and not corrected by a re-run
(`CLAUDE.md`: model changes are never a reason to stop; no `--model`
flag was given at session start).

## Scope researched

What BPLCON0's LACE bit does to the beam counter: the long and short
fields, their line counts per video standard, the order they come in,
the LOF bit's meaning and polarity, how NTSC's long/short LINE
alternation relates to the field alternation, what software does with
LOF (Commodore's own listing), what the Copper does across fields, and
what the corpus does NOT say (when LACE is sampled, what happens when it
changes mid-field, the phase of the line alternation at reset).

## The sweep (A-i)

Corpus: the 745-node AHRM mirror (`ahrm_full/`, re-fetched 2026-09-04
over plain http — the https endpoint presents a self-signed certificate —
flattened to `corpus_flat.txt`, tags stripped, entities decoded,
`<title>` included). Body-text sweep, case-insensitive:
`interlac|\bLACE\b|\bLOF\b|long frame|short frame|\b313\b|\b263\b|odd field|even field|half a scan line|frame flop`.
**52 of 745 nodes** have body hits; every one is dispositioned below.
**A-iv-quater:** the figures reachable from the USED nodes are Figure
2-1 (node005C, inline ASCII), Figure 3-5 "Interlacing" and Figure 3-6
"Effect of Interlaced Mode on Edges of Objects" (both inline ASCII in
node0069); the raw HTML of node0069, node005C, node0063 and node0074 was
opened and carries no link to an image node (only navigation GIFs) —
node01AD's list of figures names no other interlace figure. **A-iv-bis:**
the long patterns were run with Python `re` on the flattened corpus, not
with the shell's ugrep. **A-iv-ter:** every absence claimed in F-IL8 was
re-checked on the flattened text.

## Disposition of all 52 nodes (A-ii)

| node | title (body hits) | disposition |
|------|-------------------|-------------|
| node0004 | 1 / The MC68000 and the Amiga Custom Chips (9) | CONSULTED — the 320×400 / 640×400 (NTSC) and ×512 (PAL) interlaced display sizes; ECS Productivity mode out of scope |
| node0022 | A / BPLCON0, BPLCON1, BPLCON2, BPLCON3 (3) | **USED** — F-IL5 (bit 2 LACE; "reset on power up", already F-AG13) |
| node0035 | A / HBSTOP…HTOTAL (1) | CONSULTED — HCENTER "Horizontal position for Vsync on interlace": ECS register, out of scope |
| node0045 | A / VPOSR, VPOSW (5) | **USED** — F-IL1 ("and frame flop"; "LOF=Long frame (auto toggle control bit in BPLCON0)") |
| node0047 | 2 Coprocessor Hardware (1) | CONSULTED — chapter contents |
| node004D | 2 / Vertical Beam Position (3) | **USED** — F-IL2 (fields 262/263, 312/313, "interlace only") and F-IL3 (the NTSC 4-field pattern, verbatim) |
| node0058 | 2 / Advanced Topics (1) | CONSULTED — section contents |
| node005B | 2 / A Copper Loop Example (1) | CONSULTED — "these are non-interlaced scan lines" (its 16-line interrupt); no interlace fact |
| node005C | 2 / Using the Copper In Interlaced Mode (14) | **USED** — F-IL6 (524/625 lines; two fields; separate Copper list per field; COP1LC "automatically reset" in vertical blanking) |
| node0060 | B Register Summary Address Order (3) | CONSULTED — VPOSR/VPOSW "(and frame flop)", HCENTER (ECS); agrees with node0045 |
| node0063 | 3 / How Amiga's Video Display is Produced (5) | CONSULTED — vertical resolution "interlaced or non-interlaced"; 200/256 vs 400/512 |
| node0064 | 3 / Forming a Basic Playfield (1) | CONSULTED — "Vertical resolution, or interlacing" in the parameter list |
| node0065 | 3 / Height and Width of the Playfield (1) | CONSULTED — 200 or 400 (NTSC), 256 or 512 (PAL) |
| node0068 | 3 / Selecting the Number of Bitplanes (1) | CONSULTED — the example's "Interlaced mode is disabled" |
| node0069 | 3 / Selecting Horizontal and Vertical Resolution (28) | **USED** — F-IL4 (LACE bit 2; "vertically offsets the start of every other field by half a scan line"; Table 3-6; Figures 3-5/3-6; the blitter treats an interlaced playfield as one display) |
| node006A | 3 / Allocating Memory for Bitplanes (8) | CONSULTED — memory-size tables (16,000/32,000 bytes interlaced); software-side |
| node006B | 3 / NTSC Example of Bitplane Size (2) | CONSULTED — non-interlaced arithmetic |
| node0070 | 3 / Setting Display Window Starting Position (3) | CONSULTED — "If you select … interlaced mode the starting position does not change … interpreted in low resolution, non-interlaced mode" — the window is field-agnostic; already the model (R0427) |
| node0071 | 3 / Setting Display Window Stopping Position (2) | CONSULTED — same for the stop |
| node0072 | 3 / Telling the System How to Fetch and Display Data (1) | CONSULTED — section contents |
| node0074 | 3 / Modulo in Interlaced Mode (8) | **USED** — F-IL7 (modulo = one line; "For odd fields, the bitplane pointers begin at START. For even fields … START+40"; the Copper resets the pointers) |
| node0077 | 3 / Basic Playfield Summary (8) | CONSULTED — summary of F-IL4/F-IL7 |
| node0083 | 3 / Selecting the Display Window Starting Position (3) | CONSULTED — "for interlaced mode the display window should be an even number of lines in height" — advice to software |
| node0084 | 3 / Selecting the Stopping Position (1) | CONSULTED — as node0071 |
| node0085 | 3 / Maximum Display Window Size (2) | **USED** — F-IL2 corroboration (Table 3-13: Normal 241 / Interlaced 483 NTSC = 525−42; 283 / 567 PAL = 625−58) |
| node0087 | 3 / Vertical Scrolling (3) | CONSULTED — scroll two lines at a time "to maintain the odd/even field relationship"; advice |
| node0092 | 3 / Summary of Playfield Registers (4) | CONSULTED — "Bit 2 - LACE (interlace enable) 1 = interlaced mode enabled 0 = non-interlaced mode enabled"; agrees with node0022 |
| node009E | C / New Monitor Scan Rates (1) | CONSULTED — ECS, out of scope |
| node00A0 | C / Built-in A2024 Support (1) | CONSULTED — ECS, out of scope |
| node00A2 | C / Determining Chip Revisions (2) | CONSULTED — the ECS VPOSR bit map (LOF bit 15, LOL bit 7 — already F-AG16); LOL is an ECS-readable field, not modelled |
| node00A3 | C / SuperHires Mode (4) | CONSULTED — ECS; "the LOF copperlist (/SHF if interlaced)" is graphics.library's term for the per-field list — software-side |
| node00A6 | C / Multi-Sync and Bi-Sync Monitors (2) | CONSULTED, banked — VTOTAL: "the number of lines in a field(+1). The exception is if the INTERLACE bit is set (BPLCON0). In this case this value represents the number of lines in the long field (+2) and the number of lines in the short field (+1)" — ECS, but it states long = short + 1, corroborating F-IL2 |
| node00AD | C / ECS Registers (2) | CONSULTED — VPOSR "chg", HCENTER "new"; ECS |
| node00B1 | 4 / Screen Position (1) | CONSULTED — sprites positioned "as though … non-interlaced" (already F-DS-era) |
| node00B3 | 4 / Vertical Position (1) | CONSULTED — the 44–243 window example |
| node00B5 | 4 / Size of Sprites (2) | CONSULTED — sprites unaffected by interlace (already F-DS9) |
| node015F | 7 / Using the Beam Position Counter (3) | **USED** — F-IL1 (Table 7-5: "LOF (Long-frame bit). Used to initialize interlaced displays"; V8 "Allows PAL line counts (313) to appear") — see F-IL9 for the "313" reading |
| node018A | 8 / Reading the Light Pen Registers (6) | **USED** — F-IL1 polarity ("Bit 15 Long frame/short frame. 0=short frame") |
| node01AD | List of Figures (3) | CONSULTED — Figures 2-1, 3-5, 3-6 located (A-iv-quater) |
| node01AE | Glossary (2) | CONSULTED — index of the two glossary entries |
| node01E5 | Glossary / display mode (2) | CONSULTED |
| node01F7 | Glossary / interlace mode (1) | CONSULTED — "400 lines … in a normal-size display" |
| node020B | Glossary / non-interlaced mode (1) | CONSULTED — "200 lines" |
| node0251 | BPLCON0 Index (1) | CONSULTED — index |
| node025D | Copper Index (1) | CONSULTED — index ("in interlaced mode, 34" → node005C) |
| node025E | Custom Chips Index (1) | CONSULTED — the "263" is a page number |
| node026B | I,J,K Index (1) | CONSULTED — index |
| node026C | Interlaced mode Index (3) | CONSULTED — index; its four targets (Copper, memory, modulo, setting) are all in the table |
| node0272 | L,M,N,O Index (1) | CONSULTED — index |
| node0276 | Modulo Index (1) | CONSULTED — index |
| node027B | Playfields Index (3) | CONSULTED — index |
| node02CD | Hard_examples/hires_playfield.asm (13) | **USED** — F-IL8 (the LOF protocol in Commodore's own code) |

Inherited sources re-read: R0409's record F-AG7, F-AG10, F-AG11 (PAL
lines all 227; NTSC lengths without phase), F-AG12, F-AG13, F-AG16,
F-AG19, F-AG20 (BEAMCON0 LOLDIS, ECS); ADR-0025's I-6 text and
Alternative E; ADR-0026 Decision 6 (the deferral); ADR-0013 Decision 1
(the master clock, "interlace is Agnus state for the Custom Chipset
milestone").

## Findings

### F-IL1 — LOF: the bit, its name, its polarity (node0045, node015F, node018A, node0060)

- node0045, verbatim: "VPOSR 004 R A( E ) Read vertical most
  significant bit (and frame flop) / VPOSW 02A W A Write vertical most
  significant bit (and frame flop) … USE LOF -- … V8 / LOF=Long frame
  (auto toggle control bit in BPLCON0)". The register's own name for
  the mechanism is a FLOP — a bistable — and its control is in BPLCON0.
- node015F Table 7-5, verbatim: "Bit 15 LOF (Long-frame bit). Used to
  initialize interlaced displays. Bits 14-1 Unused Bit 0 High bit of
  the vertical position (V8). Allows PAL line counts (313) to appear in
  PAL versions of the Amiga."
- node018A, verbatim: "VPOSR: Bit 15 Long frame/short frame. 0=short
  frame".
- Reading: LOF = 1 names the long field, LOF = 0 the short one; the
  "auto toggle" is LACE's effect on the flop.

### F-IL2 — The fields: two lengths per standard, one line apart (node004D, node0085; ECS corroboration node00A6)

- node004D, verbatim: "There are alternating long and short lines,
  there are also long and short fields (interlace only). In NTSC, the
  fields are 262, then 263 lines and in PAL, 312, then 313 lines."
- node0085 Table 3-13, verbatim: "Displayable lines of screen video
  241 483 283 567 =525-(21*2) =625-(29*2)" under the columns NTSC
  Normal / NTSC Interlaced / PAL Normal / PAL Interlaced. Arithmetic,
  stated: 241 = 262 − 21 and 283 = 312 − 29 — the NORMAL
  (non-interlaced) frame is the 262/312-line one, which is the SHORT
  field; 483 = 525 − 42 and 567 = 625 − 58 — the interlaced pair sums
  to 525/625, i.e. 262 + 263 and 312 + 313. A second, independent
  source for I-6's base (the non-interlaced frame is the short field).
- node005C, verbatim: "Whereas a normal NTSC display has 262 lines, an
  interlaced NTSC display has 524 lines. PAL has 312 lines normally
  and 625 in interlaced mode." — the NTSC "524" is 2 × 262, an
  approximation the same node's own chapter corrects (node004D: 262 +
  263); the PAL "625" is exact. Recorded as an outlier, not silently
  harmonised (Family B).
- node00A6 (ECS VTOTAL, banked): "the number of lines in the long
  field (+2) and the number of lines in the short field (+1)" — long =
  short + 1, on ECS, which agrees.

### F-IL3 — The NTSC four-field pattern (node004D, verbatim)

"This alternation of lines and fields produces the standard NTSC 4
field repeating pattern: short field ending on short line / long field
ending on long line / short field ending on long line / long field
ending on short line / and back to the beginning..."

Derivation, stated because it is one and because it discriminates two
models the repository has held apart since R0325 (H-1): the line
alternation is a FREE-RUNNING flip-flop across the field boundary, not
a function of the line number's parity.

- Free-running model (a line flop toggled at every line wrap): let the
  first short field (262 lines) end on a short line; the flop makes the
  next field's line 0 LONG; a 263-line field starting long ends long
  ("long field ending on long line"); the next field's line 0 is short;
  262 lines starting short end LONG ("short field ending on long
  line"); the next line 0 is short; 263 lines starting short end SHORT
  ("long field ending on short line"); the next line 0 is long and 262
  lines starting long end short — "back to the beginning". All four
  entries reproduced, in order.
- Parity model (R0325's H-1 convention, "odd vpos is long", every
  field's line 0 short): a 262-line field always ends on line 261,
  odd, LONG; a 263-line field always ends on line 262, even, SHORT —
  only two of the four entries can ever occur, and "short field ending
  on short line" never does. The parity model contradicts node004D
  under interlace.
- For a NON-interlaced NTSC frame (262 lines, even) the two models are
  indistinguishable: a flop toggled 262 times returns to its starting
  value, so every frame starts with the same line length and H-1's
  observable content (which length line 0 has) is unchanged. H-1 is
  therefore NOT re-decided here — its phase stays conventional (line 0
  short at reset) and its register row stays open; what changes is the
  MECHANISM that carries the phase (a flop, reset 0) so that the
  interlaced case follows node004D. Total colour clocks over the four
  fields: 2 × 525 lines at 227½ = 238,875, exactly; under the parity
  model 238,874 — one CCK short per two frames, which is why the
  "standard NTSC 4 field repeating pattern" (a colour-framing statement)
  discriminates them.
- PAL: node004C (F-AG11) "In PAL, they are all 227 long" — no line
  alternation exists to phase; the flop has no PAL consumer.

### F-IL4 — LACE and the half-line offset (node0069, node0063, node0092)

node0069, verbatim: "Interlaced mode allows twice as much data to be
displayed in the same vertical area as in non-interlaced mode. This is
accomplished by doubling the number of lines appearing on the video
screen. … In interlaced mode, the scanning circuitry vertically offsets
the start of every other field by half a scan line." "To set interlaced
or non-interlaced mode, you write to bit 2, LACE, in register BPLCON0 :
Interlaced mode -- write 1 to bit 2. Non-interlaced mode -- write 0 to
bit 2." Also: "When
you use the special blitter DMA channel to draw lines or polygons onto
an interlaced playfield, the playfield is treated as one display,
rather than as odd and even fields" — the blitter is field-blind (no
blitter change). node0092: "Bit 2 - LACE (interlace enable) 1 =
interlaced mode enabled 0 = non-interlaced mode enabled". The half-line
offset is a SYNC-shape fact (where VSYNC falls within a line); the
beam counter's observable content is the line count — the extra line —
and LOF. Physical output does not exist in the model; the offset is
recorded for the Platform Output milestone.

*Gate 2 attempt 1, B-3: this finding's second quotation had dropped "or
non-interlaced" without an ellipsis and F-IL6's third had paraphrased
node005C's interrupt sentence inside a "verbatim" block; both restored
to the corpus text. Gate 2 attempt 2, C-4 — the rendering rule for the
whole record, declared once: quotations are compared to the flattened
corpus (tags stripped, whitespace collapsed) and rendered with the
table and list line breaks of the original written as " / ", the
anchor-tag spacing before a closing parenthesis dropped, and no
character inserted; under that rule every quotation in this record
matches, and the one inserted period attempt 2 found (F-IL1's "Bits
14-1 Unused") has been removed.*

### F-IL5 — LACE resets to 0 (node0022)

"LACE =Interlace enable (reset on power up)" — F-AG13, re-read. The
power-up machine is non-interlaced; the constant-short-field model of
R0325–R0430 is exactly the reset state.

### F-IL6 — The Copper across fields (node005C)

Verbatim: "The scanning circuitry thus treats an interlaced display as
two display fields, one containing the even-numbered lines and one
containing the odd-numbered lines. … the starting address for the
even-numbered fields is one line greater than the starting address for
the odd-numbered fields. Therefore, the bitplane pointer must contain a
different value for alternate fields of the interlaced display. …
This is accomplished by having a separate Copper instruction list for
each field to manage displaying the data. To get the Copper to execute
the correct list, you set an interrupt to the 680x0 just after the
first line of the display. When the interrupt is executed, you change
the contents of the COP1LC location register to point to the second
list. Then, during the vertical blanking interval, COP1LC will
be automatically reset to point to the original list." Nothing here is
new mechanism: the per-field restart from COP1LC is R0411's
`cop_tick` at (hpos 0, vpos 0), which happens once per FIELD whatever
its length. node005C is the obligation's source, not a design input.

### F-IL7 — Modulo and pointers per field (node0074)

Verbatim: "For odd fields, the bitplane pointers begin at START. For
even fields, the bitplane pointers begin at START+40. You can use the
Copper to handle resetting of the bitplane pointers for interlaced
displays." Software-side; the machine's part is to make the two fields
distinguishable (LOF) and to run them at their lengths.

### F-IL8 — Commodore's own LOF protocol (node02CD, hires_playfield.asm, verbatim — the listing's leading `;` comment markers stripped and its inline spacing normalised, e.g. "LOF ( long frame )" → "LOF (long frame)"; *Gate 2 attempt 1, C-8*)

"This example sets up a high resolution, interlaced display with one
bitplane" — `MOVE.W #$9204,BPLCON0(a0) ; Hires, one bitplane,
interlaced`; `MOVE.W #80,BPL1MOD(a0)`. Comment: "When it comes, you
check the LOF (long frame) bit in VPOSR. If LOF = 0, this is a short
frame and the bitplane pointers are set to point to $20050. If LOF = 1,
then this is a long frame and the bitplane pointers are set to point to
$20000. This keeps the long and short frames in the right relationship
to each other." Code: `VLOOP: MOVE.W INTREQR(a0),d0 … BEQ VLOOP` (wait
for VERTB), `MOVE.W VPOSR(a0),d0 ; Read LOF bit into d0 bit 15`, `BPL
VL1 ; If LOF = 0, jump`, `MOVE.L #$20000,BPL1PTH(a0) ; LOF = 1`, `VL1:
MOVE.L #$20050,BPL1PTH(a0) ; LOF = 0`.

Three facts the listing fixes: (i) LOF is read AFTER VERTB, i.e. at
the start of the field it describes — LOF must already hold the new
field's value at the field's first colour clock; (ii) polarity as
F-IL1; (iii) the long field shows the picture's line 0 ($20000) and the
short field line 1 ($20050 = +80 bytes, one hires line of the 160-byte
interlaced stride) — the long field is the "odd field" of node005C's
Figure 2-1 (first line first). R0427 runs this listing as a real 68000
program and recorded, as a Gate 3 fact, that the LOF = 1 arm is
unreachable under I-6; this release makes it reachable, and the R0427
suite's two assertions that say "permanently"/"stays so until the
interlace release" are claim corrections owed by this release
(dispositioned in the ADR's bounds).

### F-IL9 — What the corpus does NOT say (A-v), and one reading

(a) **When LACE is sampled** — silence. Nothing states whether a
BPLCON0 write mid-field changes the current field's length. Convention
C-IL1: sampled at the field wrap only (the field in progress keeps the
length it started with). (b) **The first field after enabling** —
node004D's "262, then 263" and "312, then 313" order the pair short
then long, and "short field ending on short line" opens the 4-field
pattern; combined with the reset state (LOF = 0, short) the first
toggle yields LOF = 1: the field after the wrap that first sees LACE =
1 is LONG. Convention C-IL2, sourced in its order and conventional in
its anchoring to the wrap. (c) **LACE cleared** — silence. C-IL3: at
the next wrap the flop is forced to 0 (short) and stays there; a long
field in progress completes. (d) **The line flop's reset value** — the
inherited H-1 silence; C-IL4 keeps R0325's convention (line 0 short at
reset) as the flop's reset value. (e) **The "313" of node015F** — "Allows
PAL line counts (313) to appear in PAL versions of the Amiga" is a
gloss on WHY V8 exists (PAL counts exceed 255), not a statement that a
non-interlaced PAL frame has 313 lines; node004D and node0085 (F-IL2)
are the sources that count, and both give 312 for the normal frame.
Recorded as the one hit that could be read against I-6's base, and why
it is not so read; I-6's base value keeps its own trigger (contrary
hardware evidence) unchanged. (f) **Whether LOF toggles when LACE = 0
on the real chip** — the corpus says "auto toggle control bit in
BPLCON0" and nothing about the flop's value with the control off; I-6's
ratified reading (short, 0) stands and is now the flop's forced value.

*A-iv-ter, the method behind the absences:* each was re-checked on the
flattened corpus — "LACE"/"interlace" co-occurs with "write"/"change"/
"middle"/"mid" in no node beyond node0069's write-1/write-0 sentence;
no node relates LOF to a colour clock or a line within the field; no
node states the line flop's power-up phase (the F-AG11 silence).

## Family B

| item | sources | resolution |
|---|---|---|
| NTSC interlaced line total: node005C "524" vs node004D "262, then 263" (525) and node0085 "=525-(21*2)" | narrative approximation vs the beam-position chapter and a numbered table | 262 + 263 (table and chapter outrank the gloss); the outlier stays recorded |
| Line alternation under interlace: parity (H-1's R0325 convention) vs free-running flop | node004D's 4-field pattern is the only source that speaks | the flop (F-IL3); the non-interlaced case is unchanged, H-1's phase stays open |
| "PAL line counts (313)" (node015F) vs node004D's "There are actually 262 NTSC (312 PAL) possible vertical positions" and Table 3-13 (node0085) | register gloss vs chapter + table | 312 for the normal frame; 313 is the long field (F-IL9 e) |
| Polarity of LOF | node018A ("0=short frame"), node02CD (code), node0045/015F ("Long frame") | unanimous |

## Conventions — silences named (owner R0431/its ADR; trigger)

| id | convention (proposed) | trigger |
|---|---|---|
| C-IL1 | LACE is sampled at the field wrap only; the field in progress keeps the length it began with | a hardware trace of a mid-field BPLCON0 write shortening/lengthening the current field |
| C-IL2 | the first field after the wrap that finds LACE = 1 is LONG (LOF 0 → 1); thereafter the flop toggles at every wrap | hardware evidence of the opposite first field |
| C-IL3 | at a wrap that finds LACE = 0 the flop is forced to 0 (short); a long field in progress completes at 313/263 | hardware evidence |
| C-IL4 | the NTSC line flop resets to 0 (line 0 of frame 0 short — H-1's inherited convention, now the flop's reset value) and is free-running across every wrap on both standards; PAL never consults it | H-1's own trigger (a primary-source statement of the phase, or hardware evidence) |
| C-IL5 | `am_timing_t.frame` counts FIELDS (one increment per wrap of either length) | — (a naming convention, disclosed in the header) |

## Inherited items, disposed

I-6 (LOF = 0): its discharge trigger is this release — the constant
literal becomes the flop's value, and the interpretive step ("mapping a
non-interlaced fixed frame onto the short-field polarity") becomes the
flop's reset/forced value, now corroborated by node0085's Table 3-13
(F-IL2) as well as node004D. The R0427 row "the hires listing's LOF = 1
arm is unreachable" — closes (F-IL8). ADR-0026 Decision 6's deferral
("the interlace-timing release, when a consumer exists") — fires: the
consumer is hires_playfield.asm's own protocol and the Copper's
per-field restart, both already in the machine. ADR-0025 Decision 4 /
`am_memory.h`'s VPOSW/VHPOSW trigger "a real consumer, or the interlace
work" — the interlace work is here and needs neither register (the
counters are never written by the mechanism); the trigger narrows to "a
real consumer" (an annotation, not a re-decision). ADR-0027 D7 "interlace
Copper behaviour banked (node005C)" — taken: F-IL6, no Copper change.
ADR-0013 Decision 1's parenthesis "interlace is Agnus state for the
Custom Chipset milestone" — arrives; the master clock's frame length
gains its one input.

## Dependency analysis — model policy

The change is to the MASTER CLOCK's frame structure (ADR-0013 Decision
1, a Machine Timing ADR ratified under that milestone's Fable design
phase): a new input crosses from the chipset to the clock, the frame
length stops being a per-standard constant, and the NTSC line-length
mechanism changes shape. Small in code, genuinely new architecture in
the component every other participant is timed by — **Opus for Gates 2
and 3** (Gate Model Policy rule 13; decided once here).

## What the ADR must decide

D1 the clock's new state (the LACE input, the field flop LOF, the line
flop); D2 the field length as base + LOF and the line length as the
flop; D3 the input path (who carries BPLCON0's bit 2 to the clock, and
why not the alternatives); D4 VPOSR bit 15 from the flop — I-6's
literal retired; VPOSW/VHPOSW still unclaimed; D5 conventions C-IL1–5;
D6 bounds and obligations (the four-field pattern as an oracle;
hires_playfield.asm's two arms; invariance of every LACE = 0 behaviour
and of every frozen suite except the named claim corrections; the
313th line through the Display Representation; the HAL size
assertion).
