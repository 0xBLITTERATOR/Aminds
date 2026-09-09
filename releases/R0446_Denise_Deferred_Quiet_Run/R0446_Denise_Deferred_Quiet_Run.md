# R0446 — Denise deferred + quiet run (the S2′ candidate of the Denise-cost research)

**Status:** **OPEN — Gates 0–1 complete (2026-09-09); Gate 2 (blind Opus)
in progress; ADR-0054 PROPOSED. Gate 3 is gated twice: Francesco's
ratification AND the A72 spike-arm reading (ADR-0054 D5: model-only busy_real
`ratio=` ≥ +3 % over the base arm, else the ADR is withdrawn as R0439 was).**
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
host (prototype): **busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %, rulez
+43 %**, bit-identical on every oracle. Projected busy+output on the A72
1.18× → ~1.26× (ESTIMATED; A72 TO VERIFY).

## Scope

IN (as ADR-0054 stands): the pending run + landing log (D1), `den_quiet_run`
(D2), the two helpers `den_window`/`den_emit` and the re-decided check 12 +
new check 17 (D3), `am_chipset_denise_sync` and the harness/suite sync calls
(D4), `test_denise_trace` with three goldens generated from main before the
change (D5), the `sizeof` sweep (+840 B), the annotations, the release
folder and state file.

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
A72: two pre-declared readings (spike arm before Gate 3; two-arm rule before
ship), kept iff `ratio=` ≥ +3 % over the base arm.

## Completion criteria

Gate 0 (done: `docs/research_gate0.md`, F-DD1…F-DD8); Gate 1 (ADR-0054);
Gate 2 (blind Opus; ratification Francesco's); the A72 spike-arm reading
(Francesco's boot); Gate 3 (Opus subagent, on the release branch, from the
research prototype restructured per D3/D4); Gate 4 (every oracle + trace
goldens + timing ≥ +5 % busy_real + checks 17/17 + `sizeof`); Gate 5 (the
two-arm A72 reading, then `--no-ff` merge; or the pre-declared withdrawal).

## Gate plan

- **Gate 0 (2026-09-09, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-09, complete):** `docs/adr/0054-denise-deferred-quiet-run.md`.
- **Gate 2 (2026-09-09):** blind Opus — `docs/gate2_review_attempt1.md`.
- **A72 spike arm:** next target session (`kernel8-S2-spike-arm.img` vs
  `kernel8-E-r0445-arm.img`).
- **Gate 3–5:** as above, after ratification and the reading.
