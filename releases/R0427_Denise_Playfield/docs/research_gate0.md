# R0427 (Denise playfield) — Gate 0 research record

**Status:** COMPLETE 2026-09-03 (kickoff and research the same day). **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` (Family A completeness; Family
B source weighting; A-iv-quater figures by link-following). **Milestone:**
Custom Chipset — Denise is the last component of the order, and this
is the first release of the Denise phase (release cut: see the release
document and the decision below).

**Model in force for this step:** the session model — no project pin
exists (`.claude/settings.json` carries a `permissions` block only).
The Gate Model Policy's escalation is decided below (Dependency
analysis) and applies to Gates 2 and 3.

## Scope researched

Denise's playfield pipeline on the A500's OCS Denise (8362): how the
six bitplane data latches become serial pixel streams (the
parallel-to-serial shift registers and what loads them), the pixel
clock in each resolution, the horizontal display window (DIWSTRT/
DIWSTOP's horizontal halves and their resolution), BPLCON1's playfield
scroll, BPLCON0's display-mode bits as Denise reads them (HIRES, BPU,
HOMOD, DBLPF, COLOR, GAUD, ERSY, LACE's Denise-side effect if any),
BPLCON2's playfield-priority bit, the 32 colour registers and the colour
lookup including extra-half-brite and hold-and-modify, the border, what
is displayed when bitplane DMA is off or the window closes, and which
of these registers take effect mid-line. Also: which effects are
machine-visible (the Gate 2 publication-boundary facts, Exec v1.4
§18.3) — collisions and priority are R0428/R0429's, but Gate 0 must
name the register-level facts now.

## Inherited items positioned for this release

- **F-SP11's partial order (R0412)** — serializer/merge first; priority
  and collisions after; colours with the serializer; DMA-off bar =
  serializer + CC-20's gate-off freeze. The release cut honours it.
- **Sprite stored-not-consumed state** (`spr_armed`, HSTART, ATT,
  SPRxDATA/DATB) — consumed by R0428, not here.
- **The $DFF180 witness** (`test_agnus_skeleton.c:1072`) — retired to
  the permanent-witness convention when COLOR00 becomes live.
- **BPLCON0's stored-not-consumed bits** (HOMOD, DBLPF, COLOR, GAUD,
  LPEN, LACE, ERSY — ADR-0026 D1) — the Denise dowry; each gets a
  disposition here.
- **DIWSTRT/DIWSTOP horizontal halves** stored since R0410 — consumed
  here.
- **BPL1DAT–BPL6DAT** ($110–$11A, CPU-writable landing latches) — the
  serializer's input.
- **I-6 / LACE** — interlace timing is its own release; noted.
- **CC-20's gate-off freeze** (sprites) and ADR-0026's "DMA-off
  vertical bar (the last-fetched line kept displaying)" — the display
  of stale BPLxDAT is this release's.
- **Exec v1.4 §18.3 + Annex Reactivity §A.1** — advisory inputs to Gate
  2's publication-boundary decision; Gate 0 sources the facts they ask
  to VERIFY (mid-line-effective registers; the machine-visible effects).

## Source plan (the two families)

- **Family A:** full-corpus name search for every register and
  mechanism above (BPLCON0/1/2, COLORxx, DIWSTRT/DIWSTOP horizontal,
  BPLxDAT, playfield, dual playfield/DBLPF, HAM/hold-and-modify,
  EHB/extra-half-brite, HIRES, border, serial/shift register, ZD/COLOR
  ON/genlock, GAUD) — `LC_ALL=C /bin/grep -a`, per-node dispositions,
  newline-flattened before any absence claim, every figure reachable
  from a USED node opened as an image and listed.
- **Family B:** register summary (Appendix A/B) over narrative; a
  worked example or listing over a gloss; recorded outliers stay
  recorded (F-13's parity, SRC-1's resolution, I-9).

## The sweep (A-i)

Corpus: the full AHRM, **745 nodes**, re-mirrored this session from
`amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/` into the
scratchpad's `ahrm_full/` (the R0414 corpus was lost with the session's
/tmp on 2026-09-02; node0000 is the title page, node02E8 the last image
— the same 745). Flattened copy `corpus_flat.txt` (A-iv-ter). Pattern,
run under A-iv-bis (`LC_ALL=C /bin/grep -a`):

```
LC_ALL=C /bin/grep -laiE '<pattern>' node*.html      # -i: case-insensitive
pattern = BPLCON|COLOR0[0-9]|COLOR1[0-9]|COLOR2[0-9]|COLOR3[01]|COLORxx|COLOR [0-9]|
DIWSTRT|DIWSTOP|DIWHIGH|BPL[1-6]DAT|BPLxDAT|playfield|DBLPF|HOMOD|
hold.and.modify|HAM |extra.half|EHB|HIRES|high.resolution|border|
shift register|serializ|genlock|GAUD|ERSY|Denise|pixel|low.resolution|
half.brite|color table|palette|CLXCON|CLXDAT|collision|PF2PRI|PF[12]H|
video priorit
```

*(Gate 2 attempt 1, C6: the body-text counting pass used the same
pattern case-insensitively — `re.I` — which the first printing of this
block did not say; a case-sensitive run returns 257 nodes, a strict
subset. The invocation above is the reproducible one. Attempt 2: "body
text" here means the file with tags stripped, `<title>` INCLUDED — six
nodes (0090, 0156, 01D3, 01DF, 01E9, 01F1) match only in their title;
stripping `<head>` gives 265. All six are dispositioned; none is
load-bearing.)*

**A sweep artefact, recorded (Family A, mechanism A2 in reverse):** the
file-level `grep -l` returned ALL 745 files, because every page's
navigation bar carries link `title="3 Playfield Hardware"` attributes.
The sweep set was therefore taken as the nodes whose BODY TEXT (tags
stripped, entities decoded) matches: **271 of 745 nodes**, each listed
below with its body hit count. Nothing was excluded by chapter or
relevance; the 474 nodes with zero body hits are the complement, not a
judgment.

**A-iv-quater (figures by link).** Chapter 3's twenty-seven figures
(node01AD's list, Figures 3-1 … 3-27) are ASCII drawings inside their
nodes except three that exist only as images: **Figure 3-12 "A
Dual-playfield Display" (node02CE), Figure 3-23 "Vertical Scrolling"
(node02CF), Figure 3-24 "Horizontal Scrolling" (node02D0)** — all three
fetched and OPENED (contents in F-DN10, F-DN3 below).

*Gate 2 attempt 1, B1 — an A-iv-quater miss, caught at review and
repaired here.* The first version of this paragraph said "Figure 7-2
'Analogy for Video Priority' (node0158) has no drawing in any node —
text only" and listed a twelve-node Hard_Pics inventory. Both were
false: node0158 (dispositioned USED) links to **node02E2 =
Hard_Pics/7-2.pic**, and the inventory is **nineteen** nodes. Mechanism,
recorded so it is not repeated: the inventory was produced by a title
search whose output was cut at twelve lines (`head -12`) and read as
complete — A2's "survey by text layer" in a new costume (a tool's
truncation taken as the corpus's extent). **Figure 7-2 (node02E2)
fetched and OPENED:** two hands — the left hand's two fingers labelled
PF1 and PF2 (the playfields), the right hand's four labelled SP01,
SP23, SP45, SP67 (the sprite groups), interleaved, with "In front
(higher priority)" upward and "Behind" downward — the analogy node0158
describes in words; no register fact beyond it; consumed by **R0428**
(playfield placement among the sprite groups). **The nineteen Hard_Pics
nodes and their owners:** 02CB (1-1 block diagram — chapter 1), 02CE
3-12 / 02CF 3-23 / 02D0 3-24 (this release, opened), 02D4 6-9 (R0414,
opened there), 02D5 4-11 and 02D6 4-13 (R0428 — its Gate 0 MUST open
both), 02D7 5-1 / 02D8 5-2 / 02DA 5-3 / 02DB 5-4 / 02DC 5-8 (audio,
R0413), 02DD 6-13 (R0426, opened there), 02E2 7-2 (this release, opened
— R0428's subject), 02E4 8-1 / 02E5 8-3 / 02E6 8-5 / 02E7 8-6 / 02E8
8-10 (chapter 8 — R0418's ports work opened 8-3; the others are
connector and keyboard drawings outside this milestone's remaining
scope).

*Gate 2 attempt 2, C4 — the residual, closed by opening and by one
recorded deviation.* Three figure nodes are reachable from nodes this
record dispositions USED and were not opened in the first two versions:
**node02D5 (Figure 4-11, from node00C5) and node02D6 (Figure 4-13, from
node00C8) — now fetched and OPENED.** 4-11 "Overlapping Sprites (Not
Attached)": a monkey sprite and a cage sprite combined by overlap,
legend "Individual sprites can be combined by simple overlap" and
"Built-in sprite 'priority' displays one sprite behind the other when
overlapped" — no register fact; R0428's. 4-13 "Sprite Control
Circuitry": the beam counter (horizontal position) feeding a comparator
against SPRxPOS (horiz.); the comparator's "equal" ANDed with an "ARM"
S/R latch — SET by the SPRxDATA load decode (68000 or DMA), RESET by
the SPRxCTL load decode — producing the load signal L into two
parallel-to-serial converters fed from SPRxDATA and SPRxDATB, whose
shift-in is grounded (zeros) and whose outputs are "sprite serial video
data — output to video priority"; SPRxDATB's load decode also arms. The
figure is the sprite serializer's block diagram and belongs to R0428,
which inherits it opened; it corroborates F-SP9's write semantics
(ADR-0028) as drawn. **node02D4 (Figure 6-9, from node012B) — NOT
re-opened here: a recorded deviation.** The figure was decoded and read
at R0414 (ADR-0030), re-read by two blind Gate 2 reviewers at R0426, and
this release takes nothing from it beyond F-BP12's cell order, which is
in the frozen tables; the session's image viewer refuses the 2400-pixel
bitmap and no image tool is installed, so re-opening would have needed
a crop utility this session does not have. Deviation from A-iv-quater's
letter, rule-14 style, with the reason; a Gate 2 reviewer with a viewer
may open `node02D4.gif` and confirm nothing here depends on it.*

**RKRM.** Not fetched this release: the graphics.library's display
database and ViewPort machinery are software (node0090 sends the reader
there for exactly that); no hardware fact was expected from it and none
is taken. Stated so a Gate 2 reviewer can weigh it (A-v).

## Disposition of all 271 nodes (A-ii)

USED = read in full, quoted or relied on in a Finding (76 nodes).
CONSULTED = read at the hit (or in full), no Finding rests on it, with
the one-line why. Nothing was left unread.

| node | title (body hits) | disposition |
|------|-------------------|-------------|
| node0000 | Amiga® Hardware Reference Manual: Contents (1) | CONSULTED — contents page (chapter list) |
| node0001 | Amiga® Hardware Reference Manual: Preface (4) | CONSULTED — preface (chapter summaries) |
| node0003 | 1 Introduction / Components of the Amiga (1) | CONSULTED — overview |
| node0004 | 1 / Components of the Amiga / The MC68000 and the Amiga Custom Chips (17) | **USED** — F-DN14 (Copper mid-line palette changes), chip roles, 32 colour registers |
| node0005 | 1 / Components of the Amiga / Amiga Memory System (1) | CONSULTED — memory system, no video fact |
| node0008 | 1 / Components of the Amiga / VCR and Direct Camera Interface (1) | CONSULTED — genlock/camera overview (no register fact) |
| node000A | 1 Introduction / About the Examples (4) | CONSULTED — about the examples |
| node0011 | Amiga® Hardware Reference Manual:A Register Summary Alphabetical Order (13) | CONSULTED — Appendix A index |
| node0012 | A Register Summary / ADKCON, ADKCONR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0013 | A Register Summary / AUDxDAT (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0014 | A Register Summary / AUDxLCH, AUDxLCL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0015 | A Register Summary / AUDxLEN (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0016 | A Register Summary / AUDxPER (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0017 | A Register Summary / AUDxVOL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0018 | A Register Summary / BEAMCON0 (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0019 | A Register Summary / BLTAFWM, BLTALWM (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node001A | A Register Summary / BLTCON0, BLTCON1 (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node001B | A Register Summary / BLTCON0L (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node001C | A Register Summary / BLTDDAT (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node001D | A Register Summary / BLTSIZE, BLTSIZV, BLTSIZH (3) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node001E | A Register Summary / BLTxDAT (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node001F | A Register Summary / BLTxMOD (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0020 | A Register Summary / BLTxPTH, BLTxPTL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0021 | A Register Summary / BPL1MOD, BPL2MOD (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0022 | A Register Summary / BPLCON0, BPLCON1, BPLCON2, BPLCON3 (50) | **USED** — F-DN2/F-DN3 (BPLCON0/1/2 bit map, HIRES = 70 ns pixels, EHB/HAM conditions, chip column) |
| node0023 | A Register Summary / BPLxDAT (4) | **USED** — F-DN5 (BPLxDAT parallel-to-serial, triggered by BPL1DAT, MSB first, CPU-writable) |
| node0024 | A Register Summary / BPLxPTH, BPLxPTL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0025 | A Register Summary / CLXCON (20) | **USED** — F-DN15 (CLXCON bits — R0429 facts recorded) |
| node0026 | A Register Summary / CLXDAT (18) | **USED** — F-DN15 (CLXDAT read-and-clear — R0429 facts recorded) |
| node0027 | A Register Summary / COLORxx (7) | **USED** — F-DN4 (COLORxx 12-bit RGB, selected by the serialized code) |
| node0028 | A Register Summary / COP1LCH, COP1LCL, COP2LCH, COP2LCL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0029 | A Register Summary / COPCON (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node002A | A Register Summary / COPINS (2) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node002B | A Register Summary / COPJMP1, COPJMP2 (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node002C | A Register Summary / DDFSTOP, DDFSTRT (1) | CONSULTED — DDFSTRT/DDFSTOP (Agnus, R0410) |
| node002D | A Register Summary / DENISEID (4) | **USED** — F-DN1 (DENISEID: ECS; the original Denise has no such register) |
| node002E | A Register Summary / DIWHIGH, DIWSTOP, DIWSTRT (9) | **USED** — F-DN8 (DIWSTRT/DIWSTOP bit map and H8/V8 restrictions; chip column A) |
| node002F | A Register Summary / DMACON, DMACONR (1) | CONSULTED — DMACON (BPLEN, R0410) |
| node0030 | A Register Summary / DSKBYTR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0031 | A Register Summary / DSKDAT, DSKDATR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0032 | A Register Summary / DSKLEN (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0033 | A Register Summary / DSKPTH, DSKPTL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0034 | A Register Summary / DSKSYNC (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0035 | A Register Summary / HBSTOP, HBSTRT, HCENTER, HSSTOP, HSSTRT, HTOTAL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0036 | A Register Summary / INTENA, INTENAR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0037 | A Register Summary / INTREQ, INTREQR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0038 | A Register Summary / JOY0DAT, JOY1DAT (3) | CONSULTED — JOYxDAT (Denise-housed counters, R0418) |
| node0039 | A Register Summary / JOYTEST (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node003A | A Register Summary / POT0DAT, POT1DAT (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node003B | A Register Summary / POTGO, POTGOR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node003C | A Register Summary / REFPTR (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node003D | A Register Summary / SERDAT, SERDATR (4) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node003E | A Register Summary / SERPER (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node003F | A Register Summary / SPRxCTL, SPRxPOS (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0040 | A Register Summary / SPRxDATA, SPRxDATB (2) | CONSULTED — SPRxDATA/DATB (R0428) |
| node0041 | A Register Summary / SPRxPTH, SPRxPTL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0042 | A Register Summary / STREQU, STRHOR, STRLONG, STRVBL (1) | **USED** — F-DN13 (strobes: STRLONG is a Denise strobe identifying long NTSC lines) |
| node0043 | A Register Summary / VBSTOP, VBSTRT (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0044 | A Register Summary / VHPOSR, VHPOSW (1) | CONSULTED — VHPOSR (Agnus beam, R0409) |
| node0045 | A Register Summary / VPOSR, VPOSW (2) | CONSULTED — VPOSR/LOF (interlace release) |
| node0046 | A Register Summary / VSSTOP, VSSTRT, VTOTAL (1) | CONSULTED — Appendix A node of a non-Denise register; the sole hit is the chip-column heading word "Denise" |
| node0047 | Amiga® Hardware Reference Manual: 2 Coprocessor Hardware (1) | CONSULTED — chapter 2 intro |
| node0048 | 2 Coprocessor Hardware / About the Copper (3) | CONSULTED — Copper overview (mid-screen register changes, generic) |
| node004C | 2 / The WAIT Instruction / Horizontal Beam Position (5) | **USED** — F-DN6/F-DN16 (Copper horizontal resolution = 4 lores pixels; blanking $0F–$35; the display sees 227.5 CCK lines in NTSC) |
| node004D | 2 / The WAIT Instruction / Vertical Beam Position (1) | CONSULTED — vertical beam position |
| node0053 | 2 Coprocessor Hardware / Putting Together a Copper Instruction List (8) | **USED** — F-DN14 (COLOR changes between sprite uses; list ordering) |
| node0054 | 2 / Putting Together a Copper List / Complete Sample Copper List (26) | **USED** — F-DN14 (complete list: COLOR00–03 reloaded at line 150 mid-frame; BPLCON0 $2200 by MOVE) |
| node005C | 2 / Advanced Topics / Using the Copper In Interlaced Mode (1) | CONSULTED — Copper in interlaced mode (interlace release) |
| node0060 | Amiga® Hardware Reference Manual: B Register Summary Address Order (84) | **USED** — F-DN1 (Appendix B chip columns and codes for every Denise register; "&" on BPLxDAT, "*" on CLXDAT) |
| node0061 | Amiga® Hardware Reference Manual: 3 Playfield Hardware (25) | **USED** — chapter scope; ECS pointer |
| node0062 | 3 Playfield Hardware / About Amiga Playfields (7) | CONSULTED — overview |
| node0063 | 3 / About Amiga Playfields / How Amiga's Video Display is Produced (53) | **USED** — F-DN6/F-DN9 (raster basics, 320/640 pixels, colour indirection, Figures 3-3/3-4 plane significance) |
| node0064 | 3 Playfield Hardware / Forming a Basic Playfield (20) | CONSULTED — section outline |
| node0065 | 3 / Forming a Basic Playfield / Height and Width of the Playfield (5) | CONSULTED — nominal sizes |
| node0066 | 3 / Forming a Basic Playfield / Bitplanes and Color (5) | CONSULTED — Table 3-1 (planes per colour count) |
| node0067 | 3 / / Bitplanes and Color / The Color Table (16) | **USED** — F-DN4/F-DN8 (colour table, COLOR00 background AND border, 12-bit layout, write-only, genlock replaces the background) |
| node0068 | 3 / / Bitplanes and Color / Selecting the Number of Bitplanes (13) | **USED** — F-DN2 (BPU codes, "000 Shows only a background color"; the outlier "Sixth bitplane is used only in dual-playfield mode and in hold-and-modify mode" — omits EHB) |
| node0069 | 3 / Basic Playfield / Selecting Horizontal and Vertical Resolution (29) | **USED** — F-DN6/F-DN9 (HIRES bit 15; hires ≤ 4 planes; LACE bit 2 — interlace release) |
| node006A | 3 / Forming a Basic Playfield / Allocating Memory for Bitplanes (12) | CONSULTED — memory allocation |
| node006B | 3 / / Allocating Memory for Bitplanes / NTSC Example of Bitplane Size (6) | CONSULTED — bitplane memory example |
| node006C | 3 / Basic Playfield / Coding the Bitplanes For Correct Coloring (3) | CONSULTED — outline |
| node006D | 3 / / Coding For Correct Coloring / A One- or Two-Color Playfield (5) | **USED** — F-DN9 (one/two-colour playfield: 0 = COLOR00, 1 = COLOR01) |
| node006E | 3 / / Correct Coloring / A Playfield of Three or More Colors (14) | **USED** — F-DN9 (Figure 3-8 combining two planes) |
| node006F | 3 / Forming Basic Playfield / Defining the Size of the Display Window (20) | **USED** — F-DN8 (window resolution: vertical one line, horizontal one lores pixel; ($81,$2C) normal start; the window bounds border and sprites too) |
| node0070 | 3 / / Size Display Window / Setting Display Window Starting Position (8) | **USED** — F-DN8 (DIWSTRT; "always interpreted in low resolution, non-interlaced mode") |
| node0071 | 3 / / Size Display Window / Setting Display Window Stopping Position (15) | **USED** — F-DN8 (DIWSTOP; HSTOP written minus $100; VSTOP MSB = complement of next MSB; Table 3-9 ranges) |
| node0072 | 3 / Basic Playfield / Telling the System How to Fetch and Display Data (23) | **USED** — F-DN7 (the 4.5-colour-clock statement and the $81/2 − 8.5 = $38 / − 4.5 = $3C arithmetic; DDF resolution 4 pixels) |
| node0073 | 3 / / How to Fetch and Display Data / in High resolution Mode (3) | CONSULTED — hires fetches 80 bytes |
| node0074 | 3 / / How to Fetch and Display Data / Modulo in Interlaced Mode (3) | CONSULTED — interlaced modulo (interlace release) |
| node0075 | 3 / Basic Playfield / Displaying and Redisplaying the Playfield (4) | **USED** — F-DN17 (BPLEN turns the playfield display on) |
| node0076 | 3 / Forming a Basic Playfield / Enabling the Color Display (2) | **USED** — F-DN13 (COLOR_ON: A1000 composite only; "does not affect the RGB video signal") |
| node0077 | 3 / Forming a Basic Playfield / Basic Playfield Summary (22) | CONSULTED — summary |
| node0078 | 3 Playfield Hardware / Forming a Dual-playfield Display (30) | **USED** — F-DN10 (dual playfield: 1–3 planes each, colours 0–7 / 8–15, transparency; Figure 3-12 opened) |
| node0079 | 3 / Dual-playfield / Bitplane Assignment in Dual-Playfield Mode (13) | **USED** — F-DN10 (odd planes PF1, even planes PF2; hires two each; Figure 3-13) |
| node007A | 3 / Dual-playfield Display / Color Registers in Dual-Playfield Mode (29) | **USED** — F-DN10 (Tables 3-10/3-11/3-12: 000 transparent, PF2 → COLOR9–15) |
| node007B | 3 / Dual-playfield Display / Dual-Playfield Priority and Control (24) | **USED** — F-DN10 (PF2PRI bit 6 of BPLCON2; scrolling one playfield and holding the other) |
| node007C | 3 / Forming a Dual-playfield Display / Activating Dual-Playfield Mode (6) | **USED** — F-DN10 (DBLPF bit 10) |
| node007D | 3 / Forming a Dual-playfield Display / Dual Playfield Summary (17) | CONSULTED — dual playfield summary |
| node007E | 3 Playfield Hardware / Bitplanes and Display Windows of All Sizes (5) | CONSULTED — outline |
| node007F | 3 / All Sizes / When the Big Picture is Larger than the Display Window (2) | CONSULTED — larger pictures |
| node0080 | 3 / / When Picture is Larger than Window / Specifying the Modulo (3) | CONSULTED — modulo example (Agnus, R0410) |
| node0081 | 3 / / When Picture is Larger than Window / Specifying the Data Fetch (1) | CONSULTED — data fetch pointer |
| node0082 | 3 / / When Picture is Larger than Display Window / Memory Allocation (11) | CONSULTED — memory allocation limits |
| node0083 | 3 / / Picture Larger / Selecting the Display Window Starting Position (4) | **USED** — F-DN8 (HSTART 0–255, VSTART 0–255; Figures 3-19/3-20) |
| node0084 | 3 / / Picture is Larger than Window / Selecting the Stopping Position (4) | **USED** — F-DN8 (HSTOP 256–511, VSTOP 128–383; Figures 3-21/3-22) |
| node0085 | 3 / Bitplanes and Windows of All Sizes / Maximum Display Window Size (9) | **USED** — F-DN8 (vertical blank stop $1D PAL; horizontal blanking limits video to 368 lores pixels; DDF hardware limits — R0410) |
| node0086 | 3 Playfield Hardware / Moving (Scrolling) Playfields (8) | CONSULTED — scrolling intro |
| node0087 | 3 / Moving (Scrolling) Playfields / Vertical Scrolling (6) | CONSULTED — vertical scrolling (pointers; Figure 3-23 opened) |
| node0088 | 3 / Moving (Scrolling) Playfields / Horizontal Scrolling (9) | **USED** — F-DN3 (delay 0–15 pixels; "In high resolution mode, scrolling is in increments of 2 pixels"; the extra word left of the window; Figure 3-24 opened) |
| node0089 | 3 / / Horiz. Scrolling / Specifying Data Fetch in Horizontal Scrolling (1) | CONSULTED — DDFSTRT $30 for scrolling (R0410 SRC-1) |
| node008B | 3 / / Horizontal Scrolling / Specifying Amount of Delay (8) | **USED** — F-DN3 (PF1H bits 3-0 for planes 1,3,5; PF2H bits 7-4 for 2,4,6; "Always set all six bits" — sic) |
| node008C | 3 / Moving (Scrolling) Playfields / Scrolling Playfield Summary (6) | CONSULTED — scrolling summary |
| node008D | 3 Playfield Hardware / Advanced Topics (4) | CONSULTED — outline |
| node008E | 3 / Advanced Topics / Interactions Among Playfields and Other Objects (4) | CONSULTED — pointer to chapter 7 |
| node008F | 3 / Advanced Topics / Hold-And-Modify Mode (30) | **USED** — F-DN11 (HAM: hold the colour output, modify one component from planes 4-1 per planes 6-5; the four activation conditions; five planes ⇒ plane 6 = 0) |
| node0090 | 3 / Adv. Topics / Forming a Display with Several Different Playfields (1) | CONSULTED — ViewPorts (software) |
| node0091 | 3 / Advanced Topics / Using an External Video Source (4) | CONSULTED — genlock replaces the background (no register fact) |
| node0092 | 3 Playfield Hardware / Summary of Playfield Registers (44) | **USED** — F-DN2/F-DN3/F-DN13 (register summary: every BPLCON0 bit named; GAUD "also appears on Denise pin ZD during blanking"; HOMOD=0 ⇒ EHB if DBLPF=0 and BPU=6; BPLCON1/2 fields; DDF bits H8-H3) |
| node0093 | 3 Playfield Hardware / Summary of Color Selection Registers (9) | **USED** — F-DN4 (Table 3-15 colour register bits; all write-only) |
| node0095 | 3 / Color Selection Registers / Color Selection in Low Resolution Mode (10) | **USED** — F-DN9/F-DN10/F-DN11 (Table 3-17 lores selection incl. HAM column; the "00110 0100" typo) |
| node0096 | 3 / Color Selection / Color Selection in High Resolution Mode (9) | **USED** — F-DN9/F-DN10 (Table 3-18 hires selection) |
| node0097 | 3 / Color Selection / Color Selection in Hold-And-Modify Mode (4) | **USED** — F-DN11 (Table 3-19 HAM; the "bit 10" outlier) |
| node0098 | 3 / Color Selection / Color Selection in Extra Half Brite (EHB) Mode (11) | **USED** — F-DN12 (EHB: BPU=6, HOMOD=0, DBLPF=0; "shifted to half-intensity by the sixth bitplane") |
| node0099 | Amiga® Hardware Reference Manual: C Enhanced Chip Set (2) | CONSULTED — Appendix C intro (ECS, out of scope) |
| node009A | C Enhanced Chip Set / New Features of the Enhanced Chip Set (1) | CONSULTED — ECS feature list |
| node009C | C / New Features of the Enhanced Chip Set / New Blitter Range (1) | CONSULTED — ECS blitter range |
| node009D | C / New Features of the Enhanced Chip Set / New Mode Resolutions (3) | **USED** — F-DN1 (SuperHires is ECS Denise; all OCS modes preserved) |
| node009E | C / New Features of the Enhanced Chip Set / New Monitor Scan Rates (1) | CONSULTED — ECS scan rates |
| node009F | C / New Features of the Enhanced Chip Set / New Genlock Capabilities (7) | CONSULTED — ECS genlock features |
| node00A0 | C / New Features of the Enhanced Chip Set / Built-in A2024 Support (2) | CONSULTED — A2024 (ECS) |
| node00A1 | C Enhanced Chip Set / ECS Hardware and the Graphics Library (14) | **USED** — F-DN1 (what the enhanced Denise adds: explicit DIW ranges, SuperHires colour encoding, genlock, borders) |
| node00A2 | C / ECS Hardware and the Graphics Library / Determining Chip Revisions (7) | **USED** — F-DN1 (chip revisions: original Denise 8362 has no DENISEID — a read returns the bus leftover; 8373 returns $FC) |
| node00A3 | C / ECS Hardware and the Graphics Library / SuperHires Mode (22) | **USED** — F-DN1 (SHRES bit 6 of BPLCON0 is ECS; OCS bits 4-7 "not used") |
| node00A4 | C / ECS Graphics Library / SuperHires Mode and Denise Color Registers (21) | **USED** — F-DN1 (SuperHires colour multiplexing — ECS only, excluded) |
| node00A5 | C / ECS Hardware Graphics Library / SuperHires 70ns Sprite Positioning (7) | CONSULTED — ECS sprite positioning |
| node00A6 | C / ECS Hardware and Graphics Library / Multi-Sync and Bi-Sync Monitor (1) | CONSULTED — ECS monitors |
| node00A7 | C / ECS Hardware and the Graphics Library / New BEAMCON0 Register (1) | CONSULTED — BEAMCON0 (ECS) |
| node00A8 | C / ECS Hardware and Graphics Library / Display Window Specification (11) | **USED** — F-DN8 (the OCS DIW restrictions restated; DIWHIGH is ECS) |
| node00A9 | C / ECS Hardware and the Graphics Library / Genlock Extensions (19) | **USED** — F-DN13 (BPLCON3 genlock/border bits are ECS; KILLEHB ECS) |
| node00AA | C / ECS Hardware and the Graphics Library / Big Blits (3) | CONSULTED — ECS big blits |
| node00AD | C Enhanced Chip Set / ECS Registers (8) | **USED** — F-DN1 (ECS register map: BPLCON3, DIWHIGH, DENISEID new; BPLCON0/2 "chg") |
| node00AF | 4 Sprite Hardware / What are Sprites? (5) | CONSULTED — what sprites are |
| node00B0 | 4 Sprite Hardware / Forming a Sprite (1) | CONSULTED — forming a sprite |
| node00B1 | 4 / Forming a Sprite / Screen Position (6) | CONSULTED — screen position (R0428) |
| node00B2 | 4 / / Screen Position / Horizontal Position (15) | **USED** — F-DN6 (sprite X 0–447 in lores pixels; window pixel 64–383 example) — R0428 consumes |
| node00B3 | 4 / / Screen Position / Vertical Position (1) | CONSULTED — vertical position (R0412) |
| node00B4 | 4 / / Screen Position / Clipped Sprites (1) | CONSULTED — clipped sprites (R0428) |
| node00B5 | 4 / Forming a Sprite / Size of Sprites (7) | CONSULTED — sprite size |
| node00B6 | 4 / Forming a Sprite / Shape of Sprites (6) | CONSULTED — sprite shape |
| node00B7 | 4 / Forming a Sprite / Sprite Color (20) | **USED** — F-DN15 (sprite colour registers 16–31, transparent 00) — R0428 |
| node00B9 | 4 / Forming a Sprite / Building the Data Structure (1) | CONSULTED — data structure (R0412) |
| node00BC | 4 / / Building the Data Structure / Sprite Color Descriptor Words (3) | CONSULTED — colour descriptor words (R0428) |
| node00BF | 4 / Displaying Sprite / Selecting DMA Channel and Setting Pointers (1) | CONSULTED — DMA channel selection (R0412) |
| node00C1 | 4 Sprite Hardware / Moving a Sprite (4) | CONSULTED — moving a sprite |
| node00C3 | 4 / Creating Additional Sprites / Sprite Priority (2) | **USED** — F-DN15 (fixed inter-sprite priority) — R0428 |
| node00C4 | 4 Sprite Hardware / Reusing Sprite DMA Channels (6) | CONSULTED — reusing channels (R0412 CC-21) |
| node00C5 | 4 Sprite Hardware / Overlapped Sprites (2) | **USED** — F-DN15 (overlapped sprites) — R0428 |
| node00C6 | 4 Sprite Hardware / Attached Sprites (4) | **USED** — F-DN15 (attached sprites: 4-bit colour, registers 17–31, ATTACH in the odd sprite) — R0428 |
| node00C8 | 4 Sprite Hardware / Sprite Hardware Details (9) | **USED** — F-DN15 (sprite parallel-to-serial converters shift once per LORES pixel; comparator/HSTART; sprite data to the priority circuit) — R0428 |
| node00D0 | 4 Sprite Hardware / Summary of Sprite Color Registers (1) | **USED** — F-DN15 (sprite colour tables) — R0428 |
| node00D1 | 4 / Color Registers / Interactions Among Sprites and Other Objects (5) | CONSULTED — pointer to chapter 7 |
| node00F0 | 5 Audio Hardware / The Equal-tempered Musical Scale (1) | CONSULTED — audio scale (false positive: "resolution") |
| node010E | E / / Game Controller Interface Specification / Light Pen (1) | CONSULTED — light pen connector (Francesco's row) |
| node0111 | E / / External Disk Interface Specification / Identification Mode (1) | CONSULTED — disk ID mode (false positive) |
| node0119 | 6 Blitter Hardware / What is the Blitter? (2) | CONSULTED — blitter intro (false positive: pixels) |
| node011B | 6 Blitter Hardware / DMA Channels (7) | CONSULTED — blitter DMA channels (R0426) |
| node011F | 6 Blitter Hardware / Shifts and Masks (10) | CONSULTED — blitter shifts (R0426) |
| node0121 | 6 Blitter Hardware / Copying Arbitrary Regions (2) | CONSULTED — blitter regions (R0426) |
| node0122 | 6 Blitter Hardware / Area Fill Mode (3) | CONSULTED — area fill (R0426) |
| node0126 | 6 Blitter Hardware / Zero Flag (1) | CONSULTED — blitter zero flag (R0426) |
| node0128 | 6 Blitter Hardware / Line Mode (2) | CONSULTED — line mode (R0426) |
| node0129 | 6 / Line Mode / Register Summary for Line Mode (3) | CONSULTED — line mode registers (R0426) |
| node012A | 6 Blitter Hardware / Blitter Speed (1) | CONSULTED — blitter speed (R0426) |
| node012B | 6 Blitter Hardware / Blitter Operations and System DMA (13) | **USED** — F-DN5/F-DN7 (Figures 6-11/6-12 cell order — plane 1 is the last cell of every unit, transcribed at R0410 as F-BP12; "A memory cycle is approximately 280 ns") |
| node012D | 6 Blitter Hardware / Blitter Key Points (1) | CONSULTED — blitter key points (R0426) |
| node012E | Amiga® Hardware Reference Manual: F 8520 Complex Interface Adapters (2) | CONSULTED — CIA intro (false positive: serial shift register) |
| node013E | F 8520 Complex Interface Adapters / Serial Shift Register (SDR) (3) | CONSULTED — CIA SDR (false positive) |
| node013F | F / Serial Shift Register (SDR) / Input Mode (3) | CONSULTED — CIA SDR input (false positive) |
| node0140 | F / Serial Shift Register (SDR) / Output Mode (3) | CONSULTED — CIA SDR output (false positive) |
| node0141 | F / Serial Shift Register (SDR) / Bidirectional Feature (2) | CONSULTED — CIA SDR bidirectional (false positive) |
| node0154 | Amiga® Hardware Reference Manual: 7 System Control Hardware (4) | CONSULTED — chapter 7 intro |
| node0155 | 7 System Control Hardware / Video Priorities (3) | **USED** — F-DN15 (video priorities intro) |
| node0156 | 7 / Video Priorities / Fixed Sprite Priorities (1) | **USED** — F-DN15 (fixed sprite priorities) — R0428 |
| node0157 | 7 / Video Priorities / How Sprites are Grouped (3) | **USED** — F-DN15 (sprite pairs for priority/collision) — R0428/R0429 |
| node0158 | 7 / Video Priorities / Understanding Video Priorities (12) | **USED** — F-DN15 (five placements per playfield) — R0428 |
| node0159 | 7 / Video Priorities / Setting the Priority Control Register (36) | **USED** — F-DN3/F-DN15 (BPLCON2 table 7-1/7-2; "PF2P2-PF2P0 are the priority bits for normal (non-dual) playfields"; PF2PRI decides playfield order) |
| node015A | 7 System Control Hardware / Collision Detection (18) | **USED** — F-DN15 (collision classes) — R0429 |
| node015B | 7 / Collision Detection / How Collisions are Determined (6) | **USED** — F-DN15 ("For each of the pixel positions on the screen, the color of the highest priority object is displayed. Collisions are detected when two or more objects attempt to overlap in the same pixel position") |
| node015C | 7 / Collision Detection / How To Interpret the Collision Data (14) | **USED** — F-DN15 (CLXDAT bits; "collision detection does not change when you select either single- or dual-playfield mode … depends only on the actual bits present in the odd-numbered or even-numbered bitplanes") |
| node015D | 7 / Collision Detection / How Collision Detection is Controlled (26) | **USED** — F-DN15 (CLXCON control; all planes disabled ⇒ continuous collision) |
| node0169 | 7 / / Setting and Clearing Bits / Vertical Blanking Interrupt (4) | CONSULTED — VERTB (R0409) |
| node0170 | 7 System Control Hardware / DMA Control (1) | **USED** — F-DN17 (DMACON BPLEN "Bitplane DMA enable" — the whole statement) |
| node017E | 8 / Controller Port Interface / Registers used with Controller Port (1) | CONSULTED — controller port registers (R0418) |
| node018A | 8 / / Reading A Light Pen / Reading the Light Pen Registers (4) | CONSULTED — light pen registers (Francesco's row) |
| node0197 | 8 Interface Hardware / The Keyboard (1) | CONSULTED — keyboard (false positive) |
| node01A3 | 8 / Serial I/O Interface / Contents Of The Receive Data Register (6) | CONSULTED — SERDATR (false positive: shift register) |
| node01A4 | 8 / Serial I/O Interface / How Output Data Is Transmitted (7) | CONSULTED — UART transmit (false positive) |
| node01A7 | 8 Interface Hardware / Display Output Connections (2) | **USED** — F-DN13 (display output connections: analog RGB 4,096 colours; digital RGBI; monochrome 30/60/10 weights; A500 has no colour composite) |
| node01AB | H External Disk Connector Interface / Device I.D. (1) | CONSULTED — disk ID (false positive) |
| node01AC | Hard_examples/hw_examples.i (44) | **USED** — hw_examples.i (register-name equates the listings use; no hardware fact) |
| node01AD | Amiga® Hardware Reference Manual: List of Figures (8) | **USED** — list of figures (chapter 3 figure inventory, A-iv-quater) |
| node01AE | Amiga® Hardware Reference Manual: Glossary (16) | CONSULTED — glossary index |
| node01BE | Glossary / barrel shifter (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01C1 | Glossary / bitmap (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01C3 | Glossary / bitplane animation (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01CF | Glossary / collision (4) | CONSULTED — glossary entry (definition only; no register fact) |
| node01D1 | Glossary / color indirection (2) | CONSULTED — glossary entry (definition only; no register fact) |
| node01D2 | Glossary / color register (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01D3 | Glossary / color table (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01D9 | Glossary / coprocessor (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01DE | Glossary / delay (2) | CONSULTED — glossary entry (definition only; no register fact) |
| node01DF | Glossary / Denise (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01E5 | Glossary / display mode (2) | CONSULTED — glossary entry (definition only; no register fact) |
| node01E9 | Glossary / dual-playfield mode (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01EA | Glossary / Enhanced Chip Set (ECS) (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01F1 | Glossary / genlock (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node01F5 | Glossary / high resolution (Hires) (5) | CONSULTED — glossary entry (definition only; no register fact) |
| node01F6 | Glossary / hold-and-modify (HAM) (4) | CONSULTED — glossary entry (definition only; no register fact) |
| node01FE | Glossary / low resolution (Lores) (3) | CONSULTED — glossary entry (definition only; no register fact) |
| node0215 | Glossary / pixels (2) | CONSULTED — glossary entry (definition only; no register fact) |
| node0216 | Glossary / playfield (2) | CONSULTED — glossary entry (definition only; no register fact) |
| node0217 | Glossary / playfield object (3) | CONSULTED — glossary entry (definition only; no register fact) |
| node0220 | Glossary / resolution (3) | CONSULTED — glossary entry (definition only; no register fact) |
| node0225 | Glossary / scroll (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node022A | Glossary / slave (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node022C | Glossary / sprite (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node0232 | Glossary / transparent (1) | CONSULTED — glossary entry (definition only; no register fact) |
| node0235 | Glossary / video priority (2) | CONSULTED — glossary entry (definition only; no register fact) |
| node023A | Amiga® Hardware Reference Manual: J Custom Chip Pin Allocation List (1) | CONSULTED — pin list intro |
| node023C | J Custom Chip Pin Allocation List / Denise Pin Assignment (3) | **USED** — F-DN13 (Denise pins: R0-3/G0-3/B0-3 outputs, ZD background indicator, 7M and CCK inputs, no CDAC on old Denise) |
| node023F | Amiga® Hardware Reference Manual: List of Tables (20) | CONSULTED — list of tables |
| node024B | B Index (5) | CONSULTED — index page (link list) |
| node024D | Bitplanes Index (1) | CONSULTED — index page (link list) |
| node0251 | BPLCON0 Index (4) | CONSULTED — index page (link list) |
| node0252 | BPLCON2 Index (3) | CONSULTED — index page (link list) |
| node0253 | C Index (6) | CONSULTED — index page (link list) |
| node0256 | Collision Index (2) | CONSULTED — index page (link list) |
| node0257 | Color Index (4) | CONSULTED — index page (link list) |
| node0259 | Color selection Index (3) | CONSULTED — index page (link list) |
| node025F | D Index (7) | CONSULTED — index page (link list) |
| node0260 | Data-fetch Index (2) | CONSULTED — index page (link list) |
| node0263 | DMA Index (1) | CONSULTED — index page (link list) |
| node0264 | DMACON Index (1) | CONSULTED — index page (link list) |
| node0265 | Dual Playfield Index (5) | CONSULTED — index page (link list) |
| node0266 | E,F,G,H Index (6) | CONSULTED — index page (link list) |
| node0268 | Genlock Index (3) | CONSULTED — index page (link list) |
| node026A | High resolution Index (4) | CONSULTED — index page (link list) |
| node0272 | L,M,N,O Index (2) | CONSULTED — index page (link list) |
| node0275 | Memory allocation Index (2) | CONSULTED — index page (link list) |
| node0276 | Modulo Index (2) | CONSULTED — index page (link list) |
| node0277 | NTSC Index (1) | CONSULTED — index page (link list) |
| node0278 | P Index (4) | CONSULTED — index page (link list) |
| node0279 | PAL Index (1) | CONSULTED — index page (link list) |
| node027B | Playfields Index (16) | CONSULTED — index page (link list) |
| node027E | Priority Index (2) | CONSULTED — index page (link list) |
| node027F | R,S Index (1) | CONSULTED — index page (link list) |
| node0281 | Scrolling Index (2) | CONSULTED — index page (link list) |
| node0283 | Serial Shift Register Index (2) | CONSULTED — index page (link list) |
| node0284 | Sprites Index (2) | CONSULTED — index page (link list) |
| node0289 | VPOSR Index (1) | CONSULTED — index page (link list) |
| node029F | K / / Signal Description / System Control Signals (1) | CONSULTED — Zorro signals (false positive: "collision") |
| node02A0 | K / / Signal Description / Slot Control Signals (3) | CONSULTED — Zorro slot signals (false positive) |
| node02A6 | K / / Basic Zorro III Bus Cycles / Simple Bus Cycle Operation (1) | CONSULTED — Zorro cycles (false positive) |
| node02B1 | K / Signal Description / System Control Signals (1) | CONSULTED — Zorro signals (false positive) |
| node02B2 | K / Signal Description / Slot Control Signals (2) | CONSULTED — Zorro slot signals (false positive) |
| node02B9 | K / Timing / Multiple Transfer Cycle Timing (1) | CONSULTED — Zorro timing (false positive) |
| node02CC | Hard_examples/lores_playfield.asm (11) | **USED** — the lores listing (BPLCON0 $1200, BPLCON1 0, DDF $38/$D0, DIW $2C81/$F4C1, COLOR00 $0F00, COLOR01 $0FF0, $FF00FF00 stripes) — Gate 4 oracle |
| node02CD | Hard_examples/hires_playfield.asm (12) | **USED** — the hires interlaced listing (BPLCON0 $9204, modulo 80, DDF $3C/$D4, LOF-driven pointer alternation) — Gate 4 oracle for hires (interlace half deferred) |
| node02D1 | Hard_examples/HAM_playfield.asm (11) | **USED** — the HAM listing (BPLCON0 $6A00, all 32 colours black, six planes with fixed patterns) — Gate 4 oracle for HAM |
| node02D2 | Hard_examples/sprite_display.asm (14) | CONSULTED — sprite_display.asm (R0428) |
| node02DF | Hard_examples/simpleline.asm (1) | CONSULTED — simpleline.asm (R0426) |

## Findings

Field names and bit numbers below are the register summaries'
(node0022, node0092, node0093, node002E — Family B: register summary
over narrative) unless a narrative node is the only source, in which
case it is named.

### F-DN1 — The Denise register roster on the A500 and the ECS boundary

Appendix B (node0060) chip columns and codes, address order: CLXDAT
`*00E R D` (read and clear; `*` = not writable by the Copper); CLXCON
`098 W D`; DIWSTRT `08E W A`, DIWSTOP `090 W A` (**Agnus column** —
see the Family B note); BPLCON0 `100 W AD(E)`; BPLCON1 `102 W D`;
BPLCON2 `104 W D(E)`; BPLCON3 `106 W D(E)` (ECS); BPL1DAT–BPL6DAT
`& 110–11A W D` (`&` = used by DMA channel only — yet node0023 says
"They may also be written by either microprocessor", the same
DMA-usually posture BPLxPT carry); COLOR00–COLOR31 `180–1BE W D`;
DIWHIGH `1E4 W AD(E)` (ECS); DENISEID `~07C R D(E)` (ECS); STRLONG `&
*03E S D(E)`. **ECS-only, excluded by Roadmap §12:** BPLCON3 (genlock
keys, border blank/opaque, KILLEHB — node00A9), DIWHIGH (node00A8),
DENISEID (node002D), SuperHires/SHRES bit 6 and the SuperHires colour
multiplexing (node00A3, node00A4), the programmable beam registers
(node00AD). **The original Denise is the 8362** (node00A2: "The
original Denise (8362) does not have this register, so whatever value
is left over on the bus from the last cycle will be there. The
enhanced HighRes Denise (8373) will return $FC in the lower 8 bits") —
so on the reference machine a read of $07C is the window's unclaimed
placeholder, and BPLCON3/DIWHIGH writes are accept-and-discard
(R0426's ECS posture). node0022 marks BPLCON0 bits 4-7 "X"; node00A3
shows bit 6 as SHRES on ECS — an OCS write with bit 6 set has no
meaning here (stored, not consumed). **Family B note on the DIW chip
column:** Appendix A/B mark DIWSTRT/DIWSTOP `A`; Appendix C marks the
same registers `W A D` for ECS (node00A8) and node0092 lists them
among the playfield registers. The column does not constrain the
model — one chipset object decodes each register once (R0410 already
stores both halves) — and the horizontal halves are consumed by the
video model whichever chip physically compares them; recorded, no
decision rests on it.

### F-DN2 — BPLCON0 as Denise reads it (node0022, node0092, node0068)

Bit 15 HIRES ("High-resolution (70 ns pixels)"); 14-12 BPU2-0
("Bitplane use code 000-110 (NONE through 6 inclusive)"; node0068 Table
3-5: 000 "Shows only a background color; no playfield is visible", 111
"Value not used" — CC-14's gate already claims nothing); 11 HOMOD
("1 = Hold-and-modify mode (HAM); 0 = Extra Half Brite (EHB) if HAM=0
and BPU=6 and DBLPF=0 then bitplane 6 controls an intensity reduction
in the other five bitplanes"); 10 DBLPF ("Double playfield (PF1=odd
PF2=even bitplanes)"); 9 COLOR ("Composite video COLOR enable"); 8 GAUD
("Genlock audio enable (muxed on BKGND pin during vertical blanking"
— node0092: "This bit also appears on Denise pin ZD during blanking
period"); 3 LPEN, 2 LACE, 1 ERSY (each "reset on power up"); bits 7-4
and 0 "X"/"not used (make 0)". **Outlier recorded (Family B, B-iv):**
node0068's footnote "Sixth bitplane is used only in dual-playfield mode
and in hold-and-modify mode" omits EHB; node0022 and node0098 (the
register summary and the mode's own section) govern.

### F-DN3 — BPLCON1 scroll and BPLCON2 priority fields (node0022, node0092, node008B, node0088, node0159)

BPLCON1: bits 3-0 PF1H3-0 "Playfield 1 delay" (planes 1, 3, 5), bits
7-4 PF2H3-0 "Playfield 2 delay" (planes 2, 4, 6), bits 15-8 not used.
Delay is in PIXELS OF THE DISPLAY: "For each pixel of delay, the
on-screen data shifts one pixel to the right each display field. The
greater the delay, the greater the speed of scrolling. You can have up
to 15 pixels of delay. In high resolution mode, scrolling is in
increments of 2 pixels" (node0088). *(Gate 2 attempt 1, C7: the first
printing elided "each display field", which is what makes the manual's
sentence one about scroll SPEED — a program that increments the delay
every field — rather than about a static offset; the static reading,
"a delay of d shows the data d pixels further right", is the hardware
fact underneath it and Figure 3-24 states it directly.)* So the delay
unit is one LORES pixel in both modes (one hires delay step = 2 hires
pixels). The mechanism: "an extra
word of data is fetched but not immediately displayed. The extra word
is placed just to the left of the window's leftmost edge and before
normal data fetch. As the display shifts to the right, the bits in
this extra word appear on-screen at the left-hand side of the window
as bits on the right-hand side disappear off-screen." **Figure 3-24
(node02D0, opened):** 21 words fetched, a 320-bit (20-word) display
window inside them; with scroll = 0 the window shows the LAST 20 words
(the early-fetched word lies left of the window); with scroll = 15 the
window's left edge shows the early word's bits — the delay moves the
data RIGHT under a fixed window. node008B's "Always set all six bits"
is a slip for eight (recorded). BPLCON2: bit 6 PF2PRI ("Playfield 2
(even planes) has priority over (appears in front of) playfield 1 (odd
planes)"); bits 5-3 PF2P2-0, 2-0 PF1P2-0, the placements relative to
the sprite pairs (Table 7-2, node0159 — R0428 consumes; **recorded now:
"PF2P2 - PF2P0, bits 5-3, are the priority bits for normal (non-dual)
playfields"**, node0159's own "Be careful" box — a single playfield's
sprite priority is PF2P's, not PF1P's).

### F-DN4 — The colour table (node0067, node0093, node0027)

32 registers COLOR00–COLOR31 at $180–$1BE, 12 bits each: bits 11-8
red, 7-4 green, 3-0 blue, 15-12 unused ("set these to 0"); 4,096
colours; **write-only** ("Only by looking at the screen can you find
out the contents of each color register"); "COLOR00 is always reserved
for the background color. The background color shows in any area on
the display where there is no other object present and is also
displayed outside the defined display window, in the border area."
node0027: "One of these registers at a time is selected (by the
BPLxDAT serialized video code) for presentation at the RGB video output
pins" — the lookup is Denise's, per pixel.

### F-DN5 — BPLxDAT is the parallel-to-serial buffer, loaded by the BPL1DAT write (node0023, F-BP12)

"These registers receive the DMA data fetched from RAM by the bitplane
address pointers described above. They may also be written by either
microprocessor. They act as a six-word parallel-to-serial buffer for
up to six memory bitplanes (x=1-6). **The parallel-to-serial conversion
is triggered whenever bitplane #1 is written, indicating the completion
of all bitplanes for that word (16 pixels). The MSB is output first,
and is, therefore, always on the left.**" This meets the frozen fetch
tables exactly: in R0410's transcription of Figures 6-11/6-12 (F-BP12,
`k_bpl_cell_plane_lores` = {–, 4, 6, 2, –, 3, 5, 1}, `_hires` = {4, 2,
3, 1}) **plane 1 is the LAST cell of every fetch unit**, so the DMA's
own BPL1DAT landing is the trigger the sentence describes. A CPU or
Copper write of BPL1DAT triggers the same conversion (the register is
one), which is how a display without bitplane DMA can be produced
word by word.

### F-DN6 — Pixel clock, line geometry, position units (node0022, node012B, node0063, node006F, node0070, node004C, node00B2)

HIRES pixels are 70 ns (node0022); a colour clock is "approximately
280 ns" (node012B, R0426 F-BL8) — **four hires or two lores pixels per
colour clock**; "In low resolution mode, the normal playfield has a width of 320
pixels. High resolution mode gives finer horizontal resolution -- 640
pixels in the same physical display area" (node0063; Figure 3-2's
two-column caption says the same).
The display window's horizontal resolution "is one low resolution
pixel" (node006F), "always interpreted in low resolution,
non-interlaced mode" (node0070); the Copper's horizontal resolution
"corresponds to 4 pixels in low resolution and 8 pixels in high
resolution" (node004C — one Copper unit = 2 CCK, consistent); sprite X
positions "can be at any pixel on the screen from 0 to 447" in lores
pixels (node00B2), with the example window "from pixel 64 to pixel
383" (an offset the chapter uses loosely; F-DN8's $81 is the register
value). **So the machine's horizontal position unit for video is the
lores pixel = half a colour clock: lores pixel p sits at colour clock
p/2, its second half when p is odd.** Line length: PAL 227 CCK = 454
lores positions (node004C: "In PAL, they are all 227 long"); NTSC
alternates 227/228 and "The display sees all these lines as 227 1/2
color clocks long" — recorded, F-DN16.

### F-DN7 — From fetch to pixel: 8.5 colour clocks (lores) / 4.5 (hires) after the fetch unit starts; 1.5 after BPL1DAT lands in both modes (node0072, F-BP2, F-BP12)

node0072: "The hardware requires some time after the first data fetch
before it can actually display the data. As a result, there is a
difference between the value of window start and data-fetch start of
4.5 color clocks. The normal low resolution DDFSTRT is ($0038). The
normal high resolution DDFSTRT is ($003C). Recall that the hardware
resolution of display window start and stop is twice the hardware
resolution of data fetch" — followed by the two fractions drawn on the
page, $81 over 2 minus 8.5 = $38 and $81 over 2 minus 4.5 = $3C. The
manual's own arithmetic places the first displayed pixel of the first
fetched word at colour clock $81/2 = 64.5 = DDFSTRT + 8.5 (lores) or +
4.5 (hires) — the relation ADR-0026 D3 already used to anchor the fetch
units (its "lead asymmetry"). Combined with F-BP12's cell order, the
unit's BPL1DAT cell is unit + 7 (lores) or unit + 3 (hires), so **the
first pixel of a word is displayed 1.5 colour clocks — three lores
pixel periods — after its BPL1DAT lands, in both modes; consecutive
units (8 CCK lores, 4 CCK hires) abut exactly (16 pixels each)**. The
equality of the two latencies is a LABELLED INFERENCE from the two
standard pairs (the corpus states the 8.5/4.5 differences, not a
post-write latency); trigger: a hardware or Visual-derived trace of the
first pixel against the BPL1DAT write. BPLCON1's delay adds 0–15 lores
pixels to that (F-DN3).

### F-DN8 — The display window (node006F, node0070, node0071, node0083, node0084, node0085, node002E, node0067)

DIWSTRT: bits 15-8 VSTART V7-V0, 7-0 HSTART H7-H0, "vertically
restricted to the upper 2/3 of the display (V8=0) and horizontally
restricted to the left 3/4 of the display (H8=0)"; DIWSTOP: VSTOP V7-V0
with "V8=/=V7" ("forcing the MSB of the stop position to be the
complement of the next MSB" — node0071) and HSTOP with H8=1 ("the HSTOP
value you write is the actual value minus 256"). Table 3-9: VSTART
$00–$FF, HSTART $00–$FF, VSTOP $80–$7F (= $17F), HSTOP $00 (= $100)–$FF
(= $1FF). Normal: DIWSTRT $2C81 (both standards), DIWSTOP $F4C1 NTSC /
$2CC1 PAL. Resolution: vertical one line, horizontal one lores pixel
(node006F). "Adjustment of display window size affects the entire
display area, including the border and the sprites, not just the
playfield. You cannot display objects outside of the defined display
window" (node006F) — outside it the border shows COLOR00 (node0067).
The VERTICAL halves already gate the fetch (R0410, node002C); the
HORIZONTAL halves have been stored-not-consumed since R0410 and are
consumed by this release. node0085: vertical blanking 0–$1D (PAL) and
horizontal blanking limit the DISPLAYABLE video to 283 lines / 368
lores pixels — presentation facts (what a monitor shows), not
Denise's: the representation carries every position the beam
traverses. Sprites are "inside" the window's clipping too — R0428.

### F-DN9 — Single-playfield colour selection (node0063, node006D, node0095, node0096, node0069)

The bits of a pixel across the planes form a binary number, plane 5
the most significant ("Values in the highest numbered bitplane have
the highest significance"; Figure 3-4: planes 5..1 = 1 1 0 0 / 1 0 1 0
/ 1 0 0 1 / 0 1 1 1 / 0 0 1 0 give COLOR28, 18, 11, 6 for the four
pixels), which selects the colour register (Table 3-17, lores, planes
5,4,3,2,1 → 0..31; a plane above BPU contributes 0, node006D's
one-plane playfield: 0 = COLOR00, 1 = COLOR01). Hires: "you can have up
to four bitplanes in the playfield and, therefore, up to 16 colors"
(node0069; Table 3-18 planes 4,3,2,1 → 0..15). In hires the fetch
pattern has cells for planes 4, 2, 3, 1 only (F-BP12), so planes 5 and 6
are never REFILLED by DMA and, unless the processor writes their
latches, contribute 0 — the 16-colour limit EMERGES from the fetch
pattern; Denise itself serializes all six latches in both resolutions
(*Gate 2 attempt 1 C1 / attempt 2 observation: the first wording,
"never receive data in hires", was contingent, not structural; ADR-0037
D4 pins the register-level behaviour*).

### F-DN10 — Dual playfield (node0078–node007C, node0095, node0096, Figure 3-12)

DBLPF = 1: "all odd-numbered bitplanes are grouped together and all
even-numbered bitplanes are grouped together" (node007C); PF1 = planes
1, 3, 5 with plane 5 most significant, PF2 = planes 2, 4, 6 with plane
6 most significant (node007A); Tables 3-10/3-11: PF1 code 000 =
"Transparent mode", 001–111 = COLOR1–COLOR7; PF2 code 000 =
"Transparent mode" ("Selects 'transparent' mode instead of selecting
color register 8"), 001–111 = COLOR9–COLOR15; hires: two planes each,
PF1 codes 01–11 → COLOR1–3, PF2 → COLOR9–11 (Table 3-12/3-18). "In
dual-playfield mode, one playfield is displayed directly in front of
the other"; PF2PRI = 1 puts PF2 in front, PF2PRI = 0 PF1 (node007B);
"Combination 000 selects transparent mode, to show the color of
whatever object (the other playfield, a sprite, or the background
color) may be 'behind' the playfield." **Figure 3-12 (node02CE,
opened):** two playfields of "1, 2 or 3 bitplanes" each composited on
one screen, legend "The background color shows through where there are
transparent sections of both playfields." So the per-pixel rule for
R0427 (no sprites): front playfield's colour if its code ≠ 0, else the
back playfield's if its code ≠ 0, else COLOR00.

### F-DN11 — Hold-and-modify (node008F, node0097, node0095, node02D1)

Active when — node008F's four bullets — "Bit HOMOD, bit 11, is 1",
"Bit DBLPF, bit 10, is 0 (single-playfield mode specified)", "Bit
HIRES, bit 15, is 0 (low resolution mode specified)", "Bits BPU2, BPU1,
and BPU0 - bits 14, 13, and 12, are 101 or 110 (five or six bitplanes
active)". Rule: "If the 6-5 bit combination from planes 6
and 5 for any given pixel is 00, normal color selection procedure is
followed. Thus, the bit combinations from planes 4 - 1, in that order
of significance, are used to choose one of 16 color registers
(registers 0 - 15). If only five bitplanes are used, the data from the
sixth plane is automatically supplied with the value as 0. If the 6-5
bit combination is 01, the color of the pixel immediately to the left
of this pixel is duplicated and then modified. The bit combinations
from planes 4 - 1 are used to replace the four "blue" bits in the
corresponding color register." — and likewise for 10: "the four "red"
bits", for 11: "the four "green" bits". Table 3-19 agrees (01 "Hold
green and red B = Bitplane 4-1 contents"; 10 R; 11 G). **Outlier recorded (B-iv):** node0097 opens
"This mode is in effect only if bit 10 of BPLCON0 = 1" — bit 10 is
DBLPF, which must be 0; node008F's four conditions and node0022's bit
map govern. The HAM listing (node02D1): BPLCON0 $6A00 (BPU 6, HOMOD),
all 32 colour registers black, planes filled with $55555555, $33333333,
$0F0F0F0F, $00FF00FF, $CF3CF3CF, $3CF3CF3C — a Gate 4 oracle whose
every pixel is computable from the rule above (the record does not
precompute it; Gate 3's test does, from the rule, and the review checks
the rule). Silences: what "the pixel immediately to the left" is for the
first pixel after the border, and what happens when HOMOD is set with
the conditions unmet — conventions C-DN2, C-DN3.

### F-DN12 — Extra half-brite (node0098, node0022)

"To use EHB mode, you must set up six bitplanes. Then set BPU=6 … Set
HOMOD=0 (bit 11) and DBLPF=0 (bit 10). In this mode, the information in
bitplane 6 controls an intensity reduction in the other 5 bitplanes.
The color register output selected by the first five bitplanes is
shifted to half-intensity by the sixth bitplane. This allows 64 colors
to be displayed at one time instead of the usual 32." The arithmetic of
"shifted to half-intensity" is not printed: each 4-bit component
shifted right by one (the word "shifted") is the reading adopted —
convention C-DN4 with a hardware trigger. In hires EHB cannot arise
(no fetch cells for planes 5-6, F-DN9). ECS's KILLEHB (node00A9) is
excluded.

### F-DN13 — Bits and pins with no effect on the RGB output (node0076, node0092, node0022, node023C, node01A7, node0042)

COLOR_ON (bit 9): "The color burst enable does not affect the RGB video
signal. RGB video is correctly generated regardless" (node0076; the
A500 "cannot generate color composite output"). GAUD (bit 8): genlock
audio, "appears on Denise pin ZD during blanking period". ERSY (bit 1):
"HSYNC, VSYNC pads become inputs" — genlock sync, no genlock in the
reference configuration. LPEN (bit 3): Francesco's row. The Denise pins
(node023C): R0-R3, G0-G3, B0-B3 outputs — 12 bits, the colour register
width; ZD* "Background indicator" output (the genlock overlay key: the
background/border pixels); 7M and CCK clock inputs; BURST*, /CSYNC. The
23-pin connector (node01A7) carries analog RGB (4,096 colours) and a
digital RGBI form; the A500's monochrome jack mixes 30/60/10 % R/G/B.
STRLONG (node0042) is a Denise strobe ("identification of long
horizontal line", NTSC's 228-CCK lines) — no register state; the
machine's line length is the timing's (ADR-0020 profiles), and the
representation follows the timing. All of these: stored where they are
register bits, no effect on the Display Representation, recorded.

### F-DN14 — Mid-line register writes are ordinary (node0004, node0053, node0054, node004C)

The Copper "allows changes to most of the special purpose registers in
synchronization with the position of the video beam. This allows such
special effects as mid-screen changes to the color palette, splitting
the screen into multiple horizontal slices each having different video
resolutions and color depths … The coprocessor can trigger many times
per screen, in the middle of lines" (node0004). node0054's complete
list reloads COLOR00–COLOR03 at line 150 and sets BPLCON0 by MOVE;
node0053 changes sprite colours between two uses of one sprite
channel. The Copper's horizontal resolution is 4 lores pixels
(node004C). **No source states the latency between a write landing in
COLORxx/BPLCON0/1/2 and its first affected pixel** — convention C-DN1
(A-v: what the sources DO state is that the change is beam-synchronous
to Copper resolution).

### F-DN15 — The machine-visible effects of pixel generation (node015B, node015C, node015D, node0025, node0026, node0159, node0067) — the Gate 2 publication-boundary facts

(1) **Collisions are machine-visible and planar.** "The video output is
formed when the input data from all of the bitplanes and the sprites is
combined into a common data stream for the display. For each of the
pixel positions on the screen, the color of the highest priority object
is displayed. Collisions are detected when two or more objects attempt
to overlap in the same pixel position. This will set a bit in the
collision data register" (node015B). CLXDAT `$00E` is read-and-clear
(node0026, node015C); its 15 bits pair the two playfields (odd/even
enabled planes) and the four sprite pairs; "collision detection does
not change when you select either single- or dual-playfield mode.
Collision detection depends only on the actual bits present in the
odd-numbered or even-numbered bitplanes" (node015C); CLXCON `$098`
enables planes (ENBPx) with match values (MVBPx) and includes odd
sprites (ENSPx); "If all bitplanes are excluded (disabled), then a
bitplane collision will always be detected" (node015D). Collision is a
function of the planar bits at each pixel position, not of colour —
the annex's condition 1 (pixel-exact) and its planar-domain premise
are what the corpus says. **R0429 implements it; R0427 must not
foreclose it: the per-pixel playfield codes (PF1 and PF2 bits, before
colour lookup) must exist at pixel resolution in the authoritative
domain.** (2) **Priority is NOT machine-visible.** Nothing in CLXDAT
depends on which object won; priority only selects "the color of the
highest priority object" — a presentation fact readable by no
register. Exec v1.4 §18.3's sentence "sprite priority resolution
likewise feeds machine state" is NOT supported by the corpus and is
corrected here for Gate 2: priority must still be resolved in the
machine because the emitted colour is the machine's video state
(§19.3), not because software can read it. (3) **Colour registers are
write-only** (node0067), DENISEID does not exist on the 8362 (F-DN1),
BPLxDAT are write-only — no register reads back Denise's state. (4)
**The light pen** (LPEN/VPOSR latch) is the only other machine-visible
consequence of the beam and it is out of scope (Francesco's row).

### F-DN16 — NTSC's half colour clock (node004C)

"Every other line is a long line (228 color clocks, 0-$E3), with the
others being 227 color clocks long. In PAL, they are all 227 long. The
display sees all these lines as 227 1/2 color clocks long, while the
Copper sees alternating long and short lines." The reference machine
is PAL (Manifest §10.2); the NTSC profile's alternating line lengths
are ADR-0020's, and the representation simply has 227 or 228 colour
clocks of positions per line as the timing says — the half-clock
"display" view is a monitor-side fact. Recorded for the Platform
Output milestone.

### F-DN17 — When there is no playfield data (node0068, node0075, node0170, node0023, node00BE)

BPU = 0: "Shows only a background color; no playfield is visible"
(node0068). Bitplane DMA is turned on by BPLEN ("You start playfield
display by making certain that the bitplane pointers are set and
bitplane DMA is turned on", node0075; DMACON bit 8 "Bitplane DMA
enable", node0170 — the whole statement). With BPU ≠ 0 and no BPL1DAT
write arriving (BPLEN off, or the beam outside the DDF window) the
corpus states nothing about what the serializers emit; the only
"turned off mid-display" statement in the corpus is node00BE's and it
is about SPRITES ("the system will continue to display the line of
sprite data that was most recently fetched. This causes a vertical bar
to appear on the screen") — R0428's. For the playfield: convention
C-DN5.

## Family B — conflicts and outliers, resolved on the record

| item | sources | resolution |
|---|---|---|
| HAM's controlling bit | node0097 "bit 10 of BPLCON0 = 1" vs node0022/node0092/node008F HOMOD = bit 11, DBLPF (bit 10) = 0 | register summary + the mode's own section win; node0097 is a slip (B-ii) |
| Plane 6's uses | node0068 "only in dual-playfield mode and in hold-and-modify mode" vs node0022/node0098 EHB | register summary wins; node0068's list is incomplete (B-iv, recorded) |
| Table 3-17's HAM column row 6 | prints "00110 0100 110 6" — 0100 is row 4's code | a typo; the column is planes 4-1 of the 5-bit code (B-ii, the surrounding rows and node008F) |
| DIWSTRT/DIWSTOP chip column | Appendix A/B "A" vs Appendix C "A D" (ECS) and node0092's playfield summary | no model consequence (one decode, both halves stored since R0410; the horizontal compare belongs to the video model) — recorded, not adjudicated |
| BPLCON1 "Always set all six bits" | node008B vs the eight bits it then names (3-0 and 7-4) | a slip for eight (B-ii) |
| Sprite priority bits for a single playfield | node0159's "Be careful" (PF2P2-0 for non-dual playfields) — no dissent | R0428 constraint, carried |
| Exec v1.4 §18.3 "priority feeds machine state" | no AHRM support (F-DN15) | corrected as an input to Gate 2; the Exec document is advisory (Roadmap "Already in hand") |
| node00B2's "pixel 64 to pixel 383" window | vs DIWSTRT $81 | chapter 4 counts from its own origin ("add its left offset"); the register values of F-DN8 govern positions |
| node007A "Bits from PLANE 0 have the lowest significance" | vs the same node's "bitplanes 1, 3, and 5" | a slip for PLANE 1 (there is no plane 0); the ADR uses planes 1/3/5 (*attempt-1 observation*) |
| node0060's terminal rows "RESERVED 1110X" / "RESERVED 1111X" | an address column of three hex digits elsewhere | the rows are address-BIT PATTERNS covering $1C0–$1FE, not literal offsets — the only reading that fits R0416's twelve-unlisted-offsets count ($1E6–$1FC unlisted, $1FE listed as NO-OP(NULL)); a later release should not look for a literal "$1E6" row (*Gate 2 attempt 3 observation*) |
| node0072's prose "a difference between the value of window start and data-fetch start of 4.5 color clocks" | vs its own arithmetic three lines below ($81/2 − 8.5 = $38 lores; $81/2 − 4.5 = $3C hires) | the arithmetic governs (a worked example over a gloss, B-ii): 8.5 in lores, 4.5 in hires — F-DN7 derives from the arithmetic; the prose states only the hires figure (*Gate 2 attempt 4 C5*) |
| node02CD's comments "Write 400 lines of data" / "Write 20 long words per line" | vs its code `MOVE.W #400,d1 … MOVE.W #20,d0 … DBRA` (DBRA runs N+1 times: 401 blocks of 21 long words = 84 bytes) | the CODE governs (an executable listing over its own comment, B-ii); the same off-by-one makes node02CC's and node02D1's fills 2,001 long words and node02D1's colour loop 33 writes — harmless there, load-bearing for the hires oracle (*Gate 2 attempt 2, B1*) |

