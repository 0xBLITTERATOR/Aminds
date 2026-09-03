# Gate 2 — Architecture Review (attempt 2) — R0428 / ADR-0038

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session and none of attempt 1 until after my own
findings were formed. Every in-repo fact, every AHRM quotation and every
derived number below was re-derived here — from the mirrored corpus, from
the figure images, from the compiler, and from my own sweeps.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — this is the **Custom Chipset** milestone and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section). **No fallback was
observed, and none could have occurred silently:** neither settings file
carries a `fallbackModel` key at all.

**Effort, stated rather than assumed (§7.2).** I read both settings files
actually in force. `/home/francesco/projects/Aminds/.claude/settings.json`
carries a `permissions` block and nothing else — no model pin, exactly as
the Gate 0 record states. `~/.claude/settings.json` carries
`"model": "opus"`, `"agentPushNotifEnabled": true` and a `permissions`
block. **Neither carries an `effortLevel` key**, so `CLAUDE.md`'s claim
that the user file "already forces `effortLevel: max` globally" remains
untrue of the files as they stand (sixth consecutive review to record it —
O8).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `6efb36b`:**
`docs/adr/0038-denise-sprites.md` (ADR-0038, Proposed, post-remediation);
`releases/R0428_Denise_Sprites/docs/research_gate0.md`;
`releases/R0428_Denise_Sprites/R0428_Denise_Sprites.md`.
**Context read:** ADR-0037 (RATIFIED), ADR-0028, ADR-0036,
`CUSTOM_CHIPSET_MILESTONE_STATE.md`, `docs/guides/GATE0_RESEARCH_PROTOCOL.md`,
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, Manifest §4.1/§6.3–§6.5/
§7.2–§7.5/§14/§15/§16/§19.3/§21.3, `src/machine/am_chipset.c`,
`include/aminds/am_chipset.h`, `tests/check_denise_structure.sh`,
`tests/machine/test_denise_playfield.c`, `tests/machine/test_sprite_dma.c`,
`src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`. Attempt 1's review was opened
**after** my own findings were written, for the item-by-item closure check
in the section of that name.

---

## Verdict in one line

**FAIL with bounded remediation — two blockers, six conditions.**
This is a **recommendation for Francesco's approval, not a gate-pass**;
final authority over architecture, ADR ratification and release approval
rests with him (Manifest, *Human and AI Collaboration*; Roadmap §3).

Attempt 1's two blockers are **both properly closed** (I verified the
growth figure against the compiler and re-swept the tree myself), and ten
of its eleven conditions are closed. **The new blockers are not repeats.**
B1 is a *historical-fidelity* defect in the single new constant this
release introduces: the corpus — including a node the record itself
dispositions as "no sprite-video fact", and a worked listing the record
itself calls "a moving-sprite oracle" — says the sprite/window offset is
**0, not +65**. B2 is an internal contradiction between D3's mechanism
and D9's own C-DS7 row. Everything else in the ADR I could check against
the manual is right, and several parts of it are better than right.

Gate 0's escalation finding is not re-litigated. I confirm it
independently from the code: nothing in `src/machine/am_chipset.c` merges
a sprite pixel; `spr_armed`, HSTART and ATT are consumed by nothing; the
project has no prior non-transitive priority resolver of any kind.

---

## What is genuinely new (this Gate's own charge)

1. **Eight per-channel comparator/serializer pairs clocked at LORES rate
   inside a HIRES-period pipeline.** R0427's playfield serializer shifts
   once per period in hires and once per pixel pair in lores; the sprite
   converters are *always* the latter, whatever BPLCON0 says (F-DS9,
   node00B5/node00CD: "changing the resolution or interlace mode of the
   playfield has no effect on the size or resolution of a sprite"). This
   is the first participant in the machine whose rate is decoupled from
   the mode of the participant beside it.
2. **The attach mechanism** — one channel's control bit reinterpreting a
   second channel's data as one four-bit object. No prior component in
   this project has a state element of one instance that redefines
   another instance's meaning.
3. **The video priority resolver**, whose relations are not transitive:
   node0159's own worked case is a genuine cycle (PF1 in front of the
   sprite, the sprite in front of PF2, PF2 in front of PF1), resolved in
   the manual's prose and rendered here as a rule. Every prior priority
   chain in this project (the DMA arbiter's, the interrupt chain's) is a
   total order.
4. **A coordinate relation between the sprite comparator and the display
   window** that the corpus gives only through worked examples and one
   arithmetic paragraph (F-DS4/C-DS1) — and which, on my own reading of
   that corpus, ADR-0038 currently gets wrong (B1).
