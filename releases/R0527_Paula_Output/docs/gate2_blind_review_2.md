# ADR-0067 Amendment A1 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent on Sonnet 5.5 by the
orchestrator's explicit override (rule-14 note), blind, on 2026-10-06 against
revision 2 at `dd87c287`; findings formed before reading attempt 1. Recorded
verbatim below (extracted from the subagent's own final message, not
retyped), followed by the dispositions.

---

# Gate 2 Architecture Review, attempt 2, blind: ADR-0067 Amendment A1, revision 2 (R0527, Paula's output)

**Model and effort.** I ran on Sonnet 5.5 (`claude-sonnet-5-5`), by the orchestrator's explicit override of this agent's Opus frontmatter. Per rule 14 this is recorded, not silent.
- `/home/francesco/projects/Aminds/.claude/settings.json` has only a `permissions` block: no model pin, no effort key.
- `~/.claude/settings.json` sets `effortLevel: high` only under `modelSettings.claude-opus-5-5`, and nothing for Sonnet.
- No settings file fixes an effort for this run. The invocation carried a low reasoning-effort parameter (10), which is not a settings value. I compensated by recomputing and re-running rather than trusting `check_citations.py`.

I formed the findings below before opening `docs/gate2_blind_review_1.md`. Tree: HEAD `dd87c287`, which holds revision 2. `git diff --stat 3ebcf283 HEAD -- src include tools tests reference golden` prints nothing, so there is no `src/` change.

## Verdict: PASS WITH CONDITIONS (C1–C5), a recommendation for Francesco's approval

There is no blocker, and B1 is really repaired. C1 and C2 are defects in the specification, which Gate 3's first run would hit. C3–C5 are text or record fixes. None touches Decision A, the scope or the model policy. No numbered ADR is owed, and Gate 3 can stay on Sonnet.

## What is new, and whether it changes anything

- **New:** an architectural statement only. The bus process and the machine read four of Paula's words, at fifteen sites by name plus two through accessors, and ADR-0067 and Manifest `:1976` both say she "publishes nothing back".
- **Observation, timing, mechanism:** nothing changes. The amendment changes no `src/` line. Gate 3 touches only `tests/check_component_observation.sh`, `CMakeLists.txt` test and `verify` lines, and files in the release directory.
- **Why an amendment and not a numbered ADR:** the precedent is ADR-0066 A1 for Denise (ratified 2026-10-05, "b sì", and its Decision 3 "no ADR-0072 owed", `0066:420`). A1 carries the §7.5 elements: problem, seven alternatives, solution, consequences, future implications. Alternative 5 and Decision A state when a numbered ADR would become owed.

## Independently recomputed (all match the documents unless a condition says otherwise)

- **Read set.**
  - My own grep gives the flag at `am_bus.c:296, 910, 1317` and `am_machine.c:259, 329, 1287`.
  - `cursor` is at `am_bus.c:1226, 1297, 1450, 1451, 1463` and `am_machine.c:281, 282`. `samples_produced` is at `am_machine.c:283`. `initialized` is at `am_bus.c:1415`.
  - The two accessor calls are at `am_bus.c:1461, 1482`.
  - Nothing in `src/hal`, `tools/` or `am_chipset.c`. Denise's own flag read (`am_bus.c:1212`) is correctly excluded.
  - The 25 test files (22 in `tests/machine/`, plus R0519, R0520, R0530) are correct.
- **Reset callers.** There are 14 outside `am_machine.c`. Two repeat: `am_input_port.c:367` and `refexport.c:468`. Twelve are single setup calls. I opened `main.c:3017/3169` and `guest.c:156/381/496/616/852`.
- **Call counts.**
  - `bus_pa_through` has 3 callers, `am_bus_paula_sync` 4, `am_bus_deliver_samples` 3.
  - `am_pa_record_append` has 2, and `am_pa_record_close` and `am_paula_init` 1 each.
  - The callers of `am_paula_process`, `am_paula_ring_free` and `am_paula_sample_at` are one function each.
  - R15 (e) member counts: process `serial` ×4, `pa_n` ×3, and `pa`, `closed`, `frame`, `vpos` ×1 each. Append: `closed` ×1, `pa` ×1, `pa_n` ×3. Close: `pa` ×1, `pa_digest` ×1, `pa_n` ×3. R15 (f) and (g) also match.
