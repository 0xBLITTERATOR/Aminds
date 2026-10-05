# ADR-0066 Amendment A1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent run on Sonnet 5.5 by the
orchestrator's explicit override (its frontmatter default is Opus; the
override follows Gate 0's no-escalation decision and is recorded as a rule-14
note), blind, on 2026-10-05 against the amendment at `b1118011`. Recorded
verbatim below (extracted from the subagent's own final message, not
retyped), followed by the dispositions.

---

# Gate 2 Architecture Review, attempt 1 (blind): ADR-0066 Amendment A1, release R0526

**Verdict: FAIL.** Three blocking citation defects (B1–B3), repairable by text edits. The design is sound and I found no scope change owed to Gate 0. Details and the full condition list are below.

**Model and effort.** This review ran on Sonnet 5.5 by the invoker's explicit override. The agent frontmatter says Opus, so this is a rule-14 deviation to record. Neither `/home/francesco/projects/Aminds/.claude/settings.json` nor `~/.claude/settings.json` sets a model or `effortLevel` for Sonnet. The user file has only a `claude-opus-5-5: high` entry. My effort level is therefore the default and cannot be confirmed from settings, and it is not Max.

## What is new, and the ADR question

- **Nothing new on the machine's schedule.** Every change is conformance to ratified text:
  - the record immutable from its close (ADR-0063 D2, ADR-0066 `:169`);
  - the slot released after `on_line` (`0066:106`, `:179`).
- **Two things are new as rules.** Neither is new machine state or timing.
  - The record is shared by reference with no copy, and the slot returns only when both consumers have passed it.
  - A consumer's capacity-guard read and a latched flag are admitted as the form of back-edge.
- **No observation or timing changes on any reachable path.** I reproduced the identity independently. I built an archive of HEAD and the same tree with `p1_prototype.patch` in the scratchpad, and ran both exporters at full length.

  | Title | Rows | Barriers |
  |---|---|---|
  | *State of the Art* | byte-identical, 31,330,840 B | byte-identical |
  | *Capricorn One* | byte-identical, 30,029,888 B | byte-identical |
  | *Workbench 1.3* | byte-identical, 15,012,008 B | byte-identical |

  The F lines are equal. Eleven frozen and shared suites also pass unedited on the prototype tree:
  - R0518, R0519, R0520 and R0521;
  - `test_display_sink` and `test_timing_master_clock`;
  - the six continuation suites.

  This covers the prototype, not the final text.
- **D-2, D-3 and D-7 are behavioural, but only on unreachable paths:** a full ring, and a second replay of an already replayed record. D-1, D-4, D-5 and D-6 are not behavioural. I found no undeclared difference between the prototype and the spec.
- **A numbered ADR is not owed**, provided Francesco explicitly ratifies the two readings in C1 and C2. If he reads either as new architecture, A1's Alternative 5 applies: ADR-0072 and a re-decision of Gate 3's model.

## Priority order and boundaries

- **§7.3.** Fidelity is unchanged. Correctness improves. Performance is +0.1% on the host, and the board's cost is R-DN6's.
- **§15.6 and §16.3.** Improved. The F4 global table is removed and the record's writers are named.
- **§14.2 and §14.4.** Touched through the sink's borrowed-pointer contract. G4's wording fix is right.
- **§17.3 and §16.4.** Not reconciled. See C1.
- **§14.3.** Untouched.

## Blocking findings (§6.4)

- **B1.** `adr_0066_a1.md:54` says "BLTSIZE: at most 64 × 1,024 words, ADR-0036 C-BL1".
  - C-BL1 is "every blit step … holds one obtained slot" (`0036:783`, `:475`).
  - The size bound is F-BL4 (`0036:128`). The Liveness note carries the 262,000 CCK figure (`0036:1009-1011`).
- **B2.** `:15` says "the bus reads no field of Denise by name (Gate 0 S4.2; check (18))".
  - Check (18) polices assignments only (`check_denise_process_structure.sh:46`, `:290-313`).
  - Only S4.2's sweep carries the claim. The claim itself is true: I grepped and found no bus read of a Denise field.
- **B3.** `:114` quotes "a mixed pair … is refused" from `oracle_main.c:35-38`.
  - The elision hides "(AMBAR1 against AMBAR2)". The old and new grouped files are both AMBAR2.
  - The refusal that applies is on lines 36-38: "differ in version, group count or record size".

All 17 Amends quotes are exact and their line ranges are right, with one nit: Amends 12 spans 105-106. Every other quote I checked was exact. `0068:149-151` is `148-150`. I did not check the claim that R0519's blind Gate 2 forced Paula's cursor move, since that is outside my evidence list.

## Conditions (to fix in revision 2)

- **C1. Reconcile A1.D4 with §17.3 and §16.4.**
  - §17.3 says "These dependencies are the line's only ones" (`:1972`), and Denise publishes only collision deltas (`:1976`). A1 never confronts this.
  - Say that Denise's `ring_r` read asserts ADR-0066 D3's depth theorem and is not a decision input.
  - Replace "across cores the counters need release/acquire ordering" (`:46`). Ordering is necessary but not sufficient: determinism needs a barrier-defined value or an unfireable guard (§16.4).
  - Reword the A-0067-BACKEDGE closure as "closed by ratification of this form", not as an audit pass.