5. **A third Display Representation buffer** (`den_spr`) and a third
   accessor pointer: the §21.3 publication surface widens for the first
   time since it was created.

---

## Endorsed — verified independently, preserve verbatim through remediation

**E1 — The Gate 0 sweep is exactly reproducible.** I re-ran the record's
own regex over the 745-node mirror, tags stripped and entities decoded,
and compared node-for-node against all 156 disposition rows: **156 nodes
with body hits, the same 156, with identical per-node hit counts.** Zero
missing, zero extra, zero count mismatches. Family A completeness is
verified mechanically, not by sampling. (Disposition *correctness* is a
separate matter — C1.)

**E2 — DATA/DATB word order is right.** node00BC's grid line 1
`0000122332210000` yields low `$0990` / high `$07E0`; node00BD and
node02D2 write `DC.W $0990,$07E0` in that order; node00C8: "The first
word is stored in SPRxDATA and the second word in SPRxDATB". So DATA =
low word = code bit 0, DATB = bit 1, which is D1's `spr_out` layout and
D3's `bit15(sr_b) << 1 | bit15(sr_a)`. Correct, and it is the one thing
here that is easy to get backwards.

**E3 — The attached-pair rule genuinely needs no overlap test.**
node00C6: "Each sprite will revert to three colors plus transparent …
The color selection for the lower numbered sprite will be from color
registers 17-19. The color selection for the higher numbered sprite will
be from color registers 20, 24, and 28." That is exactly what D3's
four-bit rule produces with the absent partner's bits zero (1–3 →
COLOR17–19; 4/8/12 → COLOR20/24/28). node00CE's "only when their edges
overlay one another" is the same fact from the fifteen-colour side. A
real derivation that removes a rule the model would otherwise invent.

**E4 — D4 reproduces node0159's cyclic case; I traced it.** v1 = PF1P =
0, v2 = PF2P = 2, PF2PRI = 1, sprite in group 0: `0 < v1` false (PF1
beats the sprite), `0 < v2` true (the sprite beats PF2). Both playfields
present → B = {PF1} → **PF1's own colour** (not R0427's combined `rgb`,
which under PF2PRI = 1 would be PF2's). Only PF2 present → B = ∅ → the
sprite. No sprite → `rgb` → PF2. That is node0159 verbatim ("playfield 2
is in front of playfield 1 in any area where they overlap and where
playfield 2 is not blocked by sprites 0 through 3") and Figure 7-3
exactly. The rejected alternative in the Alternatives list is genuinely
wrong on this case, which is the test of an honest alternatives section.

**E5 — Table 7-2 and the "Be careful" box are quoted verbatim and
applied correctly.** Table 7-2's rows `000 PF1 SP01 SP23 SP45 SP67` and
`100 SP01 SP23 SP45 SP67 PF1` admit exactly one rule: group g in front of
PFn iff g < vn. The box — "PF2P2 - PF2P0, bits 5-3, are the priority bits
for normal (non-dual) playfields" — is verbatim, and D4's DBLPF = 0
branch consults PF2P and ignores PF1P.

**E6 — Figure 4-13 supports F-DS2 line for line.** I opened the image:
beam counter (**horizontal position**) → comparator vs SPRxPOS (horiz.) →
`equal`; SPRxDATA load decode → **S**, SPRxCTL load decode → **R** of the
ARM latch; `equal` AND Q → **L** of two parallel-to-serial converters
fed from SPRxDATA/SPRxDATB with **grounded** shift-in; output "sprite
serial video data / output to video priority". The second `"ARM" sprite`
label near the SPRxDATB load decode is present, and the Family-B
resolution (three text statements govern; the **A** write arms) is right.
The figure is also what settles the record's new node00C8 "Y value" row
(C5 of attempt 1): the comparator drawn is unambiguously the horizontal
one.

**E7 — C-DS9 (the HAM hold follows the playfield path) is well argued and
I believe it is correct.** node008F's literal sentence ("the color of the
pixel immediately to the left of this pixel is duplicated") is named as
the overridden reading; the discriminator is the same node's placement of
the hold in "the color output circuitry" — where "the data contained in
the selected color register is loaded" — together with Figure 4-13's
"output to video priority" and node00C8's "Sprite data goes to the
priority circuit". The merge is downstream of the circuitry whose value
is held. The mechanism half (*C1*: `den_line`/`den_spr` take the merged
values, `den_hold` the playfield `rgb`, pinned by a structural check) is
stated and bounded. R0427's frozen behaviour is unchanged (no sprite
armed ⇒ playfield path = emitted), consistent with D8 leaving
`test_denise_playfield.c` untouched.