- **Numbers from logs.**
  - X1: ring empty before every call (`min_free_slots=8`), pending 4/3/3, open-record shares 69/96/99.6 %, call counts as stated.
  - X3: ratios 6.08, 6.03 and 42.5.
  - X5: 63 and 64 resets give OK; the 65th gives CAPACITY with 128 digests and FIFO count 2; the FIFO then grows 3, 4, 5; `am_machine_step` stays OK; re-attach recovers (`logs/r0527_x_rpa3.log`).
- **Check script.** `check_citations.py` exits 0 (76 quotations, 204 citations). `check_component_observation.sh` gives 17 PASS lines in 0.40 s, with row (8) at R1, R2, R3, R6, R7, R12.
- **Citations opened.**
  - Manifest `:1970-1977`, `:1911`, `:1920`, `:2058`.
  - ADR-0067 `:140-152` and `:584-602`; ADR-0066 `:296-302` and `:398-422`.
  - node0179 `:20-26`, node0178 `:20`, `am_kbd_model.c:24-25, 408-421`.
  - State-file rows `:96, 97, 106, 111, 117, 119-125` and `PERCEPTUAL_ORACLE_MILESTONE_STATE.md:109`.
  - `test_paula_output.c:443-484` and `am_machine.c:984, 1234, 1331-1338`.
  - All carry their claims.

**B1's repair, re-run by me.**
- `golden/workbench_13/manifest.txt` has exactly three audio-hash values: 1,106 samples in 2,252 fields (first at line 9), 1,107 in 3,746 (line 10), 1,108 in 2 (line 1484). Each equals FNV-1a-64 over that many zero 4-byte samples. I computed it myself.
- I rebuilt the blind tree from `git archive HEAD` with `x4_barrier_chain_and_blind.pl <tree> 1` and ran *Workbench 1.3* at 6,000 fields. The audio hash differs from golden in **0 of 6,000** fields, and the chain is `4a1b0497da8984ee`, n = 1,872,000. This reproduces `x4_workbench_control_rerun.txt`.
- R-X2-TAIL: I rebuilt X1+X2+the exact-total patch and ran the deferred schedule at the host's exact totals. `workbench_13` gives 6,639,750 samples, hash `9652ae6cee1208f4`; `capricorn_one` 13,282,107, `013f8bdf1bcc85f1`; `state_of_the_art` 14,164,800, `8dddc395f153d836`. All three equal the host's whole-stream hashes.
- R-X6-CTRL: the head-poison build ends *Workbench 1.3* at once with `ERROR machine line failed at field 0`, with the same stderr as `x6_head_poison_control.txt`. It needed a manual step; see C5.

## Attempt-1 dispositions

I checked each against the tree.

- **B1:** applied and reproduced, as above.
- **C1 (Manifest `:1976`):** the sentence is quoted, the reading is stated, the literal alternative and its erratum are put to Francesco, and `0067:150-152` is annotated (Amends 11). It is honestly framed: A1 says the reads are "outside the literal of (a)–(d)" and calls the result "read, not met".
- **C2:** (a) is closed-world and (b) walks every `.c` of `src/` and `tools/`; P31 and P32 are added. It introduced new defects, which are C1 and C2 below.
- **C3, C4, notes 1–5:** applied, with no new unsupported claim found beyond what C3–C5 list.

## Conditions (all text or specification, before ratification and Gate 3)

