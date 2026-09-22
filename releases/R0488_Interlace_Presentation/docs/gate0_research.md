# R0488 — Gate 0 research record: the interlaced field's row

**Two-family discipline (GATE0_RESEARCH_PROTOCOL.md).** (1) Completeness:
the session's local copy of the ADCD 2.1 rendering (746 `node*.html` files)
swept, tags stripped, for `long frame | LOF | odd field | even field |
half.?line | interlac` (case-insensitive): **50 nodes**, every one listed below
with a disposition (A-ii). (2) Weighting: the AHRM is Authorized Technical
Ground Truth; ADR-0040 for what the timing already decided; the host
measurement as a model↔demo self-consistency check only — not a
corroboration of the hardware's polarity, since the demo reads VPOSR once
per field and so inherits the model's own LOF (A2.2; this line said
"corroboration" until attempt 7); Amiberry for nothing but Francesco's
observation.

## Every hit, dispositioned

| node | title (abbreviated as the corpus prints it) | what it carries for THIS question | disposition |
|---|---|---|---|
| 0074 | 3 / Modulo in Interlaced Mode | odd field = lines 1, 3, 5 … (START, modulo 40, lores); even = lines 2, 4, 6 … (START+40) | **USED** — F-IP1 leg 1 |
| 005C | 2 / Using the Copper In Interlaced Mode | Figure 2-1: odd field lines 1, 3, 5, line 1 at the top; a Copper list per field | **USED** — leg 1 (picture order as a figure) |
| 0069 | 3 / Selecting Horizontal and Vertical Resolution | Figure 3-5: "offsets the start of every other field by half a scan line"; Odd Field → Line 1, Even → Line 2 | **USED** — leg 1; it does NOT say which field is offset |
| 02CD | Hard_examples/hires_playfield.asm | LOF = 1 → long frame → $20000 (first line); LOF = 0 → short → $20050 (second; `BPL1MOD = 80`, hires); VPOSR read "when the vertical blanking interval comes" | **USED** — leg 2 |
| 018A | 8 / Reading the Light Pen Registers (VPOSR/VHPOSR bit table) | "Bit 15 Long frame/short frame. 0=short frame"; "if you know which interlaced frame is under display, you can determine the correct position" | **USED** — LOF's definition AND the premise that LOF names the frame under display |
| 015F | 7 / Using the Beam Position Counter | "Bit 15 LOF (Long-frame bit). Used to initialize interlaced displays" | **USED** — LOF's purpose; no parity statement |
| 0045 | A / VPOSR, VPOSW | "LOF=Long frame (auto toggle control bit in BPLCON0)" | **USED** — LOF is VPOSR's; the toggle control is BPLCON0's LACE |
| 0022 | A / BPLCON0–3 | "LACE =Interlace enable (reset on power up)" | **USED** — the control bit's home; no parity |
| 0083 | 3 / Selecting the Display Window Starting Position | "for interlaced mode the display window should be an even number of lines in height to allow for equal-sized odd and even fields" | **USED** — the 256-line window weaves whole |
| 004D | 2 / Vertical Beam Position | "312, then 313 lines" — the long/short alternation | ALREADY IN THE MODEL (ADR-0040); no parity |
| 0085 | 3 / Maximum Display Window Size | Table 3-13 normal/interlaced line counts | ALREADY IN THE MODEL (ADR-0040) |
| 00A6 | C / Multi-Sync and Bi-Sync Monitor (ECS) | field line counts with LACE, "long field (+2)" | ECS, out of scope (Roadmap §12); consistent with 004D; no parity |
| 0087 | 3 / Vertical Scrolling | scrolling by field, "the odd/even field relationship" | NOT RELEVANT to which field is which; corroborates that fields alternate |
| 0070, 0071 | 3 / Display Window start / stop | interlaced window heights (400 NTSC, 512 PAL); VSTART/VSTOP unchanged by interlace | NOT RELEVANT to parity; corroborates the 512-row landing |
| 0063, 0064, 0065, 0068, 0072, 0077 | 3 / playfield basics, height, bitplane count, fetch summary | name interlace as a mode | NOT RELEVANT (no parity statement) |
| 006A, 006B | 3 / Allocating Memory for Bitplanes, NTSC example | "non-interlaced" sizing examples | NOT RELEVANT |
| 0084 | 3 / Selecting the Stopping Position | "non-interlaced mode" | NOT RELEVANT |
| 0092 | 3 / Summary of Playfield Registers | "Bit 2 LACE (interlace enable)" | NOT RELEVANT beyond 0022 |
| 00B1, 00B3, 00B5 | 4 / Sprites: screen position, vertical position, size | sprite coordinates "as though … non-interlaced" | NOT RELEVANT to parity |
| 0004 | 1 / The MC68000 and the Amiga Custom Chips | "320 by 400 interlaced" | NOT RELEVANT |
| 0035, 0060, 00AD | Register summaries (HCENTER, "Horizontal position for Vsync on interlace") | ECS HCENTER | ECS, out of scope; no parity |
| 0047, 0058 | chapter/section heads | headings only | NOT RELEVANT |
| 005B | 2 / A Copper Loop Example | "non-interlaced scan lines" | NOT RELEVANT |
| 009E, 00A0, 00A2, 00A3 | C / ECS features, chip revisions, SuperHires, A2024 | ECS; 00A2's VPOSR bit map repeats LOF; 00A3 "the LOF copperlist" (a list per field) | ECS, out of scope; 00A3 corroborates one Copper list per field, no parity |
| 01AD, 01AE, 01E5, 01F7, 020B | List of Figures, Glossary entries | definitions | NOT RELEVANT (no parity) |
| 0251, 025D, 026B, 026C, 0276, 027B | Index entries | pointers to the nodes above | NOT RELEVANT |

**What the corpus states adjacent to the question (A-v):** LOF names the
frame *under display* (node018A); the odd field carries the picture's first
line (node0074, node005C, node0069); the long frame's pointers start at the
picture's first line in the manual's own example (node02CD). **What it does
not state:** which of the two fields the scanning circuitry offsets by half a
line (node0069 says "every other field" and stops there).

## The measurement

`tools/run_frames.c` (host, `-O2`, the nine model sources + `am_chipset.c`,
Kickstart 1.3 and the demo read in place). Per published field: a hash per
line, the count of lines that differ from the previous field and from the
field two back, BPLCON0 and `lof` latched at the field's first window line
(vpos 44 — inside the field the lines belong to; `on_frame` fires after the
wrap has toggled the flop), and — over the region that differs — the
vertical channel energy of the two possible weaves. Frames 2236–2247
(`docs/host_capture_frames_2236_2247.txt`): `bplcon0=$C004`, `lace=1`, `lof`
alternating; every field differs from its predecessor in 122 lines (vpos
107–229) and from the field two back in none; weave A (long field upper)
76,608, weave B 116,790, on every pair. Revision 1 of the instrument
latched `lof` at `on_frame` and printed the inverse; the committed revision
latches at vpos 44 and prints BPLCON0 there too.
