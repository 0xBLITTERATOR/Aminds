# ADR-0070 revision 4 — blind Gate 2, attempt 4

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-04 against the ADR at `87f30bd8`; findings formed before reading attempts 1–3. Recorded verbatim below, followed by the dispositions.

---

**Recommendation: FAIL.** One finding is blocking, and it takes a one-sentence fix. There are also six conditions and eight notes. The design itself holds: the board's state at every compared barrier equals the host replay's by construction, except where the transport or the tool is mis-specified (B1, C1). Approval is Francesco's.

I ran as `gate-architecture-review` on its frontmatter default, Opus (`claude-opus-5-5`), at effort `high` (`~/.claude/settings.json` → `modelSettings`). The Machine Timing override does not apply, because that phase closed on 2026-08-24. No fallback was observed and I edited nothing. I formed my findings before reading attempts 1–3.

## What is genuinely new

1. **The first board-side barrier hash.** A line is attached in `guest_run_kickstart`, barriers are called after every boundary callback, and the result leaves the board as one fold per field.
2. **A change to a ratified HAL unit.** ADR-0068's input port gains a record sink (§6.3, §14.4), and the sink is compiled into every image.
3. **A transport contract.** It defines the `[BH]`, `[BI]`, `[BK]` and `[BM]` lines, a 512 KiB buffer, and the rule that the sink never blocks while `ks_drain` waits.
4. **A replay path.** The capture becomes an exporter script. A `src/hal` record unit is linked into `tools/`, and the exporter's event cap is lifted in both builds.

No machine state is new and `src/machine` is unchanged. An ADR is required, because the release changes a ratified HAL interface, amends ADR-0068 and ADR-0069, and supersedes frozen R0520 spec clauses. ADR-0070 is that ADR.

## Priority order and boundaries

**§7.3, v2.1 order** (`Manifest_v2.1.md:1015-1022`):
- Scanline determinism, which stands above the order, is the thing being measured.
- Architectural correctness: sound apart from B1 and C1.
- Performance: protected, because the hash is confined to a diagnostic image.
- Readable text `[BI]` lines are traded against bandwidth, and the trade is declared.

**Boundaries:**
- **§14.2:** respected in substance; see N1 on `watch.fields`.
- **§14.3:** not touched.
- **§14.4 / §6.3:** touched by the sink, which is declared.
- **§15.6:** ownership of the line, `model_hash` and `pub_*` is named. Machine state is untouched.
- **§15.7:** named. The input refusals caused by waits are disclosed in R-0070-TX, and machine determinism holds.
- **§16.2 / §16.3:** the sink is an explicit callback, and the kind codes are pinned by a static assertion.

**Construction checked against the code.** These all match between board and exporter:
- the boundary order (tick, hook, events, recovery, /KBRST, `model_hash`, barriers): `am_input_port.c:185-259` against `refexport.c:407-461, 497-502`;
- the initial state (init, ROM, attach, reset, insert, models): `guest.c:777-830`, `main.c:1864-1940`, `refexport.c:343-381`;
- /KBRST at vpos 0, with no `[BK]` needed;
- refusals and recovery: they are ordinary records, and refused pushes never reach a model;
- the pub-fold layout (R0521 rendering R2);
- `medium_id`, which is FNV-1a 64 (`am_drive.c:1038-1049`);
- no `float` or `double` in `src/machine` outside comments.

## Findings

### B1 — BLOCKING: D6's script rule contradicts D4, and its "vouched" property cannot be met

- D4 (`0070:109`) says the tool "truncates the script there", at the first `[BK]`.
- D6 (`0070:153`) says the script is "exactly the `[BI]` lines before the `[BH]` line of index n, each vouched for by its field's `bi_count`/`bi_digest`". Here n counts the complete `[BH]` lines before the first `[BK]`.

**With a `[BK]`.** `[BH]` n is emitted after the `[BK]`, so D6's script includes the `[BK]` boundary's own `[BI]` lines and the ones after it.
- In case (a), and after /KBRST at vpos > 0, those keys rewind. The exporter then refuses the whole script ("out of order", `refexport.c:333`), and the tool cannot print its specified "PASS over n fields, stopped at `[BK]`" (`0070:156`).

**Without a `[BK]`.** `[BH]` n does not exist, so D6 takes every `[BI]` line.
- That includes trailing lines that no `[BH]` vouches for, so the clause "each vouched for" cannot hold.
- It also includes a line cut off when the capture ends. A malformed line is an error (D5), so the run fails.

