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

`docs/parallelism_candidates.md`, revision 9 (revisions 1–7 failed
attempts 1–7; revision 8 PASS WITH CONDITIONS at attempt 8, applied as
revision 9 — `docs/gate2_blind_review.md`). Citation pass (DTP-3, DTP-6,
DTP-9) over revision 9: every line above re-read at HEAD on 2026-09-23; the per-blit
arithmetic recomputed from the printed inputs (823 ms / 250 frames; 99.08
blits; 28.7 steps × 13.32 clocks); added at revision 3: R0490 `:237–252`,
`:513–515`, `:790–792`, `:929`; R0487 `:236–242`; R0485 `:299–300`,
`host_profile_after_r0484.md:21`, `:37`; `am_chipset.c:5748`;
`PLATFORM_INPUT_MILESTONE_STATE.md:208`; added at revision 4: R0490
`:773–777`; added at revision 5: R0487 `:248`, `:479–480`; R0490 `:757–758`;
R0491 §3.2; `am_chipset.c:5342`; `am_bus.c:220–221`; `run_guest_perf.c`;
added at revision 6: R0490 `:510–513`; ADR-0048 `:30–31`; added at
revision 7: R0490 `:196`; ADR-0048 `:26–30`; added at revision 8: R0490
`:258–270`; `host_profile_after_r0484.md:55`; R0492 `:216–218`, `:387`;
added at revision 9: R0490 `:503–508`, `:556–557`, `:585`;
`2026-09-21_performance_evaluation.md:20–27`; `am_chipset.h:2852`;
`PLATFORM_INPUT_MILESTONE_STATE.md:212`.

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
IS isolated at 1.3 % host, its per-invocation share is not); attempt 8 PASS WITH CONDITIONS on revision 8 (nothing blocking; 2 C /
5 M, applied as revision 9 — the host→board proxy carried as 5.2–6.1, the
post-R0484 pair giving the upper end; the WAR direction that bears on an
already-fetched source range is blt → X, none on heavy; the slot COUNT,
not the sequence, is known at BLTSIZE).

## Gate 5 — FROZEN 2026-09-23

Research release, no `src/` change (verified: `git diff 673a97e4^..HEAD
-- src` is empty), no ADR touched, no board step. What it establishes is
in `docs/parallelism_candidates.md` §4; what it hands to H and I is at its
end. Eight blind attempts, seven FAIL. The classification moved twice
under review — the presentation worker from C to D (ADR-0037's lifetime
contract; ADR-0048's measured regression) and audio's cross-core form
from E to D (its deferrable mass bounded only above, part of it never
profiled) — and the blitter's per-blit arithmetic was wrong by 4× in
revision 1 (the host window is 250 frames). What did not move: no Class
C anywhere; the blitter's cross-core form the one machine-side candidate
with a computed expected-case gain (≈ 9–10 % of the heavy phase before the
landing) and a bounded worst case; no candidate an implementation
recommendation on this evidence. Failures after revision 2 were the
DTP-9 classes — mirrors lagging a reclass (three times on the D count),
tags, and one estimate stated as fact — caught in eight attempts.

## Status

**FROZEN 2026-09-23.** Next: Research Release H (the determinism and
synchronisation proof — the adversarial pass on the two supported D
candidates and the §12 obligations).
