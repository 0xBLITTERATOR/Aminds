# Gate 2 — Architecture Review (attempt 1) — R0428 / ADR-0038

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every in-repo fact, every AHRM quote
and every derived number below was re-derived here — from the mirrored
corpus, from the figure images, from the code, and from my own sweeps.

**Model in force:** Opus (`claude-opus-5`), the subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply: this is the **Custom Chipset** milestone, and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section says so). **No fallback
was observed, and none could have been observed silently:** neither
settings file carries a `fallbackModel` key at all.

**Effort, stated rather than assumed (§7.2).** I read both settings
files actually in force.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, exactly as the
Gate 0 record states. `~/.claude/settings.json` carries
`"model": "opus"`, `"agentPushNotifEnabled": true` and a `permissions`
block. **Neither file carries an `effortLevel` key**, so `CLAUDE.md`'s
statement that the user file "already forces `effortLevel: max`
globally" remains untrue of the files as they stand — the fifth
consecutive review to record it (Observations, O3).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `2ba0965`:**
`docs/adr/0038-denise-sprites.md` (ADR-0038, Proposed);
`releases/R0428_Denise_Sprites/docs/research_gate0.md` (commit `fa37f6e`);
`releases/R0428_Denise_Sprites/R0428_Denise_Sprites.md`.
**Context read in full:** ADR-0037 (RATIFIED), ADR-0028, ADR-0036,
`CUSTOM_CHIPSET_MILESTONE_STATE.md`, R0427's four Gate 2 reviews,
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`, Manifest §7.3/§7.5/§14/§15/§16,
`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`,
`tests/check_denise_structure.sh`, `tests/machine/test_denise_playfield.c`,
`tests/machine/test_sprite_dma.c`, `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`.

---

## Verdict in one line

**FAIL with bounded remediation — two blockers, eleven conditions.**
This is a **recommendation for Francesco's approval, not a gate-pass**;
final authority over architecture and release approval rests with him
(Manifest, *Human and AI Collaboration*; Roadmap §3).

**The architecture is right.** The pipeline, the attach rule, the
priority resolver and the merge point are all correctly derived from the
manual, and two of them are better than correct: the attached-pair rule
is shown to need no overlap test, and D4's resolver reproduces
node0159's own cyclic worked case — which a naïve "use the combined
playfield colour" reading gets wrong. I traced that case through the
rule myself and it comes out exactly as Figure 7-3 draws it.

Both blockers are the **two species R0427's attempt 4 declared closed**,
returned in this release: *a claim family enumerated from knowledge
rather than swept* (B1), and *a derived number the model does not
produce* (B2). Neither touches a mechanism. The eleven conditions are
documentary, evidential and bound-tightening; three of them (C1, C2, C4)
would otherwise force a rule-14 deviation at Gate 3.

Gate 0's escalation finding is not re-litigated. I confirm it from the
code and from the milestone history: nothing in `src/machine/am_chipset.c`
merges a sprite pixel, `spr_armed` and HSTART are consumed by nothing,
`CPU_MILESTONE_STATE.md` contains no occurrence of "sprite", "Denise",
"priority resolver" or "Display Representation", and the chipset
register has no prior non-transitive resolver of any kind.

---

## What is genuinely new (stated, per this Gate's own charge)

1. **Eight per-channel comparator/serializer pairs running at LORES
   resolution inside a HIRES-period pipeline.** R0427's playfield
   serializer runs at one shift per period in hires and one per pixel
   pair in lores; the sprite serializers are *always* the latter,
   whatever BPLCON0 says (F-DS9, node00B5/node00CD). This is the first
   participant in the machine whose rate is decoupled from the mode of
   the participant it runs beside.
2. **The attach mechanism** — a control bit in one channel's register
   that turns two independently-fetched channels into one four-bit
   object. No prior component in this project has a state element of one
   instance that reinterprets another instance's data.
3. **The video priority resolver.** Its relations are not transitive:
   the manual's own worked case (node0159) is a genuine cycle — PF1 in
   front of the sprite, the sprite in front of PF2, PF2 in front of PF1 —
   which the manual resolves in prose and which the ADR must render as a
   rule. Every prior priority chain in this project (the DMA arbiter's,
   the interrupt chain's) is a total order.
4. **A coordinate relation the corpus gives only through worked
   examples** (F-DS4/C-DS1): the +65 lores-pixel offset between chapter
   4's sprite X axis and chapter 3's display-window axis. It is the first
   number in the Denise phase that is derived from two *incompatible*
   coordinate systems rather than from one arithmetic.
5. **A third Display Representation buffer** (`den_spr`) and a third
   accessor pointer — the §21.3 publication surface widens for the first
   time since it was created.

---

## Endorsed — verified independently, preserve verbatim through remediation

**E1 — The Gate 0 sweep is exactly reproducible.** I re-ran the record's
own regex over the 745-node mirror with tags stripped and entities
decoded. **745 nodes, 156 with body hits** — and, node for node, *the
same 156*, with *identical per-node hit counts* against all 156 rows of
the disposition table. Zero missing, zero extra, zero count mismatches.
Family A completeness is verified mechanically, not by sampling. This is
the cleanest Gate 0 sweep I have checked in this project.

**E2 — DATA/DATB word order is right, and it is the one thing here that
is easy to get backwards.** Table 4-1 (node00B9) puts the **low** word
at N+2 and the high word at N+3; node00BC says "The bits in the high
order color descriptor word contribute the leftmost digit … the low
order word contributes the rightmost digit"; node00C8 says "The first
word is stored in SPRxDATA and the second word in SPRxDATB". First word
= low word = **DATA = code bit 0**, DATB = bit 1. I checked it
numerically against the spaceship: node00BC's grid line 1
`0000122332210000` gives low `$0990` and high `$07E0`, and node02D2's
listing writes `DC.W $0990,$07E0` in that order. D1's `spr_out` layout
("bit 0 = DATA's bit, bit 1 = DATB's") and D3's shift
(`bit15(sr_b) << 1 | bit15(sr_a)`) are correct.

**E3 — The attached-pair rule needs no overlap test, and the ADR is
right to say so.** node00C6's revert sentence — "Each sprite will revert
to three colors plus transparent … the lower numbered sprite … from
color registers 17-19 … the higher numbered sprite … from color
registers 20, 24, and 28" — is exactly what D3's four-bit rule produces
with the absent partner's two bits zero (1–3 and 4/8/12 → COLOR17–19 and
COLOR20/24/28). node00CE's "only when their edges overlay one another"
is the same fact seen from the fifteen-colour side, and the record's
Family-B row says so. This is a real derivation, not a restatement, and
it removes a rule the model would otherwise have had to invent.
I verified the four data words of node00C6's own attached spaceship
against its 6-colour grid, line 1 and line 3, bit for bit: `$0C30`,
`$07E0`, `$342C`, `$0E70`, `$1FF8` all reproduce.

**E4 — D4's resolver reproduces node0159's cyclic case. I traced it.**
With v1 = PF1P = 000 = 0, v2 = PF2P = 010 = 2, PF2PRI = 1 and the sprite
in group 0: `0 < v1` is false (PF1 beats the sprite), `0 < v2` is true
(the sprite beats PF2). Where both playfields are present, B = {PF1} →
**PF1's own colour**, not R0427's combined `rgb` (which under PF2PRI = 1
would be PF2's). Where only PF2 is present, B = ∅ → the sprite. Where
the sprite is absent and both are present, R0427's `rgb` → PF2. That is
Figure 7-3 exactly: "the sprite can *fly* across playfield 2, but when
it crosses playfield 1 the sprite disappears behind that playfield",
and "playfield 2 is in front of playfield 1 … where playfield 2 is not
blocked by sprites 0 through 3". The rejected alternative in the
Alternatives section ("using R0427's combined `rgb` whenever any
playfield beats the sprite") is genuinely wrong on this case, and
naming it is the right call.

**E5 — Table 7-2's reading is exact.** node0158: value 0 places the
playfield "on top of sprites 0 and 1", value 4 "beneath sprites 6 and
7"; Table 7-2's 000 row is `PF1 SP01 SP23 SP45 SP67` and its 100 row is
`SP01 SP23 SP45 SP67 PF1`. "A sprite group g is in front of playfield
PFn iff g < vn" is the only rule that fits both ends. Both quoted rows
are verbatim.

**E6 — The single-playfield PF2P statement is verbatim and correctly
applied.** node0159's "Be careful" box: "PF2P2 - PF2P0, bits 5-3, are
the priority bits for normal (non-dual) playfields." D4 consults PF2P
and ignores PF1P in the DBLPF = 0 branch. Correct.

**E7 — Figure 4-13, read as an image, supports F-DS2 line for line.**
Beam counter (horizontal position) → comparator → `equal`; SPRxDATA load
decode → **S** and SPRxCTL load decode → **R** of the ARM S/R latch;
`equal` AND Q → **L** of two parallel-to-serial converters fed from
SPRxDATA and SPRxDATB with **grounded shift-in**; outputs labelled
"sprite serial video data — output to video priority". The second "ARM"
sprite label near the SPRxDATB load decode is there, and the record's
Family-B resolution (three text statements govern; the **A** write arms)
is right — node0040 "Writing to the A buffer enables (arms) the
sprite", node00C8 "Writing to the sprite A data register enables the
horizontal comparator", node00C7 "You write to SPRxDATA last because
that address 'arms' the sprite".

**E8 — Every other AHRM quotation in the ADR and the record is verbatim.**
I checked, in the corpus, with whitespace normalised: node0040's
"When a horizontal comparison occurs, the buffers are dumped into shift
registers"; node0040's "Writing to the SPRxCTL register disables the
sprite" and "whenever the beam counter equals the sprite horizontal
position value"; node00C8's "continues until all 16 bits have been
transferred" and "does not begin again until the next time this
converter is loaded"; node00CD's "The most significant bit of the first
data word will be placed in this position"; node00BE's "the system will
continue to display the line of sprite data that was most recently
fetched. This causes a vertical bar"; node00C7's "you can manually move
the sprite horizontally at any time"; node006F's "You cannot display
objects outside of the defined display window"; node0156's "the
lower-numbered sprites appearing in front"; node00B7's "shows the color
of any other sprite or playfield that has lower video priority";
node00CE's "they will assume this larger color set only when their edges
overlay one another"; node015C's "depends only on the actual bits
present in the odd-numbered or even-numbered bitplanes"; node015D's
"Enable sprite 1 (ORed with sprite 0)"; node00A5's SH0 "140 ns
increment"; node008F's "the value in the color output circuitry is held,
and one of the three components…". No misquotation found.

**E9 — The colour lookup arithmetic is right.** Table 4-6 gives
17/18/19 for sprites 0-1, 21/22/23 for 2-3, 25/26/27 for 4-5, 29/30/31
for 6-7 — which is D3's `den_color[16 + 4k + code]` for pair k = 0..3,
exactly. Table 4-7 gives 0000 → transparent and n → COLOR(16+n), which
is D3's `den_color[16 + code4]` with the presence gate. Both verified
against node00D0.

**E10 — The Gate 4 oracle's numbers check out.** node02D2's
`DC.W $6D60,$7200`: VSTART `$6D` = 109, VSTOP `$72` = 114 → **lines
109–113**, five lines, matching the five descriptor pairs. SH8-1 =
`$60` = 96, SH0 = 0 → **HSTART = 192** = 128 + 64, and 192 + 65 = 257 →
**lores positions 257–272**. `BPLCON2 $0024` → PF2P = PF1P = `100` = 4
(every group in front) and PF2PRI = 0; `BPLCON0 $1200` → BPU = 1, COLOR
on, DBLPF = 0, HIRES = 0; `DIWSTOP $F4C1` → VSTOP = 244, so lines 44–243
and the sprite is inside the window. COLOR17/18/19 = `$0FF0`/`$00FF`/
`$0F0F`, COLOR01 = `$0000`, COLOR00 = `$0008`. All eleven of obligation
1's numbers are the listing's own.

**E11 — D6 costs nothing and is honest.** The order `spr_tick <
den_tick < blt_tick` already holds in `am_chipset_tick`
(am_chipset.c:6976, 7019, 7062), and `check_denise_structure.sh` check
(1) already asserts exactly that triple by name. Promoting it from
"free, recorded" to "CONSTRAINT" is a documentation change with no code
change and no risk — precisely what ADR-0037 D6 predicted. No new direct
cross-engine call is introduced (§16.3): unlike R0427's `den_load`, the
sprite phase reads recorded scalars only.

**E12 — The state ownership is the historically correct one.** node0060
gives SPRxDATA/SPRxDATB the chip column `D` and SPRxPOS `A D`, SPRxCTL
`A D(E)`: the horizontal comparison and ATT are *Denise's* half of
registers Agnus also writes. One stored copy read by `spr_tick`
(vertical) and `den_tick` (horizontal) is the shape of the hardware, not
a shortcut. §15.6 is satisfied with one owner (the chipset subsystem)
and two documented readers.

**E13 — C-DS4's presence-per-channel choice is right and its rejected
alternative is the real one.** node015D's CLXCON gives ENSP1 "Enable
sprite 1 (ORed with sprite 0)" — the *pairing* is the collision logic's,
under a control bit. Recording per-pair presence would foreclose R0429's
own decision. Recording it window-independently, and handing R0429 the
window question, is likewise the smaller commitment.

---

## Blockers

### B1 — D8's bounds are enumerated, not swept: eight in-code claims R0428 falsifies are outside them, one of them in a file D8 excludes by name

D8 declares its bounds "exhaustive" and closes with "no other file". I
swept `src/`, `include/`, `tests/` and `tools/` for the claim families
this release falsifies (the `R0428` / "until Denise" / "stored and not
consumed" / F-SP11 families) and dispositioned every hit. D8 names three
of them (the `spr_armed` "until R0428" line, the R0412 block's
stored-not-consumed comments, the sprite-engine block comment and the
`spr_vstart` HSTART comment). **These are outside it:**

| site | the claim R0428 falsifies |
|---|---|
| `tests/machine/test_sprite_dma.c:48–54` | "WHAT IS DELIBERATELY NOT ASSERTED, **because it does not exist yet** (F-SP11): serial output, colours 16-31, the attach bit's meaning, sprite/playfield priority, collision, and node00BE's DMA-off vertical bar. **`spr_armed` and HSTART are STORED AND NOT CONSUMED**" — flatly false after R0428, in a file D8's bounds exclude |
| `tests/machine/test_sprite_dma.c:925–928` | assertion **message**: "the state node00BE's DMA-off vertical bar **will one day** be rendered from (F-SP11, the Denise release's)" |
| `include/aminds/am_chipset.h:1155–1158` | "Bits 5-3 PF2P2-0 and 2-0 PF1P2-0 … **STORED AND NOT CONSUMED until R0428** … because no sprite pixel reaches the playfield pipeline in this release" |
| `include/aminds/am_chipset.h:2073–2076` | "BPLCON2 bits 5-0 are **stored for R0428** (ADR-0037 D7)" |
| `include/aminds/am_chipset.h:2111–2112` | "the code is what R0429's collisions and **R0428's merge will read**" (tense) |
| `src/machine/am_chipset.c:1337–1342` | BPLCON2 write case: "PF2P/PF1P (bits 5-0) … are **stored for R0428**, which is what makes this release's storage of them a provision with a named consumer rather than dead state" |
| `src/machine/am_chipset.c:2226–2229` | decode-table comment: "bits 5-0's sprite placements are **stored for R0428**" |
| `src/machine/am_chipset.c:6154–6155` | `den_colour` doc: "**R0428's merge needs it** for transparency" (tense) |
| `src/machine/am_chipset.c:6996–7001` | tick-order comment: "**RELATIVE TO `spr_tick` IT IS FREE THIS RELEASE** … R0428 MAKES IT A CONSTRAINT … Written here so R0428 does not have to discover it" |

Two further sites need a stated *disposition* rather than an edit, and
D8 currently states neither:

- `include/aminds/am_chipset.h:75–84` — the R0427 chronicle entry's
  "There is still no sprite pixel, no priority and no collision
  (R0428/R0429)". Dated history; ADR-0037 D2's own precedent leaves such
  lines as written **and says so with the reason**. D8 says only that
  the chronicle "gains an R0428 entry".
- `tests/machine/test_denise_playfield.c:70–74` and `:2172–2175` — the
  latter's assertion message "PF2P/PF1P (BPLCON2 bits 5-0) are stored
  for R0428 and **read by nothing here**". D8 forbids editing this file,
  which I agree with (obligation 10 rests on it being untouched); the
  dated reading — "here" means *this suite*, whose scope is R0427's —
  must be stated, exactly as ADR-0037 D2 stated it for
  `test_bitplane_dma.c`'s two dated messages.

This is the same species R0427's Gate 2 blocked three consecutive times
(attempt 1 B2, attempt 2 B2, attempt 3 B2), and the standing repository
rule is explicit: *sweep the whole repository for the affected
values/patterns and disposition every hit — never enumerate from
knowledge.*

**Remediation (bounded):** replace D8's comment-edit bullet with a
swept, per-site list carrying a disposition for each site (reword /
left as dated with the reason); add `tests/machine/test_sprite_dma.c`
to D8's file list as a witness site, its two edits both claim
corrections and not behaviour changes (the file is already a witness
site from R0427's D8, so the precedent and the pattern both exist).

### B2 — D1's growth arithmetic is wrong by 8 bytes, and D8 binds Gate 3 to it

D1 states: *"Growth: 2 × 912 + 8 × 5 = 1,864 bytes"*. D1's own table has
**four** per-channel scalars, not three: `spr_sr_a[8]` (u16),
`spr_sr_b[8]` (u16), `spr_sr_left[8]` (u8) **and `spr_out[8]` (u8)** —
six bytes per channel, not five. The correct figure is

> 2 × 912 + 8 × 6 = 1,824 + 48 = **1,872 bytes**

The same wrong number is repeated in Consequences ("`am_chipset_t` grows
by 1,864 bytes"), and D8 makes it load-bearing: *"`src/hal/rpi4/main.c`,
`src/hal/rpi4/mmu.h`: the `sizeof(am_machine_t)` figure moves by exactly
the D1 growth."* Both sites exist and both carry the figure —
`main.c:80` `_Static_assert(sizeof(am_machine_t) == 1317112u, …)` and
`mmu.h:22` "am_machine_t is 1,317,112 bytes". With 1,872 and no padding
introduced the new figure is **1,318,984** (1,317,112 and 1,872 are both
multiples of 8, and the struct's alignment is 8 because of
`den_hist[6]` u64).

This is the other species R0427's Gate 2 blocked on repeatedly (attempt
2 B1, attempt 3 B1): a number the ADR states that the machine does not
produce.

**Remediation (bounded):** correct 1,864 → **1,872** in D1 and in
Consequences; and, as R0427's own Gate 3 had to record, state that the
figure Gate 3 writes into `main.c` and `mmu.h` is **the compiler's** —
the D1 sum plus any alignment padding — not the ADR's arithmetic.
(R0427's D1 said "≈ 5.6 KB" and the compiler said 5,616.)

---

## Conditions (apply before ratification)

**C1 — C-DS9 cannot be implemented inside D8's stated bounds; D8's "the
only change to `den_tick`" is false.** D4 requires `den_hold` to keep
the **playfield path's** colour while `den_line` receives the **merged**
one. Today `den_tick`'s step 6 writes the same value to both:

```c
if (chipset->den_units < AM_CHIPSET_DEN_LINE_PERIODS) {
    chipset->den_line[chipset->den_cur][chipset->den_units] = rgb;
    chipset->den_code[chipset->den_cur][chipset->den_units] = code;
    chipset->den_units++;
}
chipset->den_hold = rgb;
```

(`src/machine/am_chipset.c:6516–6524`.) A Gate 3 that respects D8
literally — "D3's sprite phase inside `den_tick` between its steps 4 and
6 — **the only change to `den_tick`**" — would leave `den_hold = rgb`
reading the merged colour or would have to depart from the bounds under
rule 14. State the step-6 edit explicitly in D5 and D8 (`den_line` and
`den_spr` take the merged colour and the presence byte; `den_hold`
keeps the playfield `rgb`), and add it to the structural check
(`den_hold` assigned from the playfield colour at exactly one site) —
a silent inversion here fails only obligation 9, and obligation 9 is a
single HAM case.

**C2 — D8 does not say how `den_sprites` obtains `pf1`/`pf2`, and the
obvious rendering creates a second spelling of ADR-0037 D4.** D4's
dual-playfield branch needs `pf1` and `pf2`. `den_colour` computes them
internally (am_chipset.c, D4 step 1) and returns only `rgb` and the
six-bit `code`; D8 leaves `den_colour` untouched. Gate 3 must therefore
either re-extract `pf1`/`pf2` from `code` inside `den_sprites` — a
second spelling of ADR-0037 D4 step 1's odd/even split — or widen
`den_colour`'s signature, which D8 does not license. ADR-0037 D8 forbids
a second spelling of the window derivation for exactly this reason
(§7.2, §16.3). Name the chosen rendering in D8 and forbid the other.

**C3 — C-DS1's alternative reading is not fairly stated, and the corpus
evidence *against* +65 is not recorded.** I re-derived the relation and
I agree with it: it is the only reading that reproduces both worked
examples — node00B3/node00B2's offsets 44 and 64 with node02D2's
`DIWSTRT $2C81` (so the **vertical** origins coincide exactly, 44 = $2C,
while the horizontal ones differ), and node00C6's own comment
`;VSTART = 65, HSTART = 128` against `$6D60,$7200` (109 = 65 + 44,
192 = 128 + 64). The blanking argument in F-DS4 is sound and it kills
both the offset-0 and offset-+1 readings. But two things are missing:

  1. **The offset-0 reading is never named.** The natural hardware
     hypothesis — that the sprite comparator and the DIW comparator
     share one beam axis, and that chapter 4's "0 to 447 / 64 to 383"
     is a *user* coordinate system — is the alternative a reader will
     reach for, and F-DS4 names only "the chapter's 64/44 values being
     approximate".
  2. **The strongest corpus evidence against +65 is dispositioned
     without engaging it.** node00B2's "A sprite's horizontal position
     (X value) can be at any pixel on the screen **from 0 to 447**" is
     very nearly a whole line of lores positions (a 227.5-CCK line is
     455). Under +65 the chapter's own stated maximum X lands at lores
     512 — off the end of the line and past the 9-bit DIW range. The
     record's Family-B row disposes of 447 as "the usable range as the
     chapter states it; no model rule rests on 447" without noticing
     that it points the other way.
  3. **The ±1 (offset 64) reading.** 129 is odd and 64 is round;
     node00B4 calls 64 and 44 "*normal*" values for a centred NTSC
     display. If the window's left edge is sprite X 65 and the manual
     rounds, the offset is 64 and every sprite in the model sits one
     lores pixel right of the hardware's.

C-DS1's machinery — a convention with a hardware trigger, and a trigger
("a hardware capture aligning a sprite's left edge with the window's")
that is exactly the right experiment — is the correct response. What is
required is that the row carry the counter-evidence, not only the
supporting evidence.

**C4 — C-DS9 says "no source describes it"; a source does, and it is the
one the convention overrides.** node008F's own words are: "*the color of
the pixel immediately to the left of this pixel is duplicated and then
modified*". Read literally, "the color of the pixel immediately to the
left" is the **displayed** colour — the merged one. That sentence is the
literal counter-reading, and C-DS9 must name it. The discriminator the
ADR already has is the right one and should be stated as such: node008F
places the hold in "the color output circuitry", and Figure 4-13 sends
the sprite converters' output "**to video priority**" — i.e. the merge
is *downstream* of the circuitry whose value is held. With that said,
the convention is well-founded; with only "no source describes it", it
reads as a silence when it is in fact an overridden statement.
The amendment mechanism is right: ADR-0037 is ratified and C-DN2 is
refined by annotation travelling with *this* ADR's own ratification, and
R0427's frozen behaviour is unchanged (no sprite armed ⇒ playfield path
= emitted), consistent with D8 leaving `test_denise_playfield.c` alone.

**C5 — A conflict inside a USED node is missing from the Family-B
table.** node00C8's "Comparator" bullet reads: "*This device compares
the value of the beam counter to the **Y value** in the position
register SPRxPOS. If the beam has reached the position at which the
leftmost upper pixel of the sprite is to appear, the comparator issues a
load signal to the serial-to-parallel converter*". Figure 4-13, node0040
("whenever the beam counter equals the sprite **horizontal** position
value") and node00C8's own later statements all make the load-issuing
comparator the horizontal one. The model takes the horizontal reading,
which is right; the conflict belongs in the Family-B table beside the
Figure 4-13 "second ARM label" row, which is its exact twin.

**C6 — Two stale counts.** (a) Consequences says "the fifteen
determinism suites cover the new state". I counted **sixteen** files
under `tests/` defining `static int machine_state_equal` at HEAD
(`test_denise_playfield.c` is the sixteenth, added by R0427's own Gate
3); with `test_denise_sprites.c` it becomes seventeen. ADR-0037's Gate 2
attempt 4 C1 removed a stale "eleven" from the same sentence — do not
re-introduce the defect one release later. (b) The live register's
`am_chipset.c` TU-split row still reads "6,320 lines after R0426; R0427
adds an eighth engine"; the file is **7,090** lines at HEAD and R0428
adds the sprite phase. ADR-0037 extended that row; ADR-0038's
Consequences does not mention it. Extend it (owner and trigger
unchanged) — the §16.2 residual is carried, not resolved, and residuals
in this project carry an owner and a trigger.

**C7 — F-DS11's disposition is right; its justification is not.** I
opened Figure 6-9 myself and read the box: "*Five clocks must occur
before the data fetched for a particular position can appear on-screen.
For example, if data fetch start is $38, data will not be available for
display until clock number $45. It is available at $45 because display
processing does not begin until all of the bit-planes for a particular
pixel have been fetched.*", with "Data fetch completed for cycle $38"
drawn at `$40`. I confirm the record's arithmetic: R0427's F-DN7 puts
the first pixel at cck `$40.5` = 64.5 = lores 129 = `DIWSTRT $81`'s edge,
and `$45` = 69 is 4.5 CCK = **nine lores pixels** later, which under the
manual's own standard `DDFSTRT $38`/`DIWSTRT $81` pair would leave nine
pixels of open window with no data on every standard display — a
rendering no part of the manual describes. Family B's weighting (a
worked system over a single box) genuinely favours the arithmetic, and
"recorded outlier, C-DN10 unchanged" is the right disposition; a
corrective release on the R0414 precedent is **not** warranted, because
at R0414 the figure was decisive against a weaker basis (axis-label
proximity), whereas here the competing basis is node0072's explicit
worked arithmetic.

What is wrong is the sentence "*exactly the kind of second primary
statement C-DN10's trigger anticipates*". C-DN10's trigger, as ADR-0037
D10 writes it, is "*a hardware or Visual-derived trace of the first
pixel against the BPL1DAT landing*" — a figure text box is neither, so
nothing fired. The substantive change is that **C-DN10 now stands over a
corpus conflict rather than over a corpus silence**, which is a stronger
statement about the convention, not a weaker one. Say that, and give the
row a second, cheaper discharge trigger (any third primary statement, or
a Visual-derived trace) so it is not left with only an experiment nobody
in this project can run yet.

**C8 — Three cheap Gate 4 obligations are missing.** (a) **ATT on the
even channel has no effect** — node003F's bit map says "ATT Sprite
attach control bit (**odd sprites**)" and D3 reads bit 7 of
`spr_ctl[2k+1]` only; nothing pins that the even channel's bit 7 is
inert. (b) **`den_spr`'s bit layout under attach** — C-DS4 says each
channel records *its own* code even when attached, and R0429 depends on
it; obligation 5 pins only that presence is recorded everywhere.
(c) **A mid-line BPLCON2 change** — C-DS5 and C-DS8 say the placement
bits are read per period, and no obligation tests a Copper MOVE to
BPLCON2 changing the placement from the next period. All three are one
assertion each.

**C9 — D5 does not say who reads `am_display_line_t.sprites`.** R0429's
collision logic runs *inside* the machine and can read
`chipset->den_spr` directly; it does not need the accessor. The only
consumer outside the machine is the Gate 4 host harness (§15.7,
observation without ownership violation). Publishing machine state
across the §21.3 boundary needs its reason stated (§7.2) — ADR-0037 D5
stated it for `den_code` ("what the machine-visible effect … is computed
from … and what the sprite merge needs"), and D5 here should do the
same, in one sentence.

**C10 — Two bound imprecisions.** (a) D8 says
`tests/check_denise_structure.sh` is "extended (**the three-way order
`spr_tick` < `den_tick` < `blt_tick`**; the `den_spr` bound; the new
reset lines; `den_sprites` called from exactly one site)". Check (1) of
that script **already** asserts exactly that triple, by name, with the
expected string `spr_tick\nden_tick\nblt_tick`. Say the order check
already covers it and name only the genuinely new checks — otherwise
Gate 3 either duplicates a check or reports an "extension" it did not
make. (b) D3's parenthetical calls ADR-0037 D3 **step 4** the step
"which yields the playfield's `code`/`rgb` for the period and
`in_window`". Step 4 yields `in_window` and, in the *closed*-window
case, the border's `(0, COLOR00)`; the playfield's `code`/`rgb` are step
5's. ADR-0037 D9 and this release's own Gate 0 record both say "the
merge point is D3 **step 5's** output before step 6". Align the wording
(the insertion point is unambiguous either way in the code, which folds
step 5 into step 4's branch — but the ADR is the authority, not the
code, per §11.1).

**C11 — The Amends header's F-SP11 accounting is imprecise.** ADR-0028
D6 lists **four** elements: (1) serial output and all video semantics;
(2) the DMA-off vertical bar; (3) the blitter's use of open odd slots;
(4) collision and priority registers (CLXCON/CLXDAT/BPLCON2's sprite
fields). ADR-0038 calls what it discharges "F-SP11's first element —
serial output, the horizontal comparison, colours 16–31, attachment,
sprite/playfield priority, the DMA-off bar", which spans elements 1, 2
and the BPLCON2 half of 4. Element 3 was settled at R0426 (ADR-0036
discharges ADR-0028 D4/C-15 and annotates ADR-0028). Account for all
four explicitly — which are discharged here, which was discharged at
R0426, and that CLXCON/CLXDAT remain R0429's. The ADR-0028 annotation
Gate 3 writes will be read years from now by someone holding only
ADR-0028's own list.

---

## Observations (no action required; recorded so they are not rediscovered)

**O1 — the Gate 0 record is the best-swept in the phase.** 745 nodes,
156 hits, 156 disposition rows, identical node set, identical per-node
hit counts. I could not make the sweep disagree with the table in any
way.

**O2 — Figure 6-9's artefacts do not match the record's account of its
own act.** The record says the GIF "was decoded by a pure-Python LZW
decoder and written as **two** 1200-pixel PNG halves" at this release's
Gate 0. What exists in the shared scratchpad is `f69_0.png`,
`f69_1.png`, `f69_2.png` and `f69_left.png`, all dated **2026-09-02** —
before R0427's own Gate 0 record was written and before R0428's kickoff.
I read the box, the `$40` arrow, the "‡" footnote ("These operations
only take slots if the associated operation is being performed. Note:
Copper Data Move instruction require 4 slots. Copper Data Wait
instruction require 6 slots.") and the `$D8` hardware fetch stop from
those images myself, and **the record's content is confirmed**. This is
a process-record accuracy point only, raised because §7.2 applies to the
project's account of its own work as much as to the machine's.

**O3 — the effort statement in `CLAUDE.md` is still untrue of the
files.** Neither `.claude/settings.json` nor `~/.claude/settings.json`
carries an `effortLevel` key. Fifth consecutive review to record it.
Francesco's to fix or to retire; no release is blocked by it.

**O4 — F-DS14's margin is narrower than it reads.** The sprite slots are
cck `$15`–`$33` = lores 42–102, and a sprite's display position is
`HSTART + 65`, so any HSTART below about 38 would put the horizontal
comparison *inside* the sprite DMA region. The claim as written ("all
before the first visible position of **any standard window**") is
correctly hedged, and D6's tick order makes the model right either way
— `spr_tick` lands the words before `den_tick` compares in the same
colour clock. Recorded so a future release does not rediscover it.

**O5 — C-DS1 and C-DN10 are jointly load-bearing for registration.** The
playfield pixel carries a 6-period tap (C-DN10); the sprite pixel
carries none (C-DS6). Sprite/playfield alignment therefore rests on the
*sum* of the two conventions, and C-DS6's trigger — "a hardware trace of
a sprite's edge against a bitplane edge" — is the experiment that tests
the sum, not either alone. Worth one sentence in C-DS6.

**O6 — obligations 6 and 7 describe the same mechanism twice.**
Obligation 6 says a POS write "moves it on the next line"; obligation 7
says a rewrite to a position still ahead of the beam re-matches in the
same line (C-DS2). Not a contradiction, but obligation 6 should read
"on the next line unless the new position is still ahead of the beam".

**O7 — the chip-column argument is in the record but not in the ADR.**
node0060 gives SPRxDATA/SPRxDATB the column `D` and SPRxPOS `A D`. That
is the §14.2/§15.6 licence for `den_tick` to read `spr_data`,
`spr_datb`, `spr_pos` and `spr_ctl` directly, and it is worth one
sentence in D3 — it is the difference between "Denise reads its own
registers" and "one engine reaches into another's state".

**O8 — the arithmetic after B2's correction.** 1,317,112 + 1,872 =
**1,318,984**, achievable exactly (both figures are multiples of 8 and
the struct's alignment is 8). R0427's own D1 sum was approximate against
the compiler's answer, so state the compiler's figure as the authority
even when the arithmetic is expected to land.

---

## Boundaries touched, and how

**§14.2 Layer Responsibility — touched, respected.** The sprite pipeline
lives entirely in the machine layer; no layer is bypassed. `den_tick`
reads Denise's own registers (O7) and R0427's window/colour state, and
writes only D1 scalars.

**§14.3 No Leakage — touched, respected, and strengthened.** The merged
colour is computed in the machine, not in the presentation layer, which
is what §19.3 requires ("Video output must originate from the recreated
Denise behavior") and what ADR-0037 D5's option (b) decided. R0428 adds
sprite priority to the machine side of that boundary, which is where the
Exec §18.3 correction ADR-0037 recorded says it must be. No platform
detail enters the model.

**§14.4 HAL boundaries — touched only arithmetically.** The single
change outside `src/machine/` is the `sizeof(am_machine_t)` figure in
`src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` (B2). No Amiga behaviour
enters the HAL; no HAL behaviour enters the machine.

**§15.6 State Ownership — touched, respected.** The chipset subsystem
owns the sprite registers, the serializers and the Display
Representation. The new state is scalars and fixed arrays inside
`am_chipset_t`; no allocation, no pointer, no shared ownership. Two
documented readers of one owner's state (E12), which §15.6 permits and
which is the hardware's own arrangement.

**§15.7 State Visibility — touched; C9 applies.** The third accessor
pointer publishes machine state for observation. The reason must be
stated, not assumed.

**§16.2 Component Isolation — touched, residual carried.** The sprite
phase is bounded to one static helper called from one site, which keeps
`den_tick` independently understandable. But `am_chipset.c` grows again
— 7,090 lines at HEAD, and the TU split remains **blocked** by
`check_bus_discipline.sh` check (4)'s by-name exemption. C6(b) extends
the register row rather than resolving it; resolving it is a
maintainability release's work, not this one's (§6.5).

**§16.3 No Hidden Coupling — touched, respected.** The `spr_tick` →
`den_tick` dependency becomes an explicit CONSTRAINT with a structural
check that already exists (E11). No new direct cross-engine call is
introduced — R0427's `den_load` remains the only one, still bounded to
two sites.

**§16.4 Component Communication — touched, respected.** Ordering rules
are stated for every new interaction (D6); C-DS5 states when a write is
seen; C-DS8 states when the control bits are read.

**§7.3 Priority Order — correctly applied.** *Historical fidelity* wins
throughout: the manual's cyclic priority case is reproduced rather than
simplified (E4); the sprite pixel stays a lores pixel inside a hires
pipeline (F-DS9) rather than being made uniform; the attach rule is
taken from the revert sentence rather than given an overlap test (E3).
*Architectural correctness* decides the merge point (inside `den_tick`,
one pass, one owner) over a second pass over the line buffer.
*Maintainability* decides the single-helper bound. *Reproducibility* is
served by scalars-only state under sixteen memcmp suites. *Performance*
is explicitly deferred to C-DN8's measured trigger. *Development
convenience* decides nothing — the ADR takes the harder reading in every
one of the three places where an easier one existed (the cyclic
resolver, the per-channel presence, the playfield-path HAM hold).

**§7.5 ADR required — yes, and ADR-0038 is the right instrument.** All
five §7.5 elements are present: problem (Context), alternatives (seven,
each with its rejection reason, and each a real alternative rather than
a straw one — I checked that the "combined `rgb`" alternative is
genuinely wrong on node0159's case, which is the test of whether an
alternatives list is honest), chosen solution (D1–D9), technical
consequences, future implications. **No new ADR beyond ADR-0038 is
needed**, and that is a conclusion rather than a default: the amendments
this release makes to ADR-0028 (F-SP11 accounting) and ADR-0037 (D5's
buffer, D6's constraint, C-DN2's refinement) are annotations to ratified
decisions whose *mechanisms* are unchanged, and they travel with
ADR-0038's own ratification, which is the same instrument ADR-0037 used
for ADR-0026 and ADR-0025. The publication boundary is not reopened.

**Milestone scope — inside it.** Custom Chipset, Denise phase, the
second of three (R0427 / R0428 / R0429) under R0412's F-SP11 partial
order, as the live register records. OCS only: ECS's SHSH1/SHSH0,
SuperHires sprites and their colour multiplexing are excluded with a
sourced discriminator (F-DS12, node00A5's own ECS column, which also
finally *explains* the SRC-3 row rather than merely carrying it).
Roadmap §12 is not approached.

**Nothing here should send the release backward to Gate 0 or Gate 1.**
The scope cut (R0428 = serializers + attach + priority + merge + presence;
R0429 = CLXCON/CLXDAT) is the right one and is the cut the live register
already anticipated. The specification is right in every mechanism I
checked. B1, B2 and C1–C11 are all repairs to ADR-0038's own text and
bounds.

---

## Verdict

**FAIL with bounded remediation.**

- **Blockers (2):** B1 — D8's bounds are enumerated rather than swept
  (eight falsified in-code claims outside them, one in a file D8
  excludes by name, plus two sites needing a stated dated-disposition);
  B2 — D1's growth arithmetic is wrong (1,864 → **1,872**) and D8 binds
  Gate 3's `_Static_assert` to it.
- **Conditions (11):** C1 C-DS9 is not implementable inside D8's bounds;
  C2 `pf1`/`pf2`'s spelling in `den_sprites` unspecified; C3 C-DS1's
  alternatives and counter-evidence understated; C4 C-DS9's literal
  counter-reading unnamed; C5 node00C8's internal comparator conflict
  missing from Family B; C6 two stale counts (sixteen suites; the TU-split
  row); C7 F-DS11's justification misdescribes C-DN10's trigger; C8 three
  missing Gate 4 obligations; C9 the `sprites` pointer's consumer
  unstated; C10 two bound imprecisions; C11 the F-SP11 accounting.

The architecture is endorsed. Every mechanism I could check against the
manual is correct, and three of them — the attached-pair rule, the
cyclic priority resolution and the playfield-path HAM hold — are better
derivations than the release needed to make. What fails is the *bounds
and arithmetic* layer of the document, in the two exact species this
project has blocked on before and had just declared closed.

**This verdict is a recommendation for Francesco's approval, not a
gate-pass.** Final authority over architecture, ADR ratification and
release approval rests with him (Manifest, *Human and AI Collaboration*;
Roadmap §3). Nothing here approves R0428 forward past Gate 2.
