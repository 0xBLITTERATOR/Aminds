# Gate 2 — Architecture Review (attempt 3) — R0427 / ADR-0037

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent
— no sight of the drafting session, and no sight of either prior review
until my own findings on the three artifacts were formed and written
down. Every in-repo fact, every AHRM quote and every derived number
below was re-derived here, from the mirrored corpus and from the code,
before `gate2_review_attempt1.md` and `gate2_review_attempt2.md` were
opened.

**Model in force:** Opus (`claude-opus-5`), the subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — this is the **Custom Chipset** milestone, and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section says so). **No fallback
observed.**

**Effort, stated rather than assumed (§7.2):** I read both settings
files actually in force.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, exactly as the
Gate 0 record states. `~/.claude/settings.json` carries
`"model": "opus"`, `"agentPushNotifEnabled": true` and a `permissions`
block. **Neither file carries an `effortLevel` key**, so `CLAUDE.md`'s
statement that the user file "already forces `effortLevel: max`
globally" is not true of the files as they now stand. This is the third
consecutive attempt to record it; it is a standing documentation defect
in `CLAUDE.md`, not a one-off (Observations).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `b96fbc2`:**
`docs/adr/0037-denise-playfield.md` (ADR-0037, Proposed);
`releases/R0427_Denise_Playfield/docs/research_gate0.md`;
`releases/R0427_Denise_Playfield/R0427_Denise_Playfield.md`.
**Prior attempts:** `gate2_review_attempt1.md` (FAIL; B1–B4, C1–C8;
publication boundary decided, option (b)) and `gate2_review_attempt2.md`
(FAIL; B1–B2, C1–C5; option (b) confirmed).

**Verdict: FAIL with bounded remediation.** Two blockers, seven
conditions. As at both prior attempts, **nothing here asks for a
redesign.** The serializer, the delay tap, the latency rendering, the
four colour rules, the window derivation, the two-site load trigger, the
engine placement, the Display Representation's shape and the
publication-boundary decision are right, and I verified each of them
independently rather than inheriting a prior Gate's endorsement of them.
Both blockers are text-and-arithmetic defects with paragraph-sized
remediations; both are in the same two species this Gate has now blocked
three times — **a derived number that the machine does not produce**,
and **a claim family that was enumerated from knowledge rather than
swept.**

Gate 0's escalation finding is not re-litigated; I confirm it by reading
the code. Nothing in `src/machine/am_chipset.c` produces a pixel, no
participant runs faster than one colour clock, `am_machine_t` carries no
video representation of any kind, and the seven engines communicate only
through recorded scalars.

---

## Endorsed — verified independently, preserve verbatim through remediation

- **D3's serializer, traced through a lores word, a hires word and a
  reload.** `den_out` as a held output latch with two explicit cases is
  correct and closed. Lores: a load at colour clock `w` sets
  `den_sr_left = 16`; Case A fires only at q = 0 and q = 2, so a word is
  two lores pixels per colour clock and lasts exactly 8 CCK — the lores
  fetch unit's own length, so consecutive units abut with no gap and no
  dry period. The sixteenth pixel's first period is `w+7, q=2` (taking
  `den_sr_left` to 0) and its second is `w+7, q=3`, Case B, the held
  latch. Hires: every q is Case A, 16 periods = 4 CCK = the hires unit.
  Because `den_sr_left` is even at every colour-clock boundary in lores,
  a load can never arrive mid-pixel. Attempt 1's B3 is closed.
- **The delay tap.** `6 + 2·d` is always even, so in lores the tapped
  bit is constant across each (even, odd) period pair and pixels stay on
  the grid; in hires each unit of `d` is two hires periods, which is
  node0088's *"In high resolution mode, scrolling is in increments of 2
  pixels"* falling out of one constant rather than a special case. Max
  tap `6 + 30 = 36`, inside the `u64`. I re-read node0088 in full and
  confirm the quote verbatim, including the restored *"each display
  field"* (attempt 1's C7, closed). Rejecting the load queue is right on
  §7.3-2 and §7.2 both.
- **F-DN7's arithmetic, re-derived end to end.** Cell tables
  `k_bpl_cell_plane_lores[8] = {0,4,6,2,0,3,5,1}` and
  `k_bpl_cell_plane_hires[4] = {4,2,3,1}` (`am_chipset.c:2931-2932`),
  indexed by `cell = (hpos - w.start) & (unit-1)` (`:3161`) — plane 1 is
  the last cell of both units, landing at `u+7` (lores) and `u+3`
  (hires). Serializing from period `4w` with a 6-period tap gives
  `4u+34` = CCK `u+8.5` and `4u+18` = CCK `u+4.5`, which are node0072's
  own two fractions, read verbatim (`$81/2 − 8.5 = $38`,
  `$81/2 − 4.5 = $3C`). **A check neither prior attempt states:** with
  DDFSTRT `$38` the first pixel lands at period 258, and D3 step 4's
  window opens at `p = 129` at period `4·64+2 = 258` — the mechanism and
  the window meet exactly, in both modes, with no fudge. The equal
  1.5-CCK post-landing latency is correctly carried as a **labelled
  inference** with its own trigger (C-DN10), not as a transcription.