**Origin.** Attempt 3's C3 fix read "before the `[BH]` line of index n (and before the first `[BK]`)". The revision 4 disposition dropped the parenthesis but kept "all vouched for". This is the recurring defect class: a disposition claiming a property its rule does not deliver.

**Fix.** The script is exactly the `[BI]` lines that precede `[BH]` n−1. Each of them is vouched by `[BH]` 0..n−1, and all of them precede any `[BK]`. This is sufficient:
- every event that can affect field n−1 is applied at a boundary at or before field n−1's last barrier;
- the `[BI]` lines of that boundary are emitted before its barriers call;
- `[BH]` n−1 is appended after that call or a later one.

Also define n as the length of the run of valid `[BH]` indices starting at 0, with any invalid `[BH]` line before it reported as damage. Then align D4's sentence with this rule.

### C1 — Losing a `[BK]` line cannot be detected and yields a false FAIL; the full-buffer rule covers only `[BI]`

- A `[BK]` line is "not part of the script" (`0070:109`), and it is in neither `bi_count` nor any check.
- The full-buffer rule (`0070:125-129`) defines only the sink's drop. A `[BK]` or `[BH]` line that meets a full buffer has no defined behaviour, and a garbled `[BK]` on the wire is invisible.
- Losing the `[BK]` of a step that crossed two field wraps leaves every later event keyed one field ahead of `s->field` (fact 5). The host then applies those events a field late, which is a false divergence. D6 classes a FAIL as a blocking defect (`0070:157`).
- "Flags the field's `[BH]` line" names no column in D4's format (`0070:99`).

**Fix:**
- Count and digest `[BK]` lines into the next `[BH]` line, either as part of `bi_count`/`bi_digest` or as a separate `<bk_count>`.
- Give `[BH]` and `[BK]` lines reserved headroom so they are never dropped, or declare the capture damaged from the drop onward.
- Either define the flag column or delete the phrase.
- Optionally, have the tool also refuse a compared window whose status lines show `bh_drops` > 0.

### C2 — D7's cost is a cross-image comparison inside R0460's standing image-level variance

- D7 (`0070:163`) states the hash cost as the difference between the bench image and `r0522-hash`, two different images, and expects +5–7 %.
- The register keeps R0460's "~6.3 % image-level variance … OPEN as a standing uncertainty on every cross-image performance figure" (`PLATFORM_OUTPUT_MILESTONE_STATE.md:99`; ADR-0057 D5 row 1, whose trigger is "any cross-image performance comparison").
- So the stated cost is the same size as the known uncertainty, and the ADR does not mention it.

**Fix:** state the cost as measured ± R0460's variance and cite the row. Alternatively, measure inside one image: `r0522-hash` with hashing switched off at boot, so the layout is identical.

### C3 — Claims derived from fact 5 that fact 5 itself, or the code, does not carry

- **D5** (`0070:140-141`): "the event key stays `s->field`, which equals the board's field count (fact 5)". Fact 5 (`0070:36`) says the two agree except after a step that crosses two field wraps.
- **Alternatives** (`0070:215`): "keying on the watch would change both exporter builds' event key". The Reference build has no watch: `am_line_watch_t watch` exists only under `RX_NEW_MACHINE` (`refexport.c:90-95`), and `reference/` predates R0520. In the same sentence, "for a case no title exercises" carries no evidence.
  - R0521's T7 counts `on_frame` calls, which a step crossing two wraps leaves equal to `fields_closed`.
  - The only measured maximum step is 68,241 CCK, on Kickstart 1.3 (`0056:74`).
  - Both claims were introduced by attempt 3's B1 disposition.

**Fix:**
- D5: "equals it up to the first step that crosses two field wraps, where D4's `[BK]` stops the comparison".
- Alternatives: "would change the new build's key and its frozen E-line behaviour". Either drop "no title exercises" or measure `max_step_cck` on the three titles.

### C4 — The mouse exclusion has no register row

- R-0068-BOARD closes "with the note that … the mouse [was] not compared" (`0070:258`), but no row carries an owner or trigger for comparing the mouse.
- Workbench 1.3, which is in the acceptance set, is driven by the mouse.

**Fix:** add an R-0070-MOUSE row. Owner: the milestone, successor *Independent Components*. Trigger: the first board comparison of a mouse-driven title, or a sitting whose question needs the mouse. Remedy: the binary `[BI]` encoding from the Alternatives, or a sitting with rate-limited mouse use.

### C5 — Register and Status text

