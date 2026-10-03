# ADR-0069 revision 2 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `211e4ba7`; findings formed before reading attempt 1. Recorded verbatim below, followed by the dispositions.

---

# ADR-0069 revision 2: blind Gate 2 Architecture Review, attempt 2

**Recommendation: FAIL.** One BLOCKING finding: three statements whose citations do not support them (§6.4). All three are one-line text fixes. There are also five conditions and twelve notes. The design itself holds: D1–D10 are sound, and attempt 1's blocking finding is fixed correctly by D6's wrap predicate. Revision 3 needs only text corrections, two missing supersessions, one residual decision and register work. Final approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (claude-opus-5-5). Effort is `high`, read from `~/.claude/settings.json` `modelSettings`. The Machine Timing override does not apply: that phase closed on 2026-08-24. No fallback was observed. I edited nothing. Scratch output went to the session scratchpad only.

**Method.** I formed my findings before reading `gate2_blind_review_1.md`. Where they overlap with it, I say so below.

## What is genuinely new

1. **The machine counts its own closed fields.** It uses the bus's wrap predicate (`am_bus_t.fields_closed`). The board's FIELD signal and the exporter's tick move onto it, away from `timing.frame` and `on_frame`.
2. **Driver-supplied data terms enter the barrier hash.** The models' hash and the publication digest are fields on `am_line_t`. This is a new data interface between the machine and the driver.
3. **New drive state is hashed.** The medium's identity (`medium_id`) and a track-write stream become hashed machine state, with a new tap at `am_drive.c:525`.
4. **The hash gets a structure.** It is a chain of groups, group 0 being the continuity group, and an explicit, checked coverage list replaces the `den_*` prefix rule.
5. **A new record format.** AMBAR2, with `oracle barriers` able to name a group and to project group 0 into AMBAR1.
6. **/KBRST in the exporter.** Both exporter builds now perform it, and the grammar gains new events.

**Gate 3 should run escalated** (`gate-new-mechanism-implementation`): this release adds new machine state and a new hash structure.

## Priority order (§7.3) and boundaries

- **Scanline determinism.** It is strengthened: D2 (e)'s state and the publications are now covered.
- **Historical fidelity.** On the host, the field boundary is unchanged. On the board it moves toward the golden's point in the `RESET`-at-226 case.
- **Architectural correctness.** D6 implements ADR-0066 D3's predicate, but the deferred-schedule half of R-SK7 is left open (C1).
- **Performance.** About +6–7 % on the host, inside a +10 % threshold that has no declared failure path (C4).
- **Maintainability.** Improved by the coverage check.
- **Layer responsibility and leakage (§14.2 / §14.3).** No HAL code changes. The watch keeps the HAL from reading bus internals. The exporter reading `m.bus.fields_closed` directly is a tool reading machine internals, which is allowed, but see C3.
- **HAL boundaries (§14.4).** Not touched.
- **State ownership (§15.6).** `fields_closed` is owned by the bus, `medium_id` by the drive, and each model owns its hash function. D10 pins the single write site.
- **Component isolation and hidden coupling (§16.2 / §16.3).** The driver's terms are explicit data and carry no callback. ADR-0068 D2 is kept.

## Answers to questions 1–9

**1. D6 (`fields_closed`).** Yes, it matches `on_frame` on the host in every case:
- **Machine reset.** The reset-only record closes in `am_bus_den_machine_reset_begin`, outside the line-close block, so nothing is counted. The Reference raises no `on_frame` either.
- **A `RESET` instruction in the last line.** If it is anywhere before clock 226, ticks still follow it and `units > 0`. Zero units, and so no count, occur only at (226, CPU).
- **Interlace.** The wrap is `vpos` returning to 0, whether the field has 312 or 313 lines.
- **k-line steps.** The count happens at the wrap clock inside the step, and the observers see it after the step, exactly where `field_done` is seen today.
- **Deferred schedule.** It holds: `enter_one_cck` runs on both schedules.

It equals ADR-0066 D3's predicate in the machine, but the wording is narrower (N1). R0520's frozen T7, T12 and T4, `test_input_port`, and T8's F lines are all unchanged, because none of them has a `RESET` at 226. The one gap is that nothing says what a machine reset does to the counter (C2).