- **The 640-pixel hires premise, from the manual's own relation.**
  node0072 prints `DDFSTRT = DDFSTOP − 4·(word count − 2)` for hires;
  `$3C`/`$D4` solves to **40 words = 80 bytes = 640 pixels**, and
  `bpl_ddf_window`'s hires `stop + unit` extension
  (`am_chipset.c:3041`) independently produces exactly 40 units. So the
  hires oracle's "pointer advances 160 bytes per displayed line"
  (80 fetched + BPL1MOD 80) is right, and it is right for two
  independent reasons.
- **D4's four rules, against the tables I re-read in full.** Dual
  playfield against node007A (Tables 3-10/3-11 lores, 3-12 hires; 000
  "Transparent mode"; PF2 001–111 → COLOR9–COLOR15) and node007B
  (PF2PRI bit 6). HAM against node008F verbatim — the four activation
  bullets, the 6-5 combination, "the data from the sixth plane is
  automatically supplied with the value as 0", and the blue/red/green
  assignment for 01/10/11. I checked the masks arithmetically: `$FF0`
  keeps bits 11-4 for a blue replace, `$0FF` bits 7-0 for red, `$F0F`
  for green — all three correct. EHB against node0098 verbatim; I
  verified that `(rgb >> 1) & $777` really does halve each 4-bit
  component independently (the mask clears exactly the two bits that
  bleed across nibble boundaries).
- **Figure 3-4's oracle, computed rather than copied.** node0063's
  sample data — planes 5..1 = 1100 / 1010 / 1001 / 0111 / 0010 — gives
  28, 18, 11, 6 by my own column arithmetic, matching D8 obligation 2
  exactly.
- **The lores oracle (D8 obligation 1).** BPLCON0 `$1200` is BPU = 1;
  `DIWSTOP $F4C1` gives V7 = 1 ⇒ V8 = 0 ⇒ VSTOP = 244, so **lines
  44–243**, which the listing's 8,000-byte-comment fill (200 lines × 40
  bytes) corroborates; HSTART 129, HSTOP `$C1` + 256 = 449 ⇒ positions
  129–448 = exactly 320 lores pixels = the 20 fetched words;
  `$FF00FF00` MSB-first starts with COLOR01 `$0FF0`. Attempt 1's B4 is
  closed, including the `DBRA` note that the fill is 2,001 long words
  and that uniformity makes the count harmless.
- **The hires substitution.** I-6 is real and the code cites this very
  listing: `#define AM_CHIPSET_VPOSR_LOF 0u` with the comment quoting
  *"If LOF = 0, this is a short frame"* (`am_chipset.c:2581-2614`). The
  listing's `BPL VL1` takes the LOF = 0 branch, loading `$20050` = byte
  80 — so the ADR's substitution is correct and correctly recorded.
- **The engine placement (D6), against the real tick.** Order today is
  `aud, dsk, ser, bpl, cop, spr, blt`, then the single in-tick
  `derive_ipl` (`am_chipset.c:6073-6321`). Placing `den_tick` after
  `spr_tick` and before `blt_tick` is correct on every stated ground,
  and the C5 coverage note is factually right: `check_blitter_structure.sh`
  check (1) filters on the seven literal `*_tick` names plus
  `derive_ipl`, so `den_tick` is invisible to it and its intent really
  does narrow to "last among the seven". Naming that narrowing rather
  than discovering it is the right call, and the new
  `check_denise_structure.sh` closes it.
- **"The project's first direct cross-engine call" — verified, not
  assumed.** I extracted the call set of every engine body: each calls
  only its own-prefixed helpers plus the shared memory/slot accessors.
  No engine currently calls another engine's function. D6's claim is
  true, and arguing it so the next engine cites a reason rather than a
  precedent is exactly right under §16.3.
- **The Gate 0 record's sweep is now exactly reproducible.** I re-ran
  the recorded pattern myself: **271** nodes case-insensitively over the
  whole file, **265** over `BODY=START..BODY=END` only, **257**
  case-sensitively — all three of the record's numbers, to the node —
  and the six title-only nodes it names (0090, 0156, 01D3, 01DF, 01E9,
  01F1) are exactly the difference. The disposition table has **271
  unique rows, 76 USED**, as claimed. Attempt 1's C6 is closed and the
  record is now reproducible by a third party, which is the point.
- **The A-iv-quater structural repair.** The Hard_Pics inventory is
  **nineteen** nodes and the record's list matches mine node for node
  and figure for figure. I built the reverse link map over every node's
  body: `node02E2` (7-2) ← `node0158`; `node02D5` (4-11) ← `node00C5`;
  `node02D6` (4-13) ← `node00C8`; `node02D4` (6-9) ← `node012B` and
  `node00C2`. `node00C2` and `node012C` have **zero** body hits under
  the sweep pattern, so they are correctly in the 474-node complement
  and the record's disposition set is complete. Attempt 1's B1 is
  closed.
