# ADR-0026 Amendment A1 — Gate 2 attempt 2, the review as returned

Blind review by the `gate-architecture-review` subagent, **Opus 5 at Max
effort** (the agent's frontmatter default; the Machine Timing design-phase Fable
override is closed and the active milestone is Platform Input, so the Gate Model
Policy's ordinary rules apply — no substitution to record).

Run against commit **`3382906b`**, clean tree, **revision 2** of the amendment.
The reviewer was given the artifacts, attempt 1's review and the session's
disposition of it, and asked whether revision 2 actually repairs what attempt 1
found and whether the repairs introduced new defects. It modified nothing.

Reproduced as returned. The session's verification of each finding and the
repairs are in `gate2_attempt2_disposition.md`.

---

# VERDICT: FAIL — two blockers, both in the same artifact, both the repair pass stopping one file short

**The rule is right. I re-verified it independently and it is unchanged from
attempt 1's confirmation.** What fails is again the documentation, and in the
exact pattern this project keeps recording: the repairs landed where attempt 1
pointed (the ADR) and not where the same claims also live (the Gate 0 record —
which attempt 1 explicitly named). The two blockers are mechanical, an hour's
work, and do not touch the rule.

---

## What revision 2 actually got right

I checked all eleven findings, not just the ones in question. **B-3, C-2 (the
figure), C-3 (the table), C-4, C-5, C-6, C-7, C-8, m-1, m-2, m-3, m-5 are
correctly applied.** Specifically:

- **B-3 is complete, and there is no sixth site.** I verified all five
  (`tests/machine/test_bitplane_dma.c:46-51`, `:244-254`, `:270-286`, `:288-296`,
  `:949`) and then swept for a sixth. Every other DDF window in the suite is
  immune: `test_sprite_dma.c`'s hires steal rows use `$30/$D0` and `$18/$D0`
  (spans 160 and 184, ≡ 0 mod 8); `test_denise_playfield.c`'s only hires case is
  `$3C/$D4` (152, ≡ 0); `test_denise_quiescence.c`, `test_blitter.c`,
  `test_copper.c`, `test_audio_dma.c` are lores `$38/$D0` or clamped `$0000/$D0`;
  `test_bitplane_dma.c:1323` is the *lores* H3 case. A main-tree sweep for any
  other statement of the stop rule returns only the model, the oracle and the
  R0410 history already listed.
- **C-6's checker is honest.** I ran
  `releases/R0465_Guest_Raster_Shear/docs/analysis/rule_equivalence_full_range.py`
  and reproduced its output exactly. `today()` is a faithful transcription of
  `bpl_ddf_window` (`src/machine/am_chipset.c:3956-3987`) — mask, clamp order,
  the CC-15 early return, the hires `+1` unit and the end computation all match
  line for line; and `rounding()` does transcribe A1.2's adopted sentence,
  including "stands unrounded" when the rounded stop would pass `$D8`. It is not
  the intended arithmetic smuggled in place of the written one. I independently
  reproduced the 552 masked-grid figure too.
- **C-2's figure is correct**, though its stated reason is not (C2-5 below). From
  `k_bpl_cell_plane_hires[4] = { 4u, 2u, 3u, 1u }` (`am_chipset.c:3872`) the
  extra 4-CCK unit claims 1/2/3/4/4/4 at BPU 1-6, with even-cell claims 0/0/1/2 —
  so `min(BPU,4)`, "+2 at BPU 2", and "odd cells only at BPU ≤ 2, even cells too
  at BPU 3-4" are all right.
- **C-3's table relabel is correct against the sources.** node0089:19-20 prints
  `DDFSTRT = $0030` and "DDFSTOP remains unchanged" and no count; node008C:22
  prints neither register nor number.
- **B-1's premise is correct**: node0092 carries the H3 clause twice, at `:100`
  (DDFSTRT) and `:110` (DDFSTOP), verbatim as quoted.
- **B-2's new anchors all verify in the pinned commit**, quoted correctly:
  `:1761` `fetchunits[] = { 8,8,8,0, 16,8,8,0, 32,16,8,0 }`, `:1864`
  `#define HARD_DDF_STOP 0xd8`, `:1983` and `:1976` both
  `starting_last_block_at = (… + fetchunit - 1) & ~(fetchunit - 1)`. `:1983` does
  perform a round-up to the fetch-unit grid, and for OCS the unit is 8 in hires
  as well as lores — the claim holds.

On the two substantive questions: **B-1's not-removable argument is valid** —
`$3C/$D4` = 40 is printed (node0072:53-54, node02CD:29-30), so keeping DDFSTOP's
H3 operative at DDFSTRT `$3C` forces `$3C/$D0` ≠ 40, which is the shear; the two
genuinely cannot both be had. **The narrowing is honestly stated**, not smuggled:
"*respected in the mask* ≠ *changes the count*" is labelled an interpretation,
and I-8's new row carries a trigger that can really fire (one hires line's
BPL1DAT slots, against `$3C/$D0` versus `$3C/$D4` — cheaper than SRC-1's, as
A1.6b says).