**C1. The R15 (c) clause contradicts the tree and R13 (f).**
- `specs/paula_output.md:52` says `ring_overflow` is "assigned … nowhere in `am_bus.c`, `am_machine.c`, `am_denise.c`".
- `am_denise.c:2031` (`den->ring_overflow = 0u`) and `:2162` (`den->ring_overflow = 1u`) assign Denise's own flag. R13 (f) already requires exactly those two (`check_component_observation.sh:972-973`).
- As written, R15 (c) fails on the real tree, so controls PN1 and PN2 fail.
- Fix: restrict the assignment pin to Paula's receivers (`paula`, `p`) in `am_bus.c` and `am_machine.c`, or name Denise's two R13 (f) assignments as excepted. ADR text `adr_0067_a1.md:82` ("the flag is assigned nowhere outside `am_paula_process`") is correct for Paula's flag and needs no change.

**C2. Mutant P31 names a function that does not exist.**
- `specs/paula_output.md:110` adds its edit "at the start of `rx_field_close`'s body".
- `rx_field_close` is a local `int` in `rx_run` (`refexport.c:349`, set at `:530` and `:543`), so there is no body. The runner would stop with an anchor ERROR, never a false pass.
- Fix: re-anchor to `rx_run`. `adr_0067_a1.md:74`'s "the exporter's `rx_field_close`" is a label for the boundary, but say so.

**C3. A read channel is outside the "complete" read set.**
- `bus_pa_through` reads `am_paula_process`'s return status (`am_bus.c:1463`: `if (st != AM_OK || p->cursor.serial == s) return;`).
- It appears only inside the quoted text of table row D (`adr_0067_a1.md:33`). It is not classified, and R15 (a)–(c) do not pin it.
- It carries the flag's CAPACITY condition and `INVALID_ARGUMENT`, and it stops the loop silently.
- This is benign and fits class D, but it is a read path the "complete read set" and "A (every read fails or stops)" do not state.
- Fix: one sentence in A1.D1 (D) and A1.D2, plus either a pin or an A1.D6 item (P9). Mutating that `if` is not killed today.

**C4. "Closed-records-only" overstates what X2's deferred run does.**
- The deferred schedule still processes the open prefix at each line boundary. `am_machine.c:1280-1285` says so: "every closed record, then the open prefix".
- The run's own counters show it. `logs/r0527_x2b_def_workbench_13.log` has `samples_from_open=60224` of 7,452,012 (0.8 %). My re-run gave 442,927 of 13,282,107 for *Capricorn One* (3.3 %).
- The mechanism is [inferred]: a TAP at hpos 0 lands in the new open record, and the boundary sync processes it.
- The evidence still stands. It shows that when a sample is computed does not change it: host 69–99.6 % open, deferred at most 3.3 % open. But "closed-records-only" is not literal.
- Fix: relabel as "line-boundary schedule (open share ≤ 3.3 %)" in A1.D3 L2, Alternative 1, Gate 0 S5, Release Document Result 3 and spec T-OPEN-EQ. Optionally assert the deferred open share in T-OPEN-EQ.

**C5. The recipes for R-X2-TAIL and R-X6-CTRL are not reproducible as written.**
- `x6_head_poison_control.txt` says the tree is "x1 + x2 + x4 + x6head". That does not compile under `-Werror`, because `r27_dump2` is undeclared (`am_bus.c:10`).
- The forward declaration is supplied only by the first line of `x2_exact_total_patch.sh`. `x2_pool64_state_of_the_art.txt` mentions it; the head control file does not. With it added, the recorded output reproduces exactly.
- The three exact-total stderr outputs exist only as a typed transcript, `x2_exact_total_results.txt`. They are not in `logs/`, against the standing instruction.
- Fix: state or fold the forward declaration into `x2_stamped_stream_and_defer.pl`, and archive the three stderr lines in `logs/r0527_x2c_*`. Gate 3 re-homes these patches "every anchor matched exactly once", so it must be fixed there anyway.

## Notes (no change required)

