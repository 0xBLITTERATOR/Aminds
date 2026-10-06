# ADR-0072 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent on Opus 5.5 (effort high),
blind, on 2026-10-06 against revision 2 at `8883b72a`; findings formed before
reading attempt 1. Recorded verbatim below (extracted from the subagent's own
final message, not retyped), followed by the dispositions. The reviewer's
re-runs and frame census are kept in `docs/gate2_attempt2_measurements/`.

---

# R0528 — Gate 2 Architecture Review, attempt 2 (blind): ADR-0072 revision 2, presentation detached from the bus's clock

**Model and effort.** This review ran on **Opus 5.5** (`claude-opus-5-5`), set by the subagent's frontmatter `model: opus`, as R0528's Gate 0 decided. The effort comes from the user-level `~/.claude/settings.json` (`modelSettings.claude-opus-5-5.effortLevel: "high"`), so it is **High, not Max**. The repository's `.claude/settings.json` and `settings.local.json` contain only permissions and pin no model. The Machine Timing override is closed. I observed no fallback.

**Order of work.** I formed findings F1–F7 below from the ADR, the spec, the code and my own re-runs before I opened `gate2_blind_review_1.md`. I then checked each disposition against the result.

## Verdict: FAIL (B1). One blocking finding; conditions C1–C6 go in the same revision

The design is sound. Every claim about the board's picture that the revision rests on is now backed by a measurement of the wiring actually specified, and I reproduced them independently. The failure is narrow: one claim cites a ratification that does not exist. Francesco's ruling on §6.4 makes that blocking whatever its weight.

## 1. What is genuinely new

1. A caller-owned, published hand-off structure (`am_present_log_t`): single-writer counters, a capacity, a failure policy.
2. For a machine with a log, the sink call site leaves `enter_one_cck` (amends ADR-0044 D2 and ADR-0046 D2), with one named, expiring exception, E-PRES-FULL.
3. ADR-0067 D3 (iv)'s admission of a reset from `on_frame` is withdrawn for machines with a log, and the refusals are extended.
4. The field's parity travels in the data (the marker row) instead of out of band (F11).
5. The driver's reads of the machine are classified (D9).
6. A Platform Output convention, C-PRES-PICT (Question 7): what one presented frame holds on a step that spans a wrap.

A new ADR is owed, not an amendment (Context 11 holds).

## 2. Verification of the picture, governor and plumbing claims (the B1 family from attempt 1)

- **The scratch trees are what they claim to be.** `/home/francesco/scratch_r0528/base` has `src/`, `include/` and `tools/` identical to HEAD. I rebuilt both libraries myself from `git archive HEAD`. I applied `p1_prototype.patch` and `x12_clock_in_log.patch`; the result is identical to `scratch_r0528/proto`.
- **The X11 harness really runs the specified forms.** `MODE_AF` runs the field work at the HAL's FIELD hook (`am_line_watch_step`, keyed on `fields_closed`) with the last marker's parity, after a step that drains at its end (`proto am_machine.c:345`). That is Form H as D8 and spec §1.2 state it. `MODE_D8` runs `present_gated` inside `on_frame`, in log order, which is Form C.
- **Re-run, all reproduced exactly** (`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r/`):

  | Title | HEAD | Form H | Form C |
  |---|---|---|---|
  | *State of the Art* | `4be2baf2c4716c47`, 1,074 wrap-spanning steps, 37,928 rows, max 128 | same chain, 0 differing flips | `6eae654487e52c53`, 1,029 differing flips, first 250, 72,104 rows, rows 0–255 |
  | *Capricorn One* | `864df0cdceb7dd1d`, 11,265 flips | same chain, 0 differing flips | not re-run |

  - The clock check gives the same clock chain under both wirings, `6ac446f388c7d3e6`, with 0 mismatches.
  - The 1,011 / 18 split also reproduces.
- **The split, located by my own census.** I added a print of the flip index after each wrap-spanning step. Over the 1,074 steps:
  - the frame flipped just after the step differs in **18** cases;
  - the frame after that differs in **1,011** cases;
  - no differing flip falls anywhere else.

  So the 18 are exactly the "new field's top rows over the old" frames, and the 1,011 are exactly the next frame, whose top shows the picture of two fields earlier. Context 12's labels are confirmed positively, not just as a leftover class.
