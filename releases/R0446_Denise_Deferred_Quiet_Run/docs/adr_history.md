# R0446 — ADR-0054 history: the deferred Denise and the quiet run, proposed, reviewed four times, ratified

**2026-09-09.** ADR-0054 brings the Denise-cost research's S2′ candidate to
architecture: Denise's per-clock work executes at the first observation or
input change after its clock (never observably late — CLXDAT and the
published line are flush points), the plane-1 landings are logged per line,
and a run with both quiescence flags set and no landing inside is emitted as
one loop (the quiet run — R0439's idle path per RUN, no per-period
predicate). Prototype exact on the trace oracle and every existing oracle;
host `MEASURED ON QEMU/M1`: busy_real +7.0 %, busy +8.1 %, rulez +43 %.
Opened autonomously after R0445's ratification, from `report.md`'s one
recommendation.

## Gate 2 — four blind Opus reviews

Every attempt independently re-derived the exactness argument (the
observation contract, the landing log's order, the quiet run's equivalence,
flag constancy, the window formula) and found it sound; every FAIL was
artefact accounting — the release's own statement of what it touches and how
it is measured.

- **Attempt 1 — FAIL** (3 blocking, 13 conditions, 7 minor). B1 the
  contract's precondition ("every input write flushes first") was violated
  once in the tree (`test_interlace_timing.c` writes `den_color[1]`
  directly) — contract scoped to the register path / landing / reset, check
  18 added; B2 the sync sweep undercounted `test_denise_collisions.c` ~6×
  and missed two structurally special sites; B3 the A72 metric named no run
  and inherited an instrumentation asymmetry. Conditions: checks 15/16/3
  over `den_load_words`; the profiling instrument's disposition decided
  (per-clock DEN classes preserved inside the flush, a quiet-run class,
  `total_cck` from CHIP); 49 landings not 57; ADR-0038 D6's producer
  licensed; (G)'s objections answered one by one; check 17 pins the guard
  and the append; host labels; trace-golden coverage; 24 goldens; reset
  equivalence; couplings named; CLAUDE.md's stale effortLevel sentence.
- **Attempt 2 — FAIL** (3 blocking — second-order recurrences of attempt
  1's B1/B2/B3 — 7 conditions, 9 minor). The writer sweep had skipped
  `releases/` (two never-ticked SELFTEST harnesses; check 18 unpassable as
  written → keyed on the chipset object, two argued exclusions); the
  observer criterion had missed pointer-alias reads (all 24 goldens go
  through `sample()`, the five MODE_PROGRAM were no control group → one
  sync at its head); the A72 bias was mis-derived (10 wraps per quiet clock
  on a ≈ 388 cyc/CCK budget — the Boot 3 percentages are contribution-to-
  run) and the resolution was the host's → the instrument changed to
  NON-profile arms. Conditions: check 5 for the new state, sed whitelists,
  the sync hook's absence from `src/`, the three-conjunct guard, the failure
  branch's structural price, a register row, instrument qualifications.
- **Attempt 3 — FAIL on one paragraph** (1 blocking, 9 conditions, 9
  minor). D5's statistic: a median of six readings undefined, "≈ 4 units"
  contradicting "≥ 3.5 %", `wall_ms` printed and unused → the statistic
  defined as the median `wall_ms` (mean of the 3rd and 4th) of each boot's
  six `none` runs, spike ≤ 96.5 % of base, R0442's validity criterion and
  an identical-workload check, the integer ratio as corroboration (≥ 5
  units). Conditions: check 12's whitelist, check 3's new-clause whitelist
  (`den_load` + `den_flush`), check 18's population and anchored pattern,
  the eight direct reads, the counts (41 lines / 30 calls), `den_emit`
  keeps `den_hold` outside the bound, the log arrays reset by loop + the
  memcmps argued, F-DD2's line numbers, stale register rows. The reviewer
  recorded that ratifying with the paragraph fixed as a hard pre-boot
  condition was a defensible alternative to a fourth attempt.
- **Attempt 4 (closure-scoped) — PASS WITH CONDITIONS** (0 blocking; all
  nineteen prior items verified closed; N1–N3 pre-boot: the raw UART
  capture as the evidence, the six `none` runs' positions among the
  thirteen `[run]` lines, the research pointer; N4–N9 minor: per-run
  counter wording, the script banner, two count/label residues, boot order
  and the void rule, the state line). All applied.

## Ratification

**RATIFIED by Francesco 2026-09-09 — "Ok ratifico"**, on the summary that
put three things to him beside the ratification: the 3.5 % threshold on
ADR-0053 D4's terms (confirmed as proposed, unmovable after the reading),
the two non-profile arm images and the capture discipline for the reading
that precedes Gate 3, and the two §6.3 structural decisions (check 18's
argued exclusions; the log arrays' loop reset). Nothing was changed.

## What follows

Gate 3 is gated on the first A72 reading (D5): `kernel8-S2-base.img` vs
`kernel8-S2-spike.img`, Francesco's boots. At or above the threshold, Gate 3
opens on `gate-new-mechanism-implementation` (Opus) with the brief in
`docs/gate3_brief.md`; below it, the ADR is withdrawn as R0439 was.
