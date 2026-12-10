# R0585 — The Copper halts on a skipped MOVE it may not write (Rainbow Islands; ADR-0027 Amendment A2)

**Status (2026-12-10): Gate 0 DONE, PROPOSED — awaiting Francesco's answers to `docs/gate0/domande.txt` (five questions, Italian).** Host only: no `src/` or `reference/` file has changed on any branch; no board run, no image. Nothing in this document or in `docs/gate0/` is ratified; the draft amendment (`docs/gate0/t6_adr_draft.txt`) is not placed in `docs/adr/`.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where R0556, R0557, R0563, R0565, R0580 and R0584 (Reference corrections) also sit. His form decision, as received (`docs/research/games_campaign/risposta.txt` on branch `research-games-campaign`): *"b: regola da WinUAE/vAmiga"* (the rule is taken from the two emulators at their pinned commits and written as a declared convention, under his explicit section 6.4 waiver); *"a: fuori, ricerca breve (Recommended)"* (R0584's Gate 0 question: out of R0584, a short research first); *"a: piccola release dopo R0584 (Recommended)"* (the research's finding: its own small release, R0585, this rule only, an amendment of ADR-0027; R0584 goes on without reopening anything).

## Model

- **The model actually in force: Sonnet 5.5** (model id `claude-sonnet-5-5`, stated by the session). Read from the settings, not assumed: this repository's `.claude/settings.json` carries a `permissions` block and **no model key** (`grep -c model` = 0); the user-level `~/.claude/settings.json` carries a `modelSettings` entry for `claude-opus-5-5` only (`effortLevel: high`) and none for Sonnet, so the effort is the harness default for Sonnet. **A recorded discrepancy, not hidden:** the brief for this Gate told the session to end every commit message with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` (the owner's standing rule for this repository); the model in force is Sonnet 5.5. The trailer is used as instructed; the session cannot observe which model served a given response (CLAUDE.md states this limit). The same situation is R0584's D-1.
- **Escalation decided once (rule 13): none** (`docs/gate0/t4_board_cost.txt` section 3): no new CPU state or architecture; `COP_HALTED` is R0458's. The `gate-*` subagents are not invoked. Whether Gate 2 runs on Sonnet or Opus is his Q3.

## What opens it

- The games campaign (2026-12-09/10, branch `research-games-campaign`, Roadmap section 6): *Rainbow Islands* (Taito, 1987; the cracked ADF read in place) never enables DMA after its loader hands over; the model's Copper clears `DMAEN` at field 3294. The first research (C2) blamed a MOVE to `$1C0-$1FC`; R0584's Gate 0 read both emulators and found no such rule; the short research (`rainbow_copper.txt`, `rainbow_copper_check.txt`) found the real one: after the list's last WAIT the Copper reads the game's entry code as instructions, a SKIP (words `$41F9,$00DF`) is taken at line 255, and the instruction it skips is a MOVE to register `$000` (words `$F000,$317C`), which the Copper may never write. The model steps over it unread; both emulators test the protected address first and halt, even though the MOVE is skipped. vAmiga, run at the pin, plays the game and stops its Copper exactly there.
- ADR-0027 A1.3 had already recorded this very divergence ("a satisfied SKIP over a protected MOVE does not halt; all three secondary implementations halt ... recorded with H-1's trigger and pinned by a test"). The campaign shows it is not harmless.

## Scope

**One rule** (`docs/gate0/t1_rule.txt`): *when the Copper takes a SKIP and the instruction after it is a MOVE whose destination `cop_move_allowed` refuses, the Copper does not step over it: the MOVE is fetched (its two slots spent) and refused, and the Copper halts (CC-18', R0458).* Form: in `cop_tick`'s `SKIP_CMP` state, read the word at `cop_pc`; if it is a MOVE that `cop_move_allowed` refuses, leave the PC on it, else advance by four as today. No new state, field or enum value; one hunk of about a dozen lines in `src/machine/am_chipset.c` and the same hunk in `reference/src/machine/am_chipset.c` (`docs/gate0/tools/rule_machine.diff.txt`, `rule_reference.diff.txt`).

**Out, named:** the model's skipping of ANY instruction after a taken SKIP, where both emulators and node002A skip only a MOVE (register row proposed, Q2); the `$1FA` / `$1C0-$1FC` rules of the first scratch trial (not the emulators', not the mechanism); every other title of the campaign. No scratch hunk (`AM_SKIPCHK`, `AM_COPFIX`, `AM_R0585_TRACE`, `getenv`, `fprintf`) enters any file.

