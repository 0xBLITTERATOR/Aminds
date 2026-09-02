# Gate 2 — Architecture Review (attempt 2) — R0426 / ADR-0036

**Reviewer:** Opus 5 (`gate-architecture-review`), blind/independent — no
sight of the drafting session and none of attempt 1 until my own findings
were formed. Every in-repo fact and every AHRM quote below was re-derived
in this session from the corpus and from the working tree at `eedbb06`.
**Model in force:** Opus, the subagent's own frontmatter default
(`.claude/agents/gate-architecture-review.md`, `model: opus`) — the
correct model for this Gate under the Gate Model Policy, since R0426 sits
in the **Custom Chipset** milestone and the Machine Timing design-phase
override does not apply. No model pin exists in either settings file:
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block only, and `~/.claude/settings.json` carries
`"model": "opus"` plus permissions. **Effort: no `effortLevel` key exists
in either settings file** — CLAUDE.md's statement that the user settings
"already force `effortLevel: max` globally" is not what the file contains
today; the session cannot observe the effort actually applied, and this
is recorded rather than assumed (§7.2). **No fallback observed.**
**Date:** 2026-09-02.

**Verdict: PASS WITH CONDITIONS** — seven conditions, two of which
(C1, C2) must be applied **before** ADR-0036 goes to Francesco, because
they are accuracy defects inside the artifact he would be ratifying. No
decision in D1–D11 needs to change. Attempt 1's blockers B1–B9 and
conditions c1–c10 are **all closed**, and two of the closures are better
than what attempt 1 asked for.

Gate 0's escalation finding is not re-litigated.

---

## Endorsed

Attempt 1's endorsements are preserved; I re-derived each of them
independently rather than inheriting them, and none turned out wrong.
What follows adds what I verified this round.

- **The slot model (D6), verified against the code, not just the ADR.**
  `am_chipset_tick` runs `aud_tick`, `dsk_tick`, `ser_tick`, the edge
  block, `bpl_tick`, `cop_tick`, `spr_tick` (`am_chipset.c:4555-4959`);
  `blt_tick` placed last makes every claim of this CCK visible to the
  open-slot test, and the blitter can therefore deny only the 68000 —
  node012B's order exactly. The test's **completeness** also checks out,
  and this is worth stating because a gap here would be invisible:
  `bpl_claimed` is set on *every* bitplane fetch, odd or even
  (`am_chipset.c:2892`), so an odd-slot bitplane cell is covered by
  rule 3 and not missed by rule 2; `cop_claimed` can only ever be set at
  an even CCK (`am_chipset.c:3184`); the three `dma_slot_taken`
  producers are the only fixed-grid claimants left. There is no fifth
  claimant the test forgets.
- **Figure 6-9, re-decoded here.** I decoded `node02D4.gif` myself with
  the project's own `gif2png.py` and read the panels. The legend box
  reads *"Slots available for Blitter, Copper and 68000 ‡"* and the
  footnote *"‡ These operations only take slots if the associated
  operation is being performed"*, shared with the Disk / Audio / Sprite /
  Bit-plane legend entries — F-BL11's reading is exact. The refresh
  region draws **four** hatched cells, the first of them to the LEFT of
  the `$0` tick, and the `#` footnote on that very label is the
  "adjusted chart" disclaimer — CC-24 as R0414 recorded it, and D6's B8
  paragraph describes it correctly.
