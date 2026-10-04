# ADR-0068 Amendment A1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent, run on Sonnet 5.5 by explicit
override (an amendment whose Gate 0 found no new architecture), blind, on
2026-10-04 against the amendment at `5aa9d9c2`. Recorded verbatim below
(extracted from the subagent's own final message, not retyped), followed by
the dispositions.

---

# Gate 2 blind review, attempt 1: Amendment A1 to ADR-0068 (R0524)

**Model and effort in force.** I ran as Sonnet 5.5 (`claude-sonnet-5-5`), by the invoking session's override. Effort: `/home/francesco/projects/Aminds/.claude/settings.json` holds permissions only, with no model or effort keys. `~/.claude/settings.json` sets `effortLevel: high` only under `claude-opus-5-5`. No effort setting applies to Sonnet, so the effort is the tool default, and I cannot observe it more precisely.

**Edits.** I edited nothing in the repository. My scratch work is under the session scratchpad only.

## Recommendation: PASS WITH CONDITIONS (C1–C7)

There are no blocking findings. A1 does not change an observation or a timing, so an amendment is enough and no new ADR is owed. Sonnet stays the right model. Every condition is a text or spec correction, none touches the design, and I would apply C1–C7 before Francesco ratifies. Ratification remains his.

## Answers to the eight checks

1. **Citations.**
   - I opened every file:line in A1 and the spec. All carry their claim except the one in C1.
   - All eight quoted ADR-0068 sentences, the two ADR-0070 sentences and both guard pass messages are exact. The only deviation is straight versus curly quotes at D3's opening.
   - The sha256 `c58adf93…` and git blob `bff6b719…` of `src/hal/am_input_port.c` match, and its last change is `96a8c61b`.
2. **Behaviour identity: holds.**
   - **Reading.** I traced `port_take` against `/home/francesco/projects/Aminds/src/hal/am_input_port.c:210-294`. They match on `count` fixed at the first pull, `head` and `count` moved before the return, `recovering` cleared at the end-of-queue call before the first recovery event, the per-item clears, the BREAK scan cursor, and step 4 untouched.
   - **Reproduction.** I rebuilt Gate 0's harness and ran HEAD's port against the patched port. With the real library and the queue capacity set to 3, 8 and 33, over 400 seeds each, that is about 903,000 boundaries with callbacks pushing at 0, 25, 50 and 75 %. There were 0 divergences. Observer and record-sink pushes during a recovery occur in thousands of runs.
   - **Sensitivity.** A "recovering cleared at start" variant diverges in 300 of 400 seeds, so the harness does see the callback-push corner.
   - **Guards.** On a scratch tree with the patch applied, exactly `check_input_boundary.sh` (4) and `check_board_hash.sh` (5) fail. `check_kbd_reset`, `check_pointing_integration`, `check_input_integration`, `check_uart_overrun`, `check_hash_coverage` and `check_denise_process_structure` pass.
3. **Amendment or new ADR.** Amendment. The events, their order and the boundaries are identical, and the refusal rule and capacity are untouched. Nothing here moves §17.3 rules (a)–(d). Annotation 6 on "Then it reopens the queue" is honest: the ratified sentence, read literally, contradicts the code, `am_input_port.h:22-23` and the ADR's next sentence. A1 labels it a clarification, and Francesco should read it as one.
4. **Owner partition.**
   - The 18 members split into 10 host and 8 machine, each assigned once.
   - The five multi-writer words (`count`, `recovering`, `down`, `reset_pending`, `dev_pending`) are all written inside host-group functions after the change.
   - Reproduced: the Gate 0 prototype gives 7 violating pairs on HEAD's `am_input_port.c` (`reset_pending`, `count`, `head`, `q`, `dev_pending`, `down`, `recovering`), all in the boundary, and 0 on the patched file.
   - One note on the prototype. Its group table (`own_proto.sh`) keys `am_input_port_take`, so the real `port_take` was unclassified in the Gate 0 control. With the name corrected it still gives PASS, 0.
   - The wiring exemptions are honest, with one gap, covered in C3.
5. **The new check** is implementable with the gaps in C2, C4 and C5.
6. **Amended assertions.**
   - Both "Current" quotes are exact, at `check_input_boundary.sh:150-176` (pass message `:173`) and `check_board_hash.sh:175-201` (pass message `:198`).
   - New (4) pins at least as much as the old, plus the recovery's inner order, which the old did not pin.
   - New (5) is stronger. The old `RECOV` extraction (`:189`) searches comment-stripped text for `/\* 4\./`, so it can never terminate and runs to the end of the function.
7. **Smallest Correct Change and No Magic.** Nothing incidental. The Denise and Paula rows are R0523's own plan (`R0523_Independent_Components_Gate0.md:81`) and add no rule that fails today. The "no other site" sweep for the port is true (see C3 for what it does not enforce). The "pins" and "sweeps" claims I could test all held.
8. **Register.** Owners and triggers are present for R-IC-PORTCORE, C-0068-Q, R-0068-TA, R-0070-TX and R-IC-ORACLE. The gaps are in C6.

## Conditions

**C1. One citation range is wrong.** Spec §6, row (6), cites `rx_parse_event` at `:209-232`. In `/home/francesco/projects/Aminds/tools/refexport/refexport.c` it runs from `:209` to `:239`. The receiver census over the true range is still `ev` only, so the allow-list stands. Correct the range.

**C2. "The check is L1" is overstated, and the Denise row hides a real hit.**
- R1 matches only `am_(machine|…)_*` and `g_machine`. R2 sees only dotted or arrow receivers. R3 sees only depth-0 definitions. A bare extern global is invisible to all three.
- A real instance sits in `/home/francesco/projects/Aminds/src/machine/am_denise.c:2126`: `am_engine_prof_quiet_clocks +=`, under `AM_ENGINE_PROFILE`, declared at `include/aminds/am_engine_profile.h:138`. The Denise row passes with it, so "F4 is the one listed exception" is true of the check, not of the file. Manifest §16.3 prohibits global mutable state.
- R3 also misses function-local non-const `static`. Today all are const (`am_paula.c:268`, `am_denise.c:1120-1130`).
- Fix by either of two routes. Add a rule and mutants: a bare-global rule, a function-local `static` must be `const`, and the Denise instance as a named R5 exception owned by R0526. Or state both limits in A1.D4 and spec §6 and register them with an owner and trigger.

**C3. Outside-TU access is a sweep, not a check.**
- A1.D1 says machine-owned members are written only at wiring, and that nothing in `src/` or `tools/` outside the TU writes a host-owned member.
- That rests on a one-time grep (`main.c:1969-1970`, `:2091`, `:2528`, `:2575`). R4 reads only `am_input_port.c` and `kbd_input.c`.
- Add a rule that every `kbd_input_port()` use under `src/hal` and `tools/` belongs to a listed set. Name `refused` at `main.c:2091` as an R5 exception owned by R0528. Add a mutant.
- Otherwise say plainly that it is unenforced.

**C4. Spec §6 parsing is under-specified in ways that fail the real tree.**
- `bit_get`, `bit_set` and `bit_clr` are one-liners (`am_input_port.c:20-22`). "Body runs to the first column-0 `}`" would run them into `am_input_port_init` (`:24-32`). Host `bit_get` would then appear to name machine-owned `port->kbd` and `port->ptr` (`:30-31`), and control N1 would fail. State that a definition whose braces balance on its own line ends there.
- Define "type word", and which statements are not R3 objects: typedefs, enums, prototypes, and `_Static_assert`, which the spec does list.
- (4a)'s "no `while`/`for` over the queue appears after it" is undefined. R4d already forbids the boundary naming `port->head`, `port->count` and `port->q`, so define it or delete it.

**C5. The mutation plan is incomplete for what Gate 4 will claim.** Gate 4 criterion 5 reads "100 % of the runner's mutants are killed", which measures only the listed mutants.
- Gate 0 S4 planned an R1 host-extras mutant ("a push function calls `am_kbd_post_event`"); the spec dropped it. No mutant covers a host function calling a callback either.
- No mutants cover these rule and row pairs: row (5) R4b and R4d (a `g_port.` use in a sink or in `observe_key`), row (6) R2, rows (7) R1 and R2, row (8) R2 and R3 (a const table made non-const), and R4b "listed function missing" apart from M27.
- M24 requires the targeted check's number among the failing lines. The siblings' stripper failure `exit 1`s with no number (`check_input_boundary.sh:66-71`). Specify the label.
- Add the mutants or list the gaps.

**C6. Register and consequences.**
- **Board comparison.** The deferral to R0525's sitting is a disclosed residual with no row, no owner and no trigger. It needs a row, plus what happens if that sitting is not held or shows a divergence, because R0524 will be frozen by then.
- **A-0068-AUDIT.** Restate its owner and trigger. The state file's trigger, "its Gate 0" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:92`), is consumed.
- **R-IC-PORTCORE.** Add that a core boundary changes the pull semantics exactly at the corner A1 preserves. That corner is a push during the recovery yielding a BREAK in the same boundary, with the queue reopened mid-barrier (T11 (a), the V1 and V2 variants). That milestone therefore needs a new ADR that changes an observation, not just counters or epochs.
- **R-IC-OBS.** It "closes" at freeze, but A1 should say what stays uncovered: C2, C3, the bus reading consumers (F5), and Denise writing the record (F3). Do not present F16 as fully closed.

**C7. The Release Document and the spec disagree.** `/home/francesco/projects/Aminds/releases/R0524_Input_Host_Halves/R0524_Input_Host_Halves.md`, "What this release will do" item 1, says tag members "host, machine or wiring". Gate 0 §5 says "about 20 mutants". A1 and the spec use two tags, wiring as a class of functions, and 45 mutants. The Release Document outranks the spec (§11.1), so update it.

## Notes (no action required)

- **Cursor ownership.** The cursor is "the machine half's", but only the host-group `port_take` advances it. That is a protocol detail, not a partition fault. The future core split should treat it as the iterator state a host-defined protocol carries.
- **R4d and libc calls.** R4d cannot see `memset(port, …)` or `memcpy` on the whole port from a machine-group function. Low risk.
- **The T1 start-up hash check** needs an implementation. A CMake configure-time `file(SHA256 …)` is the lightest.
- **Cost figure.** +0.95 ns over about 15,650 boundaries per second is 0.0015 %, which I checked.
- **Boundaries touched.**
  - State Ownership (§15.6) is applied directly.
  - No Hidden Coupling (§16.3) is served by the named hand-off, and C2 is the remaining coupling.
  - The HAL reach of ADR-0068 D3 is unchanged.
  - Layer Responsibility and No Leakage are not touched.

---

## Dispositions

Applied 2026-10-04 as **A1 revision 2** (`docs/adr_0068_a1.md`, `specs/input_halves.md`, `R0524_Input_Host_Halves.md`). Every file:line added was opened and checked (sed/grep over the tree at `9f23ae84`) before it was written. No other file was edited.

- **C1 — applied.** Spec §6 row (6): `rx_parse_event` is `refexport.c:209-239` (opening line `:209`, first column-0 `}` at `:239`, verified).
- **C2 — enforced, with the rest stated.** Spec §6 gains **R6** (bare globals: set G derived from the `extern` non-const objects of all headers, the macros that expand to them, and no `extern` declaration in the TU) and **R7** (function-local `static` must be `const` and not a pointer); A1.D4 and spec row (7) name **E-PROF**, owner R0526: `am_engine_prof_quiet_clocks` at `am_denise.c:2126` plus four `AM_ENGINE_PROF_BEGIN` and four `_END` uses (the review named only the counter; the macros hit R6 too). Mutants M42–M53. What stays unenforced (state through a call, R3's const pointer) is in spec §6 "What the check does not enforce" and registered as R-IC-OBS-X.
- **C3 — enforced.** New rule **R8** and new row (9): every `kbd_input_port(` use in `src/hal` and `tools/` is a listed one (`main.c:1969-1970`, twice `:2528`/`:2575`) or the R5 exception E-REFUSED (`main.c:2091`, owner R0528). A1.D1 now cites R8 instead of a one-time sweep. Mutants M54–M58, control N4.
- **C4 — applied.** Spec §6 "Parsing" rewritten: column-0 statements, non-object statements (typedef, enum, `_Static_assert`, prototypes), "type word" and `const` defined, function bodies end at brace balance (one-line `bit_get`/`bit_set`/`bit_clr`, `am_input_port.c:20-22`, end on their own line; control N4). (4a)'s loop clause deleted (§5.1): "exactly one `port_take(`" and R4d already exclude it; Q3 pins it.
- **C5 — applied.** Mutants added: M29-M30 (host extras), M31-M34 (row 5 R4b, R4d), M35 (row 6 R2), M36-M37 (row 7 R1, R2), M38-M39 (row 8 R2, R3), M40 (R4b missing), M41 (R4c in the host group), M59 (a moved tag), plus those of C2/C3: 59 mutants of the check, 17 of the assertions. Remaining gaps listed in the spec. The stripper-failure path now prints `[FAIL] (n) the comment stripper produced nothing (<path>) ...` for each check number reading that file, so M24 can require (2).
- **C6 — applied (A1 Register).** New **R-0524-BOARD** (owner R0525's sitting; not held: stays open, never closed by lapse; divergence: R0524 reopened by a corrective release under §28.3). **A-0068-AUDIT** restated: owner *Independent Components*, triggers R0525's and R0528's Gate 0. **R-IC-PORTCORE** extended with the T11 (a) / BREAK-in-same-recovery corner and the new-ADR consequence. **R-IC-OBS** now closes for L1 within limits; new **R-IC-OBS-X** lists F3, F5, state through a call, L2, R3's const pointer, R4d's libc calls, the exporter's loader, the board's other reads, with owner and trigger.
- **C7 — applied.** Release Document: "What this release will do" items 1-2 (two tags, wiring as a class of functions; nine rows, eight rules, 59 + 17 mutants), Result item 5, Gates rows 1-2 (row 2 as ordered), register rows. `docs/gate0_research.md`'s "about 20 mutants" is Gate 0's record and was not edited; the Release Document says so.
- **Notes (no action required).** Not applied by design: the cursor note, the R4d libc blindness (now in the unenforced list), the T1 start-up hash check's implementation (a Gate 3 matter).
