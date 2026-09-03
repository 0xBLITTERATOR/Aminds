# R0428 (Denise sprites) — Gate 0 research record

**Status:** COMPLETE 2026-09-03 (kickoff and research the same day). **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Custom Chipset —
the second release of the Denise phase (R0427 playfield frozen the same
day).

**Model in force for this step:** the session model — no project pin
(`.claude/settings.json` carries a `permissions` block only).

## Scope researched

The video side of the eight sprites on OCS Denise: the horizontal
comparator and the ARM latch (Figure 4-13, node00C8), the two
parallel-to-serial converters and their shift rate, the colour codes
(single and attached), the colour registers 16–31, the fixed
inter-sprite priority and the playfield placements (chapter 7, BPLCON2),
the merge into the playfield pipeline, what is displayed when sprite DMA
stops mid-sprite (node00BE), manual mode's display, clipping by the
display window, and the per-pixel presence R0429 needs.

## Inherited items positioned for this release

- **F-SP11 (R0412)** — the first element (serial output and video
  semantics of sprites, colours 16–31, attach, priority) is this
  release's; collision stays R0429's; the DMA-off bar is this release's.
- **R0412's stored state** — `spr_pos`, `spr_ctl`, `spr_data`,
  `spr_datb`, `spr_armed`, `spr_state`; HSTART derived = (POS & $FF) ≪ 1
  | CTL bit 0 (F-SP3), nine bits at lores-pixel resolution; ATT = CTL
  bit 7 of the odd channel; SRC-3 (CTL bit 3) recorded, not modelled —
  this release must say whether it consumes bit 3 (trigger).
- **R0427's Display Representation** — `den_line`/`den_code` per hires
  period; the merge point is ADR-0037 D3 step 5's output; `den_tick`
  runs after `spr_tick` (ADR-0037 D6 made the order free this release
  and predicted it becomes a constraint here).
- **BPLCON2 bits 5-0** stored by R0427 for this release; node0159's
  "PF2P2-0 are the priority bits for normal (non-dual) playfields".
- **Figures** — 4-11, 4-13, 7-2 opened at R0427 (in the mirror);
  **Figure 6-9 (node02D4)** must be opened here to close R0427's
  deviation row.
- **CC-20/CC-21** (sprite sequencing, field restart) — Agnus-side,
  unchanged.
- **Sprite trace gap** row — unchanged (sprites never contend with the
  CPU).

## Source plan

Family A: full-corpus body-text sweep for SPRxPOS/CTL/DATA/DATB,
sprite, attach, ATT, comparator, priority, PF1P/PF2P, transparent,
COLOR16–31, "vertical bar", manual mode, clipped; per-node dispositions;
figures by link opened. Family B: register summary over narrative;
worked vectors (node00BD/00C4/00C6/02D2) over glosses; recorded outliers
(SRC-3, I-9) stay recorded.

## The sweep (A-i)

Corpus: the 745-node AHRM mirror of R0427 (`ahrm_full/`, flattened
`corpus_flat.txt`). Body-text sweep (tags stripped, entities decoded,
`<title>` included — the R0427 convention), case-insensitive:

```
SPR[0-7x]?(POS|CTL|DATA|DATB|PT)|sprite|attach|ATT\b|comparator|priorit|
PF[12]P|transparent|COLOR(1[6-9]|2[0-9]|3[01])|vertical bar|manual mode|
clipped|arm(ed|s)? the sprite|CLXCON|CLXDAT|collision
```

