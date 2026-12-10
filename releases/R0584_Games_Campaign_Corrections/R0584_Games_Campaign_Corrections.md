# R0584 — The games campaign: the small model corrections (motor latch, CIA mirrors, port 1 in the Reference, and, if he decides, the Copper past a list's end)

**Status (2026-12-10): Gate 0 DONE, PROPOSED — awaiting Francesco's answers (`docs/gate0/domande.txt`).** Host only: no `src/` or `reference/` file has changed on any branch; no board run. Nothing in this document is ratified.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where R0556, R0557, R0563, R0565 and R0580 (Reference corrections) also sit. His form decision, as received: **"a: come R0565 (Recommended)"** (`docs/research/games_campaign/risposta.txt` on branch `research-games-campaign`): one release under SIMD Paths' register, no Roadmap change.

**Model.** Sonnet 5.5, the session in force: no deviation from the Gate Model Policy default. **Escalation decided once, here (rule 13): none.** None of the fixes introduces new CPU state or new architecture: A is one condition on a stored previous level; B is a decode step in the address map (a map change for him to approve, §6.3, not new machinery: no new state, the window table unchanged); C copies guarded additions into the Reference; D (if it enters) reuses the HALTED state of ADR-0027 A1. Gates 2 and 3 therefore stay on Sonnet unless he asks otherwise (his Q7). *(R0565 escalated for E and F, new CPU state; neither is here.)*

## What opens it

- His request (2026-12-09), as received: *"Dobbiamo fare una campagna di compatibilità software. Nella directory Amiga-floppy ci sono delle Immagini di giochi. Vorrei che Aminds fosse in grado di eseguirle sino alla schermata di gioco vero e proprio (No titoli introduttivi)."* The campaign (branch `research-games-campaign`, Roadmap §6, no Gates): 141 games, 105 reach real play with the Oracle at epsilon = 0, 5 stop on a model defect that the Frozen Reference shares, 17-18 on a protection or a bad disk, 13 open.
- His answers (2026-12-10, `docs/research/games_campaign/risposta.txt`, verbatim there): Q1 *"a: come R0565 (Recommended)"*; Q2 *"a: piccole, poi prefetch (Recommended)"*; Q3 *"b: regola da WinUAE/vAmiga"*; Q4 *"a: fuori campo (Recommended)"*; *"Audio IM2: a: prima la fonte (Recommended)"*; *"Rainbow dove: a: nella release delle piccole (Recommended)"*.

## Scope

| | title | correction | text (draft, `docs/gate0/t4_adr_drafts.txt`) | verdict of Gate 0 |
|---|---|---|---|---|
| A | *Crazy Cars II* | the motor latch takes MTR\* low in the previous OR the new pins | ADR-0061 Amendment A4 (C-DM11') | **IN.** HRM silent (the game violates the 1.4 µs setup); both pinned emulators agree; a convention amended |
| B | *Overlander* | $A00000-$BFFFFF resolves to the CIA windows by A13/A12 | ADR-0016 Amendment A2; ADR-0022 H-M2 annotated | **IN, needs his approval of the map change (§6.3).** node014B states it; the node's two binary patterns contradict its own prose (A13/A12 swapped): recorded, the prose is followed |
| C | *Live and Let Die* | the Reference carries R0578's player-2 pointing model (guarded by AM_CORES_USB_PAD2) | ADR-0034 Amendment A4 | **IN.** A pure addition to the instrument; no hardware claim |
| D | *Rainbow Islands* | a Copper MOVE to $1FA (or $1C0-$1FC) halts the Copper | ADR-0027 Amendment A2 (two forms) | **OPEN QUESTION, not decided here.** His "b: regola da WinUAE/vAmiga" cannot be satisfied: neither pinned emulator has the rule (both halt only below $40/$80, as the machine does). Q1 puts it back to him; Recommended: out of R0584, research first |
| E | *Impossible Mission II* | audio `datpend` cleared at DMA start | (none drafted) | **OPEN, NOT IN R0584.** The HRM (node00E4, node00E5, node00F2, read in full) does not say a latched data word is discarded or kept. His rule: "if not, E stays open" |

**Out, named** (his answers): the 68000 prefetch queue (a later release after a Gate 0 that looks for a source; ADR-0035 Decision 7), the 17-18 protection and disk titles, the 13 titles still open; the 8520 datasheet as a source (not admitted).

## What Gate 0 measured (host, scratch trees under `/home/francesco/aminds-build/r0584-scratch/`, never in `src/` or `reference/`)

- **The method.** Each fix compiled into BOTH trees (the machine and the Frozen Reference), env-gated in the scratch (`AM_MOTORFIX`, `AM_CIAMIRROR`, `AM_COPFIX`, `AM_AUDDATFIX`; PAD2 by `-DAM_CORES_USB_PAD2`), the Oracle at epsilon = 0 on every title, plus a baseline run of the unmodified machine (main `9d7aecb5`) for the golden/frame comparison. `docs/gate0/tools/` holds the runner and the patches as `.txt`.
- **The results** are in `docs/gate0/t3_regression_cost.txt` (the table, per title, and the reading). Summary at the head of that file.

## Dependencies

- **Base:** `main` at `9d7aecb5` (R0583, R0561, R0581, R0582 merged). The Reference patch is cut after R0580's (the ninth, tag `frozen-reference-r0580`); this would be the tenth, tag `frozen-reference-r0584`. Gate 3 starts on a `main` that carries whatever has landed since.
- **R0583** changed the board's hot functions; `check_cck_structure.sh`'s base is R0583's F image (ELF sha256 `798f7d63...`, read: `docs/gate0/t3_regression_cost.txt` section 3).
- **No other release is open** (CLAUDE.md item 1).

## Specifications (to be written at Gate 1)

| file | contents |
|---|---|
| `specs/spec.md` | rules A-C (D if he decides), state (none), changes in both trees, tests with expected values, mutants, older assertions to amend, the Oracle, the games, performance, the board |
| `specs/reference_correction_plan.md` | one patch, cut after R0580's; the tag |
| `specs/goldens_plan.md` | the acceptance set's goldens are expected UNCHANGED (t3): the plan states the check, not a regeneration |

## Acceptance (Gate 3 runs; Gate 4 reads)

- **Per correction, on the host:** the freed title reaches gameplay (*Crazy Cars II* race, *Overlander* past the poem page, *Live and Let Die* with the port-1 joystick), the machine against the corrected Reference at epsilon = 0; host tests pin each rule; every mutant is killed.
- **The acceptance set** (*State of the Art*, *Capricorn One*, *Workbench 1.3*): the Oracle PASS and the goldens identical field for field (Gate 0 already shows it with the scratch fixes, t3).
- **The games:** the regression list of t3 on the real patch.
- **Performance on the host** (R0563 C-10's benchmark, +3 % stop threshold) before any board image.

## Board sitting (Gate 4; his alone; proposed in `docs/gate0/sitting_plan.txt`)

Two rows at most (his rule: only what the PC cannot decide): *Spooky Town* rule L (B changes `am_memory_read16/write16`; D, if it enters, the per-colour-clock function), and the board Oracle on *Workbench 1.3*. The failure modes foreseen and how each is shown distinguishable on the PC are in the plan.

## Next

His answers to `docs/gate0/domande.txt` (eight questions, Italian, with Recommended options). Then Gate 1 (the amendment texts, specs and the test plan), Gate 2 (blind), Gate 3, Gate 4 with his sitting, Gate 5.
