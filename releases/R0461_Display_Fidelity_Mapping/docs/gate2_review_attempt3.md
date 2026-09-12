# R0461 — Gate 2, attempt 3: the mechanical verification pass (blind, independent)

**Reviewed:** ADR-0058 **revision 3** (`docs/adr/0058-display-fidelity-mapping.md`
at `a8d61da3`), the Gate 0 record **revision 3**
(`releases/R0461_Display_Fidelity_Mapping/docs/research_gate0.md`), the release
document, the new `specs/README.md`, `docs/sources/` and
`docs/investigation_pixel_aspect.md`, plus
`PLATFORM_OUTPUT_MILESTONE_STATE.md`. Attempt 2's review
(`docs/gate2_review_attempt2.md`) is the checklist; attempt 1's was read for
the chain of dispositions.

**This is a verification pass, not a fresh review.** The decision (D1–D5) was
endorsed at attempt 2 and is not reopened here. What follows is: did revision 3
apply each remedy *to the letter*; is every new or changed fact true; and did
the revision introduce a contradiction.

**Model and effort, as configured (§7.2; rule 14).** **Opus 5**, the
`gate-architecture-review` subagent's frontmatter default. No milestone
override is in force: the Machine Timing design-phase pin is closed
(`CLAUDE.md`, that section's own header), and the Platform Output milestone
opened 2026-09-12 with no pin. Both settings files were read, not assumed:
this repository's `.claude/settings.json` carries a `permissions` block and
nothing else — no `model`, no `fallbackModel`, no `effortLevel`;
`~/.claude/settings.json` carries `permissions`, `"model":
"claude-fable-5-1[1m]"` (a session-level user choice that subagent frontmatter
takes precedence over) and no `effortLevel`. No fallback was observed.

---

## Verdict, first

**PASS WITH CONDITIONS** — six conditions, all documentary, none touching the
decision, none needing evidence, a source or the board. Recommended to
Francesco; the Gate is his to pass (Manifest, *Human and AI Collaboration*;
Roadmap §3).

**Both blocking findings are discharged in substance.**

- **N-1.** The sweep was really run this time. I re-ran all six terms
  (`912`, `313`, `REQ_WIDTH`, `REQ_HEIGHT`, `on_line`, "full extent") across
  `src/`, `tests/`, `tools/`, `docs/adr/` and the state files and compared the
  hits against `0058:12-33`. The load-bearing ones are all there and correctly
  classified — `main.c`'s two replica sinks, the bands stage's datum, the
  `912-pixel copy` comment, ADR-0044 **D4** as well as D5, ADR-0052
  A1.1/A1.2/D2/D6 C4, and ADR-0047 `:394` / ADR-0048 `:89` as *cited, not
  amended*. And the finding's operative half is now normative: **"A reading
  taken on a stage that does not implement the crop is VOID, whatever it
  says"** (`0058:199`). The "about 30 % cheaper" claim at `:29` is right
  (312 × 640 = 199,680 against 283,296 = 0.705); note in passing that attempt
  2's own arithmetic for it, "312 × 640 = 200,320", was the 313 slip again —
  the ADR did not copy the error.
- **N-2.** Gate 0 revision 3 is a real rewrite, not a patch: `:51-77` resolves
  the aspect and marks the pre-condition **DISCHARGED**, `:116` strikes
  defect 2's "6.7 % too narrow" in place, `:145-160` replaces the option space
  with the square-pixel family at the corrected 283,296 baseline, and
  `:162-177` restates the question as it actually resolved. The document no
  longer contradicts the ADR.

**What is left** is three stale labels, two pieces of a remedy that were
applied at 80 %, and one standing project rule the revision moved away from
rather than toward. The most consequential single line: **the Consequences
section still says the output path does 1.15× the writes** (`0058:350`) when
D4's own corrected table says 1.16× — the arithmetic error attempt 2 raised
as N-3, fixed in three places and missed in the fourth, in the section
Francesco reads last.

---

## 1. Disposition of attempt 2's findings

### Blocking

| # | attempt 2 | revision 3 | verdict |
|---|---|---|---|
| **N-1** | the acceptance measures two replica sinks the release does not change | remedy 1 (sweep + Amends): `0058:12-33`, six terms declared, `efficient_on_line`/`lut_on_line`/bands datum/`:219` comment/ADR-0044 D4/cited-not-amended list all present. remedy 2 (D4 states the stage must implement D1/D3, the reading is void otherwise): `0058:197-199`. remedy 3 (the bands stage's **changed on-screen expectation**): **absent** — "band" occurs at `:23`, `:67`, `:288` only, none of them about the capture. remedy 4 (a register row for the §14.2 replica smell): **absent** — `git diff --stat d0e6df68 a8d61da3` shows the state file changed by two lines, the R0461 ledger row, and the register (`PLATFORM_OUTPUT_MILESTONE_STATE.md:75-93`) has no such row | **SUBSTANTIALLY APPLIED, two of four remedy items missing → C4, C5** |
| **N-2** | the Gate 0 record still carries the refuted premise as fact and as an outstanding pre-condition | `research_gate0.md:51-77` (resolved, DISCHARGED, 1.0667 refuted by the border sentence, 44/44 quoted, ≈1.040 recorded), `:116` (defect 2 struck in place), `:145-160` (the square-pixel table), `:162-177` (the question restated, "Both values this record flagged are now sourced") | **APPLIED**, with the document's own version labels stale → **C3** |

### Conditions

| # | attempt 2 | revision 3 | verdict |
|---|---|---|---|
| **N-3** | the store ratio is 1.16×, not 1.15× | `0058:175` (**312** × 908 = 283,296 → 327,680, **1.16×**), `:180-184` (the note, with `AM_TIMING_LINES_PER_FRAME_PAL` and the wrap-line explanation), `:194` and `:243` use 1.16×; Gate 0 `:152`, `:159-160` and the state file `:67` agree. **But `0058:350` still reads "The output path does 1.15× the writes it does now."** | **PARTIAL → C1** |
| **N-4** | "adds nothing and discards nothing" is false unqualified | `:158-162` ("**Within the presented rectangle** … Outside it, D1 discards by decision: 268 of the 908 periods … and 56 of the 312 lines"), `:353` ("a crop **on both axes**"), `:287` (trigger extended: "or a picture visibly softened"), `:290-292` (the non-integer 2.109× resample named, "named, not claimed") | **APPLIED, to the letter** |
| **N-5** | no branch if the bar is missed | `:207-211` — the geometry stands, a cost lever opens as its own release under §28.3, with the reading and a register row naming it. ADR-0052 **A1.7** is the right precedent to cite (`0052:546-553`: Francesco fixed the binding bar and what ships if it fails) | **APPLIED** |
| **N-6** | the reading is a bar check, not an attribution | `:200-206`, naming R0460's unremoved **6.3 %** variance ("seven to eight points at these capacities" — 6.3 % of ~122 = 7.7 ✓, and the register row at state file `:81` carries exactly that figure and the 2 % trigger) and forbidding a later release from quoting it as an attribution | **APPLIED** |
| **N-7** | A1.3's validity clause and A1.4(b)'s trigger undispositioned | `:212-218`. Checked against `0052:396-402` ("Valid only if that image's `none` is within ±1 of 137 and its busy+output within ±1 of 129 … Otherwise the share is 'not attributable', and the binding bar alone decides") and the A1.4(b) row at state file `:78` (0.02×) | **APPLIED** |
| **N-8** | the crop's exact rule is unwritten | `:143-154`: the drop rule (`vpos < 44` or `> 299`), both offsets (`u − 258`, rows `2·(vpos − 44)` and `+1`), "periods outside 258..897 are **not written**", the short-line fill with its reason (the two-field-old back buffer), and NTSC out of scope with the Roadmap §12 citation | **APPLIED, to the letter** |
| **N-9** | §7.3 never invoked | `:230-244` (D4b), both chains, with the ranks used correctly (rank 2 Architectural Correctness; rank 5 Performance) | **APPLIED** |
| **N-10** | the ADR never cites the investigation | `:114-118` (the full release-relative path to `investigation_pixel_aspect.md`, plus the sources file) and `:193-194` (the 7–8 points now attributed to ADR-0048's 125 vs 117/118) | **APPLIED** (one path nit → M2) |
| **N-11** | the publish-the-window alternative is not recorded | `:334-341` alternative **(I)**, rejected on §6.5 with the reason stated; `:342-344` alternative **(J)**, 960 × 768, rejected because ×1.5 resamples hires | **APPLIED** |
| **N-12** | "an already-scheduled sitting" names no sitting | `:219-225` is exactly right — "ONE EXTRA BOOT inside the sitting R0454 already needs", on R0461's own image, with the capture list fixed so it is conclusive in one. **But `:372-373` still reads "Nothing else needs your time now."**, which attempt 2 asked to be softened and which the scheduling ask now contradicts | **PARTIAL → C2** |

### Minors

| # | attempt 2 | revision 3 | verdict |
|---|---|---|---|
| **n-1** | "129..449" half-open written as closed | `:39-42` — "The gate is half-open — `p >= 129 && p < 449` and `vpos >= 44 && vpos < 300` — so the window is lores pixels **129..448** and lines **44..299**" | **APPLIED** |
| **n-2** | release doc "Gate 0 in progress"; no `specs/` | release doc `:53-59` ("Gate 0 DONE (revision 3). Gate 1 DONE"); `specs/README.md` exists and says where the specification lives | **APPLIED** |
| **n-3** | the third scaler reading (×1) is not refuted | `:286-288` | **APPLIED** |
| **n-4** | D7 does not read back the granted pitch | the pitch is in **D4's** capture list `:224`, not in D7's VERIFY list `:304-313`. Substance present, location different | **APPLIED (relocated)** |
| **n-5** | revision history inside the ADR text | **NOT APPLIED, and amplified**: fourteen inline back-references (`:57, :118, :143, :162, :184, :200, :207, :212, :225, :233, :288, :292, :297, :341`) plus `:24` and the status block, and no Gate-5 cleaning promise of the kind ADR-0048 and ADR-0052 carry | **NOT APPLIED → C6** |
| **n-6** | "the value the operating system reported" is 2.0+ behaviour | `:55-57` carries the caveat in terms ("a Release 2 interface, quoted here for what the number is, not as the 1.3-era machine's own behaviour"). **`:108` repeats the unqualified claim** inside D2's own "Why", chained to "and therefore the value the era's software was written against" | **PARTIAL → M4** |
| **n-7** | the mechanism of the row double is unstated | `:142` and `:146-147` fix the *rule* (both rows written); the mechanism — two pixel stores versus one row plus a row copy — is still unstated, and D4's 327,680 assumes the former | **PARTIAL → M5** |
| **n-8** | the state file's R0461 row describes revision 1 | `PLATFORM_OUTPUT_MILESTONE_STATE.md:67` now describes revision 3 accurately, including 1.16× and the bar check | **APPLIED** |
| **n-9** | A1.6's tear residual is stated in framebuffer rows | `:293-297` states it correctly (the extent in **machine lines** is unchanged; the row count in A1.6's text is not). ADR-0052 **A1.6 is absent from the Amends list** at `:17-19`, which names D2, A1.1, A1.2 and D6 C4 | **APPLIED, Amends incomplete → M6** |

---

## 2. Verification of what is new or changed since attempt 2

Everything below was re-derived from the repository, not taken from the
artifacts.

**The sweep, re-run.** Terms `912`, `313`, `REQ_WIDTH`, `REQ_HEIGHT`,
`on_line`, "full extent" over `src/`, `tests/`, `tools/`, `docs/adr/` and the
state files.

- Geometry-bearing hits, all dispositioned by `0058:12-33`:
  `src/hal/rpi4/am_fb_rpi4.h:32-39` (constants and the deriving comment);
  `src/hal/rpi4/am_fb_rpi4.c:227-241`, `:440-441`, `:470` (all derived from the
  constants — no separate disposition needed); `src/hal/rpi4/main.c:219`,
  `:238-265`, `:275-308`, `:1030-1033`; `docs/adr/0044` D4 and D5;
  `docs/adr/0052` A1.1 (`:293`, `:327` carry 1,141,824 / 17,841), A1.2, D2,
  D6 C4 (`0052:190-199`); `docs/adr/0047:394`, `docs/adr/0048:89`.
- **Three hits the list does not disposition:** `docs/adr/0048:118`, `:122`
  (`AM_FB_RPI4_REQ_WIDTH` as the staging buffers' own size) and `:196`
  (pitch 3,648 as a 64-byte multiple). ADR-0048 D1 was **measured and NOT
  SHIPPED** (`0048:19-35`, `dma_path` stays 0), so the honest disposition is
  one line of "cited, not amended" beside ADR-0048 `:89` → **M1**.
- Machine-side hits correctly out of scope: `am_chipset.c:8758`,
  `test_display_sink.c:127`/`:213` (the 904/908/912 line lengths),
  `test_denise_*`, `check_denise_structure.sh:504`, the frozen goldens.
- `tools/check_rpi4_boot_image.sh` contains no geometry constant. The only
  host test over the HAL sink TU is `test_colour_lut`
  (`CMakeLists.txt:1116-1126`), which tests the LUT identity, not geometry —
  untouched by D3.
- `on_line` implementations in the tree: `fb_on_line` (shipped,
  `am_fb_rpi4.c:561`), `nullfill_on_line`, `efficient_on_line`, `lut_on_line`
  (`main.c:220`, `:238`, `:287`), `mock_on_line` (`test_display_sink.c:62`,
  machine-side). The ADR names the two that draw; `nullfill_on_line` draws
  nothing and correctly needs no change (its *comment* at `:219` is named).

**The corrected store count and 1.16×.** `include/aminds/am_timing.h:113`
(`AM_TIMING_LINES_PER_FRAME_PAL 312u`), `src/machine/am_timing.c:74-81` and
`:189-195` (LACE clear forces the flop to 0, so every PAL field is 312 lines),
`src/machine/am_bus.c:135-142` (exactly one `on_line` per completed line).
312 × 908 = **283,296**; 256 × 640 × 2 = **327,680**; ratio **1.1567 → 1.16×**
✓. The clean and allocation rows correctly keep 313 (`am_fb_rpi4.h:32-36`, the
wrap line): 313 × 3,648 = 1,141,824 ✓ and 512 × 2,560 = 1,310,720 ✓ (1.1479 →
1.15× ✓); 912 × 626 × 4 = 2,283,648 ✓ and 640 × 1,024 × 4 = 2,621,440 ✓. The
new LUT-loads row: today 283,296, D3 163,840 = 256 × 640 (one load per source
period, two stores), 0.5784 → **0.58×** ✓.

**The crop rule's arithmetic.** Independently re-derived.
`src/machine/am_chipset.c:8553-8554`: `p = 2*hpos + (q >= 2)`,
`in_window = vertical_open && p >= hstart && p < hstop`, with hstart/hstop the
lores-pixel positions `$81` = 129 and `$C1` + 256 = 449
(`am_chipset.c:8408-8410`). A period index within the line is `4·hpos + q`, and
`floor((4·hpos + q)/2) = 2·hpos + (q ≥ 2) = p`, so period `u` is open exactly
when `floor(u/2) ∈ [129, 449)` — that is **u ∈ 258..897, 640 periods** ✓.
Columns `u − 258` therefore run **0..639** ✓. Vertically, `vpos ∈ 44..299` is
256 lines; rows `2·(vpos − 44)` and `+1` run **0..511** ✓, and the last line,
299, lands on rows 510/511 ✓. The short-line fill is unreachable in practice
(the three historical lengths are 904/908/912, all ≥ 898 —
`test_display_sink.c:127`), which makes it a defensive contract rather than a
cost: D4's 327,680 is unaffected ✓. One wording nit at **M9**.

**The half-open ranges.** `:39-42` is now correct in both axes, and the model's
gate is quoted rather than paraphrased ✓. D1's `:87` closed ranges
(258..897, 44..299) are consistent with it ✓.

**The §7.3 chain.** Manifest §7.3's order is Historical Fidelity →
Architectural Correctness → Maintainability → Reproducibility → Performance →
Development Convenience. D4b's "rank 2, Architectural Correctness" ✓ and
"rank 1 over rank 5" for fidelity over performance ✓. The claim that carries
chain 1 — *only 1 : 1 admits an exact integer mapping* — holds: 1.040 cannot be
reached by any integer column/row multiple of the Representation's units.

**"A reading on a non-implementing stage is void."** Sound, and it is the
finding's operative remedy. One wording exposure at **M3**.

**The Gate 0 revision 3 rewrite.** Verified paragraph by paragraph against the
investigation and the sources: `:58-64` quotes the border sentence as
`commodore_pixel_aspect.txt:52-56` carries it; `:65-71` quotes 44/44 and the
square sentence as `commodore_pixel_aspect.txt:24`, `:32-35` carry them;
`:145-154`'s table is arithmetically right (640 × 512 = 327,680 = 1.16×;
1,310,720 / 283,296 = 4.63× ✓; 960 × 768 = 737,280 = 2.60× ✓, and 960/640 =
×1.5 with 768/256 = ×3 ✓). Labels stale at **C3**, baseline residue at **M8**,
the blanket pre-condition sentence at **M7**.

**Two changed facts worth naming, both verified true.** (a) `0058:268` now says
the Historical Boot milestone closed **2026-09-12** — correct
(`HISTORICAL_BOOT_MILESTONE_STATE.md:3`, "CLOSED 2026-09-12"; attempt 2's
"2026-09-10" was the Custom Chipset closure). (b) `0058:288`'s "about 95 % of
[the panel's width]" matches attempt 1's own measurement of the photograph and
the ×2 reading (1,824 / 1,920 = 95 %); Gate 0 `:96` describes the same band as
spanning "the full screen width", which is the continuous-fit reading. Both
readings refute ×1 (912 / 1,920 = 47.5 %), so the conclusion is safe under
either; no finding.

---

## 3. Internal consistency after revision 3

Checked pairwise across the ADR, the Gate 0 record, the release document,
`specs/README.md`, the milestone state file and the investigation.

- **1.16× is the release's number** in D4 `:175`, D4b `:243`, Gate 0 `:152`,
  `:159`, the state file `:67` — **and 1.15× in the ADR's own Consequences
  `:350`**. The one contradiction revision 3 introduced. → **C1**
- **Version labels.** The ADR is revision 3 (`:3`) but tells Francesco to
  "Ratify ADR-0058 **revision 2**" (`:368`). The Gate 0 record's banner says
  "**REVISION 2**" (`:3`) while its body says revision 3 three times (`:51`,
  `:145`, `:164`) and the release document (`:55`) and the state file (`:67`)
  both say revision 3; it also credits "ADR-0058 revision 2" at `:158` and
  `:177`. → **C2, C3**
- **The boot.** D4 `:219-225` asks for one extra boot; "Decisions for
  Francesco" `:372-373` says nothing else needs his time. → **C2**
- **ADR ↔ investigation:** no contradiction. The ADR departs from the
  investigation's ×3/×4 recommendation and records why (alternative (J)),
  which is a reasoned departure, stated — not a conflict.
- **ADR ↔ `specs/README.md`:** consistent; the README points at D1–D3, D3's
  rule list, D4/D4b and D7, all of which exist and carry what it says.
- **ADR ↔ state file:** consistent, except that the register carries no row
  for the replica-sink coupling the ADR now documents. → **C5**
- **ADR ↔ ADR-0052:** A1.1, A1.2, A1.3, A1.4(b), A1.7 and D6 C4 are all cited
  as they read. A1.6 is discussed but unlisted. → **M6**

---

## 4. New findings

### Conditions

**C1 (CONDITION) — the Consequences still carry the superseded 1.15×.**
`docs/adr/0058-display-fidelity-mapping.md:350`: *"The output path does 1.15×
the writes it does now."* D4's corrected table (`:175`) says **1.16×**, and
attempt 2's N-3 was raised precisely because a wrong number inside the
ratified text is not graded by size (§7.2). This is also the sentence most
likely to be quoted by a later release.
**Remedy:** `:350` → "The output path does **1.16×** the writes it does now
(D4)."

**C2 (CONDITION) — "Decisions for Francesco" names the wrong revision and
withholds the boot.** `:368` says *"Ratify ADR-0058 **revision 2**"* in the
sentence that asks for ratification of revision 3. `:372-373` says *"Nothing
else needs your time now"*, which D4 `:219-225` has just contradicted by
asking for **one extra boot** on his scarcest resource. Attempt 2's N-12
asked for both halves; only the D4 half was applied.
**Remedy:** `:368` → "revision 3"; replace item 2 with the scheduling ask —
"**One extra boot**, inside the sitting R0454 already needs, on R0461's own
image, with D4's capture list. Nothing beyond that."

**C3 (CONDITION) — the Gate 0 record's own labels still say revision 2.**
`research_gate0.md:3` opens "**REVISION 2, 2026-09-12, after Gate 2 attempt 1
(FAIL)**" on a document whose body is revision 3 (`:51`, `:145`, `:164`) and
which the release document (`:55`) and the state file (`:67`) both call
revision 3; `:158` and `:177` credit "ADR-0058 revision 2" for decisions
revision 3 carries. The substance of N-2 is discharged; the labels would make
a reader think they are holding the superseded record.
**Remedy:** rewrite the banner as "REVISION 3, 2026-09-12, after Gate 2
attempts 1 and 2 (both FAIL)" and keep revision 2's paragraph beneath it as
history; change "revision 2" to "revision 3" at `:158` and `:177`.

**C4 (CONDITION) — the bands stage's changed on-screen appearance is still
unstated.** Attempt 2's N-1 remedy item 3. The eight-band coherency stage
renders through the **shipped** sink (`src/hal/rpi4/main.c:1049`,
`g_fb_sink = am_fb_rpi4_sink(&g_fb)`) and picks its band from the real vpos
over the whole field (`main.c:1072`, `band = vpos * 8 / 313`). After D1, only
`vpos` 44..299 is presented, so **band 0 disappears entirely** (it covers
vpos 0..38), band 1 is clipped to its second half, and every remaining band
lands at twice the row height. Francesco inspects these captures himself and
holds the freeze on what he sees; an unannounced change here reads as a
defect.
**Remedy:** one bullet in D7 (or D4's capture list): after D1/D3 the bands
capture shows **seven** bands, the first partially, each at doubled row
height — that is the expected picture, not a regression; and, if the stage's
diagnostic value is wanted intact, Gate 3 may re-base the band divisor on the
presented line span, which is a Gate 3 choice to record, not a decision here.

**C5 (CONDITION) — no register row for the replica-sink coupling.** Attempt
2's N-1 remedy item 4, and independently required by this project's standing
rule that every disclosed residual carries an owner and a concrete reopening
trigger in the live register. `git diff --stat d0e6df68 a8d61da3` shows
`PLATFORM_OUTPUT_MILESTONE_STATE.md` changed by two lines — the ledger row
only — and the register at `:75-93` has no such entry. The ADR documents the
coupling (`:22-30`) but a document is not the register.
**Remedy:** add one row to `PLATFORM_OUTPUT_MILESTONE_STATE.md`'s register —
*"The R-PO measurement stage re-implements the shipped sink
(`main.c:238-265`, `:275-308`): every change to `fb_on_line` has a second
site that no test couples to it (§14.2/§16.3). R0461 caught it once."*
Class: residual/structural. Trigger: any further change to the shipped sink's
draw path, or a reading whose configuration cannot be shown to implement the
shipped geometry. Owner: Platform Output. It is not R0461's to fix (§6.5).

**C6 (CONDITION) — the ADR text is moving away from the clean-ADR rule, with
no Gate 5 promise.** Francesco's standing rule is that the ratified ADR text
is clean decisions/alternatives/consequences and the Gate 2 attempt history
lives in the release's `docs/adr_history.md`. Revision 3 raised the count of
inline review back-references from a handful to **fourteen** (`:57`, `:118`,
`:143`, `:162`, `:184`, `:200`, `:207`, `:212`, `:225`, `:233`, `:288`,
`:292`, `:297`, `:341`) plus `:24` and the status block. Attempt 2's n-5 asked
for the opposite direction. The project's own precedent for handling this
mid-flight is explicit: ADR-0048's header says *"At Gate 5 the review history
moves to the release's `docs/adr_history.md` and this header is cleaned"*
(`0048:16-18`), and ADR-0052's ratified header says the same
(`0052:245`). ADR-0058's header (`:3-7`) promises nothing.
**Remedy:** add that one sentence to the status block, and list the fourteen
parentheticals as what Gate 5 strips. (Nothing needs removing before
ratification — the promise is what is missing.)

### Minors

**M1** — `docs/adr/0048:118`, `:122` and `:196` carry `AM_FB_RPI4_REQ_WIDTH`
and the 3,648 pitch, and the sweep's own terms return them; the Amends list
(`0058:31-32`) dispositions ADR-0048 `:89` only. ADR-0048 D1 was measured and
**not shipped** (`0048:19-35`), so the disposition is trivial but owed.
*Remedy:* extend `:31-32` — "and ADR-0048 `:118`, `:122`, `:196`, which size
the **unshipped** DMA staging path: precedent only, not amended."

**M2** — `0058:117` cites `docs/sources/commodore_pixel_aspect.txt` with a
bare path, two lines after giving the investigation its full
`releases/R0461_…/docs/…` path. There is no `docs/sources/` at the repository
root (`docs/` holds `adr`, `decisions`, `guides`). `:60` gets it right ("under
the release's `docs/sources/`"). *Remedy:* use the full release-relative path
at `:117`.

**M3** — the VOID rule's literal scope. `:199` reads *"A reading taken on a
stage that does not implement the crop is VOID, whatever it says."* Read
strictly, that voids the **`none` control** too, which by design draws nothing
(`main.c:220-228`) and which ADR-0056 D8.6's validity clause requires to be
read and flat within ±1. The intent is unambiguous from `:197-198`, but the
sentence is the one Gate 4 will quote. *Remedy:* "…any **drawing**
configuration (`+fbeff`, `+lut`, `+lut+audio`) that does not implement the
crop is VOID; the `none` control draws nothing by design and is unaffected."

**M4** — n-6 residue. `:108` still reads *"the value the operating system
reported to applications, and therefore the value the era's software was
written against"*, which `:55-57` has already qualified as a Release 2
interface. The conclusion survives on AmigaMail alone. *Remedy:* at `:108`,
"the value Commodore published for this mode (and, from Release 2, the value
the OS itself reported — see Context)".

**M5** — n-7 residue. D3 fixes the *rule* of the row double but not its
*mechanism*; D4's 327,680 assumes two pixel stores per source period, and a
row-copy implementation would change the cost without changing the picture.
*Remedy:* one clause in D3 — the second row may be written by any means Gate 3
chooses, and if it is not two pixel stores, D4's store row is re-derived in
the Gate 3 brief.

**M6** — ADR-0052 **A1.6** is discussed at `:293-297` but absent from the
Amends list at `:17-19`. *Remedy:* add it — "A1.6 (the tear residual's row
count, which doubles; its extent in machine lines is unchanged)".

**M7** — `research_gate0.md:30-32` still carries the blanket *"any value below
that a decision turns on must be re-sourced from the AHRM before the ADR is
ratified"* with no annotation, although `:55-56` and `:175-177` discharge both
values it was written about. *Remedy:* annotate in place — "**Discharged**:
see §1 and §6."

**M8** — `research_gate0.md:126-128` and the 4:3 table at `:132-137` still
compute against 284,204 (the 313-line baseline). `:159-160` corrects the
figure, and the table is declared refuted, so no conclusion moves. *Remedy:*
one clause in `:126` — "(at the 313-line baseline this record then used; the
correct figure is 283,296, `:159`)".

**M9** — `0058:149-152` says short-line columns are "filled with the clear
colour" without naming **C-PC1** (black), the ratified convention that decides
what that colour is (`0052:369`, register row at
`PLATFORM_OUTPUT_MILESTONE_STATE.md:77`). *Remedy:* cite C-PC1. Worth adding
that at 904/908/912 the case is unreachable today, so this is a contract, not
a cost.

---

## 5. Is the ADR fit to go to Francesco?

**Yes, once C1–C6 are applied** — and they are an hour of edits, not a
revision 4 of substance. Specifically:

- **Nothing in the decision changed and nothing in it is wrong.** D1–D5 stand
  as attempt 2 endorsed them; this pass re-derived the crop, the counts and
  the ratios from the code and found the corrected figures right.
- **No §6.4 exposure.** Every citation I opened carries what it is said to
  carry, including the two changed ones (the Historical Boot closure date, the
  95 % band).
- **No new architectural finding.** The boundaries touched are the ones
  attempt 2 enumerated (§14.2, §14.3, §14.4, §16.3, §21.3, §7.3), and revision
  3 improves the record on §16.3 (the replica sinks are now declared) and
  §7.3 (D4b). §15.6 and §16.2 remain untouched: `sizeof(am_machine_t)` is
  unchanged and nothing in `src/machine` changes — confirmed by the diff.
- **What must change first** is C1 (a wrong number in the text he ratifies),
  C2 and C3 (three stale version labels, one of them in the ratification
  sentence itself, plus the withheld boot), C4 and C5 (the two unapplied
  pieces of the blocking finding's remedy — the one that protects his own
  capture reading, and the one the register rule requires), and C6 (the
  Gate 5 cleaning promise).
- **Everything under §4's Minors can be folded into the same edit** and none
  of it needs to gate ratification if Francesco prefers to take them at
  Gate 5; M1 and M3 are the two I would not leave, since one completes the
  sweep the ADR claims and the other is a rule Gate 4 will apply literally.

**Gate 3 model.** The Gate Model Policy's rule 13 escalation stands for this
release's Gate 3 (`gate-new-mechanism-implementation`, Opus): the surface is
genuinely new — the platform layer acquires a presentation geometry and a
declared aspect convention where ADR-0044 D5's identity mapping used to be.
Recorded here explicitly because the Machine Timing override's scope note asks
each release's Gate 2 to decide it rather than inherit it. No Fable
requirement: the design is settled and the implementation is mechanical.

**Verdict: PASS WITH CONDITIONS (C1–C6).** A recommendation only — Gate 2 is
not passed until Francesco says so (Manifest, *Human and AI Collaboration*;
Roadmap §3), and ADR ratification remains his alone.
