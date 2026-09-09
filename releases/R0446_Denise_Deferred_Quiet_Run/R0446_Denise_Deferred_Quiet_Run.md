# R0446 — Denise deferred + quiet run (the S2′ candidate of the Denise-cost research)

**Status:** **ADR-0054 RATIFIED by Francesco 2026-09-09 ("Ok ratifico") —
the 3.5 % / ≤ 96.5 % threshold confirmed, check 18's exclusions and the log
arrays' loop reset ratified. Gates 0–2 complete (four blind Opus reviews,
`docs/adr_history.md`). WAITING FOR THE TARGET: Gate 3 opens iff the first
A72 reading (`docs/target_session_handoff.md` §3) meets D5; below it the
release is withdrawn as R0439 was. Gate 3 brief ready: `docs/gate3_brief.md`.**
Opened autonomously after R0445's ratification, from the research's one
recommendation (`research/Denise_Cost/report.md`). **Milestone:** Custom
Chipset. **Design owners:** ADR-0037 D3/D5/D6, ADR-0038 D4/D5/D8, ADR-0039
D3/D5/C-CX3, ADR-0042 D1–D5, ADR-0053 — all amended in place by ADR-0054.
**Model policy:** Opus for Gate 2 (`gate-architecture-review`) and Gate 3
(`gate-new-mechanism-implementation`) — genuinely new architecture (an
observation contract, a public sync hook, new machine state, one re-decided
single-site check). **Ground truth:** AHRM node0060 (register direction) via
ADR-0039; the ratified Denise ADRs; the research record (`findings.md`
§9–§10, the trace oracle).

## Objective

Denise's per-clock work runs at the first observation or input change after
its clock (deferred, never observably late — CLXDAT reads and the published
line are flush points); inside a flush, a run with both quiescence flags set
and no landing inside is emitted as one loop (the quiet run). Measured on the
host (prototype, `MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved ×4):
**busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %, rulez +43 %**, bit-identical
on every oracle. Projected busy+output on the A72
1.18× → ~1.26× (ESTIMATED; A72 TO VERIFY).

## Scope

IN (as ADR-0054 stands): the pending run + landing log (D1),
`den_quiet_run` (D2), the two helpers `den_window`/`den_emit`, check 12
re-decided, checks 3/15/16 amended, checks 17/18 new (D3),
`am_chipset_denise_sync` and the sync calls in the five suites (41/35/17/14/1
lines alias-aware; one sync at the head of `sample()` covers all 24 goldens
and the invariants, plus the 20 predicate assertions and the 8 direct
reads; two special sites) plus `test_interlace_timing.c`'s probe routed through
`chip_write` (D4/B1), check 5 extended and the sed whitelists of 3/15/16, `test_denise_trace` with three goldens generated from
main before the change (D5), the profiling instrument's preserved DEN
classes + quiet-run class + `total_cck` from CHIP (D6), the `sizeof` sweep
(+840 B), the annotations (ADR-0037/0038 incl. D6/0039/0042/0053), the
release folder and state file.

## Exclusions

Every Denise convention; the in-window period (untouched — the structural
residue); the sprite phase; S2″/S3; any HAL change; any golden regeneration;
heap (ADR-0016 C10).

## Constraints

§7.3 (fidelity first — bit-identical at every observable instant;
Architectural Correctness above Performance — helpers, not duplicated
sites); §7.2 (the contract stated; every constant explained); §6.5; §6.4;
the research charter's constraint 1 (no tolerances); the RTF-3 criterion
1.15× (Francesco's §4.5.1 decision).

## Expected behaviour

Nothing visible changes; tests that inspect Denise state sync first. Host:
the quiet run's gain retained through the helpers (≥ +5 % busy_real, D5).
A72: two pre-declared readings (before Gate 3; two-arm rule before ship),
both on NON-profile images' six model-only `none` runs per boot — the
median `wall_ms` (mean of the 3rd and 4th), spike ≤ 96.5 % of base, `none`
flat ±1, `throttled = 0x0`, `steps`/`cck` identical across arms; the integer
ratio (≥ 5 units) corroborates only (half the host's whole-run +7.0 %; no
instrumentation asymmetry).

## Completion criteria

Gate 0 (done: `docs/research_gate0.md`, F-DD1…F-DD8); Gate 1 (ADR-0054);
Gate 2 (blind Opus; ratification Francesco's); the A72 spike-arm reading
(Francesco's boot); Gate 3 (Opus subagent, on the release branch, from the
research prototype restructured per D3/D4); Gate 4 (every oracle + trace
goldens + timing ≥ +5 % busy_real + the eighteen structural checks +
`sizeof`); Gate 5 (the
two-arm A72 reading, then `--no-ff` merge; or the pre-declared withdrawal).

## Gate plan

- **Gate 0 (2026-09-09, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-09, complete):** `docs/adr/0054-denise-deferred-quiet-run.md`.
- **Gate 2 (2026-09-09):** blind Opus — attempt 1 FAIL (B1–B3, C1–C13,
  M1–M7; all applied) `docs/gate2_review_attempt1.md`; attempt 2 FAIL
  (new B1–B3, C1–C7, M1–M9; all applied) `docs/gate2_review_attempt2.md`;
  attempt 3 FAIL (B1 the statistic; C1–C9; M1–M9; all applied)
  `docs/gate2_review_attempt3.md`; attempt 4 (closure-scoped) PASS WITH
  CONDITIONS (N1–N3, N4–N9; all applied) `docs/gate2_review_attempt4.md`.
  **Gate 2 complete.**
- **A72 first reading:** next target session — `kernel8-S2-base.img`
  (518,472 B `3c6d3c5b`) vs `kernel8-S2-spike.img` (522,600 B `5eff1e00`),
  ordinary boot, base first then spike, each from cold; the raw UART
  capture (thirteen `[run]` lines + `[health]` lines per boot) committed
  under `tests/target/`; median `wall_ms` of the six `none` runs (`[run]`
  lines 1, 3, 5, 7, 10, 13); optional `kernel8-S2-spike-arm.img` for the
  class picture.
- **Gate 3–5:** as above, after ratification and the reading.
