# R0426 (Blitter) — Gate 0 research record

**Status:** COMPLETE 2026-09-02 (kickoff written 2026-09-02, the research
the same day). **Protocol:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md`
(Family A completeness; Family B source weighting). **Milestone:** Custom
Chipset — the Blitter is the component after Paula in the order (CIA A →
CIA B → Agnus → Copper → Paula → **Blitter** → Denise), and DS-1 prefetch
(R0425, frozen) was done before it precisely so its bus contention is
modelled against a CPU that fetches where the hardware does.

**Model in force for this step:** the session model (Opus 4.8) — no
project pin exists (`.claude/settings.json` carries a `permissions` block
only). The Gate Model Policy's escalation is decided below (Dependency
analysis) and applies to Gates 2 and 3.

## What the Blitter is (scope researched)

The Amiga blitter: a DMA engine that copies and combines rectangular
bitplane regions (AREA mode) and draws lines (LINE mode). Sourced here,
from the Authorized Technical Ground Truth (AHRM chapter 6, node0118–
node012D; Appendix A register descriptions; Appendix B roster; the
DMACON/INTREQ/Copper nodes; the three shipped listings) — registers,
datapath, cycle sequences, status bits, bus priority and the nasty-off
rule — everything the ADR (Gate 1) and the specification (Gate 3) need,
with each residual silence named as a convention with owner and trigger.

## The sweep (A-i)

Corpus: the full AHRM as decoded at R0414 — **745 nodes** at the session
scratchpad's `ahrm_full/` (the same corpus R0416–R0425 swept; node0000
is the title page, node02E8 the last image). Command, run under A-iv-bis
(`LC_ALL=C /bin/grep -a`, the real grep, byte mode):

```
LC_ALL=C /bin/grep -laiE 'blit|BLT|BBUSY|BZERO|minterm|barrel|bresenham|nasty|ONEDOT' *.html
```

**101 of 745 nodes hit.** The pattern is deliberately wide: `BLT` catches
every register name and every `blt.s` branch mnemonic in the listings
(one false positive, node02E3, dispositioned below rather than filtered
away); `nasty`, `barrel`, `bresenham` and `ONEDOT` catch the concepts the
chapter names by nickname. A-iv-ter (newline-flatten before asserting an
absence) was applied to every absence claimed in the Findings — each
chapter node was flattened with `tr '\n' ' '` and re-searched before the
word "never" was written.

Hit counts below are body-text hits after tag stripping (title hits
excluded — which is why two glossary entries show 0: the word is their
title).

## Disposition of all 101 nodes (A-ii)

USED = read in full, quoted or relied on in a Finding. CONSULTED = read
(in full or at the hit), contributes context or confirms, no Finding
rests on it. Nothing in the sweep was left unread.

| node | title (hits) | disposition |
|------|--------------|-------------|
| node0000 | title page (1) | CONSULTED — table of contents; "6 BLITTER HARDWARE" |
| node0001 | preface, chapter list (2) | CONSULTED — one-line chapter summary |
| node0004 | 1 / The MC68000 and the Amiga Custom Chips (3) | CONSULTED — "Custom bit blitter ... one of 256 different possible ways"; A500 = MC68000 |
| node0005 | 1 / Amiga Memory System (2) | **USED** — F-BL9: "early A500s and A2000s replaced the original Agnus chip (8361) with ... Fat Agnus (8370/8371)"; "the Copper and the blitter in the custom chips steal time from the 680x0" |
| node000A | 1 / About the Examples (2) | CONSULTED — OS ownership table (graphics.library owns the blitter) |
| node0011 | A Register Summary intro (14) | CONSULTED — the appendix's own address-order list; every blitter entry re-read in its own node below |
| node0019 | A / BLTAFWM, BLTALWM (5) | **USED** — F-BL6 |
| node001A | A / BLTCON0, BLTCON1 (12) | **USED** — F-BL2, F-BL3 (the bit maps; the authority in the FCI conflict) |
| node001B | A / BLTCON0L (3) | CONSULTED — ECS register ($05A), out of scope (F-BL12) |
| node001C | A / BLTDDAT (4) | **USED** — F-BL1 ("dummy address and cannot be read by the micro") |
| node001D | A / BLTSIZE, BLTSIZV, BLTSIZH (9) | **USED** — F-BL4; BLTSIZV/BLTSIZH ECS, out of scope |
| node001E | A / BLTxDAT (6) | **USED** — F-BL5, F-BL3 |
| node001F | A / BLTxMOD (8) | **USED** — F-BL5, F-BL3 |
| node0020 | A / BLTxPTH, BLTxPTL (10) | **USED** — F-BL5, F-BL3 ("After the blitter is finished, it will contain the last data address (plus increment and modulo)") |
| node0029 | A / COPCON (3) | **USED** — F-BL9 (CDANG "cleared by power-on reset"; already modelled, R0411) |
| node002A | A / COPINS (4) | **USED** — F-BL9 (BFD bit 15 of the WAIT second word) |
| node002F | A / DMACON, DMACONR (13) | **USED** — F-BL9 (bit map; BLTPRI "disables /BLS pin") |
| node0036 | A / INTENA, INTENAR (2) | **USED** — F-BL9 (bit 6 BLIT, level 3) |
| node0047 | 2 Coprocessor Hardware intro (2) | CONSULTED — chapter map |
| node0048 | 2 / About the Copper (3) | **USED** — F-BL11 (F-CP8's sentence: "the Copper steals memory cycles from either the blitter or the 680x0"; "The Copper, therefore, needs priority over only the 680x0 and the blitter") |
| node0049 | 2 / What is a Copper Instruction? (3) | CONSULTED — pointer to node0052/node005D |
| node004B | 2 / The WAIT Instruction (1) | **USED** — F-BL9 (BFD "Normally, this bit is a 1") |
| node0052 | 2 / Control Register (2) | **USED** — F-BL9 (CDANG range $040–$07E; modelled at R0411) |
| node0058 | 2 / Advanced Topics (1) | CONSULTED — section list |
| node0059 | 2 / The SKIP Instruction (2) | CONSULTED — SKIP's IR2 bit 15 is BFD too; no Finding rests on SKIP+BFD (see F-BL9's note) |
| node005A | 2 / Copper Loops and Branches and Comparison Enable (1) | CONSULTED — "bit 15 is the blitter-finished-disable bit. This bit is not part of the beam counter comparison mask" |
| node005D | 2 / Using the Copper with the Blitter (11) | **USED** — F-BL9 (BFD semantics verbatim) |
| node005F | 2 / Summary of Copper Instructions (1) | CONSULTED — the BFD abbreviation in the summary |
| node0060 | B Register roster (54) | **USED** — F-BL1 (the roster rows and the legend: &, %, ~, *, ER) |
| node0061 | 3 Playfield Hardware intro (1) | CONSULTED — cross-reference to chapter 6 |
| node0069 | 3 / Selecting Horizontal and Vertical Resolution (1) | CONSULTED — interlaced playfields drawn "as one display"; a graphics-use note, no hardware fact |
| node0082 | 3 / Memory Allocation (4) | CONSULTED — "With the original chip set the largest area the blitter can draw in is 1008 by 1024" (agrees with F-BL4's practical limit) |
| node009A | C / New Features of the ECS (1) | CONSULTED — ECS list; out of scope |
| node009B | C / New Memory Limits (1) | CONSULTED — ECS 1 MB chip; out of scope (and the ratified configuration is 512 KB) |
| node009C | C / New Blitter Range (1) | **USED** — F-BL12 (what ECS changed, hence what OCS is NOT) |
| node00A1 | C / ECS Hardware and the Graphics Library (2) | CONSULTED — "big blits (up to 32k x 32k)"; out of scope |
| node00AA | C / Big Blits (20) | **USED** — F-BL12 (BLTSIZV/BLTSIZH/BLTCON0L are ECS; the OCS `BLTSIZE` semantics restated there) |
| node00AB | C / Other ECS Modifications (13) | **USED** — F-BL12 (DOFF is ECS; "Interpretational Differences" pointer) |
| node00AC | C / Interpretational Differences (1) | CONSULTED — CDANG "$DFF03E to $DFF07F" wording in the ECS appendix; the OCS statement is node0052's (already modelled) |
| node00AD | C / ECS Registers (11) | **USED** — F-BL12 (the ECS register list, to exclude by name) |
| node00AF | 4 / What are Sprites? (2) | CONSULTED — cross-reference |
| node0118 | 6 Blitter Hardware — chapter index (12) | **USED** — the 22-node chapter map (A-iv) |
| node0119 | 6 / What is the Blitter? (12) | **USED** — overview; F-BL1 context |
| node011A | 6 / Memory Layout (5) | **USED** — word/bitplane layout premise |
| node011B | 6 / DMA Channels (43) | **USED** — F-BL4, F-BL5 (pointers, modulos, BLTSIZE, disabled channels) |
| node011C | 6 / Function Generator (9) | **USED** — F-BL2 (LF byte = truth table read "from the bottom of the table up") |
| node011D | 6 / Designing the LF Control Byte with Minterms (14) | **USED** — F-BL2 (minterm ↔ bit position; Table 6-1) |
| node011E | 6 / Designing LF Control Byte with Venn Diagrams (17) | **USED** — F-BL2 (Figure 6-3, ASCII, read) |
| node011F | 6 / Shifts and Masks (26) | **USED** — F-BL6 (shifter, masks, carry across rows, the immediate-data warning; Figure 6-4, ASCII, read) |
| node0120 | 6 / Descending Mode (6) | **USED** — F-BL6 (DESC) |
| node0121 | 6 / Copying Arbitrary Regions (3) | **USED** — F-BL6 (shift + mask worked example; no new mechanism) |
| node0122 | 6 / Area Fill Mode (8) | **USED** — F-BL7 (Figures 6-5/6-6/6-7, ASCII, read); the FCI bit-number conflict (resolved in F-BL2) |
| node0123 | 6 / Blitter Done Flag (18) | **USED** — F-BL9 (BBUSY; the Fat Agnus note) |
| node0124 | 6 / Multitasking and the Blitter (18) | **USED** — F-BL9 ("When a blit is in progress, none of the blitter registers should be written") |
| node0125 | 6 / Interrupt Flag (3) | **USED** — F-BL9 |
| node0126 | 6 / Zero Flag (3) | **USED** — F-BL9 |
| node0127 | 6 / Pipeline Register (10) | **USED** — F-BL8 (Table 6-2 verbatim, its four caveats and its warning) |
| node0128 | 6 / Line Mode (18) | **USED** — F-BL3 (Figure 6-8 and Table 6-3, ASCII, read) |
| node0129 | 6 / Register Summary for Line Mode (31) | **USED** — F-BL3 |
| node012A | 6 / Blitter Speed (10) | **USED** — F-BL8 (tick costs per channel) |
| node012B | 6 / Blitter Operations and System DMA (20) | **USED** — F-BL10, F-BL11 (priority, open slots, "every available Chip memory cycle", the nasty-off rule; Figures 6-10/6-11/6-12, ASCII, read; Figure 6-9 linked) |
| node012C | 6 / Blitter Block Diagram (11) | **USED** — F-BL13 (the six bullets; Figure 6-13 linked) |
| node012D | 6 / Blitter Key Points (11) | **USED** — F-BL6, F-BL7 (the order of operations) |
| node015A | 7 / Collision Detection (1) | CONSULTED — the blitter-AND collision method (node0126 already says it) |
| node0165 | 7 / Setting and Clearing Bits (1) | CONSULTED — section list |
| node016C | 7 / Blitter Interrupt (4) | **USED** — F-BL9 (bit 6 BLIT, "level 3 interrupt") |
| node016F | 7 / Figure 7-4: Interrupt Priorities (2) | CONSULTED — BLIT at priority position 7, level 3 (agrees with node0036) |
| node0170 | 7 / DMA Control (15) | **USED** — F-BL9 (Table 7-6: BZERO "Remains 1 if ... always zero"; BLTPRI "full (instead of partial) priority"; TAS note) |
| node0194 | 8 / ADKCON (1) | CONSULTED — "the blitter can be used to encode and decode the MFM"; a software use |
| node01AC | Hard_examples/hw_examples.i (51) | **USED** — the equates the three listings assemble against (BLTCON0 $040 … BLTADAT $074, DMAF_BLTDONE etc.) |
| node01AD | List of Figures (5) | **USED** — A-iv-quater: Figures 6-1 … 6-13 enumerated (13 figures; see the figure list below) |
| node01AE | Glossary index (3) | CONSULTED |
| node01B0 | Glossary / Agnus (1) | CONSULTED — "Contains the blitter, copper, and DMA circuitry" |
| node01BE | Glossary / barrel shifter (1) | CONSULTED — definition |
| node01C3 | Glossary / bitplane animation (1) | CONSULTED — definition |
| node01C5 | Glossary / blitter (0; title) | CONSULTED — definition |
| node0204 | Glossary / minterm (0; title) | CONSULTED — definition |
| node023B | J / Original Agnus Pin Assignment (1) | CONSULTED — pin 14 "BLS* Blitter slowdown I" (the pin BLTPRI disables) |
| node023E | J / Fat Agnus Pin Assignment (2) | **USED** — F-BL9 (pin 19 "BLS* Blitter slowdown I"; pin 17 "INT3* Blitter ready interrupt O") |
| node023F | List of Tables (3) | CONSULTED — Tables 6-1, 6-2, 6-3 named; all three read in their nodes |
| node024B | B Index (20) | CONSULTED — index page (register names) |
| node024E | Blitter Index (13) | CONSULTED — index page; every target is a chapter node above |
| node024F | BLTCON0 Index (1) | CONSULTED — index page |
| node0250 | BLTCON1 Index (2) | CONSULTED — index page |
| node0255 | Clock Index (1) | CONSULTED — index page |
| node025D | Copper Index (1) | CONSULTED — index page |
| node025F | D Index (4) | CONSULTED — index page |
| node0263 | DMA Index (1) | CONSULTED — index page |
| node0264 | DMACON Index (2) | CONSULTED — index page |
| node0267 | Enhanced Chip Set Index (1) | CONSULTED — index page |
| node026B | I,J,K Index (1) | CONSULTED — index page |
| node026D | Interrupt Index (1) | CONSULTED — index page |
| node0272 | L,M,N,O Index (2) | CONSULTED — index page |
| node0276 | Modulo Index (1) | CONSULTED — index page |
| node0277 | NTSC Index (1) | CONSULTED — index page |
| node0279 | PAL Index (1) | CONSULTED — index page |
| node027F | R,S Index (1) | CONSULTED — index page |
| node02DE | Hard_examples/clearmem.asm (34) | **USED** — F-BL4 (a D-only blit, BLTSIZE h/w zero encodings, pointer continuation across chained blits). *Gate 2 attempt 1 (B9): the node carries a footnote the disposition omitted — "Roy Schneider says (in March 2019): I found a bug in the Blitter based memory clear function [...] This must be 'd1'. Othwerwise you overwrite memory." — the `dorest` block's `move.w d0,BLTSIZE(a1)` should write `d1` (the remainder's size). The listing is an oracle for pointer continuation, which holds either way; ADR-0036 D11.1 runs the corrected form and states what the printed form does* |
| node02DF | Hard_examples/simpleline.asm (22) | **USED** — F-BL3 (the executable line setup: `and.w #$000f` on x1, `ror.l #4`, BLTCON0 $0BFA … ; the listing is the authority on "x1 & 15") |
| node02E0 | Hard_examples/rotatebits.asm (20) | **USED** — F-BL3 (BLTCON0 $0BCA, BLTCON1 $F049 = TEXTURE 15, SIGN, SUL, LINE — *Gate 2 attempt 2, C6: this row read bit 3 as "SUD"; $F049's bit 3 is SUL (SUD is bit 4, clear), as the ADR's D4 has it*; a textured line whose texture rotates per pixel) |
| node02E3 | Hard_examples/coldreboot.asm (1) | CONSULTED — false positive: `blt.s` is a 68000 branch mnemonic |