- **`check_input_integration.sh` (X13) reproduced.** With the Form H edit, the unamended script fails clause (2) and passes clause (3). With clause (2)'s pattern changed to `gov_field_at(`, everything passes.
- **`docs/check_citations.py` exits 0** at `8883b72a`: 54 quotations, 192 citations.
- **The citations I opened carry their claims, except B1 below.** Manifest :1972 and :1977; ADR-0058 :824-826, :880-881, :887-893; ADR-0066 :108, :112, :119, :368, :370, :420; ADR-0067 :31-32, :223-224, :544-545; ADR-0069 :440-443; ADR-0070 :66-67, :205; ADR-0044 :113-114; ADR-0046 :82.

## 3. Blocking finding

**B1 — D9 class (B) claims a ratification that ADR-0068 explicitly did not give (§6.4).**
- ADR D9 (`adr_0072_draft.md:40`) calls class (B) "already ratified as the driver's, and not instruments". Its list includes "the step length and `max_step_cck`", and its only citation is `0068-hal-models-at-the-barrier.md:399-400`. That line names `mark_cck`/`mark_t`, `next_status` and `gov_prime`, nothing else.
- Spec §3.1 (`presentation.md:212`) puts the reads at `guest.c:901, 923, 924` (`cck0`, the `max_step_cck` compare and its assignment) in class (B), "ratified as unchanged by `0068…:399-400`".
- The one ratified text that discusses `max_step_cck`, ADR-0068 at `:417-422`, says the opposite: its "placement is for *Independent Components*' audit". No other ADR classifies it (I swept `docs/adr/`).
- `max_step_cck` is only ever printed (`guest.c:1085-1086`). By D9's own definition it is class (I), the class Question 2 asks Francesco to admit. Question 2 (`:128`) instead tells him class (B) "was ratified … and is only listed", which keeps these sites out of his decision.
- **Repair:**
  - Move the three sites to class (I) (counts 31 / 8 / 1 instead of 28 / 11 / 1), or cite `:417-422` truthfully and put them under Question 2.
  - Update together: D9, Question 2, spec §3.1, R18 (a), and `check_citations.py`'s table.

## 4. Conditions (all bounded text or spec repairs)

**C1 — The R-IP1 / C-IP2 row is wrong for Form C, and Question 7 leaves out a Form C benefit.**
- The register (`:110`) and the Release Document (`:107`) say both rows are "not narrowed and not closed … unchanged under both forms".
- Under Form C, `ks_on_frame` calls `am_fb_rpi4_set_field` at the marker, before the new field's rows are drawn. `fb_on_line` reads `fb->lace` and `fb->field_parity` per row (`am_fb_rpi4.c:620, 640, 713-722`). So R-IP1's exposure ("window lines of the new field … with the previous field's parity") closes by construction for the Kickstart image. Gate 0 had seen this itself (`gate0_research.md:237`).
- C-IP2 ("a value the field did not use") is closed under **both** forms for machines with a log, because D6 reads the parity at the wrap tick. Form H instead departs from HEAD's picture in that case, as D6 already says.
- **Repair:** restate both rows per form, and add to Question 7: Form C also removes the laced-parity exposure. This is unmeasured on the acceptance set (Capricorn One has no wrap-spanning step).

**C2 — The sitting tells Francesco to look for the wrong artefact.**
- Spec §9 (`presentation.md:291`) and the Release Document (`:57`) say HEAD's frames "carry the new field's top lines over the old picture".
- By the census in §2, 1,011 of the 1,029 are the next frame, whose top band shows the picture of two fields earlier (a lagging top band). Only 18 are new-over-old.
- **Repair:** reword the look-and-listen. Optionally record the census as evidence.

**C3 — R17's rule on the row's members cannot pass on today's tree.**
- Spec `:104` assigns writers by member name only. Today's tree already has writers through `->`/`.` of `serial` (10), `frame` (13), `vpos` (9), `units` (3), `flags` (1), `lace` (4), `lof` (2) and `colour` (4) in `src/` and `tools/`.
- The spec's own design adds more `flags` writes: in `am_bus_present` (building the line) and in `am_denise_ring_peek` / `am_denise_last_row` (`out->flags`).
- §2.5 (6) admits name collisions but does not resolve them, so the control PN1 cannot pass.
- **Repair:** respecify by object: writes through the slot expression (`rows[` or the slot pointer) only inside `bus_pres_push_row`, and `am_pres_row_t` named only in `am_bus.c` and `am_present.h`. Give each `flags` (log row, Denise row, line) its writers by receiver.

**C4 — R-PRES-FULL's Form H text is false.**
- The row (`:114`) says, under Form H, "the governor is the driver's and its wait would run inside the clock".
- Under Form H an inline drain calls only `fb_on_line`, `fb_on_frame` (a no-op, `am_fb_rpi4.c:732`) and the audio sink. The governor stays at `ks_field`, after the step.
- **Repair:** correct the row.