- **R-0070-KV** (`0070:265`) still lists only "/KBRST on a multi-line step, case (a)". Attempt 3's B1 disposition says it was widened, but only Decision (d) (`0070:253`) was. Add the step that crosses two field wraps.
- **The Status line** (`0070:3`) lists the amendments to ADR-0068 as "D3, D4, D8 check (6), C-0068-Q". §Amends (`0070:233`) also amends ADR-0068 D5, for the swap refusal. Add D5 to the Status line.

### C6 — Specify the record's result field

D3 (`0070:81-83`) says "the entry point's return value", but R0521 rendering R2 folds a `uint32_t` with 0 for applied and 1 for refused. `am_kbd_post_event` and `am_pointing_post` return `true` when the event is applied (`refexport.c:227-236`). If the boolean is recorded literally, every event diverges.

**Fix:** "result = 0 when the entry point returned true or is `void`, 1 when it returned false (R0521 R2)". T7(a) should assert it.

### Notes

- **N1.** §14.2: `guest.c` reads `am_line_watch_t.fields`, the documented copy of `bus.fields_closed`, which the header says the HAL must not read directly (`am_machine.h:538`). This is the right value: a FIELD-flag counter would miss steps that cross two wraps. Either state it as the sanctioned channel, or add an accessor and drop "the machine gains no API" (`0070:71`). ADR-0069 D4 set the accessor precedent.
- **N2.** D9's "the same result with the option ON and OFF" (`0070:195`) cannot be shown by source-level guards (`check_input_boundary.sh:56-57` strips comments, not `#if` blocks). State that the guards pass on the source with both branches present. Check (3)'s `N_FLD == 1` forbids duplicating `on_field` under `#if`.
- **N3.** "As ADR-0056 requires of every wait the HAL owns" quotes ADR-0056's Context (`0056:69`). Cite D7 (`0056:443-446`), with ADR-0059 D3.2 as precedent. The one-field re-anchor threshold is ADR-0059 A3.2(4) (`0059:1484-1491`), not D3.
- **N4.** Fact 5's citation `refexport.c:463-467` shows the check of the flag. The flag is set at `:147` and `s->field++` is at `:484`; cite all three.
- **N5.** D9 should include source checks that `guest.c` captures the key before `on_field`/`on_boundary` and emits `[BK]` by both rules. T3 runs a host model of the board's loop; only these checks tie the real `guest.c` to that model.
- **N6.** Say whether a damaged field k still allows comparing the fields before k. With B1's rule, every field up to the last good `[BH]` is vouched, and the 3,000-field closure could otherwise be lost to a single late drop.
- **N7.** The halt paths flush the TX ring (`guest.c:851, 896`) but not the RAM buffer. Drain the buffer before halting, or state that its contents are lost.
- **N8.** D2 places the attach "between `am_memory_load_rom` and `am_machine_reset`". In `guest.c:785-788` both calls sit in one `if` expression, so Gate 3 must split it. This is not a defect, just a pointer.

## Frozen artifacts, owners, §28.3

- **Frozen tests and instruments:**
  - The NULL sink leaves R0520's `test_input_port` and `test_hal_boundary` unchanged.
  - R0521's suites do not pin the fold's layout (confirmed). T7(b) supplies that guard.
  - No test depends on the 4,096 cap. `export_format.md` states no cap.
  - The golden reproduction is unaffected, because the goldens have no script.
  - The supersession of R0520 §2 (all images) and §3 (the hash image) is declared, and so is the amendment of check (6).
- **Owners and triggers:** concrete, except the mouse (C4) and R-0070-KV's text (C5).
- **§28.3:** one objective (R-0068-BOARD). R-0069-M2 and swaps are correctly left out.

## Overlap with attempts 1–3, and how their dispositions were applied

- **Applied correctly:** attempt 3's C4, C5, N1–N8 and N10–N12, and C6 apart from R-0070-KV's text. Attempt 2's B1 (T7) and C2–C3, C5–C8. Attempt 1's B1–B2. Every citation I checked file by file holds (list below), apart from the imprecisions in N3 and N4.
- **Applied, but carrying a defect:**
  - Attempt 3's C3 lost "and before the first `[BK]`" and claims a vouching it cannot deliver (B1).
  - Attempt 3's C2 left `[BH]`/`[BK]` drops undefined and a flag with no column (C1).
  - Attempt 3's B1: R-0070-KV was not widened (C5), D5 was not updated, and the re-reasoned alternative introduced a claim the code contradicts (C3).
  - Attempt 2's C9 added the mouse note without a residual row (C4).