- **C2. Surface these as Decisions for Francesco.** They are currently buried or understated:
  - the record shared by reference with no copy, and slot return gated on both consumers (Alternatives 1–2, A1.D3);
  - the back-edge class from C1;
  - the lending reading extended to the ring slot, now only "a note";
  - G4's approval, which §28.3 (`:2741`) requires to be explicit. A1.D7 phrases it conditionally.
- **C3. Q3 framing.**
  - The 190-entry bound is stated as fact, but A1.D6 and Gate 0 S13 admit it is unaudited against the model's cycle charging. Keep the ratified 227 and 29 beside it.
  - 262,144 / 4,095 = 64.016, so the FIFO needs about 65 whole slots, not "at least 64".
- **C4. A false claim: `replayed_serial` "read by no code".**
  - `releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c:180` reads it.
  - The claim appears at A1 `:15` and `:44`, spec §3, and Gate 0 S4.4. R-DN4's text should mention the test.
- **C5. Spec §7 is inconsistent.** T-SPSC (4) asserts that `rows_dropped` increments, so mutant JT16 is killed, not equivalent. The tally becomes 12 killed, 2 by R14, 2 equivalent.
- **C6. The order of release is not untestable.**
  - A1.D8 (iii) and JT02/JT03 say a test cannot see the release point on one core. A white-box probe inside `on_line` and `on_frame` reading `den.ring_w − den.ring_r` sees it exactly.
  - Add a T-LEND test, or restate the limit as "not tested here". This is the one fix F2 rests on mechanically.
- **C7. R12's census.**
  - It matches only `am_den_record_t`. A parameter spelled `struct am_den_record *` escapes rule (a), and so do byte-pointer or `void *` aliases.
  - Fix the regex, add a mutant, and list the alias gap in A1.D8.
- **C8. Completeness claims.**
  - A1.D4's "complete" list omits `am_denise_last_row`'s test-only `ring_w` read and `guest.c:1082`.
  - The sink sweep omits the release tests' sinks, for example R0518 `test_denise_process.c:82`. I found no retention in them.
  - The "at most one undelivered row" derivation skips the failed-tick return at `am_bus.c:124-130`. That return can leave one row undelivered; the one slot of slack absorbs it.
  - Cite check (8)(d), `check_bus_discipline.sh:391-393`, as `am_paula_test_append`'s fence.
- **C9. Register.**
  - R-IC-OBS-X (i) should carry all seven of D8's items.
  - State that the cursor is single-slot: a continuation of record S+1 before S's replay would overwrite S's cursor. That is out of contract at HEAD too.
  - Record M22's retirement as a register line.
- **C10. Model record.** All five R0526/R0529 commits carry "Co-Authored-By: Claude Opus 5.5", while the artifacts state Sonnet. Reconcile.

## Answers to the eight checks

1. Citations. B1–B3 and the line-number drift are listed above. Amends 1–17 are exact.
2. Behaviour identity. The evidence is adequate for the prototype, and Gate 4's T-DIFF must repeat it on the committed tree. The Gate 0 logs are console transcriptions with the scratch files deleted.
3. Immutability. R12 plus the six named writers is correct. The bus-side gap is disclosed. `am_paula_test_append` is test-only: it refuses closed records and is fenced by check (8)(d). Slot return gated on both consumers matches the code (`am_bus.c:1216`, `:1223`).
4. Capacities. Derivations are honest except C3. The terminal overflow is accurately described as already true at HEAD.
5. M22. Legitimate. It is an assertion retirement where the assertion lives, with F4's staleness rule R5 still exercised by M43. It must wait for ratification, and it needs the register line in C9.
6. Check design. Implementable on the existing machinery, and the E-PROF paths match the CMake lines. Gaps are C6 and C7.
7. §28.3. G2 belongs in the release because it is the ring-overflow decision. G4 belongs only with explicit approval (C2).
8. Register. Every row has an owner and a trigger. Q3 and Q4 are fairly framed apart from C3, and C2 lists the decisions still missing.

Gate 0's scope and the spec's design need no change, only the spec §7 fixes in C5 to C7. Approval is Francesco's. Re-attempt after B1–B3 and C1–C10.

Files:
- `/home/francesco/projects/Aminds/releases/R0526_Denise_Record/docs/adr_0066_a1.md`
- `/home/francesco/projects/Aminds/releases/R0526_Denise_Record/specs/denise_record.md`

---

## Dispositions

Applied in A1 **Revision 2** (2026-10-05): `docs/adr_0066_a1.md`, `specs/denise_record.md` and the Release Document. Attempt 2 is next.

