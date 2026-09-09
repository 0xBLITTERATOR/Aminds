# R0445 — Denise pipeline hoists (housekeeping: S1 + S1b from the Denise-cost research)

**Status:** **SHIPPED and A72-CONFIRMED 2026-09-09 (two-arm rule: `den:window` 204.209 → 182.177 net cyc/CCK, −10.8 % against the ≤ −7 % bar — KEPT; `chip:all` −4.7 %, whole machine 111 → 114; `tests/target/04-…` and `05-…`). ADR-0053 RATIFIED by Francesco 2026-09-09
("Ratifico"; D4 ship-on-host-evidence + the 7% threshold confirmed); Gates
3–4 complete (`docs/gate4_result.md`: bit-identical on every oracle,
shipped form busy_real −4.3% / busy −2.7% on the host); merged to main
`--no-ff`; the A72 reading is pending under D4's two-arm rule (kept iff
`den:window` ≥ 7% better on busy_real, otherwise reverted).** Gate 2
attempt 1 (blind Opus) FAIL on one
citation defect (B1: the 1.15× criterion attributed to Manifest text instead
of Francesco's §4.5.1 decision) + C1–C10 + M1–M5; attempt 2 (blind Opus) PASS
WITH CONDITIONS (no blocker; all of attempt 1 verified closed; C11–C17 —
extraction range/edits, the profile build flag, the threshold's arithmetic,
the revert branch, a sixteenth structural check, ADR-0047 in the
enumeration, Gate 4 re-measure of the shipped form — + six minors). All
applied. Engineering independently re-derived sound twice (D1 6.9M and 4.5M
clock comparisons, D2 all 65,536 BPLCON0, 0 differences; goldens reproduced;
structural checks 15/15 including on a simulated Gate-3 source). Opened 2026-09-09 by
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
decode as the helper `den_cpath` (one spelling) plus `pf2_in_front`, and
`den_colour`'s new signature; the preserved-reference host test
`test_denise_hoists` (pre-change steps 1–3 extracted mechanically from
`main` 1826cc62:7627–7760 with exactly three permitted edits — wrapper +
`unsigned q`, `ref_bq[q] = b`, the eight unused tail locals deleted — and
pre-change `den_colour`, both under `AM_DENISE_HOISTS_SELFTEST` with the
extraction diffs recorded) enrolled in `verify` — three consecutive clocks
per case, the full state compared, the D2 domain pinned (distinct palette,
six nibble-distinct `den_hold` values); the sixteenth structural check (the
four shift-register fields' writers outside reset = `den_load` +
`den_shift_cck`); ADR-0037's in-code explanatory comments restored at the
batched steps; the five in-place annotations (ADR-0037 D3, its rendering
R-4, its R0433 annotation; ADR-0042 D3 sentence + sketch; ADR-0047's lineage
sentence); the two A72 arm images (`-DAMINDS_ENGINE_PROFILE=ON`, busy_real
swap on both, merge commit vs first parent, `--no-ff`); the release folder
and state file.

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
citation carried); the RTF-3 criterion 1.15× (Francesco's §4.5.1 decision,
corrected 2026-09-08); ADR-0016 C10; the Denise-cost charter's constraint 1
(no tolerances).

## Expected behaviour

Nothing visible changes: every golden, the eight bands, CLXDAT and the
published contract are identical. Host: ~4% faster on both guests on the
PROTOTYPE form (busy_real 7.42× → 7.77×, busy 7.49× → 7.82× real Amiga
speed, Release `-O3 -flto`, QEMU/M1); the shipped helper-split form is
re-measured at Gate 4 and the ADR updated to it. *On the A72:* a
measurement, not a projection — 1.18× × 1.044 ≈ 1.23× only if the host delta
transferred whole, so "1.18× → 1.18–1.23×, ESTIMATED"; ADR-0053 D4's two-arm
profile rule (images from the merge commit and its first parent,
`den:window` net cyc/CCK on busy_real, kept iff ≥ 7% better on that slot ≈
2% of the run — Francesco's number to confirm; otherwise reverted under the
pre-declared branch) decides it.

## Completion criteria

Gate 0 (done — pointer record); Gate 1 (ADR-0053); Gate 2 (blind Opus;
ratification is Francesco's, including the D4 ship-before/after-A72 choice);
Gate 3 (the two helpers + reference test with the recorded extraction diffs
+ the sixteenth structural check + restored comments on the release branch;
the five ADR annotations); Gate 4 (verify incl. per-clock goldens; the three
frozen guests bit-identical; `test_denise_hoists` whole-domain PASS;
interleaved timing OF THE SHIPPED FORM not a regression on either guest,
wall clock AND Amiga-speed multiple recorded for both, ADR updated;
structural checks 16/16; `sizeof` unchanged; Release `-Werror` clean); Gate
5 (`--no-ff` merge per D4's chosen disposition; kernel size/sha recorded;
the two profile arm images built, sizes/sha recorded and staged for the A72
reading).

## Gate plan

- **Gate 0 (2026-09-09, complete):** `docs/research_gate0.md` (F-DH1…F-DH6,
  pointing at `research/Denise_Cost/findings.md`).
- **Gate 1 (2026-09-09, complete):** `docs/adr/0053-denise-pipeline-hoists.md`
  (PROPOSED).
- **Gate 2 (2026-09-09, complete):** blind Opus — attempt 1 FAIL (B1
  citation; C1–C10; M1–M5; all applied) `docs/gate2_review_attempt1.md`;
  attempt 2 PASS WITH CONDITIONS (C11–C17, M-N1–N6; all applied)
  `docs/gate2_review_attempt2.md`. Awaiting ratification.
- **Gate 3 (2026-09-09, complete):** commit `57157516` — `den_shift_cck`,
  `den_cpath`, the two preserved references (diffs in the test header),
  `test_denise_hoists`, the sixteenth structural check, five annotations.
- **Gate 4 (2026-09-09, complete):** `docs/gate4_result.md`.
- **Gate 5 (2026-09-09, complete):** `docs/adr_history.md`; merged to main
  `--no-ff` as **`eb883876`** (first parent `1826cc62`, second `8d9e5006`).
  Images built from the two commits, staged in `~/aminds-target-images/`:
  - **shipped** `kernel8-r0445-shipped.img` — main `eb883876`, default
    configuration: **518,472 bytes, sha256 `e84c0c4f27e4cfac…`** (R0443's
    shipped image was 516,872 — the helpers and the restored code add
    1,600 bytes);
  - **A72 arm R0445** `kernel8-E-r0445-arm.img` — `eb883876`,
    `-DAMINDS_ENGINE_PROFILE=ON`, busy_real swap (busyreal68k.bin sha
    `abe15d52…`, 854 bytes): **527,340 bytes, sha256 `26f6f75d2e2049ae…`**;
  - **A72 arm baseline** `kernel8-E-base-arm.img` — `1826cc62`, same
    configuration and swap: **526,444 bytes, sha256 `c0f6d9879912163c…`**.
  The two arms differ by R0445 alone. The A72 reading (ADR-0053 D4: one
  boot each, `den:window` net cyc/CCK, kept iff the R0445 arm is ≥ 7% below
  the baseline arm, otherwise reverted under the pre-declared branch) is
  batched into the next target session after tonight's R0444 pacing boot
  (whose image, built from the R0444 branch, is unaffected).
