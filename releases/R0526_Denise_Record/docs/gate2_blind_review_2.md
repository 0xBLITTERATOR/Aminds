# ADR-0066 Amendment A1 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent run on Sonnet 5.5 by the
orchestrator's explicit override (rule-14 note), blind, on 2026-10-05 against
revision 2 at `12022810`; findings formed before reading attempt 1. Recorded
verbatim below (extracted from the subagent's own final message, not
retyped), followed by the dispositions.

---

# Gate 2 Architecture Review, attempt 2 (blind): ADR-0066 Amendment A1 (revision 2), release R0526

**Verdict: PASS WITH CONDITIONS (C1–C6).** I found no blocking finding. No fabricated or misattributed citation turned up in what I could open, and nothing sends the release back to Gate 0 or Gate 1. The approval is Francesco's.

**Model and effort.** I ran as Sonnet 5.5 (`claude-sonnet-5-5`) by the invoker's explicit override, which is a rule-14 deviation from the agent's Opus default. Effort cannot be confirmed from settings.
- `/home/francesco/projects/Aminds/.claude/settings.json` holds only a `permissions` block.
- `~/.claude/settings.json` holds only `modelSettings` for `claude-opus-5-5` at `effortLevel: high`.
- So effort for Sonnet is the default, not Max.

## 1. What is new, and the ADR question