- **B1 — repaired.** A1.D6 cites ADR-0036 F-BL4 (`0036:128`) for the BLTSIZE bound and the Liveness note (`0036:1010-1011`) for the 262,000 CCK figure; C-BL1 is no longer cited for a size. (Gate 0's S5.3 cites "ADR-0066 D2 / C-BL1" for the same bound; Gate 0's text is not edited.)
- **B2 — repaired.** A1 Context 5 rests the claim on Gate 0 S4.2's sweep, re-run at Revision 2 (one read of a field by name outside `am_denise.c`: `guest.c:1082`), and says check (18) polices assignments only (`check_denise_process_structure.sh:46`, `:290-313`).
- **B3 — repaired.** Alternatives 4 quotes the refusal that applies to two AMBAR2 files, "the two AMBAR2 files differ in version, group count or record size" (`oracle_main.c:36-38`), and names `:35` as the AMBAR1-against-AMBAR2 case.
- **C1 — applied.** A1.D4 gains "What this form is under §17.3 and §16.4": Denise's `ring_r` read asserts ADR-0066 D3's depth theorem and is not a decision input; "release/acquire ordering" is now "necessary and not sufficient", with a barrier-defined value or an unfireable guard as the requirement; A-0067-BACKEDGE's Denise part closes by ratification of the form, not by an audit pass (A1.D4, Register, Release Document).
- **C2 — applied.** Six Decisions for Francesco: Q3, Q4 and the readings (a) record shared by reference with slot return gated on both consumers, (b) the back-edge form, (c) the lending reading for the ring slot, (d) G4's correction under §28.3 `:2741`; each has an explanation, a recommendation and the consequence of the alternative (for (a) and (b): a numbered ADR-0072 and a new decision on Gate 3's model). A1.D7 and Alternatives 5 follow.
- **C3 — applied.** A1.D6, Q3, Context 6, the Release Document and the register keep the ratified 227 and 29 beside the 190, stated as unaudited against the model's cycle charging; the FIFO threshold is "more than 64 slots a line: 65 whole" (262,144 / 4,095 = 64.016).
- **C4 — applied.** `replayed_serial` is read by no code of `src/`, `include/`, `tools/`; R0520's `test_hal_boundary.c:180` reads it. Corrected in A1 Context 5 and D3, a new Context 8 (c), R-DN4, spec §3 and the Release Document's Gate 1 row. Gate 0's S4.4, which says no test reads `replayed_*`, is not edited; Context 8 (c) records the correction.
- **C5 — applied.** Spec §7: JT16 is killed by T-SPSC (4). Tally: 12 killed by a test or the build, JT02 and JT03 killed by T-LEND and R14 (a), 2 equivalent (JT10, JT11).
- **C6 — applied.** T-LEND added (spec §7): a probe inside `on_line` and `on_frame` reads `ring_w − ring_r` (expected 1 and 0, derived from G7); control C-LEND against HEAD must fail. A1.D8 (iii), "What does not change" (2), R14's closing sentence, JT02/JT03, the register and the evidence plan are restated.
- **C7 — applied.** R12's census matches `\bam_den_record(?:_t)?\b` (the struct tag too); mutant J40 added (now 42 + 8) and control JN4 extended; the byte-pointer and `void *` alias gap is A1.D8 (viii), spec §6.5 and R-IC-OBS-X (i).
- **C8 — applied.** A1.D4 gains item (4), `am_denise_last_row` (via `am_machine_last_row`) and `guest.c:1082`; the sink sweep is redone over 28 sink bodies including the release tests' (R0518 `test_denise_process.c:82` and others): no retention found; the failed-tick return (`am_bus.c:124-130`) is added to the ring derivation (one row, absorbed by the second slot); check (8)(d) is cited as `am_paula_test_append`'s fence (`check_bus_discipline.sh:391-393`, `:440-452`).
- **C9 — applied.** R-IC-OBS-X (i) carries all eight items (D8's seven plus the alias gap); the cursor is stated single-slot, and a continuation of S+1 before S's replay is stated outside the continuation's contract at HEAD as well, argued and marked [derived]; M22's retirement is a register line, in A1 and in the Release Document, conditional on ratification of A1.D5.
- **C10 — applied.** A1's header and the Release Document's "Model record": commits are made by the orchestrating session (Claude Opus 5.5, hence the trailer); Gate 0–2 artifacts were written by Sonnet subagents; this Gate 2 reviewer ran on Sonnet by the orchestrator's override (rule-14 note).
- **Line-number drift and the re-check.** Every `file:line` and quotation of the three documents was opened and compared again at Revision 2 (a script for the quotations, by eye for the lines). Corrected beyond the review's list: Amends 12 and Context 1 `0063:105-106`, `0066:184-185`, `0068:148-150` (the review's drift), the state file's `:52-53` and `:58-59`, spec §5.2 `:138-141` and §5.3 `:269-281`; node012B's elided quotation is split into two; A1.D1's "only values that reach the barrier hash" now includes the serial; and a misquotation of ADR-0066 D3 ("released after `on_line` returns" for "released after its `on_line` returns") that the same script caught in this revision's own first draft before it was saved as final.
