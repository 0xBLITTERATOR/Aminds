# R0450 — Gate 0 record (2026-09-10): the AHRM re-read for the two LINE facts

Protocol: `docs/guides/GATE0_RESEARCH_PROTOCOL.md`. Corpus: the AHRM node
cache (746 nodes). Sweep `LINE|line mode|BLTADAT|BLTDMOD|immediate|start
bit|SING|texture` (content, `LC_ALL=C /bin/grep -a`) returns **35 nodes**.

**ERRATUM (2026-09-10, Gate 2 attempt 1 B-2 — the completeness family's
next occurrence, mechanism A3 "reading selection"):** revision 1 of this
record dispositioned about ten hits by name and filed "the rest" as index
hits; three on-topic register-summary nodes among them — node001D,
node001E, node001F — were never read, and node001F changes C-BL4's
wording. Every hit now has its one-line disposition:

| node | title | disposition |
|---|---|---|
| 001A | Register Summary / BLTCON0, BLTCON1 | USED — LINE DRAW columns (START, SUD/SUL/AUL, SIGN, SING, TEXTURE); "The A bit is automatically moved across the word by the hardware" |
| 001D | Register Summary / BLTSIZE | USED — LINE: w = 2, h = length; "should be done last, after all pointers and control registers have been initialized" |
| 001E | Register Summary / BLTxDAT | USED — LINE: "BLTADAT is used as an index register and must be preloaded with 8000"; BLTBDAT texture, FF for solid |
| 001F | Register Summary / BLTxMOD | USED — LINE: BLTAMOD/BLTBMOD "(4Y-4X) and (4Y)"; BLTCMOD and BLTDMOD "must both be preloaded with the width" |
| 0020 | Register Summary / BLTxPTH, BLTxPTL | USED — the accumulator, "(2Y-X)" |
| 002A | COPINS | irrelevant (Copper "immediate") |
| 0049 | What is a Copper Instruction? | irrelevant (Copper) |
| 0060 | (register table) | index — BLTADAT/BLTDMOD offsets only |
| 0088 | Horizontal Scrolling | irrelevant ("immediate" in prose) |
| 008F | Hold-And-Modify Mode | irrelevant |
| 00E4 | Joining Tones | irrelevant (audio) |
| 00F2 | The Audio State Machine | irrelevant (audio) |
| 00F5 | RS232 and MIDI Port | irrelevant (pattern hit on a pin name) |
| 0119 | What is the Blitter? | consulted — names line mode, nothing on the datapath |
| 011F | Shifts and Masks | USED — the immediate-data warning, the B worked result "1<<4", the mechanism sentence |
| 0122 | Area Fill Mode | irrelevant to this release (fill; "texture" in prose) |
| 0128 | Line Mode | USED — octants (Table 6-3), "the A shift value" for START, texture |
| 0129 | Register Summary for Line Mode | USED — the 2× setup, BLTCPT = BLTDPT, BLTCMOD = BLTDMOD = width |
| 012A | Blitter Speed | consulted — line-mode timing, not this release |
| 012D | Blitter Key Points | USED — "Shifts are done on immediate data as soon as it is loaded" (no worked example) |
| 0137 | Interval Timers / One-shot | irrelevant (CIA "start bit") |
| 01A2, 01A4, 01A5 | Serial I/O | irrelevant (UART "start bit") |
| 01AC | hw_examples.i | index — register equates |
| 024E | Blitter Index | index |
| 0293, 029F, 02AB, 02B1, 02C7, 02CA | Zorro / autoconfig | irrelevant ("immediate" in bus prose) |
| 02DE | clearmem.asm | consulted — an AREA listing (BLTDMOD), no line |
| 02DF | simpleline.asm | USED — the manual-order LINE listing (BLTCON0 before BLTADAT) |
| 02E0 | rotatebits.asm | USED — the LINE texture listing (BSH 15, BLTBDAT per blit) |

## F-BLK1 — What the AHRM says about the LINE start bit (SOURCED)

