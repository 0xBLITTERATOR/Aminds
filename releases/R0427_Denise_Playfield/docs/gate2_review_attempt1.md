# Gate 2 — Architecture Review (attempt 1) — R0427 / ADR-0037

**Reviewer:** Opus 5 (`gate-architecture-review`), blind/independent —
no sight of the drafting session; every in-repo fact, every AHRM quote
and every derived number re-derived here from the corpus and the code.
**Model in force:** Opus (`claude-opus-5`), the subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply: this is the **Custom Chipset** milestone, and that phase closed
2026-08-24 (`CLAUDE.md`). **No fallback observed.**
**Effort, stated rather than assumed (§7.2):** neither settings file in
force carries an `effortLevel` key —
`/home/francesco/projects/Aminds/.claude/settings.json` contains a
`permissions` block only (no model pin, as the Gate 0 record states),
and `~/.claude/settings.json` contains `"model": "opus"`,
`"agentPushNotifEnabled": true` and a `permissions` block. **`CLAUDE.md`
asserts that the user file "already forces `effortLevel: max`
globally"; as of this review that is no longer true of the file.**
Recorded, not worked around — the session cannot observe its own effort
level, so this review states the configuration it read rather than
claiming a level.
**Date:** 2026-09-03.
**Artifacts reviewed at HEAD `fd86fba`:** `docs/adr/0037-denise-playfield.md`;
`releases/R0427_Denise_Playfield/docs/research_gate0.md` (commit 5410962);
`releases/R0427_Denise_Playfield/R0427_Denise_Playfield.md`.

**Verdict: FAIL with bounded remediation.** Four blockers. The
architecture is right — the delay-tap mechanism, the engine placement,
the colour selection and the Display Representation's shape all survive
this review intact and should be preserved verbatim. None of the four
blockers asks for a redesign; three are corrections to claims and
bounds, one is a specification sentence whose literal reading is a
wrong machine.

Gate 0's escalation finding is not re-litigated. It is confirmed by
reading the code: nothing in `am_chipset.c` produces a pixel, no
participant runs faster than one colour clock, and `am_machine_t` has
no video representation of any kind.

---

## Endorsed — preserve through remediation

These are correct, and several are better founded than the ADR claims
for them. I re-derived each one.

- **The delay tap (D3 steps 2-3), and it is the ADR's best decision.**
  I verified the mechanism reproduces node0088's *"For each pixel of
  delay, the on-screen data shifts one pixel to the right"* in **both**
  resolutions, which is not obvious and is the thing a load queue would
  have got wrong. Lores: units are 8 CCK apart (32 hires periods) and
  each load yields 16 lores pixels = 32 periods, so the serializer
  stream is contiguous by construction; the tap offset `6 + 2·d` is
  always **even**, so the tapped value stays constant across each
  (even, odd) period pair and lores pixels remain aligned to the pixel
  grid rather than smearing by one period. Each unit increment of `d`
  therefore delays by exactly one lores pixel. Hires: units are 4 CCK
  apart (16 periods), each load yields 16 hires pixels — contiguous —
  and each unit increment of `d` delays by two hires pixels, which is
  node0088's *"In high resolution mode, scrolling is in increments of 2
  pixels"* falling out of the same constant instead of being a special
  case. Maximum tap `6 + 2·15 = 36` fits the `u64` with room. The
  rejection of a load queue in favour of the history register is right
  on §7.3-2 and §7.2 both.
- **F-DN7's arithmetic, verified end to end against the frozen tables
  and against the code.** `k_bpl_cell_plane_lores[8] = {0,4,6,2,0,3,5,1}`
  and `k_bpl_cell_plane_hires[4] = {4,2,3,1}` are in `am_chipset.c:2931-2932`,
  and `bpl_tick` indexes them with `cell = (hpos - w.start) & (unit-1)`
  (`am_chipset.c:3161`), so **plane 1 lands at unit+7 (lores) and unit+3
  (hires)** — the ADR's claim is exactly the code's behaviour. A load at
  colour clock `w` emitting from period `4w` with a 6-period tap gives
  the first pixel at `4w+6`: lores `4(u+7)+6 = 4u+34 = ` CCK `u+8.5`;
  hires `4(u+3)+6 = 4u+18 = ` CCK `u+4.5`. Both match node0072's own
  fractions verbatim (`$81/2 - 8.5 = $38`, `$81/2 - 4.5 = $3C`), which I
  re-read in the corpus. The derived "1.5 CCK after the BPL1DAT landing
  in both modes" is arithmetically forced by those two, and the ADR
  correctly carries it as a **labelled inference** with its own trigger
  (C-DN10) rather than as a transcription. The CPU-write asymmetry is
  the C-BL18 shape and is correctly stated: `cop_tick` performs its MOVE
  synchronously via `am_chipset_custom_write_offset` (`am_chipset.c:3377`),
  so a Copper write at `w` is visible to a `den_tick` placed after it at
  `w`; a CPU write lands after the tick and is first serialized at `w+1`.