---

## Blockers

### B2-1 — §6.4: the Gate 0 record still carries the exact citations B-2 blocked on, into the commit it names

`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md:221-226` is unrevised
and still reads:

> **WinUAE 5.0.0**, commit `975a167c`, `custom.cpp`: … then
> `bpl_dma_normal_stop` (`:9310-9350`, `:9455-9490`); the summary formula at
> `:10437` is `units = ((stop - strt) + 7)/8 + 1` → 20 units × 2 = 40 for
> `$3C/$D0`.

I verified this myself in both checkouts rather than taking attempt 1's word:

- `975a167c/custom.cpp` is 16,442 lines; **line 10437 is blank** (it sits between
  `decide_bpl_fetch(hpos);` at `:10435` and `hpos++;` at `:10438`).
- `:9310-9318` is `BLTBDAT` shifting; `:9455-9462` is `BLTDPT`/`BLTSIZE`. Blitter
  register handling, not the DDF stop.
- The quoted formula **does not exist anywhere** in the pinned `custom.cpp`. It
  belongs to `d9a702b5`, at `:10437`:
  `int len = ((stop - ddfstrt) + fetchunit - 1) / fetchunit + 1;`.

The ADR was re-anchored at A1.3.6 and even records the failure in place
(`docs/adr/0026-bitplane-dma.md:732-740`) — but the Gate 0 record, which is the
artifact the Gate 0 Protocol has Gate 2 check and which later releases read, was
left standing. Under Francesco's ruling of 2026-09-06 a citation to a document
that does not carry the claim at the cited place is blocking regardless of
whether the substance survives; R0462's Gate 2 attempt 3 blocked on precisely
this shape. That the ADR is now correct does not discharge a second live artifact
making the same false citation.

**Repair:** re-anchor `research_gate0.md:221-226` inside `975a167c` as A1.3.6
already does, with the same §6.4 correction note.

### B2-2 — the Gate 0 record still carries the B-1 misstatement verbatim, in the section the Gate 0 Protocol's B-iv governs

`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md:198-206`, Family B,
unrevised:

> **The amendment rounds up.** NF-1's four supporting arguments survive it: H3
> stays respected in the mask (the `$3C` vs `$38` anchor still matters), the
> scroll case still yields 41, and the 8.5/4.5 lead asymmetry still pins the
> anchor.