**2. D1, D8, D10.**
- **Group 0** equals R0520's hash by construction (`am_machine.c:999-1012`).
- **AMBAR2's prefix keeps every frozen size check.** I measured it with R0520's exporter: 40 fields give 12,480 barriers, which is exactly the frozen lower bound of 40 × 312 (`test_line_loop_serial.c:135`). With the header record the count reads 12,481, inside [12,480, 12,521]. T8's `(nb−8)%24` and `≥ 8×312` checks still pass.
- **The projection check is valid.** The (frame, vpos, serial) columns are unchanged. The recorded sha256 values come from full titles run with no script. The kept binary's sha256 `97679bfc…` matches, and only `CMakeLists.txt` changed between `fa06b2b9` and the freeze.
- **Byte order and widths** are sound on all project hosts (N10).

**3. D2.**
- **The exclusions are complete.** I checked them against the actual member lists of `am_bus_t`, `am_chipset_t`, `am_cpu_t`, `am_timing_t`, `am_cia_t`, `am_drive_t`, `am_memory_t`, `am_machine_t` and both models.
- **Nothing real is wrongly excluded**, and no bookkeeping field is wrongly hashed.
- **`fields_closed` does not make the hash schedule- or driver-dependent.** It is written only in `enter_one_cck`, on both schedules, and no driver input reaches it.
- **The coverage check is workable** as a header-parsing script. Gate 1 should name the mechanism.

**4. D3 and D4.** Sound. I verified the three writers of `trk[]` (`:273`/`:160`, `:249`, `:525`), and that insert, eject and reset only invalidate the buffer. N5 adds a precondition worth stating.

**5. D5.**
- The data fields set between the two phases are consistent with ADR-0068 D2.
- The publication record is deterministic across runs and paths, because an insert is recorded by `medium_id`.
- The details in N4 are still unspecified.
- It is consistent with ADR-0068 D4 (extended) and D6 (amended).

**6. D7, D9 and R0520's T8.**
- **The k-line fold (D7)** is consistent with ADR-0063 D1 as amended.
- **The grammar (D9)** is sound. The eject fix brings the code in line with R0508's frozen grammar spec, which already admits `<field>[:<line>] disk eject` (`export_format.md:67`).
- **/KBRST's placement** follows ADR-0068 D3's order in both builds.
- **The Reference build has what it needs.** `aminds_reference` has `am_kbd_post_reset`, `am_kbd_reset_asserted`, `am_kbd_model_reset` and `AM_PTR_EV_DEV_STATUS`, and its model sources are identical to `src/machine`'s (empty diff).
- **T8 is unaffected**: it has no reset event, its size check passes, and its frame-only eject still parses.
- One gap: what drives the tick, the field counter and the /KBRST flag in each build is not stated (C3).

**7. Scope.** The R0522 split is consistent with §28.3. The register needs work (C5).

**8. Citations.** I checked every cited `file:line` and clause against its source. Three fail (B1); three minor ones are in N6–N8.

**9. Missing items.** Amendments are in C2, cost in C4, the sweep in N9, tests in N10.

## Findings

### B1 — BLOCKING: three statements whose cited sources do not support them (§6.4)

**(a) D5, ADR lines 161-164.** The ADR says `now_us`, `present_us` and `sync_us` "advance only in `am_kbd_model_tick` by the field constant and survive the model reset (`am_kbd_model.c:334-337, 447`)". The code supports this for `now_us` only:
- `now_us` is saved and restored across the reset (`:334-337`) and is advanced only at `:447`.
- `present_us` and `sync_us` are copies of `now_us`, set at `:106`, `:315`, `:472` and `:530`, and the reset's `memset` (`:335`) zeroes them.
- The conclusion (deterministic) still holds. Attempt 1 stated only the `now_us` part, correctly; revision 2 widened the claim.
- **Fix:** "`now_us` advances only in the tick, by the driver's constant, and survives the model reset; `present_us` and `sync_us` are copies of it, zeroed by the reset."