- **The window derivation (D3 step 4).** Verified against node002E and
  node0071: `HSTART = ` DIWSTRT bits 7-0 (H8 = 0), `HSTOP = ` DIWSTOP
  bits 7-0 + 256 (H8 = 1), VSTOP's V8 the complement of V7. The existing
  `bpl_vertical_open` (`am_chipset.c:3063`) already computes VSTART/VSTOP
  with exactly that rule, so D8's "one spelling" obligation is
  satisfiable by **calling the existing helper**, with no refactor at
  all — better than the licensed lift D8 offers. And the composition is
  self-checking: with `p = 2·hpos + (q ≥ 2)`, DDFSTRT `$38` puts the
  first pixel at period `4·64+2`, i.e. `p = 129`, which is HSTART `$81`
  to the pixel; DDFSTOP `$D0` gives 20 units = 320 pixels = positions
  129-448 against `HSTOP = $1C1 = 449`. The standard PAL window falls
  out of the mechanism rather than being asserted.
- **D4's colour selection, all four rules, checked against the primary
  text.** Dual playfield against node007A (Tables 3-10/3-11/3-12,
  transparent 000, PF2 → COLOR9-15) and node007B (PF2PRI bit 6) — the
  front/back/background rule is right, including Figure 3-12's
  background-shows-through legend. HAM against node008F's four
  activation conditions and its four 6-5 combinations, and against Table
  3-19: `ctrl = b6≪1 | b5`, with `01` → blue, `10` → red, `11` → green,
  and the masks `$FF0`/`$0FF`/`$F0F` are each exactly right for
  node0067's R/G/B bit layout (11-8 / 7-4 / 3-0). EHB against node0098:
  `color[code & 31]` (planes 1-5 select; plane 6 masked out of the
  index) then `(rgb >> 1) & $777`, which I expanded — it is *exactly*
  `((R>>1)<<8)|((G>>1)<<4)|(B>>1)`, the per-component halving, with no
  cross-component bleed. The ordering (dual → HAM → EHB → normal) is
  consistent with node0022's own HOMOD gloss.
- **D6's engine placement, against the code and against ADR-0036.** The
  current order in `am_chipset_tick` is `aud, dsk, ser, bpl, cop, spr,
  blt, derive_ipl`. Placing `den_tick` between `spr_tick` and `blt_tick`
  keeps ADR-0036 D6's "`blt_tick` last" literally true, and — I checked
  the script rather than the claim — `tests/check_blitter_structure.sh`
  check (1) matches on the alternation
  `(aud|dsk|ser|bpl|cop|spr|blt)_tick\(chipset` and therefore does not
  see `den_tick` at all, so the frozen guard neither fails nor needs
  amending. The §16.4 both-halves treatment (constraint after `bpl_tick`
  and `cop_tick`, free relative to `spr_tick` **this release**, with the
  R0428 constraint recorded in advance) is the discipline ADR-0029 D7
  and ADR-0036 D6 set, applied correctly.
- **D5's "colour AND planar code" retention.** This is the decision that
  keeps R0429 possible without foreclosing anything, and it is correctly
  sourced: node015C's *"Collision detection depends only on the actual
  bits present in the odd-numbered or even-numbered bitplanes"* is
  verbatim, and it is what makes a planar per-pixel record the right
  thing for the machine to keep. 3 bytes per period is a cheap price for
  an open door.
- **The state shape (D1) and its arithmetic.** `2 × 912 × 3 = 5472` bytes
  of buffers + 64 of colours + ~72 of scalars ≈ 5.6 KB — the figure is
  right. 912 = 4 × 228 bounds the NTSC long line and `u = 4·hpos + q <
  912` holds by `hpos < 228`. Scalars in `am_chipset_t`, no allocation,
  covered by the existing cross-instance memcmp suites for free: ADR-0028
  D1's shape, correctly reused (§6.5).
- **D7's no-effect bits, each sourced.** node0076's *"The color burst
  enable does not affect the RGB video signal"*, node0092's ZD-during-
  blanking for GAUD, node0022's ERSY gloss, node023C's `ZD* Background
  indicator` pin — all four verified verbatim. Declining to model the ZD
  pin while noting it is derivable from `den_code` is the right call.