That is word for word the defence of **DDFSTRT's** H3 that B-1 blocked on — the
half NF-1 did not raise
(`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md:84` raises
DDFSTOP's). The ADR's A1.3.5 says "revision 1 of this amendment misstated it …
That is corrected here"; the correction did not reach here. The sentence is also
self-contradictory: it says four arguments survive, lists three, then says only
the first is contradicted.

This is blocking on two counts. B-iv
(`docs/guides/GATE0_RESEARCH_PROTOCOL.md:277-281`) — "never silently inherit half
of the outlier's sentence" — is an obligation on the **Gate 0 record**, and this
paragraph is the record's own reopening of NF-1, still inheriting half of
node0092's sentence. And attempt 1 named this destination explicitly: *"two
repairs must reach the Gate 0 record and not only the ADR (C-4, C-5, and B-1's
disclosure)"*. C-4 and C-5 landed there; B-1's disclosure did not.

**Repair:** carry A1.3.5's rewritten argument — tension stated, not removable,
narrowing named, folded into I-8 — into the Family B section.

*(Both blockers share one root cause: the repair pass treated the ADR as the
whole blast radius. The disposition at
`releases/R0465_Guest_Raster_Shear/docs/gate2_attempt1_disposition.md:27-28`
records B-1 and B-2 as "Repaired" without qualification; they are repaired in one
of two artifacts each.)*

---

## Conditions

**C2-1 — A1.2's adopted sentence admits two arithmetics, and the checker
implements only one.** The sentence (`docs/adr/0026-bitplane-dma.md:576-580`)
qualifies DDFSTOP as "masked-clamped" but writes bare `DDFSTRT` in the formula
`DDFSTRT + ⌈(DDFSTOP − DDFSTRT)/8⌉ × 8`. Read with the masked-but-**unclamped**
DDFSTRT as the anchor — which is what the words say — the result differs from the
checker's clamped anchor on **2,256 raw register pairs, 47 distinct
masked-clamped windows**, all hires with raw DDFSTRT below the `$18` clamp at a
non-multiple-of-8 offset. Worked: hires `$04/$1C` gives **4** words under the
clamped reading and **3** under the literal one. This is the sentence Francesco
is asked to ratify and the one Gate 3 implements; a two-word fix ("the
**masked-clamped** DDFSTRT") closes it. The same care C-6 demanded of the checker
is owed to the sentence.

**C2-2 — the disclosed emulator dissent is understated, and understated at a
figure the argument leans on.** A1.3.6 (`:751-753`) and I-8's dissent row
(`:873`) confine the dissent to hires `$18/$D8`. Under the *same* literal reading
that produces the disclosed 50 there, WinUAE's round-up plus `lastfetchunit`
gives 21 units × 2 = **42** words at the AHRM's hires scroll pair `$38/$D4`,
where the amendment keeps **41** — and `$38/$D4` is the very case A1.3.5 cites to
show NF-1's third argument survives. The mechanism is the same untouched `$D8`
half-block clause, so the rule is unaffected and the "does not propagate" claim
stands; but the dissent's class is "every window whose rounded stop lands on
`$D8`", not one pair, and the row's trigger should say so.

**C2-3 — C-3's repair is partial: the "printed figures" inflation survives in
three other places.** A1.3.3's table was relabelled, but A1.4 (`:774-775`) still
reads "the only candidate that keeps **all six printed figures**" — contradicted
by A1.3.3's own relabelled table two sections above. The same phrase stands in
`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md:271` (table),
`releases/R0465_Guest_Raster_Shear/R0465_Guest_Raster_Shear.md:66-67`, and
`PLATFORM_INPUT_MILESTONE_STATE.md:55`. Four of the six are printed. (A1.8(5)'s
"keeps every printed figure" is literally true and can stand.)

**C2-4 — C-1's repair is partial: the acceptance case it asked for exists in no
artifact.** Attempt 1's C-1 had two halves. The scoping clause landed. The second
— *"The existing CC-15 case is **lores** (`tests/machine/test_bitplane_dma.c:1456-1466`,
`default_setup` sets `hires = 0`) … Add a hires inverted case"* — appears
nowhere: A1.5's blast-radius table lists five test sites and no new case, and the
Gate 0 record's radius says "CC-15 (inverted window) is unrelated and untouched"
(`research_gate0.md:323`). The one new hazard this amendment creates is the
inverted window, and it would ship with no regression guard and no instruction to
Gate 1 or Gate 3 to add one. The disposition records C-1 as "Applied".

**C2-5 — C-2's figure is right; the mechanism it cites is wrong, in both
artifacts.** A1.5 (`:794-796`) and `research_gate0.md:283-284` say "`bpl_claimed`
is set inside the per-plane loop and only on an actual fetch
(`src/machine/am_chipset.c:4200`)". There is no per-plane loop at `:4200`:
`bpl_tick` computes **one** cell and one plane per colour clock
(`am_chipset.c:4101-4105`) and sets `bpl_claimed` inside that single branch; the
per-plane loop in that function is the *modulo* loop at `:4204-4223`. The correct
reason for `min(BPU,4)` is the cell table — the extra 4-CCK unit offers cells
`[4,2,3,1]` and each is claimed iff `plane <= bpu`. Keep the figure, fix the
reason.

**C2-6 — m-4's comparability evidence sweeps the wrong directory.** A1.5
(`:831-833`): "a sweep of `src/hal/` finds **no DDF literal anywhere**, so the
standard image's measured guest does not program a window in the class this
amendment touches." The measured guests are not in `src/hal/` — they are
`tests/execution/busy.c:191-192` and `tests/execution/busy_real.c:182-183`,
cross-compiled into the image at `CMakeLists.txt:2587` and `:2625`. **The
conclusion is correct** — both program `DDFSTRT $0038 / DDFSTOP $00D0`, span 152
≡ 0 mod 8, and `busy_real.c:186` sets `BPLCON0 = $1200` with no HIRES bit, so
RTF-3 is untouched twice over — but the evidence offered does not reach the
artifact that must satisfy it. This is the same class of defect as C-4's sweep
spelling, in the round that corrected C-4.

---

## Minors

- **m2-1** — `docs/adr/0026-bitplane-dma.md:874` is a blank line that splits the
  "I-8 narrowing" row (`:875`) from its table (`:870-873`), so it renders as
  loose text rather than a register row. C-7's whole point was that these rows
  get transcribed into the live register.
- **m2-2** — A1.3.5 (`:716`) says the narrowing is "folded into **I-8** (A1.4)";
  the row is in **A1.7**, and A1.4's text does not mention the narrowing. The
  status table at `:514` says A1.7. One of the two is wrong.
- **m2-3** — A1.5 (`:815`) says "**Four** places move together" and then lists
  **five**; the status table (`:516`) and the disposition both say five.
- **m2-4** — A1.3.6 cites `:1976` as "the same expression on the wrapped-window
  branch". It is the `start > stop` branch (WinUAE's own comment: "weird case
  handling") — i.e. precisely where WinUAE falls back to `hard_ddf_stop` instead
  of claiming nothing, contradicting CC-15. Worth one clause, given C-1's repair
  concerns that same case. The expression is also not literally "the same"
  (`stop` vs `fetch_cycle_at_stop`).
- **m2-5** — "this amendment's own rule, **arrived at independently**" (`:515`,
  `:727`) is overstated as written. `:1983` sits inside
  `estimate_last_fetch_cycle` (`:1919`; a second copy at `:2093`), WinUAE's
  *estimator*, not its authoritative stop path — that is the `ddf_stopping`
  1→2→`bpl_dma_normal_stop` state machine (`:4782`, `:4830-4840`). The estimator
  encodes the same rule, so the substance holds, but say where it sits; and
  "reaches the same rule" is the claim the artifacts support, since independence
  of the session's own process is not something a reader can verify — and A1
  elsewhere rightly refuses to presume independence between the two emulators.

---

## Does the rule still stand? Yes — nothing in revision 2 disturbs it

I re-derived it rather than inheriting attempt 1's conclusion. The checker's
`today()` matches `bpl_ddf_window` exactly and matches the test oracle
`ddf_units`; the amended rule differs only on hires windows with clamped span ≡ 4
mod 8, by exactly +1 word, never in lores (552 on the masked grid, 11,040 raw,
reproduced). Every AHRM figure verifies in the node cache: node0072:50-51 (the
relation), :34-35/:53-54 (`$38/$D0` lores, `$3C/$D4` hires, printed), node0085:43-46
and :61-63 (25 and 49, and "only one word is fetched at this limit"),
node02CD:27-30 (`$003C`/`$00D4` with modulo 80), node0089 and node008C as C-3 now
labels them. The `$D8` guard still keeps Decision 2's `$DB` bound true, as A1.7
now notes. `bpl_ddf_window` still has exactly two callers, `:4097` and `:9562`.

**Architecture, confirmed not re-litigated.** Nothing architectural moves: one
arithmetic clause in one static function; no new component, state, ownership or
coupling. §14.2/§14.3/§14.4/§15.6/§16.2 untouched; §16.3's one coupling stays
single-spelled. §7.3 is correctly ordered — Historical Fidelity decides, and
A1.6(F) rightly refuses to treat a fetch-quantity error as a Platform Output
convention. **No new ADR is needed**, and that is a conclusion not a default:
§7.5 attaches ADRs to significant architectural decisions, this decision belongs
inside the Decision that already owns the DDF→colour-clock mapping, and splitting
one rule across two documents is the cross-artifact drift this ADR's own history
exists to prevent. The in-place amendment with its own blind Gate 2 is the
project's established instrument (ADR-0027 A1, ADR-0031 A1, ADR-0036 A1, ADR-0056
A1/A2), and A1's shape matches. §24.2 is now correctly invoked.

