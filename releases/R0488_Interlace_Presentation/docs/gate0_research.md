# R0488 — Gate 0 research record: the interlaced field's row

**Two-family discipline (GATE0_RESEARCH_PROTOCOL.md).** (1) Completeness:
the whole ADCD 2.1 rendering (the session's local copy, 760 nodes) swept for
`long frame | LOF | odd field | even field | half line | interlace`; every hit
dispositioned below. (2) Weighting: the AHRM is Authorized Technical Ground
Truth; the model's own ADR-0040 for what the timing already decided; the host
measurement for corroboration only; Amiberry for nothing but Francesco's
observation.

## Corpus hits and dispositions

| node | title | carries | disposition |
|---|---|---|---|
| 0074 | 3 / Interlaced Mode | odd field = lines 1, 3, 5 … (START, modulo 40, lores); even field = lines 2, 4, 6 … (START+40) | **USED** — leg 1 of F-IP1 |
| 005C | 2 / Using the Copper In Interlaced Mode | Figure 2-1: odd field lines 1, 3, 5, line 1 at the top; the copper-list swap per field | **USED** — leg 1 (picture order as a figure) |
| 0069 | 3 / Selecting Horizontal and Vertical Resolution | Figure 3-5: "the scanning circuitry vertically offsets the start of every other field by half a scan line"; Odd Field → Line 1, Even Field → Line 2 | **USED** — leg 1; and the boundary of the unsourced: it does not say WHICH field is offset |
| 02CD | the manual's interlace example (hires, `BPL1MOD = 80`) | LOF = 1 → long frame → pointers at $20000 (first line); LOF = 0 → short frame → $20050 (second line); VPOSR read "when the vertical blanking interval comes" | **USED** — leg 2 (inferred: assumes the read describes the field about to be displayed) |
| 018A | VPOSR / VHPOSR bit table | "Bit 15 Long frame/short frame. 0=short frame" | **USED** — LOF's definition |
| 015F | 7 / Using the Beam Position Counter | "Bit 15 LOF (Long-frame bit). Used to initialize interlaced displays" | **USED** — LOF's purpose; states no parity |
| 0045 | A / VPOSR, VPOSW register summary | "LOF=Long frame (auto toggle control bit in BPLCON0)" | **USED** — LOF is VPOSR's; the toggle control (LACE) is BPLCON0's (node0022) |
| 004D | the long/short field alternation ("312, then 313 lines") | the field lengths | **ALREADY IN THE MODEL** — ADR-0040's source; no parity statement |
| 0085 | Table 3-13 (normal/interlaced line counts) | line counts | **ALREADY IN THE MODEL** — ADR-0040 |
| 0083, 0087 | playfield height, PAL 256 lines | sizing | **NOT RELEVANT** to parity |
| 00A2, 00A3, 0004, 006B | register lists / graphics.library note | mention LOF or interlace without a parity statement | **NOT RELEVANT** |

**What the corpus does NOT state:** which of the two fields is the one the
scanning circuitry offsets by half a line; whether the LOF bit read in the
vertical blank names the field just ended or the one about to be drawn.
The second is the premise of F-IP1's leg 2; the model satisfies it (the flop
toggles at the wrap, `am_timing.c:184–196`), and the host discriminator
corroborates it for this demo (ratio 1.52, `host_capture_frames_2236_2247.txt`).

## The measurement

`tools/run_frames.c` (host, `-O2`, the nine model sources + `am_chipset.c`,
Kickstart 1.3 and the demo read in place). Per published field: a hash per
line, the count of lines that differ from the previous field and from the
field two back, and — over the region that differs — the vertical channel
energy of the two possible weaves. Frames 2236–2247: every field differs from
its predecessor in 122 lines (vpos 107–229) and from the field two back in
none; weave A (long field upper) 76,608, weave B 116,790, on every pair.
Revision 1 of the instrument latched `lof` at `on_frame` — after the wrap
toggled it — and printed the inverse; the committed revision latches it at
the field's first window line (vpos 44).
