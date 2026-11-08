# R0553 — Denise's replay: what is late on *Spooky Town*, and the path to take

**Status: FROZEN 2026-11-08 (Gates 0-5 complete); merged to `main` at the freeze.**
- ADR-0042 Amendment A1 is RATIFIED 2026-11-08. His words, verbatim: *"R0553 A1: ratifico"*.
- Gate 3: the full verify passed at `22ca2498`, and the Oracle is at epsilon = 0 on the three titles and *Spooky Town*, serial and cores.
- Gate 4: the sitting of 2026-11-08 read PASS (`docs/gate4_sitting_reading.md`). On *Spooky Town*, Denise is over a line in 0 of 70 valid windows (it was 30 of 71). The board Oracle PASSed on three titles.
- R-SPEED-SPOOKY stays open with R0555.
- The freeze: `docs/gate5_freeze.md`.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), the release R0552 §11 proposed as "Denise's SIMD path".

**Model.** Opus 5.5, the session in force (rule 14 deviation; the policy default is Sonnet). The research ran in an Opus subagent, in a scratch worktree (`/home/francesco/aminds-build/r0553-g0-wt`, branch `r0553-g0-research`, not merged).

## The result of Gate 0, in short

All timings are on the host. Host time per line tracks the board's `D_1`, with a correlation of 0.986 on *Spooky Town* and 0.990 on *Capricorn One* [measured].

1. **What is late is Denise's sprite phase, with nothing to show.**
   - In *Spooky Town*'s slow stretches (t = 65-95, 355-365) all eight sprite channels are armed with both data words 0, and no sprite register is written.
   - `den_spr_quiet` requires no channel armed (`am_denise.c:1713-1726`, ADR-0042), so it never sets. The sprite phase therefore runs on every period, and the quiet run (`:2164`) never runs, the border included.
   - The sprite phase is 41-42 % of the replay there on the host; on *Capricorn One* it is 1.8 % [measured].
   - A model over the board's `D_1` (R² 0.994) puts about 59,000 of the 110,004 cycles at t = 80 in it [computed, model].
2. **Collision is the second cost on every title.** It is 15-18 % of the replay on *Spooky Town* and 36 % on *Capricorn One* [measured]. Almost all of it is a 16-iteration loop (`:956-960`).
3. **(A) auto-vectorisation does not act on either of these.**
   - It gains 0.8 % of the replay on *Spooky Town* and 1.9 % on *Capricorn One*.
   - It puts SIMD into a function that runs on core 0 (`am_den_record_append`).
   - It fails today's FP/SIMD scan [measured].
4. **What the prototypes measured,** as the change in replay time on the host (*Spooky Town* t = 65-95 / *Capricorn One* heavy):
   - the two scalar changes, built with no SIMD at all: **−61.1 % / −36.6 %**;
     - the sprite quiescence predicate extended to armed channels with zero data and empty shifters (an amendment to ADR-0042, in the machine only);
     - collision visiting only its set bits;
   - NEON alone (the sprite converters and the collision keys): −35.8 % / −24.4 %;
   - everything together: −62.7 % / −39.6 %.
   - **The Oracle stays at epsilon = 0** against the Frozen Reference on all four titles, the acceptance set and *Spooky Town* (18,500 fields), for every prototype [measured]. These were serial-schedule runs; the cores schedule's own Oracle was not run.
5. **The Roadmap's named paths are smaller here.** Planar-to-pixel is 15-27 % of the replay and the palette 2-5 % [measured]. A NEON planar-to-pixel pays only after a per-word restructure of the replay [inferred].

None of this is a board figure. The board reading is the K image, before and after, and the sitting is Francesco's.

## Gates

