# R0544 - the next correct step of *Components on Cores* (Gate 0): the acceptance reading and the closure audit, or a further placement

**STATUS: GATE 2 ATTEMPT 1 DONE 2026-10-15 (blind, Sonnet 5.5): PASS WITH CONDITIONS (C1-C7, notes N1-N7, no BLOCKING; `docs/gate2_review_attempt1.md`); GATE 1 REVISION 1.1 WRITTEN the same day (Sonnet 5.5, Gate 1 author's role): all seven conditions and the notes applied, every change marked `[rev 1.1: ...]` in `docs/adr_0083.md`, `specs/cores_acceptance.md` and `docs/a_q1_domande.md` (rebuilt, PRONTA: ready to show, new real questions A-Q2 (when the acceptance sittings are made; recommended: defer to R0546's final image) and A-Q3 (how E-PRES-FULL's weakening is applied)); next: Francesco's answers to the Italian page (or a Gate 2 attempt 2 if he asks), then ratification. Earlier, GATE 1 WRITTEN 2026-10-15 (Sonnet 5.5): ADR-0083 draft (revision 1, PROPOSED), `specs/cores_acceptance.md`, `docs/prototype/`, `docs/a_q1_domande.md` (to be shown only after Gate 2); next Gate 2, blind. His message of 2026-10-15, "R0510-B: riapri come R0546, prima della chiusura.", supersedes Q7 (a): R0510-B is release R0546, after R0544 and before the milestone's closure. Earlier: GATE 0 WRITTEN 2026-10-14 (Sonnet 5.5, `claude-sonnet-5-5`), questions to Francesco (Q1-Q9). DEPENDS ON R0543's SITTING** (Francesco's, 2026-10-14): written assuming R0543 merges (tier 1, or tier 2 he accepts, and no adverse report on picture or sound); what changes if it does not is in `docs/gate0_research.md` section 7 and in Q2. The seventh release of *Components on Cores* (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`, ledger row R0544), on `main` at `6058ccc7`. **Gate 0 is research only:** no `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt`, `reference/`, `docs/adr/`, Manifest or Roadmap change; R0543's branch and `releases/R0543_*` untouched; nothing committed, pushed or tagged; nothing run on the board; no build, no new measurement, no scratch directory. Evidence: `docs/gate0_research.md` (cited "G0 section n"), `docs/sources/verify_quotes.sh` (**98 checks**, "ALL QUOTATIONS PRESENT"), `docs/q_domande.md` (plain Italian).

## Release definition (Manifest section 28.3), for the recommended option

- **Objective.** Read the milestone's acceptance ("the Oracle passes on host and board; the speedup is measured in board units against the Frozen Reference baseline", Roadmap v2.1 `:310`) from the shipped cores image and the evidence the milestone already holds, close the obligations that are due at closure (E-PRES-FULL's expiry, the Oracle's board coverage of the acceptance set), and propose the closure audit. **No component is placed.**
- **Expected outcome.** ADR-0083 ratified; a reading script that prints ADR-0079 D7.5's table for the shipped image against the Reference (floors where F is paced, no figure where R is paced); the board Oracle for the acceptance set read (the two remaining titles' hash boots, or the *State of the Art* reading accepted as the board's); E-PRES-FULL disposed; the closure audit written as the proposal Francesco decides.
- **Affected subsystems.** Documents, one reading script, build recipes for two hash images (a diskette name each); no `src/`.
- **Excluded.** Any placement (presentation, Paula's output, the HAL halves); the GIC; the prefetch measurement; R0510-B; an unpaced harness; the SIMD and GPU milestones; the Roadmap and the Manifest (his).
- **Validation expectations.** Host: the reading script's `--selftest` and a second reader on R0540's and R0543's captures; the frozen checks unchanged. Board: **Bare-Metal Target Validation by Francesco alone** (CLAUDE.md): the hash boots; the session stops and hands off there.
- **Creation criteria (section 28.3):** a milestone-level acceptance decision; a ratified reading reopened by annotation (ADR-0072 Q4, ADR-0079 D10); new acceptance evidence.

## Result of Gate 0 (details and evidence: `docs/gate0_research.md`)

1. **The acceptance is two measurement obligations; neither asks for another placement** (G0 2). "Allocation is an implementation decision per release ... decided from the Reference's profiles and the barrier cost" [read].
2. **(a) A further placement is worth at most about 5 % of core 0's line and moves no title's `ratio`.** Core 0 holds, after Denise, the bus process 75.5 k of `T_P` about 80.6 k (94 %), presentation 3.9-4.3 k, Paula's output 0.4-0.5 k, the HAL halves 0.5-0.65 k (4.4 k on *Workbench 1.3*, a drain cadence). All three moved: R0538's g4, `T` 76.4 k. The governor holds a faster machine at `ratio` 100 (G0 3.1, 3.4). [read, computed]
3. **The write side does not call for presentation beside Denise.** ADR-0079 D1.5's condition ("if the 3,680-byte rows are costly to bring back") is not met: merge wait 0.35 ms in a 5 s window at worst, wrap wait 0.075 ms, `l1d` per line on core 0 lower with the cores, core 1 at 49 % duty (G0 3.3). [read, computed]
4. **If R0543's prediction holds, nothing is below real time on the three titles** (margin 16 % on the heavy phase; 24-28 k on the valid *State of the Art* K windows; *Workbench* not measured with cores) (G0 3.4).
5. **The speedup the ratified rule will print is small and honest:** *Capricorn One* heavy phase a floor of 100 / 95.75 = **1.044**; *State of the Art* about 1.00 on 3 windows; *Workbench 1.3* no figure (R paced in 35 of 35). The unpaced capacity is *State of the Art*'s milestone's, in the Roadmap's words. A context line in cycles (K's `T_P` 80.5 k against the Reference's `T_R` 101.5 k, 1.26, two images) may be printed, labelled, never as the figure (G0 4.1). [read, computed]
6. **Two obligations nobody has met:** the board Oracle with cores covers *State of the Art* alone (3,141-3,168 fields, ADR-0079 D11 (b)'s design) against an acceptance set of three titles (G0 4.2); E-PRES-FULL "expires at *Components on Cores*", read "by the milestone's closure" (G0 5.1). `pres_inline` is 0 on every capture; the peak is 199-200 of 512 rows.
7. **(c)'s candidates have no trigger fired:** R-SMP-PREFETCH (needs `T` above about 90 k, read 80.6 k), G-GIC (no placement needs an interrupt), R0510-B (his, needs presentation on a core; the one non-speed reason to place it) (G0 5).
8. **Recommendation, not a decision: option (b)** (G0 6.2): R0544 = the acceptance reading and the closure audit; ADR-0083; no `src/`; Sonnet. The point against it, stated: the milestone would close with presentation and the HAL halves on core 0 although the Roadmap lists them as candidates; and R0510-B stays parked.
9. **Escalation decision, once (rule 13): none for (b), Gates 0-5 on Sonnet; Fable only for a named Gate 4 finding.** If (a) is chosen: Gates 2-3 on Opus (a new cross-core mechanism, ADR-0072 reopened), as R0542 (G0 8).
10. **Both protocol families applied** (G0 section 1): the search table, the not-read list, the source weighting.

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** - research | **DONE 2026-10-14**; questions to Francesco; **depends on R0543's sitting** | Sonnet 5.5 | `docs/gate0_research.md`, `docs/sources/` (`verify_quotes.sh` 98), `docs/q_domande.md` |
| 1 - specification + ADR-0083 draft | **DONE 2026-10-15** (his answers and R0543's merge in hand; his R0546 message applied) | Sonnet 5.5 (rule 13: no escalation, G0 8) | `docs/adr_0083.md`, `specs/cores_acceptance.md`, `docs/prototype/` (PROTO), `docs/a_q1_domande.md`, `docs/sources/verify_quotes_gate1.sh` |
| 2 - review (blind) and ratification | **attempt 1 DONE 2026-10-15: PASS WITH CONDITIONS, applied as rev 1.1**; ratification by Francesco next; reopens ADR-0072 Q4 (a weakening, A-Q3), so a real Gate 2 | Sonnet (a recorded deviation from the agent's Opus default, as R0539 and R0543), unless he asks otherwise | |
| 3 - acceptance tests and implementation | not started: the reading script, the two hash-image recipes, the run sheet | Sonnet | |
| 4 - validation | not started; the board part is **Francesco's alone** | Sonnet (Fable only for a named finding) | |
| 5 - freeze, with the closure audit *draft* (the audit itself is put to him after R0546) | not started | Sonnet | |

## How R0544 interacts with R0543's outcome

| R0543's sitting reads | R0544 |
|---|---|
| tier 1, picture and sound as usual | proceeds as recommended; R0543's C captures are the F side |
| tier 2, he accepts | proceeds; the closure audit records R0543's tier-2 reason; if the shortfall is in windows presentation or the drain would cover, option (a) enters the question |
| tier 2 not accepted, tier 3, or a stop | **does not start as recommended**; the finding is the first release (`gate-deep-investigation` for the named finding); a placement only if the finding says a piece of core 0's line is the cause |
| an adverse report on picture or sound | not a performance question; the likely first release is a board Oracle for the shipped image (R-C-OUTPUT), which Q7 of R0543 declined while no such report existed |

## Questions for Francesco

Each has its explanation and a recommendation; `docs/q_domande.md` has them in plain Italian with a line to copy. The recommendations are the session's, not decisions.

**Q1 - The direction.** (a) a further placement now (presentation, with or without Paula's output and the HAL halves, on core 1 or core 2); (b) the milestone's acceptance reading and closure audit, no placement; (c) something else (R0510-B alone, the prefetch measurement, the GIC). **Recommendation: (b).** Reason: it answers the acceptance as written; the data give (a) a ceiling of 5 % and no effect on any `ratio` the governor already holds at 100; the write-side condition ADR-0079 attached to presentation-beside-Denise is not met; (a) costs two releases and reopens ratified text; (b) does not foreclose (a): five triggers (G0 6.3) would open it.

**Q2 - The dependency on R0543.** R0544 starts only if R0543 merges (tier 1, or tier 2 you accept, and your statement that picture and sound were as usual). If not, the first release is the finding, not this. Yes? **Recommendation: yes.** Reason: without the merge the shipped image is not the cores image, so there is no C to read against the Reference; ADR-0082 D3 and your own rule say the same.

**Q3 - Which captures give the speedup.** (a) reuse R0540's six captures (the Reference side, 2026-10-11) with R0543's C captures (2026-10-14): no extra boot; (b) a fresh sitting with new R boots beside C boots (three R boots, about 20 minutes, an estimate). **Recommendation: (a), with (b) offered if the reading looks ambiguous.** Reason: F is paced at 100, so only R's side carries information, and R's exact windows are capacity readings whenever taken; R0543 already says its captures "could" be reused this way; (b) cancels board drift that cannot change a floor.

**Q4 - What counts as the speedup.** The ratified rule (A-Q3 (a)) prints: a floor of 1.044 on *Capricorn One*'s heavy phase, about 1.00 on three windows of *State of the Art*, nothing on *Workbench 1.3*. Confirm that this is the milestone's board-unit speedup, with the cycles line (1.26, two images) printed only as labelled context, and the unpaced capacity left to *State of the Art*'s milestone (the Roadmap's words)? Or do you want the unpaced harness (A-Q3 (c)) now? **Recommendation: confirm (a).** Reason: the harness changes both images and measures a machine that does not ship; the Roadmap puts "capacity above real time, unpaced" in the next milestone; the floor is what the rule you ratified gives.

**Q5 - The Oracle on the board.** The board hash with cores has been compared on *State of the Art* alone (3,141-3,168 fields), as ADR-0079 D11 (b) designed it; the acceptance set is three titles. (a) accept *State of the Art* as the board's reading (the host Oracle at epsilon = 0 covers all three); (b) two more hash boots with H built for *Capricorn One* and *Workbench 1.3* (about 3,100 fields each, a minute of capture each, no `src/` change). **Recommendation: (b).** Reason: the Manifest says no release ships against the acceptance set without the Oracle, and the Roadmap says "on host and board"; the cost is two boots and two builds; the limit (the first minute of each title, not the heavy phase) is stated.

**Q6 - E-PRES-FULL (the inline drain of a full presentation log).** Its expiry is "by the milestone's closure" (ADR-0079 D10). (a) retain it: amend the expiry to "stands while presentation runs on the bus core; a placement of presentation off core 0 replaces it first"; (b) replace it now with a wait or a terminal form. **Recommendation: (a).** Reason: with presentation on core 0 the drain is core 0's own call, not a wait on another core; `pres_inline` is 0 on every capture and the peak is 199-200 of 512 rows; (b) is code for a path no capture has reached. It is your reading (ADR-0072 Q4), so it is yours to keep or change.

**Q7 - R0510-B (the picture flip at vblank).** Your decision of 2026-10-02: it waits for presentation on another core. (a) keep it parked and carry it to the next milestone that touches presentation; (b) make it the reason to place presentation now (a presentation core polling the counter; no GIC). **Recommendation: (a).** Reason: it is not needed for the acceptance, it is a picture-quality release with its own sitting, and (b) is option (a) of Q1 with a purpose; if you want the picture flip fixed, say so and I will write it as R0545 on the evidence of R0544.

**Q8 - G-GIC and R-SMP-PREFETCH.** (a) G-GIC re-homed trigger-only (no placement needs an interrupt); R-SMP-PREFETCH not scheduled (the tripwire read 80.6 k, the trigger is about 90 k; a lower `T` cannot raise a `ratio` the governor holds at 100), re-offered once at closure; (b) schedule the prefetch measurement (a write-back probe, then a comparison: two sittings). **Recommendation: (a).** Reason: both triggers are unmet and the row stays available for a title below 100.

**Q9 - Scope, ADR and model.** One release: ADR-0083 (the closing reading's rules, E-PRES-FULL's annotation, the Oracle's board coverage), a reading script with a second reader, two build recipes, an Italian run sheet, and the closure audit written as the proposal you decide (the closure itself is yours: "Chiudo ..."); Gates 0-5 on Sonnet, Fable only for a named Gate 4 finding; the blind Gate 2 on Sonnet as at R0539 and R0543. **Recommendation: yes.** Reason: no new architecture or CPU state, no `src/`; precedents R0539, R0540, R0543; Opus is yours to ask for (and is the Gate 2-3 model if you choose Q1 (a)).

## Francesco's answers (2026-10-15)

Verbatim: **"R0544: Q1 b; Q2 sì; Q3 a; Q4 confermo; Q5 b; Q6 a; Q7 a; Q8 a; Q9 sì, ADR-0083, Sonnet"**. Every answer is the recommendation:
- **Q1 (b):** the milestone's acceptance reading and closure audit; no further placement.
- **Q2 yes:** R0544 runs only because R0543 merged to `main` (it did: R0543 FROZEN and merged 2026-10-15, `34be9e1f`; `AMINDS_SMP_CORES` ON by default for the shipped image).
- **Q3 (a):** reuse R0540's Reference captures with R0543's F captures; a new Reference sitting (b) only if the reading is ambiguous.
- **Q4 confirmed:** ADR-0079 D7.5's rule (no speedup where R is paced, a floor where F is paced); the cycles-per-line figure only as labelled context; the unpaced bench stays with *State of the Art*.
- **Q5 (b):** two more boots with the hash image H built for *Capricorn One* and *Workbench 1.3* (about 3,100 fields each), so the board Oracle covers the three titles.
- **Q6 (a):** E-PRES-FULL kept, its expiry corrected to "while presentation runs on the bus core".
- **Q7 (a):** R0510-B stays parked.
- **Q8 (a):** G-GIC trigger-only; R-SMP-PREFETCH not scheduled, re-offered once at the closure.
- **Q9:** a short ADR-0083; Gates 0-5 on Sonnet (blind Gate 2 on Sonnet, a recorded deviation as at R0539 and R0543).

**Next: Gate 1** (Sonnet): the ADR-0083 draft and the specification. R0543's precondition is met.



## Gate 1 (2026-10-15, Sonnet 5.5)

**His message that changes the order, as received:** *"R0510-B: riapri come R0546, prima della chiusura."* Q7 (a) is superseded (recorded, not edited, above). R0546 = presentation on a free core (2 or 3) flipping at vblank; it runs after R0544 and before the closure. R0544's scope is otherwise unchanged: **no placement here, no `src/`**. Consequences written into the ADR: the closure audit comes after R0546 (R0544 writes an outline and a draft); E-PRES-FULL keeps its corrected expiry and R0546 is the release expected to fire it; the closing reading repeats on the final image if R0546 changes it (D1.9, R-ACC-REPEAT).

**What Gate 1 produced.**
- `docs/adr_0083.md` (PROPOSED, revision 1): D1 the speedup reading (R0540 boots 1, 4, 5 against R0543 boots 2, 3, 6; D7.5 unchanged; the forms printed; the *declared* condition of ambiguity: the day-to-day control A1 and C-exact A2); D2 the board Oracle on *Capricorn One* and *Workbench 1.3* (one H boot each, n >= 3,000, `[BF]` equal, declared limit: the first minute); D3 E-PRES-FULL's expiry; D4 R0510-B/G-GIC/R-SMP-PREFETCH; D5 the closure audit after R0546; Amends/Annotates, Alternatives, Register, an exhaustive A-Q1 (xiv items).
- `specs/cores_acceptance.md`: the reading script with a Perl second reader, `--selftest` cases, 13 mutants; the H recipe; the verdict script of D2; the Italian run sheet content (two boots, about 10 minutes); the audit outline.
- `docs/prototype/` (PROTO; scratch `/home/francesco/projects/r0544-g1-scratch/`, deleted): the reading on the committed captures (*State of the Art* floors 0.990, 1.010, 1.000; *Capricorn One* heavy-phase floor 1.044; *Workbench 1.3* none; control median 0 on all three titles; **UNAMBIGUOUS**), the Perl reader agreeing, both H images and the comparison tools building with every check PASS, the control builds byte-identical.
- `docs/a_q1_domande.md`: the plain-Italian questions, **not to be shown before Gate 2**.
- Checks: `docs/sources/verify_quotes.sh` 98 and `verify_quotes_gate1.sh` both "ALL QUOTATIONS PRESENT".

**Unsettled for Gate 2 / Francesco** are listed at the end of `docs/adr_0083.md`'s A-Q1 and in this report to the coordinator: the control's thresholds (seen after the data), D1.9, and whether the Perl second reader may be waived for D2's small script.

## Gate 2 attempt 1 and revision 1.1 (2026-10-15, Sonnet 5.5)

**Gate 2 attempt 1** (`docs/gate2_review_attempt1.md`): PASS WITH CONDITIONS; no BLOCKING; the verdict is a recommendation for his approval. **Revision 1.1** applies, as the Gate 1 author, every condition (the ratified texts untouched; Q1-Q9 unchanged):
- **C1** thresholds 1 / 2 / 5 kept, derived (integer rounding; half of the 4.4-point margin; the smallest sample whose median ignores two outliers; verdict invariant for any bounds >= 1); UNAMBIGUOUS certifies only "no day-to-day drift detected" (two serial images two days apart), not R's repeatability, not the 6.3 % lottery, which exceeds the 4.4 % margin (ADR D1.4, D1.5, SPEC 2.3.4 READING line, the Italian page).
- **C2** 1.044 is a floor = 100 / 95.75; "never a slowdown" withdrawn: where R reads above C's cap neither speedup nor slowdown is established; `docs/gate0_research.md:102` annotated ("at most" has the wrong direction), not rewritten.
- **C3** D1.9: R0546 is a placement release, so the repeat is the expected case; it needs his board sittings, and the day-to-day control cannot be re-run from the committed captures (a fresh S boot is the minimum); R0546's Gate 0 declares the effect on the board Oracle. **A-Q2** added: (a) accept now and repeat, (b) defer R0544's acceptance sittings to R0546's final image (recommended, with its cost), (c) other.
- **C4** D3 is a *weakening* of ADR-0072 Q4 ("must replace it" -> "replace it when presentation moves off core 0"); "off core 0" defined (any consumer of the log on another core; a flip-only placement does not fire it, and the closure audit then records its disposition); the 199-200-row peak is *State of the Art* only. **A-Q3** added (annotation now and amendment at R0546's Gate 0, or amendment now).
- **C5** control-identity proof on three titles, *Capricorn One* included, and each arm rebuilt under its original name against the recorded sha256. **Re-run in scratch (`/home/francesco/projects/r0544-r11-scratch/`, deleted): all six pairs IDENTICAL under one name, all six rebuilt images MATCH the recorded sha256** (`docs/prototype/p2_control_identity.sh`, `.out`).
- **C6** `tools` added to SPEC 3 and A-Q1 (vi). **C7** SPEC 2.4: an invalid committed capture is a report to Francesco; A-Q1 completed ((v), (viii), (xv)-(xvii)): V1-V7 and exit codes, the 3,100-line / 205 s stop rule and the boot order, AMBIGUOUS means report (Q3 (b) not run by the session), `u` at most 2, "board: first minute", the *Workbench 1.3* timing risk.
- **N1-N7** as sentences: R0543's tier-1 reading (at least 1.31 against the pre-cores image) carried in the audit as a different measure; the 3,200-field host check is a smoke test and quantifies the first minute; the full R0542 ruling "D1 a, D2 ripeti, D3 b" is cited only for D1 a; the second readers are an item he may strike; the Workbench "holds" is no stronger than the rule.
- Checks: `verify_quotes.sh` 98 and `verify_quotes_gate1.sh` 65 (53 + 12 added for p2 and the review), both "ALL QUOTATIONS PRESENT", git facts pinned to commits; nothing in `src/`, `include/`, root `tests/`, `tools/`, `docs/adr/` touched; nothing committed.