**Nothing here sends the release backward to Gate 0 or Gate 1 in scope.** The
scope and the diagnosis are right. But both blockers and two of the six
conditions are repairs owed to the **Gate 0 record**, so the condition pass must
go there, not only into the ADR.

---

## Is a further attempt warranted? Yes, and it should be short

I would not withdraw this to a scope or specification change. Two blockers, both
mechanical transcription of repairs that already exist in correct form one file
away; six conditions, five of them one-to-three-sentence edits and one (C2-4) a
test case to name in the blast radius. The rule, the arithmetic, the sources and
the architecture are settled and have now been independently confirmed twice.

One process observation worth recording, since the project keeps recording it:
revision 2 introduced **no new defect in the rule and none in the ADR's
arithmetic**. Every finding above is either a repair that stopped at the ADR's
edge (B2-1, B2-2, C2-3, C2-4, C2-6) or a pre-existing imprecision the repair
round restated (C2-1, C2-2, C2-5). The failure mode has narrowed from "claims
written furthest from the artifact that must satisfy them" to "claims repaired in
one artifact and not in its twin" — which suggests the condition pass should be
driven by a repository sweep of each corrected phrase, per the project's own
blast-radius rule, rather than by the reviewer's file list.

---

*Presented as a recommendation for Francesco's approval, not as a completed
gate-pass. Final authority over architecture and release approval rests with him
(Manifest, Human and AI Collaboration; Roadmap §3). Nothing in the repository was
modified by this review; my re-derivations ran in the session scratchpad.*