## Completeness statement (A-iii) and page-count survey (A-iv)

- The chapter is **22 nodes** (node0118 index + node0119–node012D), all
  22 read in full. Sizes after tag stripping: 20, 26, 11, 203, 66, 147,
  74, 162, 30, 63, 113, 39, 26, 6, 12, 67, 140, 52, 42, 165, 32, 37
  lines — the two long ones (node011B DMA Channels, node012B System DMA)
  are the two the ADR leans on most.
- The chapter's outbound links (43 targets, from the raw HTML) were
  followed: every target is either a chapter node, an Appendix A/B
  register node, a chapter-2/7 node or a listing — all in the table
  above — or one of the two figure nodes below.
- **Figures (A-iv-quater):** the List of Figures (node01AD) names
  thirteen chapter-6 figures. Eleven are ASCII art *inside* the node
  text and were read as text: 6-1, 6-2 (node011B), 6-3 (node011E), 6-4
  (node011F), 6-5, 6-6, 6-7 (node0122), 6-8 (node0128), 6-10, 6-11, 6-12
  (node012B). **Two are image nodes and both were opened and read**:
  - **Figure 6-9 "DMA Time Slot Allocation" (node02D4)** — the grid
    figure R0414 decoded (`releases/R0414_Grid_Anchor_Corrective/docs/
    evidence/`); re-read here for the open-slot question (F-BL11). Its
    open boxes are labelled "Slots available for Blitter, Copper and
    68000".
  - **Figure 6-13 "Blitter Block Diagram" (node02DD)** — decoded this
    session with the project's own pure-python `gif2png.py` (the GIF is
    byte-identical to R0414's copy), read whole and in four quadrants
    at scale. Its content is F-BL13.
