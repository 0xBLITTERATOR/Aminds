# R0493 — DTP Research Release G: the parallelism candidates, classes A–E

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter G), after
R0492 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §11, §13–§16, §17 G)

Identify and classify the viable Class C and Class D opportunities F's
graph admits: for each candidate the cost model of §11/§14 evaluated worst
case, the strongest counterexample named for H (§13), the seven
architectural forms of §16 examined, and the class A–E decided on the
evidence.

## Gate 0

No new measurement: G costs F's edges with A–E's figures. Sources cited
by line: R0492 (§2.2–2.4, §3, §4, §6), R0491 (§0, §2, §3.2, §3.3, §3.8,
§4.2–4.4, B1, B2), R0490 (`:319`, `:504`, `:509`, `:551–560`, `:610`, `:704–731`, `:741–795`,
`:768–777`, `:790–792`, `:916–989`, `:1003–1015`), R0487 (`:236–248`, `:274–283`, `:428–480`), R0486 (`:54–55`,
§4, `:212`), R0485 (`:264–304`, `:515–522`), `R0484…/docs/gate0_profile.md:38`,
ADR-0037 `:491–498` (C3), `:500–508`, ADR-0041, ADR-0048 `:22–33`, ADR-0054 D1,
`am_chipset.h:2853–2866`, `am_chipset.c:5342`, `:5748`, `am_bus.c:220–221`,
`tools/research/run_guest_perf.c`, ADR-0052 D1/A1.1,
ADR-0058 A2, ADR-0056 C-AD1, the execution document Sec. 6.1, 7, 13, 18.2,
21.1 as R0491 read them, `PLATFORM_INPUT_MILESTONE_STATE.md:205–208`,
`docs/research/2026-09-21_performance_evaluation.md` §0–§1,
`R0484…/board_sitting_2026-09-22/capture3_demo.txt:3`. Model in force:
Fable, recorded.

## Gates 1–3 — the analysis

`docs/parallelism_candidates.md`, revision 8 (revisions 1–7 failed
attempts 1–7, `docs/gate2_blind_review.md`). Citation pass (DTP-3,
DTP-6, DTP-9) over revision 8: every line above re-read at HEAD on 2026-09-23; the per-blit
arithmetic recomputed from the printed inputs (823 ms / 250 frames; 99.08
blits; 28.7 steps × 13.32 clocks); added at revision 3: R0490 `:237–252`,
`:513–515`, `:790–792`, `:929`; R0487 `:236–242`; R0485 `:299–300`,
`host_profile_after_r0484.md:21`, `:37`; `am_chipset.c:5748`;
`PLATFORM_INPUT_MILESTONE_STATE.md:208`; added at revision 4: R0490
`:773–777`; added at revision 5: R0487 `:248`, `:479–480`; R0490 `:757–758`;
R0491 §3.2; `am_chipset.c:5342`; `am_bus.c:220–221`; `run_guest_perf.c`;
added at revision 6: R0490 `:510–513`; ADR-0048 `:30–31`; added at
revision 7: R0490 `:196`; ADR-0048 `:26–30`; added at revision 8: R0490
`:258–270`; `host_profile_after_r0484.md:55`; R0492 `:216–218`, `:387`.

## Gate 2 — blind review

`docs/gate2_blind_review.md`: attempt 1 FAIL on revision 1 (6 B / 9 C /
7 M, all applied — the 250-frame window, A/D-only blits, the item-2
premise, ADR-0037 C3 and ADR-0048 reclassing the presentation worker to
D, a range a line off, an [I] tagged [M]); attempt 2 FAIL on revision 2 (3 B / 6 C / 9 M, all applied — audio's
"≤ 1.3" was the non-`aud_tick` symbol mass, not the deferrable mass
(bounded only above, < 4.7; the E verdict withdrawn to D, last); the
item-2 argument set a 4-plane count against a heavy blit length; the
0.87× is the R0481 sitting's, 0.87 → 0.95); attempt 3 FAIL on revision 3 (2 B / 5 C / 7 M, all applied — the Class D
count is four (audio's reclass had not been counted); the worst case
named against today's Core 0: a loss of ≈ 1–2 points (the flush set's
tests) plus the hand-offs, not 0.2 %); attempt 4 FAIL on revision 4 (3 B / 5 C / 5 M, all applied — the 6.11
clocks is a mean cadence, not a floor; audio's < 4.7 bounds fetch and
volume only, the mix never having run in the profile (no sink in
`run_guest_perf.c`); §0's "both D candidates" and the §16 table had
not followed audio's reclass); attempt 5 FAIL on revision 5 (2 B / 4 C / 6 M, all applied — form 7's
reason contradicted §2.1/§2.2; audio's < 4.7 unscoped in §0 and §4 while
scoped in §1 and §2.2); attempt 6 FAIL on revision 6 (2 B / 2 C / 5 M, all applied — "doubled
DRAM traffic" survived in §1's table with an [M] tag; the hand-off still
said "the two D candidates"; audio's precondition now names the profiled
run with a sink the mix needs); attempt 7 FAIL on revision 7 (1 B / 3 C / 6 M, all applied — §0 stated
ADR-0048's unmeasured cause as fact where §1 and §2.4 hedged it; `den_flush`
IS isolated at 1.3 % host, its per-invocation share is not); attempt 8
pending on revision 8.

## Status

Revision 8 written 2026-09-23 after attempt 7; attempt 8 pending.
