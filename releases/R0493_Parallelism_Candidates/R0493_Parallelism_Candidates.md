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
by line: R0492 (§2.2–2.4, §3, §4, §6), R0491 (§0, §2, §3.3, §3.8,
§4.2–4.4), R0490 (`:319`, `:504`, `:509`, `:551–560`, `:610`, `:704–731`, `:741–795`,
`:768–777`, `:790–792`, `:916–965`, `:1003–1015`), R0487 (`:242`, `:274–283`, `:428–478`), R0486 (`:54–55`,
§4, `:212`), R0485 (`:264–304`, `:515–522`), `R0484…/docs/gate0_profile.md:38`,
ADR-0037 `:491–498` (C3), `:500–508`, ADR-0048 `:22–33`, `am_chipset.h:2853–2866`, ADR-0052 D1/A1.1,
ADR-0058 A2, ADR-0056 C-AD1, the execution document Sec. 6.1, 7, 13, 18.2,
21.1 as R0491 read them, `PLATFORM_INPUT_MILESTONE_STATE.md:205–208`,
`docs/research/2026-09-21_performance_evaluation.md` §0–§1,
`R0484…/board_sitting_2026-09-22/capture3_demo.txt:3`. Model in force:
Fable, recorded.

## Gates 1–3 — the analysis

`docs/parallelism_candidates.md`, revision 4 (revisions 1–3 failed
attempts 1–3, `docs/gate2_blind_review.md`). Citation pass (DTP-3,
DTP-6, DTP-9) over revision 4: every line above re-read at HEAD on 2026-09-23; the per-blit
arithmetic recomputed from the printed inputs (823 ms / 250 frames; 99.08
blits; 28.7 steps × 13.32 clocks); added at revision 3: R0490 `:237–252`,
`:513–515`, `:790–792`, `:929`; R0487 `:236–242`; R0485 `:299–300`,
`host_profile_after_r0484.md:21`, `:37`; `am_chipset.c:5748`;
`PLATFORM_INPUT_MILESTONE_STATE.md:208`; added at revision 4: R0490
`:773–777`.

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
tests) plus the hand-offs, not 0.2 %); attempt 4 pending on revision 4.

## Status

Revision 4 written 2026-09-23 after attempt 3; attempt 4 pending.
