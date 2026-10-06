# ADR-0072 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent on Opus 5.5 (effort high),
blind, on 2026-10-06 against revision 3 at `69c29e9b`; findings formed before
reading attempts 1 and 2. Recorded verbatim below (extracted from the
subagent's own final message, not retyped), followed by the dispositions.

---

# Gate 2 Architecture Review, attempt 3 (blind): ADR-0072 revision 3, presentation detached from the bus's clock

**Model and effort.** This review ran on Opus 5.5 (`claude-opus-5-5`), set by the subagent frontmatter `model: opus`, as R0528's Gate 0 decided. Effort comes from `~/.claude/settings.json` (`modelSettings.claude-opus-5-5.effortLevel: "high"`), so it is **High, not Max**. The repository's `.claude/settings.json` holds permissions only and pins no model. I observed no fallback.

**Order of work.** I formed my findings from the ADR, the spec, the code, the evidence files and my own recomputation. Only then did I open `gate2_blind_review_1.md` and `gate2_blind_review_2.md`.

## Verdict: PASS WITH CONDITIONS (C1–C6), for Francesco's approval

There is no blocking finding. Every claim about the board's picture, the field work and the governor rests on a measurement of the form as specified, and I re-derived the key numbers myself:

- **Form H.** X11's `MODE_AF` runs the field work at the watch's FIELD hook (`fields_closed`) with the last marker's parity, after a step that drains at its end. That is spec §1.2's Form H (`x11_pict_forms.c`, MODE_AF block).
- **Form C.** `MODE_D8` runs the field work inside `on_frame`, in log order.
- **My recount from the kept flip files** (`/home/francesco/scratch_r0528/r2/out/state_of_the_art.pict_{H,D8,AF,A}.flips`):
  - HEAD against Form C: **1,029** differing flips.
  - Located against `hm.err`: 18 at the flip just after the step, 1,011 at the next, 0 elsewhere.
  - In all 1,011, HEAD's differing rows equal its own rows two flips earlier, so HEAD's top band lags by two fields.
  - In all 18, HEAD's differing rows equal Form C's next frame, i.e. the new field's rows over the old.
  - Every differing row lies within rows 0–255.
  - Form H wirings against HEAD (AF and A): **0** differing flips.
- **The citation check.** `check_citations.py` exits 0 (71 quotations, 234 citations).

## 1. What is genuinely new

1. A caller-owned published hand-off, `am_present_log_t`, with single-writer counters, a capacity and a failure policy (inline drain, E-PRES-FULL).
2. For a logged machine, the sink call site leaves `enter_one_cck`. This amends ADR-0044 D2 and ADR-0046 D2.
3. ADR-0067 D3 (iv)'s admission of a reset from `on_frame` is withdrawn for logged machines, and the refusals are extended.
4. The field's parity travels in the data, on the marker row.
5. The driver's reads of the machine are classified (D9).
6. A Platform Output convention, C-PRES-PICT (Question 7).

A new ADR is owed, not amendments: Context 11 holds.

## 2. Priority order and boundaries

- **Scanline determinism:** untouched. No hash input or barrier changes, and the new pointer is excluded by name.
- **Historical fidelity:** the machine's output is identical under both forms (X1, X9; the Oracle partition by step, D3). The picture is correctly classified as Platform Output.
- **Architectural correctness:** a real move toward §17.3, with one named, expiring exception.
- **Performance:** host cost 0–0.9 %. The board cost is inferred, and the sitting has a control to read it against.
- **§14.2 Layer Responsibility:** the bus keeps the call site. The HAL reads documented log words; this is the ADR's own reading of the Manifest (see C5).
- **§14.3 No Leakage / §14.4 HAL boundaries:** the sink-header contracts change and are declared under §6.3.
- **§15.6 State Ownership:** one writer per word, pinned by object (R17).
- **§16.2 Component Isolation:** improves.
- **§16.3 No Hidden Coupling:** Form H's dependency is stated in D8, but it is only half pinned (C1, C2).

## 3. Conditions

**C1 — Form H's `on_frame` dependency is not pinned on the shipped board path (§16.3).**
- `field_lace` and `field_lof` are set only "if the marker flag is set and `on_frame` is attached" (`specs/presentation.md:63`). The marker flag itself requires `on_frame != NULL` (`am_bus.c:1385`).
- The board's `fb_on_frame` is a no-op (`am_fb_rpi4.c:732`), so deleting it is an inviting cleanup. If that happened, Form H would silently hand the governor a stale lace/lof, and *Capricorn One*'s woven picture would break with no error.
- T-PICT's assertion (`presentation.md:244`) checks only the harness's own counting sink. Nothing checks `am_fb_rpi4_sink` or `main.c`.
- **Repair:** add to R16 (g), Form H, that `am_fb_rpi4_sink` assigns a non-NULL `on_frame` and that `main.c` assigns no `.on_frame` to the Kickstart display sink, with a mutant that must fail.

**C2 — The two predicates are never compared where their formulations differ.**
- The marker predicate is `units != 0` at the append. The FIELD predicate is `!bus_rec_reset_at_last_clock` (`am_bus.c:110-113`).
- The two formulations diverge only in case (a), and no title executes case (a).
- **Repair:** run T-PICT's Form H assertions (a marker drained at every FIELD hook; markers equal `fields_closed` at the end) also on T-CASEA's two ROMs, which carry 25 and 40 case (a) fields.

**C3 — New register rows name a closed milestone as owner.**
- C-PRES-MIX (`adr_0072_draft.md:113`), C-PRES-PICT (`:122`) and the restated R-IP1/C-IP2 row (`:112`), together with the Release Document (`:109-111`), give the owner as "Platform Output". That milestone closed on 2026-09-13.
- The live register's precedent classifies a row as a Platform Output convention but gives it a live owner (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:94`, C-0069-FLD).
- **Repair:** name a live owner for each of these rows.

**C4 — Three ratified texts say "ADR-0072 is not owed".**
- `0066-denise-process.md:371` and `:419`, and `0067-paula-output.md:755`, each say an ADR-0072 is not owed. There the number meant a hypothetical ADR instead of an amendment; it now belongs to this ADR.
- ADR-0071 annotated the equivalent sentences of ADR-0068 A2 (its Amends 13–14; `0068:974`).
- **Repair:** add an Amend 12 annotating the three sentences. Their decisions are unaffected.

**C5 — The §14.2 reading is not put to Francesco as a decision.**
- D6 (`:38`) and spec §2.3 state "this ADR's reading of §14.2". A reading of the Manifest is his to give.
- ADR-0070's precedent listed the same kind of reading among its ratified Decisions, as (b) (`0070:236`).
- **Repair:** add it to "Decisions for Francesco" or to the "Not asked" list, with its explanation.

**C6 — Release Document Question 1 contradicts the ADR and the spec.** The Release Document ranks above the spec (§11.1), so it must be repaired.
- `R0528_Presentation.md:66` says the log serves "the board, both exporters, the research tools":
  - The Reference exporter links `aminds_reference` (`CMakeLists.txt:2137`) and cannot carry a log.
  - Spec §1.2 gives the log to the new-machine build only.
  - No research tool gets a log anywhere in the spec.
- The same line recommends "a check that every shipped driver provides the log". The ADR's Question 1 and R16 (e) instead keep four named in-clock drivers.
- Smaller slips in the same Question area:
  - `:68` cites "sweep D"; the sweep is SW6.
  - Question 1's "their number is unmeasured" sits beside SW7's 25 (attempt 2's note).

## 4. Dispositions of attempts 1 and 2

All items of both attempts are applied: attempt 1's B1 and C1–C7, attempt 2's B1, C1–C6 and notes. None introduced an unsupported claim. In particular:

- **Every "ratified" claim.** I opened each cited text and each holds: ADR-0068 `:399-400` and `:417-422`; ADR-0068 A2 `:958` and `:1030` (A2 is ratified, `0068:13`); ADR-0069 `:440-443`; ADR-0070 `:66-68`; ADR-0066 `:108`, `:112`, `:286-288`, `:368`, `:371`, `:420`; ADR-0067 `:223-224`, `:723`, `:795`; ADR-0058 `:824-826`, `:880-893`.
- **Context 5's "classifies it nowhere"** for the step length holds: ADR-0068 leaves it to this audit.
- **The census** is in the ADR's evidence (`:52`), in Question 7 and in the sitting. I reproduced it as described above.
- **Form H's dependency** is stated in D8 and asserted in T-PICT. C1 and C2 close what remains.
- **Question 5** is honestly reported as decided at Gate 0 and reversible (`:126`).
- **Questions 1, 2, 3, 4, 6 and 7** are fairly framed, apart from C6. Question 7 labels its CRT argument as inferred and rests on §6.5 alone.

## 5. Notes (not conditions)

1. **What the citation check covers.** `check_citations.py` does what its docstring says, but its ratification scan matches only `ratif\w*` and "already decided/classif…". Phrases such as "left its classification to", "named … an exception" or "decided at Gate 0" are not scanned. I checked those by hand and each holds.
2. **The census inputs survive in scratch.** `census_crosstab.txt` says its inputs were not kept, but the author's equal-chain flip files survive in `scratch_r0528/r2/out`. Those files are removed at the freeze; T-PICT re-derives the numbers.
3. **The class split overlaps.** In class (B), `d_cck` and the status compare (`guest.c:1060`, `:1062`) also meet class (I)'s definition. This is harmless and disclosed as "a listing by function"; D9 is ratified with the ADR either way.
4. **The sitting's control is approximate.** Part 1 starts *State of the Art* after a warm Ctrl-Amiga-Amiga reset; Part 2 starts it from power-on. "Same `t=`" is therefore approximate; one sentence should say so.
5. **The C-0069-FLD trigger reads ambiguously** (`:103`). "Now also satisfiable … by T-CASEA" could be read as firing at Gate 4. It should say that a T-CASEA run does not reopen the row.
6. **The E-STATUS-GEN/E-REFUSED row** assumes Question 2 is answered "admit". It should state what happens if he refuses.
7. **One citation points at the wrong line.** D8 cites `main.c:385` for the null sink's installation; that line is the function's definition. The assignment is at `main.c:3559`, which the spec cites correctly.
8. **Context 8 quotes ADR-0068 `:417`** ("no line in this release"). ADR-0070 later made the hash image attach a line. The ADR's own statement is about the bench image and is correct.
9. **R17's typing of locals.** `parse_tu` and `split_params` give file-scope objects and parameters, not locals. Typing local slot and log pointers needs a body regex; this is a Gate 3 detail.
10. **Gate 3 on Sonnet** remains acceptable under either form, with the recorded triggers.

**Recommendation to Francesco: PASS WITH CONDITIONS C1–C6.** All six are bounded text or spec repairs; no re-measurement is needed. The approval is his.

**Files**
- Reviewed: `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/adr_0072_draft.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/specs/presentation.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/R0528_Presentation.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/check_citations.py`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate0_scratch/x11_pict_forms.c`
- My census recomputation: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/census.py`

---

## Dispositions

Applied in ADR-0072 **revision 4, 2026-10-06** (Sonnet), in `docs/adr_0072_draft.md`, `specs/presentation.md`, the Release Document and `docs/check_citations.py` (exit 0). Every line cited below was opened.

- **C1 — applied.** R16 (g), Form H, gains two pins: `am_fb_rpi4_sink` assigns `s.on_frame = fb_on_frame;` (`am_fb_rpi4.c:741`; `fb_on_frame` is the empty function at `:732`), and `main.c` assigns no `.on_frame` to the Kickstart sink `g_fb_sink` (its `.on_frame =` assignments are the three to `null_sink`, `eff_sink`, `lut_sink`, `main.c:3559, 3581, 3608`; its one `guest_run_kickstart` call passes `&g_fb_sink`, `:3511`). Mutants **P34** (`s.on_frame = NULL;` in the sink) and **P35** (`g_fb_sink.on_frame = NULL;` after `main.c:3509`) must fail R16 (g); T-PICT also asserts `sink.on_frame != NULL` on the real function's return value. The check's new sweep SW13 verifies that today's tree satisfies every clause.
- **C2 — applied.** T-PICT's Form H assertions (a marker drained at every FIELD hook; markers equal to `fields_closed` at the end) also run on T-CASEA's two ROMs (25 and 40 case (a) fields); ADR D8, spec §5, §6 and §7 say so. Stated as unmeasured: X11 ran the three titles only.
- **C3 — applied.** **C-PRES-PICT: *Independent Components*** (decided by Francesco's answer to Question 7 inside this release; R0528 records it at the freeze, as it records C-0069-FLD's closure under Form C). **C-PRES-MIX (while open under Form H) and the R-IP1/C-IP2 row: *Components on Cores*** (it places presentation on a core, and R0510-B was parked there by his decision of 2026-10-02, `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:140`; the rows outlive this freeze). Each is classified as a Platform Output convention as C-0069-FLD is (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:94`); Platform Output closed on 2026-09-13 (`PLATFORM_OUTPUT_MILESTONE_STATE.md:3`). The ADR (Register, and a paragraph before the Decisions) and the Release Document carry the owners and the reason.
- **C4 — applied, with one more sentence found.** Amend 12 annotates `0066-denise-process.md:371` and `:419` and `0067-paula-output.md:755`, in ADR-0071's manner (`0068-hal-models-at-the-barrier.md:974`). The repository sweep (SW12, a `git grep` of "ADR-0072" in `docs/adr/`) found a **fourth**, `0067-paula-output.md:795` ("so no ADR-0072 is owed"), annotated too; no other line of `docs/adr/` names it. The release folders of R0526 and R0527 hold their own drafts and Gate records with the same words; they are history and are not edited. SW12 fails if a fifth appears.
- **C5 — applied.** "Decisions for Francesco" gains **the §14.2 reading**, explained as ADR-0070's (b) was: the manifest sentence, the reading, the precedent, what a refusal would cost (an accessor function; no behaviour moves) and the recommendation (accept). The reviewer's `0070:236` is the end of (a); item (b) is `0070-board-hash-against-host-run.md:237`, cited as such. The Release Document and the Gates row name it.
- **C6 — applied.** The Release Document's Question 1 now says the log serves the board's Kickstart image and the new-machine exporter build; the Reference exporter links `aminds_reference` (`CMakeLists.txt:2137`) and carries none; no research tool gets one; four named in-clock drivers stay (R16 (e)); the recommendation pairs opt-in with R16 (e) instead of "a check that every shipped driver provides the log"; "sweep D" is "sweep SW6"; the unmeasured number is how many of the 25 files would need an edit. The ADR's Question 1 and the spec's exporter row (`#ifdef RX_NEW_MACHINE`) agree.
- **Note 1 — applied.** `RATIFY_RE` also reads "left its classification to", "named … an exception" and "decided at Gate 0"; every hit was opened and is a listed claim, a self-reference or a quotation. Two of my own phrases were repaired in the process ("left their classification" for D5 is now "their placement"; the refusal text for E-STATUS-GEN/E-REFUSED cites the check's own naming, `0068:1135` and `check_component_observation.sh:1558`, not "ADR-0068 A2 made them").
- **Note 2 — no change.** The inputs are removed at the freeze; T-PICT re-derives the numbers. **Note 3 — no change** (disclosed as "a listing by function"). **Note 8 — no change** (the statement is about the bench image). **Note 9 — recorded for Gate 3** (R17's typing of locals by a body regex). **Note 10 — noted.**
- **Note 4 — applied** (ADR Consequences, spec §9, Release Document): the control is approximate, Part 1 after a warm Ctrl-Amiga-Amiga reset, Part 2 from power-on.
- **Note 5 — applied.** C-0069-FLD's trigger: a title that executes case (a); a T-CASEA run tests the convention and does not reopen the row.
- **Note 6 — applied.** The E-STATUS-GEN/E-REFUSED row says what a refusal of Question 2 does (they stay named exceptions with R0528 as owner; the snapshot and pin log are a release of their own; A-0068-AUDIT's instruments part stays OPEN).
- **Note 7 — applied.** D8 cites `main.c:3559`.