**E8 — B2 of attempt 1 is closed against the compiler, not against
arithmetic.** I built the current tree: `sizeof(am_machine_t)` = **1,317,112**,
`_Alignof(am_chipset_t)` = 8. I then copied the header, inserted D1's
fields exactly as D1 places them (`spr_sr_a[8]`, `spr_sr_b[8]`,
`spr_sr_left[8]`, `spr_out[8]` after `spr_state`; `den_spr[2][912]` after
`den_code`) and rebuilt: **1,318,984** — the D1 sum of 1,872 with no
padding, exactly as the ADR predicts. The compiler-figure rule is stated
correctly and is the right rule.

**E9 — The colour arithmetic is right.** Unattached: `den_color[16 + 4k +
code]` gives 17–19 / 21–23 / 25–27 / 29–31 for pairs 0–3, matching Tables
4-3/4-6. Attached: `den_color[16 + code4]` with 0000 transparent, matching
Table 4-5 (verified against node00C6's own table, row by row).

**E10 — D6 costs nothing and is honest.** `spr_tick < den_tick <
blt_tick` already holds in `am_chipset_tick`, and
`check_denise_structure.sh` check (1) already asserts that exact triple
by name with the expected string. Promoting it to a CONSTRAINT is a
documentation change with no code change — precisely what ADR-0037 D6
predicted. No new direct cross-engine call appears; `den_load`'s two
sites remain the project's only one (§16.3).

**E11 — The state-ownership licence is real.** node003F and node0040 give
SPRxPOS `140 W A D`, SPRxCTL `142 W A D(E)`, SPRxDATA `144 W D`, SPRxDATB
`146 W D`. The horizontal comparison and ATT are *Denise's* half of
registers Agnus also writes; one stored copy read by `spr_tick`
(vertical) and `den_tick` (horizontal) is the hardware's own arrangement,
not a shortcut (§15.6, §14.2). D3's O7 sentence states it in the ADR,
where it belongs.

**E12 — The Gate 4 obligation set is testable and mostly well chosen.**
Lines 109–113 are the listing's own (`VSTART $6D` = 109, `VSTOP $72` =
114, five lines, five descriptor pairs); `BPLCON2 $0024` → PF2P = PF1P =
4 and PF2PRI = 0; `BPLCON0 $1200` → BPU = 1, lores, single playfield;
the bitplane filled `$FFFFFFFF` → COLOR01 `$0000`; border COLOR00
`$0008`; COLOR17/18/19 `$0FF0`/`$00FF`/`$0F0F`; DMACON `$83A0` sets
SPREN. Obligation 2's "odd sprite moved one line down" is an excellent
choice: the model reproduces node00C6's revert sentence with no extra
rule. Obligation 10 (byte-identical Display Representation with no sprite
armed) is the right invariance. Only the *positions* are wrong, and only
because of B1.

---

## Blockers

### B1 — C-DS1's +65 offset is contradicted by the corpus, including by two nodes inside this release's own sweep and by the manual's own moving-sprite program. The sprite/window offset is 0 (±1), not +65

This is the single new constant the release adds, it is load-bearing for
every sprite pixel the platform will ever draw, and the evidence that
decides it is inside the Gate 0 record's own material.

**What C-DS1 claims.** "sprite HSTART h displays from lores position
h + 65", derived (F-DS4) from chapter 4's window "from pixel 64 to pixel
383" against `DIWSTRT $81` = lores 129, and from the spaceship's HSTART
192 for "H = 128".

**What the corpus says.** Four independent strands, three of them
register- or program-level, all pointing to offset 0:

1. **The two chapters declare the SAME coordinate system, explicitly.**
   node00B1 (chapter 4, USED in the record for F-DS4): "*Position (0,0),
   where X = 0 and Y = 0, is the upper left-hand corner of the display …
   Sprite position is always defined as though the display modes were low
   resolution and non-interlaced … because of display overscan, position
   (0,0) … is not normally in a viewable region*" (Figure 4-1).
   node006F (chapter 3): "*Although the coordinates begin at (0,0) in the
   upper left-hand corner of the screen, the first horizontal position
   normally used is $81 and the first vertical position is $2C*"
   (Figure 3-9 — the same drawing). Same origin, same unit, same
   "interpreted in low resolution, non-interlaced" language (node0070).
   In that one declared system the window's left edge is **$81 = 129**,
   not 64. Chapter 4's own cross-reference for its "normal" values
   (node00B4: "*See Chapter 3, 'Playfield Hardware,' for more information
   on display offsets*") lands on the node that says 129.
2. **The vertical case proves the axis is the register's.** Chapter 4's
   vertical offset is 44 and `DIWSTRT`'s VSTART is `$2C` = 44 — identical.
   The chapter's horizontal offset is 64 and `DIWSTRT`'s HSTART is `$81` =
   129 — a factor of two apart (129/2 = 64.5). The listing's own comment
   in node02D2 spells the halving out: `MOVE.W #$2C81,DIWSTRT` /
   "*Horizontal start * 2 in low byte*" — i.e. the manual's authors call
   this window's horizontal start **64(.5)** while the register holds 129.
   Chapter 4's "add 64" is that halved figure applied to a lores-resolution
   sprite X. The asymmetry the ADR treats as two coordinate systems is a
   unit error with a visible mechanism.
3. **The manual's own moving-sprite program settles it.** node02D3
   (`sprite_move.asm`), which the record dispositions as **USED** and
   calls "a moving-sprite oracle", bounces the spaceship "*changing
   direction whenever it reaches an edge*" over the sprite_display.asm
   setup (`DIWSTRT $2C81` / `DIWSTOP $F4C1`; sprite data at `$25000`).
   Its constants:
   - vertical: `d3` from **44** to 44 + 194 = **238**, written raw to
     `$25000` (VSTART). Window lines 44–243; sprite six lines
     (`VSTOP = VSTART + 6`) ⇒ bottom edge exactly **243** = the window's
     last line. The vertical limits are computed *exactly* against the
     window in raw register units.
   - horizontal: `d2` from **64** to 64 + 151 = **215**, written raw to
     `$25001` (the POS byte = HSTART ≫ 1) ⇒ **HSTART 128 … 430**, sprite
     16 lores pixels wide ⇒ occupied span **128–143** … **430–445**.
     Window 129–448.
   Under **offset 0** the sprite touches the window's left edge (one pixel
   clipped) and stops three pixels short of the right edge — the same
   care the vertical limits show, in POS-byte granularity (the window in
   POS-byte units is 64.5 … 224.5, sprite width 8; the program uses
   64 … 215). Under **+65** the same program puts the sprite at 193–208
   at the left (64 pixels *inside* the window) and at 495–510 at the
   right — past the end of a 227.5-CCK line (455 lores positions): the
   sprite would **vanish entirely for the last ~13% of every sweep** and
   never touch either edge. That is not "bouncing at the edges".
4. **The physical origin.** Under offset 0 the chapter's X = 0 is the beam
   counter's own 0, which is what node00B1 says it is. Under +65 the
   chapter's origin sits at lores 65 = colour clock 32.5, in the middle of
   horizontal blanking (`$0F–$35`, node004C) and corresponds to nothing.

**What the ADR's own decider is worth.** F-DS4's discriminator — under
offset 0 a sprite at X = 64, which the chapter calls "normally visible",
lands at colour clock 32 inside blanking — assumes chapter 4's horizontal
numbers are on the true axis, which is precisely what is in dispute. It
shows only that the offset-0 reading requires the chapter's "64" to be
wrong; strands 1–3 supply both the mechanism of that error (the halving)
and the corroboration. The other decider, "44 is exact against `$2C`, so
the chapter's numbers are not loose", cuts the other way once stated in
full: it shows that where chapter 4's numbers *can* be checked against a
register they are the raw register value — which is the offset-0 rule.

**Protocol weighting.** `GATE0_RESEARCH_PROTOCOL.md`'s Family B ranks the
register summaries over narrative and worked vectors over glosses. Here
the register-level statements (node0070/0071 `$81`/`$1C1`), the
definitional statements (node00B1, node006F) and a worked program
(node02D3) all say 0; a single arithmetic paragraph in a narrative
chapter (node00B2, echoed by node00B4) says 64. The record applied that
weighting correctly everywhere else in this release; it was not applied
here.

**Consequence if left as it stands.** Every sprite the platform ever
draws sits 65 lores pixels right of the hardware's position — a
systematic, permanently visible historical-fidelity error (§7.3 priority 1), baked
into a ratified ADR, into `den_sprites`, and into eight Gate 4 numbers
that would then *certify* it.

**Remediation (bounded, no new sweep needed — every node involved is
already dispositioned):**

1. Re-adjudicate F-DS4 in the Gate 0 record with node00B1, node006F,
   node0070/0071 and node02D3 in the balance, and add a Family-B row:
   *chapter 4's horizontal offset 64 vs chapter 3's `$81` on the shared
   (0,0) axis → the register-level and program-level statements govern;
   chapter 4's "add 64" is a RECORDED OUTLIER (the halved figure)*.
2. D3 step 1: the match becomes `p == HSTART_n`. Delete the closing
   sentence "The 65 … is the only constant this release adds" — after the
   correction the release adds **no** constant at all, which is the §7.2
   improvement, not a loss.
