# ADR-0069 revision 6 — blind Gate 2, attempt 6

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `0621ce16`; findings formed before reading attempts 1–5, with an explicit check for claims introduced by earlier dispositions. Recorded verbatim below, followed by the dispositions.

---

**Gate 2 recommendation: PASS WITH CONDITIONS.** No blocking finding. Five conditions (C1–C5), all text or register fixes, and ten notes. D1–D10 are sound and consistent with ratified ADR-0061, 0063, 0066, 0067 and 0068 as amended. Nothing sends the release back to Gate 0 or Gate 1. This is a recommendation; approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (claude-opus-5-5). Effort is `high`, read from `~/.claude/settings.json` `modelSettings`. The Machine Timing override does not apply: that phase closed on 2026-08-24. No fallback was observed. I edited nothing. I formed all findings before opening attempts 1–5.

## What is genuinely new, §7.3, boundaries, ADR need
- **What is new:**
  - the bus-owned field counter `fields_closed`, on ADR-0066 D3's wrap predicate;
  - driver-set data on `am_line_t`: `model_hash`, `pub_*` and `group_hash[8]`;
  - `medium_id` and the per-word track-write tap;
  - the 8-group hash chain, with group 0 equal to R0520's hash and a coverage check;
  - AMBAR2;
  - /KBRST and the new grammar in both exporter builds.
- **§7.3:**
  - Scanline determinism is strengthened.
  - Historical Fidelity: no machine behaviour changes. The board's per-field cadence changes in case (a) only (C4).
  - Performance: about +6 %, gated at +10 %, with a declared fallback.
- **Boundaries:**
  - §14.2 is respected through the watch and `am_machine_medium_id()`.
  - §14.4/§6.3: the watch's FIELD meaning changes, through the ADR-0068 D5 amendment.
  - §15.6: one writer each.
  - §16.2/§16.3: no callback into the driver; the tap is process-wide, following R-SK12's precedent.
- **ADR need:** an ADR is required (§7.5), and this is it.
- **Coverage:** I checked D2 member by member against `am_bus_t`, `am_chipset_t`, `am_cpu_t`, `am_timing_t`, `am_cia_t` and its timers, `am_drive_t`, `am_memory_t`, `am_machine_t` and both models. Every member is hashed or excluded by name.

## Findings

**C1 — CONDITION: revision 6 adds to R-PA1 a claim neither source carries** (`0069:553-556`)
- **The text:** "keeping both of ADR-0067's triggers (`0067:526-535`), the first of which is due first: *Independent Components*' Gate 0."
- **ADR-0067** (`0067:533-535`) gives one trigger, "a consumer of samples by stamp, which is C-0067-CORES's second option or A-0067-AUDIT's closed-records outcome". It lists C-0067-CORES (*Components on Cores*) first and names no Gate 0.
- **A-0067-AUDIT's own trigger** is "its Paula release's Gate 0" (`SCANLINE_SKELETON_MILESTONE_STATE.md:110`), not the milestone's Gate 0.
- **Origin:** attempt 5's N8 disposition. Revision 5 had a separate "trigger: *Independent Components*' Gate 0" (`git diff 94a9071c 0621ce16`).
- **Why a condition, not blocking:** the parenthetical citation is attached to "both triggers", and the clause after it is not itself cited. If the clause is read as attributed to ADR-0067, the 2026-09-06 ruling would make it blocking.
- **Fix:** "trigger: a consumer of samples by stamp (`0067:533-535`): A-0067-AUDIT's closed-records outcome (its Paula release's Gate 0, STATE:110) or C-0067-CORES's second option; checked first at *Independent Components*' Gate 0 (this ADR's choice)."

**C2 — CONDITION: the R-SK13 closure misquotes its source** (`0069:533`)
- "scope item 3 ('width per store')" is not R0517's text. `R0517_Line_Loop.md:30-32` reads "an `am_memory` write hook recording address, width, value per store".
- Attempt 5's C5 disposition sharpened the attribution.
- Separately, "R0521's half by D1–D2 and D8" omits D5, which is how the models reach the hash.
- **Fix:** quote verbatim with `:30-32`, and cite D5.

