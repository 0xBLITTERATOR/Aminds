# R0585 - Gate 1 specification: a taken SKIP does not step over a MOVE the Copper may not write (ADR-0027 Amendment A2, CC-50)

2026-12-10. Sonnet 5.5 (the release's model, his Q3 a: Sonnet for every Gate). Status: PROPOSED for ratification with the amendment text (`docs/gate1/adr_amendments.txt`, questions in `docs/gate1/ratification_questions.txt`). Gate 2 (a fresh Sonnet reviewer, separate pass) has reviewed it: `docs/gate2/review.txt`, the changes in `docs/gate2/applied.txt`. Nothing here is in `src/`, `reference/` or `docs/adr/`: Gate 1 writes no code.

**Authority.** The ratified amendment text governs this spec (Manifest 11.1): `docs/gate1/adr_amendments.txt`, ADR-0027 A2. Where they disagree the text wins and this file is fixed. Line numbers are those of the worktree `r0585-gate0-wt` (`main` `aff42c6a` source tree; no `src/` or `reference/` file differs from `main`), written **new** (`src/...`) and **Ref** (`reference/...`).

**Gate 3 works on a `main` that carries whatever has landed since.** R0585 integrates AFTER R0584 (his answer, "a: piccola release dopo R0584"). R0584's source hunks do not touch `am_chipset.c` (its `reference_correction_plan.md`), so the one hunk below rebases without a textual conflict; the rebase obligations are in `specs/reference_correction_plan.md` section 4 and section I below.

## 1. The rule, exactly

**CC-50** (a convention, the id re-read at integration; Gate 0 called it CC-18''; R0584 takes CC-49): *When a SKIP's condition holds (the beam compare and the Blitter gate, as today) and the instruction that follows it is a MOVE whose destination `cop_move_allowed` refuses, the Copper does not step over it. The MOVE is fetched in the ordinary way (IR1, IR2: its two slots are spent) and refused, and the Copper halts (`COP_HALTED`, CC-18', R0458).*

"A MOVE" is: the word at the Copper's PC has bit 0 clear (IR1 bit 0 = 0, F-CP2/F-CP4). "Refuses" is `cop_move_allowed(chipset, word & $1FE) == 0`: offset below $40; or $40-$7E with COPCON.CDANG clear (new `src/machine/am_chipset.c:4736`, Ref `:4663`; unchanged).

