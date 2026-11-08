# R0553 — Denise's replay: what is late on *Spooky Town*, and the path to take

**Status: Gate 0 OPEN (2026-11-08).** The research is done (`docs/research/r0553_denise_replay/gate0_findings.md`). **Waiting for** Francesco's decision on the release's scope (`docs/q_scope_it.md`): the measured best path is scalar, not SIMD.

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