1. The header and `adr_0067_a1.md:188` say "HEAD `672160ef`, revision 2 not yet committed". The commit is now `dd87c287`. The Release Document Gates row still says "61 quotations, 176 citations", where the script now reports 76 and 204. Update at the freeze.
2. `adr_0067_a1.md:55` says `cursor` "only ever grows". `cursor.entry` returns to 0 at each serial advance (`am_paula.c:389-392`), so it is monotonic only as the pair `(serial, entry)`.
3. Decision A states "no deviation, no erratum" for `:1976`. For `:1972` ("These dependencies are the line's only ones") the answer is the Denise precedent (`0066:420`, "a ratified reading, not an audit result"). A1 says "outside the literal", but one sentence saying the erratum question for (a)–(d) was answered the same way for Denise would complete the frame.
4. Manifest `:2058` says the output stream is compared exactly "per O-AUDIO-DMA". Quoting that clause in Decision B would show Francesco that the Manifest names the row. The framing of a standing deviation matches the Oracle milestone's own row (`PERCEPTUAL_ORACLE_MILESTONE_STATE.md:109`), so Decision B is fair as written.
5. *Workbench 1.3* carries no control (golden audio is silent). A1 says so plainly.
6. The R-X6-CTRL control is a rewritten patch, not Gate 0's. It has power (I re-ran it). A1 rests on nothing X6 alone carries.

## Boundaries and priority order

- **Touched:**
  - §16.3 implicit communication paths: made explicit.
  - §16.4 and §17.3 `:1972, :1976, :1977`: reads outside (a)–(d), accepted as a reading on one core, with the cores' proof carried to C-0067-CORES. Nothing is claimed across cores.
  - §6.3: ratification is Francesco's.
  - §15.6: intact. Every Paula word has one writer, and the free-slot count goes by value.
  - §17.8: the literal DMA-stream clause stays unmet via O-AUDIO-DMA, disclosed.
- **Not touched:** §14.2, §14.3 and §14.4 (no HAL change; Decision B declines one).
- **Priority order:** the change is documentation and structural pinning only. Fidelity is untouched, performance cost is nil, and maintainability improves. Scanline determinism is not traded.
- **Escalation:** none is warranted. The release document's re-decision triggers stand.

## Files

- `/home/francesco/projects/Aminds/releases/R0527_Paula_Output/docs/adr_0067_a1.md`
- `/home/francesco/projects/Aminds/releases/R0527_Paula_Output/specs/paula_output.md`
- `/home/francesco/projects/Aminds/releases/R0527_Paula_Output/docs/gate0_scratch/` (X2–X6 records)
- `/home/francesco/projects/Aminds/releases/R0527_Paula_Output/docs/gate2_blind_review_1.md`
- `/home/francesco/projects/Aminds/tests/check_component_observation.sh`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`
- `/home/francesco/projects/Aminds/src/machine/am_machine.c`
- `/home/francesco/projects/Aminds/src/machine/am_paula.c`
- `/home/francesco/projects/Aminds/src/machine/am_denise.c`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`

I edited nothing in the repository. My scratch builds are in the session scratchpad only. The approval is Francesco's.

---

## Dispositions

*Applied in A1 **Revision 3, 2026-10-06** (`docs/adr_0067_a1.md`, `specs/paula_output.md`, `docs/gate0_research.md` in place, `R0527_Paula_Output.md`, the records in `docs/gate0_scratch/`); the review text above is unedited. Each passage changed is marked **[Rev 3]**. Gates row 2: attempt 1 FAIL (B1), revision 2; attempt 2 PASS WITH CONDITIONS (C1-C5), applied as revision 3; ready for Francesco's ratification of Decision A.*