node001A, BLTCON0 LINE DRAW column: bits 15-12 = "START, Starting point
of line (0 thru 15 hex)"; node0128 calls it "the A shift value" (so
node011F's warning covers LINE-mode A); node001E: "BLTADAT is used as an
index register and must be preloaded with 8000"; "The A bit is automatically moved across the
word by the hardware." node0129: "BLTADAT = $8000"; "BLTCON0 bits 15-12
= x1 modulo 15" (sic — 15, the manual's typo for 16; ADR-0036 D4 derived
START = x1 & 15 from simpleline.asm). Neither node says WHEN the shift
of ADAT by START is taken. node012D (key point): "Shifts are done on
immediate data as soon as it is loaded." node011F (warning): "Be sure to
load the blitter immediate data registers only after setting the shift
count in BLTCON0/BLTCON1, as loading the data registers first will lead
to unpredictable results" — with a B-texture example. The two listings
(node02DF simpleline.asm, node02E0 rotatebits.asm) both write BLTCON0
before BLTADAT — consistent with both readings.

## F-BLK2 — What the AHRM says about the D pointer in LINE mode (SOURCED)

node0129: "BLTCMOD = width of the bitplane in bytes; BLTDMOD = width of
the bitplane in bytes"; node001F: "BLTCMOD and BLTDMOD must both be
preloaded with the width (in bytes) of the image"; "BLTCPT = BLTDPT = address of word containing
first pixel". node0020 (BLTxPT): LINE DRAW — BLTAPTL is the accumulator;
nothing about D's stepping. No node describes D's address as an
independent pointer in LINE mode; the setup prescriptions make C and D
identical throughout.

## F-BLK3 — The evidence that decides (ROM program on the model; hardware outcome inferred)

`../R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md` §1–§2
and `tests/host/gate0_hand/baseline_blit_programs_and_pixel_diffs.log`:
the ROM writes BLTADAT before BLTCON0 (offsets `$56FA` then `$5766`) and
never writes BLTDMOD; on the model as ratified the lines start at the
previous blit's START and collapse vertically; with the two corrections
they draw exactly and the ROM completes the hand and enables the
display. The hardware outcome (the hand on a real A500) is not in the
AHRM; it is the ROM's known behaviour in its own machine — the amendment
states this standing explicitly and gives both conventions hardware
triggers.

## F-BLK4 — Source weighting (Family B), stated — REVISED (Gate 2 attempt 1 B-1, C-1)

Revision 1 said "node012D's key point is general and exemplified on B".
**That was a misattribution: node012D carries no example** for that key
point; the worked B example ("1<<4") is node011F's, and it is a BDATA
result, not a texture. Corrected reading: node011F carries the warning,
the B result and the mechanism sentence; node012D carries the general key
point with no example, and its linked listings (simpleline, rotatebits)
load immediate A — and rotatebits immediate B — only after setting the
count, so they do not discriminate; node0128 names START "the A shift
value". The corpus's only word on a program that loads LINE-mode A before
START is "unpredictable results". The amendment contradicts no sentence:
the load-time shift still happens and is superseded at BLTSIZE, as ratified
D3 step 0 already has A's load-time value superseded at use in AREA mode;
node011F's B result stands. The inference that decides the case is an
evidence class outside §4.3.1 — ADR-0036 A1.5, Francesco's ruling.

## F-BLK5 — Scale of the accumulator (SOURCED, no model change) — REVISED (C-6)

node0020 loads the accumulator as "(2Y-X)"; **node001F** loads BLTAMOD /
BLTBMOD as "(4Y-4X) and (4Y)" — Appendix A pairs a 1× accumulator with 2×
modulos, not a consistent Bresenham at any scale; node0128/node0129 give a
consistent 2× setup; the ROM a consistent 1× triple (2dy − dx, 2(dy − dx),
2dy). The model follows the sign and the programmed modulos, so any
consistent triple draws the same line. At 1× the accumulator is odd for
odd dx (7 of the 14 visible lines) and D1's mask drops bit 0 —
decision-neutral (odd + even increments never reaches 0). Two of the
visible lines (#27, #33) contain a zero-term decision, placed by C-BL4's
tie rule.

## Dependency analysis

No new state; two local datapath changes; one convention narrowed, two
added, all under ADR-0036 → an in-place amendment, Gate 2 by
`gate-architecture-review` (Opus), ratification Francesco's; Gates 3–4
main session (Gate 3 on Opus if Gate 2 attempt 2 says so, rule 13).