**(b) D9, lines 247-249.** The ADR says "ADR-0068 D6's first sentence stands" to support "does not use `am_input_port`". D6's first sentence is about attaching the line before the reset (`0068:396`). The claim is actually carried by D6's penultimate sentence (`0068:430`) and by D3's "The exporter keeps its own code for the same order (D6)".
- **Fix:** cite those two sentences instead.

**(c) D6, lines 197-199.** The ADR says the AMBAR stamp is the record's opening stamp "as written since R0517". At R0517's freeze (`9e39f9f7`, `am_machine.c:858`) the code passed `m->timing.frame, m->timing.vpos`: the beam at the boundary, as R0517's spec §5 says. The record's stamp dates from R0518.
- **Fix:** "since R0518 (ADR-0066 D6)."

### C1 — CONDITION: R-SK7 is closed only in part, and the deferred-schedule clause disappears

On the deferred schedule, `on_frame` still fires only from row delivery while the timing is at (0,0) (`am_bus.c:1353`). Ratified ADR-0066 D3 says otherwise:
- "on cores `on_frame` is the bus's wrap";
- "the bus applies the same predicate on cores, where at the wrap the row may not exist yet".

Several other parts of R-SK7 are also left undecided:
- R-SK7's own register row names this clause explicitly.
- ADR-0066 D3 hands ADR-0069 the closure of "the frame hash and the rows file" for a consumer that receives rows after the wrap. R0518's spec §5 says it closes "on the first row of a later frame".
- R-SK7 also lists "lines and samples in stamp order" and "the last line's samples drained at a run's end".

D6 keeps the F lines on `on_frame`, the Register closes R-SK7 whole, and the residual that Gate 0's position 5 recorded was dropped together with R-0069-DEF. Attempt 1's B1 overlaps here, but it did not raise this remainder.

**Fix, one of:**
- **(a)** Raise `on_frame` from the bus's wrap predicate on the deferred schedule, keeping the host's row-then-`on_frame` order, and decide how a late-row consumer closes a field.
- **(b)** Close only R-SK7's field-boundary clause, and carry the rest as a residual with an owner (*Components on Cores*) and a trigger. In that case, list ADR-0066 D3 in §Amends.

### C2 — CONDITION: missing amendments and supersessions (§36.2, §11.1)

- **R0518 `specs/denise_process.md` §5 (frozen).** It says the frame hash and rows close "on the first row of a later frame … the model ticks on `on_frame`". That contradicts both D6 and the code. Supersede it by declaration.
- **R0508 `specs/export_format.md`, "The input script" (frozen).** D9 adds three events and /KBRST to this grammar. Extend it by declaration.
- **ADR-0066 D1's by-name list** of bus-side state that neither `am_chipset_reset` nor `am_bus_reset` touches. Add `fields_closed` to it, and state that `am_drive_reset` keeps `medium_id`. Today a machine reset's effect on the counter is unspecified. If the counter were zeroed, the exporter's after-advance comparison and the watch would misfire after a /KBRST reset.
- **ADR-0066 D6's AMBAR1 sentence** ("AMBAR1's third field and `oracle barriers`' report carry the serial"): it now applies to AMBAR2.
- **ADR-0063 D4 (d)** is listed, but it says nothing about the hash's structure. The intended target is probably D1 (6) or D5.

### C3 — CONDITION: the exporter's structure after D6 and D9 is ambiguous

For each build, state which event drives each of these:
- the F line and `s->field`: `on_frame`;
- the tick and the hook: `fields_closed` in the new build, `on_frame` in the Reference build, which has no counter;
- the /KBRST flag: whatever drives the tick.

D6's bullet "The exporter's field tick keys on `fields_closed`" must be scoped to `RX_NEW_MACHINE`. I recommend the new build observe the counter through `am_line_watch`, which was Gate 0's position 5: one definition of FIELD for both drivers. Also add /KBRST's failure path, matching ADR-0068 D3: if `am_machine_reset` fails, print an ERROR line, run `am_kbd_model_reset`, and break.

### C4 — CONDITION: the cost threshold has no declared failure path