3. C-DS1 becomes the ±1 residual it always was underneath: *the sprite
   comparator and the DIW comparator share one lores beam axis (offset 0);
   whether Denise's sprite path carries a ±1 pipeline offset the corpus
   cannot say* — same hardware trigger, same C-DS6 "sum with C-DN10"
   sentence, unchanged.
4. Gate 4: obligation 1's positions become **192–207** (HSTART 192), and
   the obligation should record that node02D2's own "H = 128" comment is
   the manual's erroneous arithmetic (the ship lands 63 lores pixels into
   the window). Obligation 8 becomes "HSTART 129 puts the sprite's first
   pixel at lores 129 = `DIWSTRT $81`'s first window pixel; SH0 moves it
   one lores pixel". **Add node02D3's own limits as a second oracle** —
   at POS byte 64 the leftmost pixel is one pixel outside the window, at
   215 the rightmost is three inside — which is the cheapest possible
   regression test for this constant.
5. Update ADR Context ("a coordinate relation … two worked examples"),
   Consequences, the release document, and the live register's R0428
   paragraph ("the sprite/DIW +65 coordinate relation derived").

If the release re-adjudicates and still concludes +65, it must engage
node02D3's constants and node00B1/node006F's shared origin head-on and in
writing; "the chapter says add 64" is no longer a sufficient answer.

### B2 — D3's mechanism does not implement D9's own C-DS7: a sprite crossing the line's end is *not* cut, and nothing in the ADR cuts it

D9 states: "**C-DS7** | a sprite whose 16 pixels cross the line's end is
cut at the line (D3)"; the Gate 0 record's row adds "(no wrap)". **D3
contains no such rule.** Its step 1 shifts whenever `spr_sr_left[n] > 0`,
and neither D3, D5 nor D6 resets the sprite converters at the line
boundary — while ADR-0037 D3's own boundary paragraph, which R0428
inherits unchanged, says the opposite in as many words: "*Nothing else
resets: serializers keep draining, `den_hist` keeps shifting, `den_hold`
keeps the last colour, `den_out` holds.*"

So a sprite matching at, say, lores 450 emits six pixels on line N and its
remaining ten on line N+1 at positions 0–9 — a wrap the convention
register says does not happen. This is observable: `den_spr` records
presence per period regardless of the window, so R0429 sees it, and with
a wide DIW the pixels are visible. Gate 3 would have to pick one reading,
and either pick is a rule-14 deviation against the other half of the ADR.

The corpus favours the mechanism over the convention: node00C8's
"*continues until all 16 bits have been transferred to the display
circuitry*" and "*does not begin again until the next time this converter
is loaded*" describe an unconditional 16-pixel run, and no source in the
sweep mentions a line-end clamp. Inventing a clamp would be a new rule
without a source (§6.4).

**Remediation (bounded):** decide it in D3 explicitly. Recommended: state
that the converters keep shifting across the line boundary exactly as
R0427's do (no new rule, no new state), restate C-DS7 accordingly ("a
sprite whose 16 pixels cross the line's end continues into the next
line's first positions — the converter has no line-end reset"), keep its
hardware-capture trigger, and add the one-assertion Gate 4 obligation the
convention currently lacks (a sprite at HSTART near the line's end: the
pixels split across two published lines, presence recorded in both). If
instead the clamp is chosen, D3 must carry the mechanism *and* the source
for it.

---

## Conditions (apply before ratification)

**C1 — A disposition in the Gate 0 record contradicts a finding that
cites the same node, and it is the node B1 turns on.** node006F is
dispositioned "*CONSULTED — off-topic hit (read at the hit; no
sprite-video fact)*", yet F-DS7 quotes it as its primary source: "*You
cannot display objects outside of the defined display window*", and the
same node states "*Adjustment of display window size affects the entire
display area, including the border and the sprites*" and the (0,0)/`$81`
coordinate sentence. It is **USED**, not off-topic. Correct the row, and
note in F-DS7 that the clipping rule's ground is chapter 3's window
section. (I cross-checked all 49 nodes cited in the Findings section
against the table; this is the only contradiction. Four further citations
— node004C, node0070, node0072, node02D4 — are outside the 156 because
they carry no sweep term; they are R0427-inherited and the record should
say so in one clause, so "156 dispositioned, nothing excluded" is not read
as covering them.)

