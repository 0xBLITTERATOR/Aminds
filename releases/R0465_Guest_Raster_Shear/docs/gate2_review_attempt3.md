# ADR-0026 Amendment A1 — Gate 2 attempt 3, the review as returned

Blind review by the `gate-architecture-review` subagent, **Opus 5 at Max
effort** (the agent's frontmatter default; the Machine Timing design-phase Fable
override is closed and the active milestone is Platform Input, so the Gate Model
Policy's ordinary rules apply — **no substitution to record**).

Run against commit **`db7636ec`**, clean tree, **revision 3**. The reviewer was
given the artifacts, the two prior reviews and their dispositions. It modified
nothing; its re-derivations ran in the session scratchpad.

Reproduced as returned. The session's verification and the repairs are in
`gate2_attempt3_disposition.md`.

---

## VERDICT: FAIL — two blockers. The rule is right for the third time; the documentation is wrong for the third time, and in a new place.

**The rule stands and I re-derived it from scratch, not from the prior reviews.**
Transcribing `bpl_ddf_window` (`src/machine/am_chipset.c:3956-3987`) and A1.2's
adopted sentence independently, I reproduce every headline figure: 552 differing
windows on the masked grid, 11,040 raw, **0 lores, 0 differing by other than +1
word, 0 with clamped span ≢ 4 mod 8**; the three CC-15 inverted cases read 0 under
both rules. The seven cases verify against the AHRM node cache read directly
(node0072's relation and its `$0038`/`$00D0` example and "normal high resolution
DDFSTRT ($003C)…DDFSTOP ($00D4)"; node0085's 25/49 and *"only one word is fetched
at this limit"*; node0092's H3 clause printed **twice**, under DDFSTRT and again
under DDFSTOP; node0089 prints `DDFSTRT = $0030` and **no count**; node008C prints
**neither register nor number**; node02CD's `$003C`/`$00D4` with modulo 80).
"Four printed, two derived" is exactly right.

**What is genuinely new** is unchanged from attempt 1's finding and I confirm it:
*nothing architectural*. One arithmetic clause in one static function. What is new
is a **class of interpretation** — the project sets aside a primary-source
*relation* on a window class that source never prints, on the strength of that
source's own self-correction, an admitted gross outcome, and two non-independent
emulators. A1.8 says so plainly to Francesco, which remains to its credit.

**Boundaries touched.** §14.2 Layer Responsibility — untouched; the change is
confined to `bpl_ddf_window` in the machine layer. §14.3 No Leakage / §14.4 HAL —
untouched, and correctly: A1.6(F) refuses to treat a *fetch* quantity error as a
Platform Output convention, which is the right side of the line and consistent
with Francesco's own Platform-Output-convention rule. §15.6 State Ownership —
unchanged; no field added, determinism untouched. §16.2 Component Isolation —
unchanged. §16.3 No Hidden Coupling — the one coupling that moves stays
single-spelled: I verified `bpl_ddf_window` has exactly two callers, `:4097` and
`:9562`. §7.3 — Historical Fidelity is the deciding axis and outranks leaving
ratified text alone; correctly ordered. §24.2 — correctly invoked, and the
Manifest text (`Aminds_Development_Manifest_v1.3.md:2447-2452`) does require
exactly this: "preserve existing validated behavior or explicitly redefine it
through a controlled release."

**No new ADR — and that is a conclusion, not a default.** §7.5 (`:1023`) attaches
ADRs to *significant architectural decisions*; nothing architectural moves, and
the decision belongs inside the Decision that already owns the DDF→colour-clock
mapping. Splitting one rule across two documents is the cross-artifact drift this
very release is failing on. The in-place amendment with its own blind Gate 2 is
the established instrument — ten ADRs in `docs/adr/` carry an "Amendment A1" of
this shape. For the count this project records: **64 ADRs, no new one; one
amendment to ADR-0026.**

**Does this send the release backward?** No. Scope (Gate 0) and diagnosis are
right and the release sits inside the active milestone. Every finding below is a
repair to a document, and **Gate 3 needs no further model escalation** — one
arithmetic clause plus five test sites is ordinary escalated-Gate-3 work.

---

## Blockers

### B3-1 — The disclosed emulator dissent is still understated, and is now stated as a false universal; the ratification summary Francesco reads still carries the version attempt 2 rejected

`docs/adr/0026-bitplane-dma.md:784` and the I-8 dissent row at `:916`:

> The class is **every window whose rounded stop lands on the `$D8` clamp**:
> there the amendment's untouched F-BP9 half-block clause fetches one word where
> a literal reading of the emulators fetches two.

Using the ADR's own arithmetic — the one that reproduces its own 50 at `$18/$D8`,
42 at `$38/$D4` and 40 at `$3C/$D0`, all three of which I verified — there are
**24 further hires windows** where the model and a literal emulator reading
diverge, and they are **not** in the stated class and **not** by one word:

| window | rounded stop | model | emulator, read literally | delta |
|---|---|---|---|---|
| hires `$1C/$D8` | `$DC` | 48 | 50 | **2** |
| **hires `$3C/$D8`** | `$DC` | 40 | 42 | **2** |
| hires `$44/$D8` | `$DC` | 38 | 40 | **2** |
| …21 more, all `stop = $D8`, `rounded = $DC` | | | | **2** |

These sit in the branch the **amendment's own new guard** creates — "*unless the
rounded stop would exceed the `$D8` clamp, in which case the stop stands
unrounded*" — not in F-BP9's untouched half-block clause. So the class sentence is
wrong on both halves: the delta is two words, not one, and the mechanism named is
not the mechanism operating. `$3C/$D8` is Kickstart's own DDFSTRT against the
hardware-limit stop, not an exotic window.

Two things make this blocking rather than a condition:

1. **A1.8(4) — what Francesco is actually asked to ratify — was never repaired at
   all.** `:946-947` still reads "both pinned emulators contradict the AHRM at the
   `$18/$D8` clamp", the exact single-pair understatement C2-2 found defective.
   The C2-2 repair reached A1.3.6 and I-8's row and stopped one section short,
   inside the same file.
2. **I-8's dissent row is destined for the live register** (A1.7, `:919-920`). A
   false class statement would become the project's durable record of where its
   cross-checks disagree, under a trigger ("at any window whose rounded stop lands
   on `$D8`") that would not fire on 24 of the windows it should cover.

The rule is unaffected: the primary source governs at `$18/$D8` (49) and at
`$38/$D4` (41), the model already gives both, and today's rule gives 40 at
`$3C/$D8` as well — so this is a disclosure defect, not an arithmetic one.

**Repair:** state the dissent as two classes — a one-word divergence where the
rounded stop lands *on* `$D8` (F-BP9's untouched clause), and a two-word
divergence where the rounding is *suppressed* by the amendment's own guard — and
apply it in all three places, A1.3.6, I-8's row **and A1.8(4)**.

### B3-2 — The live register still asserts three findings the two prior Gate 2s adjudicated as false, in a row revision 3 edited

`PLATFORM_INPUT_MILESTONE_STATE.md:55`, the R0465 row, carries verbatim:

- *"this one rounds **up** and keeps all four of NF-1's supporting arguments"* —
  this is **B-1's denial**, word for word: the claim that blocked at attempt 1 in
  the ADR and blocked again at attempt 2 in the Gate 0 record. The amendment now
  concedes the opposite: NF-1's second argument is a real, **not removable**
  tension with node0092, folded into I-8 as a narrowing. The artifact that owns
  the project's residuals denies the existence of the residual I-8 exists to
  record.
- *"**Cost of the repair, stated in advance:** +1 word per plane per line and
  **4 more claimed CCK per line**"* — **C-2**, false except at BPU ≥ 4; the
  ratified figure is `min(BPU, 4)`, and +2 at Kickstart's own BPU 2.
- *"**Blast radius swept** (main tree only): … and `test_bitplane_dma.c:949`
  change at Gate 3"* — **B-3's** one-line radius, the incomplete one, without the
  four oracle sites.

This is not frozen history the row is entitled to keep. The word-level diff of
`3382906b..db7636ec` shows the session **edited this very row in revision 3**,
applying C2-3 ("printed figures" → "figures — four printed, two derived") and
C2-5 (the cell-table reason) **in the same paragraph**, and leaving the three
above standing. By the session's own applied standard, and by attempt 2's (which
named this file as one of C2-3's four destinations), these are equally owed.

**Repair:** correct all three in the row, as the adjacent sentences were.

---

## Conditions

**C3-1 — C2-2 never reached the Gate 0 record.**
`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md:289-292` still reads
*"Read literally, both emulators give **50** at hires `$18/$D8`"* — no 42, no
class, no `$38/$D4`. This is the twin-artifact failure the revision claims to have
eliminated by sweep, on a finding the sweep's four phrases could not catch.

**C3-2 — C-3/C2-3's substance never reached the Gate 0 record's own table.**
`research_gate0.md:319-324` still labels **all six** AHRM figures "(printed)",
including `lores $30/$D0` (node0089 prints no count) and `hires $38/$D4`
(node008C prints neither register nor number) — the distinction the whole argument
turns on, relabelled in the ADR's A1.3.3 and not here. The generated
`docs/analysis/ddf_rule_check_result.txt` prints the same two mislabels, so
`ddf_rule_check.c`'s strings need the fix or the record needs a note.

**C3-3 — C2-4 never reached the Gate 0 record's blast radius.**
`research_gate0.md:383` still says *"CC-15 (inverted window) is unrelated and
untouched"*, which now contradicts A1.5's own new row
(`0026-bitplane-dma.md:861`) naming a hires inverted-window case as owed to Gate 1
and Gate 3. Two live artifacts give Gate 3 opposite instructions. *(The ADR's row
itself verifies: `tests/machine/test_bitplane_dma.c:1456-1466` is the CC-15 case,
it does call `default_setup`, and `:385` is `s->hires = 0`.)*

**C3-4 — C-4's corrected sweep never reached the ADR.**
`0026-bitplane-dma.md:650-654` still rests the load-bearing "the AHRM never prints
the discriminating pair" on a sweep for `$3C` and `$D0`. I re-ran both spellings
over the 746-node cache: the literal spelling matches **zero** nodes — true as a
string, and exactly as incapable as C-4 said, since the AHRM writes
`$003C`/`$00D0`. The padded spelling matches **three** (node0072, node0085,
node02D1), and having read all three I confirm **the conclusion holds** (node02D1's
`$3C` hits are only the HAM constants `CF3CF3CF`/`3CF3CF3C`). The corrected sweep
lives only in the Gate 0 record; the ADR presents the discredited one as its
evidence.

**C3-5 — the change log claims two repairs the ADR does not contain.** `:552`
states that m2-4 and m2-5 are applied and that "`:1983` is now placed inside
`estimate_last_fetch_cycle`". In the ADR, `:757` still reads "`:1976` — the same
expression on the wrapped-window branch", and `estimate_last_fetch_cycle` appears
nowhere in the file. Both repairs landed in the Gate 0 record only
(`research_gate0.md:261-268`) — the mirror image of attempt 2's root cause. On the
substance, I verified in the pinned checkout that `:1976` is the `start > stop`
branch under WinUAE's own comment *"weird case handling"*, where `stop` is first
replaced by `hard_ddf_stop` (`:1973-1974`), and that its operand is `stop`, not
`fetch_cycle_at_stop` — so "the same expression" is inexact as attempt 2 said.

**C3-6 — the Gate 0 record's Family A enumeration does not match its own
counts.** `research_gate0.md:127` says "**16 nodes**" and then lists **17**, one
of which — node0081 — contains no `DDFSTRT` or `DDFSTOP` at all (verified: zero
occurrences; it matches only *data fetch*). `:139` says "**32 nodes**: the 16
above plus [18 listed]", which is 34, and three of the 16 (node0011, node00B1,
node01AC) are not in the data-fetch set at all while node0081 is missing from the
extras. The **headline counts are both correct** — I get exactly 16 and exactly 32
using `data[- ]fetch`, the spelling the AHRM actually uses — so this is an
enumeration defect in the artifact the Gate 0 Protocol governs, of the same "says
N, lists M" shape as B2-2.

---

## Minors

- **m3-1** — A1.2's formula (`:604-615`) now qualifies DDFSTRT twice but still
  writes bare `DDFSTOP` inside the same expression. The sentence's subject ("the
  masked-clamped DDFSTOP") binds it, so I do not think it is two-valued; but under
  a raw-DDFSTOP reading 876 distinct masked-clamped windows would differ, and
  symmetry costs two words in the sentence Gate 3 implements.
- **m3-2** — the sweep-and-replace left several unwrapped lines (`:810`, `:832`,
  `:861`) and, in `releases/R0465_Guest_Raster_Shear/R0465_Guest_Raster_Shear.md:67`,
  an unclosed em-dash clause: "keeps **all six AHRM figures — four printed, two
  derived** and changes only hires windows…". Cosmetic; no claim is wrong.
- **m3-3** — A1.5 gives `ddf_end` as `:288-296`; the function ends at `:297`.

---

## What revision 3 got right, verified rather than inherited

- **B2-1 is properly repaired and every anchor verifies in the pinned commit** —
  `:1761` `fetchunits[] = { 8,8,8,0, 16,8,8,0, 32,16,8,0 }` (exact), `:1864`
  `#define HARD_DDF_STOP 0xd8`, `:1983`
  `starting_last_block_at = (fetch_cycle_at_stop + fetchunit - 1) & ~(fetchunit - 1)`
  sitting inside `estimate_last_fetch_cycle` (`:1919`, second copy `:2093`),
  `:1976` the `start > stop` branch, and the authoritative path really is
  `bpl_dma_normal_stop` (`:4782`) driven by `ddf_stopping` 1→2 (`:4832-4838`).
  The retracted anchors verify as retracted: `975a167c:10437` is **blank**,
  `:9310`/`:9455` are blitter register handling, and `d9a702b5:10437` is
  `int len = ((stop - ddfstrt) + fetchunit - 1) / fetchunit + 1;` inside
  `LINETYPE_BPL`. The §6.4 correction note is carried in both artifacts and now
  says why it blocked twice.
- **B2-2 is properly repaired**: Family B now carries the full argument, names the
  third and fourth as surviving, the first as contradicted and the second as the
  unremovable tension — four arguments, four dispositions.
- **C2-1** applied; **C2-2's 42 figure** I computed independently and confirm;
  **C2-5** verified line by line (`k_bpl_cell_plane_hires[4] = { 4u, 2u, 3u, 1u }`
  at `:3872`; `bpl_tick` computes one cell and one plane at `:4101-4105`;
  `plane <= bpu` at `:4105`; `bpl_claimed` at `:4200`; the per-plane loop is the
  *modulo* loop at `:4204-4223`); **C2-6** verified in the guests themselves
  (`tests/execution/busy.c:191-192` and `busy_real.c:182-183` both
  `$0038`/`$00D0`, span 152 ≡ 0 mod 8, and `busy_real.c:186` `BPLCON0 = $1200`
  with bit 15 clear). m2-1, m2-2, m2-3 applied.
- **Revision 3 introduced no new defect in the rule and none in the ADR's
  arithmetic.** The one new defect it introduced is B3-1, and it is in a
  *disclosure*, not in a number.

## Is a further attempt warranted?

**Yes, and it should be the last one.** Both blockers and all six conditions are
document repairs; none touches the rule, the arithmetic, the sources or the
architecture, which have now been independently confirmed three times by three
blind reviewers.

But the root cause has not been fixed, only relocated, and that is worth saying
plainly: **revision 3 swept for four literal phrases, and a phrase sweep cannot
find a finding restated in different words.** Every condition above is a place
where the *finding* survived because the *phrase* differed — "keeps all four of
NF-1's supporting arguments" instead of "per-plane loop", "(printed)" in a table
instead of "all six printed". The next pass should be driven by the **finding
list** across a fixed artifact set — the ADR, the Gate 0 record, the release
document, the live register, and the committed checker outputs — with each of the
seventeen adjudicated findings ticked off in each of the five, rather than by a
grep of corrected strings.

One option is Francesco's alone to weigh, and I flag it rather than take it: the
*decision* has been confirmed correct three times, and he may reasonably choose to
ratify it and make the artifact repairs a condition of ratification rather than of
Gate 2. I recommend against it only because B3-1 is a substantive statement about
what the cross-check sources say, not a transcription slip, and he should see the
corrected version before he ratifies the dissent it describes.

---

*Presented as a recommendation for Francesco's approval, not as a completed
gate-pass. Final authority over architecture and release approval rests with him
(Manifest, Human and AI Collaboration; Roadmap §3). Nothing in the repository was
modified by this review.*