**C3 — CONDITION: D5 contradicts itself on what is folded**
- `0069:179` says "the driver **folds** each applied entry".
- `:197-202` and `:208` say "processed", recording "applied or refused" and "a refused or failed insert by its kind and the result".
- Attempt 4's N8 disposition ("processed") is recorded as applied, but `:179` was not changed. This decides what enters group 7 and the common record R0522 inherits.
- **Fix:** "each processed entry (applied or refused)".

**C4 — CONDITION: C-0069-FLD's alternative is not recorded, and Decision 1(a) contradicts the Consequences**
- Attempt 5's C1 offered two fixes:
  - keep the presentation, the pacing and the write-through on `timing.frame`, and put only the port's `field_closed` on FIELD;
  - or disclose the effect.
- The disclosure was chosen, but §Alternatives does not record the split option or its rejection (§7.5).
- Decision 1(a) (`:510-512`) says "the board, the exporter and both schedules agree with the Reference". The Consequences (`:437-446`) say the board departs from the Reference's board image in case (a) (`8aa205e5:guest.c:850-854`).
- **Fix:**
  - add the split alternative with its reason;
  - reword 1(a) to say the board agrees with the golden exporter;
  - name C-0069-FLD in Decision 1 as a Platform Output convention, with its explanation.

**C5 — CONDITION: an exporter obligation of ADR-0066 D3 is left with no disposition**
- **The obligation:** after a `RESET` instruction, "for a title that does, the exporter reproduces the Reference's stamp for that row … so that ε = 0 holds" (`0066:104`). R0518 `denise_process.md:101-103` says the same.
- **The code:** `refexport.c` `on_line` uses `l->vpos`, so it is not implemented. No register row exists.
- **The trail:** Gate 0 research §7 item 8 flagged "the `vpos`-0 stamp". §Amends supersedes R0518 §5's other two clauses only (`:500-502`).
- **Fix:** supersede it, or register it with an owner and the trigger "a title that executes a `RESET` instruction".

**Notes**
- **N1.** The quotation "The Reference build is unchanged" (`:322`, `:331`, `:490`, `:514`) drops "(`am_machine_step`)" (`0068:431-432`).
- **N2.** In `:382-383`, "R0520's exporter … kept for that measurement" now follows the golden sentence. `refexport_new_r0520` serves the cost and the projection, not the golden check. Reword.
- **N3.** The byte-for-byte golden check depends on free-text arguments: `machine db34afe5`, the titles, `--stages` (`golden/*/manifest.txt:2-3`). State the invocation. `src/machine` is identical between `db34afe5` and `8aa205e5`, so the goldens are the Reference's output.
- **N4.** In D6, "fields_closed equal to the on_frame count … in case (a) on both schedules" does not work as a count: on the deferred schedule `on_frame` almost never fires. Align it with D10's "case (a) on both schedules: no count".
- **N5.** D8: the insert log line prints at `refexport.c:217`, before the insert at `:218`, and `medium_id` exists only after a successful insert. Move the line and state the REFUSED form.
- **N6.** D7's reopening trigger (R-SK11) and R-0069-M2 are both owned by the Scanline Skeleton milestone, which closes after R0522. Name successors, or add rows.
- **N7.** The Consequences (`:447`) say "/KBRST is exercised on the host for the first time". R0520's `test_input_port` T3 and T4 already did, through the port. Say "for the first time in an exporter".
- **N8.** D10's sweep omits release document position 8 (`R0521_Exporter_Record.md:135-139`: "key status attached|detached", "ADR-0068 D6 stands"), which D9 contradicts.
- **N9.** R0518 `denise_process.md` §2 (`:55-62`) describes the barrier hash as one sequence. Under D1 that sequence is group 0; declare it.
- **N10.** D1's group 7 row omits `pub_count`. `reference/` also holds `README.md`: the first half of attempt 5's N11 was not applied.

## Overlap with attempts 1–5, and their dispositions
- I checked every disposition against the text. All are applied except:
  - attempt 4's N8, not applied at `:179` (C3);
  - attempt 5's N8, whose rewording introduced C1;
  - attempt 5's C5, whose wording carries C2's misquote;
  - the README half of attempt 5's N11 (N10).