**Unchanged, stated so no case is missed:**
- a taken SKIP over an ALLOWED MOVE steps over it (PC + 4, no slot spent: R0505's choice);
- a taken SKIP over a WAIT or a SKIP word (bit 0 set) steps over it as today (the any-instruction skip: row R-COP-SKIP-MOVEONLY, section 8, NOT touched);
- a SKIP not taken changes nothing (the PC is not touched; the next fetch reads the MOVE as an ordinary MOVE, which CC-18' refuses if protected: the same halt, by the old path);
- `cop_move_allowed`, `cop_execute`, `am_ep_cop_class` and the HALTED exits (VB reload, a CPU access to COPJMP1/2) are unchanged.

## 2. The timing

**Two slots, then the existing halt path** (his Q1 a, "spende i due slot, come CC-18'"). The SKIP's compare cycle (`SKIP_CMP`, R0505) returns the state to FETCH1 as today; the next free even slot fetches IR1 of the MOVE, the next IR2; `cop_execute` refuses it and sets HALTED. Total from the compare: two Copper slots (4 CCK of the even-slot rhythm, not necessarily consecutive CCK), exactly what CC-18' spends on any refused MOVE. Both emulators read IR2 before the protection test (vAmiga `CopperEvents.cpp:135` before `:145`; WinUAE `custom.cpp:10678-10679` before `:10687`: hypothesis grade, `docs/gate0/t1_rule.txt` section 4). The research's scratch halted inside `SKIP_CMP` and spent none (4 CCK early): REJECTED by his Q1.

The halted Copper's PC is past both words of the MOVE (as after CC-18'; vAmiga `advancePC()` `:136` before `:145`).

**Declared residue (a), not tuned:** the choice "do not step over" is made at the compare slot from the word then in chip memory and COPCON then; the refusal is made at IR2 time from COPCON then. A CPU/blitter write to the skipped word, or a CPU write to COPCON, in the interval (the two Copper slots after the compare: about four colour clocks, longer where bitplane DMA denies the Copper its even slots) can make the two decisions disagree: peek "refused" and IR2 time "allowed" executes the MOVE (the emulators skip it); peek "allowed" and IR2 time would have refused skips it (the emulators halt). Only a list whose skipped word is rewritten (by the CPU or the blitter) or the CPU toggling CDANG inside that window shows it. Not observed in the 35 titles run, but not measured on purpose: a reasonable expectation, not a proof (ratification_check.txt U4). Pinned by T-S11 where the harness can construct it; otherwise declared only (section 4).

## 3. The exact place and the twin text

**Site:** `cop_tick`, state `SKIP_CMP`. New `src/machine/am_chipset.c:4967-4973` (the `if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_SKIP_CMP) {` block); Ref `reference/src/machine/am_chipset.c:4894-4900` (identical text, base `8aa205e5` plus the nine earlier corrections; R0584 adds none here). `cop_tick`'s `storage` parameter (`const struct am_memory *`, machine `:4909-4910`) is the memory the fetch reads from; `cop_pc` at this state is the address of the instruction AFTER the SKIP (IR1 and IR2 of the SKIP advanced it by 4).

**The hunk** (the same text in both trees; the scratch of `docs/gate0/tools/rule_machine.diff.txt` / `rule_reference.diff.txt`, without the `AM_R0585_TRACE` lines, which enter no file):

```c
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_SKIP_CMP) {
        if (cop_condition_met(chipset, timing) && cop_blitter_gate(chipset)) {
            /* R0585 (ADR-0027 A2, CC-50): a taken SKIP does not step over a
             * MOVE the Copper may not write. The PC stays at that MOVE; it is
             * fetched (its two slots are spent) and refused by cop_execute,
             * which halts the Copper (CC-18'). */
            uint16_t next = 0u;

            if (storage != NULL) {
                (void)am_memory_storage_read16(storage, chipset->cop_pc, &next);
            }
            if (storage == NULL || (next & 0x0001u) != 0u
                    || cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))) {
                chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;
            }
        }
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
        return;
    }
```

(The `storage == NULL` arm keeps today's behaviour: a Copper without memory never reaches a fetch; the arm exists so the read has a pointer to read through and costs nothing in the board build.) `am_memory_storage_read16` is the call the fetch makes (machine `:4978`): no bus cycle, no side effect. No new state, field, enum value, function or include; `cop_move_allowed`, `cop_execute` and the class table are untouched. **The twin check** (section 6, `check_r0585_twins.sh`) requires this text equal in both trees, statement for statement, with no declared form difference.

**Comments.** The block comment above `cop_execute` (machine `:4745-4775`) and the `SKIP` comment lines of `cop_tick` are annotated in place, never rewritten ("[R0585, ADR-0027 A2: a taken SKIP now halts on a protected MOVE]"). The older text "the model never fetches the skipped pair" does not exist in `am_chipset.c` (grep at Gate 1: only `tests/machine/test_copper.c:955-956`, `docs/adr/0027-copper.md:635-637` and `:723`).

## 4. The acceptance tests, where they live

**Where.** This release's own `releases/R0585_Copper_Skip_Halt/tests/host/` (CLAUDE.md: a release's new tests go in its own `tests/`). **One source built twice** (R0565's, R0584's shape): `test_copper_skip_halt.c` against `aminds_machine` and, with `R0585_TREE_REFERENCE`, against `aminds_reference`. The harness `tests/host/r0585_common.h` RESTATES `test_copper.c`'s helpers (`move_ir1`, `wait_ir1/2`, `skip_ir2`, `compose`, `list_put`, `arm`, `drive_to_hpos`, `run_to_mark`, `chip_write`, `bus_read16`) because that file defines `main()` and cannot be included (CLAUDE.md: "reuse a harness by including it from the new file"; where it cannot be, the restatement is declared, as R0584's `r0584_common.h` does). `R0585_BASE` is not a macro that makes one source behave as the base (after Gate 3 the tree carries the rule): the fail-first build of the same test source is linked against a `git archive` of the base commit (the commit before the code commit, written into the script, R0584's `R0584_BASE` form), built in a scratch tree under `/home/francesco/aminds-build/`, and never built by CMake. Every assertion a mutant must fail prints `*** T-S<n>`.

Common setup: a composed machine, DMA enabled (DMAEN | COPEN), Copper list at `LIST1` (chip RAM), armed at hpos $20 of a line so the list starts mid-field (test_copper group 3's method). SKIP words: `wait_ir1(0,0)` with `skip_ir2(7F,FE)` is "always satisfied" (the beam is past position 0,0). MARK = a MOVE to BPL1MOD with a value read back (the test_copper convention): the MARK's write observed = "the Copper went on". **The list of T-S1 and T-S2, literally:** `+0 WAIT(0,0)`, `+4 SKIP` (always satisfied), `+8 MOVE $000 <- $FFFF`, `+12 MOVE BPL1MOD <- MARK`, `+16 WAIT $FFFF,$FFFE`. (test_copper group 3's own list, the case section 5 amends, has NO leading WAIT: the SKIP is entry 0; there the halted `cop_pc` is `LIST1 + 8`.) The table's `cop_pc` and slot values below are for the list above.

| id | list (after `WAIT(0,0)`; the SKIP always satisfied unless stated) | expected |
|---|---|---|
| **T-S1** | `SKIP; MOVE $000(BLTDDAT) <- $FFFF; MOVE BPL1MOD <- MARK; WAIT end` | HALTED; MARK NOT written; BLTDDAT NOT written; `cop_pc == LIST1 + 12` (past both words of the refused MOVE at +8). **Fails on base** (the base steps over, writes MARK, reaches the end WAIT). |
| **T-S2** | the same list: the Copper's slot claims counted AFTER the SKIP's compare tick (the tick that sets `cop_state` from `SKIP_CMP` to FETCH1), and the colour clock at which HALTED is first observed | exactly **2** claims after the compare (IR1, IR2 of the MOVE), HALTED set on the second and not before (his Q1 a). Independent of the WAIT's WAKEUP claim and of the list's head (counted from the arm, the same list claims 7 = WAIT 2 + WAKEUP 1 + SKIP 2 + MOVE 2; without the leading WAIT, 4). **Fails on base** (the base never halts: it claims IR1/IR2 of MARK) **and on the scratch form** (halt set inside `SKIP_CMP`: 0 claims after the compare, 4 CCK earlier than the proposed form). Gate 3 fixes the observable (a per-CCK `cop_state`/`cop_claimed` sampling through `am_chipset_tick`, or the claim counter the harness of `test_agnus_skeleton.c` uses). |
| **T-S1b** | as T-S1 with the MOVE's first word `$F000` (register field 0, bits 15-9 set: Rainbow Islands' own `lea $dff000,a0` word, `$F000,$317C`) | HALTED, `cop_pc == LIST1 + 12`. **Fails on base.** Kills M5. |
| T-S3 | `SKIP; MOVE BPL2MOD <- X (allowed); MOVE BPL1MOD <- MARK; WAIT end` | not HALTED; X NOT written (skipped), MARK written. Regression guard (as today). |
| T-S4 | `SKIP; WAIT(...)` (bit-0 word) `; MOVE BPL1MOD <- MARK; ...` | the WAIT is stepped over (today's any-instruction skip), MARK written, no halt. Regression guard: pins the CURRENT behaviour the register row names (R-COP-SKIP-MOVEONLY), so a future correction of the row amends THIS assertion where it lives. |
| T-S5 | the SKIP NOT satisfied (compare against a future beam position, e.g. `skip_ir2` with position V=$FF): `SKIP; MOVE $000; ...` | not taken; the MOVE is fetched and refused: HALTED, `cop_pc == LIST1 + 12`; the claims after the SKIP's compare equal T-S2's, 2: a not-taken SKIP spends the same idle and compare cycles (R0505), so the MOVE's IR1/IR2 follow identically (CC-18' either way). Regression guard (the old path). |
| T-S6 | CDANG: `COPCON <- 2` (CPU write), `SKIP; MOVE $040 <- X; MOVE BPL1MOD <- MARK` | not HALTED (allowed with CDANG), X skipped, MARK written. Then CDANG clear: the same list HALTS (T-S1's shape with offset $040). The clear-CDANG half fails on base. |
| T-S7 | boundary offsets under a taken SKIP, CDANG clear: $03E, $040, $07E, $080 | $03E, $040, $07E: HALTED (the same `cop_move_allowed` as CC-18'); $080: skipped, no halt. Under CDANG: $03E HALTED, $040 and $07E skipped. The $03E/$040/$07E halves fail on base. |
| T-S8 | the word after the SKIP has bit 0 set but would look refused if read as a MOVE (`$0001`, `$0003`: IR1 of a WAIT with DA bits 0): `SKIP; $0001,$FFFE; ...` | stepped over (not a MOVE), no halt. Kills the mutant that drops the bit-0 test (M8). |
| T-S9 | after the T-S1 halt: (a) the VB reload at (0,0) clears HALTED and the list restarts: the SKIP/MOVE halt recurs the NEXT field; (b) a CPU READ of COPJMP1 with a new list resumes it (R0458's exit) | (a) the halt recurs each field (Rainbow Islands' pattern); (b) the new list's MARK lands. Regression guards of CC-18''s exits on the new halt. |
| T-S10 | `cop_pc` visible effect through the machine's own state hash: the halted state after T-S1 equals the halted state after the same list with the MOVE placed NOT under a SKIP (T-S5's not-taken form), field for field except the slots counted | the halted states (`cop_state`, `cop_pc`, `cop_ir1`, `cop_ir2`) are EQUAL: the new path ends in exactly CC-18''s state. |
| T-S11 | residue (a), only if constructible: after the SKIP's compare returns to FETCH1, a direct `am_chipset_custom_write_offset` of COPCON.CDANG := 1 before the MOVE's IR2 slot, on a skipped `MOVE $040` that the peek read as refused | the MOVE is EXECUTED (X written): the pinned behaviour of residue (a), "not the emulators'". If the harness cannot place the write between two ticks deterministically, the case is dropped and the residue stays declared-only; the Gate 3 record says which. |
| T-S12 | Machine versus Reference: T-S1, T-S2, T-S5, T-S7 run on `aminds_reference` | identical results, both trees. |

Every assertion is **fail-first on the base archive** where the rule changes (T-S1, T-S2, the clear-CDANG half of T-S6, T-S7's refused halves, T-S10 (T-S1 half) and T-S11 as measured), or a declared regression guard where it does not (T-S3, T-S4, T-S5, T-S8, T-S9): the split is recorded at Gate 3 (R0563 C-8's form).

**Mutants** (`tests/host/mutate_skip_halt.py`, R0565's `mutate_games.py` shape; each applied to the machine tree in scratch; every one must be killed, equivalent ones recorded as such): **M1** the refusal negated (`!cop_move_allowed`): T-S1/S3 kill. **M2** the PC always advanced (the rule absent): T-S1 kills. **M3** the PC never advanced (always stay on the next word): T-S3 kills (an allowed MOVE would execute). **M4** the peeked word is `cop_pc + 2` (IR2 not IR1): T-S1, T-S8 kill. **M5** the mask `$1FE` dropped (the whole word passed to `cop_move_allowed`): T-S1b kills (a MOVE word's bits 15-9 are not part of the register field; Rainbow Islands' own word is `$F000`, whole-word value above `$80`, offset 0). **M6** `cop_move_allowed` replaced by the research's scratch range ("offset in `$1C0-$1FC`"): T-S1 (offset $000) and T-S7 kill. **M7** the halt set inside `SKIP_CMP` (no slots): T-S2 kills. **M8** the bit-0 test dropped: T-S8 kills. **M9** the PC advance moved outside the condition test (the PC advances by 4 even when the SKIP is not taken): T-S5 kills (the MOVE would be stepped over instead of refused). **M10** the Reference tree's hunk reverted: T-S12 and the twin check kill.

## 5. The one older assertion that flips (amended where it lives)

`tests/machine/test_copper.c` group 3, the last case (`:955-972`): *"a satisfied SKIP over a refused MOVE does NOT halt: the model never fetches the skipped pair (D4's SKIP shape). WinUAE and vAmiga halt here - the recorded divergence of ADR-0027 A1.3, with the same trigger"*. Measured at Gate 0 on a scratch build with the rule (`docs/gate0/evidence/copper_tests_flip.txt`): `test_copper` 1 FAILED (this line), `test_copper_skip_instant` 5 checks 0 failures, `test_agnus_skeleton` ALL PASSED, `test_denise_collisions` 0 failures. **Amended in place** (CLAUDE.md: "amending an older release's assertions because a ratified rule changed is the one thing that still belongs where the assertion lives"): the case's setup is kept (a list `SKIP; MOVE BLTDDAT; MOVE BPL1MOD <- MARK`), the assertion becomes "a satisfied SKIP over a refused MOVE HALTS (ADR-0027 A2, CC-50)" and `cop_state == HALTED`; the comment above it (`:955-956`) gets the annotation "[R0585, ADR-0027 A2: was: does NOT halt]". The new behaviour's full coverage is the new file's (section 4), not this line's. Amended by Gate 3 as part of the code commit, with the annotation naming R0585.

Nothing else is amended: `test_copper_skip_instant`, `test_agnus_skeleton`, `test_denise_collisions` unchanged; the Reference-side tests that build `test_copper` against `aminds_reference` (if any, checked at Gate 3) get the same annotation.

## 6. The new machine's own obligations

1. **Size pins.** None moves: no field, enum value or struct changes. Gate 3 confirms by building the pins (`src/hal/rpi4/main.c:252-255` and the test pins as they stand).
2. **`am_chipset_state_equal`** and **the barrier hash** are unchanged (no state). The file-pin table (`tests/check_smp_barrier.sh` `R0549_PINS`) moves the pin of `src/machine/am_chipset.c` and `reference/src/machine/am_chipset.c` (each previous value kept on its line, as R0584's section F item 2 does); the barrier pins themselves move only if an acceptance output changes (it must not: section 7).
3. **CS7** (`releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh`, run by `check_cores_structure.sh`) checks every `src/machine/*.c` against `09558f1d` plus declared hunks: `am_chipset.c` changes preprocessed text, so this release's declared hunk `tests/host/declared/src__machine__am_chipset.c.patch` is cut LAST (against `09558f1d` plus every earlier declared hunk, R0584's included) and the script is amended where it lives, as R0584's F item 3.
4. **`check_cck_structure.sh --verify`** (D-A3.8, R0563) is expected to read **DIFFERS at SC1** (`enter_one_cck.part.0`: `cop_tick` is inlined into it) and SAME at SC2: measured at Gate 0 on a build with the rule, 3,612 -> 3,644 instructions, 500 in changed regions (`docs/gate0/evidence/cck_verify.txt`). **Decided BEFORE the image is built:** DIFFERS at SC1 is ACCEPTED; its consequence is the Spooky Town rule-L row (section 9). A SC2 DIFFERS or a SC1 SAME is a finding. At R0584's freeze the base moves to R0584's F image, so the Gate 4 reading is against that base (the Gate 0 reading was against R0583's). At the freeze the base moves to R0585's F Spooky image if rule L holds.
5. **Twin text** (`tests/host/check_r0585_twins.sh`, R0563's `check_ipl_text.sh` shape): extracts the `SKIP_CMP` block from both trees and requires them equal statement for statement; the line `uint16_t next = 0u;` and the `cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))` call each asserted PRESENT exactly once in each tree (so removing from both is caught: M2's twin form).
6. `check_bus_discipline.sh`, `check_smp_flip.sh`, `check_input_boundary.sh`, `check_component_observation.sh`, `check_cores_structure.sh` pass: the hunk adds no bus entry, no FP/SIMD, no cross-unit edge. `check_no_dynamic_allocation.sh` passes.
7. **The cores schedule** (Denise on core 1, the flip on core 2): the Oracle at epsilon = 0 with `AM_CORES` on *Rainbow Islands* and the acceptance set (R0563 precedent), serial and cores.

## 7. The goldens, the Oracle, the regression set

**Goldens: UNCHANGED** (`specs/goldens_plan.md`): *Workbench 1.3*, *Capricorn One*, *State of the Art* F lines equal `golden/*/manifest.txt` (0 of 3 differ, `docs/gate0/t3_regression.txt` sections 0 and 3). No golden is regenerated; a differing line STOPS Gate 3 (his word to regenerate or to fix the rule).

**The Oracle at epsilon = 0, frames AND audio**, machine against the corrected Reference: the acceptance set (6,000 / 12,000 / 12,800 fields); *Rainbow Islands* with the campaign's script `scripts/C2/rainbow_islands.txt` (13,500 fields; Gate 0: 13,500 of 13,500 exact, 14,986,947 audio samples, the rule fires 9,401 times, first hit about field 1770 and first F line that differs field 1851 FOR THE CAMPAIGN'S SCRIPT, whose first click is at 35 s; the first hit follows the click: about field 765, 1266, 1767 or 2268 for a click at 15, 25, 35 or 45 s, `docs/gate0/evidence/rainbow_click_times.txt`); and the **regression set of 35 titles**: the acceptance 3, R0565's nine (Shinobi 7,000, Double Dragon 6,000, Pang 9,000, Toki 9,000, Lionheart 1,300, Arkanoid 7,750, Xenon 4,500, Turrican 6,000, Last Ninja 3 16,000) and the campaign's 22 others plus Rainbow Islands (`docs/gate0/tools/jobs.txt`, `docs/gate0/t3_regression.txt` section 2: Gate 0 ran all 35; 34 PASS/PASS with the rule firing 0 times and F lines equal in the machine with the rule, the Reference with the rule and the UNMODIFIED machine). Expected at Gate 3: the same 34 unchanged (F lines against the unmodified machine of the base the Gate 3 builds on, so R0584's own changes are in BOTH sides: the comparison base is R0584's tip, not `main` today); Rainbow Islands changed from field 1851 and plays level 1.

**What the Oracle can and cannot show** (the same limit as R0584's NIT 9, stated): the rule is applied identically to both trees (the twin check enforces it), so the Oracle at epsilon = 0 cannot detect an error in the RULE, only a divergence between the trees. The independent evidence for the rule is the new host tests (written from the amendment text), the emulators' order, and the admitted class (a game that runs on a real A500). The Oracle's PASS on Rainbow Islands shows the two trees agree.

**The Manifest 2.3.1 reading (Gate 2 finding 1).** 2.3.1 lets the Reference be corrected "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (4.3.1) - never to follow the new machine". The primary ground truth is SILENT on this rule (A2.2), so the Reference is NOT shown wrong against it by a primary source. The reading offered, at its true grade, for his ratification (ratification question Q2): the Reference's Copper, which steps over the protected MOVE, kills the display of Rainbow Islands, a game that runs on a real A500; that is the same *admitted class* (original software that runs) on which R0458's CC-18' and R0584's corrections rest, here under the declared convention CC-50; the Reference is corrected because it is wrong against that admitted class, not to follow the machine. This is a reading of 2.3.1, not a finding of "shown wrong against the ground truth", and it does not make CC-50 a fact. If he refuses the reading (Q2 b): no Reference patch, no Oracle comparison of Rainbow Islands, and the acceptance for the game is the host tests only (the plan's section 0).

**The caveat that bounds every "unchanged"** (Gate 0 t3 section 1): the campaign's scripts decide what a title reaches; only 4 of the 35 titles take a SKIP at all (counting build, `t3` section 4). The rule fires only where a taken SKIP precedes a refused MOVE.

## 8. The register rows

- **CC-50** (the convention row of A2.7).
- **R-COP-SKIP-MOVEONLY** (open; his Q2 a): the model's any-instruction skip. Text in `docs/gate1/register_row.txt`, to be written into `SIMD_PATHS_MILESTONE_STATE.md`'s register at freeze, NOT by this Gate.
- R-DM-GAMES gains "R0585: Rainbow Islands reaches level 1".
- H-1 (ADR-0027's CC-18' hardware trigger) gains "A2 shares it".

## 9. The board (outline; Bare-Metal Target Validation is Francesco's alone)

Two rows (his Q4 a; `docs/gate0/sitting_plan.txt` holds the failure modes and how each is shown distinguishable on the PC before an image is delivered, Gate 4):

| kernel | log name | result to check |
|---|---|---|
| `kernel8-r0585-f-spooky.img` (image F, *Spooky Town* in the drive) | `r0585_f_spooky.log` | rule L: `lead_min_us >= -5000` in every window (`rule_l_reader.py`); `throttled` 0; `ratio` 100. Mandatory: `check_cck_structure.sh` reads DIFFERS at SC1 (item 4). |
| `kernel8-r0585-hash-rainbow.img` (barrier-hash image, *Rainbow Islands* in the drive; ONE left click on the cracktro at any moment after 15 s, recorded by the capture as a `[BI]` line) | `r0585_hash_rainbow.log` | the board Oracle (`tools/board_compare.sh`) PASS, no difference for the fields up to 600 fields (12 s) after the click. The only row that runs the new branch on the board (no other title fires the rule; without a click the cracktro waits and the rule does not fire). |

Kernels and sha256 are written at Gate 4; images are built at Gate 4 in `/home/francesco/aminds-target-images/`, one folder per kernel. The rollback is whatever is shipped at freeze (R0584's image if it ships one, else `kernel8-r0583-shipped`, sha256 `2863b1049d986b1fa46c5f9f936d705fc3f4c6c2922d6fe3cac522008136c643`). Workbench 1.3 and every other title are NOT rows (the PC decides them; the rule does not fire).

## 10. Performance (host first; the board decides, section 9)

- R0563 C-10's benchmark (`releases/R0545_Bus_CIA_Research/tools/bench_bus.c`, shipped posture, `am_machine_step` loop, trivial sinks, no hashing; ROM and ADFs in place): median of at least five runs, the instrument's spread stated, `taskset -c 3`, interleaved, on *Workbench 1.3* (2,000 fields) and *Spooky Town* (6,000 fields), base (the tree the release builds on) against the release. **Stop threshold: a slowdown above +3 % on either title** stops Gate 3 for a look before any board image is built (R0563's precedent; his +3 % rule). Recorded either way. Gate 0's estimate: +0.2 % on *State of the Art*, the SKIP-heaviest title, within the base's own spread (`t3` section 5); it is not that bench.
- The added work: one `read16` and a compare per TAKEN SKIP, nothing on any colour clock that is not a SKIP's compare slot.
- R0584's own bench had to be recovered once (+4.94 % on Spooky): this release's bench is taken on R0584's tip, so a regression of R0584's own does not show as R0585's.

## 11. The verify integration

Gate 3 adds to `CMakeLists.txt`, after R0584's block: `set(R0585_TESTS ${CMAKE_SOURCE_DIR}/releases/R0585_Copper_Skip_Halt/tests/host)`; `test_copper_skip_halt` (against `aminds_machine`) and `test_copper_skip_halt_ref` (`R0585_TREE_REFERENCE`, against `aminds_reference`); `add_test` names `copper_skip_halt`, `copper_skip_halt_ref`, `skip_halt_twins` (`check_r0585_twins.sh`), `skip_halt_refguard` (`check_reference_correction_r0585.sh`, R0584's harness extended to the eleventh patch in this release's own file); `echo "Running R0585 ..."` / `COMMAND` pairs in the `verify` chain after R0584's T-REFGUARD; the new executables in the `verify` `DEPENDS`. The mutants, the goldens check, the Oracle, the regression runs, the benchmark and the exporter identity are Gate 3 runs OUTSIDE ctest (by name, as R0565's and R0584's). `verify` PASSES at the code commit and at the freeze (clean-clone verify at the freeze, as R0583's).

## 12. The order of work at Gate 3 (after Gate 2 and his ratification)

0. The ratified text is written into `docs/adr/0027-copper.md` as A2, with the annotations of its section A2.6 (the A1.3 SKIP paragraph `:635-637`, A1.5's last test bullet `:723`); the CC- id and the amendment letter are re-read.
1. Tests first, written from the text; fail-first on the base archive recorded (the split of section 4).
2. The change, both trees: the machine by an ordinary edit, the Reference by the patch (`specs/reference_correction_plan.md`); the manifest, the README row, the guard; the twin check; the declared hunk and the pins; the older guards' counts; the amended `test_copper.c` line. `verify` PASSES.
3. The mutants: every one killed (equivalents recorded).
4. The goldens check: unchanged. A difference stops the Gate.
5. The Oracle and the 35-title regression on R0584's tip (serial and cores), described in words.
6. Performance (section 10): under +3 %, or stop.
7. The board images and the `check_cck_structure.sh` reading; the record; the Italian run sheet.

## 13. Out, named

The any-instruction skip (row R-COP-SKIP-MOVEONLY, his Q2 a); the `$1FA` / `$1C0-$1FC` range rule of the first scratch (neither emulator has it); every other title of the campaign; Rainbow Islands' behaviour past level 1 (his request was "fino alla schermata di gioco vero e proprio"); the strobe exit, COPEN's toggling, the exact instant of the halt within IR2 (A1.3's own open items). No scratch hunk (`AM_SKIPCHK`, `AM_COPFIX`, `AM_R0585_TRACE`, `getenv`, `fprintf`) enters any file.