- **The `$180` and `$102`/`$104` blast radii — I swept both myself and
  found no site the ADR misses.** Family 1: `test_agnus_skeleton.c:109,
  1072-1099`; `test_sprite_dma.c:476-483` (the hard FAIL — it really
  does assert `$0180` → `CLASS_NONE`); `test_machine_interrupts.c:87,
  91, 493`; `test_copper.c:134` + eleven textual uses across **seven**
  assertion sites — D8's counts are exactly right. Family 2:
  `test_bitplane_dma.c:103-104, 1602-1606` and the four in-code claims.
  The one non-test hit, `am_chipset.c:3315` (COLOR00 `$180` in the
  Copper CDANG discussion), is a statement about Copper writability that
  D2 does not falsify — correctly left. Attempt 1's B2 and attempt 2's
  B2 are closed **for the two families they name**; see Blocker B2 for
  the third.
- **The reserved-block correction (attempt 2's C1).** node0060's tail
  runs `… DIWHIGH 1E4 W AD(E) …` then `RESERVED 1110X`,
  `RESERVED 1111X`, `NO-OP(NULL) 1FE`. `$1E6–$1FC` is exactly twelve
  even offsets, none of them named anywhere in the table, all inside the
  `1111X` pattern; `$1FE` is separately listed as NO-OP(NULL). The
  correction is right and matches R0416's own sentence.
- **D5's shape, and its lifetime contract.** Two line buffers, colour
  **and** planar code per hires period, `den_done_vpos` latched at the
  line's start, `den_done_units` counted rather than queried — this is
  the correct answer to attempt 1's C2 and C3, and it is correct on NTSC
  and across the frame wrap by construction rather than by inspection.
  Growth: I computed it independently — 2·912·3 + 64 + 77 ≈ **5,613
  bytes**, matching D1's ≈ 5.6 KB. `sizeof(am_machine_t)` is 1,311,496
  today (I built and ran a probe), asserted at `src/hal/rpi4/main.c:71`
  and stated in prose at `src/hal/rpi4/mmu.h:22` — both correctly named
  in D8's bounds.
- **The decode arithmetic.** 32 COLOR offsets + 2 = **34**; all are
  ≥ `$80`, so all are already Copper-writable and none is in the CDANG
  window. I dumped the decode's current case set: **151** offsets today,
  and `$180`, `$102`, `$104`, `$1C0` and `$1F6` are all unclaimed, while
  `$106`, `$1E4`, `$07C`, `$098` and `$00E` — the five D2 leaves alone —
  are also unclaimed and stay so. The HAM listing's 33-write colour loop
  really does spill onto `$1C0`, and `$1C0` really is unclaimed, so that
  clause of obligation 1 is right.
- **Every AHRM quote I checked is verbatim.** node0023 (the
  parallel-to-serial trigger, MSB first, "written by either
  microprocessor"), node0027 ("One of these registers at a time is
  selected (by the BPLxDAT serialized video code)"), node0067 (COLOR00
  reserved for background and "also displayed outside the defined
  display window, in the border area"; "Only by looking at the screen"),
  node004C (227/228, "In PAL, they are all 227 long", "227 1/2"),
  node0022 (HIRES "High-resolution (70 ns pixels)"), node006F ("one low
  resolution pixel"), node0070 ("always interpreted in low resolution"),
  node015B, node015C, node008F, node0098, node0088, node008B, node007A,
  node0072, node0063. The recorded Family-B outliers — node0097's
  "bit 10", node0068's plane-6 omission, node007A's "PLANE 0", node008B's
  "six bits", node02CD's comment/code `DBRA` conflict — are all real and
  correctly adjudicated.
- **The Manifest citations are verbatim:** §19.3 *"Video output must
  originate from the recreated Denise behavior"*; §21.3's four-stage
  flow; §14.3 *"The recreated machine defines behavior. The platform
  adapts to that behavior."* The Exec §18.3 sentence D5 corrects
  (*"sprite priority resolution likewise feeds machine state"*) is
  present in the document as quoted, and Annex A.1's three conditions
  are as D5 renders them.
- **The release stays inside the active milestone.** Roadmap v1.4 §
  "Custom Chipset / Component order" puts **Denise sixth and last**;
  physical output is the Platform Output milestone's, and the release
  document correctly flags the Roadmap's "framebuffer release inside
  Custom Chipset" alternative as Francesco's call. The live register's
  R0427 paragraph and its F-SP11 row are aligned with the ADR's
  decisions (including "R0427 discharges no F-SP11 element").

---

## Blockers

### B1 — The partial first line is real, but the number, the mechanism and the invariant behind it are all wrong: the machine publishes **904** periods, not 828, and `den_tick` first runs at hpos 1, during reset

D3's line-boundary paragraph and D8 obligation 11 both state:

> "the machine's reset ends at CCK 20 (the §24.3 first-frame gap
> `am_chipset_tick` already discloses for VERTB), so `den_tick` first
> runs part-way through line 0 and the first `den_done_units` is
> 4 × (line length − 20) = 828 on PAL"

The phenomenon is real — attempt 2's C5 was right that the first
published line is short — but every quantitative clause is wrong, and
the reason is a misreading of what "reset ends at CCK 20" means for the
chipset.

**What the machine actually does, verified three ways.**

1. `am_machine_reset` runs `am_timing_reset` → `am_chipset_reset` →
   `am_memory_reset` → `am_bus_reset` → `am_cpu_reset` (four vector
   fetches = 8 CCK) → `am_bus_instruction_boundary` (12 CCK remainder).
   Its own comment: *"Reset ends at cck == 20."*
2. `am_timing_tick` has exactly **one** caller in the whole tree —
   `enter_one_cck` (`am_bus.c:42-46`) — and `enter_one_cck` ticks the
   timing and then **immediately ticks the chipset**. `am_chipset_tick`
   has no early return between its two argument guards and the engine
   block; the only other `return AM_OK` is the function's last line.
   Therefore the chipset is ticked **exactly 20 times during reset**,
   at `hpos = 1, 2, … 20`.
3. I built and ran a probe against the real sources: after
   `am_machine_init`, `cck = hpos = 0`; after `am_machine_reset`,
   `cck = 20, hpos = 20`, PAL line length 227.

So `den_tick` does **not** "first run part-way through line 0" in the
sense the ADR means. It first runs at **hpos 1**, inside
`am_machine_reset` itself, and it runs for every colour clock of line 0
except **hpos 0**, which the timing consumes before the chipset is ever
called. The first line is therefore short by **exactly one colour clock
— four hires periods — not by twenty**:

| | ADR as written | actual |
|---|---|---|
| first observed hpos | 20 | **1** |
| CCK emitted into line 0 | 207 | **226** |
| first `den_done_units` (PAL, 227) | 828 | **904** |
| first `den_done_units` (NTSC, vpos 0 short, 227) | — | **904** |
| `den_units` immediately after `am_machine_reset` | (implied 0) | **80** |

**Three separate defects follow, and this is why it is a blocker rather
than a wrong constant.**

- **D8 obligation 11 states a number a Gate 4 test will assert and the
  machine will not produce.** A wrong oracle has exactly two outcomes —
  a test that fails and is argued away, or an implementation bent to
  match it — and this Gate blocked attempt 2's B1 on precisely that
  reasoning. 828 is not close to 904; nothing rounds.
- **D3 states an invariant the machine violates.** *"`den_units` equals
  4·hpos + q by construction"* is false for the whole of line 0: after
  the hpos = 20 tick `den_units` is 80, while `4·20 + 3 + 1` is 84. It
  is true from line 1 onward. Only the *bound* (≤ 912) is asserted at
  Gate 3, so nothing fires — which is worse, not better: the false
  invariant is exactly the reasoning that produced 828, and it is the
  sentence a later release will reason from.
- **The stated mechanism is wrong, and the correct one is narrower and
  more interesting.** The first line is not short because "reset ends at
  CCK 20"; it is short because **`am_timing_tick` advances the clock
  before `am_chipset_tick` observes it, so hpos 0 of line 0 is the one
  colour clock no engine ever sees.** That is the same structural fact
  the VERTB gap rests on, stated at the right level. Reset's length is
  irrelevant to the count: `den_tick` runs during reset like every other
  engine.

**Blast radius, stated so the remediation is not over-scoped.** I
checked what else the 20 reset ticks disturb. At reset `diwstrt =
diwstop = 0`, which under D3 step 4 gives HSTART 0, HSTOP 256, VSTART 0,
VSTOP 256 — an **open** window — but the serializers are dry, so every
one of those 80 periods emits `code = 0` and `rgb = color[0] = 0`. The
buffers, `den_hist`, `den_out` and `den_hold` are therefore still
all-zero after reset; **only `den_units` (80) and, one line later,
`den_done_units` (904) differ from the ADR's picture.** D8 obligation
11's "a machine that writes no Denise register shows $000 everywhere"
survives untouched, and the determinism memcmp is unaffected because
both instances of a pair carry the same 80 periods.

**Remediation (bounded, text only).**

1. In D3's line-boundary paragraph, replace the reset-gap explanation
   with the structural one: `am_timing_tick` runs before
   `am_chipset_tick` inside `enter_one_cck`, so **hpos 0 of line 0 is
   never observed by any engine**; `den_tick` runs from hpos 1 —
   including the twenty ticks inside `am_machine_reset` — and the first
   published line is therefore short by exactly one colour clock:
   `4 × (line length − 1)` = **904** on PAL and on the NTSC profile
   (vpos 0 is a short line). Keep the "inherited consequence, not a
   Denise rule" framing; it is right.
2. Correct the invariant in D3 step 6 to `den_units = 4·hpos + q − 4`
   on line 0 and `4·hpos + q` from line 1 on — or, better, drop the
   identity and keep only what Gate 3 asserts (the ≤ 912 bound), since
   the identity buys nothing and is what went wrong.
3. Correct D8 obligation 11's number to 904 and add the post-reset
   expectation `den_units == 80`, so Gate 4 pins the reset interaction
   instead of discovering it.
4. Add a one-line note to D1 that `den_units` is the only D1 scalar
   that is non-zero after `am_machine_reset`, and why.

### B2 — The third claim family D2 opens — BPLCON0's dowry bits becoming consumed — was never swept; D8's "exhaustive" bounds leave a false comment sitting directly above the macros Gate 3 is told to add

The ADR's own Amends header states the fact plainly: *"HOMOD and DBLPF
become consumed"*. D2's blast-radius paragraph and D8's bounds sweep
**two** families — `$180–$1BE`, and `$102`/`$104` after attempt 2's B2 —
and both are now complete, as I confirm above by my own sweep. The
**third** family, the claims that HOMOD/DBLPF are stored-not-consumed,
was not swept at all.

I swept it (`src/`, `include/`, `tests/`, `tools/`). It is small, and
its principal site is the worst-placed one in the tree:

**`include/aminds/am_chipset.h:1032-1040`**

```c
/*
 * BPLCON0's two consumed fields (F-BP1, node0068). The remaining
 * bits - HOMOD(11), DBLPF(10), COLOR(9), GAUD(8), LPEN(3), LACE(2),
 * ERSY(1) - are STORED AND NOT CONSUMED, each for a named reason:
 * every one of them is Denise's or belongs to a deferred mechanism
 * ...
 * The whole word is stored, so nothing is lost; only the two below are read.
 */
#define AM_CHIPSET_BPLCON0_HIRES ((uint16_t)0x8000u) /* bit 15 */
#define AM_CHIPSET_BPLCON0_BPU_SHIFT 12u             /* bits 14-12, 0..7 */
```

D8 instructs Gate 3 to add *"the BPLCON0 bit macros for HOMOD/DBLPF"* —
i.e. to add those two macros **immediately underneath a comment
asserting that those two bits are not consumed and that only the two
below it are read.** After R0427 every clause of that comment is false,
and "only the two below are read" becomes false in the same edit that
adds two more.

The second site is the write path:

**`src/machine/am_chipset.c:1140-1143`** — *"the other bits are Denise's
or a deferred mechanism's, and storing them loses nothing while
**consuming them would invent behaviour**."* D4 is precisely the release
that consumes two of them from a source.

Two further sites are *dated* statements about R0410's own scope rather
than present-tense register claims, and should be dispositioned
explicitly the way the ADR already dispositions the header's chronicle
lines: `tests/machine/test_bitplane_dma.c:1539` (*"including the bits
Denise consumes and this release does not"*) and `:1548` (*"the
horizontal half is Denise's dowry, kept where it was sourced"*), plus
`src/machine/am_chipset.c:1157-1159`, the DIWSTRT write case's own
"dowry" sentence — the `am_chipset.h:1205` twin of which D8 **does**
list, which is what makes the omission an oversight rather than a
judgement.

**Why this is a blocker and not a condition**, on the same reasoning
this Gate used at attempt 1's B2 and attempt 2's B2: D8 declares its
bounds **exhaustive** and forbids Gate 3 from changing anything outside
them, so under §11.1 the bound as written forces the wrong outcome
either way — Gate 3 either leaves a comment that is now false directly
above the code it contradicts (the erratum committed at `8c697c8`,
repeated a third time), or steps outside an exhaustive bound and files a
rule-14 deviation for a comment. It is also the standing blast-radius
rule's own subject: *sweep the repository for the affected values and
disposition every hit, never enumerate from knowledge.* Two families
were swept because two prior Gates named them; the third was not,
because nobody named it.

**Remediation (bounded — one paragraph in D2 and four lines in D8).**
Extend D2's blast-radius paragraph to the BPLCON0-dowry family and say,
once, that the sweep covered **three** families. Add to D8's bounds:
`include/aminds/am_chipset.h`'s BPLCON0 field comment (reworded — HOMOD
and DBLPF move to the consumed list, "only the two below are read"
becomes four) and `src/machine/am_chipset.c`'s BPLCON0 write-case
comment (reworded — the write path still stores whole; what changes is
that `den_tick` now reads two more of the stored bits). Disposition the
two `test_bitplane_dma.c` messages and the `am_chipset.c` DIWSTRT
comment explicitly — reword, or leave as dated with the reason, as the
ADR already does for the chronicle lines. All comment-only; no behaviour
changes.

---

## Conditions (apply before ratification)

- **C1 — the hires oracle's illustrative property has the scroll
  direction backwards.** D8 obligation 1 says *"a line generally shows
  two adjacent CHARLIST entries with the boundary moving two long words
  **left** per line (line 0: one long word of entry 0, then nineteen of
  entry 1)"*. The normative formula immediately before it is correct and
  I verified it computes the picture exactly; the parenthetical for line
  0 is correct; the direction word is not. Computing lines 0–3 from the
  formula:

  | displayed line | start byte | offset in block | content |
  |---|---|---|---|
  | 0 | 80 | 80 | **1** LW of entry 0, then **19** of entry 1 |
  | 1 | 240 | 72 | **3** LW of entry 2, then **17** of entry 3 |
  | 2 | 400 | 64 | **5** LW of entry 4, then **15** of entry 5 |
  | 3 | 560 | 56 | **7** LW of entry 6, then **13** of entry 7 |

  The boundary sits at long-word index 1, 3, 5, 7 — it moves **two long
  words RIGHT per line**. What moves left by two long words is the
  *line's start offset within the 84-byte block* (80, 72, 64, 56), which
  is what attempt 2's remediation text described and what the ADR
  transcribed onto the wrong subject. Correct the word, and optionally
  add the equivalence in parentheses so the two readings cannot be
  confused again. Not a blocker: the governing formula is present,
  correct, and sufficient to write the test — I checked that
  `m = 80 + 160j + 4⌊x/32⌋`, block `⌊m/84⌋`, entry `block mod 8`, pixel
  white iff bit `31 − (x mod 32)`, reproduces CHARLIST exactly, and that
  the last byte the display reads (31,996) is inside the 33,684-byte
  fill, so no displayed pixel depends on uninitialised memory.

- **C2 — attempt 2's C2 was applied in two places out of three; the
  Consequences section still carries the sentence it was raised to
  remove.** The Amends header now says *"**ADR-0028 is NOT amended**
  … R0427 discharges none of it"*, D8 says *"ADR-0028 is NOT annotated"*,
  and the live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md`) agrees.
  But Consequences still reads: *"ADR-0026's dowry is largely consumed;
  **ADR-0028's F-SP11 list loses its first element; both annotated in
  place**."* I re-read ADR-0028 D6 — *"serial output and all video
  semantics (Denise release); the DMA-off vertical bar; the blitter's
  use of open odd slots; collision and priority registers"* — and confirm
  it is entirely sprite-side and unchanged by R0427. Delete the clause,
  or restate it as "ADR-0028 is unchanged; R0428 discharges the first
  element". Same species as B2: a correction applied where it was
  reported rather than swept for.

- **C3 — D5's "mid-line-effective set" omits the two registers D3 reads
  live per period.** D5 states the set as *"COLORxx, BPLCON0/1/2 and
  BPLxDAT"*, carried to Francesco as a verified answer to Annex A.1's
  condition-3 VERIFY item. But D3 step 4 recomputes the window from
  `diwstrt`/`diwstop` **every hires period**, and D6's own read-set lists
  them. A Copper MOVE to DIWSTRT mid-line therefore moves the border
  mid-line in this model. Add DIWSTRT/DIWSTOP to the set. The decision
  is unaffected (condition 3 is dissolved under option (b) either way);
  the recorded fact should be right, because R0428/R0429 and the
  Platform Output ADR will read it as one.

- **C4 — "the eleven cross-instance memcmp determinism suites" is a
  stale count.** My sweep finds **fifteen** files that each define and
  call `machine_state_equal` (`test_agnus_skeleton`, `test_audio_dma`,
  `test_bitplane_dma`, `test_blitter`, `test_copper`, `test_disk_dma`,
  `test_esync_access`, `test_machine_boundary_poll`, `test_machine_cia`,
  `test_machine_interrupts`, `test_machine_skeleton`,
  `test_machine_timed_bus`, `test_serial_uart`, `test_sprite_dma`,
  `test_timing_master_clock`), plus `test_ports.c` on a raw-memcmp
  variant. ADR-0026 said "EIGHT" at R0410, so the number has simply been
  carried forward. Re-count it or soften it; a countable claim in a
  ratified ADR should be swept like any other.

- **C5 — D4 step 4 silently discards plane 6 in the one case where it
  survives BPU masking.** `code & 31` drops b6. With DBLPF = 0,
  HOMOD = 0 and BPU = 6 the pixel is in EHB (step 3), and with HOMOD = 1
  and the four conditions met it is in HAM (step 2) — but C-DN3 routes
  **HOMOD = 1 with HIRES = 1 and BPU = 6** to step 4, where plane 6's
  bit is dropped with no statement anywhere that it is being dropped.
  The corpus is silent (Table 3-17 is five bits), so a convention is
  unavoidable and `& 31` is the right one; §7.2 asks that it be named
  rather than left inside an expression. Extend C-DN3's row to say so.
  While there: D3 step 3's masking rule (`b_i := 0 for i > BPU`) is
  undefined for **BPU = 7**, which node0068 calls "Value not used" and
  which the frozen fetch engine already treats as "no plane is above
  BPU" (`plane <= bpu`). One clause pointing at CC-14 closes it.

- **C6 — D2's locator for the SPRxDATA rewording is wrong.** D2 and D8
  say *"`am_chipset.h`'s SPRxDATA 'STORED AND NOT CONSUMED until Denise'
  → 'until the Denise sprite release (R0428)'"*. That sentence is
  **`spr_armed`'s** (`include/aminds/am_chipset.h:1308-1316`); the
  `spr_data`/`spr_datb` entry above it carries no such phrase. Gate 3
  follows D8 literally, so the locator should name the field it will
  actually edit.

- **C7 — the Release Definition Document's Status block is one attempt
  stale.** It ends *"remediation applied, attempt 2 launched blind"*
  while its own Gate-plan section records attempt 2's outcome (B1–B2,
  C1–C5) and attempt 3's launch. §30.9 documentary consistency; this is
  attempt 1's C8 recurring in the same file, one paragraph higher.
  Bring the Status block forward with the Gate-plan section.

---

## Observations (no action required; recorded so they are not rediscovered)

- **I could not open any figure image this session.** The image-read
  path was unavailable to me (the tool's pre-invocation hook timed out
  on every attempt, for every file). I did what could be done without a
  viewer: I wrote a pure-Python GIF (LZW) decoder and re-encoded all
  eight mirrored figures as PNG, confirming they are genuine images of
  the stated dimensions — including `node02D4.gif` at **2400 × 400**,
  the bitmap the Gate 0 record says its viewer refuses. So the recorded
  deviation's *reason* is corroborated in shape, and cropping it is
  mechanically possible for a session whose viewer works; but **I could
  not close the 6-9 deviation from the reviewer's side**, and I could
  not independently re-read 3-12, 3-23, 3-24, 7-2, 4-11 or 4-13 either.
  I verified the A-iv-quater claims **structurally** instead (the
  nineteen-node inventory, the reverse link map, the zero-body-hit
  status of `node00C2` and `node012C`), and I record the limitation
  rather than letting the prior attempts' readings stand as if I had
  checked them. Both prior reviewers report opening the images, and
  nothing in R0427's decisions rests on 6-9 beyond F-BP12's cell order,
  which is in the frozen tables and which I verified in the code.
- **The record's reserved-block reading is a reading, not a
  transcription.** node0060's terminal rows are wildcard patterns
  (`1110X`, `1111X`) in an address column where every other row is three
  hex digits; reading them as address-bit patterns covering `$1C0–$1FE`
  is the only interpretation that fits, and it agrees with R0416's
  established sentence and with the twelve-unlisted-offsets count. Worth
  one clause somewhere saying the terminal rows are patterns, so a later
  release does not go looking for a literal `$1E6` row.
- **An alternative D3 does not name.** The obvious alternative to the
  direct `bpl_tick → den_load` call is to route the fetch engine's
  plane-1 landing through the custom write path, giving node0023's rule
  exactly one spelling for all three writers. It should be rejected
  explicitly — it would change a frozen engine's internals for a
  cosmetic gain (§6.5) — rather than left unmentioned, since D6 goes to
  the trouble of rejecting the flag alternative.
- **The PAL tail is stale-but-unread.** On a 227-CCK line entries
  908–911 of the buffers keep the previous frame's values;
  `den_done_units` bounds every consumer and both instances of a memcmp
  pair carry the same tail, so neither correctness nor determinism is
  affected. Correct as designed; noted because it looks like a defect in
  a hex dump.
- **`CLAUDE.md`'s effort claim.** Three consecutive Gate 2 attempts have
  now recorded that no `effortLevel` key exists in either settings file.
  It is a documentation defect in `CLAUDE.md`, and it is Francesco's to
  fix or to confirm as intended.

---

## Architectural boundaries touched, and how

- **§14.2 Layer Responsibility — touched, respected.** The release
  creates the §21.3 stage *Display Representation* **inside the
  machine**, and stops there: no framebuffer, no scaling, no HAL output
  path. The Platform Output layer is named as the consumer and given an
  accessor, not an implementation.
- **§14.3 No Leakage — touched, and this is the release's central
  decision.** Option (b) keeps Denise's colour path — HAM's hold, EHB's
  halving, the palette, the priority between the two playfields —
  entirely on the authoritative side. Nothing about the Pi 4, HDMI or a
  framebuffer enters the machine, and nothing about Denise leaves it.
- **§14.4 HAL boundaries — not crossed.** The only HAL edit in D8's
  bounds is the `sizeof(am_machine_t)` figure in `src/hal/rpi4/main.c`
  and `mmu.h` — a size witness that exists precisely so the boundary
  cannot move silently. No HAL interface changes.
- **§15.6 State Ownership — touched, respected.** Every `den_*` scalar
  is owned by `am_chipset_t`; `den_tick` is the sole writer except
  `den_load`, whose two call sites are bounded by a structural check;
  the accessor *reads the fact* and recomputes nothing (ADR-0026 D3's
  discipline); and the borrowed-pointer lifetime is now contracted in
  writing. The one ownership statement that is currently wrong is
  `den_units`' post-reset value (B1).
- **§16.2 Component Isolation — respected.** `den_tick` touches no bus
  cycle, no memory, no slot claim and no interrupt bit; ADR-0023 D3's
  single in-tick derivation is untouched, and ADR-0036's "blt_tick last"
  guard stays literally true.
- **§16.3 No Hidden Coupling — touched, and this is where the release
  works hardest.** Two new couplings exist: `bpl_tick → den_load` (the
  first direct cross-engine call in the project) and the fact that
  `check_blitter_structure.sh`'s intent narrows once an eighth engine
  exists. Both are stated in the ADR, argued rather than assumed, and
  given an explicit structural assertion. That is the correct handling —
  the coupling is declared, not hidden.
- **§6.5 Smallest Correct Change — respected, with one licensed
  refactor** (lifting the shared vertical-bounds derivation into one
  helper if it is currently inline — it is not: `bpl_vertical_open`
  already exists and `den_tick` can simply call it), bounded and
  required to leave every existing suite byte-identical.
- **§7.3 Priority Order — correctly applied.** Fidelity and
  architectural correctness are placed above performance explicitly, the
  performance cost is stated and admitted to be unmeasured, and the
  reopening trigger is a measurement with a named owner. That is §7.3
  used as a decision procedure rather than cited as a slogan.

---

## The publication boundary (Exec Architecture v1.4 §18.3) — CONFIRMED, option (b)

I re-derived the register-level facts before reading either prior
review, and I confirm the decision without dissent.

1. **Collision is the only machine-visible consequence of pixel
   generation, and it is planar.** node015B: *"Collisions are detected
   when two or more objects attempt to overlap in the same pixel
   position. This will set a bit in the collision data register."*
   node015C: *"collision detection does not change when you select
   either single- or dual-playfield mode. Collision detection depends
   only on the actual bits present in the odd-numbered or even-numbered
   bitplanes."* node015D adds CLXCON's enable/match structure. None of
   CLXDAT's bits depends on which object won priority.
2. **Priority is not machine-visible.** Exec §18.3's *"sprite priority
   resolution likewise feeds machine state"* has no support in the
   corpus. D5's correction is right, and its consequence is stated
   correctly too: priority must still be resolved in the machine because
   the emitted colour **is** machine video state under §19.3, not
   because software can read the outcome. **Francesco should read that
   correction as an amendment to the Exec document**, which is what the
   ADR asks.
3. **Nothing reads Denise back.** COLORxx and BPLxDAT are write-only
   (node0027, node0067, node0060); DENISEID does not exist on the 8362
   (node00A2, verbatim: *"whatever value is left over on the bus"*). The
   light pen is the only other beam-visible effect and is out of scope.
4. **Option (b) is admissible on the Exec's own terms** — its text names
   "(b), or (a) with collisions and all software-visible effects still
   computed on Core 0" as the admissible shapes.

**Why (b) and not (a), in my own words.** Hold-and-modify makes each
pixel's colour a function of the previous *emitted* colour (node008F,
verbatim), and under C-DN2 the hold is never reset — so line *N*'s
colours depend on line *N−1*'s last emitted colour. A per-line work item
of Annex A.1's own shape (bitplane data, palette change list, sprite
state) therefore does not determine the picture at all: it is not
independently rasterizable, and no change-list fixes that, because the
missing input is a *colour*, not a register write. Option (a) would
consequently require Denise's colour path — HAM, EHB, the palette, the
playfield priority — to exist a second time on the non-authoritative
side of the boundary, which §19.3 and §14.3 forbid and §7.2 penalises.
D5's withdrawal of the Gate-1 claim that HAM breaches A.1's admission
criterion is also right: A.1's criterion is about **machine-visible**
feedback, and colour→colour feedback is not machine-visible. The
argument stands without it.

**The three Annex A.1 conditions, as I check them:** (1) held open, not
discharged — `den_code` carries the six-bit planar code before colour
lookup, in the machine, and R0429 inherits an explicit obligation;
(2) satisfied more strongly under (b) than under (a) — the pipeline is
latch → serializer → line buffer and nothing downstream follows a
bitplane pointer; (3) dissolved rather than weakened — `cop_tick` runs
before `den_tick`, so a Copper MOVE at colour clock `w` affects periods
from `4w` on, at pixel granularity, with no snapshot and no list.

**The cost is correctly stated and correctly ranked.** ~908 periods ×
(six shift-and-tap steps + one selection) per 64 µs line, unmeasured,
accepted under §7.3 with a real reopening trigger and a named owner
(C-DN8). The remedy named — banding and scheduling on the presentation
side, never moving HAM out of the machine — is the right invariant to
fix now, before anyone measures.

I have no dissent to record. Option (b) stands.

---

## Verdict

**FAIL with bounded remediation — two blockers, seven conditions.**

Neither blocker touches the architecture. B1 is a derived number, a
mechanism sentence and an invariant that the machine contradicts —
verified by reading the reset path, the single caller of
`am_timing_tick`, and by running a probe against the real sources; its
remediation is four edits and one corrected constant (904, not 828). B2
is the third and last claim family the ADR opens, unswept because no
prior Gate had named it; its remediation is one paragraph in D2 and four
lines in D8, all comment-only. The seven conditions are corrections to
derived text, counts and locators.

**What I am endorsing, and what re-attempt 4 need not re-examine:** the
serializer and its held latch, the delay tap, F-DN7's rendering, the
four colour rules, the window derivation, the two-site load trigger, the
engine placement and its structural check, the Display Representation's
shape and lifetime contract, the decode's 34 offsets and the two swept
witness families, the Gate 0 record's completeness and reproducibility,
and the publication-boundary decision. Each was verified here
independently and none of the remediation should disturb them.

**A narrow re-attempt is warranted, not a fresh full review.** The one
thing a fourth pass must actually do is re-derive B1's corrected
arithmetic against the code — this Gate has now produced a wrong number
at this exact spot twice in a row (828 at attempt 2, and the comment/code
oracle at attempt 1), which is evidence that the spot is hard rather
than that the reviewers were careless — and confirm that B2's third
family is swept rather than enumerated. The seven conditions can be
verified by reading.

**This is a recommendation to Francesco, not a gate-pass.** I have no
authority to approve R0427 past Gate 2. Final approval of the
architecture, and ratification of ADR-0037 — including the Exec §18.3
amendment its D5 asks him to accept — rest with Francesco alone
(Manifest, *Human and AI Collaboration*; §6.3; Roadmap §3).
