# ADR-0067 Amendment A1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on Sonnet 5.5 by the
orchestrator's explicit override (rule-14 note), blind, on 2026-10-06 against
the amendment at `48ff2951`. Recorded verbatim below (extracted from the
subagent's own final message, not retyped), followed by the dispositions.

---

# Gate 2 Architecture Review, attempt 1: Amendment A1 to ADR-0067 (R0527, Paula's output)

**Model and effort.** This ran on Sonnet 5.5 (`claude-sonnet-5-5`) by the orchestrator's explicit override of this agent's Opus default.

- **Settings files.** `/home/francesco/projects/Aminds/.claude/settings.json` holds only a `permissions` block, with no model pin and no effort key. `~/.claude/settings.json` sets `effortLevel: high` only under `modelSettings.claude-opus-5-5`, and nothing for Sonnet.
- **Effort.** No settings file fixes an effort for this invocation. The invocation itself carried a low reasoning-effort parameter (10), which is not a settings value. To compensate, I recomputed the sweeps by hand instead of trusting `check_citations.py`.
- **Rule-14 note.** Sonnet is the Gate Model Policy default, and rule 13 escalation is not owed (see "What is new" below). The only departure is from this agent file's Opus frontmatter, the same as R0526 recorded.
- **Authority.** This is a recommendation. The approval is Francesco's.

## Verdict: FAIL (attempt 1), for B1 below

I expect a quick re-attempt. Everything else passed or is a text-only condition.

**B1 (blocking under §6.4) is a citation that does not carry its claim.**
- `specs/paula_output.md:123` (T-BLIND) says *Workbench 1.3*'s "audio hash equals the all-zero build's in every one of its 6,000 fields, `x4_control.txt`". `gate0_research.md:114` says the same.
- The cited file's *Workbench* line reads `workbench_13: audio hash differs from golden in  of 6000 fields (control)`, with the count blank (`docs/gate0_scratch/x4_control.txt`, line 3). It records neither "equals" nor "0".
- **The claim is true.** I recomputed it. `golden/workbench_13/manifest.txt` has only three audio-hash values, one per sample count: 1106, 1107 and 1108. Each equals FNV-1a-64 (`RX_FNV_INIT` = 1469598103934665603, `refexport.h:74`) over that many all-zero 4-byte samples. So the golden audio is silent and the control has no power there.
- **Repair:**
  - Cite `golden/*/manifest.txt` plus that computation, or re-run the control.
  - Disclose that the control file's *Workbench* count is blank.
  - `A1` line 54 states the silence without a cite, so it is unaffected.
- If Francesco rules a blank-count record non-blocking, B1 drops to a condition and the verdict becomes PASS WITH CONDITIONS (C1–C4).

## What is genuinely new, and why no numbered ADR and no Opus

**Nothing new in code, state or timing.**
- The tree at `48ff2951` has an empty `git diff --stat 3ebcf283 HEAD -- src include tools tests reference golden`.
- "No `src/` change" and "no image change" are true. Gate 3 edits only `tests/check_component_observation.sh`, the root `CMakeLists.txt` (test and `verify` lines) and release files, and spec §8 states the rebuild trigger if the CMake edit touches an image target.

**What is new** is an architectural statement:
- The bus process reads a few of Paula's words, which contradicts ADR-0067's "Paula publishes nothing back".
- That reading is accepted in the form Francesco ratified for Denise (ADR-0066 A1 reading (b)), with the read set listed and pinned by R15.

**An amendment is the right instrument.** ADR-0066 A1 (ratified 2026-10-05) is the direct precedent: release-local annotations, a pinning rule, and ratification of the form rather than an audit pass. A1 has all five §7.5 elements: problem, seven real alternatives, solution, consequences, future implications. A numbered ADR-0072 is not owed, and the Gate 3 model stays Sonnet. A1's own triggers are sound: Francesco reads the form as new architecture, or wants the six flag reads reduced to one.

**One part goes beyond Denise's form.** Class D, the bus's call protocol on `cursor` and `samples_produced`, has no Denise counterpart. A1 says so (`adr_0067_a1.md:58`) and Decision A discloses it ("say when to compute").

## §7.3 priority order

- **Historical fidelity and correctness.** Nothing observable changes. The 15-site read set is correct (recomputed below).
- **Performance.** No cost.
- **Maintainability.** R15 makes the previously implicit coupling explicit (§16.3).
- **Scanline determinism.** Nothing is claimed across cores, and C-0067-CORES carries the cores' proof. This is honest.

## Boundaries touched

- **§14.2 and §14.3.** Not touched.
- **§14.4.** Not touched. No HAL interface changes, and Decision B correctly declines one.
- **§15.6 State Ownership.** Intact: every Paula word has one writer, and Paula reads nothing of the bus because the free-slot count is passed by value. A1 never names §15.6, only the spec header does.
- **§16.3.** This is the touched boundary. The reads are made explicit, which is the right direction.
- **§16.4, §17.3 and §6.3.** Touched. The reads sit outside the literal of §17.3 (a)–(d). A1 says so honestly and does not call the audit "met". The manifest sentence it never cites is the subject of C1.

## Independently recomputed

| Item | Result |
|---|---|
| Read set (15 sites) | Confirmed by my own grep over `src include tools`: flag at `am_bus.c:296, 910, 1317` and `am_machine.c:259, 329, 1287`; `cursor` at `am_bus.c:1226, 1297, 1450, 1451, 1463` and `am_machine.c:281, 282`; `samples_produced` at `am_machine.c:283`; `initialized` at `am_bus.c:1415`. Plus two accessor calls (`am_bus.c:1461, 1482`). Nothing in `src/hal`, `tools/` or `am_chipset.c`. |
| Reset callers (14) | Confirmed. Two repeating: `am_input_port.c:367` and `refexport.c:468`. Twelve single setup calls. I opened `main.c:3017/3169` and the `guest.c` sites. |
| Callers and counts | `bus_pa_through` ×3, `am_bus_paula_sync` ×4, `am_bus_deliver_samples` ×3, and one caller each of process, ring_free and sample_at. |
| R15 (e) member counts | Confirmed by awk-style recount. |
| Flag reads | Each is `return AM_ERROR_CAPACITY` or `break` (`am_bus_den_wait`). Order after `am_pa_record_append` at `am_bus.c:284`, before the flag read at `:296`. |
| R-PA3 | Confirmed: `am_machine.h:94`, `am_machine.c:984, 1234, 1331-1338`, and X5 (63 and 64 resets run, the 65th gives CAPACITY, permanent until re-attach). |
| X1–X4 numbers | Match the logs: ring empty before every call, pending 4/3/3, open-record shares 69 / 96 / 99.6 %, X3 call ratios, and the chain hashes. |
| Quotes | `check_citations.py` exits 0 (60 + 1 quotations, 176 citations). I opened the load-bearing ones: ADR-0067, ADR-0066 `:300/:302/:400/:420`, Manifest `:960/:981/:1911/:1920/:1970-1977/:2738`, Roadmap `:296/:298`, R0523 `:45/:119`, node0179 `:20-26`, node0178 `:20`. All present and apt, except where noted below. |
| Gate 2 form consistency with ADR-0066 A1 (b) | Consistent. The quotes at `0066:420` and `:300` carry A1's claims. The count difference (six reads against Denise's one) and the by-value delivery are disclosed. |
| R-IC-OBS-X (i) mapping | P1–P8 cover all eight of ADR-0066's A1.D8 items. |