**C2 — Three claim sites survive B1's sweep undispositioned.** My own
sweep of `src/`, `include/`, `tests/`, `tools/` for the R0428 /
"STORED AND NOT CONSUMED" / F-SP11 / tense families reproduces D8's list
exactly, plus:
- `src/machine/am_chipset.c:6399` — C-DN5's comment "*The only 'turned
  off mid-display' sentence in the corpus (node00BE's vertical bar) is
  about SPRITES and is R0428's*". Same class as the sites D8 sweeps;
  needs a disposition (reword, or "left as dated" with the reason).
- `include/aminds/am_chipset.h:1465–1467` — inside the `spr_armed` entry:
  "*R0427 makes the PLAYFIELD pipeline and merges no sprite pixel
  (ADR-0037 D9), so this field is still consumed by nothing*". The last
  clause is flatly false at R0428. D8 names "the `spr_armed` 'until
  R0428' line"; name this sentence too, or Gate 3 will edit line 1462 and
  leave the falsehood three lines below it.
- `include/aminds/am_chipset.h:53` — the **R0412** chronicle entry's
  "*the observables are the fetches, the registers, the pointers and the
  armed flag, not sprite pixels*". Dated history like the R0427 entry D8
  already disposes; say so, so the chronicle rule covers both.

**C3 — D8's widened `den_colour` does not say what `pf1`/`pf2` are
outside dual-playfield mode.** `den_colour` computes the odd/even split
only in its DBLPF branch. C2 of attempt 1 is closed in the right
direction (one spelling, re-extraction forbidden), but Gate 3 needs the
value in the other three modes stated — 0 is the obvious answer and D4's
single-playfield branch never reads them, so one clause closes it
(§7.2: an undefined out-parameter is exactly the kind of quiet trap the
No Magic principle exists to prevent).

**C4 — The live register and the ADR disagree about the insertion
point.** `CUSTOM_CHIPSET_MILESTONE_STATE.md`'s R0428 paragraph says "the
sprite phase inside `den_tick` between R0427's **steps 4 and 6**"; the
ADR, after attempt 1's C10b, says between **steps 5 and 6**. Align the
register (same paragraph also says "eleven Gate 4 obligations", now
twelve with 9a).

**C5 — C-DS7 has no Gate 4 obligation.** Every other convention with an
observable is pinned by one (C-DS2 by 6/7, C-DS3 by 2, C-DS4 by 9a(b),
C-DS5/C-DS8 by 9a(c), C-DS9 by 9, C-DS1 by 8). Folded into B2's
remediation, but recorded separately because the gap is in the obligation
set, not only in the convention.

**C6 — The record's F-DS14 margin claim needs its offset restated after
B1.** F-DS14 argues the sprite DMA slots (`$15–$33` = lores 42–102) are
"all before the first visible position of any standard window". Under
offset 0 the *comparison* for an HSTART of 42–102 falls inside the
sprite DMA region itself, not merely near it (under +65 it took an HSTART
below 38). D6's tick order makes the model well-defined either way
(`spr_tick` lands the words before `den_tick` compares in the same colour
clock), and the conclusion survives; the sentence should carry the
corrected arithmetic so a later release does not rediscover it.

---

## Attempt 1's items, checked one by one

| item | closed? | how I checked |
|---|---|---|
| **B1** bounds swept, not enumerated | **YES** (C2 above: three residual sites) | re-swept `src/ include/ tests/ tools/` for four claim families; D8's list reproduces my hits exactly, with per-site dispositions and the `test_sprite_dma.c` witness-site addition |
| **B2** growth arithmetic | **YES** | compiled: current 1,317,112; with D1's fields inserted as specified, **1,318,984**; growth exactly 1,872; alignment 8; compiler-figure rule stated |
| **C1** step-6 `den_hold` change | YES | stated in D4 ("Mechanically (*C1*)"), in D8's bullet, in D5, and pinned by a new structural check |
| **C2** `pf1`/`pf2` one spelling | YES (C3 above refines) | D8 widens `den_colour` and forbids re-extraction by name |
| **C3** C-DS1's counter-evidence | **NO — and this is B1** | the row now carries the offset-0 reading, node00B2's "0 to 447" and the ±1 reading, but not node02D3, node00B1 or node006F; the adjudication reads one-sided against the corpus's own strongest evidence |
| **C4** C-DS9's literal counter-reading | YES | node008F's sentence named and overridden with a stated discriminator; verified verbatim |
| **C5** node00C8 "Y value" row | YES | Family-B row present and verbatim; Figure 4-13 confirms the horizontal reading |
| **C6** stale counts | YES | 16 files define `machine_state_equal` (counted); `am_chipset.c` is 7,090 lines (counted); TU-split row extended in the live register |
| **C7** F-DS11's justification | YES | the corrected text names C-DN10's actual trigger, states the silence→conflict upgrade, adds the cheaper trigger; the state-file row carries it; I re-read the figure box myself and confirm the quotation and the `$40` arrow |
| **C8** three obligations | YES | 9a(a)(b)(c) present; node003F's "(odd sprites)" verified verbatim |
| **C9** `sprites` pointer's reader | YES | D5 names the host harness and the §15.7 reason |
| **C10** (a) order check (b) step 5 | YES | check (1) of `check_denise_structure.sh` does assert the triple by name; D8 now says so; D3 says step 5 |
| **C11** four-element F-SP11 accounting | YES | the Amends header accounts for all four, R0426's element 3 included |
| **O2** figure halves' paths | YES | `ahrm_full/fig69_0.png` and `fig69_1.png` exist, dated **2026-09-03**, and are the images I read |
| **O5–O8** | YES | folded into C-DS6, obligation 6, D3's chip-column sentence, and D1's compiler-figure rule respectively |

