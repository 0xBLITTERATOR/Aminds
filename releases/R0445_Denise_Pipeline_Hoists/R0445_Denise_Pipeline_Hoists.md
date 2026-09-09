# R0445 — Denise pipeline hoists (housekeeping: S1 + S1b from the Denise-cost research)

**Status:** **OPEN — Gates 0–1 complete, Gate 2 in progress (blind Opus);
ADR-0053 PROPOSED, awaiting Francesco's ratification.** Opened 2026-09-09 by
Francesco's decision ("ok procediamo con S1+S1b") to ship the two exact
micro-restructurings the Denise-cost research (cycle 1) produced and measured.
**Milestone:** Custom Chipset. **Design owners:** ADR-0037 (Denise, part 1 —
D3 steps 1–3, D4 `den_colour`) and ADR-0042 D3 (the quiescence gate's
placement); ADR-0053 amends their implementation only (every decision,
convention and output bit-identical). **Model policy:** Opus for Gate 2 (a
performance restructure of ratified pipeline logic — rule 13, the R0443
precedent); Gate 3 on the main session (the implementation exists as the
research prototype; Gate 3 adds the helper split, the preserved-reference
test and the restored comments). **Ground truth:** ADR-0037/ADR-0042's own
ratified decisions — no hardware fact is decided here — and the research
record `research/Denise_Cost/findings.md` §4/§5/§7/§8.

## Objective

Consolidate onto main, as one release, the two exact hoists in `den_tick`:
**S1** — ADR-0037 D3's steps 1–3 (six-plane serialiser + history shift
registers) computed once per colour clock for its four periods; **S1b** —
`den_colour`'s colour-path decode (`cpath`, PF2PRI) hoisted to once per
colour clock in the caller. **Bit-identical at every colour clock** on every
oracle; measured together **busy_real −4.4%, busy −4.2%** (host, `-O3 -flto`,
interleaved ×4 vs fresh main; A72 TO VERIFY).

## Scope

IN (as ADR-0053 stands): the batched steps 1–3 block as a `static` helper
`den_shift_cck` under the once-per-clock `den_pf_quiet` guard; the per-clock
`cpath`/`pf2_in_front` decode and `den_colour`'s new signature; the
preserved-reference host test `test_denise_hoists` (pre-change steps 1–3 and
pre-change `den_colour` retained under `AM_DENISE_HOISTS_SELFTEST`) enrolled
in `verify`; ADR-0037's in-code explanatory comments restored at the batched
steps; ADR-0037/ADR-0042 implementation annotations; the release folder and
state file.

## Exclusions

Every Denise decision and convention (unchanged); the per-period tail
(window, colour selection, sprites, collision, emit, hold — stays per
period, so ADR-0042's rejected alternative (G) stays rejected); the sprite
phase and emit stores (research cycle 2, S2); headers, `sizeof(am_machine_t)`,
goldens (never regenerated), PMU slots. No heap (ADR-0016 C10).

## Constraints

§7.3 fidelity first (bit-identical; determinism above performance); §7.2 No
Magic (the 6, the 2·d, C-DN5, the BPU mask stay explained in the code); §6.5
(one function's two hoists and their proof, nothing incidental); §6.4 (every
citation carried); §4.5.1 criterion 1.15×; ADR-0016 C10; the Denise-cost
charter's constraint 1 (no tolerances).

## Expected behaviour

Nothing visible changes: every golden, the eight bands, CLXDAT and the
published contract are identical. Host: ~4% faster on both guests.
*Projection:* busy+output on the A72 from 1.18× toward ~1.21× (ESTIMATED
from the host delta; A72 TO VERIFY in the next target session's PMU image —
`den:window` on busy_real vs Boot 3's 204.3 cyc/CCK, with ADR-0053 D4's
pre-declared revert rule).

## Completion criteria

Gate 0 (done — pointer record); Gate 1 (ADR-0053); Gate 2 (blind Opus;
ratification is Francesco's, including the D4 ship-before/after-A72 choice);
Gate 3 (helper split + reference test + restored comments on the release
branch; ADR annotations); Gate 4 (verify 129 suites incl. per-clock goldens;
the three frozen guests bit-identical; `test_denise_hoists` whole-domain
PASS; interleaved timing not a regression; structural checks 15/15; `sizeof`
unchanged; Release `-Werror` clean); Gate 5 (merge per D4's chosen
disposition; kernel size/sha recorded; A72 confirmation batched).

## Gate plan

- **Gate 0 (2026-09-09, complete):** `docs/research_gate0.md` (F-DH1…F-DH6,
  pointing at `research/Denise_Cost/findings.md`).
- **Gate 1 (2026-09-09, complete):** `docs/adr/0053-denise-pipeline-hoists.md`
  (PROPOSED).
- **Gate 2 (2026-09-09):** blind Opus — `docs/gate2_review_attempt1.md`.
- **Gate 3:** on `release/r0445-denise-pipeline-hoists` (already holds the
  two research commits rebased onto main): helper split, reference test,
  comments, annotations.
- **Gate 4:** the oracles + timing + bounds.
- **Gate 5:** merge (per D4); target confirmation batched.