- **Gate 0's Family-A completeness, mechanically reproduced.** I re-ran
  the record's own pattern over all 745 mirrored nodes: raw file-level
  matching returns **745/745** exactly as the record discloses (the
  navigation bar's `title="3 Playfield Hardware"` attributes), and
  body-text matching returns **271** nodes whose set is **identical,
  node for node, to the record's disposition table** — zero in my set
  absent from the record, zero in the record absent from my set. That is
  the strongest completeness result I have been able to reproduce for
  any Gate 0 record in this repository. Quote fidelity is likewise very
  high: I spot-checked fifteen quotations across node0023, 0027, 0042,
  004C, 0063, 0067, 0068, 006F, 0070, 0071, 0072, 0076, 0088, 008B,
  008F, 0093, 0097, 0098, 00A2, 012B, 0159, 015B, 015C, 015D, 023C and
  found **every one verbatim**, including the Figure 3-4 transcription
  (planes 5..1 → COLOR28/18/11/6, confirmed against the node's own
  drawing) and the three listings' register values.

---

## Blockers

### B1 — A-iv-quater violated: Figure 7-2 exists, the record says it does not, and the figure inventory is wrong by seven nodes

The record states:

> "Figure 7-2 'Analogy for Video Priority' (node0158) has no drawing in
> any node — text only. … The Hard_Pics inventory of the corpus is
> twelve nodes (02CB, 02CE, 02CF, 02D0, 02D4, 02D5, 02D6, 02D7, 02D8,
> 02DA, 02DB, 02DC)"

Both sentences are false, and I verified both mechanically.

`node0158.html` — which the record dispositions **USED** — contains an
outbound link to `node02E2.html`, and `node02E2.html` is
`Hard_Pics/7-2.pic`: Figure 7-2 exists as an image node, exactly like
Figures 3-12, 3-23 and 3-24 that the record did open. The actual
Hard_Pics inventory is **nineteen** nodes, not twelve: the twelve listed
plus **02DD (6-13), 02E2 (7-2), 02E4 (8-1), 02E5 (8-3), 02E6 (8-5),
02E7 (8-6), 02E8 (8-10)**.

This is precisely the defect `GATE0_RESEARCH_PROTOCOL.md` A-iv-quater
was installed to prevent, and its rule is unambiguous: *"for every node
dispositioned USED, extract its outbound links, and disposition every
figure node among them by opening the image, not by inferring its
content from the prose that links it. State the figure count and list
them."* It also breaches A-v (an absence claim written without the
corpus behind it) and §6.4. The protocol's own founding case is 8-3 —
`node02E5`, one of the seven this record's inventory omits.

Materiality, stated honestly: Figure 7-2 illustrates playfield/sprite
priority placement, which is **R0428's** subject, so it is unlikely to
move an R0427 decision — but the protocol's own words on that are
*"that is luck, not method."* The concrete harm is downstream: the
record hands 4-11 and 4-13 to R0428 **from this list**, and R0428 will
inherit an inventory that is missing seven entries including the one
figure in its own subject area.

The mirror in the scratchpad contains only five `.gif` files (02CE,
02CF, 02D0, 02D4, 02DD), so I could not open `node02E2`'s image myself
to close this from the reviewer's side.

**Remediation (bounded):** fetch and OPEN `node02E2`'s image; record its
content in F-DN15 or a new finding; retract the "no drawing in any node"
sentence; correct the Hard_Pics inventory to nineteen with all seven
additions dispositioned (02DD → R0426's, closed; 02E4-02E8 → chapter 8,
R0418/R0422's or out of scope; 02E2 → this release's chapter-7 material,
consumed by R0428).

### B2 — D8's "exhaustive" Gate 3 bounds omit three pre-R0427 test sites that D2 falsifies, and Gate 4 obligation 11 is unachievable as written

D8 lists exactly one test file as touched: `test_agnus_skeleton.c`'s
`$DFF180` witness. Obligation 11 then requires *"every pre-R0427 suite
green and unmodified except the witness relocation."* I swept the
repository for every dependence on `$DFF180`/`$0180`/COLOR00-as-unclaimed
(the standing blast-radius discipline: sweep, do not enumerate from
knowledge). Three further sites depend on it, and D2 falsifies all three:

1. **`tests/machine/test_sprite_dma.c:476-483` — a hard FAIL.** It calls
   `am_chipset_custom_decode(0x0180u, &sel, &cls)` and asserts
   `cls == AM_CHIPSET_CUSTOM_CLASS_NONE`, with the message *"…and the
   region's neighbours stay UNCLAIMED - $11C, $11E and COLOR00 $180
   decode to CLASS_NONE."* The moment $180 becomes a WRITE select this
   assertion fails and `verify` goes red. Gate 3 would then be forced
   outside its own exhaustive bounds to get a green build — the exact
   inversion of the §11.1 authority order.
