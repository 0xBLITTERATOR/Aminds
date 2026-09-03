# Gate 2 — Architecture Review (attempt 3) — R0428 / ADR-0038

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session; attempts 1 and 2 were opened only
**after** my own findings were written, for the closure check in the
section of that name. Every in-repo fact, every AHRM quotation, every
figure and every derived number below was re-derived here — from the
745-node mirror, from my own GIF decoder, from my own sweeps of the tree.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply: this is the **Custom Chipset** milestone and that phase closed
2026-08-24 (`CLAUDE.md`, its own override section). **No fallback was
observed and none could have occurred silently** — neither settings file
carries a `fallbackModel` key.

**Effort, stated rather than assumed (§7.2).** I read both settings files
actually in force. `/home/francesco/projects/Aminds/.claude/settings.json`
carries a `permissions` block and nothing else — no model pin, no effort
key, exactly as the Gate 0 record states. `~/.claude/settings.json`
carries `"model": "opus"`, `"agentPushNotifEnabled": true` and a
`permissions` block. **Neither carries an `effortLevel` key**, so
`CLAUDE.md`'s claim that the user file "already forces `effortLevel: max`
globally" remains untrue of the files as they stand (O4 — seventh
consecutive review to record it).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `90ad797`:**
`docs/adr/0038-denise-sprites.md` (ADR-0038, Proposed, after the attempt-1
and attempt-2 remediations); `releases/R0428_Denise_Sprites/docs/research_gate0.md`;
`releases/R0428_Denise_Sprites/R0428_Denise_Sprites.md`.
**Context read:** ADR-0037 (RATIFIED), ADR-0028, ADR-0036,
`CUSTOM_CHIPSET_MILESTONE_STATE.md`, `docs/guides/GATE0_RESEARCH_PROTOCOL.md`,
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, Manifest §4.1/§6.3–§6.5/
§7.2–§7.5/§11.1/§14/§15/§16/§19.3/§21.3, Roadmap v1.3 (Custom Chipset),
`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`,
`include/aminds/am_timing.h`, `tests/check_denise_structure.sh`,
`tests/machine/test_denise_playfield.c`, `tests/machine/test_sprite_dma.c`,
`src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`.
**Primary sources re-read here:** AHRM nodes 003F, 0040, 0060, 006F,
0070, 0071, 008F, 00B1–00B5, 00B7, 00B9–00BE, 00C2, 00C6–00CF, 00D0,
0155–0159, 015B, 015C, 02D2, 02D3; **Figures 4-11 (node02D5), 4-13
(node02D6) and 7-2 (node02E2) decoded from the GIFs by a decoder I wrote
here** (`scratchpad/g2a3_gif.py`) and read as images. Emu68/WinUAE not
consulted.

---

## Verdict in one line

**PASS WITH CONDITIONS — zero blockers, eight conditions, all textual
and all inside ADR-0038, its Gate 0 record and the release document.**
This is a **recommendation for Francesco's approval, not a gate-pass**;
final authority over architecture, ADR ratification and release approval
rests with him (Manifest, *Human and AI Collaboration*; Roadmap §3).

Attempt 2's two blockers are **both properly closed** — the offset is
now 0 in every load-bearing place, and C-DS7 now has the mechanism D3
actually implements — and its six conditions are closed but for two
residues (C5, C3 below). Attempt 1's items I re-checked all hold. What
remains is one class of defect worth naming precisely: **the release now
reaches the right answer for a partly wrong recorded reason.** The
offset-0 conclusion is correct — I re-derived it independently, and on
one strand more decisively than the record does — but the record's
account of *why* chapter 4's "64" is an outlier is refuted by the
manual's own listing, and a wrong account of an outlier is exactly what
the Gate 0 protocol's rule B-iv exists to prevent from being re-opened
later. That is C1, and it changes no rule, no constant and no test
number.

---

## What is genuinely new (this Gate's own charge)