## Conditions (text-only, before Francesco's ratification of Decision A)

**C1: the Manifest says it too.**
- Manifest v2.1 §17.3 ends the barrier bullet with "Paula's output publishes nothing back." (`Aminds_Development_Manifest_v2.1.md:1976`). R0523 F5 already noted "the Manifest and ADR-0067 say ...".
- A1 never quotes the Manifest sentence. Context 1, Amends 1–2 and Decision A frame the contradiction as ADR-only (`adr_0067_a1.md:11, 106-107, 171`).
- ADR-0067 `:150-152` ("a reading rather than a deviation needing an erratum"; "Paula publishes nothing.") is not in the Amends list either.
- A1 also calls the reads "outside the literal ... the audit is read, not met", which is stronger than Decision (1)'s "reading of §17.3" (`0067:586-596`).
- **Required:**
  - Quote `:1976`.
  - Say how the form stands under it. This is the same position as ADR-0066 A1 took for Denise's "publishes only her collision deltas" (`0066:302`), and the barrier-bullet reading is the natural one.
  - State whether Francesco's ratification creates a deviation needing an erratum, or follows the Denise precedent with none.
  - Annotate `0067:150-152`.
  - Put this in Decision A's plain text.

**C2: R15's scope is narrower than A1 says.**
- A1.D1 (`:48`) says "a read of any Paula word elsewhere fails it". But spec §2 (b) and (g) scan only `am_bus.c` and `am_machine.c`, so a new reader of `cursor`, `ring_overflow` or `samples_produced` in `src/hal`, `tools/` or `am_chipset.c` passes R15.
- (a) is not closed-world either. It lists seven call tokens, so a new `am_paula_state_equal(`, `am_paula_test_shrink_ring(` or `am_pa_*` caller passes. The first reads `aud_flt_*`.
- **Fix, either way:**
  - Widen (a) and (b) with `find_files` over `src/` and `tools/`, as (a) and (f) already do (the tree has zero hits today), and add two mutants.
  - Or restate D1 and add the gap to A1.D6 as a P9.

