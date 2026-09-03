# R0429 (Denise collisions) — Gate 0 research record

**Status:** COMPLETE 2026-09-03. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Custom Chipset —
the Denise phase's last element (R0427 playfield, R0428 sprites frozen
the same day).

**Model in force for this step:** the session model — no project pin.

## Scope researched

The collision hardware on OCS Denise: what a "collision" is, which
objects can collide (the two planar playfields, the four sprite pairs),
how CLXCON selects planes, match values and odd sprites, what CLXDAT's
fifteen bits mean and how they clear, whether the display window or
priority or the display mode affect it, and who can read it.

## The sweep (A-i)

Corpus: the 745-node AHRM mirror (`ahrm_full/`, `corpus_flat.txt`).
Body-text sweep (tags stripped, entities decoded, `<title>` included,
case-insensitive): `CLXCON|CLXDAT|collision|collide|ENSP|ENBP|MVBP|overlap`.
**45 of 745 nodes** have body hits; every one is dispositioned below.
**A-iv-quater:** no figure of the corpus concerns collision: node01AD's
chapter-7 figures are 7-1 (node0156), 7-2 (node0158, whose image twin
node02E2 was opened at R0427), 7-3 (node0159) and 7-4 (node016F) — all
inline ASCII in their own nodes (*Gate 2 attempt 1, C8* corrected this
sentence's first form), none about collision; the USED nodes link to no
image node. Inherited sources re-read: node0060's legend
("*" = not writable by the Copper), R0427's F-DN15, R0428's F-DS10.

## Disposition of all 45 nodes (A-ii)

| node | title (body hits) | disposition |
|------|-------------------|-------------|
| node0001 | Amiga® Hardware Reference Manual: Preface (1) | CONSULTED — preface |
| node0004 | 1 / Components of the Amiga / The MC68000 and the Amiga Custom Chips (3) | **USED** — F-CX1 ("Dynamically controllable inter-object priority, with collision detection") |
| node0011 | Amiga® Hardware Reference Manual:A Register Summary Alphabetical Order (2) | CONSULTED — Appendix A index |
| node0025 | A Register Summary / CLXCON (35) | **USED** — F-CX2 (CLXCON bit map; "Disabled bitplanes cannot prevent collisions … collisions will be continuous") |
| node0026 | A Register Summary / CLXDAT (5) | **USED** — F-CX3 (CLXDAT "read and clear"; the fifteen bits; "Playfield 1 is all odd-numbered enabled bitplanes. Playfield 2 is all even-numbered enabled bitplanes") |
| node002A | A Register Summary / COPINS (1) | CONSULTED — COPINS (false positive) |
| node0048 | 2 Coprocessor Hardware / About the Copper (1) | CONSULTED — Copper overview (mentions collision detection generically) |
| node0060 | Amiga® Hardware Reference Manual: B Register Summary Address Order (4) | **USED** — F-CX4 (chip columns: CLXDAT `*00E R D` — "*" = not writable by the Copper; CLXCON `098 W D`) |
| node0063 | 3 / About Amiga Playfields / How Amiga's Video Display is Produced (1) | CONSULTED — playfield basics |
| node008E | 3 / Advanced Topics / Interactions Among Playfields and Other Objects (2) | CONSULTED — pointer to chapter 7 ("playfields can collide with (overlap) the sprites or each other") |
| node00A9 | C / ECS Hardware and the Graphics Library / Genlock Extensions (1) | CONSULTED — ECS genlock (false positive) |
| node00AE | Amiga® Hardware Reference Manual: 4 Sprite Hardware (1) | CONSULTED — chapter 4 intro |
| node00C1 | 4 Sprite Hardware / Moving a Sprite (4) | CONSULTED — sprites "can collide with each other or with either of the two playfields" — pointer to chapter 7 |
| node00C4 | 4 Sprite Hardware / Reusing Sprite DMA Channels (1) | CONSULTED — reuse (false positive: "overlap") |
| node00C5 | 4 Sprite Hardware / Overlapped Sprites (6) | CONSULTED — overlapped sprites (R0428) |
| node00D1 | 4 / Color Registers / Interactions Among Sprites and Other Objects (2) | CONSULTED — pointer to chapter 7 |
| node0120 | 6 Blitter Hardware / Descending Mode (1) | CONSULTED — blitter (false positive) |
| node0121 | 6 Blitter Hardware / Copying Arbitrary Regions (1) | CONSULTED — blitter (false positive) |
| node0126 | 6 Blitter Hardware / Zero Flag (3) | CONSULTED — the blitter zero flag "is often useful for collision detection" — a SOFTWARE technique, not this hardware (R0426) |
| node0127 | 6 Blitter Hardware / Pipeline Register (2) | CONSULTED — blitter (false positive) |
| node0154 | Amiga® Hardware Reference Manual: 7 System Control Hardware (2) | CONSULTED — chapter 7 intro |
| node0157 | 7 / Video Priorities / How Sprites are Grouped (1) | **USED** — F-CX5 ("For playfield priority and collision purposes only, sprites are treated as four groups of two sprites each") |
| node0159 | 7 / Video Priorities / Setting the Priority Control Register (1) | CONSULTED — priority (R0428) |
| node015A | 7 System Control Hardware / Collision Detection (10) | **USED** — F-CX1 (the three kinds of collision; playfield animation) |
| node015B | 7 / Collision Detection / How Collisions are Determined (5) | **USED** — F-CX1 ("Collisions are detected when two or more objects attempt to overlap in the same pixel position. This will set a bit in the collision data register") |
| node015C | 7 / Collision Detection / How To Interpret the Collision Data (13) | **USED** — F-CX3 (Table 7-3; read-only, cleared after read; odd sprites only if enabled; "collision detection does not change when you select either single- or dual-playfield mode … depends only on the actual bits present in the odd-numbered or even-numbered bitplanes") |
| node015D | 7 / Collision Detection / How Collision Detection is Controlled (43) | **USED** — F-CX2 (Table 7-4; enable and match bits; "If all bitplanes are excluded (disabled), then a bitplane collision will always be detected"; write-only) |
| node01AC | Hard_examples/hw_examples.i (2) | CONSULTED — hw_examples.i equates |
| node01AD | Amiga® Hardware Reference Manual: List of Figures (1) | CONSULTED — list of figures (no collision figure) |
| node01AE | Amiga® Hardware Reference Manual: Glossary (1) | CONSULTED — glossary index |
| node01CF | Glossary / collision (2) | **USED** — F-CX1 (glossary: "attempt to overlap in the same pixel position or attempt to cross some pre-defined boundary") |
| node022A | Glossary / slave (1) | CONSULTED — glossary "slave" (false positive) |
| node023F | Amiga® Hardware Reference Manual: List of Tables (2) | CONSULTED — list of tables (7-3, 7-4) |
| node024E | Blitter Index (1) | CONSULTED — index |
| node0253 | C Index (4) | CONSULTED — index |
| node0256 | Collision Index (2) | CONSULTED — collision index (pages 213–215) |
| node027B | Playfields Index (1) | CONSULTED — index |
| node0284 | Sprites Index (2) | CONSULTED — index |
| node0291 | K / Zorro II Compatibility / Changes from the A2000 Bus (1) | CONSULTED — Zorro (false positive) |
| node0299 | K / / Changes from the A2000 Bus / DMA Latency and Overlap (2) | CONSULTED — Zorro DMA overlap (false positive) |
| node029F | K / / Signal Description / System Control Signals (1) | CONSULTED — Zorro (false positive) |
| node02A0 | K / / Signal Description / Slot Control Signals (3) | CONSULTED — Zorro (false positive) |
| node02A6 | K / / Basic Zorro III Bus Cycles / Simple Bus Cycle Operation (1) | CONSULTED — Zorro (false positive) |
| node02B1 | K / Signal Description / System Control Signals (1) | CONSULTED — Zorro (false positive) |
| node02B2 | K / Signal Description / Slot Control Signals (2) | CONSULTED — Zorro (false positive) |

## Findings

### F-CX1 — What a collision is (node015B, node015A, node01CF, node0004)

"The video output is formed when the input data from all of the
bitplanes and the sprites is combined into a common data stream for
the display. For each of the pixel positions on the screen, the color
of the highest priority object is displayed. Collisions are detected
when two or more objects attempt to overlap in the same pixel position.
This will set a bit in the collision data register" (node015B). The
three uses: sprite group to sprite group, sprite group to either
playfield, playfield to playfield ("playfield animation") (node015A).
Glossary: "attempt to overlap in the same pixel position or attempt to
cross some pre-defined boundary" (node01CF). Detection is per PIXEL
POSITION and is about planar presence, not colour.

### F-CX2 — CLXCON (node0025, node015D)

$098, write-only, Denise's. Bits 15-12 ENSP7/5/3/1 "Enable sprite 7
(ORed with sprite 6)" etc.; bits 11-6 ENBP6-1 — "Enable bitplane 6 (match
required for collision)" down to bitplane 1; bits 5-0 MVBP6-1 — "Match
value for bitplane 6 collision" down to bitplane 1. "Bits 15-12 let you specify that collisions with a sprite
pair are to include the odd-numbered sprite of a pair of sprites. The
even-numbered sprites always are included in the collision detection.
Bits 11-6 let you specify whether to include or exclude specific
bitplanes from the collision detection. Bits 5-0 let you specify the
polarity (true-false condition) of bits that will cause a collision"
(node015D). **"NOTE: Disabled bitplanes cannot prevent collisions.
Therefore if all bitplanes are disabled, collisions will be continuous,
regardless of the match values"** (node0025); "If all bitplanes are
excluded (disabled), then a bitplane collision will always be detected"
(node015D). So a playfield is PRESENT for collision at a pixel iff every
ENABLED plane of that playfield carries its match value there — an AND
over the enabled planes, vacuously true with none enabled.

### F-CX3 — CLXDAT (node0026, node015C)

$00E, "Collision data register (read and clear)": "This address reads
(and clears) the collision detection register"; "The collision data
register, CLXDAT, is read-only, and its contents are automatically
cleared to 0 after it is read" (node015C). "NOTE: Playfield 1 is all
odd-numbered enabled bitplanes. Playfield 2 is all even-numbered enabled
bitplanes" (node0026). Bits (Table 7-3 / node0026): 15 not used; 14
sprite 4 (or 5) to sprite 6 (or 7); 13 sprite 2 (or 3) to 6 (or 7); 12
sprite 2 (or 3) to 4 (or 5); 11 sprite 0 (or 1) to 6 (or 7); 10 sprite 0
(or 1) to 4 (or 5); 9 sprite 0 (or 1) to 2 (or 3); 8 even bitplanes
(playfield 2) to sprite 6 (or 7); 7 to 4 (or 5); 6 to 2 (or 3); 5 to 0
(or 1); 4 odd bitplanes (playfield 1) to sprite 6 (or 7); 3 to 4 (or 5);
2 to 2 (or 3); 1 to 0 (or 1); 0 even bitplanes to odd bitplanes. "The
numbers in parentheses in Table 7-3 refer to collisions that will
register only if you want them to show up" (ENSPx). **"Notice that in
this table, collision detection does not change when you select either
single- or dual-playfield mode. Collision detection depends only on the
actual bits present in the odd-numbered or even-numbered bitplanes."**

### F-CX4 — Chip columns and access (node0060)

CLXDAT `*00E R D` — the "*" is node0060's own code: "Address not
writable by the Copper" (a read-only register the Copper's MOVE cannot
target; the Copper never reads). CLXCON `098 W D` — Copper-writable
(≥ $80, outside CDANG's gate). Both Denise's. The model's window
already has a READ-with-side-effect class (DSKBYTR, R0416's
READ_EFFECT); CLXDAT is its second member.

### F-CX5 — Pairs (node0157)

"For playfield priority and collision purposes only, sprites are
treated as four groups of two sprites each" — a pair is present at a
pixel iff its even sprite is present, or its odd sprite is present and
the pair's ENSP bit is set (F-CX2). R0428 records each channel's own
presence per period (`den_spr`, C-DS4) precisely so this OR can be
formed under CLXCON.

### F-CX6 — What the corpus does NOT say (A-v)

(a) Whether collisions register outside the display window: a SILENCE
— node015B's "on the screen" qualifies its display sentence ("For each
of the pixel positions on the screen, the color of the highest priority
object is displayed"), and its collision sentence carries no window
qualifier (*Gate 2 attempt 2, C1* corrected this record's first
reading); R0427's planar codes are 0 outside the window (border), so
playfield collisions cannot occur there; sprite-sprite overlap outside
the window → convention C-CX1. (b) The exact instant a bit becomes readable relative
to the pixel: silence → the period it occurs (C-CX2). (c) At what granularity a CPU read is ordered against collisions: the
model's `den_tick` evaluates a colour clock's four periods atomically
and a CPU access lands after the tick, so a read sees and clears the
bits as of the end of the last completed colour clock — a disclosed
divergence of granularity from per-pixel hardware, convention C-CX3
(*Gate 2 attempt 3, C2* — the first wording described a same-clock race
the architecture forecloses). (d)
Reset value: no statement → 0 (C-CX4). (e) Hires: a "pixel position" is
the playfield's finest — the evaluation runs per hires period; sprite
presence spans two periods (lores objects) — a reading of node015B's
"pixel position", not a silence (F-CX1).

*A-iv-ter, the method behind the absences above (*Gate 2 attempt 3,
C6*): each absence was re-checked on the flattened corpus (newlines
collapsed, tags stripped, entities decoded) — "attach" and "collision"
co-occur in no node but two index pages; "window"/"border" and
"collision" likewise; no "reset"/"power-up" statement occurs within a
node that names CLXCON or CLXDAT; no statement relates a CPU read's
instant to a pixel position.*

## Family B

| item | sources | resolution |
|---|---|---|
| "collisions will be continuous" (node0025) vs "a bitplane collision will always be detected" (node015D) | same rule, two phrasings | the AND over enabled planes, vacuously true — one rule |
| no figure, no listing | — | the register summaries and chapter 7 are the whole corpus for this mechanism; the Gate 4 oracles are constructed from the bit tables |

## Conventions — silences named (owner R0429/its ADR; trigger)

| id | convention (proposed) | trigger |
|---|---|---|
| C-CX1 | collisions are evaluated only where the display window is open (both operands are "on the screen"); sprite-sprite overlap outside the window does not register | hardware capture of two sprites overlapping in the border |
| C-CX2 | a bit is set in the hires period the overlap occurs and is readable from the next CPU access | hardware trace |
| C-CX3 | collision/read ordering quantised to the colour clock (the read sees and clears the bits as of the end of the last completed colour clock) — restated at Gate 2 attempt 3 | a hardware trace of a CLXDAT read landing between two pixel positions of one colour clock |
| C-CX4 | reset: CLXCON = CLXDAT = 0 | a source stating otherwise |
| C-CX5 | with DBLPF = 0 the playfield-1/playfield-2 split for collision is still odd/even planes (node015C's own statement — sourced, listed for completeness) | — |

## Inherited items, disposed

F-SP11's last element (CLXCON/CLXDAT) — this release's; ADR-0028's list
closes. C-DS4's open question (window vs collision) — decided as C-CX1.
Annex A.1 condition 1 (pixel-exact planar collision honouring CLXCON,
held open by R0427) — discharged here, in the machine. R0427's `den_code`
(planar code per period, 0 in the border) and R0428's `den_spr` (presence
per channel per period) are the inputs; nothing new is recorded per
period.

## Dependency analysis — model policy

The first pixel-derived, software-readable machine state and the
Denise window's first read-and-clear register; small in code, but it is
the machine-visible effect Exec §18.3 assigned to the authoritative
domain and the reason option (b) was chosen — **Opus for Gates 2 and 3.**

## What the ADR must decide

D1 `clxcon`, `clxdat` (u16, reset 0); D2 $098 WRITE, $00E READ_EFFECT
(read-and-clear; the Copper cannot target it — already true of every
READ class in the decode); D3 the per-period evaluation inside
`den_tick` after `den_sprites` (playfield presence per F-CX2, pair
presence per F-CX5, the fifteen bits per F-CX3, only when in_window —
C-CX1); D4 conventions; D5 bounds and obligations (the continuous case,
polarity, ENSP, read-and-clear, dual-playfield independence, Copper
unreachability, invariance of R0427/R0428 suites).
