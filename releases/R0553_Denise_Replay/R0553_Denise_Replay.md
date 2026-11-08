# R0553 — Denise's replay: what is late on *Spooky Town*, and the path to take

**Status: Gate 1 (2026-11-08); the blind Gate 2 is running.** Gate 0 is done (`docs/research/r0553_denise_replay/gate0_findings.md`). **His decision on scope, verbatim, 2026-11-08: *"R0553 (Q1 a; Q2 a)"*.** Q1 (a): the two scalar changes, no SIMD. Q2 (a): SIMD is judged after R0553's board reading, with no Roadmap edit. The amendment's draft is `docs/adr_0042_a1.md` (ADR-0042 Amendment A1, the machine's Denise only).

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
| 2 | blind review 1 running (Opus, rule 13), report to `docs/gate2_blind_review_1.md` |
| ratification | after Gate 2: Francesco's |
| 3-5 | after the ratification: the code, the host evidence, the board reading (his), the freeze |

**His words that open Gate 1, before his question on HAM7 was answered:** he asked whether implementing HAM7 would make the invisible sprites visible. The answer, recorded: no. The sprite-armed stretches (t = 65-95, 355-365) have 0 BPU = 7 clocks; HAM7 changes the playfield planes 5 and 6, not a sprite's own data words; and a sprite pixel with both data words 0 is code 00, transparent, in any playfield mode. After that answer he decided *"R0553 (Q1 a; Q2 a)"*.