- **The denominator is the Reference's.** "+7 %" is measured against the golden Reference's line time (12.8 µs). Against R0520 (57.7 s, about 14.4 µs a line) it is about +6 %.
- **Call overhead is not in the estimate.** Roughly 230 field-by-field `LH` calls add overhead the per-byte figure does not capture. Also, R0517's measured +2.3 % covers the whole line loop (taps, loop and hash), not the 152 bytes alone (N7).
- **The margin is narrow** and nothing says what happens on a miss.
- **Fix:** pre-declare the fallback now, for example hashing contiguous padding-free runs in one call, or the word-wide hash for groups 1–7 in R0521 itself. State the R0520 denominator.
- **Also:** the Release Document's F1 still says "1.4 % of a host line" (`R0521_Exporter_Record.md:58`), the error attempt 1's C9 fixed in the ADR only.

### C5 — CONDITION: register and decisions

- **R-0069-M2 (§28.3).** Its owner, "R0521 Gate 3 if a test reaches it", would change both exporters' insert path inside R0521 without approval. Either make it a Decision for Francesco, as R-DN7 was, or give it a different owner with a trigger.
- **R-SK13.** Its remainder ("width per store stays recorded") has no owner or trigger.
- **R-PA1.** R0521 is its current owner. At freeze, re-home it to a named milestone (*Components on Cores*, via C-0067-CORES), not "as recorded".
- **R-SK7.** Record the residual from C1.
- **Attempt 1's N6** (the models must be initialised at the same point on board and host, for R0522) was disposed of as "noted", but it appears nowhere in the ADR. Record it in R-0068-BOARD's row.
- **The eject fix** needs no §28.3 approval: it brings the code into line with R0508's spec. Say so.

### Notes

- **N1. The predicate's wording.** ADR-0066 D3 says "a `RESET_INSTR` entry at `hpos` 226"; D6 and the current `reset_at_226` code check only the record's last entry. The predicate that exactly matches `units == 0` is "contains a `RESET_INSTR` at 226". In the machine the two cannot differ: the `RESET` instruction's remaining clocks are charged after `am_machine.c:631`, so no entry can follow it at that clock. A harness writing at the same clock can, though (ADR-0066 D1's 29 extra entries). Use ADR-0066's form and scan back over the entries stamped 226.
- **N2. A failing step at the wrap.** If the chipset tick or the drive fails at the wrap clock, the counter has already moved but `on_frame` never fires. The run ends with ERROR either way; state it.
- **N3. D5 says "No callback runs inside the barriers".** `on_barrier` does (`am_machine.c:1017-1019`). Reword: "no driver callback contributes to the hash".
- **N4. The publication record's details.** Specify:
  - the digest's start value;
  - that the driver accumulates since the last barriers call;
  - the entry for a refused or failed insert, which has no `medium_id`;
  - that events applied before the first advance fold into the first barrier together with the next boundary's (`refexport.c:312-334`).
- **N5. `medium_id` and the medium's bytes.**
  - After an eject, `medium_id` keeps the old value while the presence bit is 0. That is deterministic; state it, or zero it at eject.
  - D3's argument needs a stated precondition: while a medium is inserted, only the drive writes its bytes (ADR-0063 D3).
  - R-0069-M2 breaks that precondition. The hash stays correct only because the insert recomputes `medium_id`.
- **N6. Consequences says the board's tick moves "to where the Reference has always run it".** The Reference's board keyed on `timing.frame` (`frozen-reference` `guest.c:509-520`); only the golden exporter keys on `on_frame`. Reword.
- **N7. Fact 3's attribution.** R0517's +2.3 % measured the whole line loop (R0517 release document :71), not the 152 hashed bytes.
- **N8. Fact 8's quotation.** It joins ADR-0066 D3's fragments out of their order: the `RESET_INSTR` clause comes before the beam-wrap sentence (`0066:104-108`).
- **N9. Sweep additions:**
  - `guest.c:858-864` and `:774`, and the R0475 comment about `last_frame`;
  - `guest.h:111`;
  - `am_bus.h:671`;
  - `refexport.h:49` and the event enum;
  - the Release Document's F1, and its positions 1 and 5, marked superseded.