- C4 extends attempt 5's C1. C5 is new.

## Checks that pass
- **Citations verified at HEAD:**
  - `am_machine.c:938, 988-1020, 999-1012, 1014, 1018, 1145-1158`;
  - `am_bus.c:102-107, 1173-1177, 1344-1357, 1353`;
  - `am_drive.c:160, 249, 273, 449, 525, 651, 1008-1024, 1022, 1036, 1039`;
  - `am_chipset.c:7603`; `am_denise.c:1509-1547, 2034, 2113-2137, 2172`;
  - `am_kbd_model.c:106, 315, 334-337, 340, 371-379, 447, 472, 530`;
  - `refexport.c:78-79, 147-155, 185, 194, 215-216, 304`; `refexport.h:21-22`; `oracle_main.c:8-23`;
  - `test_hal_boundary.c:219, 229, 301, 455-456`; `test_line_loop.c:123`; `test_line_loop_serial.c:135`; `test_denise_process.c:251`;
  - `test_disk_drive.c:1279-1292, 1405, 1414, 1417`; `main.c:201, 2467-2530`; `guest.c:774, 858-864`; `guest.h:111`; `am_bus.h:671`.
- **ADR and spec quotations verified:** `0061:609-611`; `0063` D1 and D2 (e); `0063:221`; `0066:104-109`; `0068` D2/D3/D6; `0034:667`; `export_format.md:66-67`.
- **Commit-qualified lines verified:** `8aa205e5:main.c:2261`, `8aa205e5:guest.c:850-854`, `cc18e5df:am_machine.c:880`. The kept exporter's sha256 is `97679bfc…`.
- **Frozen tests:** R0508 `test_refexport` and R0517–R0520 T7, T8, T12, T5, T4 keep their results. `check_input_boundary.sh` (5) still holds. `am_drive_t` grows by 8 with `medium_id` at the end, inside D7.1(e)'s range.

**Verdict: PASS WITH CONDITIONS.** Apply C1–C5; the notes as wanted. A short re-check of the changed text is enough. Gate 3 stays escalated (`gate-new-mechanism-implementation`).

Files:
- /home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md
- /home/francesco/projects/Aminds/docs/adr/0067-paula-output.md
- /home/francesco/projects/Aminds/docs/adr/0066-denise-process.md
- /home/francesco/projects/Aminds/releases/R0517_Line_Loop/R0517_Line_Loop.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md
- /home/francesco/projects/Aminds/releases/R0521_Exporter_Record/R0521_Exporter_Record.md
- /home/francesco/projects/Aminds/SCANLINE_SKELETON_MILESTONE_STATE.md
- /home/francesco/projects/Aminds/tools/refexport/refexport.c

---

## Dispositions (applied in revision 7)

Quotations checked against their sources before writing: `R0517_Line_Loop.md:30-32`, `0067:533-535`, `0068:431-432`, `golden/*/manifest.txt:1-3`, `refexport.c:214-218`.

| # | disposition |
|---|---|
| C1 | Accepted: R-PA1's trigger quoted from ADR-0067 (`:533-535`), A-0067-AUDIT's own trigger stated, the first check at *Independent Components*' Gate 0 named as this ADR's choice |
| C2 | Accepted: R0517 item 3 quoted verbatim (`:30-32`); D5 added to R-SK13's closure |
| C3 | Accepted: "each processed entry (applied or refused)" |
| C4 | Accepted: the split alternative added and rejected with its reason; Decision 1(a) says the golden exporter and names C-0069-FLD as a Platform Output convention with its explanation |
| C5 | Accepted: ADR-0066 D3's exporter stamp obligation registered as R-0069-STAMP (owner the milestone, successor *Independent Components*, trigger a title executing `RESET`) |
| N1–N10 | Accepted: the ADR-0068 D6 quotation with `(am_machine_step)`; the kept exporter for the cost only; the golden invocation stated; D6's count wording aligned with D10; the insert log line after the insert, REFUSED without identity; successors for R-SK11's reopening and R-0069-M2; "for the first time in an exporter"; release document position 8 in the sweep; R0518 §2 declared as group 0; `pub_count` in group 7's row |