## What Gate 0 found (the proof, the regression, the board, the form)

- **The timing** (`t1_rule.txt` section 4): both emulators read IR2 (the second slot) before the protection test, so a skipped protected MOVE costs its two slots as CC-18' does. The proposed form spends them (leaving the PC on the MOVE); the research's scratch halted in the SKIP's compare state and spent none (4 CCK early). His Q1.
- **Proof** (`t2_proof.txt`): scratch machine and scratch Reference with the rule, the campaign's own script `scripts/C2/rainbow_islands.txt`, 13,500 fields: level 1 with input (score 100 to 2,150, rainbows, enemies, "ROUND 1 READY !"), frames and audio Oracle at epsilon = 0 **PASS** (13,500 of 13,500 exact; 14,986,947 audio samples), F lines of the pair equal. Without the rule: one distinct frame hash after field 3,400; with it, 3,045.
- **Regression** (`t3_regression.txt`): all 35 titles of the research's list run (the research ran 20; the 15 it missed included): 34 titles PASS/PASS at epsilon = 0 with F lines identical in the machine with the rule, the Reference with the rule and the unmodified machine, **the rule fired 0 times in any of them**; the acceptance set's goldens unchanged (0 of 3 differ), R0565's nine unchanged. Only *Rainbow Islands* changes (9,401 firings). A counting build shows only 4 of the 35 titles take a SKIP at all, and that the model's any-instruction skip is exercised by three of them (Giana Sisters 1,100 times, Desert Strike twice, Rainbow Islands' earlier lists 1,513 times: a measured trigger for the register row, Q2). Host A/B timing +0.2 % (State of the Art).
- **The board** (`t4_board_cost.txt`): `check_cck_structure.sh --verify` run on a build with the rule reads **DIFFERS at SC1** (`enter_one_cck.part.0`, 3,612 to 3,644 instructions, 500 in changed regions; SC2 all ten functions SAME). The Spooky Town rule-L row is therefore required (his D-A3.8 rule); `docs/gate0/sitting_plan.txt` proposes two rows (Spooky Town rule L; the board Oracle on Rainbow Islands with one click, the only run that executes the new branch: no other title fires the rule, and without a click Rainbow's cracktro waits and the rule does not fire either).
- **Tests that flip** (`t6_adr_draft.txt` A2.6): of the four Copper tests built and run on the rule (`test_copper`, `test_copper_skip_instant`, `test_agnus_skeleton`, `test_denise_collisions`), one assertion flips: `tests/machine/test_copper.c` group 3's last case (the A1.3 pin, "a satisfied SKIP over a refused MOVE does NOT halt"). It is amended where it lives (the ratified rule changed) and the new behaviour gets its own test in this release's `tests/`.

## ADRs touched

| ADR | amendment | what | convention / row |
|---|---|---|---|
| 0027 (the Copper) | **A2** (A1 is the only one on the file) | the SKIP paragraph of A1.3 and A1.5's last test bullet annotated, not rewritten | CC-18'' (the id re-read at Gate 1) ; row R-COP-SKIP-MOVEONLY (open) |
| 0023 A1 | no amendment | the base-plus-patch procedure is cited | |

## Authority

Manifest v2.2 → this document → the ratified amendment text → the specifications (`specs/`, Gate 1) → the acceptance tests → the existing implementation (Manifest section 11.1). The Frozen Reference is corrected by base plus patch (ADR-0023 A1; `reference/README.md` "The procedure"): ONE patch, the **eleventh**, after R0584's tenth, tag `frozen-reference-r0585` (his Q5). Architectural Authority (section 6.3): the rule is a convention amending an ADR; it is his to ratify.

## Dependencies

- **Base:** `main` at `aff42c6a` (R0583, R0561, R0581, R0582 merged; R0584 not yet). **R0585 integrates after R0584** (his answer; release numbers are one sequence, integration serial, `CONCURRENT_RELEASE_PROTOCOL.md` rule 4).
- **R0584** (ratified, in Gate 3, branch `r0584-gate0`): touches `am_drive.c`, `am_memory.c`, `am_pointing_model.*` and the Reference's copies; **not `am_chipset.c`** (its `reference_correction_plan.md`, "no change to `am_chipset.c`"; `git diff --stat main..r0584` shows no chipset file). R0585's source hunk therefore rebases without a textual conflict. What R0585 must still do at integration: (1) cut the Reference patch AFTER R0584's (base `8aa205e5` plus ten patches, line numbers exact for the sequential application; the patch file name `R0585_copper_skip_halt.patch` sorts after `R0584_...`); (2) raise "ten correction(s)" to eleven in the guards R0584 raised from nine to ten (the eight older `check_reference_correction_r05xx.sh`, R0584's own, the T-REFGUARD echo lines in `CMakeLists.txt`) and the Reference README's table and `MANIFEST.sha256` (rebase conflicts there are expected and mechanical); (3) re-read the CC- id (R0584 takes CC-49) and the amendment letters; (4) move `check_cck_structure.sh`'s base at the freeze to R0585's own F Spooky image if rule L holds (R0584 will have moved it to its own: R0585's SC1 reading above is against R0583's, the base on `main` today; at integration the check is re-run against R0584's base, the reading is then expected to be the same shape change).
- **Rollback and freeze-time guards.** The rollback image is whatever is shipped when R0585 freezes (R0584's, or `kernel8-r0583-shipped`, sha256 `2863b1049d986b1fa46c5f9f936d705fc3f4c6c2922d6fe3cac522008136c643`, if R0584 has not shipped an image).
- **No other release is open** besides R0584 (CLAUDE.md item 1).

## Specifications (Gate 1 writes them; Gate 0 proposes the shape)

| file | contents |
|---|---|
| `docs/gate1/adr_amendment.txt` | the ADR-0027 A2 text, from `docs/gate0/t6_adr_draft.txt` |
| `specs/spec.md` | the rule (exact statement, site, both trees), the timing, the tests named with assertions, mutants (the refusal negated; the PC advanced always; the read of the wrong word; `cop_move_allowed` replaced by the `$1C0-$1FC` range), the older assertion amended, the Oracle and games list, the verify integration, the board, the register rows |
| `specs/reference_correction_plan.md` | one patch, one file, cut after R0584's; the tag |
| `specs/goldens_plan.md` | the acceptance set's goldens are expected UNCHANGED (Gate 0: 0 of 3 differ against `golden/*/manifest.txt`, `docs/gate0/t3_regression.txt`); a stop, not a regeneration, if a line differs |

## Acceptance tests (Gate 3 runs; Gate 4 reads)

- **On the host, in this release's own `tests/host/`:** a test building the Copper list `WAIT; SKIP (taken); MOVE $000; MOVE ...` against the machine AND the Reference, asserting the halt (state, PC, the CPU's even-slot count after the MOVE's two slots: the timing of Q1), the skip over an allowed MOVE, a WAIT and a SKIP unchanged, a SKIP not taken, CDANG set with a MOVE to `$040` (skipped over, since allowed) and clear (halts); each new behaviour FAILS on the base, every mutant killed.
- **The Oracle at epsilon = 0** (frames and audio) on *Rainbow Islands* with the campaign script, the acceptance set, R0565's nine titles and the campaign's regression list (`t3_regression.txt`).
- **The checks:** the Reference guard for the eleventh patch, the CS7 identity with this release's declared hunk, `verify`.
- **The board:** `docs/gate0/sitting_plan.txt`; the sitting is his alone.

## Open items for Gate 1

D-1: the trailer/model discrepancy above (as R0584's D-1). D-2: the fresh-agent check of `domande.txt` before it reaches him (the standing rule); not run at Gate 0. D-3: the rule's four-clock residue (`t1_rule.txt` 4 (a)): Gate 1 decides whether it is declared only or pinned by a test. D-4: whether Rainbow Islands' remaining behaviour past level 1 is a goal of this release (it is not: his request was "fino alla schermata di gioco vero e proprio").