---

## Observations (no action required)

**O1 — the sweep remains the best in the phase**, mechanically
reproducible node-for-node. C1 is a disposition defect inside a complete
sweep, not an incomplete sweep.

**O2 — the record's Figure 6-9 account is confirmed** — the "five clocks
… $45" box, the "Data fetch completed for cycle $38" arrow at `$40`, the
`$D8` hardware stop, the eight numbered sprite pairs. The legend's
footnote glyph renders as a plus/dagger at this resolution; the quoted
sentence is verbatim and nothing rests on the glyph.

**O3 — F-DS11's disposition is the right one.** node0072's arithmetic is
part of a worked system (the standard DDF/DIW pair in which the window
opens exactly where the first word's first pixel lands); the box is a
single sentence whose `$45` would leave nine lores pixels of open window
with no data on every standard display. C-DN10 now stands over a corpus
*conflict* rather than a silence, which is the stronger statement, and no
corrective release is warranted (the R0414 precedent does not transfer —
there the figure beat axis-label proximity; here it loses to explicit
worked arithmetic).

**O4 — an HSTART beyond the line's last lores position never matches**,
and falls out of the equality mechanism with no rule. Worth one clause in
D3 after B1 (under offset 0 the dead range is 456–511; under +65 it was
391–511, which is itself part of B1's evidence).

**O5 — obligation 4 is the largest single obligation** (five PF values ×
four groups × two playfield modes). It is well specified; a Gate 3/4 note
that it is table-driven would save the implementer inventing twenty
separate cases.

**O6 — the merged colour's provenance is worth one sentence in D5.**
`den_line` after R0428 is no longer "the playfield's colour" but "the
displayed colour"; the header's `am_display_line_t` comment says "12-bit
RGB, one per period" and needs no change, but the doc comment above
`den_line` in the header does (D8's chronicle bullet covers the file, not
this line).

**O7 — attach's winner numbering is immaterial and may stay as written.**
"An attached pair carries its even channel's number" and "carries the
number of whichever channel supplied bits" cannot differ in outcome,
because both channels of a pair sit adjacent in the fixed order.

**O8 — `CLAUDE.md`'s effort claim is still untrue of the settings files.**
Sixth consecutive review to record it; Francesco's to fix or retire; no
release is blocked by it.

---

## Boundaries touched, and how

**§14.2 Layer Responsibility — touched, respected.** The whole sprite
pipeline is machine-layer. `den_tick` reads Denise's own registers (the
chip-column licence, E11) and R0427's window/colour state, and writes only
D1 scalars.

**§14.3 No Leakage — touched, respected, strengthened.** The merged
colour and the priority decision are computed inside the machine, which is
what §19.3 requires ("video output must originate from the recreated
Denise behavior") and what ADR-0037 D5's option (b) decided. No platform
detail enters the model; no Amiga behaviour leaves it.

**§14.4 HAL boundaries — touched arithmetically only.** The single change
outside `src/machine/` is the `sizeof(am_machine_t)` figure in
`src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` — verified: 1,317,112 →
1,318,984.

**§15.6 State Ownership — touched, respected.** One owner (the chipset
subsystem), fixed-size scalars and arrays, no allocation, no pointers into
foreign state. Two documented readers of the sprite registers, which is
the hardware's own arrangement (E11).

**§15.7 State Visibility — touched, satisfied.** The third accessor
pointer publishes machine state for observation without ownership
transfer; D5 now names the consumer and the reason, and the borrowed
lifetime contract covers it. Observation does not modify execution.

**§16.2 Component Isolation — touched, residual carried.** The sprite
phase is one static helper called from one site, pinned structurally. But
`am_chipset.c` grows again (7,090 lines at R0428's start) and the TU split
stays **blocked** by `check_bus_discipline.sh` check (4)'s by-name
exemption. The ADR extends the register row rather than resolving it,
which is correct under §6.5 — resolving it is a maintainability release's
work.

**§16.3 No Hidden Coupling — touched, respected.** `spr_tick` →
`den_tick` becomes an explicit CONSTRAINT with a structural check that
already exists. No new direct cross-engine call; every new interaction has
a stated ordering rule (D6, C-DS5, C-DS8).

**§7.3 Priority Order — correctly applied in every place except B1.**
*Historical fidelity* wins in the cyclic resolver, the lores sprite pixel
inside a hires pipeline, the attach rule taken from the revert sentence,
and the playfield-path HAM hold. B1 is precisely a failure of priority 1
— not because fidelity was traded away for anything, but because the
adjudication stopped before the corpus's strongest evidence.
*Architectural correctness* decides the merge point (one pass, one owner)
over a second pass on the line buffer. *Maintainability* decides the
single-helper bound. *Reproducibility* is served by scalars-only state
under sixteen memcmp suites. *Performance* is deferred to C-DN8's measured
trigger. *Development convenience* decides nothing.

**§7.5 ADR required — yes, and ADR-0038 is the right and sufficient
instrument.** All five elements are present (problem; seven real
alternatives, each with its rejection reason; chosen solution D1–D9;
technical consequences; future implications). **No second ADR is needed,
and that is a conclusion, not a default:** the amendments to ADR-0028
(the four-element F-SP11 accounting) and to ADR-0037 (D5's buffer and
accessor, D6's constraint, C-DN2's refinement, step 6's one assignment)
are annotations to ratified decisions whose *mechanisms* are unchanged,
and they travel with ADR-0038's own ratification — the same instrument
ADR-0037 used for ADR-0025/ADR-0026. The publication boundary is not
reopened. Note for Francesco: ratifying ADR-0038 also ratifies the C-DN2
refinement inside the ratified ADR-0037.

**Milestone scope — inside it.** Custom Chipset, Denise phase, second of
three (R0427 / R0428 / R0429) under R0412's F-SP11 partial order. OCS
only; ECS's SHSH1/SHSH0 and SuperHires sprites are excluded with a sourced
discriminator (F-DS12), which also finally *explains* the SRC-3 row rather
than merely carrying it. Roadmap §12 is not approached.

**Does anything send the release back to Gate 0 or Gate 1?** B1 sends it
back to **Gate 1's specification and to the Gate 0 record's
adjudication** — not to a new sweep: every node involved is already in
the 156 and already read. The scope cut (R0428 = serializers + attach +
priority + merge + presence; R0429 = CLXCON/CLXDAT) is right and is
unaffected. B2 is a Gate 1 repair. No blocker touches the release's
objective, exclusions or constraints.

---

## Verdict

**FAIL with bounded remediation.**

- **Blockers (2):**
  - **B1** — C-DS1's +65 sprite/window offset is contradicted by
    node00B1 and node006F (one declared (0,0) axis, window at `$81` =
    129), by node0070/0071's register values, and decisively by node02D3's
    own bounce constants; the offset is **0** (±1 unresolved). Corrects
    D3, C-DS1, C-DS6's wording, Gate 4 obligations 1 and 8, F-DS4, the
    Family-B table, Consequences and the live register.
  - **B2** — D3's mechanism does not implement D9's C-DS7: a sprite
    crossing the line's end is not cut, and nothing in the ADR cuts it.
    Decide it in D3 (recommended: the converters keep shifting, as
    R0427's do), restate C-DS7, add the missing obligation.
- **Conditions (6):** C1 node006F's disposition contradicts F-DS7 (and
  four inherited citations sit outside the 156); C2 three claim sites
  outside D8's swept list; C3 `pf1`/`pf2` undefined outside dual
  playfield; C4 the live register's step number and obligation count;
  C5 C-DS7 has no Gate 4 obligation; C6 F-DS14's margin arithmetic after
  B1.

**The architecture is endorsed.** The pipeline's shape, the merge point,
the attach rule, the cyclic priority resolution, the playfield-path HAM
hold, the per-channel presence record and the state ownership are all
correct and several are better derivations than the release needed to
make. Attempt 1's blockers are genuinely closed, and the growth figure is
now the compiler's, verified here by building it. What fails is one
constant and one convention that its own decision does not implement —
both repairable inside ADR-0038 and its Gate 0 record, with no change to
the release's scope.

**This verdict is a recommendation for Francesco's approval, not a
gate-pass.** Final authority over architecture, ADR ratification and
release approval rests with him (Manifest, *Human and AI Collaboration*;
Roadmap §3). Nothing here approves R0428 forward past Gate 2.