| Gate | state |
|---|---|
| 0 | DONE 2026-11-08 (the research record; his scope decision) |
| 1 | DONE 2026-11-08: `docs/adr_0042_a1.md`, revision 1 (D1-A1 to D4-A1; A1.3 the collision walk, not an amendment) |
| 2 | DONE 2026-11-08: blind review 1 (Opus), FAIL WITH BOUNDED REMEDIATION (`docs/gate2_blind_review_1.md`); discharged by revision 2 (table below); the review's closing answer needs no second pass |
| ratification | **done 2026-11-08**: *"R0553 A1: ratifico"* |
| 3 | DONE 2026-11-08 (`docs/gate3_implementation_notes.md`): D1-A1 and A1.3 in `am_denise.c`; test_denise_sprq and its ten mutants; full verify PASS at `22ca2498`; Oracle epsilon = 0 (three titles, serial and cores; *Spooky Town*, rows byte-identical to the pre-R0553 machine) |
| 4 | DONE 2026-11-08 (`docs/gate4_sitting_reading.md`): K before/after, the shipped image with his statement, board Oracle PASS on three titles |
| 5 | DONE 2026-11-08 (`docs/gate5_freeze.md`): merged to `main`; the shipped image `kernel8-r0553-shipped.img` |

**His words that open Gate 1, before his question on HAM7 was answered:** he asked whether implementing HAM7 would make the invisible sprites visible. The answer, recorded: no. The sprite-armed stretches (t = 65-95, 355-365) have 0 BPU = 7 clocks; HAM7 changes the playfield planes 5 and 6, not a sprite's own data words; and a sprite pixel with both data words 0 is code 00, transparent, in any playfield mode. After that answer he decided *"R0553 (Q1 a; Q2 a)"*.

## Gate 2 blind review 1: the discharge (revision 2 of `docs/adr_0042_a1.md`)

| finding | what it asked | what revision 2 does |
|---|---|---|
| B1 a | the guard string is check 17, not 15 | A1.5 item 1 names check 15 (`:310-320`) and check 17 (`:343-344`) |
| B1 b | the in-tree `am_chipset.c` holds no Denise engine | Scope says so; only the Reference's copy keeps D1 |
| B1 c | "each bit's LAST production" is the code comment | A1.3 quotes the comment (`am_denise.c:956`) and ADR-0066 D4 separately |
| B1 d | rule 13's trigger misstated | the header cites Gate 0's finding (§4 item 2) |
| B1 e | J3's rejection is Alternative (I), and D2 says "per line" | A1.4 J3 cites Alternative (I) |
| B2 | D1-A1 against J2 decided after ratification | **option (i): D1-A1 kept unconditionally**, J2 rejected with the start-position and flag-trajectory arguments; the Gate 3 measurement removed |
| B3 | no Amends list | A1.7: ADR-0042 D1-D4, ADR-0038 D3's annotation, ADR-0054 D2, ADR-0066 Scope, four code comments |
| C1 | the quiet-run key exception; the comparator | D3-A1: the `*_SELFTEST` comparator, the observation through `am_denise_continue`, the compared set with the quiet-run keys by order class and the merged mask by value |
| C2 | mutants without killing scenarios | A1.5 items 2-4: a killing scenario per mutant, the single-word mutant, the `spr_out` mutant caught by state only, the start-position, reset, quiet-run collision and NTSC scenarios, the machine-side SAFETY/LIVENESS with two placement mutants |
| C3 | the reset path; the machine-side test readers | D1-A1 names the reset; D2-A1 item 5 names `test_denise_sprites.c:2258-2262`, `:2374-2375` |
| C4 | `__builtin_ctz` against the Coding Standard | A1.3 in ISO C17 (de Bruijn), proved on all 65,535 masks; re-measured: −18.5 % / −37.6 % against the builtin's −18.5 % / −38.3 %; with the predicate, −61.6 % / −36.5 %; output byte-identical |
| C5 | the per-line cost | D1-A1: about forty compares; D2's sentence annotated (A1.7) |
| N1-N6 | notes | N1 in the header; N3 in the header; N4 in A1.5 item 8; N5 in A1.6; N6 in A1.4 J1; N2 needs nothing |

**Recorded:** the reviewer ran on Opus 5.5 at the effort the user-level settings set ("high"), not Max; it stated so itself.