I confirm Gate 0's escalation finding independently rather than
re-litigating it. Reading `src/machine/am_chipset.c` at HEAD: nothing
merges a sprite pixel; `spr_armed`, HSTART and ATT are consumed by
nothing (`spr_vstart`'s own comment says HSTART is "deliberately NOT
derived here"); the project has no priority resolver of any kind whose
relations are non-transitive. Four surfaces are new:

1. **Eight per-channel comparator/serializer pairs clocked at LORES
   rate inside a HIRES-period pipeline.** R0427's playfield serializer
   shifts once per period in hires and once per pixel pair in lores; the
   sprite converters are *always* the latter, whatever BPLCON0 says
   (node00B5, node00CD: "The sprite resolution is independent of the
   bitplane resolution"). First participant in the machine whose rate is
   decoupled from the mode of the participant beside it.
2. **The attach mechanism** — one channel's control bit reinterpreting
   a second channel's data as one four-bit object. No prior component
   has a state element of one instance that redefines another
   instance's meaning.
3. **The video priority resolver**, whose relations are not transitive:
   node0159's own worked case is a genuine cycle (PF1 in front of the
   sprite, the sprite in front of PF2, PF2 in front of PF1 by PF2PRI),
   resolved in prose and rendered here as a rule. Every prior priority
   chain in the project (the DMA arbiter's, the interrupt chain's) is a
   total order.
4. **The sprite/window coordinate axis** — the release's one contested
   quantity, and the third Display Representation buffer (`den_spr`)
   with a third accessor pointer: the §21.3 publication surface widens
   for the first time since it was created.

---

## Endorsed — verified independently here; preserve through remediation

**E1 — The Gate 0 sweep reproduces exactly, node for node.** I re-ran
the record's own regex over the mirror with tags stripped and entities
decoded: **745 node files, 156 with body hits**. Diffed against the 156
disposition rows: **same 156 nodes, zero missing, zero extra, and every
per-node hit count identical.** Family A completeness is verified
mechanically, not by sampling. This remains the best sweep in the phase.

**E2 — The offset-0 axis is right, and I re-derived it from the corpus
before reading either prior review.** Four independent strands:
- *One beam counter, two comparators, one unit.* node0040: sprite data
  is output "whenever the beam counter equals the sprite horizontal
  position value in the SPRxPOS register"; node006F: the display
  window's "resolution of horizontal start and stop is one low
  resolution pixel" on an axis whose "coordinates begin at (0,0) in the
  upper left-hand corner of the screen", the first position "normally
  used" being $81. node00B1 puts the sprite's own X,Y on the same
  (0,0) origin "as though the display modes were low resolution and
  non-interlaced" — node0070 uses that identical phrase for DIWSTRT.
  Two comparators against one counter, values in one unit: offset 0.
- *node02D3 (`sprite_move.asm`) settles it.* I traced the program: `d2`
  runs 64…215 (151 steps each way, `EOR.B #$FE` flipping ±1) written raw
  to `$25001`, the POS byte, with CTL bit 0 = 0 in the spaceship's own
  control word ⇒ HSTART 128…430, span 128–143 … 430–445 against the
  129…448 window. Under offset 0 the ship touches the left edge (one
  pixel clipped) and stops three positions short of the right. **Under
  +65 it would sit at 193–208 on the left and 495–510 on the right — off
  a 227-CCK line entirely** (`AM_TIMING_LINE_CCK_SHORT` = 227 ⇒ 454 lores
  positions), invisible for the last part of every sweep. That is not
  "bounced around on the screen, changing direction whenever it reaches
  an edge".
- *The same program's vertical sweep is the control experiment, and the
  record does not use it.* `d3` runs 44…238 with `VSTOP = VSTART + 6`,
  so the sprite's last line is exactly **243**, the window's last line,
  and its first is exactly **44**, the window's first — on an axis where
  the offset is uncontroversially 0 ($2C = 44). The horizontal limits
  are the same program's, computed with the same care; only an offset-0
  horizontal axis makes them mean the same thing.
- *Range.* node00B2's "X value can be at any pixel on the screen from 0
  to 447" fits a 454-position line at offset 0; at +65 its top is 512,
  past the line and past the nine-bit register.

**E3 — Figure 4-13 supports F-DS2 and D3 line for line.** I decoded
node02D6.gif myself and read it: beam counter (horizontal position) →
comparator against SPRxPOS (horiz.) → `equal`; an S/R latch with **S**
from the SPRxDATA load decode and **R** from the SPRxCTL load decode;
`equal` AND the latch's Q → **L** of two parallel-to-serial converters
fed from SPRxDATA and SPRxDATB with **grounded** shift-in; output
"sprite serial video data / output to video priority". The second
`"ARM" sprite` label near the SPRxDATB load decode is present, and the
Family-B resolution (three text statements govern; the **A** write arms)
is right. The figure also settles the record's node00C8 "Y value" row:
the comparator drawn is unambiguously the horizontal one.

**E4 — D4 reproduces node0159's cyclic case; I traced every branch.**
v1 = 0, v2 = 2, PF2PRI = 1, sprite group 0: `0 < v1` false (PF1 beats the
sprite), `0 < v2` true (the sprite beats PF2). Both playfields present →
B = {PF1} → **PF1's own colour**, not R0427's combined `rgb` (which under
PF2PRI = 1 would be PF2's) — node0159 verbatim ("playfield 2 is in front
of playfield 1 … where playfield 2 is not blocked by sprites 0 through
3") and Figure 7-3 exactly. Only PF2 present → B = ∅ → the sprite ("can
fly across playfield 2"). No sprite → `rgb` → PF2. **And the
generalisation beyond the manual's case needs no convention row, which
is worth saying because "no new convention" is a conclusion here and not
an omission:** every branch of D4 is either the worked case, its mirror
(PF2PRI = 0 with the playfields swapped), or a non-cyclic case Table 7-2
and PF2PRI settle by themselves.

**E5 — Table 7-2, the "Be careful" box, Tables 4-6/4-7 and the attach
rule are quoted verbatim and applied correctly.** `g < vn` is the only
rule admitting both `000 PF1 SP01 SP23 SP45 SP67` and `100 SP01 SP23
SP45 SP67 PF1`. The unattached lookup `den_color[16 + 4k + code]` gives
17–19 / 21–23 / 25–27 / 29–31 (Table 4-6, checked row by row); the
attached lookup `den_color[16 + code4]` gives Table 4-7 including its
transparent 0000, and is correctly pair-independent. DATA = low word =
code bit 0, DATB = high word = bit 1 (node00BC's "leftmost digit" +
Table 4-1's N+2/N+3 + node00C8's "The first word is stored in SPRxDATA")
— the one thing here that is easy to get backwards, and it is right.

**E6 — The attached-pair rule genuinely needs no overlap test.**
node00C6's revert sentence ("17-19" for the lower, "20, 24, and 28" for
the higher) is exactly what the four-bit rule produces with the absent
partner's bits zero (1–3 and 4/8/12). C-DS3 generalises it to "not
present" rather than "not overlapping", which is the smaller rule and
removes one the model would otherwise have to invent. node00CE's "only
when their edges overlay one another" is the same fact from the
fifteen-colour side, and the Family-B table says so.

**E7 — C-DS9 (the HAM hold follows the playfield path) is right and
honestly argued.** I checked node008F verbatim: the literal sentence
("the color of the pixel immediately to the left of this pixel is
duplicated and then modified") is *named* as the overridden reading, and
the discriminator is the same node's placement of the hold — "the value
in the color output circuitry is held" — upstream of Figure 4-13's
"output to video priority". A convention over an overridden sentence,
with a hardware trigger, not over a silence. The mechanical half (C1 of
attempt 1: `den_line`/`den_spr` take the merged values, `den_hold` the
playfield `rgb`, pinned by a structural check) is stated and bounded,
and R0427's frozen behaviour is unchanged (no sprite armed ⇒ playfield
path = emitted), which is what makes obligation 10 achievable.

**E8 — The growth arithmetic and the assertion rule are right.**
`2 × 912 + 8 × (2 + 2 + 1 + 1)` = 1,824 + 48 = **1,872**; the current
figure in `src/hal/rpi4/main.c` is **1,317,112** (and `mmu.h` carries
it), both multiples of 8, alignment 8 by `den_hist`, predicted
1,318,984. The rule that the figure Gate 3 writes is the COMPILER's is
the right rule and is stated. I did not rebuild the struct (attempt 2
did, and got 1,318,984); nothing in my findings depends on it.

**E9 — The counts are correct.** Sixteen files define
`machine_state_equal` (counted: the sixteen test files, `am_chipset.c`
excluded); `am_chipset.c` is exactly **7,090** lines. `check_denise_structure.sh`
check (1) really does assert `spr_tick` → `den_tick` → `blt_tick` by
name against an expected string, so D8's "genuinely new checks only" is
accurate and C10a of attempt 1 is properly closed.

**E10 — The state-ownership licence is real.** node0060 gives SPRxPOS
`140 W A D`, SPRxCTL `142 W A D(E)`, SPRxDATA/DATB `144/146 W D`. The
horizontal comparison and ATT are *Denise's* half of registers Agnus
also writes; one stored copy read by `spr_tick` (vertical) and
`den_tick` (horizontal) is the hardware's own arrangement, not a
shortcut (§15.6, §14.2). D3's O7 sentence states it where it belongs.

**E11 — D6 costs nothing and is honest.** The order already holds in
`am_chipset_tick` and is already checked; promoting it to a CONSTRAINT
is a documentation change, exactly as ADR-0037 D6 predicted. No new
direct cross-engine call appears — `den_load`'s two sites remain the
project's only one (§16.3).

**E12 — The Gate 4 obligation set is testable and well chosen.** I
verified obligation 1's constants against node02D2 and node00BD:
`VSTART $6D` = 109 and `VSTOP $72` = 114 ⇒ lines 109–113; POS byte $60
⇒ HSTART 192 ⇒ **lores 192–207**, 63 pixels into the window;
`BPLCON2 $0024` ⇒ PF2P = PF1P = 100 and PF2PRI = 0; `BPLCON0 $1200` ⇒
BPU 1, lores, single playfield; bitplane filled `$FFFFFFFF` ⇒ COLOR01
`$0000`; border COLOR00 `$0008`; COLOR17/18/19 `$0FF0`/`$00FF`/`$0F0F`;
`DMACON $83A0` sets SPREN. Obligation 2's "odd sprite moved one line
down" remains an excellent choice; obligation 9b now pins C-DS7; and
obligation 8's second oracle (node02D3's own limits) is the cheapest
possible regression test for the axis — see C7 for its wording only.

