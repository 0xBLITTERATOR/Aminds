# R0446 — Denise deferred + quiet run (the S2′ candidate of the Denise-cost research)

> **Status, recorded 2026-09-11 by R0455 (Documentary Consistency):**
> **SHIPPED** — merged to `main` (`5f059e84`), and **A72-CONFIRMED on
> 2026-09-10** by the second D5 reading (ADR-0054's status: spike median
> 94.81 % of base, against the ≤ 96.5 % bar). The status line below stops
> at the Gate 4 re-run because the Gate 5 act did not update it. It is
> kept as written (§36.2).

**Status:** **Francesco chose (b) 2026-09-09; ADR-0054 Amendment A1 (D3: `den_emit_run` as the second named emit site, checks 8/11/17 re-decided) is DRAFTED, MEASURED (+4.77 % busy_real vs the shipped form's +1.20 % and the prototype's +4.49 % in one interleaved run) and REVIEWED — blind Gate 2 (Opus, 2026-09-10) PASS WITH CONDITIONS, 0 blocking, C1–C9/M1–M6 applied (`docs/gate2_amendment_a1_review.md`); **RATIFIED by Francesco 2026-09-10 ("Ratifico"), including the one-time disposition of D5's +5 % host floor (not met at +4.77 %; re-based to "within noise of the prototype's same-run reading"). Gate 3 addendum + Gate 4 re-run DONE (every oracle exact; timing +4.63 % vs the prototype's +4.60 % in one run — PASS under the ratified criterion). **SHIPPED and A72-CONFIRMED 2026-09-10: the second D5 reading KEPT it — spike 28,141.0 vs base 29,681.5 ms = 94.81 % (5.19 % faster) against ≤ 96.5 %; both boots valid; whole machine busy+output 119 → 125, timed guest 2.05× → 3.39×; scale clean on both (`docs/gate5_reading.md`, `tests/target/03-`, `04-`). Merged to main `--no-ff` = `5f059e84`. RELEASE CLOSED.** *Earlier status:* **Gates 0–4 complete on the release branch; ONE DECISION IS
FRANCESCO'S BEFORE GATE 5.** ADR-0054 RATIFIED 2026-09-09 ("Ok ratifico");
the first A72 reading PASSED (spike median `wall_ms` 28,023.5 vs base
30,071.0 — **6.81 % faster**, bar 3.5 %), so Gate 3 opened. Gate 3 is
implemented and Gate 4 is measured: **every exactness oracle is
bit-identical and the eighteen structural checks are green, but ADR-0054
D5's host performance floor is NOT met** — busy_real **+1.05 %** against
a **+5 %** floor. D5's failure branch applies verbatim and the choice it
reserves is Francesco's; the numbers, the attribution and the three
options are in `docs/gate4_result.md` §4. **The release is NOT frozen and
the second A72 reading has not been taken.**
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
Gate 2 (blind Opus; ratification Francesco's — done); the A72 spike-arm
reading (Francesco's boot — done, PASSED at 6.81 %); Gate 3 (Opus subagent,
on the release branch, from the research prototype restructured per D3/D4
— **done**); Gate 4 (every oracle + trace goldens + timing ≥ +5 %
busy_real + the eighteen structural checks + `sizeof` — **every criterion
met except the timing floor**, which reads +1.05 % and hands D5's reserved
choice to Francesco); Gate 5 (the two-arm A72 reading, then `--no-ff`
merge; or the pre-declared withdrawal) — **not started**.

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
- **A72 first reading (2026-09-09, PASSED):** base
  `kernel8-S2-base.img` median `none` `wall_ms` **30,071.0**, spike
  `kernel8-S2-spike.img` **28,023.5** — **6.81 % faster**, against the
  ratified 3.5 % bar; `none` 126 → 135, busy+output 119 → 128 on
  busy_real, timed guest 1.98× → 3.45×. Raw captures under
  `tests/target/`. **The arm that was read is the PROTOTYPE (own-loop)
  form**, `c5449e66`; the shipped helper form has not been read on the
  A72.
- **Gate 3 (2026-09-09, complete):** implemented on
  `release/r0446-denise-deferred-quiet-run` by the
  `gate-new-mechanism-implementation` subagent, in five commits, goldens
  first. `docs/gate3_implementation_notes.md` carries six renderings, two
  deviations, three test-authoring bugs found and fixed, and the mutation
  verification of all eighteen checks (sixteen mutations; one — 17c —
  was NOT caught by the ADR's four-token append sequence, which is why
  the check now names `den_defer_hpos0` too).
- **Gate 4 (2026-09-09, complete — SPLIT VERDICT):**
  `docs/gate4_result.md`, raw samples in `tests/host/gate4_timing_raw.txt`.
  **Exactness: all green.** `verify` green; the 24 `denise_state_*`
  goldens reproduce byte for byte WITHOUT regeneration, with the harness
  syncing; the three trace goldens reproduce (46,176 / 46,176 / 46,126
  records; floors 44,169 / 44,169 / 44,119 lines, 2,006 samples each,
  377 / 474 / 313 distinct line hashes); `busy68k` and `busyreal68k`
  134,784,170 CCK, `timed68k` 134,782,603; `test_denise_hoists` PASS in
  Debug and Release; 18/18 structural checks; no heap; Release
  `-O3 -flto -Werror` clean with no new warning; both cross builds
  (default and `-DAMINDS_ENGINE_PROFILE=ON`) compile with warning sets
  byte-identical to main's; `sizeof(am_machine_t)` **1,320,176** (the
  compiler's figure, `am_chipset_t` 8,376 → 9,216), asserted at all three
  sites. **Performance: the floor is missed.** Interleaved ×15,
  `-O3 -flto`, `MEASURED ON QEMU/M1`, four arms:

  | guest | base | shipped | prototype | attribution arm |
  |---|---|---|---|---|
  | busy_real | 7.6684× | **7.7499× (+1.05 %)** | 8.0705× (+4.98 %) | 8.0509× (+4.75 %) |
  | busy | 7.7529× | **7.9265× (+2.19 %)** | 8.2842× (+6.41 %) | 8.3065× (+6.66 %) |
  | rulez | 12.1169× | **15.8067× (+23.34 %)** | 20.6415× (+41.30 %) | 20.5834× (+41.13 %) |

  The attribution arm is the shipped tree with `den_emit` swapped for the
  prototype's own loop and nothing else changed: it recovers the whole
  gap, so **the entire shortfall is `den_emit`** — `den_window`,
  `den_load_words`, the sync hook, the landing log, the checks and the
  test syncs cost nothing measurable. Two caveats are recorded rather
  than glossed: this host does not reproduce the research host's +7.0 %
  for the prototype either (it reads +4.3…+5.4 % on busy_real), so the
  +5 % floor derived from that figure is being applied where it was never
  observed; and the A72 read the PROTOTYPE form, never `den_emit`.
- **THE DECISION BEFORE GATE 5 (Francesco's, ADR-0054 D5):** (a) ship the
  shipped form and let the second A72 reading decide; (b) amend ADR-0054
  to adopt the prototype's own loop, re-deciding check 11 and RE-WRITING
  check 8 to see the aliased stores (a ratification); (c) do not ship,
  the R0439 precedent. Stated in full, with this Gate's own non-binding
  reading, in `docs/gate4_result.md` §4.
- **Decision (2026-09-09): (b).** Re-attribution from both sides
  (`docs/gate4_result.md` §5, `tests/host/amendment_a1_timing_raw.txt`,
  `tests/host/amendment_a1_den_flush_disasm.txt`); Amendment A1 drafted in
  `docs/adr/0054`; blind Gate 2 of the amendment 2026-09-10 PASS WITH
  CONDITIONS (`docs/gate2_amendment_a1_review.md`), all applied; awaiting
  ratification (with the D5 floor disposition, C5).
- **Gate 3 addendum / Gate 4 re-run:** after ratification (the amendment's
  own text says what).
- **Gate 3 addendum + Gate 4 re-run (2026-09-10, Opus):**
  `docs/gate3_amendment_a1_notes.md`, `docs/gate4_amendment_a1_result.md`,
  `tests/host/gate4_amendment_a1_timing_raw.txt` — every oracle exact, 9/9
  mutations caught, a1 +4.63 % / prototype +4.60 % / base 0 in one
  interleaved ×9 run (busy +6.81 %, rulez +68.3 %).
- **Gate 5 (2026-09-10):** `docs/adr_history.md` (Amendment A1 section);
  merged to main `--no-ff` as **`5f059e84`** (first parent `d5e28095`, the
  main that carries R0447). Host `verify` on the merged main: see the state
  file. The two arm images for the SECOND A72 reading (D5: NON-profile,
  default configuration, busy_real swapped in as the busy guest via
  `tools/embed_guest.py` — `busyreal68k.bin` sha `abe15d52`, 854 bytes —
  built from the merge commit and its first parent, differing by R0446
  alone), staged in `~/aminds-target-images/`:
  - **`kernel8-R0446-base.img`** — `d5e28095`: **526,296 bytes, sha256
    `0a7d9186…`**;
  - **`kernel8-R0446-spike.img`** — `5f059e84`: **528,152 bytes, sha256
    `10cd40d6…`**.
  Reading (pre-declared, unmovable — ADR-0054 D5): base first, then spike,
  each from cold; the median `wall_ms` of the six `none` runs (`[run]` lines
  1, 3, 5, 7, 10, 13); **KEPT iff spike ≤ 96.5 % of base**; validity: the
  six `none` ratios flat ±1, `throttled = 0x0`, `steps`/`cck` identical
  across arms; raw UART captures committed under `tests/target/`. Below the
  threshold: one revert of `5f059e84`, pre-declared. Both images carry
  R0447's audio stage (the scale plays first, ~10 s per boot).
- **Gate 5 (superseded plan text):** After the decision: `--no-ff` merge, then the
  second A72 reading from the merge commit and its first parent (D5), or
  the pre-declared withdrawal/revert branch.