- **Figure 6-13, re-decoded here.** `node02DD.gif` confirms F-BL13 and,
  more usefully, confirms two details the ADR depends on: the first/last
  word masks are AND-ed *before* the shifter, and the **masked** word is
  what feeds "A old" (the mask-OR output goes to both "A old" and the
  32-bit shifter) — which is exactly D3 step 2's `blt_a_old := a_src (the
  masked word)`. The fill stage is drawn as a per-bit carry chain with
  separate "Fill Carry Out (to next block)" and "(to next word)" paths,
  matching D3 step 6's within-word and across-word behaviour.
- **The fill mechanism (D3 step 6), re-derived bit by bit.** All four of
  node0122's worked words reproduce exactly under the ADR's loop
  (IFE/FCI=0 → `00111100 00011000`; EFE/FCI=0 → `00011100 00001000`;
  IFE/FCI=1 → `11100111 11111111`; EFE/FCI=1 → `11100011 11110111`).
  FCI = bit 2 is right (node001A prints FCI 02, IFE 03, EFE 04).
- **The minterm map (D3 step 5).** node011C's truth table numbers the LF
  positions with A as the MSB, so bit 7 = ABC … bit 0 = ~A~B~C exactly as
  D3 states; the three spot checks are right ($CA = AB + ~AC, $FA = A + C,
  $4A = AB~C + ~AC — I expanded all three from the bit positions).
- **The octant decoding (D4).** I re-derived SUD/SUL/AUL from Figure 6-8's
  geometry against all eight rows of Table 6-3 independently: SUD = 1 iff
  the major axis is horizontal, AUL = 1 iff the major step is negative,
  SUL = 1 iff the minor step is negative — consistent on every octant.
  rotatebits.asm's `$F049` is (SUD 0, SUL 1, AUL 0) = octant 5, a
  downward vertical whose leftward minor step never fires because
  BLTBMOD = 0 and the accumulator stays negative. The ADR reads it right.
  (The Gate 0 record's own node02E0 disposition does not — see C6.)
- **The Bresenham stepper and the tie rule (D4 step 6).** acc₀ = 4dy − 2dx
  = 2(2dy − dx); SIGN = 0 → minor step and acc += BLTAMOD = 4(dy−dx);
  SIGN = 1 → acc += BLTBMOD = 4dy. simpleline.asm's `move.l d3,BLTAPT` /
  `bpl lineover` leaves SIGNFLAG clear at acc = 0, corroborating the
  tie rule independently of the ADR's own citation.
- **The texture index (D4 step 2), re-derived.** With `blt_b_hold` =
  ror16(W, BSH) and one left rotation per pixel, bit 0 at pixel k is bit
  (BSH − k) mod 16 of the written word — I did the modular arithmetic.
  With BSH = 15 that is bit 15−k, which is what rotatebits.asm's stated
  purpose requires for every value of `d1`. The rotation-at-load
  convention is not merely convenient: under a zero-filled load shift the
  transposition loses rows 1-15, and under a literal {B old, B new}
  32-bit shift it would read the *previous* raster word. The ADR's
  Alternatives say both, correctly.
- **D5's template and its row-by-row claim — verified exhaustively.** I
  regenerated all sixteen rows of Table 6-2 for a three-word blit from
  N = 2 + [B∈U] + [C∈U ∧ D∈U] and compared slot by slot with node0127 as
  printed. The ADR's revised statement is **exactly right**: six rows
  match template *and* flush (F, E, A, 7, 5, 3); three print the flush one
  slot late (9, B, D); six truncate the last word's trailing idles
  (C, 8, 6, 4, 2, 1 — row 4 prints 7 against 9, row 1 prints 5 against 6);
  row 0 is its own outlier. The **order** inside a word matches too: the
  idles fall at the end, exactly where rows 7, 5, 4, 3 draw them. The
  slots-per-word list in the record's corrected F-BL8 is right for all
  fifteen non-zero rows, "C: 3" included.
- **The formula arithmetic (D5).** `t = n × H × W / 7.16` prices n ticks
  per word with n in ticks, i.e. N slots per word and no flush; row F
  prints 13 against the formula's 12. The revised justification — the
  immediate flush is the *smallest* departure and is what rows F/7/5/3
  draw — is true, where the Gate 1 draft's was false.
- **The C-BL1 reversal (D5).** Preserved from attempt 1, and I add one
  argument in its favour the ADR does not make: under "every step holds a
  slot", a blit's occupancy is exactly N·W·H slots, which is precisely
  what node012A's own formula prices. The reversal makes the cost rule
  and the bus behaviour one statement instead of two.
- **The B1 repair is behaviourally sound, and I checked the premise it
  rests on.** `chipset->ipl` is written only by `derive_ipl` and read only
  by `am_chipset_ipl` (`am_chipset.c:683`), whose only non-test caller is
  `am_machine.c:237`, outside the tick. `derive_ipl` is a pure function of
  `intreq`/`intena`. So moving the in-tick block from before `bpl_tick` to
  after `blt_tick` cannot change any observable: the intermediate level
  nobody reads may differ, the final level cannot. The three "BEFORE THE
  DERIVE BLOCK IS A CONSTRAINT" rationales (audio, disk, UART) survive
  literally — those engines still run before the block. This was the one
  blocker that changed a decision, and the decision it reached is right.
- **The B2 repair is better than what attempt 1 asked for, and I verified
  the arithmetic that overturns it.** Attempt 1 proposed a zero-filled
  load shift on the strength of Figure 6-4's alternative. That is wrong at
  word 1: $FFFF ≫ 5 = $07FF, and $07FF & $FE00 = $0600, not $FFF0. The
  revision's per-word re-derivation of a *disabled* A channel is the only
  reading of the four that reproduces the manual's own alternative on
  every word of every row — I recomputed all four candidates
  (word 0 = $07FF, word 1 = $FFF0, next row word 0 = $07FF under the
  chosen rule; $FFFF, $0600 and $07F0 respectively under the rivals). It
  is also what node011F's "all other operations are still performed"
  says. Promoting it from convention to finding (c3) is correct, and the
  Family-B split — each channel followed on its own worked example, the
  cross-application left as C-BL13's conventional residue — is the right
  adjudication under B-ii.
- **`check_bus_discipline.sh` check (4).** Re-verified line by line: the
  loop is over `src/machine/*.c` with `am_memory.c` and `am_chipset.c`
  `continue`d by name, so a second writer inside that TU leaves the
  check's logic untouched; only the PASS text and the disk comment at
  `am_chipset.c:4250` become stale. D5's "keeping the blitter in
  `am_chipset.c` is load-bearing" is exactly right — and the check's own
  FAIL text ("A second storage-writing participant re-argues D9; it does
  not simply appear") is answered by D5 and the Amends header.
- **The Copper WAIT change is implementable within D11's bounds.**
  `cop_ir2` is retained state (`am_chipset.h:1177`) and `cop_tick`
  re-tests the condition while `cop_state == WAITING`, so BFD is available
  at the re-test without a new scalar. The retiring BFD note is in
  `cop_execute`'s SKIP branch (`am_chipset.c:3066-3069`), which is where
  D11 now says it is (c9).
- **The nasty-off result (D7) is right when simulated.** With the setter
  in the `steal_wait++` branch and the monitor consuming the flag at
  CPU-eligible CCKs, a contended blit denies the CPU at three consecutive
  even slots and yields the fourth — node012B's rule, one access per four
  even CCKs. (The ordering that makes this work is implicit; see C4.)
- **Gate 0 protocol compliance, checked mechanically.** I re-ran the
  record's own sweep command over the 745-node corpus: **101 files, and
  the disposition table's node list is byte-identical to the sweep's
  output** (`diff` clean). node01AD names thirteen chapter-6 figures;
  exactly two of them are image-only nodes (`node02D4`, `node02DD`) and
  both are opened and used — A-i, A-ii and A-iv-quater are satisfied
  demonstrably, not by assertion.
- **§6.4 sampling.** I mechanically matched **39 quoted strings** from
  ADR-0036 and the record against the flattened corpus. Thirty-seven
  matched verbatim in the cited node; the two that did not
  (*"The A bit is automatically moved across the word by the hardware"*,
  *"Single bit per horizontal line for use with subsequent area fill"*)
  are node001A's LINE DRAW column text, interrupted by the column marker
  in the source — verified visually in the node, both accurate. The one
  real exception is C1 below.
- **§30.3.** The Release Definition Document now exists and carries all
  seven required elements (objective, scope, exclusions, constraints,
  expected behaviour, completion criteria, machine configuration
  baseline). Recording its own absence as a process defect of the release,
  in the document itself, is the right handling.

---

## Verification of attempt 1's remediation

Item by item, checked against the artifacts rather than against the
change log. **All nineteen are closed.**

| item | closed? | how I checked |
|---|---|---|
| B1 derivation point | **yes** | Amends header + D8 + D11 bounds move the in-tick block to the tail; both rejected options are in Alternatives. Equivalence premise verified in code (only reader of `ipl` is outside the tick). |
| B2 immediate data | **yes, and improved** | D3 step 0 per-channel model, both node011F passages quoted, four alternatives weighed; I recomputed all four — the chosen rule is the only one that fits Figure 6-4. |
| B3 rotatebits oracle / START | **yes** | D4 step 1 states the derivation and "0 = bit 15"; D11.1 asserts bit (15 − d1). *But see C1: the instruction sequence quoted as the derivation's evidence is not the listing's.* |
| B4a Table 6-2 overclaim | **yes** | D5's row-by-row statement is exactly correct (I regenerated all 16 rows); C-BL19 added with a trigger; the record's F-BL8 annotated in place. |
| B4b flush justification | **yes** | The false "what the formula prices" claim is replaced by the smallest-departure argument, and the formula's own count is stated correctly. |
| B4c "C: 2" | **yes** | Record now reads "C: 3", annotated as a Gate 2 correction. |
| B5 release document | **yes** | Exists; §30.3-complete; the gap recorded in it. |
| B6 start instant | **yes** | C-BL18 split by writer in D2, D5 and D10; the Copper path's same-CCK behaviour follows from `cop_execute`'s dispatch inside `cop_tick`. |
| B7a `dma_slot_taken` owner | **yes** | Owner = `am_chipset_tick`; disjoint-slot-range invariant stated in D6; writer-set structural check in D11.7. Ranges verified against `am_chipset_slot_class`. |
| B7b setter direction | **yes** | D7 and Alternatives both argue it as an inversion of ADR-0015's arrow, bounded to one bit and one call site. |
| B8 CC-24 | **yes** | D6 carries it with owner and trigger; D11.2's assertions bounded to the model's grid. I re-read the figure: four refresh cells, the first left of `$0`. |
| B9 clearmem bug | **yes in form** | D11.1 runs the corrected form and states the printed form's effect. *But the stated effect is arithmetically wrong — C2.* |
| c1 BFD/SKIP | **yes** | node0059 does name bit 15 "The blitter-finished-disable bit" and cross-references node005D — verified. The uniform rule is the better reading; C-BL7 rewritten with its trigger. |
| c2 pointer citations | **yes** | D1 now cites node0020 (18-bit), node011B (13 bits ignored; lsb ignored) and node012D; the 32−13 = 19 derivation matches `AM_CHIPSET_BPL_PT_MASK` exactly. |
| c3 disabled-A masks | **yes** | Promoted to a finding in F-BL6's annotation and in D3 step 0; C-BL13 re-cut; the withdrawn Gate 1 paragraph left in place with its withdrawal noted. |
| c4 register count | **yes** | 20, and 13 + 4 + 3 = 20 checks out against D2's rows. |
| c5 btst idiom | **yes** | D8 calls it a compatibility check and names the white-box read as the probe; D11.4 has both. |
| c6 `steal_wait` credit | **yes** | Amends header credits ADR-0026's field under ADR-0027's widened definition. |
| c7 macros | **yes** | D8 adds INT_BLIT $0040, DMACON_BLTEN $0040, DMACON_BLTPRI $0400; mask $07FF covers bits 6 and 10 — verified. |
| c8 hot-path cost | **yes** | D6's "Cost" paragraph, under §7.3-5. |
| c9 exhaustive bounds | **yes** | D11 now lists check (4)'s PASS text, the disk comment, and the BFD note's real home in `cop_execute`. |
| c10 DESC direction | **yes** | Folded into C-BL13's convention text and trigger. |

Attempt 1's six observations are all absorbed (liveness and the
ARBITRATED-window starvation into Consequences; the slow-RAM arithmetic
and the `am_chipset.c` guard coupling into D5; the accumulator/mask note
into D1; `blt_seq[5]`'s fifth entry explained).

---

## Blockers

**None.** Nothing in ADR-0036 requires a design change, and no
architectural boundary is crossed without an argument on the record.

---

## Conditions

C1 and C2 are corrections to the artifact Francesco ratifies and should
be applied before it reaches him. C3–C7 may be applied at the same time
or carried into Gate 3 as noted.

### C1 — D4 step 1 quotes an instruction that is not in simpleline.asm (§6.4)

D4 step 1 justifies the START convention with
*"`and.w #$000f,d0 / ror.l #4,d0 / swap d0 / or.w #$BFA,d0` puts x1 & 15
in START"*. node02DF contains no `and.w #$000f,d0`. The listing's actual
sequence is:

```
        ror.l   #4,d0           ; move upper four bits into hi word
        add.w   d0,d0           ; multiply by 2
        add.l   d1,a0           ; ptr += (x1 >> 3)
        add.w   d0,a0           ; ptr += y1 * width
        swap    d0              ; get the four bits of x1
        or.w    #$BFA,d0        ; or with USEA, USEC, USED, F=A+C
```

The **conclusion is correct** and I re-derived it: `ror.l #4` moves x1's
low nibble to bits 31-28 and x1 ≫ 4 into the low word (which the two
adds then use as the byte offset), and `swap` brings the nibble into bits
15-12 — so START = x1 & 15, *given that d0's high word is zero on entry*,
which is the premise the invented `and.w` was silently doing the work of.
Nothing else in D4, D11.1 or C-BL5 changes. Replace the quoted sequence
with the listing's own, and state the high-word premise. The Gate 0
record's F-BL3 already describes this correctly; the error is the ADR's
alone, and it matters because a §6.4 artifact must not carry a source
line that does not exist in the source.

### C2 — D11.1's clearmem overrun is the wrong quantity (§7.2)

D11.1 says the listing as printed *"is issued with the full-block size in
`d0`, so the clear overruns the region by (d0 − d1) rows × width words"*.
That is not what the code does. In `dorest`, `d1 = d0 & $FFC0`, then
`sub.l d1,d0`, and only then `move.w d0,BLTSIZE(a1)`. Because d0's low
six bits are already zero at that point, d1 captures the whole of d0's
low word, and the subtraction leaves **d0's low word at exactly zero** —
so BLTSIZE is written as $0000, which decodes to h = 1024, w = 64
(F-BL4). The printed listing therefore issues a full 1024 × 64-word
(128 KB) blit in place of a `d1 >> 6`-row one: the overrun is
(1024 − (d1 ≫ 6)) rows × 64 words, and the D pointer ends 65,536 words on
rather than d1 words on, which also displaces the subsequent chained
blits. (Note in passing that writing `d0` *before* the subtraction would
have been identical to writing `d1`; the bug is the ordering, which is
why the footnote's fix is `d1`.)

This is a Gate 4 oracle's expected result; a wrong one produces a wrong
test. Correct the sentence. While there, quote the footnote verbatim —
the corpus reads *"Othwerwise you overwrite memory"* (sic); the ADR
silently repairs the typo inside quotation marks.

### C3 — state the order that makes one `blt_d_hold` sufficient (§16.4)

D5's D-slot rule ("the newest destination word whose inputs were complete
before this word's cycle began") fixes the *behaviour* correctly for both
the sourced and the D-only case, and I verified it against every row of
Table 6-2. But D1 gives the pipeline a **single** `blt_d_hold`, and the
template puts the D-slot *after* the word's own fetches. An implementer
who evaluates D3 steps 1-8 at the last fetch step will have overwritten
`blt_d_hold` with word w's result before word w's D-slot writes word
w−1's — a silent, plausible defect inside D11's bounds. One sentence in
D3 or D5 closes it: the word's steps 1-8 are evaluated **after** that
word's D-slot has consumed the pending value (equivalently, the D-slot
never sees a value produced within its own word's cycle unless no channel
was fetched). §16.4 asks for exactly this kind of ordering rule to be
explicit.

### C4 — state `blt_cpu_denied`'s cross-CCK consumption rule (§16.4)

The setter is called from the bus's `steal_wait++` branch, which runs
*after* that colour clock's `am_chipset_tick` (and therefore after that
CCK's `blt_tick`) and before `enter_one_cck` advances the machine. So a
denial recorded at CCK c is consumed by the monitor at the **next**
CPU-eligible CCK, and the three-then-yield result D7 states depends on
two unstated properties: (a) the flag must not be cleared at
non-CPU-eligible CCKs while a blit runs, and (b) the count is evaluated
before the claim decision at eligible CCKs only. I simulated the loop and
D7's stated result does follow — but only under (a) and (b). Say so in
D7; Gate 3 can otherwise implement the paragraph literally and get a
blitter that never yields (flag cleared every CCK) or one that yields
early. The C-BL2 trigger is unaffected.

### C5 — the stale sprite-slot prose next to the code Gate 3 must edit (§7.2)

`am_chipset.c:3232` still reads *"Sprite n owns slot A = $19 + 4n and slot
B = $1B + 4n … sprite 0 at ($19,$1B) through sprite 7 at ($35,$37)"* —
R0395's anchors, contradicted by the two constants seven lines below it
(`AM_CHIPSET_SPR_SLOT_FIRST 0x0015`, `AM_CHIPSET_SPR_SLOT_LAST 0x0033`,
whose own comment says "$35/$37 are FREE") and by ADR-0030. It is
pre-existing, not R0426's doing, and §6.5 says a release does not clean
up around itself. It matters here for one specific reason: R0426 is the
first release whose model *depends* on $35/$37 being open (D6, and the
record's inherited-items section), and Gate 3 edits `spr_tick` — the very
function this comment heads — to add the `dma_slot_taken` write. Either
add the one-line correction to D11's exhaustive bounds, or state
explicitly in D11 that it is knowingly left alone and why. (The frozen
ADR-0027/ADR-0028 texts carrying the same old range are correctly not
touched — they are frozen history.)

### C6 — one wrong bit in the Gate 0 record's node02E0 disposition

The record's disposition line reads *"BLTCON1 $F049 = TEXTURE 15, SIGN,
SUD, LINE"*. $F049's low byte is `0100 1001`: bits 6 (SIGN), 3 and 0
(LINE). Bit 3 is **SUL**, not SUD (node001A: 4 SUD, 3 SUL, 2 AUL). The
ADR's D4 has it right (SUD 0, SUL 1, AUL 0 — octant 5), so nothing
downstream is wrong; annotate the record in place, as its other Gate 2
corrections are annotated. No finding rests on the line, which is why
this is a condition and not a blocker.

### C7 — two small honesty edits

- Figure 6-9's footnote marker is a double dagger (‡), not an asterisk;
  the ADR and the record both write `*`. Cosmetic, but the figure is
  quoted as evidence and I had to open it to be sure the marker attached
  to the "Slots available…" box was the same one the channel legends
  carry (it is).
- D1's accumulator argument ("4dy − 2dx is always even, so bit 0 carries
  nothing") is true of the *documented setup*, not of an arbitrary
  BLTAPT. Add four words to that effect, or hang it on C-BL4, so the
  claim is not read as unconditional.

---

## Observations (not conditions)

- **The C-BL1 reversal now carries a third argument** the ADR could use
  if it ever needs one: it reconciles node012A's cost formula with the
  bus. Under "idle steps hold", occupancy = N·W·H slots = exactly what
  the formula prices (plus the flush); under the Gate 0 draft the two
  would have had no relation to each other.
- **`derive_ipl`'s own comment is already stale** — it says "the two
  callers below are the only ones" and there are four call sites
  (`am_chipset.c:1414, 1711, 2237, 4890`). Moving the in-tick block does
  not make it worse, and D11 already licenses updating that block's
  comment; whoever edits it may as well fix the count. Not a condition.
- **Liveness, restated for the record.** D5's C-BL1 plus BLTPRI = 1 means
  a maximal blit denies every CPU-eligible slot for ~262,000 CCK. The ADR
  names this and names the Sec 24.3 diagnostic-step-budget residual as the
  only relief. I agree with the §7.3 call (fidelity first), and I note
  that the acceptance suite will need a step budget or a small blit for
  test 5(a) not to run for fifteen simulated frames.
- **`am_chipset.c` size.** The §16.2 cost attempt 1 accepted grows again
  here; the ADR is right that the split is now *blocked* by check (4)'s
  by-name exemption, and right to record that so a future maintenance
  release finds the coupling here rather than in a red check. Worth
  carrying into the milestone's residual register at Gate 5, since it is
  now a constraint and not just a trend.
- **Gate 3 model.** ADR-0036 does not say whether Gate 3 needs anything
  beyond the Gate Model Policy's ordinary Opus escalation. It does not
  have to (the milestone-level override is closed), and D11's bounds are
  now exhaustive enough that Opus per rule 13 is clearly right. Recording
  the absence so it is not read as an omission.

---

## Boundaries touched

- **§14.2 Layer Responsibility.** Touched. The bus keeps arbitration, the
  chipset keeps the engine; the single new edge is
  `am_chipset_note_cpu_denied`, and it is now argued as what it is — an
  inversion of ADR-0015's arrow, taken because the refusal fact exists
  only in the arbiter and cannot be reconstructed inside the chipset,
  bounded to one bit, one call site, one consumer. The bus still reaches
  no blitter internals. Correct as argued.
- **§14.3 No Leakage.** Not touched. No platform detail enters; the
  blitter's memory path is the overlay-blind storage sextet, and the
  19-bit mask keeps it inside chip RAM by arithmetic (I checked
  `am_memory.c`'s classes: the $C00000 slow-RAM window is ARBITRATED but
  unreachable from a $07FFFE-masked pointer).
- **§14.4 HAL boundaries.** Not touched; the blitter has no HAL surface
  and the ADR correctly claims none.
- **§15.6 State Ownership.** Touched, and now satisfied. `dma_slot_taken`
  has a named owner (`am_chipset_tick`), a stated single-writer-per-CCK
  invariant resting on slot-class disjointness (which I verified against
  `am_chipset_slot_class`), and a structural Gate 4 check on the writer
  set. `blt_cpu_denied` is chipset-owned with one licensed external
  setter — an explicit architectural definition of shared state, which is
  what §15.6 requires rather than forbids. All blitter state is scalars
  in `am_chipset_t`, so the cross-instance memcmp determinism suites
  cover it for free.
- **§16.2 Component Isolation.** Touched. `blt_step_kind` makes the engine
  independently observable and D11.2 uses it properly. The cost is the
  size of `am_chipset.c`, accepted and now explicitly load-bearing.
- **§16.3 No Hidden Coupling.** Touched in four places, all explicit:
  `blt_tick`'s last position (structural check), `dma_slot_taken`'s three
  writers (invariant + structural check), the Copper's one-CCK-late read
  of `blt_busy`, and the derive block's new position (structural check).
  The `blt_cpu_denied` handshake is the fifth and is the one still
  implicit in its *ordering* — C4.
- **§16.4 Component Communication.** Touched. Generation and consumption
  are defined for the BLIT interrupt (fixed by B1), for the start instant
  on both writer paths (B6), and for BFD. The two ordering rules that are
  still implicit rather than stated are C3 (D-slot vs datapath
  evaluation) and C4 (the denial flag's cross-CCK consumption).
- **§7.3 Priority order.** Correctly applied. Fidelity wins over
  simplicity at C-BL1, at the LINE per-pixel write, at the ascending-mode
  fill misbehaviour (reproduced, not papered over) and now at D3 step 0,
  where the revision chose the reading that fits the manual's worked
  example over the one that was uniform. The one remaining §7.3-1 debt is
  CC-24's unplaced fourth refresh slot, which is inherited, disclosed,
  and bounded (D6, D11.2).
- **§6.5 Smallest Correct Change.** Respected and now exhaustively
  bounded: two lines in `am_bus.c`, one write each in three engines, one
  block moved, the decode rows, `blt_tick`, four ADR annotations, two
  guard texts. No refactoring is smuggled in. C5 is the only place I ask
  for one more line, and it is optional by construction.
- **§6.4 No Fabricated Knowledge.** Satisfied except C1. Every convention
  carries an owner and a concrete reopening trigger (D10, nineteen rows),
  and the two places where the corpus is contradictory (FCI's bit number,
  Table 6-2 against node012A) are adjudicated by the register summary and
  by the cost rule respectively, with the losers recorded as outliers —
  Family B's B-ii and B-iv applied correctly.
- **§7.5 ADR completeness.** All five elements present: problem (Context's
  four-way statement of what is new), alternatives actually considered
  (twelve, several genuinely weighed and two of them decisive), chosen
  solution (D1-D8), consequences, future implications. The ADR is
  understandable independently of its author, which is the §7.5 clause
  most ADRs fail; this one passes it.
- **§4.1 / §6.3 / §11.1.** Architecture precedes implementation; the ADR
  presents itself for ratification; the release now has its §30.3
  document, so the authority chain under §11.1 is whole.
- **Roadmap §12.** ECS is excluded by name and the exclusion is additive
  ($05A/$05C/$05E stay on the placeholder). Correct.

---

## Verdict

**PASS WITH CONDITIONS.**

Conditions **C1** and **C2** are accuracy defects in the artifact to be
ratified and should be applied before it is put to Francesco; **C3** and
**C4** are ordering rules that should be stated in the ADR because Gate 3
will otherwise have to invent them; **C5**, **C6** and **C7** are
bookkeeping. None of the seven changes a decision, a datapath, the slot
model, the arbiter predicate, the cycle template, the conventions register
or the Gate 3 bounds.

Attempt 1's nine blockers and ten conditions are closed, and two of the
closures (B2's per-channel immediate-data model, B4a's row-by-row
statement) are more accurate than what attempt 1 asked for — I verified
both by recomputation rather than by reading the claim. The architectural
thesis is sound and should be preserved verbatim.

**This is a recommendation, not a gate-pass.** Approval authority over
Gate 2 and over ADR-0036's ratification rests with Francesco alone
(Manifest, *Human and AI Collaboration*; §6.3; Roadmap §3).