## Conventions — silences named, each with owner R0427/its ADR and a trigger

| id | convention (proposed for the ADR) | what the corpus DOES say adjacent | trigger |
|---|---|---|---|
| C-DN1 | a COLORxx / BPLCON0 / BPLCON1 / BPLCON2 / DIWSTRT / DIWSTOP / BPLxDAT write takes effect from the first pixel emitted after it lands (the write's own colour clock for a Copper MOVE, the next for a CPU access — the tick order R0426's C-BL18 established) | changes are beam-synchronous to Copper resolution (F-DN14); nothing about pixel-level latency | a hardware trace of a mid-line COLOR change against the beam |
| C-DN2 | HAM's "pixel immediately to the left" is the last colour the machine emitted, border pixels included — the hold register is the previous emitted colour with no extra state and no reset (*Gate 1 refinement: the record first wrote "starts each line at COLOR00"; ADR-0037 D4 drops the per-line reset — it is a consequence of the border preceding the window under a standard DIW, not a rule, and a window reaching the line's end would make it false*) | node008F defines the rule per pixel; the border is COLOR00 (node0067) | a hardware pixel dump of a HAM line whose first window pixel modifies |
| C-DN3 | HOMOD = 1 with HIRES = 1, DBLPF = 1, or BPU < 5: HAM is not active and selection is the normal (or dual-playfield) rule with the planes present | node008F lists the four conditions that "must be set for hold-and-modify mode to be active" | a hardware result for HOMOD with HIRES or BPU 4 |
| C-DN4 | EHB half-intensity = each 4-bit component shifted right by one | "shifted to half-intensity" (node0098) | a hardware measurement of an EHB colour |
| C-DN5 | a serializer that receives no BPL1DAT reload runs dry: after its 16 pixels it emits 0 for every plane (colour code 0 = background/transparent) until the next load; so BPLEN off with BPU ≠ 0, or the window open before the first fetched word, shows COLOR00 | the conversion "is triggered whenever bitplane #1 is written" (node0023); no statement about the un-reloaded case; node00BE's bar is sprites' | a hardware capture of a BPLEN-off display with BPU ≠ 0 (the known "vertical bars" lore is NOT a source) |
| C-DN6 | reset: every Denise register 0 — LPEN/LACE/ERSY sourced ("reset on power up"), COLORxx, BPLCON1/2 and the serializers conventional | node0022's three reset statements | a source stating a non-zero reset value |
| C-DN7 | a BPL1DAT write while a word is still being serialized replaces the serializers' content from the write's own trigger point (same 1.5 CCK latency) | node0023's trigger sentence | a hardware trace of a CPU-written BPL1DAT mid-word |
| C-DN8 | the Display Representation's SHAPE (per-line buffer vs frame buffer; pixel = 12-bit RGB at hires resolution, plus the planar codes R0429 needs) is Gate 1's decision, recorded as a convention of the model, not of the hardware | Manifest §21.3 names the stage; Exec v1.4 §18.3 leaves the cut to Gate 2 | Gate 2 |
| C-DN9 | BPLCON1 delay in hires = value × 2 hires pixels (the unit is a lores pixel) | node0088 "In high resolution mode, scrolling is in increments of 2 pixels" | a hardware trace of hires scroll |