**C5 — Form H silently depends on a coincidence; state it and pin it (§16.3).**
- Form H's parity reaches the governor only because two things hold:
  - the FIELD predicate (`fields_closed`, ADR-0069 D6) and the marker predicate (HEAD's `on_frame` guard) coincide;
  - the display sink's `on_frame` is non-NULL (spec `:63`: `field_lace` is set only if `on_frame` is attached).
- If either broke, the governor would reuse a stale parity without any error. X12's equal clock chains show markers = FIELDs on the three titles.
- **Repair:** state it in D8 Form H, and add an assertion (in T-PICT's Form H run or T-FULL) that every FIELD step drained a marker.

**C6 — Question 7 cites a criterion §28.3 does not contain.**
- The recommendation says "§28.3 makes a change of the picture a release of its own". §28.3 lists creation criteria, and none of them is literally a picture change.
- **Repair:** name the criterion meant, or rest the argument on §6.5 alone.

## 5. Dispositions of attempt 1

| Item | Applied? | Notes |
|---|---|---|
| B1 | Yes; numbers reproduced | Introduced the C1 overstatement |
| C1 | Yes | Exit 0 |
| C2 | Yes | X12 reproduced. The equality is by construction on the host; the text says so |
| C3 | Yes | Introduced the new B1 above |
| C4 | Yes | Verified |
| C5 | Yes | Control on `r0530-bench` (which includes R0529's swap); gestures spelled out; R-PRES-COPY owned by R0528 |
| C6 | Yes | T-FULL (d) does see `row_r` advanced early. PQ4's justification sentence is wrong (see notes), but its conclusion holds |
| C7 | Yes | — |
| R-IP1 trigger | Restored | "on a laced display" (`:110`) |
| C-PRES-MIX | Added | Owner and triggers given |
| Question 5 | Honestly reported | Decided at Gate 0, his to reverse |

Questions 1, 2, 3, 4 and 6 are fairly framed, except Question 2 under B1. Question 7 is fair once C1, C2 and C6 are applied.

## 6. Priority order and boundaries

- **Scanline determinism:** untouched. No hash input or barrier changes.
- **Historical fidelity:** the machine's output is identical under both forms (X1, X9). The picture is a Platform Output convention, correctly classified (C-PRES-PICT).
- **Architectural correctness:** a real move toward §17.3, with one named, expiring exception.
- **Performance:** host cost 0–0.9 %. The board cost is inferred, and the sitting now has a control to read it against.
- **Boundaries:**
  - §14.2 holds: the bus owns the call site.
  - §14.3 / §14.4: the header contracts change and are declared under §6.3.
  - §15.6: one writer per word (subject to C3).
  - §16.2 improves.
  - §16.3: C5; samples-before-rows is declared (PQ1).

## 7. Notes (not conditions)

- R16 (g), Form H, pins two arguments. `ks_field`'s `g_machine.timing.cck` read falls outside R18; state it as the driver's boundary read, or pin it.
- PQ4's sentence "every row's byte equals what the marker's would be" is wrong. The mutant is equivalent because non-marker parity bytes are never read.
- `check_citations.py`'s summary line says "SW1-SW9" but it also recomputes SW1b, SW10 and SW11.
- R16 (h)'s forbidden token `timing` must match case-sensitively; `AM_TIMING_CCK_HZ_PAL` occurs in those bodies.
- T-FULL (c)'s route through `am_bus_paula_sync` needs a sample ring that is full when the drain starts, plus pending taps. That is a Gate 3 harness detail.
- Question 1's "their number is unmeasured" sits beside SW7's 25. Say that the unmeasured number is how many files would need edits, not how many files attach sinks.
- State the §14.2 reading for the HAL reading log members, as ADR-0070 Decision (b) did for the watch.
- Gate 3 on Sonnet is acceptable under either form, with the recorded triggers.

**Recommendation to Francesco: FAIL.** Re-attempt after B1 is repaired and C1–C6 are applied. No re-measurement is needed. The approval is his.

**Files**
- Reviewed: `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/adr_0072_draft.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/specs/presentation.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/R0528_Presentation.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate0_scratch/x11_pict_forms.c`
- My re-runs and the frame census: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r/` (`sota_*.out`, `cap_*.out`, `hm.c`, `hm.err`)

---

## Dispositions

*(applied in ADR-0072 revision 3; see below)*
