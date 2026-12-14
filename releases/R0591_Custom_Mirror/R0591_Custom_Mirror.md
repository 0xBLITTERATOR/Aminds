# R0591 - The custom registers repeat across the $DF bank (Blade Warrior; ADR-0016 Amendment A3)

**Status (2026-12-14): FROZEN 2026-12-14 (his "a: congela e unisci (Recommended)"; Gate 1 RATIFIED 2026-12-14, his Q1-Q5 "a"; Gate 2 PASS WITH CHANGES, applied; Gate 3 A3 in `src/` and as the Reference patch `reference/corrections/R0591_custom_mirror.patch`; Gate 4 both rows PASS; Gate 5 record `docs/gate5_freeze.txt`).** Branch `r0591-gate0`, worktree `/home/francesco/aminds-build/r0591-gate0-wt`, from `main` e884ae3e.

**Milestone.** *State of the Art* (`STATE_OF_THE_ART_MILESTONE_STATE.md`), the "games" block (the R-DM-GAMES family, where R0556, R0557, R0563, R0565, R0580, R0584, R0585 and R0586 also sit); a games correction that touches the Reference is the **thirteenth** and moves the baseline the acceptance sitting reads. His answer that opens it, as received (`docs/research/games_next/risposta.txt` on branch `research-games-next`, 2026-12-14): D1 *"a: piccola release prima di R0590 (Recommended)"*, whose option text read: *"Come gli specchi dei CIA di R0584: convenzione dichiarata presa dagli emulatori, ADR-0016 da emendare con la tua ratifica. Serve una sua seduta (regola L su Spooky + una riga su Blade Warrior). Il costo in velocita' non e' ancora misurato. La seduta finale R0590 viene comunque dopo, sull'immagine di quel momento."* Also from that file: D2 *"a: restano aperti (Recommended)"* (the six titles without a cause stay open), D3 *"a: fuori campo (Recommended)"*.

**Number.** R0591, not R0589: R0589 (the unpaced instrument) and R0590 (the final sitting) are already named in his R0588 answers; releases are sequential and permanent (Manifest 10.1). R0591 lands **before R0590**.

## Model

**Sonnet 5.5** (`claude-sonnet-5-5`), the session in force; the Gate Model Policy default. **Escalation decided once (rule 13): none** (`docs/gate0_research.txt` section 9): a memory-map convention of A1's and A2's kind, two lines per tree, no new state, no new architecture. Whether Gate 2 runs on Opus is his Q5. Trailer discrepancy recorded as R0584's D-1: the brief's commit trailer names Opus 5.5, the session is Sonnet 5.5; commits carry the brief's trailer as instructed.

## What opens it

*Blade Warrior* (ImageWorks 1989; the cracked ADF read in place) reads JOY1DAT at `$DF000C`, not `$DFF00C` (`move.w $DF000C,d0` at `$EA82`; `move.w #$0C00,$DF0034` for POTGO at `$EBAA`). The machine and the Frozen Reference leave `$DF0000-$DFEFFF` UNMAPPED (ADR-0016 :114, H-M2 open), so the joystick is never read and the game ignores every input; both agree (Oracle PASS over 21,000 fields: a PASS of "no change"). The research's trial (`AM_CUSTMIRROR`, `docs/research/games_next/trials/am_memory_custmirror.diff.txt`) decoded the bank as the custom registers at `address AND $1FE`: the game plays, machine and Reference agree over 21,000 fields, the three acceptance goldens do not change.

## Scope

**One rule** (`specs/spec.md` section 1): a CPU access with `A23-A16 = $DF` is a custom-register access at register offset `address AND $1FE`, class ARBITRATED, both directions, the existing word and lane rules. **Form:** the table row `$DFF000-$DFFFFF` becomes `$DF0000-$DFFFFF` and `custom_reg_for_cycle`'s gate `(masked & $FFFE00) == $DFF000` becomes `(masked & $FF0000) == $DF0000`; two lines in `src/machine/am_memory.c` and the same two in `reference/src/machine/am_memory.c`. **The range** is his Q2 (the whole `$DF` bank as tested, `$DF0000-$DFEFFF` only, or also `$DE` and `$C80000-$D7FFFF` as the emulators): Gate 0's finding that the tested trial also decodes `$DFF200-$DFFFFF`, beyond the brief's `$DFEFFF`, is in `docs/gate0_research.txt` section 4.

**Out, named:** `$DE0000-$DEFFFF`, `$C80000-$D7FFFF`, `$D80000-$DDFFFF` (H-M2 stays; register row R-CUST-MIRROR-RANGE); the six titles without a cause and the three out of campaign (his D2, D3); every other title. No scratch hunk (`AM_CUSTMIRROR`, `AM_MIRSTATS`, `getenv`, `fprintf`) enters any tree.

## What Gate 0 found

