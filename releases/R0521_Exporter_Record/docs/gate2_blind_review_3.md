# ADR-0069 revision 3 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `c5307f05`; findings formed before reading attempts 1–2. Recorded verbatim below, followed by the dispositions.

---

# ADR-0069 revision 3: blind Gate 2 Architecture Review, attempt 3

**Recommendation: FAIL.** There is one BLOCKING finding. It is a citation that does not carry its claim (§6.4), and the fix is a one-line text change. There are also 8 conditions and 13 notes. The design itself holds: D1–D10 are sound and consistent with ADR-0066 D3 and ADR-0068 D3/D5/D6 as amended. Nothing sends the release back to Gate 0. Attempt 4 can be a short re-check of the changed text. Final approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (claude-opus-5-5). Effort is `high`, read from `~/.claude/settings.json` `modelSettings`. The Machine Timing override does not apply, because that phase closed on 2026-08-24. No fallback was observed. I edited nothing. The one run I made (R0520's `refexport_new`, 40 fields, no ROM) wrote only to the scratchpad.

**Method.** I formed every finding below before opening `gate2_blind_review_1.md` and `_2.md`. Overlap with them is noted at the end.

## What is genuinely new
1. **A field counter the machine owns.** `am_bus_t.fields_closed` is driven by the bus's wrap predicate. The watch's FIELD flag and the exporter's tick move onto it.
2. **Driver-set data terms in the hash.** `model_hash`, `pub_digest` and `pub_count` are fields on `am_line_t`, a new machine↔driver data interface.
3. **New hashed drive state.** `medium_id` and a per-word track-write stream, with a new tap at `am_drive.c:525`.
4. **A structured hash.** An 8-group chain in which group 0 equals R0520's hash, plus a checked coverage list.
5. **AMBAR2** and group-level diagnosis in `oracle barriers`.
6. **/KBRST and three new events in both exporter builds.**

## §7.3 priority order and boundaries
- **Historical fidelity.**
  - No machine behaviour changes.
  - The board's field tick moves only in the RESET_INSTR-at-226 case. That tick is a platform convention, and no title exercises the case.
  - **Scanline determinism**, the constraint above the order, is strengthened.
- **Architectural correctness.** Sound, apart from B1, C1 and C2.
- **Performance.** About +6 % of host time, bounded by a threshold, with a declared fallback. The board's cost is deferred to R0522 (N12).
- **Boundaries touched:**
  - **§14.2:** the watch keeps `bus` internals hidden from the HAL.
  - **§14.4 / §6.3:** the watch's FIELD meaning changes, a HAL-facing interface, through the ADR-0068 D5 amendment. It needs Francesco's ratification, which the ADR asks for.
  - **§15.6:** `fields_closed` has one writer and `medium_id` is owned by the drive. `pub_digest` has two writers: the driver sets it and the machine clears it (C1).
  - **§16.2 / §16.3:** no callback; the terms are explicit data.
- **Is an ADR required (§7.5)?** Yes, and this ADR is it. Its shape (context, alternatives, decision, consequences, register) meets §7.5.

## Findings

### B1 — BLOCKING: D4 cites a rule that ADR-0063 D3 does not contain
- **What D4 says** (ADR:145-147): the medium's later changes reach the hash through the decoded-write stream, which "rests on ADR-0063 D3's rule that while a medium is inserted only the drive writes its bytes".
- **What ADR-0063 D3 actually says** (`0063:116-118`): the medium is owned by the bus process, and "no other process writes them **within a line**". It also places the machine-facing steps, disk insert and eject among them, in the bus process's context at the barrier. It does not say "while inserted", and it does not say "only the drive".
- **Where the rule really is:** ADR-0061 D6, "The medium's exclusive-writer rule. Between insert and eject only the decoder writes `bytes`" (`0061:609-611`), with D1.4 (`0061:120`) and invariant row `0061:828`.
- **Origin:** review 2's N5 suggested this citation.
- **Fix:** cite ADR-0061 D6 and D1.4, and keep ADR-0063 D3 only for the ownership statement.

### C1 — CONDITION: D5's publication digest is ambiguous in three ways
1. **The empty value is defined twice.** "A driver that sets neither leaves group 7 with the zero values" (:161-162) conflicts with "the digest starts at FNV-1a's offset basis" (:180). An exporter that sets the basis for an empty boundary and a board driver that sets nothing would disagree in group 7. That defeats the "common record for R0522".
2. **The field has two writers** (§15.6): the driver sets it, the machine clears it.
3. **A call with no barrier loses entries.** A barriers call can pop only reset-only records (`am_machine.c:1098-1113`, `continue`). The machine then never clears the digest, and the driver's "since the last barriers call" accumulation discards those entries. This is the same defect class as R-DN7.

**Fix:** use `stream_hash`'s pattern (`am_machine.c:938, 1014`):
- `am_line_attach` initialises `pub_digest` to the basis and `pub_count` to 0;
- the driver folds each applied entry into the field;
- the machine resets it only when it hashes it;
- the empty value is (basis, 0) everywhere.

### C2 — CONDITION: nothing carries the group hashes to the exporter
- `on_barrier(ctx, frame, vpos, serial, hash)` (`am_machine.h:450-451`, called at `am_machine.c:1018`) passes only the chained hash.
- D8's 88-byte records need all eight group hashes, and D5 adds no field for them.
- **Fix:** name the channel, for example `uint64_t group_hash[8]` in `am_line_t`, written before `on_barrier`. Add it to D10's attach-initialisation test. If the callback is extended instead, amend R0517's `line_loop.md` §2, which defines the signature.

### C3 — CONDITION: a refused insert changes the medium without reaching the hash
On a second script insert, `medium2` is the inserted medium. `load_file` reads directly into `s->medium2.bytes` (`refexport.c:172-176, 215`). Two things follow:
- **(a) The known case (R-0069-M2):** the load happens before the eject. Here `medium_id` is recomputed at the insert, so the hash still covers the change.
- **(b) An unrecorded case:** a short or failed read overwrites the inserted medium's bytes and returns REFUSED. There is no eject, no insert, no new `medium_id` and no decoded-write entry. D4's completeness claim is false on this path.

Both cases break ADR-0061's ratified invariant (`0061:828`). R-0069-M2's §28.3 reason ("it changes both exporters' insert path") also applies to D9, which changes both exporter builds anyway.

**Fix, one of:**
- correct it in R0521 (load into a scratch buffer, then eject, copy and insert, about five lines) and add it as Decision 2 for Francesco's explicit approval under §28.3;
- or record (b) in R-0069-M2 and qualify D4's sentence.

### C4 — CONDITION: ADR-0061 is not in §Amends
D4 adds a field to `am_drive_t` and changes the insert and eject contracts. The new tap sits in ADR-0061's D5 write branch.
- **D3.1:** the field table needs `medium_id`.
- **D3.2:** the reset mapping needs a `medium_id` row for init, `am_machine_reset` and the RESET instruction (`am_drive_dresb`). D4 states only reset and eject.
- **D6:** insert and eject change.
- **D7.1(b):** its test of every field across the three entry points needs the new field.

**Fix:** list these clauses in §Amends, add the init and DRESB rows, and add the matching tests.

### C5 — CONDITION: frozen specs that change without a supersession
- **R0520 `hal_boundary.md` §4** (:163-172): "The Reference build is untouched", and the loop's description. D9 changes both.
- **R0517 `line_loop.md` §4:** "this release changes no machine structure" and "the drive tap once per sector". D3 adds a per-word tap.
- **R0517 `line_loop.md` §7:** the hash's size (about 120 bytes).
- **Fix:** add all three to §Amends.

### C6 — CONDITION: the size sweep misses the third site
- `tests/machine/test_disk_drive.c:1405, 1414, 1417` asserts `sizeof(am_machine_t) == 1485960` and `sizeof(am_drive_t) == 12840`. D4 and D6 move both.
- ADR-0054 D5, which D10 cites, says "asserted at all three sites" (`0054:617-619`). D10 names only `main.c:201` and `mmu.h`.
- "Predicted then measured" is R0518–R0520 practice (`main.c:195`), not ADR-0054 D5's wording.
- **Fix:** add the test file to the sweep and reword the citation.

### C7 — CONDITION: R-PA1 loses a trigger when it is re-homed
- ADR-0067's R-PA1 (`0067:526-535`) has two triggers:
  - C-0067-CORES's second option (*Components on Cores*);
  - A-0067-AUDIT's closed-records outcome, owned by *Independent Components* (state file :110).
- *Independent Components* comes first in the Roadmap (v2.1 :235-241). ADR:440-442 keeps only *Components on Cores*.
- **Fix:** keep both triggers, or justify dropping one.

### C8 — CONDITION: Gate 4 does not check the golden instrument after D9 changes it
D9 changes the Reference exporter, the tool that produced the golden manifests.
- **Fix:** D10's Gate 4 should show that the rebuilt Reference exporter reproduces `golden/*/manifest.txt` byte for byte on the three titles (§2.3.1).
- This is expected to pass: the three goldens carry 0 E lines.

### Notes
- **N1. Wrong line time.** 57.7 s / 3,744,735 lines is **15.4 µs**, not 14.4. "About +6 %" still holds (+5.8 %). The same error is in the release document's F1 (:58) and came from review 2's C4.
- **N2. Line-number slips.** D6's `am_machine.c:1019` should be `:1018` (the call; `:1019` is the brace). Fact 8's `0066:104-108` should be `:104-109`; the quoted "always close on the wrap" is on `:109`.
- **N3. Fact 9 omits two checks.**
  - It leaves out the count bounds at R0517 `test_line_loop.c:123` and R0518 `test_line_loop_serial.c:135`, which count the header record as a barrier.
  - I measured that they still pass: 12,480 barriers become 12,481 records against a limit of 12,521.
  - Cite them with that margin.
- **N4. `fields_closed`'s width is unstated.** State `uint64_t`, which matches "+16 bytes", and give the watch member's new name and width (`am_machine.h:505-508`).
- **N5. "Case (a)" is undefined in the ADR** (D6, D10). It is defined only in the release document's F5. Define it inline.
- **N6. Group 4 vs D2.** Group 4 says "every field of `am_cia_t`", but D2 excludes `initialized`. Reword.
- **N7. D9 vs D6.** D9 says "the F block sets a field-close flag", but in the new build D6 sets it from the watch's FIELD flag. Align the wording.
- **N8. Two exclusion reasons need detail.**
  - `den_tick_phase` is 0 outside `am_chipset_tick`.
  - `den_hpos` reaches the hash through the entry stamps (`am_chipset.c:34-44`).
  - `am_disk_medium_t.generation` is written by the machine (`am_drive.c:448`); list it with its reason.
- **N9. ADR-0063 D2 (e) amendment.** Quote the text being replaced: "(its SHA on insert, a marker on eject)".
- **N10. The cost fallback is open-ended.** Fallback (2)'s "word-wide hash" is not named, and there is no terminal branch if (2) also misses +10 %. Name it, or return that choice to Francesco.
- **N11. /KBRST placement.** The Reference exporter takes /KBRST at the step boundary. The Frozen Reference board image takes it inside `on_frame`, mid-step. Record this in Consequences.
- **N12. Board cost.** "Board images pay no hash" is true for R0521 only. R0522 will hash on a board where R-DN6 has already fired; say so.
- **N13. `oracle barriers` refusals.** It should also refuse a differing version or group count, not only a differing record size.

## Overlap with attempts 1–2, and whether their dispositions were applied
- **Attempt 1:** all of B1, C1–C9 and N1–N9 are applied. I checked the 32-byte prefix, the data fields, the coverage list, the publication record, /KBRST's placement, the size sweep and the threshold. My N3 confirms its claim about the count bounds with a measurement.
- **Attempt 2:** all of it is applied. The B1 (a)–(c) text was checked against the sources. Three of its dispositions introduced findings here:
  - its N5 supplied the ADR-0063 D3 citation (my **B1**);
  - its C4 supplied the 14.4 µs figure (my **N1**);
  - its C5 proposed the R-PA1 re-homing (my **C7**).

  Its N4 wording ("accumulates since the last barriers call") also contributes to **C1**.
- **New in this attempt:** B1, C1–C6 and C8; C7 is new as a dropped trigger.

## Gate 2 verdict (a recommendation for Francesco's approval)
**FAIL**, because of B1 alone. Before attempt 4:
1. Fix B1's citation.
2. Apply C1–C8: the digest's semantics, the group-hash channel, the insert path (fix or record), the ADR-0061 amendments, three supersessions, the third size site, R-PA1's triggers, and the golden-reproduction check.
3. Take the notes as wanted.

Gate 3 stays escalated, as the ADR states.

Files:
- /home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md
- /home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md
- /home/francesco/projects/Aminds/docs/adr/0063-scanline-barrier-and-merge.md
- /home/francesco/projects/Aminds/docs/adr/0067-paula-output.md
- /home/francesco/projects/Aminds/docs/adr/0054-denise-deferred-quiet-run.md
- /home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/specs/hal_boundary.md
- /home/francesco/projects/Aminds/releases/R0517_Line_Loop/specs/line_loop.md
- /home/francesco/projects/Aminds/tests/machine/test_disk_drive.c
- /home/francesco/projects/Aminds/tools/refexport/refexport.c
- /home/francesco/projects/Aminds/src/machine/am_machine.c
- /home/francesco/projects/Aminds/releases/R0521_Exporter_Record/R0521_Exporter_Record.md

---

## Dispositions (applied in revision 4)

| # | disposition |
|---|---|
| B1 | Accepted: D4 cites ADR-0061 D6's exclusive-writer rule (`0061:609-611`) and D1.4, ADR-0063 D3 only for ownership |
| C1 | Accepted: `pub_digest`/`pub_count` follow the write stream's pattern — initialised at attach to (basis, 0), folded by the driver, reset by the machine only when hashed; one empty value for every driver |
| C2 | Accepted: `group_hash[8]` in `am_line_t`, written before `on_barrier`; the signature unchanged |
| C3 | Accepted, record option: case (b) added to R-0069-M2; D4's sentence qualified (not corrected in R0521, §28.3) |
| C4 | Accepted: ADR-0061 D3.1, D3.2 (init 0, kept by `am_machine_reset` and DRESB, zeroed by eject), D6, D7.1(b) in §Amends; the `medium_id` test across the three entry points |
| C5 | Accepted: R0520 `hal_boundary.md` §4, R0517 `line_loop.md` §4 and §7 superseded |
| C6 | Accepted: `test_disk_drive.c` as the third size site; "predicted then measured" attributed to R0518–R0520 practice |
| C7 | Accepted: R-PA1 keeps both of ADR-0067's triggers |
| C8 | Accepted: Gate 4 shows the rebuilt Reference exporter reproducing the three golden manifests byte for byte |
| N1–N13 | Accepted: 15.4 µs (5.8 %); line numbers; fact 9's count bounds with the measured margin; `fields_closed` `uint64_t`, the watch member `fields`; case (a) defined inline; group 4 wording; D9's flag aligned with D6; `den_hpos`, `den_tick_phase`, `generation` reasons; ADR-0063 D2 (e) quoted; fallback (2) named and a terminal step returning to Francesco; the /KBRST place difference in Consequences; R0522's board cost stated; `oracle barriers` refuses differing version or group count |