---

## Blockers

**None.** Nothing in ADR-0038 as it now stands would make the machine
wrong, and nothing in it is internally contradictory in a way that would
force Gate 3 to choose. The two blockers of attempt 2 are closed on the
merits, not merely claimed (see the closure section).

---

## Conditions (apply before ratification)

### C1 — The record's account of *why* chapter 4's "64" is an outlier is refuted by the manual's own listing. Right conclusion, wrong mechanism; fix the mechanism (§7.2; protocol B-ii/B-iv)

Four places now say, in substance, that chapter 4's horizontal numbers
are halved register values — the POS byte:

- record F-DS4, strand (2): "*horizontally 64 is 129 halved, and
  node02D2's own comment … says so: 'Horizontal start * 2 in low byte' —
  chapter 4's '64' is the POS-byte figure (SH8-1 = HSTART ≫ 1), not a
  lores position*";
- the Family-B row ("*chapter 4's 'add 64' is a RECORDED OUTLIER — the
  halved (POS-byte) figure*");
- ADR D3's B1 parenthesis ("*the register value HALVED — the POS byte
  SH8-1, not a lores position*") and C-DS1's history row;
- **Gate 4 obligation 1**: "*the listing's own 'V = 65, H = 128' comment
  is the manual's halved horizontal arithmetic*".

**The manual's own listing refutes this.** node00BD and node02D2 place
the spaceship at "V = 65 and H = 128" and write `DC.W $6D60,$7200`.
Vertically: VSTART `$6D` = 109 = 65 + 44, the chapter's stated vertical
offset added to the desired position, and 44 is `DIWSTRT`'s raw `$2C`.
Horizontally: the POS byte is `$60` = **96**, and node00BA/node003F/
node00CD make that byte **HSTART bits 8-1**, so HSTART = **192** =
128 + 64. So chapter 4's "X value which will be written into the data
structure" (node00B2's "94 + 64 = 158") is **HSTART itself, in lores
pixels — not the POS byte**. Were chapter 4's numbers POS bytes, the
spaceship's comment would have to read H = 32, and its window's right
edge "pixel 383" would be HSTART 766.

**What is actually wrong in chapter 4, demonstrably:** it adds a
**halved window start** (64 ≈ `$81`/2 = 64.5) to an **unhalved sprite
axis**. The vertical twin adds the raw `$2C` = 44 and is exact — which
is precisely why the vertical case works and the horizontal one does
not. That is a unit error inside one chapter, with a visible mechanism,
and it is *stronger* evidence for offset 0 than the current text,
because it explains the anomaly instead of relabelling it.

**Remediation (bounded; no new sweep, no rule change, no number
change):**
1. Restate strand (2), the Family-B row, C-DS1's history row and the
   Alternatives entry with the account above (chapter 4's X = HSTART;
   its window offset 64 is the halved DIW start; the spaceship's
   $6D60/$7200 is the proof).
2. Replace obligation 1's parenthesis: the listing's "H = 128" is the
   chapter's *in-window* figure, and the register value 192 = 128 + 64
   is what the model displays at lores 192–207.
3. Cite node02D3's own header comment, which is the manual saying it in
   its own words and which the record does not quote: "*Once during each
   frame, VSTART is incremented (or decremented) by 1 and HSTART by
   2*" — the POS byte is HSTART/2, stated by the manual, in a node the
   record already dispositions USED.
4. Optional but cheap, and it is the strand that decides on its own:
   add node0040's "*whenever the beam counter equals the sprite
   horizontal position value*" beside node006F's "*resolution of
   horizontal start and stop is one low resolution pixel*" — two
   comparators, one beam counter, one unit.

### C2 — The Gate 0 record still directs the ADR to compare "against p − 65"

`research_gate0.md` line 565, "What the ADR must decide": "*D3 the
per-period sprite pipeline (comparison at lores resolution against
p − 65, load, shift once per lores pixel, code, attach)*". This survived
the attempt-2 B1 remediation and now contradicts the re-adjudicated
F-DS4 twelve paragraphs above it, inside the same document — the exact
shape of stale claim the project's own blast-radius rule exists to catch
(sweep every spelling; "the places I remember editing" is not a sweep).
Delete the "− 65".

### C3 — D8's swept claim-site list still misses at least one site, and it sits inside the function Gate 3 is told to edit

My own sweep of `src/`, `include/`, `tests/`, `tools/` for the R0428 /
"STORED AND NOT CONSUMED" / F-SP11 / "no sprite pixel" / release-tense
families reproduces D8's list — including attempt 2's three additions —
plus:

- **`src/machine/am_chipset.c:6183`**, inside `den_colour`'s
  dual-playfield branch: "*PF2PRI (BPLCON2 bit 6) decides which one is in
  front; **with no sprites in this release** the rule is exactly
  front-then-back-then-background.*" This is the same class D8 sweeps,
  and it is three lines above the code whose signature D8 tells Gate 3 to
  widen — an implementer will be reading it. Disposition it (reword, or
  "dated, left as written" with the reason).
- **`include/aminds/am_chipset.h:2153–2158`**, the `am_display_line_t`
  doc block: "*The machine's video state is THE LAST COMPLETED SCAN
  LINE: its 12-bit colours, its six-bit planar codes, its length and the
  line number it belongs to.*" The third buffer and third pointer make
  the enumeration incomplete. This is attempt 2's O6 in a more precise
  location; D8's header bullet lists the struct's new field but not this
  paragraph.

Neither is a behaviour change; both are one-line dispositions. D8 calls
its list "exhaustive", and this is its third consecutive attempt with a
residue, so state in the bullet how the list was produced (the exact
patterns swept) as well as what it found — a claim about a sweep should
be reproducible the way E1's is.

### C4 — C-DN8, the convention that *defines* the Display Representation, is not in the Amends list although R0428 makes its text incomplete

ADR-0037's D9 row and the live register's row both read "*the Display
Representation is the last completed line, double-buffered, **colour +
planar code per hires period**, borrowed until the next line
boundary*". R0428 makes it colour + planar code + sprite presence, and
the accessor's pointers three. ADR-0038's Amends header names ADR-0037
"D5/D6" and C-DN2, and D8's annotation bullet names "D5 buffer/accessor,
D6 constraint, C-DN2 refinement, step 6's one-assignment change" — the
convention ROW is D5's own index entry and is where a later reader looks
first. Add C-DN8 to the Amends header and to D8's annotation bullet
(ADR-0037's D9 table and `CUSTOM_CHIPSET_MILESTONE_STATE.md`'s row), with
the trigger and owner unchanged.

### C5 — D3 does not say what a CTL write does to a converter that is already shifting, and the corpus has a sentence that reads the other way

As written, D3's shift is gated only by `spr_sr_left[n] > 0`, so a
channel disarmed mid-sprite finishes its sixteen pixels and never
reloads. **I believe that is correct**, and Figure 4-13 sources it
exactly: the ARM latch's Q gates the AND that produces the converters'
**L**, and nothing else — the shift path and the "output to video
priority" path are not gated by it. But node00C8 says "*Writing to the
sprite control registers disables the horizontal comparator circuitry.
This prevents the system from sending any output from the data registers
to the serial converter **or to the screen***", and the last four words,
read literally, blank the current run. The rule is observable (a Copper
MOVE to SPRxCTL mid-sprite), a Gate 3 implementer may reasonably add
`&& armed` to the shift test, and the ADR gives no reason not to.
State it in D3 in one clause with Figure 4-13 as its source, add the
Family-B row for node00C8's sentence, and give it one assertion inside
obligation 6 or 9a (CTL written mid-shift: the current line's remaining
pixels still display, no reload on the next line).

### C6 — The "inherited citations" sentence is still not exactly right (attempt 2 C1's residue)

The record says "*Four nodes cited in the Findings carry no sweep term
and are R0427's inherited sources … node004C, node0070, node0072,
node02D4*". Checked against the Findings: **node004C is cited by no
finding at all**, and **node0071 IS cited** (F-DS4: "node0070/0071:
HSTART $81 = 129") but is neither in the 156 nor in the named four. I
cross-checked all 49 node citations in the Findings against the
disposition table; those are the only two discrepancies, and node0071 is
load-bearing for the window's right edge (its "*The normal HSTOP value
is ($1C1) but is written as ($C1)*" is where 448 comes from). List
exactly the nodes cited from outside the sweep, with one line each.

### C7 — Obligation 8's second oracle is ambiguous as written

"*byte 215 (HSTART 430) leaves the rightmost three positions inside it
(445 < 448)*" can be read as a statement about the sprite's own three
rightmost pixels, which is true and tests nothing. State the assertion:
the sprite's rightmost pixel is **445**, the window's last position is
**448**, so the three window positions **446–448** stay uncovered; and
at POS byte 64 exactly one pixel (128) falls outside. Worth one further
sentence, because it is the strongest single evidence for the axis and
costs nothing: **the same program's vertical sweep** (VSTART 44…238,
`VSTOP = VSTART + 6`) touches lines 44 and 243 — the window's first and
last — on an axis whose offset is not in dispute.

### C8 — The release document's "Expected behaviour" still repeats the manual's outlier without a note

`R0428_Denise_Sprites.md` line 76: "*the spaceship sprite (node00B8/00C6)
at V = 65, H = 128 appears…*". The Gate-plan section records attempt 2's
B1 correctly, but the behavioural paragraph a reader checks first still
carries the chapter's own figure with nothing beside it. Add the clause
(HSTART 192, lores 192–207, 63 pixels into the window). This was item 5
of attempt 2's B1 remediation and is its last open piece.

---

## Attempt 2's items, checked one by one

| item | closed? | how I checked |
|---|---|---|
| **B1** offset is 0, not +65 | **YES**, on the merits | D3's match is `p == HSTART_n`; the ADR adds no constant; C-DS1, C-DS6, F-DS4, the Family-B row, the Alternatives entry, obligations 1 and 8 and the live register all carry offset 0. I re-derived the conclusion independently (E2) and agree. Two residues: the *mechanism* of the outlier is misstated (**C1**) and one stale "p − 65" survives in the record (**C2**) |
| **B2** C-DS7 had no mechanism | **YES** | D3's line-boundary paragraph now states the converters keep shifting, quoting ADR-0037 D3's own "serializers keep draining"; C-DS7's row is restated with "(*attempt 2 B2*: the Gate 1 row said 'cut', which D3 never implemented)"; obligation 9b pins it (match at lores 450 → split across two published lines, presence in both). Consistent with D3, D5 and the corpus; no clamp invented |
| **C1** node006F disposition; inherited citations named | PARTIAL | node006F is now **USED** with both quotations, and the four-node sentence exists — but see **C6** (node004C uncited; node0071 cited and unnamed) |
| **C2** three claim sites | PARTIAL | all three are in D8 (C-DN5 comment, the whole `spr_armed` entry, the R0412 chronicle line as dated) — but my sweep finds a fourth plus a doc block: **C3** |
| **C3** pf1/pf2 outside dual mode | **YES** | D8: "pf1/pf2 are DEFINED in every mode: the odd/even codes in dual-playfield mode, 0 otherwise (D4's single-playfield branch never reads them)" |
| **C4** live register's step number and obligation count | **YES** | `CUSTOM_CHIPSET_MILESTONE_STATE.md` now reads "between R0427's steps 5 and 6" and "thirteen Gate 4 obligations"; I counted the obligations: 1–8, 9, 9b, 9a, 10, 11 = **13** |
| **C5** C-DS7 needs an obligation | **YES** | obligation 9b, with the presence-in-both-lines assertion |
| **C6** F-DS14's margin arithmetic | **YES** | F-DS14 now carries the attempt-2 note: with offset 0 an HSTART of 42–102 puts the comparison inside the sprite DMA region, and D6's order makes the model well-defined either way. Correct as stated |

## Attempt 1's items, spot-checked

| item | still closed? | how |
|---|---|---|
| **B1** bounds swept | mostly — **C3** | D8's list reproduces my sweep except the two sites in C3 |
| **B2** growth 1,872 | **YES** | arithmetic re-derived; 1,317,112 verified in `main.c`/`mmu.h`; compiler-figure rule stated |
| **C1** step-6 `den_hold` change | YES | stated in D4, D5, D8, and pinned by a new structural check |
| **C2** one spelling for pf1/pf2 | YES | signature widened; re-extraction forbidden by name |
| **C4** C-DS9's counter-reading | YES | node008F verified verbatim, both sentences |
| **C5** node00C8's "Y value" row | YES | Family-B row present; Figure 4-13 (decoded here) confirms the horizontal comparator |
| **C6** stale counts | YES | 16 `machine_state_equal` definitions, 7,090 lines — both counted here |
| **C8** three one-assertion cases | YES | 9a(a)(b)(c) present; node003F's "(odd sprites)" verified verbatim |
| **C9** the `sprites` pointer's reader | YES | D5 names the host harness and the §15.7 reason |
| **C10** (a) order check (b) step 5 | YES | verified against `check_denise_structure.sh` check (1) and D3 |
| **C11** four-element F-SP11 accounting | YES | verified against ADR-0028 D6's own four-element list |
| **O2** figure halves' paths | YES | `ahrm_full/fig69_0.png` and `fig69_1.png` exist, dated 2026-09-03 |

---

## Observations (no action required)

**O1 — The obligations are numbered 9, 9b, 9a, 10, 11.** Two
remediations inserted items in the wrong order. Harmless; if the ADR is
touched for the conditions above, renumber.

**O2 — "the 455-position line" is the hardware figure, not the model's.**
`AM_TIMING_LINE_CCK_SHORT` = 227 ⇒ 454 lores positions (0–453) on every
PAL line; 455 is the real machine's 227.5-CCK average. Nothing rests on
it — the +65 refutation holds at 454 as at 455 — but under offset 0 the
never-matching HSTART range in *this* model is **454–511**, and one
clause in D3 would retire the question (attempt 2's O4, which gave
456–511 from the same 455).

**O3 — Obligation 4 is the largest single obligation** (five PF values ×
four groups × two playfield modes). A Gate 3/4 note that it is
table-driven would save the implementer twenty hand-written cases.
Repeat of attempt 2's O5; still true, still not required.

**O4 — `CLAUDE.md`'s effort claim remains untrue of the settings files.**
Seventh consecutive review to record it. Francesco's to fix or retire;
no release is blocked by it.

**O5 — The presence bits' semantics under attach are the right choice
and their reason is recorded.** Per-channel presence (not per-pair, not
ORed) keeps CLXCON's ENSPx free for R0429, and the alternatives section
says so. Nothing to do; noted because it is the kind of decision a later
release would otherwise re-open.

---

## Boundaries touched, and how

**§14.2 Layer Responsibility — touched, respected.** The whole sprite
pipeline is machine-layer. `den_tick` reads Denise's own registers under
the chip-column licence (E10) and R0427's window/colour state, and
writes only D1 scalars. No engine reaches into another's private state.

**§14.3 No Leakage — touched, respected.** The merge and the priority
decision happen inside the machine, which is what §19.3 requires
("Video output must originate from the recreated Denise behavior" — and
§19.3 names *sprite generation* explicitly) and what ADR-0037 D5's
option (b) decided. No platform detail enters the model.

**§14.4 HAL boundaries — touched arithmetically only.** The sole change
outside `src/machine/` is the `sizeof(am_machine_t)` figure in
`src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h`: 1,317,112 → the
compiler's new figure (1,318,984 expected).

**§15.6 State Ownership — touched, respected.** One owner, fixed-size
scalars and arrays, no allocation, no pointer into foreign state. Two
documented readers of the sprite registers, which is the hardware's own
arrangement.

**§15.7 State Visibility — touched, satisfied.** The third accessor
pointer publishes machine state for observation without transferring
ownership; the reader is named (the host harness), R0429's logic stays
inside the machine, and the borrowed-lifetime contract covers it.
Observation does not modify execution.

**§16.2 Component Isolation — touched, residual carried.** The sprite
phase is one static helper called from one site, pinned structurally.
`am_chipset.c` grows again (7,090 lines at R0428's start) and the TU
split stays blocked by `check_bus_discipline.sh` check (4)'s by-name
exemption; the ADR extends the register row rather than resolving it,
which is correct under §6.5.

**§16.3 No Hidden Coupling — touched, respected.** `spr_tick` before
`den_tick` becomes an explicit CONSTRAINT with a check that already
exists; no new direct cross-engine call; every new interaction has a
stated ordering rule (D6, C-DS5, C-DS8).

**§7.3 Priority Order — correctly applied.** *Historical fidelity*
decides the cyclic resolver, the lores sprite pixel inside a hires
pipeline, the attach rule taken from the revert sentence, the
playfield-path HAM hold, and now the axis. *Architectural correctness*
decides the merge point (one pass, one owner) over a second pass on the
line buffer. *Maintainability* decides the single-helper bound and the
one-spelling `den_colour` widening. *Reproducibility* is served by
scalars-only state under sixteen memcmp suites. *Performance* is
deferred to C-DN8's measured trigger. *Development convenience* decides
nothing. C1 is not a priority-order failure — the answer is fidelity's;
only its recorded reason is imprecise.

**§7.5 ADR required — yes, and ADR-0038 is the right and sufficient
instrument.** All five elements are present (problem; seven real
alternatives each with its rejection reason; chosen solution D1–D9;
consequences; future implications). **No second ADR is needed, and that
is a conclusion, not a default:** the amendments to ADR-0028 (the
four-element F-SP11 accounting) and to ADR-0037 (D5's buffer and
accessor, C-DN8's text under C4, D6's constraint, C-DN2's refinement,
step 6's one assignment) are annotations to ratified decisions whose
mechanisms are unchanged, and they travel with ADR-0038's own
ratification — the instrument ADR-0037 itself used for ADR-0025/0026.
The publication boundary is not reopened. **Note for Francesco:**
ratifying ADR-0038 also ratifies the C-DN2 refinement and the C-DN8
extension inside the ratified ADR-0037.

**Milestone scope — inside it.** Custom Chipset (Roadmap v1.3, "Custom
Chipset: Agnus, **Denise**, Paula, CIA"), Denise phase, second of three
(R0427 / R0428 / R0429) under R0412's F-SP11 partial order. OCS only;
ECS's SHSH1/SHSH0 and SuperHires sprites are excluded with a sourced
discriminator (F-DS12), which also finally *explains* the SRC-3 row
instead of merely carrying it. Roadmap §12 is not approached.

**Does anything send the release back to Gate 0 or Gate 1?** No. C1,
C2 and C6 are repairs inside the Gate 0 record's own adjudication and
require no new sweep — every node involved is already dispositioned and
already read. C3, C4, C5, C7 are Gate 1 text inside ADR-0038; C8 is one
clause in the release document. The scope cut (R0428 = serializers +
attach + priority + merge + presence; R0429 = CLXCON/CLXDAT) is right
and untouched, and no condition affects the objective, the exclusions or
the constraints.

---

## Verdict

**PASS WITH CONDITIONS.**

- **Blockers: 0.**
- **Conditions: 8**, all textual, none changing a rule, a constant or a
  test expectation:
  - **C1** the chapter-4 "64" outlier's *mechanism* is misstated in four
    places and is refuted by the manual's own listing — give the
    demonstrable account (halved window offset on an unhalved sprite
    axis) and cite node02D3's "HSTART by 2".
  - **C2** the Gate 0 record still says "against p − 65".
  - **C3** D8's swept list misses `am_chipset.c:6183` and the
    `am_display_line_t` doc block; state the patterns swept.
  - **C4** C-DN8's own text is made incomplete by the third buffer and
    is not in the Amends/annotation list.
  - **C5** D3 does not state the disarm-mid-shift rule, nor dispose of
    node00C8's "or to the screen".
  - **C6** node004C is named but uncited; node0071 is cited but
    unnamed and undispositioned.
  - **C7** obligation 8's second oracle is ambiguous; state the
    positions, and add the vertical twin.
  - **C8** the release document's "Expected behaviour" still repeats
    "H = 128" unqualified.

**The architecture is endorsed** — the pipeline's shape and rate, the
merge point, the attach rule derived from the revert sentence, the
non-transitive priority resolution, the playfield-path HAM hold, the
per-channel presence record, the state ownership and the tick-order
constraint are all correct, and several are better derivations than the
release needed to make. The axis is now right, and I reached the same
answer independently, with one strand (the moving-sprite program's
vertical control case) the record does not yet use. What remains is
precision in the record of *why*, and one sweep residue — repairable
inside ADR-0038, its Gate 0 record and the release document, with no
change to the release's scope and no return to Gate 0.

**This verdict is a recommendation for Francesco's approval, not a
gate-pass.** Final authority over architecture, ADR ratification and
release approval rests with him (Manifest, *Human and AI Collaboration*;
Roadmap §3). Nothing here approves R0428 forward past Gate 2.