F-DN7's 1.5-CCK latency is a labelled inference, kept with the finding
and its own trigger rather than listed here.

## Inherited items, disposed

- **F-SP11 partial order** — honoured: this release is the playfield
  serializer + colour; R0428 sprite serializers/priority/merge; R0429
  collisions. The per-pixel planar codes are kept available for R0429
  (F-DN15).
- **Sprite stored-not-consumed state** — untouched; R0428.
- **The $DFF180 witness** (`test_agnus_skeleton.c:1072`) — COLOR00
  becomes a live WRITE register; the witness moves to a permanently
  unclaimed offset per the convention its register row names.
- **BPLCON0 dowry** — HIRES/BPU consumed by Agnus already; HOMOD, DBLPF
  consumed here; COLOR, GAUD, ERSY stored, no effect (F-DN13); LPEN
  Francesco's; LACE the interlace release's.
- **DIW horizontal halves** — consumed here (F-DN8).
- **BPLxDAT** — consumed here (F-DN5); still CPU-writable.
- **CC-24** — no interaction (no DMA in this release).
- **I-6 / LACE** — untouched; interlace timing is its own release.
- **node00BE's DMA-off bar** — a sprite fact, R0428's (F-DN17).
- **Exec v1.4 §18.3 / Annex A.1 VERIFY items** — answered in F-DN14
  and F-DN15: mid-line-effective registers are COLORxx, BPLCON0/1/2,
  DIWSTRT/DIWSTOP (the window is compared every pixel — *Gate 2 attempt
  4 C2*, attempt 3's C3 carried into the record) and BPLxDAT (all by
  Copper MOVE or CPU write, at Copper resolution or finer); the machine-visible effect is collision alone (planar,
  CLXCON-configured, pixel-exact); priority is not machine-visible;
  the data the display uses is BPLxDAT as latched (a copy by
  construction — the annex's condition 2).

## Release cut (decided)

**R0427** = the playfield serializer and colour path from BPLxDAT to a
12-bit colour per pixel position, both resolutions, single and dual
playfield, HAM, EHB, BPLCON1 scroll, the horizontal display window and
the border, plus the machine's Display Representation and its test
interface; **no sprite pixels, no collisions.** Justification: it is
the F-SP11 order's first element; it is observable on its own (the
three listings are single-playfield programs; the HAM listing is a
complete oracle); it leaves R0428 a defined merge point (the per-pixel
playfield code and colour, the PF2PRI order) and R0429 a defined input
(the per-pixel planar codes). **R0428** = sprite serializers,
comparators, attach, the BPLCON2 placements, the merge. **R0429** =
CLXCON/CLXDAT. **Interlace** (LACE, LOF, I-6) = its own release, placed
by the milestone flow after R0429 (it touches Agnus's frame length and
the Copper's field alternation more than Denise).

## Dependency analysis — model policy (decided once)

Genuinely new architecture, on three counts: (1) the machine's first
pixel producer — a per-colour-clock participant that emits two or four
pixels per CCK and consumes registers the Copper writes mid-line; (2)
new machine state of a new kind, the Display Representation, whose
shape and size (a line of 908 hires positions × 12-bit colour, or a
whole 312-line frame) and whose place in `am_machine_t`'s determinism
suites is an architectural decision; (3) Exec v1.4 §18.3's
publication-boundary question, assigned to this Gate 2 by a ratified
planning document. **Gate 2 → Opus (`gate-architecture-review`), Gate 3
→ Opus (`gate-new-mechanism-implementation`)**, per the Gate Model
Policy, decided here and not re-decided per Gate.

## What the ADR (Gate 1) must decide

D1 state (serializers per plane, the hold/pipeline for F-DN7's
latency, the HAM hold register, the colour table, the horizontal window
comparators, the Display Representation); D2 decode ($102, $104,
$180–$1BE live; $106/$1E4/$07C untouched placeholders); D3 the
per-colour-clock pixel engine (2/4 pixels, BPL1DAT trigger, 1.5-CCK
latency, delay, window, dry serializers); D4 colour selection (single,
dual, HAM, EHB) with the planar codes retained for R0429; D5 the Display
Representation's shape, ownership and test interface — and the Gate 2
publication-boundary decision it enables (facts: F-DN14, F-DN15); D6
ordering in `am_chipset_tick` (after `bpl_tick` and the Copper, so a
same-CCK Copper MOVE lands before the pixels — C-DN1); D7 the
conventions C-DN1–C-DN9 with owners/triggers; D8 Gate 3 bounds and Gate
4 obligations (the three listings; Figure 3-4's four pixels; Tables
3-10/3-11/3-17/3-18/3-19; Figure 3-24's two scroll positions; a
mid-line COLOR change; C-15-style invariance).