Nothing new on the machine's schedule, and no observation or timing changes. I confirmed this from the code:
- The release point moves, but only a white-box probe inside `on_line` can see it (`am_bus.c:1373-1377` against the spec's loop).
- A full ring changes from a silent overwrite (`am_denise.c:2170-2171`) to a latch and a failed step, on a path the three titles do not reach.
- The cursor moves from a record to Denise's struct. Its size is unchanged, which I re-derived from the layout: the 26–32 padding keeps `offsetof(digest)` at 32.
- `am_machine_t` grows by +8: the row loses `valid` (−8 ×2), and `am_denise_t` gains the flag, the serial, the hpos and the count (+24).

Three things are new as rules, not as machine state:
- The record is shared by reference with no copy, and its slot returns only once both consumers have passed it.
- A class of back-edge is admitted: Denise reads `ring_r`, and the bus reads a latched `ring_overflow`.
- The lend of a ring slot to the sink is stated in the amendment's own words.

**No numbered ADR is owed.** The A2 Decision 3 precedent (`docs/adr/0068-hal-models-at-the-barrier.md:1150`) shows the project already settles ownership readings of this size by amendment. A numbered ADR-0072, and possibly Opus for Gate 3, becomes owed only if Francesco reads (a), (b) or (c) as new architecture, or chooses the relocation in C1. A1's Alternative 5 already states this.

Gate 3 on Sonnet is acceptable. The code change is mechanical and a prototype exists, provided C2 is settled first. Any Gate 3 re-decision follows the Release Document's three triggers.

## 2. Priority order (§7.3) and boundaries

- **Fidelity and determinism (§4.4):** unchanged. The identity evidence covers the prototype only, and Gate 4's T-DIFF is what covers the committed text.
- **Architectural correctness:** improved. F4's global table goes, the record's writers are named, and the ring's two writers on `valid` go.
- **§15.6:** touched, and not fully reconciled. See C1.
- **§16.3:** F4 removal is a gain. E-PROF stays a named exception, now with a structural expiry. The profile paths match `src/hal/rpi4/CMakeLists.txt:94` and `:565-571`, and `am_engine_profile.h:169-174`.
- **§16.4 and §17.3:** A1.D4 now confronts them honestly (`adr_0066_a1.md:48`).
  - Denise's `ring_r` read is outside the literal (a)–(d).
  - Roadmap §9B's acceptance (`:298`) is therefore read, not met. A1 says "closed by ratification of the form, not an audit pass".
  - That wording is accurate. It needs one plain sentence in Decision (b); see C5.
- **§14.2–§14.4:** touched only at the sink's borrowed-pointer contract. This tightens the header to ADR-0066 D3's already-ratified text (`0066:106`, `:179`; `0037:469`) and adds no HAL reach. I swept the sink bodies (29 by my regex, 28 by A1's count) and found no retention. A1 states this in Decision (d)'s reasoning but never names §14.4. A line saying so would help.
- **§14.3, §16.2:** untouched.

## 3. Citation audit (§6.4)

I opened and compared the following, and found no defect that carries a claim falsely:
- **Manifest:** `:1813`, `:1841`, `:1910`, `:1920`, `:1970`, `:1972`, `:1976`, `:1977`, `:2739`, `:2741`.
- **Roadmap:** `:296`, `:298`.
- **ADRs:**
  - ADR-0066: `:55`, `:63`, `:106` (including its tail), `:162`, `:163`, `:164`, `:169`, `:179`, `:184-185`, `:221-223`, `:229`, `:230`, `:233`.
  - ADR-0063: `:105-106`. ADR-0067: `:91-94`, `:96-100`, `:204`, `:212-213`. ADR-0068: `:148-150`, `:792-795`, `:1150`.
  - ADR-0037: `:469`. ADR-0039: `:204-207`. ADR-0051: `:65-66`. ADR-0036: `:128`, `:1009-1016`.
- **AHRM:** node012B and node002A (the 226, 113, 56, 16 and slot-list figures).
- **Code:**
  - Denise stores at `am_denise.c:2140`, `:2141`, `:2167`, `:2192`, and reads at `:2102`, `:2162`, `:2165`, `:2186`, `:2190`.
  - The hits-table sites, the reset sites, `am_bus.c:115-116`, `:1216`, `:1223`, `:1357`, `:1373-1377`, and the four `am_bus_deliver_rows` call sites.
  - `am_paula.c:325`, `:497`, `am_paula.h:57-60` and `:79`, `am_machine.c:182-184`, `:259`, `:302`, `:1088-1090`, `:1144`, `:1147-1148`, `:1392-1407`, and `am_cpu.c:1302`.
- **Checks and tests:**
  - `check_denise_process_structure.sh:46`, `:138-150`, `:169-177`, `:290-313`.
  - `check_bus_discipline.sh:269-281`, `:391-393`, `:440-452`.
  - `check_component_observation.sh:765`.
  - R0524's runner at `:7`, `:136`, `:160`, `:251-255`, and `test_hal_boundary.c:180`.

One citation I could **not** open, by instruction: `releases/R0519_Paula_Output/docs/gate2_blind_review_3.md:46` and `:81` (Context 2). It is a historical aside. The precedent it supports, Paula's cursor outside the record, is verified in code. The orchestrator should confirm it.

## 4. Attempt-1 dispositions: checked, with residue

All of B1–B3 and C1–C10 are really applied:
- **B1:** F-BL4 and `0036:1010-1011` are cited, and C-BL1 is gone.
- **B2:** Context 5 now rests on the sweep and says check (18) polices assignments only.
- **B3:** the refusal is cited at `oracle_main.c:36-38`, with `:35` named as the other case.
- **C1–C10:** all present in the text, including:
  - six Decisions for Francesco;
  - T-LEND;
  - J40;
  - `replayed_serial` now qualified everywhere I grepped;
  - eight items in R-IC-OBS-X (i);
  - the M22 register line.

Five repairs carry unsupported or incomplete claims, listed under C3 and C4 below and in the notes:
- the "one return" completeness claim (C3);
- the single-slot cursor argument covering only the overwrite direction (C2);
- the A2 elision (C4);
- the description of the ratified 29 (C4);
- the `oracle_main.c:62` placement (note).

## 5. Conditions

**C1. State and justify who owns `ring_r` (§15.6, `adr_0066_a1.md:34`, `:46`; spec §1.1).**
- A1 calls `ring_r` "the bus's read index, as ADR-0066 D3 ratified" but keeps it stored in `am_denise_t`, written by a function of `am_denise.c`.
- Paula's equivalent lives in `am_bus_t` (`am_bus.h:639`; ADR-0067 `:222`: "the bus owns the read index, in `am_bus_t`").
- A1 never mentions the asymmetry or an alternative.
- Fix: add a sentence saying the single authoritative owner is the bus, acting through the one accessor that only `am_bus.c` calls (R14 and check (5)). Add an Alternative for placing `ring_r` in `am_bus_t` as Paula's is, with the reason it is not taken now, and carry placement to R-DN4.

**C2. The cursor's clear is unconditional, which diverges from HEAD in one combination (A1.D1(b); spec §2.1, §7).**
- `am_denise_replay` ends with `cont_serial = 0` whatever the cursor's serial.
- With the deferred schedule and a test-only continuation of the open record S+1 while S is pending, S's replay erases S+1's cursor. S+1's replay then restarts from its first clock, where HEAD resumed from the record's own cursor.
- The combination is outside the continuation's contract at HEAD (`am_machine.h:566-570` assumes the close replays the rest). No frozen test uses it, but the register argument (R-IC-OBS-X (i)) covers only the overwrite direction.
- Fix, either of:
  - (a) clear only if `cont_serial == rec->serial`. This is closer to HEAD, and T-CONT (b) can assert that a foreign cursor survives.
  - (b) add it as D-8 and extend the register text to say both directions.
- Either way, the spec must state which schedule T-REENTRY scenario C runs on. If it runs deferred, it will not equal HEAD's pinned output.

**C3. The ring derivation's completeness claim is false as stated (A1.D2(d), `adr_0066_a1.md:40`).**
- "One return the derivation must not skip" names only the chipset-tick return (`am_bus.c:124-130`).
- There is a second return before the hpos-0 delivery: the drive's word-boundary return (`am_bus.c:165-170`, `:169`). The overflow return at `:121-123` is permanent and irrelevant.
- The conclusion stands: one undelivered row is absorbed, and a second failed closing clock before any delivery trips the flag.
- Fix: list every `return` in `enter_one_cck` between the hand-over (`:115`) and the delivery (`:207`), which are `:122`, `:130` and `:169`.

**C4. Two restatements of ratified text must be exact.**
- (a) A1.D2(e) quotes A2 Decision 3 as "an ownership transfer … never two owners".
  - The ellipsis drops "at the barrier by the eject and the insert" (`0068:1150`).
  - A1's lend is at the delivery point, not at the barrier. "It differs in its pair" omits the difference in time.
  - Quote in full, or state both differences.
- (b) A1.D6 says the ratified 29 are "for writers outside the slot grid (a harness or the board's bench writes…)".
  - The ratified text (`0066:63`, and Amends 10's own quote) includes "reset entries".
  - A1's 190 counts resets inside the grid.
  - State the ratified 29 completely, and say the 190 counts resets as in-grid, which is a stricter classification.
  - Make Amends 10's annotation say "beside, unaudited", so no later reader takes 66 as the ratified headroom.

**C5. Decisions for Francesco: two framing gaps (`adr_0066_a1.md:154-166`).**
- Q3 says an overflow "is already true today". That holds for the two capacities.
  - The ring's latch is a third terminal failure path, and a change from HEAD's silent overwrite.
  - It is unreachable on the three titles. It belongs in Q3 or (c) in one sentence.
- Decision (b) should say plainly that Denise's `ring_r` read is outside the literal (a)–(d). Ratifying (b) accepts a reading of the rule, not an audit result.

**C6. Spec text corrections.**
- §6.2 says E-PROF (a) and (b) read "raw text", while §6's opening paragraph says comment-stripped text with preprocessor lines. Make them agree.
- The check's own header (`check_component_observation.sh:134`) says "M01-M59". The header rewrite should say "M01-M59 less M22".
- State that Gate 3's new header comment must not contain the string `am_denise_ring_pop`, because the new (7) assertion greps the unstripped header (`check_denise_process_structure.sh:169` pattern).

## 6. The remaining requested checks

- **Immutability and the writers:** the six functions are correct. The one direct store is `am_bus.c:1357`, before the close, and is disclosed in D8 (i).
- **Slot return on both consumers:** the predicate matches the code (`am_bus.c:1216-1231`). R14 (b)'s guard text matches the source verbatim.
- **Back-edges:** my sweep of `denise->` / `.denise` reads outside `am_denise.c` finds only `guest.c:1082`, as claimed. The R13 (h)/(i) identifiers do not occur in `am_bus.c` or `am_machine.c` at HEAD, so the rules are implementable.
- **Capacities and arithmetic:** 190, 65 whole slots, 87,382 lines, 24% and 5.6% all re-derived correctly. The permanence claim holds: `den_record_overflow` is assigned zero nowhere, and `am_chipset_reset` does not memset.
- **Prototype against spec, D-1…D-7:** accurate against `p1_prototype.patch`. I did not re-run the exporter identity; attempt 1 reproduced it, and Gate 4's T-DIFF is the evidence the release carries.
- **M22:** the retirement is legitimate, an assertion amendment where it lives. M23, M36–M37, M42–M44 and M51 keep their anchors, and R0525 and R0529's runners name no Denise, Paula or bus file.
- **Check design:** implementable on the existing machinery. `drop_pp` handles continuation lines, so the macro-built table parses as one `obj`, `const` and R3-clean. The mutation tally (42 + 8; 16 code mutants as 12 + 2 + 2) is internally consistent.
- **T-LEND:** sound. `on_line` sees 1 and `on_frame` sees 0. C-LEND against HEAD fails, because HEAD's pop releases first.
- **§28.3:** G2 sits properly inside the ring's overflow decision. G4 is correctly asked as explicit approval (d). The M22 and size-assertion amendments follow the project's own rule.
- **Register:** every row has an owner and a trigger. Each row's text matches `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` lines `:106`, `:108`, `:118`, `:120`, `:122`, `:125`, `:131`.

## 7. Notes (not conditions)

- A1.D2(c) cites `oracle_main.c:62` (`a.rsize != 88u`) inside the group-0 clause. That check bites the ninth-group case. The group-0 break is from `am_machine.c:1139` ("group 0 - R0520's sequence, byte for byte"). Re-attach the citation.
- A1's "28 bodies" count differs from my regex's 29 (R0521's `cnt_line` in `test_complete_hash.c:176` is probably the difference). It retains nothing.
- §7.5 lists "future implications". A1 carries them in Register and Consequences but has no heading, so one line would satisfy it.
- Gate 0's 190-entry bound and the board's cost stay as stated: unaudited and R-DN6's.

## Files

- `/home/francesco/projects/Aminds/releases/R0526_Denise_Record/docs/adr_0066_a1.md`
- `/home/francesco/projects/Aminds/releases/R0526_Denise_Record/specs/denise_record.md`
- `/home/francesco/projects/Aminds/releases/R0526_Denise_Record/docs/gate2_blind_review_1.md` (read after my findings were formed)
- `/home/francesco/projects/Aminds/src/machine/am_denise.c`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`
- `/home/francesco/projects/Aminds/tests/check_component_observation.sh`
- `/home/francesco/projects/Aminds/releases/R0524_Input_Host_Halves/tests/host/mutate_component_observation.sh`

Edited nothing.

---

## Dispositions

Applied in A1 **Revision 3** (2026-10-05): `docs/adr_0066_a1.md`, `specs/denise_record.md` and the Release Document. Every `file:line` and quotation added or changed was opened and compared (quotations by script, lines by eye). Ready for Francesco's ratification with the six Decisions.

- **C1 — applied.** A1.D2 (a) states the single owner of `ring_r`: the bus, through the one accessor `am_denise_ring_release` that only `am_bus.c` calls (R14 (a), check (5)); stored in `am_denise_t` as at HEAD (`am_denise.h:110-113`, `:112`), unlike Paula's `paula_ring_r` (`am_bus.h:639`, `0067:222`). New Alternatives 11 (`ring_r` in `am_bus_t`) with the reason not now; placement carried to R-DN4 (Register, Decision (b), Release Document, spec §1.1).
- **C2 — applied, option (a).** The cursor is cleared only if `cont_serial == rec->serial`, in the replay and (same rule, for consistency) in the reset-only processing (A1.D1 (b), spec §2.1, D-7). T-CONT (b) asserts a foreign cursor survives, (c) the reset-only case; mutants JT17, JT18 added. Scenario C of T-REENTRY and T-CONT (e) run on the host schedule, stated with the reason; the register (R-IC-OBS-X (i)) now states the overwrite and erasure directions apart. **Found while applying it:** Revision 2 called JT10 and JT11 equivalent, but its own T-CONT (c) and (d) read the cursor and kill them; restated as behaviour-neutral, killed only by those assertions (A1.D8 (vi), spec §6.5, §7 tally: 18 code mutants, 14 + 2 + 2).
- **C3 — applied.** A1.D2 (d) lists every `return` between the hand-over (`am_bus.c:115`) and the delivery (`:207`): `:122` (permanent, irrelevant), `:130`, `:169`. The conclusion is unchanged.
- **C4 — applied.** (a) A1.D2 (e) quotes `0068:1150` in full and states both differences, pair and time. (b) A1.D6 quotes the ratified 29 completely (`0066:63`, `:229`) and says the 190 counts resets in-grid, a stricter classification; Amends 10 now says the ratified 227 and 29 stand and the 66 is beside them, unaudited, not the ratified headroom (Context 6, Q3 and the register say the same).
- **C5 — applied.** Q3 names the ring's latch as a third, new terminal path (replacing HEAD's silent overwrite, unreachable on the three titles); Decision (b) says plainly that Denise's `ring_r` read is outside the literal of §17.3 (a)–(d) and that accepting it accepts a reading, with Roadmap §9B `:298` read, not met by an audit pass.
- **C6 — applied.** Spec §6.2 E-PROF (a) and (b) now say comment-stripped text with preprocessor lines (`load_pp`), as the opening of §6; §6.5 rewrites the check header's `:133-134` sentence as "M01-M59 less M22 (retired by R0526) and Q1-Q17"; §5.2 forbids the string `am_denise_ring_pop` in Gate 3's `am_denise.h` comments (the new assertion greps the unstripped header, as `check_denise_process_structure.sh:169` does).
- **Notes.** (1) A1 Alternatives 4 re-attaches `oracle_main.c:62` to the ninth-group case and cites the group-0 break at `am_machine.c:1142` (the review's `:1139` is three lines before the comment "group 0 - R0520's sequence, byte for byte") with `oracle_main.c:131-132` for the projection. (2) A1.D2 (c) now counts **29** sink bodies by a stated `git grep` regex, all read; R0521's `cnt_line` (`test_complete_hash.c:176`, empty body) is the attributed difference, not re-derived since Revision 2's script is not kept. (3) A1 gains a "Future implications" section (Manifest §7.5, `:1055`); A1.D7 names §14.2–§14.4 for G4 (comment only, no interface added).
- **The citation the reviewer could not open** (`releases/R0519_Paula_Output/docs/gate2_blind_review_3.md:46` and `:81`, Context 2) was opened by the orchestrator and again at Revision 3: `:46` is condition 4 and names the cursor `replayed_n` as a field of the bus-owned record that Paula writes; `:81` is the disposition, "the cursor is `am_paula_t.cursor` (serial, index), excluded from the digest". The citation carries its claim.
- **Not changed, as the reviewer stated.** The 190-entry bound and the board's cost stay unaudited (R-DN6's); no numbered ADR is owed unless Francesco reads (a), (b) or (c) as new architecture or chooses the relocation of `ring_r`.