- **Sources** (`docs/gate0_research.txt` sections 2-3): the authorized sources are silent on the decode (node00D3 "Reserved. Do not use"; the corpus holds no Gary/Agnus chip-select text; no schematic) and node0011 says *"No other access address is valid"* for the registers: the change is a **declared convention** (his Manifest 6.4 waiver), class of CC-46 and CC-50, NOT a reading of the manual (unlike A2). Hypothesis-grade: WinUAE 975a167c `memory.cpp:2968` and vAmiga 7ae95310 `Memory.cpp:880-897` agree on the `$DF` bank (and on `$DE`, `$C0-$D7`; they differ on `$D8-$DD`); vAmiga decodes `(addr >> 1) & $FF` (:2400-2404); WinUAE's `custom.cpp` handlers are not in the local copies (unverified half). Original software: Blade Warrior, one address.
- **The title** (re-measured with a counting build): first access at field 4,752, then one read per field from 4,973; 21,897 decode hits in 21,000 fields, all reads at `$DF000C`, **no write** (the POTGO write never executes in the research's script), none in `$DFF200-$DFFFFF`.
- **The regression and goldens** (section 7, measured): 44 titles counted (the 35 of R0585's list, seven of research-games-next, Spooky Town, Eon A): **zero** accesses to the bank outside the register page in all 44, so their F lines are unchanged by construction; the three goldens 0 of 12,800 / 12,000 / 6,000 F lines differ. **Blade Warrior**, the final form in machine and Reference, 21,000 fields: Oracle epsilon = 0 frames PASS and audio PASS (first 20,000 fields), the pair's F lines equal, the F lines differ from the unmodified machine from field 16,001 (the script's first direction press). A direction press added at field 5,200 is felt at field 5,202; at 4,800 it is not (`docs/gate0_research.txt` section 6).
- **The board cost** (section 8): `check_cck_structure.sh --verify` on the final form: SC1 SAME; **SC2 DIFFERS at `am_memory_read16` and `am_memory_write16`** (1 instruction each): the Spooky Town rule-L row is required (D-A3.8). The host cost is measured at Gate 3.
- **The sitting** (`docs/gate0/sitting_plan.txt`): rule L on Spooky (required) plus a board Oracle on Blade Warrior with ONE joystick press, feasible through the `[BI] joy sw` record.

## ADRs touched

| ADR | amendment | what | convention / row |
|---|---|---|---|
| 0016 (address map) | **A3** (A1, A2 on the file) | D1 row :114 and the `$DFF000-$DFFFFF` row annotated; H-M2 re-decided for the `$DF` bank | CC-52; rows R-CUST-MIRROR-HW, -RANGE, -POTGO |
| 0023 A1 | none | the base-plus-patch procedure is cited | |

## Authority

Manifest v2.2 -> this document -> the ratified A3 text -> the specifications (`specs/`) -> the acceptance tests -> the existing implementation (Manifest 11.1). The Frozen Reference is corrected by base plus patch (ADR-0023 A1; `reference/README.md` "The procedure"): ONE patch, the **thirteenth**, after R0586's twelfth, tag `frozen-reference-r0591` (his Q3). Architectural Authority (6.3): the map change is his to ratify; the reading under Manifest 2.3.1 (a convention the Oracle must be able to compare, not a behaviour shown wrong against the sources) is asked in Q3.

## Dependencies

- **Base:** `main` e884ae3e (R0586, R0587 merged; the Reference carries twelve corrections). R0589 (HAL instrument) does not touch `reference/` or `am_memory.c`. R0591 integrates before R0590 (final sitting). No other release is open besides those named in `STATE_OF_THE_ART_MILESTONE_STATE.md`.
- **Rollback and freeze-time guards.** The rollback image is whatever is shipped when R0591 freezes (`kernel8-r0586-shipped` or its successor).

## Specifications (Gate 1 drafted them; ratification precedes Gate 3)

| file | contents |
|---|---|
| `docs/gate1/adr_a3_draft.txt` | the ADR-0016 A3 text, convention CC-52 (NOT ratified) |
| `docs/gate1/domande_draft.txt` | his questions, Italian, five, NOT asked (the coordinator asks after a fresh check) |
| `specs/spec.md` | the rule, the form (two lines), the timing, tests T-M1..T-M10 with assertions, mutants, the Oracle and regression, the board, the register rows |
| `specs/reference_correction_plan.md` | one patch, one file, cut after R0586's; the tag |
| `specs/goldens_plan.md` | the three goldens expected UNCHANGED (a stop, not a regeneration) |

## The sitting (Gate 4; his alone)

Rows proposed (final choice his Q4): **(1) Spooky Town, rule L** on the F image, `--expect-boost` (required: SC2 DIFFERS; rule L is proven only with the 1.8 GHz boost); **(2) a board Oracle on Blade Warrior** (hash image with the USB pad; one direction press after about field 5,000; 600 fields after it). The foreseen failures and how each is told apart on the PC are in `docs/gate0/sitting_plan.txt`. R0590 is later and reads the image of its moment.

## Open items for Gate 1 (after his answers)

D-1 the trailer note above. D-2 the fresh-agent check of `domande_draft.txt` (the standing rule; the coordinator runs it). D-3 `$DFF200-$DFFFFF`: decided by Q2. D-4 the write half has no title run: carried by T-M2 and the row R-CUST-MIRROR-POTGO. D-5 the older assertions that pin `$DF0000-$DFEFFF` unmapped (Gate 3 greps and amends them where they live).