**156 of 745 nodes** have body hits; every one is dispositioned below.
Nothing was excluded by chapter or relevance. Four nodes cited in the
Findings carry no sweep term and are R0427's inherited sources, read
there and re-read here: node0070 (DIWSTRT $81), node0071 (DIWSTOP —
where the window's 448 and 244 come from), node0072 (the DDF/DIW
arithmetic), node02D4 (Figure 6-9) (*attempt 2 C1; attempt 3 C6* —
node004C is not cited by any finding here and is R0427's only).

**A-iv-quater (figures by link).** Chapter 4's thirteen figures
(node01AD: 4-1 … 4-13) are ASCII inside their nodes except **4-11
(node02D5) and 4-13 (node02D6), both fetched and OPENED at R0427** and
re-read here: 4-11 shows the monkey-and-cage overlap with the legend
"Built-in sprite 'priority' displays one sprite behind the other when
overlapped"; 4-13 is the sprite control circuitry — beam counter
(horizontal position) → comparator against SPRxPOS (horiz.), the
"equal" output ANDed with an ARM S/R latch (S from the SPRxDATA load
decode, R from the SPRxCTL load decode) into the load L of two
parallel-to-serial converters fed from SPRxDATA and SPRxDATB whose
shift-in is grounded, outputs "sprite serial video data — output to
video priority". Chapter 7's 7-2 (node02E2) was opened at R0427
(the two-hands analogy). **Figure 6-9 (node02D4) — OPENED HERE**,
closing R0427's deviation row: the GIF was decoded by a pure-Python LZW
decoder and written as two 1200-pixel PNG halves the session's viewer
accepts (the row's own trigger, "a session with a working viewer opens
it") — the files are `ahrm_full/fig69_0.png` and `ahrm_full/fig69_1.png`
in the session scratchpad, written 2026-09-03 (*Gate 2 attempt 1, O2:
the reviewer found differently named halves dated 2026-09-02 elsewhere
in the scratchpad — an earlier session's, not this act's; the paths are
stated so the account is checkable*). What it shows, read again: the legend's footnote marker is
"‡" ("Slots available for Blitter, Copper and 68000 ‡ … ‡ These
operations only take slots if the associated operation is being
performed. Note: Copper Data Move instruction require 4 slots. Copper
Data Wait instruction require 6 slots."); the sprite DMA time spans the
eight numbered pairs 0–7 between the audio slots and the −2 fetch
block; the hardware fetch stop at $D8; and **a text box never
dispositioned before (F-DS11): "Five clocks must occur before the data
fetched for a particular position can appear on-screen. For example,
if data fetch start is $38, data will not be available for display
until clock number $45. It is available at $45 because display
processing does not begin until all of the bit-planes for a particular
pixel have been fetched."** with the arrow "Data fetch completed for
cycle $38" drawn at $40.

## Disposition of all 156 nodes (A-ii)

| node | title (body hits) | disposition |
|------|-------------------|-------------|
| node0000 | Amiga® Hardware Reference Manual: Contents (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0001 | Amiga® Hardware Reference Manual: Preface (4) | CONSULTED — preface |
| node0004 | 1 / Components of the Amiga / The MC68000 and the Amiga Custom Chips (18) | **USED** — F-DS1 (eight 16-pixel sprites, 15 colours when paired) |
| node0005 | 1 / Components of the Amiga / Amiga Memory System (2) | CONSULTED — memory |
| node0006 | 1 / Components of the Amiga / Peripherals (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node000A | 1 Introduction / About the Examples (2) | CONSULTED — about the examples |
| node000B | 1 Introduction / General Development Guidelines (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0011 | Amiga® Hardware Reference Manual:A Register Summary Alphabetical Order (9) | CONSULTED — Appendix A index |
| node0022 | A Register Summary / BPLCON0, BPLCON1, BPLCON2, BPLCON3 (16) | **USED** — F-DS6 (BPLCON2 PF2P/PF1P bit map) |
| node0025 | A Register Summary / CLXCON (29) | **USED** — F-DS10 (CLXCON — R0429 facts recorded) |
| node0026 | A Register Summary / CLXDAT (25) | **USED** — F-DS10 (CLXDAT — R0429) |
| node002A | A Register Summary / COPINS (3) | CONSULTED — COPINS (false positive: "priority") |
| node002F | A Register Summary / DMACON, DMACONR (2) | CONSULTED — DMACON SPREN (R0412) |
| node003F | A Register Summary / SPRxCTL, SPRxPOS (18) | **USED** — F-DS4 (SPRxPOS/CTL bit map; "writing this address disables sprite horizontal comparator circuit") |
| node0040 | A Register Summary / SPRxDATA, SPRxDATB (13) | **USED** — F-DS1/F-DS3 (buffers dumped into shift registers at the horizontal comparison, MSB first; DATA arms, CTL disarms; loadable by either processor) |
| node0041 | A Register Summary / SPRxPTH, SPRxPTL (7) | CONSULTED — pointers (R0412) |
| node0047 | Amiga® Hardware Reference Manual: 2 Coprocessor Hardware (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0048 | 2 Coprocessor Hardware / About the Copper (4) | CONSULTED — Copper overview |
| node0053 | 2 Coprocessor Hardware / Putting Together a Copper Instruction List (15) | **USED** — F-DS5 (COLOR17–19 changed between two uses of a sprite channel) |
| node0060 | Amiga® Hardware Reference Manual: B Register Summary Address Order (119) | **USED** — F-DS1 (chip columns: SPRxPOS 140 W A D, SPRxCTL 142 W A D(E), SPRxDATA/B 144/146 W D) |
| node0061 | Amiga® Hardware Reference Manual: 3 Playfield Hardware (3) | CONSULTED — chapter 3 intro |
| node0063 | 3 / About Amiga Playfields / How Amiga's Video Display is Produced (2) | CONSULTED — colour indirection |
| node0067 | 3 / / Bitplanes and Color / The Color Table (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node006B | 3 / / Allocating Memory for Bitplanes / NTSC Example of Bitplane Size (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node006F | 3 / Forming Basic Playfield / Defining the Size of the Display Window (1) | **USED** — F-DS7 (sprites are clipped by the display window: "affects the entire display area, including the border and the sprites"; "You cannot display objects outside of the defined display window") and F-DS4 (the shared (0,0) axis with $81 as the first horizontal position) — *attempt 2 C1 corrected an "off-topic" disposition that contradicted the findings citing it* |
| node0078 | 3 Playfield Hardware / Forming a Dual-playfield Display (3) | CONSULTED — dual playfield (R0427) |
| node007A | 3 / Dual-playfield Display / Color Registers in Dual-Playfield Mode (6) | CONSULTED — dual playfield colours (R0427) |
| node007B | 3 / Dual-playfield Display / Dual-Playfield Priority and Control (12) | **USED** — F-DS6 (PF2PRI; "You can also control the relative priority of playfields and sprites") |
| node007D | 3 / Forming a Dual-playfield Display / Dual Playfield Summary (3) | CONSULTED — dual playfield summary |
| node0082 | 3 / / When Picture is Larger than Display Window / Memory Allocation (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0085 | 3 / Bitplanes and Windows of All Sizes / Maximum Display Window Size (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0088 | 3 / Moving (Scrolling) Playfields / Horizontal Scrolling (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0089 | 3 / / Horiz. Scrolling / Specifying Data Fetch in Horizontal Scrolling (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node008E | 3 / Advanced Topics / Interactions Among Playfields and Other Objects (4) | CONSULTED — pointer to chapter 7 |
| node0092 | 3 Playfield Hardware / Summary of Playfield Registers (5) | **USED** — F-DS6 (BPLCON2 "Bits 0-5 Playfield sprite priority") |
| node0095 | 3 / Color Selection Registers / Color Selection in Low Resolution Mode (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0096 | 3 / Color Selection / Color Selection in High Resolution Mode (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node009F | C / New Features of the Enhanced Chip Set / New Genlock Capabilities (3) | CONSULTED — ECS genlock |
| node00A1 | C Enhanced Chip Set / ECS Hardware and the Graphics Library (4) | CONSULTED — ECS overview |
| node00A3 | C / ECS Hardware and the Graphics Library / SuperHires Mode (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node00A4 | C / ECS Graphics Library / SuperHires Mode and Denise Color Registers (6) | CONSULTED — ECS SuperHires sprite colours (excluded) |
| node00A5 | C / ECS Hardware Graphics Library / SuperHires 70ns Sprite Positioning (14) | **USED** — F-DS4/F-DS12 (SH0 = "140 ns increment" — HSTART in lores pixels; SHSH bits are ECS-only, excluded) |
| node00A7 | C / ECS Hardware and the Graphics Library / New BEAMCON0 Register (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node00A9 | C / ECS Hardware and the Graphics Library / Genlock Extensions (2) | CONSULTED — ECS genlock |
| node00AD | C Enhanced Chip Set / ECS Registers (3) | CONSULTED — ECS register map |
| node00AE | Amiga® Hardware Reference Manual: 4 Sprite Hardware (21) | CONSULTED — chapter 4 intro |
| node00AF | 4 Sprite Hardware / What are Sprites? (13) | **USED** — F-DS1 (16 pixels wide, three colours + transparent) |
| node00B0 | 4 Sprite Hardware / Forming a Sprite (9) | CONSULTED — forming a sprite |
| node00B1 | 4 / Forming a Sprite / Screen Position (8) | **USED** — F-DS4 (position defined "as though the display modes were low resolution and non-interlaced"; Figure 4-1) |
| node00B2 | 4 / / Screen Position / Horizontal Position (13) | **USED** — F-DS4 (X 0–447; "window with horizontal positions from pixel 64 to pixel 383"; "add its left offset … 94 + 64 = 158"; X is the leftmost pixel even if transparent) |
| node00B3 | 4 / / Screen Position / Vertical Position (3) | **USED** — F-DS4 (Y 0–262; window lines 44–243; add 44) |
| node00B4 | 4 / / Screen Position / Clipped Sprites (6) | **USED** — F-DS7 (clipped by the display window; 64/44 "normal") |
| node00B5 | 4 / Forming a Sprite / Size of Sprites (7) | **USED** — F-DS9 (sprite pixel = 1/320 width, independent of playfield resolution) |
| node00B6 | 4 / Forming a Sprite / Shape of Sprites (11) | CONSULTED — shape |
| node00B7 | 4 / Forming a Sprite / Sprite Color (38) | **USED** — F-DS5 (Figure 4-5/4-6: colour registers 16–31 by pair; the first of each four is transparent; the 00 pixel "shows the color of any other sprite or playfield that has lower video priority") |
| node00B8 | 4 / Forming a Sprite / Designing a Sprite (4) | CONSULTED — design grid |
| node00B9 | 4 / Forming a Sprite / Building the Data Structure (26) | **USED** — F-DS5 (Table 4-1: N+2 low word, N+3 high word) |
| node00BA | 4 / / Building the Data Structure / Sprite Control Word 1 : SPRxPOS (4) | CONSULTED — POS (R0412) |
| node00BB | 4 / / Building the Data Structure / Sprite Control Word 2 : SPRxCTL (9) | **USED** — F-DS5 (CTL bit 7 attachment; reserved 6-3 — SRC-3) |
| node00BC | 4 / / Building the Data Structure / Sprite Color Descriptor Words (17) | **USED** — F-DS5 (high word = leftmost digit, low word = rightmost; Table 4-2) |
| node00BD | 4 / / Building the Data Structure / End-of-data Words (9) | **USED** — F-DS5 (the spaceship data $0990,$07E0 …) |
| node00BE | 4 Sprite Hardware / Displaying a Sprite (19) | **USED** — F-DS8 (sprite DMA off mid-sprite: "the system will continue to display the line of sprite data that was most recently fetched. This causes a vertical bar") |
| node00BF | 4 / Displaying Sprite / Selecting DMA Channel and Setting Pointers (28) | CONSULTED — pointers (R0412) |
| node00C0 | 4 / Displaying a Sprite / Resetting the Address Pointers (5) | CONSULTED — pointer reset |
| node00C1 | 4 Sprite Hardware / Moving a Sprite (12) | CONSULTED — moving (glitch warning) |
| node00C2 | 4 Sprite Hardware / Creating Additional Sprites (27) | **USED** — F-DS5 (Table 4-3 colour registers per pair; null sprite requirement) |
| node00C3 | 4 / Creating Additional Sprites / Sprite Priority (18) | **USED** — F-DS6 (fixed priority, Figure 4-8) |
| node00C4 | 4 Sprite Hardware / Reusing Sprite DMA Channels (30) | **USED** — F-DS5 (reuse; the second usage $8080,$8D00; COLOR17–19 values) |
| node00C5 | 4 Sprite Hardware / Overlapped Sprites (26) | **USED** — F-DS6 (overlapped sprites; Figure 4-11 opened at R0427) |
| node00C6 | 4 Sprite Hardware / Attached Sprites (75) | **USED** — F-DS5 (attached sprites: odd sprite = high bits; Table 4-4/4-5; not kept together → even from 17–19, odd from 20, 24, 28) |
| node00C7 | 4 Sprite Hardware / Manual Mode (22) | **USED** — F-DS8 (manual mode: DATB then DATA; "displayed on every line … a vertical bar"; CTL disarms; POS moves "at any time") |
| node00C8 | 4 Sprite Hardware / Sprite Hardware Details (79) | **USED** — F-DS2/F-DS3/F-DS13/F-DS14 (the circuitry: converters shift once per lores pixel, MSB first, until 16 bits; comparator enabled by the DATA write, disabled by CTL; "As long as the comparator remains enabled, the current contents of the sprite data register will be output at the selected horizontal position on a video line"; fetch during horizontal blanking arms the comparators) |
| node00C9 | 4 Sprite Hardware / Summary of Sprite Registers (4) | CONSULTED — register summary index |
| node00CA | 4 / Summary of Sprite Registers / Pointers (3) | CONSULTED — pointers |
| node00CB | 4 / / Pointers / SPR0PTH and SPR0PTL (18) | CONSULTED — pointer names |
| node00CC | 4 / Summary of Sprite Registers / Control Registers (3) | CONSULTED — control registers index |
| node00CD | 4 / / Control Registers / SPR0POS (8) | **USED** — F-DS4 (POS: "The most significant bit of the first data word will be placed in this position"; placement resolution 320 × 200/256, independent of bitplane resolution) |
| node00CE | 4 / / Control Registers / SPR0CTL (31) | **USED** — F-DS5 (CTL: ATT valid for odd sprites; "they will assume this larger color set only when their edges overlay one another") |
| node00CF | 4 / Summary of Sprite Registers / Data Registers (27) | **USED** — F-DS1 (DATA/DATB "holding registers for the data obtained by DMA cycles") |
| node00D0 | 4 Sprite Hardware / Summary of Sprite Color Registers (17) | **USED** — F-DS5 (Tables 4-6/4-7) |
| node00D1 | 4 / Color Registers / Interactions Among Sprites and Other Objects (9) | CONSULTED — pointer to chapter 7 |
| node00D7 | 5 / Introducing Sound Generation / The Amiga Sound Hardware (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node00E7 | 5 / Producing Complex Sounds / Modulating Sound (19) | CONSULTED — audio modulation (false positive: "attach") |
| node00F2 | 5 Audio Hardware / The Audio State Machine (11) | CONSULTED — audio state machine (false positive) |
| node0109 | E / Explanation of I/O Connectors / Game Controller Interface Spec (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node011D | 6 / Function Generator / Designing the LF Control Byte with Minterms (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node0126 | 6 Blitter Hardware / Zero Flag (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node012B | 6 Blitter Hardware / Blitter Operations and System DMA (15) | **USED** — F-DS14 (sprite DMA slots precede the display; "some sprites are unusable" under wide displays) |
| node0154 | Amiga® Hardware Reference Manual: 7 System Control Hardware (5) | CONSULTED — chapter 7 intro |
| node0155 | 7 System Control Hardware / Video Priorities (9) | **USED** — F-DS6 |
| node0156 | 7 / Video Priorities / Fixed Sprite Priorities (11) | **USED** — F-DS6 (fixed sprite priorities, Figure 7-1) |
| node0157 | 7 / Video Priorities / How Sprites are Grouped (11) | **USED** — F-DS6 (four groups of two) |
| node0158 | 7 / Video Priorities / Understanding Video Priorities (20) | **USED** — F-DS6 (five placements; Figure 7-2 opened at R0427) |
| node0159 | 7 / Video Priorities / Setting the Priority Control Register (49) | **USED** — F-DS6 (Table 7-1/7-2; the PF2PRI = 1 / PF2P 010 / PF1P 000 worked example and its resolution "PF1 SP01 SP23 PF2 SP45 SP67 … playfield 2 is in front of playfield 1 … where playfield 2 is not blocked by sprites 0 through 3"; "PF2P2 - PF2P0, bits 5-3, are the priority bits for normal (non-dual) playfields"; Figure 7-3) |
| node015A | 7 System Control Hardware / Collision Detection (14) | **USED** — F-DS10 (R0429) |
| node015B | 7 / Collision Detection / How Collisions are Determined (6) | **USED** — F-DS6/F-DS10 ("the color of the highest priority object is displayed") |
| node015C | 7 / Collision Detection / How To Interpret the Collision Data (35) | **USED** — F-DS10 (CLXDAT bits; odd sprites only if enabled) |
| node015D | 7 / Collision Detection / How Collision Detection is Controlled (38) | **USED** — F-DS10 (CLXCON ENSPx) |
| node0165 | 7 / Interrupts / Setting and Clearing Bits (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node016B | 7 / / Setting and Clearing Bits / Audio Interrupts (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node016F | 7 / / Setting and Clearing Bits / Figure 7-4: Interrupt Priorities (3) | CONSULTED — interrupt priorities (false positive) |
| node0170 | 7 System Control Hardware / DMA Control (5) | CONSULTED — DMACON (SPREN, R0412) |
| node0192 | 8 / / Disk Subsystem Timing / DSKLEN - Length, Direction, DMA Enable (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node01AB | H External Disk Connector Interface / Device I.D. (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node01AC | Hard_examples/hw_examples.i (125) | **USED** — hw_examples.i (symbols for the listings) |
| node01AD | Amiga® Hardware Reference Manual: List of Figures (18) | **USED** — list of figures (4-1 … 4-13, 7-1 … 7-3) |
| node01AE | Amiga® Hardware Reference Manual: Glossary (6) | CONSULTED — glossary entry (definition only) |
| node01BA | Glossary / attach mode (3) | CONSULTED — glossary entry (definition only) |
| node01BC | Glossary / automatic mode (3) | CONSULTED — glossary entry (definition only) |
| node01CD | Glossary / clipping (1) | CONSULTED — glossary entry (definition only) |
| node01CF | Glossary / collision (2) | CONSULTED — glossary entry (definition only) |
| node01D0 | Glossary / color descriptor words (1) | CONSULTED — glossary entry (definition only) |
| node01DF | Glossary / Denise (1) | CONSULTED — glossary entry (definition only) |
| node01FF | Glossary / manual mode (3) | CONSULTED — glossary entry (definition only) |
| node0211 | Glossary / parallel port (1) | CONSULTED — glossary entry (definition only) |
| node0227 | Glossary / serial port (1) | CONSULTED — glossary entry (definition only) |
| node022A | Glossary / slave (1) | CONSULTED — glossary entry (definition only) |
| node022C | Glossary / sprite (2) | CONSULTED — glossary entry (definition only) |
| node022F | Glossary / termination (1) | CONSULTED — glossary entry (definition only) |
| node0232 | Glossary / transparent (1) | CONSULTED — glossary entry (definition only) |
| node0235 | Glossary / video priority (4) | CONSULTED — glossary entry (definition only) |
| node023F | Amiga® Hardware Reference Manual: List of Tables (16) | CONSULTED — index page or pin list |
| node0245 | A Index (3) | CONSULTED — index page or pin list |
| node024A | Audio Index (1) | CONSULTED — index page or pin list |
| node024B | B Index (1) | CONSULTED — index page or pin list |
| node024E | Blitter Index (1) | CONSULTED — index page or pin list |
| node0252 | BPLCON2 Index (1) | CONSULTED — index page or pin list |
| node0253 | C Index (5) | CONSULTED — index page or pin list |
| node0256 | Collision Index (2) | CONSULTED — index page or pin list |
| node0257 | Color Index (3) | CONSULTED — index page or pin list |
| node0258 | Color registers Index (1) | CONSULTED — index page or pin list |
| node025D | Copper Index (1) | CONSULTED — index page or pin list |
| node025F | D Index (1) | CONSULTED — index page or pin list |
| node0263 | DMA Index (1) | CONSULTED — index page or pin list |
| node0265 | Dual Playfield Index (1) | CONSULTED — index page or pin list |
| node0266 | E,F,G,H Index (1) | CONSULTED — index page or pin list |
| node026D | Interrupt Index (1) | CONSULTED — index page or pin list |
| node0272 | L,M,N,O Index (3) | CONSULTED — index page or pin list |
| node0277 | NTSC Index (1) | CONSULTED — index page or pin list |
| node0278 | P Index (4) | CONSULTED — index page or pin list |
| node0279 | PAL Index (1) | CONSULTED — index page or pin list |
| node027B | Playfields Index (2) | CONSULTED — index page or pin list |
| node027E | Priority Index (5) | CONSULTED — index page or pin list |
| node027F | R,S Index (11) | CONSULTED — index page or pin list |
| node0284 | Sprites Index (10) | CONSULTED — index page or pin list |
| node0288 | Video Index (1) | CONSULTED — index page or pin list |
| node0299 | K / / Changes from the A2000 Bus / DMA Latency and Overlap (1) | CONSULTED — index page or pin list |
| node029F | K / / Signal Description / System Control Signals (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node02A0 | K / / Signal Description / Slot Control Signals (3) | CONSULTED — Zorro (false positive) |
| node02A6 | K / / Basic Zorro III Bus Cycles / Simple Bus Cycle Operation (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node02AB | K / Zorro III Bus Architecture / Quick Bus Arbitration (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node02B1 | K / Signal Description / System Control Signals (1) | CONSULTED — off-topic hit (read at the hit; no sprite-video fact) |
| node02B2 | K / Signal Description / Slot Control Signals (2) | CONSULTED — Zorro (false positive) |
| node02C8 | K / AUTOCONFIG(TM) / Register Bit Assignments (2) | CONSULTED — AUTOCONFIG (false positive) |
| node02D2 | Hard_examples/sprite_display.asm (50) | **USED** — F-DS5/F-DS6/F-DS7 (sprite_display.asm: BPLCON2 $0024, DIW $2C81/$F4C1, COLOR17–19, the spaceship at V = 65 H = 128 = $6D60,$7200, DMACON $83A0, the null sprite) — Gate 4 oracle |
| node02D3 | Hard_examples/sprite_move.asm (8) | **USED** — F-DS4 (sprite_move.asm: HSTART written as a byte at $25001, VSTOP = VSTART + 6, bounce between 64 and 64+151·… — a moving-sprite oracle) |

## Findings

### F-DS1 — Roster and chip columns (node0060, node003F, node0040, node00CF, node00AF)

SPRxPOS `140 W A D`, SPRxCTL `142 W A D(E)`, SPRxDATA `144 W D`,
SPRxDATB `146 W D` (× 8, +8 per channel). DATA/DATB "buffer the sprite
image data. They are usually loaded by the sprite DMA channel but may
be loaded by either processor at any time. When a horizontal comparison
occurs, the buffers are dumped into shift registers and serially
outputted to the display, MSB first on the left. NOTE: Writing to the A
buffer enables (arms) the sprite. Writing to the SPRxCTL register
disables the sprite. If enabled, data in the A and B buffers will be
outputted whenever the beam counter equals the sprite horizontal
position value in the SPRxPOS register" (node0040). node00CF: "the
holding registers for the data obtained by DMA cycles". R0412 already
stores all four per channel plus `spr_armed` (set by the DATA write,
cleared by the CTL write) — this release consumes them.

### F-DS2 — The circuit (Figure 4-13, node00C8)

Per channel: a comparator of the beam's horizontal position against
SPRxPOS's horizontal value; an ARM latch set by the DATA load and reset
by the CTL load; their AND loads two parallel-to-serial converters from
DATA and DATB, whose shift-in is ground (zeros after the sixteenth bit);
the converters' outputs go "to video priority". The figure's second
"ARM" label near the DATB load decode is read against three text
statements (node0040, node00C7, node00C8: the DATA write arms) — Family
B: the register summary and two narrative statements over a figure
label.

### F-DS3 — Serialization (node00C8)

"Each of the 16 bits of the sprite data bit pattern is individually
sent to the color select circuitry at the time that the pixel
associated with that bit is being displayed on-screen. Immediately
after the data is transferred from the sprite data registers, each
parallel-to-serial converter begins shifting the bits out of the
converter, most significant (leftmost) bit first. The shift occurs once
during each low resolution pixel time and continues until all 16 bits
have been transferred to the display circuitry. The shifting and data
output does not begin again until the next time this converter is
loaded from the data registers." And: "As long as the comparator
remains enabled, the current contents of the sprite data register will
be output at the selected horizontal position on a video line." So: a
sprite pixel is one LORES pixel (two hires periods) whatever the
playfield's resolution (F-DS9); the converters reload at every line's
comparison while armed; after 16 pixels they emit zeros (transparent).

### F-DS4 — Horizontal position: nine bits of lores pixels, and the coordinate relation (node003F, node00A5, node00CD, node00B1, node00B2, node00B4, node0070, node02D2)

HSTART = SH8-SH1 (POS bits 7-0) with SH0 (CTL bit 0): node00A5's ECS
table calls SH0 the "140 ns increment" — one lores pixel — so HSTART is
a nine-bit LORES-PIXEL position (F-SP3), range "from 0 to 447"
(node00B2). "The most significant bit of the first data word will be
placed in this position on the screen" (node00CD); "The X position
represents the location of the very first (leftmost) pixel in the full
16-bit wide sprite … even if the leftmost pixels are specified as
transparent" (node00B2). Sprite positions are "always defined as though
the display modes were low resolution and non-interlaced" (node00B1).
**The relation to the display window's coordinates is derived from two
worked statements:** chapter 4's example window runs "from pixel 64 to
pixel 383" horizontally and "from line 44 to line 243" vertically
(node00B2/node00B3 — 320 × 200), and the same window is written as
DIWSTRT $2C81 / DIWSTOP $F4C1 by sprite_display.asm (node02D2) and by
chapter 3 (node0070/0071: HSTART $81 = 129, VSTART $2C = 44). Vertically
the origins coincide (44 = 44). Horizontally chapter 4 says the window's
left edge is "pixel 64" while the register holds $81 = 129.

*Gate 2 attempt 2, B1 — RE-ADJUDICATED. The first version of this
finding derived "p = h + 65" from those two numbers. The corpus decides
for offset 0, on four strands the first version did not weigh:* (1)
node00B1 (this record's own F-DS4 source) and node006F (chapter 3)
declare ONE coordinate system — "Position (0,0), where X = 0 and Y = 0,
is the upper left-hand corner of the display" / "the coordinates begin
at (0,0) in the upper left-hand corner of the screen, the first
horizontal position normally used is $81" — the same drawing (Figures
4-1 and 3-9), the same "low resolution, non-interlaced" unit; in that
one system the window's edge is 129. (2) The vertical case shows chapter
4's offsets are raw register values where they can be checked (44 = $2C);
horizontally 64 is 129 halved, and node02D2's own comment on `MOVE.W
#$2C81,DIWSTRT` says so: "Horizontal start * 2 in low byte" — chapter
4's WINDOW OFFSET "64" is the window register's value halved. *(Attempt
3 C1 corrected this record's first explanation, "the POS byte SH8-1":
chapter 4's sprite X values are HSTART itself — the spaceship's POS
byte $60 = 96 encodes HSTART 192, which is exactly the chapter's X =
128 + 64 — so the chapter's error is adding a HALVED window offset to
an UNHALVED sprite axis, which leaves its "H = 128" 65 short of the
truth, not a halved sprite coordinate.)* (3) node02D3 (sprite_move.asm) bounces the ship "whenever it
reaches an edge" over POS bytes 64…215 = HSTART 128…430 (16 wide:
128–143 … 430–445) against the 129…448 window: under offset 0 it touches
the left edge (one pixel clipped) and stops three pixels short of the
right; under +65 it would sit 64 pixels inside on the left and run off
the 455-position line for the last part of every sweep. (4) Under offset
0 chapter 4's X = 0 is the beam counter's 0 (node00B1); under +65 it sat
in horizontal blanking. The first version's discriminator ("a sprite at
X = 64 would be inside blanking under offset 0") assumed the chapter's
64 was on the true axis — the point in dispute. **So: HSTART h displays
from lores position h; chapter 4's "add 64" / "H = 128" prose is a
RECORDED OUTLIER (a halved window offset applied to the true sprite
axis); C-DS1 keeps only the ±1 pipeline residual the corpus cannot
settle, with the same hardware trigger.**

### F-DS5 — Colour codes, registers, attachment (node00BC, node00B9, node00C8, node00B7, node00C2, node00D0, node00C6, node00CE, node00BB, node00C4, node0053)

Two data words per line: "The bits in the high order color descriptor
word contribute the leftmost digit of the binary color selector number
for each pixel; the low order word contributes the rightmost digit"
(node00BC); Table 4-1 puts the LOW word first in memory (N+2) and the
high word second (N+3); node00C8: "The first word is stored in SPRxDATA
and the second word in SPRxDATB" — so **DATA = low word = code bit 0,
DATB = high word = code bit 1**. Code 00 is transparent ("never refers
to a color except background", node00BC); a pair of sprites shares four
registers, the first of which "is ignored by sprites" (node00B7): sprites
0/1 → COLOR17–19, 2/3 → 21–23, 4/5 → 25–27, 6/7 → 29–31 (Tables 4-3,
4-6). **Attached** (ATT = CTL bit 7 of the ODD sprite, node00BB/node00CE):
"Each sprite in the attached pair contributes two bits … The highest
numbered sprite (number 1, in this example) contributes the highest
order bits" (node00C6); the four-bit code selects COLOR16 + code, 0
transparent (Tables 4-5, 4-7). What happens when an attached pair does
not overlap is stated, and it is the SAME rule with the absent partner's
bits zero: "Each sprite will revert to three colors plus transparent …
The color selection for the lower numbered sprite will be from color
registers 17-19. The color selection for the higher numbered sprite will
be from color registers 20, 24, and 28" (node00C6) — codes 1–3 and 4, 8,
12 — so the attached rule needs no overlap test (node00CE's "only when
their edges overlay one another" is the same fact seen from the
15-colour side). node0053: COLOR17–19 may be changed between two uses of
a channel by the Copper.

### F-DS6 — Priority (node0156, node0157, node0158, node0159, node015B, node007B, node0092, node0022, node00C3, node00C5, node02D2)

"You cannot change the relative priorities of the sprites. They will
always appear on the screen with the lower-numbered sprites appearing
in front of (having higher screen priority than) the higher-numbered
sprites" (node0156). "For playfield priority and collision purposes
only, sprites are treated as four groups of two sprites each"
(node0157). BPLCON2: PF2PRI bit 6, PF2P2-0 bits 5-3, PF1P2-0 bits 2-0
(node0159 Table 7-1; node0022); Table 7-2: value v places the playfield
in front of the groups numbered ≥ v (000: PF1 SP01 SP23 SP45 SP67; 100:
all four groups in front of PF1); "PF2P2 - PF2P0, bits 5-3, are the
priority bits for normal (non-dual) playfields" (the "Be careful" box);
PF2PRI decides the two playfields' order (node007B). **The manual's
worked cyclic case** (node0159): PF2PRI = 1, PF2P = 010, PF1P = 000 →
"PF1 SP01 SP23 PF2 SP45 SP67 … playfield 1 is in front of sprite 0 or 1;
and sprites 0 through 3 are in front of playfield 2. However, playfield
2 is in front of playfield 1 in any area where they overlap and where
playfield 2 is not blocked by sprites 0 through 3" — Figure 7-3: the
sprite disappears behind PF1 while flying over PF2. The rule that
reproduces it: a sprite group g is in front of PFn iff g < PFnP; if the
present sprite beats every present playfield it shows; else among the
playfields that beat it, PF2PRI orders the two and the winner shows
(with one playfield present, that one). sprite_display.asm writes
BPLCON2 $0024 ("Sprites have priority over playfields": PF2P = PF1P =
100). "For each of the pixel positions on the screen, the color of the
highest priority object is displayed" (node015B).

### F-DS7 — Clipping (node006F, node00B4, node00B2)

"Adjustment of display window size affects the entire display area,
including the border and the sprites, not just the playfield. You
cannot display objects outside of the defined display window"
(node006F); "sprites will be partially or totally clipped if they pass
across or beyond the boundaries of the display window" (node00B4). So a
sprite pixel is merged only where R0427's window is open; outside, the
border (COLOR00).

### F-DS8 — No-data behaviour and manual mode (node00BE, node00C7, node0040)

"If sprite DMA is turned off while a sprite is being displayed (that
is, after VSTART but before VSTOP), the system will continue to display
the line of sprite data that was most recently fetched. This causes a
vertical bar to appear on the screen" (node00BE) — the consequence of
F-DS3's reload-at-every-comparison while armed. Manual mode: "You
display sprites manually by writing to the sprite data registers
SPRxDATB and SPRxDATA, in that order … The data written will then be
displayed on every line, at the horizontal position given in the "H"
portion of the position registers SPRxPOS and SPRxCTL. If the data is
unchanged, the result will be a vertical bar … The sprite can be
terminated ("disarmed") by writing to the SPRxCTL register. If you write
to the SPRxPOS register, you can manually move the sprite horizontally
at any time" (node00C7); "Sprites can be activated manually even when
the sprite DMA is turned off".

### F-DS9 — Resolution independence (node00B5, node00CD)

"Sprite size is based on a pixel that is 1/320th of a screen's width …
changing the resolution or interlace mode of the playfield has no
effect on the size or resolution of a sprite"; "The sprite resolution is
independent of the bitplane resolution" (node00CD).

### F-DS10 — What R0429 will need (node015A–node015D, node0025, node0026)

Collision pairs sprites as in F-DS6 and includes odd sprites only when
CLXCON's ENSPx says so ("Enable sprite 1 (ORed with sprite 0)"); a
sprite "is present" at a pixel when its code ≠ 0. This release records
per hires period which of the eight sprites is present (a bit each) so
R0429 can form the pairs under CLXCON without touching the serializers.

### F-DS11 — Figure 6-9's "five clocks" box against R0427's F-DN7/C-DN10 (node02D4 opened; node0072)

The box states: data fetch start $38 → "data will not be available for
display until clock number $45", "Five clocks" after "Data fetch
completed for cycle $38" (drawn at $40). R0427's F-DN7 derived, from
node0072's own arithmetic ($81/2 − 8.5 = $38), that the first pixel of
the unit starting at $38 is displayed at colour clock $40.5 = lores
position 129 = DIWSTRT $81's edge — and R0427's model does exactly
that. The two sources conflict by 4.5 colour clocks. **Family B:**
node0072's arithmetic is part of a worked SYSTEM (the standard
DDFSTRT/DIWSTRT pairs, in which the window opens exactly where the first
word's first pixel lands, giving the manual's 320-pixel display with no
gap); the figure's box is a single sentence whose "$45" would leave nine
lores pixels of open window before the first data under the same
standard pairs — which no part of the manual describes. The box's own
"Data fetch completed for cycle $38" at $40 agrees with the arithmetic's
"one unit"; its extra "five clocks" does not. Resolution: the arithmetic
governs (B-i: convergent with the whole standard setup), the box is a
RECORDED OUTLIER. *Gate 2 attempt 1, C7 corrected the next sentence:*
C-DN10's trigger is "a hardware or Visual-derived trace of the first
pixel against the BPL1DAT landing" — a figure's text box is neither, so
nothing fired; what changes is that **C-DN10 now stands over a corpus
CONFLICT rather than a corpus silence**, a stronger statement about the
convention, and its row gains a second, cheaper discharge trigger (a
third primary statement, or a Visual-derived trace). Not a reopening; a
corrective release on the R0414 precedent is not warranted, because
there the figure was decisive against axis-label proximity, whereas
here the competing basis is node0072's explicit worked arithmetic.

### F-DS12 — ECS discriminators (node00A5, node00A3, node00A4)

SHSH1/SHSH0 (CTL bits 4/3, 70/35 ns positioning) are ECS-only; SuperHires
sprites and their colour multiplexing are ECS; excluded (Roadmap §12).
SRC-3 (bit 3's status in the OCS summaries) is now explained by the ECS
column — bit 3 is SHSH0 on ECS — and stays "not consumed" here.

### F-DS13 — Comparator semantics (node0040, node00C8)

Equality: "whenever the beam counter equals the sprite horizontal
position value"; while armed, once per line at HSTART; the CTL write
disables the comparator; the DATA write enables it. A POS write "at any
time" moves the next match.

### F-DS14 — Where the DMA data arrives relative to the display (node00C8, node012B, Figure 6-9)

"The fetch and store for each horizontal scan line occurs during a
horizontal blanking interval, far to the left of the start of the
screen display. This arms the sprite horizontal comparators" — the
sprite slots are $15–$33 (colour clocks 21–51, lores positions 42–102),
all before the first visible position of any standard window; so the
line's DATA/DATB are in place before the comparison that displays them.
*(Attempt 2 C6: with offset 0 an HSTART of 42–102 would place the
comparison INSIDE the sprite DMA region itself; the model is
well-defined either way because `spr_tick` lands the words before
`den_tick` compares in the same colour clock — D6's constraint.)*

## Family B — conflicts and outliers

| item | sources | resolution |
|---|---|---|
| Figure 6-9's "five clocks … $45" | vs node0072's arithmetic and the standard DDF/DIW pairs (R0427 F-DN7) | arithmetic governs (a worked system over a single box); recorded against C-DN10 (F-DS11) |
| Figure 4-13's second "ARM" label near the DATB load decode | vs node0040/node00C7/node00C8 (DATA arms) | text ×3 governs; DATA arms |
| node00C8's "Comparator" bullet: "compares the value of the beam counter to the Y value in the position register SPRxPOS … the comparator issues a load signal to the serial-to-parallel converter" | vs Figure 4-13 (the comparator is against SPRxPOS horiz.), node0040 ("whenever the beam counter equals the sprite horizontal position value") and node00C8's own later bullets | the horizontal reading governs for the per-line load (figure + register summary + the node's own detail bullets); the Y comparison is the DMA channel's VSTART test (F-SP4) — *Gate 2 attempt 1, C5* |
| chapter 4's horizontal offset 64 ("pixel 64 to 383", "94 + 64 = 158", "H = 128" for HSTART 192) | vs chapter 3's $81 = 129 on the SHARED (0,0) axis (node00B1, node006F), node02D2's "Horizontal start * 2 in low byte", node02D3's bounce limits | the register-level and program-level statements govern: offset 0; chapter 4's "add 64" is a RECORDED OUTLIER — the window's register value halved, added to an unhalved sprite axis (F-DS4 re-adjudicated at Gate 2 attempt 2 B1; mechanism corrected at attempt 3 C1) |
| node00C8 "Writing to the sprite control registers disables the horizontal comparator circuitry. This prevents the system from sending any output from the data registers to the serial converter or to the screen" | vs Figure 4-13, whose ARM latch reset gates only the load L into the converters | the block diagram governs: a CTL write stops further loads; a converter already shifting finishes its sixteen bits (ADR-0038 C-DS10, hardware trigger) — *attempt 3 C5* |
| node00CE "only when their edges overlay one another" | vs node00C6's revert rule (17–19 / 20, 24, 28) | the same four-bit rule with the partner's bits 0; no overlap test (F-DS5) |
| SRC-3 (CTL bit 3) | node00BB "6-3 make zero" vs node003F "06-04" | ECS's SHSH0 explains the gap; still not consumed (F-DS12) |
| node00B2 "X … from 0 to 447" | vs nine bits (0–511) | the usable range as the chapter states it; the register holds nine bits; no model rule rests on 447 |

## Conventions — silences named (owner R0428/its ADR; trigger)

| id | convention (proposed) | adjacent source | trigger |
|---|---|---|---|
| C-DS1 | sprite HSTART h → lores position h (one axis with the window; offset 0); the ±1 pipeline residual is what stays conventional (F-DS4 as re-adjudicated) | node00B1/node006F, node02D2, node02D3 | a hardware capture aligning a sprite's left edge with the window's edge |
| C-DS2 | a second comparator match while a converter is still shifting reloads it (node00C8's "does not begin again until the next time this converter is loaded") | F-DS3 | hardware trace of a POS rewrite mid-shift |
| C-DS3 | ATT with the partner unarmed: the four-bit rule with the partner's bits 0 (F-DS5's revert case, generalised to "not present") | node00C6 | hardware capture |
| C-DS4 | per-period sprite presence recorded as one bit per sprite (model choice for R0429) | node015C's pairing | R0429 |
| C-DS5 | mid-line POS/CTL/DATA/DATB/BPLCON2 writes take effect at the next period (C-DN1's shape) | node00C7 "at any time" | hardware trace |
| C-DS6 | the sprite pixel and the playfield pixel are aligned by C-DS1 alone; no separate sprite pipeline latency | none | hardware trace |
| C-DS7 | a sprite whose HSTART + 16 crosses the line's end continues into the next line's first positions — the converters have no line-end reset (ADR-0037's boundary rule; *attempt 2 B2* replaced the first version's "cut") | node00C8's unconditional 16-bit run | hardware capture of a sprite matched near the line's end |
| C-DS8 | ATT is read from the odd sprite's CTL per pixel; PF1P/PF2P/PF2PRI per pixel | node0159 | hardware trace |

## Inherited items, disposed

F-SP11 — its first element is this release's; collision stays R0429's;
the DMA-off bar is here (F-DS8). R0412's stored state consumed, none
re-modelled (`spr_armed`, `spr_pos`, `spr_ctl`, `spr_data`, `spr_datb`).
BPLCON2 bits 5-0 consumed. R0427's Display Representation extended at
its merge point (ADR-0037 D3 step 5 → D6's order becomes a constraint).
Figure 6-9 opened — R0427's deviation row closes. SRC-3 stays recorded.

## Release cut and dependency analysis

R0428 = everything above; R0429 = CLXCON/CLXDAT. New architecture: eight
per-channel serializers with a horizontal comparator each, the attach
mechanism, the five-position priority resolver with the manual's
non-transitive case, and the merge into the Display Representation with
a new per-period record → **Opus for Gates 2 and 3.**

## What the ADR must decide

D1 state (per channel: two 16-bit converters and a bit counter, the
match position; a per-period presence buffer); D2 no new registers
(BPLCON2's low bits consumed); D3 the per-period sprite pipeline
(comparison at lores resolution against p — one axis with the window,
offset 0, after Gate 2 attempt 2 — load, shift once per
lores pixel, code, attach); D4 the priority resolver; D5 the merge into
`den_tick` and the presence record; D6 order (`spr_tick` before
`den_tick` becomes a constraint); D7 conventions C-DS1–C-DS8; D8 bounds
and obligations (sprite_display.asm, the spaceship vector, attached
Table 4-5, Figure 7-3's case, the vertical bar, manual mode, clipping,
invariance: R0427's suite unchanged).