- **New in this attempt:** C2 (R0460's variance), C6, and the undetectable loss of a `[BK]` line in C1.

## Verdict (recommendation for Francesco's approval)

**FAIL**, on B1 alone. Its fix is one sentence in D6, aligned in D4. Apply C1–C6 in the same revision 5:
- C1 and C2 change what is built or measured;
- C3–C6 are text changes.

Nothing sends the release back to Gate 0. Final approval rests with Francesco.

Citations checked file by file and found to hold: `guest.c:788`; `am_input_port.h:81`; `am_input_port.c:29`; `uart0.c:189-200`; `refexport.c:234, 329-330, 333`; `am_bus.c:109-114`; `main.c:1823`; `0063:154-155`; `0066:96` ("a legal program"); `export_format.md:54-80`; `gate0_research.md:40`; `gate4_sitting2.md:36`; R0521 rendering R2; R0521's T7 (400 fields, no reset); §17.8's three quotations; ADR-0068 D5's and R0520 §3's swap clauses; ADR-0069 D5's "R0522 decides".

Main files read:
- /home/francesco/projects/Aminds/docs/adr/0070-board-hash-against-host-run.md
- /home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md, /home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md, /home/francesco/projects/Aminds/docs/adr/0063-scanline-barrier-and-merge.md, /home/francesco/projects/Aminds/docs/adr/0056-audio-dma-delivery.md, /home/francesco/projects/Aminds/docs/adr/0057-image-layout-policy.md, /home/francesco/projects/Aminds/docs/adr/0059-sd-storage-path.md
- /home/francesco/projects/Aminds/tools/refexport/refexport.c, /home/francesco/projects/Aminds/src/hal/am_input_port.c, /home/francesco/projects/Aminds/src/hal/rpi4/guest.c, /home/francesco/projects/Aminds/src/hal/rpi4/main.c, /home/francesco/projects/Aminds/src/hal/rpi4/uart0.c, /home/francesco/projects/Aminds/src/machine/am_bus.c, /home/francesco/projects/Aminds/src/machine/am_machine.c
- /home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/specs/hal_boundary.md, /home/francesco/projects/Aminds/releases/R0521_Exporter_Record/docs/gate3_implementation_notes.md, /home/francesco/projects/Aminds/tests/check_input_boundary.sh
- /home/francesco/projects/Aminds/PLATFORM_OUTPUT_MILESTONE_STATE.md (row at :99), /home/francesco/projects/Aminds/SCANLINE_SKELETON_MILESTONE_STATE.md
- /home/francesco/projects/Aminds/releases/R0522_Board_Hash/docs/gate2_blind_review_1.md, _2.md, _3.md

---

## Dispositions (applied in revision 5)

New facts checked before writing: the 6.3 % image-level variance at `PLATFORM_OUTPUT_MILESTONE_STATE.md:70-76` and `0057:91` (the reviewer's `:99` names a different row); `0056:73-76` (68,241 CCK, Kickstart 1.3); `0056:443-446`; `0059:1484-1491`; `refexport.c:147`, `:484`; `am_machine.h:536-540`.

| # | disposition |
|---|---|
| B1 | Accepted: the script is exactly the `[BI]` lines preceding `[BH]` n−1, n the run of valid `[BH]` lines from 0 with no `[BK]` among what they vouch for; the sufficiency argument stated; D4's sentence aligned |
| C1 | Accepted: `[BK]` lines counted (`bk_count`) and digested into the next `[BH]`; a 64 KiB reserve for `[BH]`/`[BK]`, which are never dropped; the `<drops>` column defines the flag |
| C2 | Accepted: the stated cost carries R0460's 6.3 % image-level variance, cited at its actual lines |
| C3 | Accepted: D5's sentence bounded by the two-wrap case; the alternative's claim corrected (the Reference build has no watch) and "no title exercises" replaced by what is measured (68,241 CCK on Kickstart) |
| C4 | Accepted: R-0070-MOUSE added |
| C5 | Accepted: R-0070-KV lists the two-wrap step; ADR-0068 D5 in the Status line |
| C6 | Accepted: the result field 0 for true or `void`, 1 for false (R0521 R2); T7(a) asserts it |
| N1–N8 | Accepted: `watch.fields` stated as the sanctioned channel; the guards' source-level reading; ADR-0056 D7 and ADR-0059 A3.2(4) cited; fact 5's three exporter lines; source checks on the key capture and `[BK]`; a damage at field k leaves 0..k−1 comparable; halt paths drain the buffer; the attach's `if` split noted for Gate 3 |