**C3: frame the two readings of node0179's qualifier completely.**
- `am_kbd_model.c:410-411` ("the A500 carve-out covers the Reset Warning feature") is about node0178's carve-out on queue handling, not node0179's qualifier.
- The same comment says at `:418-421` that the AHRM "excludes the A500 from Hard Reset outright (F-KB10)". It also says the release's record "rebutted the carve-out ground". A1 omits both.
- A1 presents the file as holding both readings (`:72`), but it holds the first at `:24-25` and `:418-421`, and the second only by analogy.
- **Say so:** the second reading is A1's own syntactic alternative; the model's recorded position on node0179 is F-KB10. A1's refusal to rest on either remains right, since the failure mode does not depend on it.

**C4: text corrections.**
- `adr_0067_a1.md:52`: "(the flags are permanent: Context 7 ...)". Context 7 is R-PA3, not flag permanence. Point to A1.D6 P7 and `am_paula.c:316`.
- `:179`: "Nothing is committed" is stale, since `48ff2951` carries the documents. The header's "HEAD `bd78c0b4`" lags by one commit.
- `gate0_research.md:110`, echoed in spec §5: "X1's 229-line step" and "fails at field 66" are in no logged file (X1's log has no lines-per-step column).
- `adr_0067_a1.md:95` (2): "the same 6,000 fields" is inexact. X2 says the deferred run was "stopped by hand". The sample-total ratio 7,452,012 / 6,639,750 = 1.1223 equals the closes ratio 2,101,009 / 1,872,001 (`logs/r0527_x2b_def_workbench_13.log`). So the difference is largely explained by the deferred run covering more lines, and "not examined" is over-cautious.

## Notes (no change required)

1. **"None is a decision input" versus the Terms.** The Terms (`:46`) count a changed "timing". Classes B and D decide when Paula computes, which the field partition can observe if Paula were not caught up at a delivery point. Decision A says this honestly ("say when to compute"). Consider rewording A1.D2's "None is a decision input" for B and D to rest explicitly on the ratified schedule equivalence plus X2/X3.
2. **R-X2-TAIL has a cheap closer.** The uncompared tail is a checkpoint-granularity artifact (hashes only at 2^20 multiples). T-OPEN-EQ could print the deferred hash at the host's exact total count and close the row inside this release instead of carrying it to *Components on Cores*.
3. **T-TAIL's control is specified, not yet built.** Spec §5 lists no head-poison patch, and the re-homed `x6_poison_tail.pl` only poisons the tail. Name a fifth patch. The control design is otherwise sound: a non-empty log required, fail on empty, and R-X6-CTRL closes only on that. This covers the empty X6 control honestly.
4. **R-PA3's trigger is earlier than its failure.** The trigger (more than one reset between two completed lines) fires well before the 65th. If that is deliberate (the derived bound is 1), say so.
5. **Decision B understates §17.8.** Manifest `:2058` names "the DMA sample stream compared exactly". Not exposing the channels leaves that literal clause unmet, a deviation standing since the Oracle milestone's closure. Decision B's "only yours if you want the Oracle stronger for its own sake" should add that.
6. **Raw F-line output is not archived.** The equal-to-golden verdicts rest on result text, not archived F-line output. Gate 3's tests re-produce them, and A1 does not rest on them alone (L1 and R15 carry it).
7. **R15 pins counts per word.** It cannot see a swap of `cursor.serial` for `cursor.entry` within one function (R14 (b) pins `bus_den_open`'s text). Acceptable and implied by D6.

## Mutants, tests and register

- **R15.** The seven rules are implementable on the script's existing machinery (`slurp`, `strip_all`, `by_unit`, `balanced`, `find_files`, `asg_re`; R13 (h) at `check_component_observation.sh:1010` accepts any number of `paula` receivers, which (b) and (c) pin).
- **The 30 mutants and controls.** They are well targeted. They require the targeted `R15 (x)` letter in the message, so R15 must report each failing letter separately. Their gaps are those in C2.
- **Tests.** T-FLAG's six sites are well chosen. S5 (mid-line step) and S6 (ring of 2 on the deferred schedule) each isolate their read, and their expectations are marked derived. T-RPA3 adds the permanence and recovery that R0519's groups (c) and (d) lack.
- **Honest limits.** A1.D6 (P1–P8) and the spec §3 and §9 limits are plain. JP07 and JP11 are named as questions.
- **Register.**
  - R-PA1 and C-0067-CORES move to *Components on Cores* with a concrete trigger. This is consistent with the "successor owner" text at `0067:530-536`.
  - O-AUDIO-DMA gains a trigger, the release that moves Paula to another core.
  - R-PA3 keeps its Owner and Trigger.
  - R-X6-CTRL closes on Gate 3's T-TAIL run. R-PA6 and R-X2-TAIL are new, each with an owner and trigger.
  - E-IC-CITE additions verified (`0069:564`, `0067:537-539`).
- **Decision A** is fairly framed apart from C1, and it states plainly that the audit is read, not met.

## Gate 2 recommendation to Francesco

**FAIL on attempt 1 (B1).** Required before re-attempt: B1, C1, C2, C3 and C4. After that I would expect PASS, or PASS WITH CONDITIONS, with no numbered ADR and Gate 3 on Sonnet.

Files reviewed (all under `/home/francesco/projects/Aminds`):
- `releases/R0527_Paula_Output/docs/adr_0067_a1.md`
- `releases/R0527_Paula_Output/specs/paula_output.md`
- `releases/R0527_Paula_Output/R0527_Paula_Output.md`
- `releases/R0527_Paula_Output/docs/gate0_research.md`
- `releases/R0527_Paula_Output/docs/gate0_scratch/` (x1–x6 logs and results)
- `releases/R0527_Paula_Output/docs/check_citations.py`
- `logs/r0527_*`
- `src/machine/am_paula.c`, `am_bus.c`, `am_machine.c`, `am_kbd_model.c`
- `tests/check_component_observation.sh`
- `docs/adr/0066-denise-process.md`, `docs/adr/0067-paula-output.md`

---

## Dispositions

*Applied in A1 **Revision 2, 2026-10-06** (`docs/adr_0067_a1.md`, `specs/paula_output.md`, `docs/gate0_research.md` in place, `R0527_Paula_Output.md`); the review text above is unedited. Each passage changed is marked **[Rev 2]**. Gates row 2: attempt 1 FAIL (B1), revision 2; attempt 2 next.*

- **B1 — accepted; repaired both ways.** The all-zero Workbench control was re-run on a scratch build (0 of 6,000 audio hashes differ from golden; barrier chain `4a1b0497da8984ee` as the baseline's: `docs/gate0_scratch/x4_workbench_control_rerun.txt`), and your computation is cited and scripted: `golden/workbench_13/manifest.txt` has three audio-hash values, each FNV-1a-64 over 1,106/1,107/1,108 zero 4-byte samples (`x4_workbench_control_rerun.py`, recomputed by `check_citations.py`). The blank count of `x4_control.txt` line 3 is disclosed in A1's header and A1.D2, and corrected in place in Gate 0 (S5, X4) and spec T-BLIND.
- **C1 — accepted.** Manifest §17.3's "Paula's output publishes nothing back." (`:1976`) is quoted (Context 1, a new paragraph under *What this form is under §17.3 and §16.4*, Decision A). The form stands as a **reading**, as ADR-0066 A1 did for Denise (`0066:302`) and as `0067:150-152` already did for the open-record read; **ratification creates no deviation and no erratum is owed**; the literal alternative (the bus reads no Paula word at all) is stated as the case where an erratum would be needed, his alone. `0067:150-152` is annotated (Amends 11).
- **C2 — accepted, enforced rather than disclosed.** R15 (a) is closed-world over `am_pa_*(`/`am_paula_*(` and (b) walks every `.c` of `src/` and `tools/` (the tree has zero hits outside; the check script recomputes both). Mutants P31 (a read in `tools/refexport/refexport.c`) and P32 (a caller of `am_paula_state_equal(`) added: 32 mutants. While recomputing (a) a **further error of revision 1** surfaced and is corrected: the `am_paula_init(` and `am_bus_paula_start(` calls are in `am_machine_init_with_profile`, not `am_machine_init`.
- **C3 — accepted.** A1.D4 now frames it completely: the model's recorded position on node0179 is F-KB10 (`am_kbd_model.c:24-25`, `:420-421`); the second reading is A1's own syntactic alternative; `am_kbd_model.c:410-411` is about node0178's carve-out (queue handling) and the comment records the carve-out ground as rebutted (`:412-413`). A1's refusal to rest on either stands.
- **C4 — accepted, all four.** (i) the flag's permanence now points to A1.D6 P7 and `am_paula.c:316`; (ii) "Nothing is committed" and the HEAD in the headers are updated (HEAD `672160ef`; revision 2 itself not committed); (iii) "fails at field 66" is re-run and on file (`x2_pool64_state_of_the_art.txt`), and the 229 is R0526's (`logs/r0526_gate0_measurements.log:5`), not X1's, in Gate 0, A1 and the spec; (iv) "the same 6,000 fields" corrected and the difference examined: the deferred run covers more lines, the same ratio 1.1223 in closes and in samples (3.54687 samples per close in both).
- **Note 1 — accepted.** A1.D2 no longer says "None is a decision input" bare: for (B) and (D) it rests on the ratified schedule equivalence plus X2 and X3, as a stated dependence.
- **Note 2 — taken, and closed on evidence.** The deferred run's hash at the host's exact total equals the host's whole-stream hash on all three titles (`x2_exact_total_results.txt`; patch `x2_exact_total_patch.sh`); T-OPEN-EQ asserts it at Gate 3. **R-X2-TAIL is closed** (reopened if that assertion fails).
- **Note 3 — taken.** The fifth patch `patch_x6_poison_head.pl` is named in spec §5. The head-poison control was re-obtained now (`x6_poison_head.pl`, `x6_head_poison_control.txt`: the run ends at field 0; the line is in the exporter's `--out` text, not stderr, which T-TAIL is told). It is a re-written patch, not Gate 0's. **R-X6-CTRL is closed**, with the same reopening trigger.
- **Note 4 — answered.** R-PA3's early trigger (the second reset between two lines, against the 65th that fails) is deliberate: the derived bound is one. Stated in A1.D4 and the Register.
- **Note 5 — taken.** Decision B and Alternative 3 now say that not exposing the channels leaves §17.8's "the DMA sample stream compared **exactly**" (`:2058`) unmet, a deviation standing since the Oracle milestone and registered there as O-AUDIO-DMA.
- **Notes 6 and 7 — no change** (as the review says): Gate 3's tests re-produce the F-line verdicts, and R15's per-word counts cannot see a swap within one function (implied by A1.D6).

`docs/check_citations.py` re-run after revision 2: exit 0 (76 quotations, 204 citations, the sweeps, and the new COMPUTATION and MUST_QUOTE checks; the first recomputes the golden audio hashes and compares the new records, the second fails if a quotation added at revision 2 is deleted).