- **RKRM probe (Family A beyond the AHRM):** the ROM Kernel Reference
  Manual: Libraries, chapter 27 "Graphics Primitives / Performing Data
  Move Operations" subtree (node0361–node0369 of that manual) was
  fetched and every node with a blitter mention read: node0369
  "Accessing the Blitter Directly" (69 hits — says the register-level
  material "is covered thoroughly in the Amiga Hardware Reference Manual
  and is not repeated here"; the rest is OwnBlitter/QBlit/bltnode, OS
  API), node0368 "When to Wait for the Blitter" (19 — WaitBlit
  semantics; one hardware-relevant sentence: graphics functions "exit
  right after the final blit is started"), node0366 "Copying Rectangular
  Areas" (50 — BltBitMap; "With the original custom chip set, the
  blitter size limits are 992 x 1024" — a *library* bound, 62 words,
  narrower than the hardware's 64 because BltBitMap reserves the edge
  words for shifting; not a conflict with F-BL4), node0361 (4 — "memory
  that is accessible to the blitter (that is, internal Chip memory)"),
  node0364 (5 — BltPattern mask "does not have to be in Chip RAM": the
  library copies it), node0365 (5). node0362/0363/0367 have no mention.
  **Disposition: all CONSULTED; no hardware fact is sourced from the
  RKRM here.** The RKRM Includes & Autodocs (`hardware/blit.h`,
  `hardware/dmabits.h`) would only restate node01AC's equates.
- **Emu68:** the approved secondary cross-check was **not consulted at
  Gate 0** — no conflict below needed a second opinion that a primary
  node did not settle, and it may be used at Gates 3/4 only as a
  cross-check of behaviour the ADR already sources (standing policy).

## Findings

Quotes are verbatim from the tag-stripped node text; `~X` is written for
the manual's overbar NOT-X.

### F-BL1 — The register set (App B roster, node0060; App A per node)

| reg | addr | codes | function |
|-----|------|-------|----------|
| BLTDDAT | $000 | `& *` ER | "Blitter destination early read" — "This is a dummy address and cannot be read by the micro. The transfer is automatic during blitter operation" (node001C) |
| BLTCON0 | $040 | `~` W | control 0 |
| BLTCON1 | $042 | `~` W | control 1 |
| BLTAFWM / BLTALWM | $044 / $046 | `~` W | first / last word mask, source A |
| BLTCPTH/L | $048/$04A | `+ ~` W | pointer C |
| BLTBPTH/L | $04C/$04E | `+ ~` W | pointer B |
| BLTAPTH/L | $050/$052 | `+ ~` W | pointer A |
| BLTDPTH/L | $054/$056 | `+ ~` W | pointer D |
| BLTSIZE | $058 | `~` W | "start and size" |
| BLTCON0L / BLTSIZV / BLTSIZH | $05A / $05C / $05E | `~` W, A(E) | **ECS — out of scope (F-BL12)** |
| BLTCMOD / BLTBMOD / BLTAMOD / BLTDMOD | $060 / $062 / $064 / $066 | `~` W | modulos |
| BLTCDAT / BLTBDAT / BLTADAT | $070 / $072 / $074 | `% ~` W | source data ("Register used by DMA channel usually, processors sometimes") |

Legend (node0060, verbatim): `&` "Register used by DMA channel only";
`%` "Register used by DMA channel usually, processors sometimes"; `+`
"Address register pair. Must be an even address pointing to chip
memory"; `*` "Address not writable by the Copper"; `~` "Address not
writable by the Copper unless the 'copper danger bit', COPCON is set
true"; `ER` "Early read. This is a DMA data transfer to RAM, from either
the disk or the blitter. RAM timing requires data to be on the bus
earlier than microprocessor read cycles. These transfers are therefore
initiated by Agnus timing, rather than a read address on the destination
address bus". Every blitter register except BLTDDAT is `~` — inside the
$040–$07E CDANG window node0052 defines and R0411 already models
(convention SRC-2's gate in `am_chipset.c`). BLTDDAT is `*`: never
Copper-writable, and per node001C never CPU-readable.

### F-BL2 — BLTCON0 / BLTCON1 in AREA mode (node001A; node011C/011D)

BLTCON0: 15-12 `ASH3-0` "Shift value of A source"; 11 `USEA`, 10 `USEB`,
9 `USEC` ("Mode control bit to use source A" / B / C), 8 `USED` ("Mode
control bit to use destination D");
7-0 `LF7-0` "Logic function minterm select lines". BLTCON1: 15-12
`BSH3-0`; 7 `DOFF` (ECS — F-BL12); 4 `EFE` "Exclusive fill enable"; 3
`IFE` "Inclusive fill enable"; **2 `FCI` "Fill carry input"**; 1 `DESC`
"Descending (decreasing address) control bit"; 0 `LINE` (=0). Bits 11-8,
6, 5 of BLTCON1 are `X` (unused; node011B: "Be sure to write zeros to
all unused bits").

The LF byte is the truth table read "from the bottom of the table up"
(node011C): LF bit *n* is the output for the minterm whose (A,B,C) bits
spell *n* — bit 7 = ABC, bit 6 = AB~C, bit 5 = A~BC, bit 4 = A~B~C, bit 3
= ~ABC, bit 2 = ~AB~C, bit 1 = ~A~BC, bit 0 = ~A~B~C (node011C's table;
node011D's worked example maps ~AC + B to bits 6, 4, 7, 3, 2 = $DC).
Common values (node011D Table 6-1, and node011F): $CA = AB + ~AC (cookie
cut), $C0 = AB, $FC = A + B, $F0 = A, $80 = ABC.

**Conflict resolved (B-ii):** node0122 calls the carry-in "FILL_CARRYIN
or bit 3 in BLTCON1" one sentence after calling inclusive fill "FILL_OR,
or bit 3" — internally inconsistent. The register summary node001A (bit
2 FCI, bit 3 IFE, bit 4 EFE) is the register-level authority and wins;
node01AC's equates are consistent with it. Recorded as an outlier
(B-iv), not resolved by counting.

### F-BL3 — LINE mode (node001A, node0128, node0129, node001D–node0020, the listings)

BLTCON1 bit 0 LINE = 1 changes the meaning of both registers (node001A's
LINE DRAW columns): BLTCON0 15-12 `START3-0` "Starting point of line (0
thru 15 hex)", 11-8 fixed `1 0 1 1` (USEA=1, USEB=0, USEC=1, USED=1),
7-0 LF; BLTCON1 15-12 `TEXTURE3-0`, 11-7 `0`, 6 `SIGN` "Sign flag", 5 `0
(Reserved)` / "Reserved for new mode" — the bit node0128/0129 call
OVFLAG and require cleared —, 4 `SUD` "Sometimes up or down (=AUD*)", 3
`SUL` "Sometimes up or left", 2 `AUL` "Always up or left", 1 `SING`
"Single bit per horizontal line for use with subsequent area fill"
(node0128's ONEDOT), 0 LINE=1. Octant table (identical in node001A and
node0128 Table 6-3), SUD SUL AUL: oct 0 = 1 1 0, 1 = 0 0 1, 2 = 0 1 1,
3 = 1 1 1, 4 = 1 0 1, 5 = 0 1 0, 6 = 0 0 0, 7 = 1 0 0. Figure 6-8
(ASCII, read) draws the eight octants "with x increasing towards the
right and y increasing down": (0) is the eighth just above the +x axis,
(1)–(3) continue anticlockwise through the upper half, (4)–(7) through
the lower half back to just below the +x axis, and the figure's inner
numbers are Table 6-3's values — figure and table agree on all eight.
Reading the three bits against that geometry gives a consistent
decoding on every row (checked for all eight, B-iii — a derivation, not a
count): **SUD = 1 iff the major axis is horizontal** (the "sometimes"
step is then vertical), **AUL = 1 iff the major step is negative** (left,
or up on a y-down screen), **SUL = 1 iff the minor step is negative**.
Octant 0 (major +x, minor −y): 1 1 0; octant 1 (major −y, minor +x): 0 0
1; octant 7 (major +x, minor +y): 1 0 0. The ADR's line stepper (C-BL4)
rests on this decoding.

Register setup (node0129, with dx = max(|Δx|,|Δy|), dy = min): BLTADAT =
$8000; BLTBDAT = texture ($FFFF solid); BLTAFWM = BLTALWM = $FFFF; BLTAMOD
= 4(dy − dx); BLTBMOD = 4dy; BLTCMOD = BLTDMOD = bitplane width in bytes;
BLTAPT = 4dy − 2dx (SIGN = 1 if negative); BLTBPT unused; BLTCPT = BLTDPT
= "word containing the first pixel of the line"; BLTSIZE h = dx + 1, w
= 2 (node0128: "The width must be set to two for all line drawing";
node001D: "in line mode, width must = 2, height = line length" and "The
w field must be set to 02 for all line drawing"). The manual's
own reading of the registers' roles in line mode: BLTAPTL "is used as an
accumulator register and must be preloaded with the starting value of
(2Y-X) where Y/X is the line slope" (node0020 — its "(2Y-X)" is at half
the scale of node0129's 4dy − 2dx and of node001F's slope registers
"(4Y-4X) and (4Y)"; simpleline.asm computes `A ptr = 4 * Y - 2 * X` and
`A mod = 4 * Y - 4 * X`, so the listing and the two chapter nodes agree
and node0020's half-scale form is the recorded outlier, B-iv); BLTAMOD/BLTBMOD "are used as slope
storage registers" (node001F); BLTADAT "is used as an index register and
must be preloaded with 8000" (node001E); "The A bit is automatically
moved across the word by the hardware" (node001A); "The 'B' source is
used for texturing the drawn lines" (node001A). Lines "up to 1024 pixels
long" (node0128).

LF for lines: node001A: the select lines "should be preloaded with 4A
to select the equation D=(AC+ABC)" — the complements are in its own
glosses, "most bits will pass the C field unchanged (not A and C), but
one bit will invert the C field and combine it with texture (A and B and
not C)", i.e. ~AC + AB~C = $4A (the XOR form). node0129's summary (the
overbars are underscore lines in the source, mapped character by
character before quoting): XOR "AB~C + ~AC", otherwise "AB + ~AC" = $CA.
node0128's prose gives "AB + ~A" for the common form — a typo for
node0129's AB + ~AC (B-iv, recorded; node011F's cookie-cut is the same
$CA, and rotatebits.asm writes BLTCON0 $0BCA). simpleline.asm writes
$0BFA (LF $FA = A + ~AC = A + C — with B = $FFFF the same result as $CA).
The listings' values are what the tests will use.

**Conflict resolved (B-ii):** node0128 ("the x coordinate of the first
point (x1) modulo 15") and node0129 ("x1 modulo 15") both say modulo 15;
simpleline.asm takes the low four bits of x1 (`ror.l #4,d0` moves them
to the top of the high word, `swap d0` brings them into bits 15-12, then
`or.w #$BFA,d0`) — x1 modulo **16**. The executable listing outranks the
prose; "modulo 15" is a prose slip. (The listing's OCTANT1–OCTANT8
equates come from `hardware/blit.i`, which is outside the corpus; its
comments give each equate's geometry — e.g. dx ≥ 0, dy ≥ 0, |dx| ≥ |dy|
→ OCTANT1 — which maps onto Table 6-3 unambiguously through the decoding
above; Gate 4 uses Table 6-3's values with the listing's geometry.)

### F-BL4 — BLTSIZE (node001D, node011B, clearmem.asm)

"BIT# 15…6 h9 h8 h7 h6 h5 h4 h3 h2 h1 h0, 5…0 w5 w4 w3 w2 w1 w0.
h=height=vertical lines (10 bits=1024 lines max) w=width =horizontal
pixels (6 bits=64 words=1024 pixels max)". "If a value of zero is stored,
a width count of 64 words is used … The height is stored in the upper
ten bits … with zero representing a height of 1024 rows" (node011B).
"Writing to this register will start the blitter, and should be done
last" (node001D); "Write BLTSIZE last; writing this register starts the
blit" (node012D). "the maximum practical horizontal width 1008 pixels"
(node011B — a shift may need an extra word). clearmem.asm clears memory
in chained 1024×64-word blits with BLTSIZE = 0 and relies on the D
pointer continuing from where the previous blit left it (node0020: the
pointer "will contain the last data address (plus increment and
modulo)") — so pointer continuation across blits is a sourced,
listing-exercised behaviour.

### F-BL5 — Pointers, modulos, disabled channels (node011B, node0020, node001F, node001E, node012D)

"Each of these channels has separate address pointer, modulo and data
registers and an enable bit. Two have shift registers, and one has a
first and last word mask register. All four share a single blit size
register." Pointers: "This pair of registers contains the 18-bit address of blitter
source (x=A,B,C) or destination (x=D) DMA data" (node0020); "The pointer
registers should be written with an address in bytes. Because the
blitter works only on words, the least significant bit of the address is
ignored … On machines with 512 KB of Chip memory, the most significant 13
bits are ignored" (node011B); "As each word is
fetched (or written) for an enabled channel, the address pointer
register is incremented by two … After each row of the blit is
completed, the signed 16-bit modulo value for that DMA channel is added
to the address pointer"; "The modulo values are in bytes … the least
significant bit is ignored. The value is sign-extended to the full width
of the address pointer registers." Disabled channel: "When disabled, no
memory cycles will be executed for that channel and, for a source
channel, the constant value stored in the data register of that channel
will be used for each blitter cycle" (node011B); "Disabling a channel
simply turns off the memory fetches for that channel; all other
operations are still performed" (node011F). "Modulos and pointers are in
bytes; width is in words and height is in pixels" (node012D).

### F-BL6 — Shifts, masks, descending mode (node011F, node0120, node0019, node012D)

"both the A and B DMA channels have a barrel shifter that can shift an
image between 0 and 15 bits … The shift is normally towards the right …
For the first word of the blit, zeros are shifted in; for each subsequent
word of the same blit, the data shifted out from the previous word is
shifted in" — including across rows: "On all other rows the blitter will
shift in the bits that it shifted out of the previous row." Masks: "These
masks are 'anded' with the source data, before any shifts are applied …
The first word of each row is anded with BLTAFWM, and the last word is
'anded' with BLTALWM. If the width of the row is a single word, both
masks are applied simultaneously" (node011F; node0019: "A zero in any bit
overrides data from source A"). Descending: "the address pointers will be
decremented by two (bytes) instead of incremented by two for each word
fetched. In addition, the modulo values will be subtracted rather than
added. Shifts are then towards the left, rather than the right, the first
word mask masks the last word in a row (which is still the first word
fetched), and the last word mask masks the first word in a row"
(node0120). Immediate data: "Shifts are done on immediate data as soon as
it is loaded" (node012D); "The act of loading one of the data registers
'draws' the data through the machine and shifts it" — load BLTxDAT only
after setting the shift (node011F's warning, with its BSHIFT 4-then-2
example). Order of operations: "masking, shifting, logical combination of
sources, area fill, and zero flag setting" (node012D).

*Gate 2 attempt 1 annotation (B2/c3, 2026-09-02) — two node011F passages
this finding omitted, both load-bearing for immediate data.* (1) The
warning's own example, in full: "if the last person left BSHIFT to be
"4", and I load BDATA with "1" and then change BSHIFT to "2", the
resulting BDATA that is used is "1<<4", not "1<<2"." It fixes the COUNT
(the one at the load), not the arithmetic: $0001 rotated right by 4 is
$1000, zero-fill-shifted right is $0000, and the printed "1<<4" is $0010
— none of them. (2) Figure 6-4's alternative for the disabled-A row
mask: "An alternative but more subtle way of accomplishing the same
thing is to use an A shift of five, a first word mask of all ones, and a
last word mask with the rightmost nine bits set to zero. All other
registers remain the same." — ASH 5 / AFWM $FFFF / ALWM $FE00, stated
equivalent to the text's ASH 0 / AFWM $07FF / ALWM $FFF0, with A
preloaded $FFFF and "Disabling a channel simply turns off the memory
fetches for that channel; all other operations are still performed, only
from a constant value stored in the channel's data register." The
arithmetic: with the per-word masks and the old-word chain applied to
the constant (zeros chained in for the blit's first word), word 0 =
($FFFF & $FFFF) ≫ 5 = $07FF, word 1 = low16(($FFFF ≪ 16 | $FFFF & $FE00)
≫ 5) = $FFF0, next row's word 0 = low16(($FE00 ≪ 16 | $FFFF) ≫ 5) = $07FF
— identical to the first form on every row, 23 pixels from pixel 5. A
load-time rotation presented unchanged gives $FFFF at word 0; a load-time
zero-filled shift gives $0600 at word 1; a per-word shift without the
chain gives $07F0 at word 1. **So: the first/last word masks and the
shifter run per word on a DISABLED A channel — a FINDING of this F-BL6,
not the convention the Gate 1 draft carried in C-BL13.** ADR-0036 D3
step 0 records the per-channel consequence (A re-derived per word; B
presented as loaded) and the Family-B adjudication between the two
general statements.

### F-BL7 — Area fill (node0122, node012D, node0019)

"area fills take place after all shifts, masks and logical combination of
sources). Descending mode must be used." IFE "fills between lines, leaving
the lines intact"; EFE "fills between lines, leaving the lines bordering
the right edge of filled regions but deleting the lines bordering the
left edge"; worked words: 00100100-00011000 → IFE 00111100-00011000, EFE
00011100-00001000; with FCI = 1: IFE 11100111-11111111, EFE
11100011-11110111. Mechanism: "The blitter uses the fill carry-in bit as
the starting fill state beginning at the rightmost edge of each line. For
each '1' bit in the source area, the blitter flips the fill state, either
filling or not filling the space with ones. This continues for each line
until the left edge of the blit is reached, at which point the filling
stops." "Area fill only works
correctly in descending mode" (node012D); masks "should be set to all 1s
for fill mode or for line-drawing mode" (node0019). The "source area"
whose 1-bits flip the state is the minterm output (fill is after the
logic), which Figure 6-13 confirms (F-BL13).

### F-BL8 — The pipeline and the cycle sequence (node0127, node012A)

"the operations are spread over two blitter cycles … the first two sets
of sources are fetched before the first destination is written."
Table 6-2 "Typical Blitter Cycle Sequence" (USE code → sequence), verbatim:

```
F  A B C D   A0 B0 C0 -  A1 B1 C1 D0 A2 B2 C2 D1 D2
E  A B C     A0 B0 C0 A1 B1 C1 A2 B2 C2
D  A B   D   A0 B0 -  A1 B1 D0 A2 B2 D1 -  D2
C  A B       A0 B0 -  A1 B1 -  A2 B2
B  A   C D   A0 C0 -  A1 C1 D0 A2 C2 D1 -  D2
A  A   C     A0 C0 A1 C1 A2 C2
9  A     D   A0 -  A1 D0 A2 D1 -  D2
8  A         A0 -  A1 -  A2
7    B C D   B0 C0 -  -  B1 C1 D0 -  B2 C2 D1 -  D2
6    B C     B0 C0 -  B1 C1 -  B2 C2
5    B   D   B0 -  -  B1 D0 -  B2 D1 -  D2
4    B       B0 -  -  B1 -  -  B2
3      C D   C0 -  -  C1 D0 -  C2 D1 -  D2
2      C     C0 -  C1 -  C2
1        D   D0 -  D1 -  D2
0    none    -  -  -  -
```

Its own caveats, four bullets: "No fill." "No competing bus activity."
"Three-word blit." "Typical operation involves fetching all sources twice
before the first destination becomes available. This is due to internal
pipelining. Care must be taken with overlapping source and destination
regions." — and the warning: "This Table is only
meant to be an illustration of the typical order of blitter cycles on
the bus. Bus cycles are dynamically allocated based on blitter operating
mode; competing bus activity … Amiga, Inc. does not guarantee the
accuracy of or future adherence to this chart."

node012A gives the per-word cost as a rule: "The minimum blitter cycle
is four ticks; the maximum is eight ticks. Use of the A register is
always free. Use of the B register always adds two ticks to the blitter
cycle. Use of either C or D is free, but use of both adds another two
ticks … When in line mode, each pixel takes eight ticks." With "The
clock for the blitter is the system clock" (7.16 MHz) and node012B's "A
memory cycle is approximately 280 ns" = one colour clock, a tick is half
a CCK and **one blitter memory cycle is one CCK slot**: the rule reads
2 slots/word base, +1 for B, +1 for C-and-D, line mode 4 slots/pixel.
**Cross-check (B-iii, not a count — a derivation):** the rule's
slots-per-word for every non-zero row is F: 4, E: 3, D: 3, C: 3, B: 3,
A: 2, 9: 2, 8: 2, 7: 4, 6: 3, 5: 3, 4: 3, 3: 3, 2: 2, 1: 2. *(Gate 2
attempt 1, B4c: this list printed "C: 2"; row C is A+B and B always adds
two ticks, so it is 3 — corrected.)* Table 6-2 as printed agrees with
the rule for every word it draws in full; it does NOT draw every row's
last word in full. *(Gate 2 attempt 1, B4a — this sentence originally
claimed "every non-zero row … has exactly the slots-per-word the rule
predicts", an overclaim: regenerating each row's three-word sequence
from the rule and comparing slot by slot, six rows match exactly (F, E,
A, 7, 5, 3), three print the pending destination one slot later than
the first free slot (9, B, D: "- D"), and six print the last word
without its trailing idle slot(s) (C, 8, 6, 4, 2, 1). All nine
departures are B-iv outliers of an "illustration" against node012A's
per-word rule, which governs; ADR-0036 D5 records them as C-BL11 and
C-BL19.)* Row 0 ("- - - -") is a further outlier (B-iv): the rule says 2
slots/word, the drawing shows four dashes for a three-word blit —
recorded, and the rule governs (the row is inert anyway: no channel, no
memory access).

### F-BL9 — Status, enable, interrupt, Copper coupling (node002F, node0170, node0123–0126, node0036, node016C, node005D, node004B, node002A, node0029, node0052, node0005, node023E)

DMACON/DMACONR (node002F): bit 14 `BBUSY` "Blitter busy status bit (read
only)"; 13 `BZERO` "Blitter logic zero status bit (read only)"; 10
`BLTPRI` "Blitter DMA priority (over CPU micro) (also called 'blitter
nasty') (disables /BLS pin, preventing micro from stealing any bus
cycles while blitter DMA is running)"; 6 `BLTEN` "Blitter DMA enable"; 9
`DMAEN` "Enable all DMA below". Table 7-6 (node0170): BZERO "Remains 1
if, during a blitter operation, the blitter output was always zero";
BLTPRI "When this is a 1, the blitter has full (instead of partial)
priority over the 680x0". BBUSY: "This flag is set when a blit is in
progress" (node0123), and the chip-revision note: "Starting with the Fat
Agnus the blitter busy bit has been 'fixed' to be set as soon as you
write to BLTSIZE to start the blit, rather than when the blitter gets its
first DMA cycle." The reference machine is an A500, and node0005 places
Fat Agnus (8370/8371) in "early A500s and A2000s" — so **BBUSY sets at
the BLTSIZE write** in this model (the original-Agnus behaviour is the
recorded outlier, B-iv). BZERO: "only valid after the blitter has
completed its operation" (node0126); zero detect "looks at every bit
generated for the destination" (node012C) "even if those destination
bits are not written due to the D DMA channel being disabled"
(node0126). Interrupt: INTREQ bit 6 `BLIT` "Blitter finished", level 3
(node0036; node016C: "generates a level 3 interrupt"; node0125: "set
whenever a blit finishes"; Fat Agnus pin 17 "INT3* Blitter ready
interrupt O", node023E). Register writes during a blit: "When a blit is
in progress, none of the blitter registers should be written" (node0124)
— "Changing blitter registers while the blitter is operating causes
unpredictable results" (node005D): the manual defines no behaviour, so
the model's behaviour for it is a convention (C-BL6 below).

Copper coupling: WAIT's second word bit 15 is BFD, "Normally, this bit
is a 1 and only the beam counter comparisons control the WAIT. When the
BFD bit is a 0 … The Copper will WAIT until the beam counter comparison
is true and the blitter has finished. The blitter has finished when the
blitter-finished flag is set" (node005D; node004B, node002A). SKIP's
second word also carries bit 15 (node0059), whose SKIP semantics the
manual does not state — C-BL7. CDANG (node0052, node0029): "cleared by
power-on reset"; the $040–$07E gate is R0411's SRC-2, unchanged.

### F-BL10 — Bus priority and the nasty-off rule (node012B, node0170)

"Disk DMA, audio DMA, display DMA, and sprite DMA all have the highest
priority level … The Copper has the next priority … The lowest
priorities are assigned to the blitter and the 68000, in that order."
"If given the chance, the blitter would steal every available Chip
memory cycle. Display, disk, and audio DMA take precedence over the
blitter, so it cannot block them from bus access." BLTPRI = 1: "the
blitter will keep the bus for every available Chip memory cycle. This
could potentially be every cycle (ROM and Fast memory are not typically
Chip memory cycles)." BLTPRI = 0: "the DMA manager will monitor the
68000 cycle requests. If the 68000 is unsatisfied for three consecutive
memory cycles, the blitter will release the bus for one cycle." "The
68000 uses only the even-numbered memory access cycles" (F-6, already
the arbiter's parity rule). TAS: "the indivisible read-modify-write
cycle … will not fit into a DMA memory access slot" (node012B; node0170
"cannot serve their intended purpose").

### F-BL11 — Which slots the blitter may use (node012B, node0048, Figure 6-9)

"Each of these four devices is allocated a group of time slots during
each horizontal scan of the video beam. If a device does not request one
of its allocated time slots, the slot is open for other uses" (node012B)
— the open-slot rule the state file's inherited items name. Figure 6-9
(re-read from the R0414 decode) says the same in its legend: the open
boxes are "Slots available for Blitter, Copper and 68000 *", and the
asterisk it shares with the Disk, Audio, Sprite and Bit-Plane legend
entries reads "* These operations only take slots if the associated
operation is being performed";
the Copper "needs priority over only the 680x0 and the blitter"
(node0048) and, like the 68000, uses even cycles (F-CP11, R0411).
**The blitter is not restricted to the even class:** node012B's
BLTPRI = 1 text says the blitter keeps "every available Chip memory
cycle. This could potentially be every cycle", and the open-slot rule
makes an unrequested fixed slot (odd) available "for other uses". Family
B: the explicit narrative statement outranks the figure label, which
describes the *fixed* allocation of the even boxes and does not say
odd boxes are closed to the blitter when unrequested. So the blitter's
candidate slots are every CCK the fixed channels did not request and the
Copper did not take — odd or even — which is what makes the $35/$37
free slots and the "was the odd slot requested" scalar the blitter
release's business (In-repo items below).

### F-BL12 — What is ECS, and therefore out of scope (node009C, node00AA, node00AB, node00AD, node001B, node001D, node0020)

ECS adds BLTSIZV ($05C, 15-bit height) / BLTSIZH ($05E, 11-bit width,
the start), BLTCON0L ($05A), the DOFF bit (BLTCON1 bit 7) and 5-bit
BLTxPTH (node0020: "high 3 bits, 5 bits if ECS"). Under OCS "blits were
limited to 1008 by 1024 pixels" (node011B) and 18-bit pointers. Roadmap
§12: none of these exist in this model; writes to $05A/$05C/$05E stay
in whatever class the custom-write decode gives an unclaimed offset
today (R0410's unclaimed-offset placeholder), and the ADR says so.

### F-BL13 — Figure 6-13, the datapath (node02DD, decoded and read; node012C's bullets)

Top left: the A source enters "A new"; the first/last word masks are
applied at "first word time" / "last word time" (both when the blit is
one word wide — node012C: "When the blit shrinks to one word wide, both
masks are applied"); "A new" feeds "A old" on the next word; the pair
{A old, A new} is the 32-bit input of the A barrel shifter selecting 16
bits by ASH into "A hold". Top right: the same for B — "B new" → "B
old", {B old, B new} → shifter by BSH → "B hold". "C hold" is the C
data unshifted. Centre right: the minterm generator — the eight minterms
of (A hold, B hold, C hold) each ANDed with its LF select bit and ORed.
Below it: the fill stage — an XOR of the minterm output with a fill
carry chain whose first-word-time input is FCI and whose per-word carry
propagates to the next word ("carry out"), gated by the fill enables.
Bottom: "D hold" to the bus, with the write gated by a control bit
(node012C: "data generated for the destination can be prevented from
being written … by using one of the blitter control bits" — USED). Not
drawn: zero detection over every D bit (node012C's last bullet), and the
line-drawing hardware ("It does not cover the line-drawing hardware").
The figure agrees with node012D's order (masking → shifting → logic →
fill → zero) and with F-BL6's "zeros shifted in for the first word":
"A old" starts at zero for a new blit.

## What the sources do NOT say (A-v) — conventions for the ADR

Each is a documented silence, checked by A-iv-ter flatten before being
called one; each becomes a numbered convention in ADR-0036 with an owner
and a reopening trigger (the standing residual discipline).

- **C-BL1 — Idle ("-") cycles and the bus.** Table 6-2 marks cycles the
  blitter does not access memory in; nothing states whether such a cycle
  is still held against the 68000/Copper. Proposed: an idle cycle
  consumes blitter time but claims no slot (the slot stays open). Outlier
  recorded: "idle cycles are held". Trigger: bus-trace evidence
  (Visual68000/logic-analyser track).
  *Gate 1 annotation (ADR-0036 D5, 2026-09-02): the ADR decides the
  OUTLIER — every blit step, idle included, holds one obtained slot —
  on two statements this record already quotes: node002F, BLTPRI is
  "preventing micro from stealing any bus cycles while blitter DMA is
  running", and node012B, with nasty on the blitter will "keep the bus
  for every available Chip memory cycle. This could potentially be every
  cycle". The proposal above is kept as written for the audit trail; it
  is no longer the convention. The trigger is unchanged.*
- **C-BL2 — The nasty-off counter's clock.** "unsatisfied for three
  consecutive memory cycles" — with the 68000 using "only the
  even-numbered memory access cycles", proposed: count consecutive
  CPU-eligible (even) slots at which a pending CPU access was denied by
  the blitter; at three, the blitter yields the next CPU-eligible slot
  (and only that one; the count restarts). Outlier: count every CCK.
  Trigger: bus-trace evidence or a primary source stating the counter.
- **C-BL3 — Line-mode cycle usage per pixel.** node012A gives 8 ticks =
  4 slots per pixel; no source gives their order or which are memory
  accesses. Proposed: per pixel the sequence C-read, (idle), (idle),
  D-write in Table 6-2's USE=B shape without the A fetch (A is the
  accumulator, not an address), i.e. 4 slots of which 2 access memory;
  ONEDOT/SING suppresses the D write of every pixel after the first on a
  row. Trigger: bus-trace evidence.
- **C-BL4 — The Bresenham step.** The manual gives the register roles
  (accumulator BLTAPT, slopes BLTAMOD/BLTBMOD, SIGN) and the setup, not
  the per-pixel update. Proposed (derived from the setup and verified
  against simpleline/rotatebits at Gate 4 by drawing their lines): each
  pixel steps along the major axis; if SIGN is set (accumulator
  negative) add BLTBMOD (= 4dy) and take no minor step, else add
  BLTAMOD (= 4(dy−dx)) and step along the minor axis; SIGN is recomputed
  from the accumulator's sign; the octant bits (SUD/SUL/AUL) map major/
  minor steps to ±x/±y; the A bit position advances/retreats with the
  x step and wraps into the next/previous word (the C/D pointers moving
  by ±2); the y step adds/subtracts BLTCMOD/BLTDMOD. Trigger: any
  disagreement with the manual's own line listings at Gate 4, or a
  primary source with the update rule.
- **C-BL5 — Texture rotation.** node0129 gives BLTCON1 15-12 = "start
  bit for line texture (0 = last significant bit)", node0128 "the bit
  number at which to start the line texture (zero means the last
  significant bit.)"; rotatebits.asm draws a line whose texture rotates. The
  B data register rotates by one bit per pixel (right, from bit BSH);
  direction and per-pixel granularity are the convention. Trigger: same
  as C-BL4.
  *Gate 1 annotation (ADR-0036 D4, 2026-09-02): the ADR states the same
  rule as an index — pixel k reads bit (BSH − k) mod 16 of the written
  word — derived from rotatebits.asm's stated purpose (node02E0, for
  every bit number d1), and adds a second conventional half: the
  texture bit is replicated across the B word presented to the
  minterm (a rotation of the whole word cannot place the texture bit at
  the pixel position for every START value). Both halves share C-BL4's
  trigger; the second also has its own — a program whose line LF reads
  B away from the pixel position, with a hardware dump.*
- **C-BL6 — Register writes while BBUSY.** "unpredictable results"
  (node005D). Proposed: the write lands in the register at once (the
  model has one copy of each register); no error, no ignore. Trigger: a
  program that depends on it.
- **C-BL7 — SKIP with BFD = 0.** Bit 15 exists in SKIP's IR2 (node0059)
  with no stated semantics. Proposed: BFD affects WAIT only; SKIP
  ignores it. Trigger: a primary source or a program depending on it.
- **C-BL8 — Reset values.** No reset value is given for any blitter
  register. Proposed: 0 (the standing CC-17-style convention for
  undocumented chip-register resets), BBUSY = BZERO = 0 (I-7 continued),
  and the pointers' internal "A old"/"B old" pipeline state = 0.
- **C-BL9 — USE = 0 cost.** Table 6-2 row 0 vs node012A's rule (F-BL8):
  2 slots per word, all idle, BBUSY for the duration, BLIT at the end.
  Trigger: none expected (no program depends on a channel-less blit's
  duration); recorded for completeness.
- **C-BL10 — Reads of the write-only registers by the CPU.** The manual
  gives none. The existing direct-register convention (R0410: an
  unclaimed read returns the placeholder) applies to $040–$074 unchanged;
  BLTDDAT is CC-27's class (below).

*Gate 1 annotation (2026-09-02): ADR-0036 adds C-BL11–C-BL18 for
silences found while writing the decisions (flush timing, the
BLTEN/DMAEN pause, immediate-data shifting, LINE-mode A/B memory
access, the IFE+EFE combination, the LINE w field, disabled-channel
pointers, the first-step instant). One of them, C-BL13, is worth
naming here because F-BL6 is its source: node012D ("Shifts are done on
immediate data as soon as it is loaded") and node011F ("The act of
loading one of the data registers 'draws' the data through the machine
and shifts it") fix WHEN immediate data is shifted; what remains
conventional is the form of that shift (a rotation keeping all sixteen
bits — required by rotatebits.asm, which loads BLTBDAT with BSH = 15 and
needs every raster bit to survive the load), that a load leaves the
"A old"/"B old" pipeline registers alone, and that the per-word masks
apply to the loaded A value at use time. The ADR's D10 table carries
each with its trigger.*

*Gate 2 attempt 1 annotation (2026-09-02): the previous paragraph's
third "conventional" item is withdrawn — the per-word masks on a
disabled A channel are SOURCED (F-BL6's own annotation above: node011F's
"all other operations are still performed" and Figure 6-4's alternative,
which only a per-word re-derivation with the old-word chain reproduces).
C-BL13 is re-cut in ADR-0036 D10: sourced — when (at the load), A
re-derived per word, B presented as loaded; conventional — the load's
form is a rotation, its direction follows DESC as of the write, loads
leave the old-word registers alone, and the two channel rules are not
cross-applied. The Gate 1 model's `blt_val[3]` (presented values written
by the load) becomes the data registers `blt_adat/bdat/cdat` plus the
hold registers `blt_a_hold/b_hold`. The ADR adds C-BL19 (Table 6-2's six
truncated last words, see F-BL8's annotation) and splits C-BL18 by
writer (CPU: next CCK; Copper MOVE: same CCK).*

*Gate 3 annotation (2026-09-03): C-BL18's Copper half as split above was
unreachable — the MOVE's own colour clock is Copper-claimed, and D6 rule
3 forbids the blitter a Copper-claimed slot. Corrected in ADR-0036 D5/D10
(finding F-1): live in the MOVE's CCK, first step at the next open slot.*

## In-repo inherited items — positioned for the ADR

- **The odd free slots $35/$37** (`AM_SLOT_CLASS_SPRITE` comment; R0414):
  under F-BL11 they are simply two more open slots the blitter may use;
  no special case. The refresh slots ($01–$05 and CC-24's unplaced
  fourth) are never open — refresh always requests.
- **The slot-request scalar question** (ADR-0028 C-15's row: "the
  blitter release … needs 'was the odd slot REQUESTED' … and owns the
  request-scalar decision"; `am_chipset.h`'s "NO spr_claimed EXISTS"):
  the blitter's open-slot test needs, for the CCK the machine stands on,
  whether *any* fixed channel took it — disk (`dsk_tick`), audio
  (`aud_tick`), sprites (`spr_tick`), bitplanes (`bpl_claimed`) — and
  whether the Copper did (`cop_claimed`). The ADR decides ONE per-CCK
  scalar recorded by whichever fixed-channel engine actually fetches
  (the single-spelling pattern of `bpl_claimed`/`cop_claimed`), read by
  the blitter's tick, which runs after all of them; adding it must not
  change today's observable behaviour (C-15's condition — the arbiter's
  even-slot test keeps reading `bpl_claimed`/`cop_claimed` exactly as
  now, plus the new blitter predicate).
- **BLTDDAT's ER class (CC-27):** node001C says outright "cannot be read
  by the micro" — a statement DSKDATR's node did not make. So BLTDDAT
  does NOT join CC-27's "CPU reads return the last DMA data" divergence:
  a CPU read of $000 returns the unclaimed-offset placeholder, exactly as
  it does today, and the ADR records that CC-27 stays a single-member
  class with its own trigger unchanged. (The class's second member the
  state file anticipated turns out to have a source sentence the first
  lacked — that is the finding, and CC-27's row is annotated with it.)
- **BFD / I-7:** I-7 (BBUSY = BZERO = 0 while no blitter exists) is
  re-derived: BBUSY becomes live (set at the BLTSIZE write — F-BL9 —
  cleared when the last D write, or the last cycle of a D-less blit,
  completes), BZERO becomes live (set at start, cleared by the first
  non-zero D word — "Remains 1 if … always zero"), and the Copper's WAIT
  gains its real BFD = 0 clause (`cop_condition_met` AND NOT BBUSY when
  IR2 bit 15 = 0). I-7's row closes; BFD's placeholder note in
  `cop_tick` is replaced.
- **CDANG (R0411 SRC-2):** every blitter register is inside the gate
  already modelled; nothing to add except that the gate now protects
  registers that exist.
- **DMACON bits:** `BLTEN` (bit 6) and `BLTPRI` (bit 10) are already
  stored (`AM_CHIPSET_DMACON_MASK` $07FF) and become load-bearing; BBUSY/
  BZERO enter the DMACONR read composition as live status (they remain
  outside the stored mask, as R0409 laid them out).
- **INTREQ bit 6 BLIT:** the R0407 latch model, one more setter (the
  blit-done instant), level 3 via the existing `derive_ipl`.
- **The R0425 prefetch placement** is what the blitter's denials act on:
  the level-1 model places the opcode fetch at the tail on the R0395
  grid, so a blitter-denied CPU cycle now lands on a real fetch position.

## Dependency analysis (Gate Model Policy) — unchanged from the kickoff

Genuinely NEW architecture and chipset state: a new DMA participant with
its own engine (two-stage pipeline, four channels, line mode), ~20
registers, a new per-CCK request scalar shared with every fixed channel,
a third competitor in the arbiter's eligibility test (with a
state-carrying nasty-off counter), the first participant to claim ODD
slots, and live BBUSY/BZERO/BFD semantics touching the Copper. Gate 2
escalates to Opus (`gate-architecture-review`, blind, fresh context) and,
if approved, Gate 3 to Opus (`gate-new-mechanism-implementation`).
**ADR-0036 required; ratified by Francesco before implementation
(Manifest §4.1, §6.3).**

## Scope handed to Gate 1 (the ADR's decision list)

1. The blitter state block in `am_chipset_t` (scalars only — the standing
   no-pointer constraint) and its reset (C-BL8).
2. The register decode for $040–$074 (write class, CDANG-gated for the
   Copper as today), BLTDDAT $000 read (unchanged placeholder), ECS
   offsets excluded (F-BL12).
3. The AREA datapath exactly as F-BL6/F-BL7/F-BL13: mask → shift (32-bit
   {old,new}) → minterm → fill → zero detect → D; DESC mirror rules.
4. The LINE datapath (F-BL3 + C-BL3/4/5).
5. The cycle engine: node012A's slot rule with Table 6-2's order per
   USE code (F-BL8), one memory access per claimed slot, idle cycles per
   C-BL1, BBUSY/BZERO/BLIT instants (F-BL9).
6. The slot model: the per-CCK request scalar (C-15 discharged), the
   blitter's tick placed after `spr_tick`, its claim on any open slot
   (F-BL11, odd or even), the arbiter's third predicate and priority
   order display → Copper → blitter → 68000 (F-BL10), BLTPRI and the
   nasty-off counter (C-BL2), `steal_wait` attribution unchanged
   (per-thief attribution stays deferred).
7. BFD in the Copper's WAIT (F-BL9), SKIP per C-BL7.
8. Test obligations for Gate 4: the manual's three listings executed as
   programs (clearmem's chained full-size blits; simpleline and
   rotatebits' lines compared against a host Bresenham oracle derived
   from C-BL4), Table 6-2's fifteen sequences on a quiet bus, node0122's
   fill words bit-exact, the BBUSY double-`btst` idiom, contention traces
   against the R0425-placed CPU fetches.