- **N10. Tests and checks to add:**
  - the watch in case (a): no FIELD although `timing.frame` changed;
  - `fields_closed` across a machine reset, and no spurious FIELD without a rebase;
  - a structure check for /KBRST's placement in the exporter (after the SKIPPED-late line, before the barriers call; machine reset, then model reset), like `check_input_boundary.sh` check (5);
  - `am_line_attach`'s initialisation of the new `am_line_t` fields;
  - a compile-time little-endian assertion, because `LH` hashes native bytes.
- **N11. D7's "Rejected for now".** If the fold is ratified and R-SK11 closes, drop "for now" or give a trigger.
- **N12. `oracle barriers` with mixed record sizes.** State what happens when an AMBAR2 file with groups is compared with one without.

## Attempt 1's dispositions

- **B1 and C1–C9:** applied, apart from the remainders noted here: the deferred `on_frame` (C1), C9's denominator, which was fixed in the ADR but not in the Release Document (C4), and N6, which is not recorded (C5).
- **N1–N5, N7–N9:** applied.

## Gate 2 verdict (a recommendation for Francesco's approval)

**FAIL**, because of B1 only. Before attempt 3:
- correct the three statements in B1;
- apply C1–C5: decide or carry the deferred `on_frame` and the late-row closure; add the five supersessions and amendments; specify the exporter's per-build events; declare the cost fallback; fix the register;
- take the notes as wanted.

D1–D10's substance stands. Attempt 3 can be a short re-check of the changed text.

Files:
- /home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md
- /home/francesco/projects/Aminds/docs/adr/0066-denise-process.md
- /home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md
- /home/francesco/projects/Aminds/releases/R0508_Reference_Export/specs/export_format.md
- /home/francesco/projects/Aminds/releases/R0521_Exporter_Record/R0521_Exporter_Record.md
- /home/francesco/projects/Aminds/src/machine/am_kbd_model.c
- /home/francesco/projects/Aminds/src/machine/am_bus.c
- /home/francesco/projects/Aminds/src/hal/rpi4/guest.c
- /home/francesco/projects/Aminds/SCANLINE_SKELETON_MILESTONE_STATE.md

---

## Dispositions (applied in revision 3)

| # | disposition |
|---|---|
| B1 | Accepted: (a) `now_us` alone advances in the tick and survives the reset, `present_us`/`sync_us` are copies zeroed by it; (b) ADR-0068 D3's and D6's own sentences cited; (c) the stamp "since R0518 (ADR-0066 D6)" |
| C1 | Accepted, option (b): D6 closes R-SK7's field-boundary clause; the deferred `on_frame` and the late-row consumer's closure carried as R-SK7-CORES (*Components on Cores*); ADR-0066 D3 listed in §Amends |
| C2 | Accepted: R0518 `denise_process.md` §5 superseded, R0508 `export_format.md` extended, ADR-0066 D1's list (+`fields_closed`; `am_drive_reset` keeps `medium_id`), ADR-0066 D6's AMBAR sentence, ADR-0063 D4 (d) replaced by D5 |
| C3 | Accepted: per build — F line on `on_frame` in both; tick, hook and /KBRST flag on the watch's FIELD in the new build, on `on_frame` in the Reference; /KBRST's failure path |
| C4 | Accepted: R0520 denominator (+6 %); fallback declared (contiguous runs, same values; then word-wide groups 1–7 as a deviation); release document F1 corrected |
| C5 | Accepted: R-0069-M2 not corrected in R0521 (§28.3), owner the milestone; R-SK13 closed by declaration; R-PA1 re-homed to *Components on Cores* at freeze; R-SK7-CORES; N6 of attempt 1 in R-0068-BOARD's row; the eject fix stated as bringing code to R0508's spec |
| N1–N12 | Accepted: the predicate as "contains" with a scan back; a failing step at the wrap stated; "no driver callback contributes to the hash"; the digest's start, accumulation and failed insert; `medium_id` zeroed at eject, kept at reset, D3's precondition stated; the Consequences wording; fact 3's attribution; fact 8's order; the sweep; the tests and checks; D7's trigger; mixed record sizes refused |