2. **`tests/machine/test_machine_interrupts.c:91, 491-493` — silent
   rot.** `#define REG_UNCLAIMED_W 0x00DFF180u /* COLOR00 - still
   unclaimed */`, asserted as *"an unclaimed write address ($DFF180,
   COLOR00) still swallows its write"* by writing `$FFFF` and reading
   back `$0000`. Because D2 keeps reads on the window placeholder, this
   **still passes** after R0427 while the sentence it asserts has become
   false — the write now lands in `color[0]`. That is R0372's and
   R0418's vacuous-assertion failure mode, and this file's own R0416
   comment block warns about it in so many words (*"the assertion would
   have gone on PASSING while the claim it makes went false, which is
   silent rot"*).
3. **`tests/machine/test_copper.c:134, 666-684` — silent rot.**
   `#define OFF_COLOR00 0x0180u /* >= $80, unclaimed here: allowed, and
   vanishes */`, and an assertion whose message reads *"COLOR00 $180 is
   allowed (>= $80) and vanishes, because Denise does not exist yet and
   a stored-but-meaningless register is what Sec 7.2 forbids."* After
   R0427 the MOVE no longer vanishes; the CHECK's field list does not
   include `color[]`, so it passes on a false sentence. Six further
   uses (lines 628-630, 1486, 1526, 1560, 1604, 1682-83) use
   `OFF_COLOR00` as a deliberately inert MOVE target; those stay green
   (they are two-machine memcmp comparisons) but their premise changes.

Two stale in-code claims are in the same blast radius and also unlisted:
`include/aminds/am_chipset.h:115-120` (*"BPLCON1 $102 and BPLCON2 $104
are NOT here … They keep the window's placeholder until Denise decides
their semantics"*) and `src/machine/am_chipset.c:2007-2010` (*"ABSENT ON
PURPOSE"*). R0427 **is** the release those comments defer to; leaving
them is the erratum this project committed two days ago at `8c697c8`,
repeated.

**Remediation (bounded):** add the three test files and the two comment
sites to D8's bounds with a stated disposition each; restate obligation
11 as "every pre-R0427 suite green, unmodified except the four named
sites, each site's change being a claim correction rather than a
behaviour change"; and decide explicitly where `REG_UNCLAIMED_W` and
`OFF_COLOR00` move to (the reserved block $1F0-$1FE, the same
permanent-witness convention D2 already applies to the
`test_agnus_skeleton.c` witness).

### B3 — D3 step 1, read literally, drops the second half of the 16th lores pixel of every word

D3 step 1 reads:

> "If `den_sr_left` > 0 and (HIRES, or q is even): for each plane i,
> out_i := bit 15 of `den_sr[i]`; then, in lores only on even q and in
> hires every q, `den_sr[i]` <<= 1 and `den_sr_left` −= 1 … If
> `den_sr_left` = 0: out_i := 0 — the serializer is dry (C-DN5). In
> lores the same out_i is presented for both periods of the pixel"

Trace the literal reading through one lores word loaded at period `4w`:

- period `4w+30` (q = 2): `den_sr_left` = 1 > 0 and q even → `out :=`
  bit 15; shift; `den_sr_left` → **0**.
- period `4w+31` (q = 3): the guard fails on *both* conjuncts, so the
  hold clause never runs; the dry clause `if den_sr_left = 0: out := 0`
  fires, and the pixel's second period emits **0** instead of repeating
  the bit.

With contiguous fetch the reload arrives at `4w+32`, so nothing masks
it: **one in every sixteen lores pixels loses its second hires period**,
on every line of every lores display. The intended machine is obviously
the other one — `out_i` is a held output latch, and the dry test belongs
only at a pixel boundary where a *new* bit would be taken — but under
§11.1 Gate 3 implements the approved spec, and the wrong reading here is
the literal one. The redundant inner qualifier ("in lores only on even
q") on top of a guard that already requires `q` even is the tell that
the sentence was compressed past the point of being unambiguous.

Hires is unaffected (`den_sr_left` reaches 0 at period `4w+15` and the
reload sets 16 at `4w+16`).

**Remediation (bounded, text only):** restate step 1 as two explicit
cases — *at a pixel boundary* (`HIRES`, or `q` even): if
`den_sr_left > 0` then `out_i :=` bit 15, shift all six, decrement once;
else `out_i := 0` (dry, C-DN5). *Otherwise* (lores, odd `q`): `out_i` is
unchanged, the latch holds. Add the corresponding Gate 4 obligation:
sixteen consecutive lores pixels of a word are each two identical hires
periods, the sixteenth included.

### B4 — D8 Gate 4 obligation 1's lores expectation contradicts the listing it is derived from

Obligation 1 requires the node02CC lores listing to produce, as an
oracle, *"from line 44 to 299, lores positions 129-448 …"*.

node02CC writes `DIWSTOP $F4C1` — the **NTSC** value — which under
node0071's complement rule (and under `bpl_vertical_open`'s
implementation of it, which I read) gives `V7 = 1`, `V8 := 0`, `VSTOP =
244`: **lines 44-243, not 44-299.** The listing's own bitplane fill
confirms it — 8000 bytes at 40 bytes per line with `BPL1MOD = 0` is
exactly **200 lines**, the NTSC window's height. 44-299 is the PAL
`DIWSTOP $2CC1` window, which this listing does not write. All three
listings (02CC, 02CD, 02D1) use `$F4C1`.

The horizontal half of the obligation is right (positions 129-448, eight
pixels of COLOR01 `$0FF0` alternating with eight of COLOR00 `$0F00`
starting with COLOR01, from `$FF00FF00` MSB-first — I verified the
listing's values and the pattern).

The same obligation's hires clause is not wrong so much as underived:
*"the character rows repeating every 8 lines"* is asserted, but node02CD
sets `BPL1MOD = BPL2MOD = 80` for an **interlaced** display, and under
this release's declared substitution (LACE stored, not consumed) the
pointer advances 80 fetched + 80 modulo = 160 bytes per displayed line,
i.e. two CHARLIST source rows per displayed line. The 8-line period is
not derivable from that without doing the arithmetic, and the ADR has
not done it.

**Remediation (bounded):** correct the lores expectation to lines
**44-243**, or state a deliberate PAL substitution of `DIWSTOP $2CC1`
together with the extra bitplane data it requires, as a recorded
substitution in R0426 D11.1's style. Restate the hires expectation as a
property derived from the listing's own arithmetic under the LACE
substitution (640 hires pixels per line, white `$0FFF` on blue `$000F`,
the displayed row advancing two CHARLIST entries per line because
`BPL1MOD = 80` and the field alternation is not modelled), and record
the substitution.

---

## Conditions (apply before ratification; they do not require a re-attempt on their own)

- **C1 — "b5 = b6 = 0 in hires" is contingent, not structural.** D4 step
  1 says *"Hires dual playfield needs no special case: planes 5 and 6
  have no fetch cells in hires and b5 = b6 = 0"*, and step 4 and F-DN9
  repeat it. But `den_load` copies **all six** `bpl_dat[]` latches
  unconditionally, and D3 step 3 masks only for `i > BPU`. In hires with
  `BPU = 6`, planes 5 and 6 serialize whatever is in `bpl_dat[4..5]` —
  stale from a previous lores program, or written directly by the CPU
  (node0023: *"They may also be written by either microprocessor"*).
  Zero is the reset value and the ordinary case, not a construction.
  The emergent behaviour is arguably the historically right one — Denise
  has no notion of fetch cells — which makes this a wording defect, not
  a design defect. Restate as: Denise serializes all six latches in both
  resolutions; in hires the fetch engine never refills planes 5-6, so
  Tables 3-12/3-18's colour limits **emerge** from the fetch pattern
  rather than from a rule in Denise. Add a Gate 4 obligation pinning the
  actual behaviour (hires, `BPU = 6`, CPU-written BPL5DAT/BPL6DAT).
- **C2 — the line boundary is underspecified for NTSC and for the frame
  wrap.** D3 says `den_done_units := 4 × its length (the timing's 227 or
  228)`. `am_timing_line_length()` returns the length of the **current**
  line (`current_line_length()` keys on `vpos & 1` for NTSC,
  `src/machine/am_timing.c:31-37`), and at `hpos = 0` the timing already
  shows the *new* line — so querying it at the boundary yields the wrong
  length for the line just completed on every NTSC line. `den_done_vpos`
  is likewise undefined at `vpos = 0` (the completed line belongs to the
  previous frame). Invisible on the PAL reference machine, wrong on the
  NTSC profile ADR-0020 composes. Specify it self-consistently: carry
  the count of periods actually emitted into the buffer during the line
  and publish that (one extra `u16`), with `den_done_vpos` latched at
  line start — no timing query, both standards, wrap included.
- **C3 — D5's accessor needs a lifetime contract.** `am_chipset_display_line`
  returns *pointers into* the completed buffers, and D5 says two buffers
  give "the completed line … stable for a whole line time." That is a
  **64 µs** validity window, and D5 states it as a design nicety rather
  than as the contract it is. A consumer that holds the pointer across a
  line boundary reads a buffer being rewritten — annex A.1 condition 2's
  hazard one level up, in the machine's own interface. State explicitly:
  the returned pointers are borrowed and valid only until the machine's
  next line boundary; the Display Representation is the machine's
  **state**, not an inter-core work item; sizing and lifetime of the
  work-item queue that carries a line to a presentation worker belong to
  the Platform Output ADR. Without that sentence, R0430-and-later will
  discover the constraint by measurement instead of reading it.
- **C4 — the publication-boundary decision must appear in the ADR as a
  decision, not a recommendation.** See the dedicated section below.
  D5's heading, its closing sentence ("The decision is Gate 2's"),
  C-DN8's trigger column ("Gate 2") and the Alternatives entry all need
  to be rewritten to record the decision this Gate takes, with the three
  Annex A.1 conditions dispositioned one by one.
- **C5 — the new structural check must assert `den_tick`'s position
  itself.** `tests/check_blitter_structure.sh` check (1) compares the
  engine-call sequence against a fixed list and matches only
  `(aud|dsk|ser|bpl|cop|spr|blt)_tick`. `den_tick` is invisible to it,
  so after R0427 that check passes whether `den_tick` runs before or
  after `blt_tick` — its stated intent ("`blt_tick` must be the LAST
  engine call") silently narrows to "last among the seven named". D8
  already plans `tests/check_denise_structure.sh` with "`den_tick`
  position"; make the obligation explicit and name the reason, so the
  coverage narrowing is recorded rather than discovered. (D6's claim
  that ADR-0036's check stays "literally true" is correct as far as it
  goes — `blt_tick` genuinely remains last — and needs no amendment to
  ADR-0036.)
- **C6 — record the sweep's exact invocation.** The record prints its
  pattern under `LC_ALL=C /bin/grep -a`. I could only reproduce the
  271-node set **case-insensitively**; the case-sensitive run returns
  257, missing fourteen nodes the record does list (0000, 005C, 006C,
  0081, 008D, 0090, 009A, 00B4, 0156, 0170, 0256, 0278, 027F, 0283 —
  including node0170, on which F-DN17 rests). The record's set is a
  strict superset of the case-sensitive one, so nothing is *missing*
  from it; the defect is reproducibility (§7.3-4), not completeness. Add
  the `-i` (or the equivalent Python flag) to the recorded invocation.
- **C7 — F-DN3's ellipsis changes a sentence's grammar.** The record
  quotes *"For each pixel of delay, the on-screen data shifts one pixel
  to the right … You can have up to 15 pixels of delay."* The elided
  words are *"each display field"*, which is what makes the manual's
  sentence a statement about scroll **speed** rather than about a static
  offset. The ADR's static reading is the correct hardware reading and
  Figure 3-24 confirms it (I opened `node02D0.gif`: 21 words fetched,
  a 320-bit window, "This data is displayed if scroll = 0" against the
  last 20 words and "if scroll = 15" against a window shifted one word
  left — and the tap arithmetic reproduces both, delay 15 showing the
  early word's last 15 pixels at the window's left edge). Restore the
  elided words and add the one-line reading, so the inference is visible
  rather than produced by an ellipsis.
- **C8 — the Release Definition Document's status line is stale.** It
  reads *"OPEN — Gate 0 (research) in progress, 2026-09-03"* while Gate
  0 is COMPLETE, Gate 1 is drafted and Gate 2 is running; the Gate plan
  section says the same. §30.9 documentary consistency, and R0400's own
  subject. Everything §30.3 actually requires is present and good —
  objective, scope, exclusions, constraints, expected behaviour,
  completion criteria, machine configuration baseline — and the
  §34.4-vs-§34.5 argument for host-side-only validation this release is
  sound and correctly flags the Roadmap's "framebuffer release inside
  Custom Chipset" alternative as Francesco's call. Only the status
  needs to move.

---

## Observations (no action required; recorded so they are not rediscovered)

- **The COLOR mask is applied at the write, `bplcon1`/`bplcon2` are
  stored as written.** Two conventions for register storage inside one
  decision (D1). Both are defensible and C-DN6 covers the mask; worth a
  half-sentence saying why they differ, or masking at consumption for
  one spelling.
- **HIRES is read at the emit period, not at the load** — it governs the
  shift rate in D3 step 1 as well as the selection in D4. C-DN1 covers
  it by construction ("takes effect from the first hires period emitted
  after it lands"), but a mid-line HIRES change produces a hybrid word
  and it is worth naming that C-DN1 is what defines it.
- **node0088's NOTE**, *"Fetching an extra word for scrolling will
  disable some sprites"*, is not in the record. No action: it is a
  fetch-side consequence that already emerges from the R0395 grid and
  the R0409 arbiter; it is not a Denise fact.
- **node007A says "Bits from PLANE 0 have the lowest significance"** for
  playfield 1 (it means plane 1) — one more slip of the same family as
  the five the Family-B table records, and the only one missing from it.
  No consequence: the ADR uses planes 1/3/5 correctly.
- **The `$DFF180` witness line number** is `:1073` in
  `CUSTOM_CHIPSET_MILESTONE_STATE.md` and `:1072` in the Gate 0 record.
  The `CHECK(` begins at 1072. Cosmetic.
- **`den_line`'s index bound** `u = 4·hpos + q < 912` is guaranteed by
  `hpos < 228`; an explicit assertion would make the guarantee visible
  rather than derivable.
- **The 33rd colour write.** node02D1's `DBRA` loop writes 33 registers
  — COLOR00-COLOR31 plus `$1C0`, which D2 correctly leaves unclaimed.
  The Gate 4 oracle will exercise the placeholder for free.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility — touched, respected.** The release
  creates the Display Representation stage §21.3 names, entirely inside
  the machine layer. Nothing in `src/hal/` gains Amiga behaviour; the
  only HAL edits are the `sizeof(am_machine_t)` figure in
  `src/hal/rpi4/main.c:71` and `mmu.h`, which are size bookkeeping, not
  behaviour. D8 lists both (the R0426 D-1 precedent, correctly carried
  forward this time rather than rediscovered).
- **§14.3 No Leakage — touched, respected, and this is the decision's
  centre.** The publication-boundary choice is exactly a §14.3 question:
  option (a) would move HAM, EHB and palette application into the
  presentation layer, letting a host-side concern (per-line cost on
  Core 1) determine where Amiga video semantics live. Option (b) keeps
  the recreated Denise as the origin of the output, which is what §19.3
  requires in the same words.
- **§14.4 HAL Boundaries — touched at the interface only.** D5's
  accessor is the machine-side end of the future frame-submission
  boundary. C3 asks it to state its lifetime contract so the HAL end can
  be designed against something written down.
- **§15.6 State Ownership — touched, respected.** Every new element
  (serializers, history, hold, colours, both line buffers, the stamps)
  lives in `am_chipset_t`, whose owner is the chipset subsystem —
  §15.6's own example list names "video state" there explicitly. No
  shared state is created. §15.7 is respected: the accessor is `const`,
  recomputes nothing, and does not participate in execution.
- **§16.2 Component Isolation — touched, respected.** `den_tick` reads
  `bplcon0/1/2`, `diwstrt/diwstop`, `color[]`, `bpl_dat[]` (through the
  load) and the timing; it writes only D1's scalars; it touches no
  memory, no bus, no interrupt. It is independently testable through the
  accessor without a display device existing.
- **§16.3 No Hidden Coupling — touched, and the coupling is explicit.**
  The one new cross-component path is `bpl_tick`'s plane-1 landing
  calling `den_load`. It is named, bounded to exactly two call sites,
  and structurally checked (D8). That is the ADR-0026 D3 discipline
  applied to a new writer, correctly.
- **§16.4 Component Communication — touched, both halves given.** D6
  states which orderings are constraints, which are free, and why —
  including the R0428 constraint recorded before it exists.
- **§6.5 Smallest Correct Change — respected, with one licensed
  refactor that turns out to be unnecessary.** D8 licenses lifting the
  vertical-bounds computation into a shared helper "if the existing code
  computes the vertical bounds inline"; it does not — `bpl_vertical_open`
  already exists — so the refactor is not needed and the bound closes
  itself.
- **§7.3 Priority Order — correctly applied.** Historical Fidelity leads
  every decision I checked (the tap over the queue; the previous-emitted
  HAM hold over an invented per-line reset; refusing to consume
  DENISEID/BPLCON3/DIWHIGH). Performance appears only where §7.3 puts it
  — fifth, in the Consequences, as a bounded per-CCK cost — and it is
  not allowed to decide the publication boundary.
- **§7.5 ADR Completeness — satisfied.** Problem, alternatives actually
  considered (nine, each with its rejection reason), chosen solution,
  consequences, future implications: all present and all substantive.
  The Alternatives section is the strongest part of the document.
- **§6.4 No Fabricated Knowledge — satisfied in the ADR, breached once
  in the record** (B1's absence claim). Every pixel rule I checked
  traces to a chapter-3 sentence, table or figure, and the one
  unsourced quantity — the equal 1.5-CCK latency — is labelled as an
  inference and carries a trigger.
- **A new ADR is genuinely required, and ADR-0037 is the right vehicle.**
  Not a default: R0427 creates a state class the machine has never had
  (a representation whose shape binds a future layer), a participant
  running at four times the tick rate, and a decision assigned to this
  Gate by a ratified planning document. §7.5's threshold is met several
  times over. The amendments it declares (ADR-0026 D1/D7, ADR-0028 D6,
  ADR-0025) are correctly scoped, and its refusal to amend ADR-0036 is
  correct (verified against the structural check itself).

---

## The publication boundary — this Gate's decision (Exec Architecture v1.4 §18.3)

Exec §18.3 assigns this decision here and names two coherent placements:
**(a)** publish per-line device state and rasterize on Core 1, or
**(b)** rasterize on Core 0 to native-resolution pixel lines. Annex A.1
develops (a)'s strongest form — the planar/colour cut — as an input,
with three conditions of admission. Gate 0 sourced the register-level
facts §18.3 asked to be verified (F-DN14, F-DN15). I re-derived those
facts from the corpus before deciding.

**The facts, verified independently:**

1. **Collision is the only machine-visible consequence of pixel
   generation, and it is planar.** node015B verbatim: *"Collisions are
   detected when two or more objects attempt to overlap in the same
   pixel position. This will set a bit in the collision data register."*
   node015C verbatim: *"collision detection does not change when you
   select either single- or dual-playfield mode. Collision detection
   depends only on the actual bits present in the odd-numbered or
   even-numbered bitplanes."* CLXDAT's fifteen bits (Table 7-3) name
   only playfield-pair and sprite-pair overlaps; not one of them depends
   on which object won priority.
2. **Priority is not machine-visible.** Exec §18.3's sentence *"sprite
   priority resolution likewise feeds machine state"* has no support in
   the corpus. Gate 0's correction is right and I confirm it. Priority
   must still be resolved in the machine — but because the emitted
   colour **is** machine video state under §19.3, not because software
   can read the outcome.
3. **Nothing reads Denise back.** COLORxx and BPLxDAT are write-only
   (node0067, node0027, node0060); DENISEID does not exist on the 8362
   (node00A2, verbatim). The light pen is the only other beam-visible
   effect and is out of scope.
4. **The mid-line-effective set is COLORxx, BPLCON0/1/2 and BPLxDAT**,
   by Copper MOVE at 2-CCK resolution (node004C: *"4 pixels in low
   resolution and 8 pixels in high resolution"*) or by CPU write.

**Decision: adopt option (b).** The machine rasterizes to native
resolution — one 12-bit colour **and** one six-bit planar code per hires
pixel period — in the authoritative domain; the presentation layer only
converts, scales and paces. I adopt D5's recommendation, and for a
reason D5 states only in passing and which I consider decisive:

**Option (a) cannot be taken without re-implementing Denise outside the
authoritative domain.** Hold-and-modify makes each pixel's colour a
function of the *previous emitted pixel's colour* (node008F: *"the color
of the pixel immediately to the left of this pixel is duplicated and
then modified"*) — a sequential dependency running the length of the
line, crossing the border, crossing every mid-line COLORxx write, and
interacting with EHB's halving and with the BPLCON1 delay. A planar work
item plus a palette change-list does not determine the picture; only a
machine that walks the line pixel by pixel does. Option (a) would
therefore require the colour-domain worker to carry a full HAM/EHB state
machine — Denise's colour path, reconstructed a second time, on the
non-authoritative side of the boundary. That is precisely what §19.3
(*"Video output must originate from the recreated Denise behavior"*) and
§14.3 (*"The recreated machine defines behavior. The platform adapts"*)
forbid, and it would also duplicate the model, against §7.2 and §7.3-3.
Annex A.1's own admission criterion — *"the heavy work … carries no
machine-visible feedback and may leave the authoritative domain"* — is
not met by colour application in a machine with HAM, because HAM makes
colour feed back into colour.

The three Annex A.1 conditions, dispositioned under this decision:

- **Condition 1 (collision pixel-exact, planar, honouring the collision
  configuration): satisfied prospectively, and R0427 is what makes it
  possible.** `den_code` carries the six-bit planar code at every hires
  period, before colour lookup, in the machine. R0429 computes CLXDAT
  from it and from the sprite bits, in the authoritative domain. The
  condition is *held open* by this release rather than discharged by it,
  which is the correct division under F-SP11's partial order.
- **Condition 2 (a copy, never a pointer into live Chip RAM): satisfied
  by construction.** The pipeline is BPLxDAT latch → serializer → line
  buffer. Nothing downstream ever follows a bitplane pointer, so a
  blitter or CPU rewrite after the DMA slot cannot retroactively change
  a rendered line. Option (b) satisfies this more strongly than option
  (a) would.
- **Condition 3 (colour and control state as a change-list with beam
  positions, never an end-of-line snapshot): dissolved, not weakened.**
  Under (b) there is no snapshot and no change list: a Copper MOVE at
  colour clock `w` affects the pixels emitted from period `4w` onward,
  because `cop_tick` runs before `den_tick` and writes synchronously
  (verified in the code). Mid-line palette changes, mid-line scroll and
  mid-line control changes — the annex's *"half of the Amiga's visual
  identity"* — are reproduced at pixel granularity by the machine
  itself. This is the fidelity argument for (b), and it is stronger than
  the argument (a) offers.

**What the decision costs, stated rather than hidden.** Annex A.1's lag
argument rests on *"keeping Core 0's per-line video work minimal,"* and
option (b) is precisely where that work is spent: roughly 908 periods ×
(six shift-and-tap steps + one selection) per line, inside a 64 µs line
time. That cost is real, it is not measured anywhere yet, and this
decision does not pretend otherwise. It is accepted because §7.3 places
Historical Fidelity and Architectural Correctness above Performance, and
because the annex's own rule is that mechanisms are chosen *"by
measurement, never adopted because this annex names it"* — the
measurement belongs to the Platform Output milestone, which may still
choose line-band rather than per-line publication without reopening this
boundary. If measurement later shows Core 0 cannot hold the line
deadline, the remedy is scheduling and banding on the presentation side,
**not** moving HAM out of the machine.

**What the decision obliges of ADR-0037 (this is C4):**

1. Rewrite D5's heading and closing sentence: the boundary is
   **decided** here, option (b), not recommended to a later reader.
   Record that the decision is Gate 2's under Exec §18.3 and carries to
   Francesco with the ADR.
2. Carry the three Annex A.1 dispositions above into D5 verbatim,
   including condition 3's dissolution and condition 1's assignment to
   R0429 — so R0429's Gate 0 inherits an explicit obligation rather than
   an implication.
3. Change C-DN8's trigger from "Gate 2" (now spent) to a real reopening
   trigger with an owner: *measured Core 0 per-line video cost on the Pi
   4 exceeding the Platform Output milestone's line budget; owner, the
   Platform Output ADR* — the standing rule that every residual carries
   an owner and a concrete reopening trigger.
4. Keep the Alternatives entry "the planar/colour cut as this ADR's
   decision" but restate its disposition: not "not this ADR's to take"
   (it now is, through this Gate) but **considered and rejected**, with
   the HAM feedback argument as the reason.
5. Add C3's lifetime contract, and state that Exec §18.3's priority
   sentence is corrected on the record (F-DN15) — an amendment to an
   advisory planning document that Francesco should see when he
   ratifies, since §18.3 is where the next reader will look.

---

## Verdict

**FAIL with bounded remediation.** Blockers **B1-B4**, each concrete and
closable; conditions **C1-C8** to be applied in the same pass.

Nothing here asks for a redesign. The delay tap, the 6-period latency
rendering, the engine placement, the four colour-selection rules, the
window derivation, the two-site load trigger, the state shape and the
Display Representation's colour-plus-planar-code form all survive this
review and should be preserved verbatim through the remediation. B1
belongs to Gate 0 and is a protocol repair; B2 and B4 are corrections to
bounds and to an oracle; B3 is one specification paragraph that must be
made unambiguous before Gate 3 can implement it under §11.1. The
publication boundary is decided above — option (b) — and that decision
is this Gate's substantive output; C4 is what carries it into the ADR.

Re-attempt Gate 2 on the corrected ADR-0037 and Gate 0 record before
this is carried forward.

**This is a recommendation, not a gate-pass.** Approval authority over
Gate 2 and over ADR-0037's ratification rests with Francesco alone
(Manifest, *Human and AI Collaboration*; §6.3; Roadmap §3).