- **C1 — accepted, as the review fixes it.** R15 (c)'s assignment pin is restricted to Paula's receivers (`paula`, `p`) in `am_bus.c` and `am_machine.c` (spec §2, A1.D5 (c)); Denise's two assignments (`am_denise.c:2031` in `am_denise_init`, `:2162` in `am_denise_replay`) are R13 (f)'s (`check_component_observation.sh:973`) and named as not pinned by R15. `check_citations.py` recomputes the assignments by file and receiver. The ADR sentence at `adr_0067_a1.md:82` needed no change for Paula's flag; D5 (c) now says the same as the spec.
- **C2 — accepted.** P31 is re-anchored to `rx_run`, immediately after the `memset` statement at `refexport.c:351`; the spec says why (`rx_field_close` is a local `int`, `refexport.c:349`, set at `:530` and `:543`, no body). A1.D4 says "the exporter's `rx_field_close`" is a label for that boundary and names the reset it guards (`refexport.c:468`).
- **C3 — accepted, enforced rather than disclosed.** The return status of `am_paula_process` (`am_bus.c:1463`) is classified in A1.D1 (D) (content class A's, use class D's, `static void`, nothing returned, raised or stored) and A1.D2, and **pinned by a new R15 (h)** (`st` occurs three times in `bus_pa_through`, the one condition is `st != AM_OK || p->cursor.serial == s` with a bare `return;`). Mutants P33 (status dropped), P34 (status raises `den_record_overflow`, Alternative 2's form) and P35 (a second read) are added: **35 mutants**; PN4 gains a whitespace case. The check script recomputes (h)'s facts.
- **C4 — accepted, with one number corrected.** X2's deferred run is called "line-boundary schedule (open share ≤ 3.6 %)" in A1.D2, A1.D3 L2, What does not change, Alternative 1 (as "the nearest the tree can run, not the alternative"), Gate 0 S5 (in place), Release Document Result 3 and header, and spec T-OPEN-EQ, where the share is now asserted. **The reviewer's "≤ 3.3 %" is *Capricorn One*'s figure (442,927 of 13,282,107 = 3.34 %); *State of the Art* is 508,392 of 14,164,800 = 3.59 %** (`logs/r0527_x2c_exact_total_state_of_the_art.log`), so the text says 3.6 %, which the three logs support and 3.3 % would not. The TAP-at-hpos-0 mechanism stays [inferred].
- **C5 — accepted.** The `r27_dump2` forward declaration is folded into `x2_stamped_stream_and_defer.pl` and removed from `x2_exact_total_patch.sh` (the head-control tree without it fails `-Werror` with `'r27_dump2' undeclared`, reproduced; with it the tree builds and the control's `--out` text and stderr reproduce byte for byte). The three exact-total runs were **re-run** on the folded recipe (not retyped): `logs/r0527_x2c_exact_total_workbench_13.log`, `_capricorn_one.log`, `_state_of_the_art.log`, the same three samples-and-hash pairs as the host's. The pool-64 run was re-run too. The typed transcript and the two other records carry a Rev 3 note pointing at this. (`logs/r0527_x2c_def_state_of_the_art.log` is an older checkpoint log, untouched; the new names carry `exact_total`.) `check_citations.py --build` builds the head-control tree.
- **Note 1 — accepted.** Header and Process paragraph: HEAD `4e9c18d4`, revision 3 not yet committed; the Release Document's Gates row 1 now says 85 quotations and 239 citations (the script's report at revision 3).
- **Note 2 — accepted.** A1.D2 and P7: `samples_produced` only grows; `cursor` only as the pair `(serial, entry)` (`am_paula.c:389-392`); the script checks the lines.
- **Note 3 — accepted.** One sentence in *What this form is under §17.3 and §16.4* and one clause in Decision A: the erratum question for `:1972` is answered as for Denise (`0066:420`: "a ratified reading, not an audit result", outside "the literal of Manifest §17.3 (a)–(d)", no erratum recorded there).
- **Note 4 — accepted.** Decision B quotes Manifest `:2058`'s "per O-AUDIO-DMA" clause and says what it leaves open (the DMA-stream clause, not the output stream).
- **Notes 5 and 6 — no change** (as the review says).

`docs/check_citations.py` re-run after revision 3: exit 0 (85 quotations, 239 citations, the sweeps, the revision-2 COMPUTATION checks and the new revision-3 ones, 14 required quotations; `--build` also compiles the head-control tree). `check_component_observation.sh` was not touched (R15 is Gate 3's); no `src/` line changed (`git diff --stat 3ebcf283 HEAD -- src include tools tests reference golden` prints nothing).
