# R0555 — Gate 2, attempt 5: blind architecture review

- **Reviewer:** `gate-architecture-review`, Opus 5.5 (`claude-opus-5-5`), frontmatter default. No fallback was seen.
- **Reviewed:** branch `r0555-gate0` at `88c499e0` (revision 5), against `7aa3ed14`. Checked against:
  - the code, ADR-0072, ADR-0080, R0528's tests, `CMakeLists.txt` and `check_rpi4_boot_image.sh`;
  - the prototype's board ELFs and R0553's capture.
- No file was modified. The one scratch file is the reviewer's simulation, `/home/francesco/aminds-build/r0555-g2a5/sim.py`.
- Recorded by the session (Opus 5.5); every finding, citation and fix is kept.

**VERDICT: PASS WITH CONDITIONS** (a recommendation for Francesco's approval).
- **Holds:** 857 rows, 3,428 samples, at most two held field ends, the reach M > ~270, 4P + 7 = 1,031 marks, and `AM_PRES_ROWS` = 1,024.
- **Independent check:** a randomized adversarial model (5,000 runs; step lengths up to M, Denise's lag 1–255, F = 312) found at most 842 rows against the bound of 857, and at most 2 reads of delay after replay. At M = 270: 978 rows against 1,021. At M = 12: 277 against 279, with no stacking.
- Three wording conditions remain; nothing in the design changes.

## BLOCKING

None.

## CONDITIONS

**C-1 — D4.7's chained-hold derivation: the figures are right, but a premise is false and steps are missing** (`:208`, `:210`, `:212`).
- (a) "Their closes are at least F apart" is false: attempt 4's counterexample has closes 84 lines apart. Write instead: their **wraps** are F apart, and each close lies at most M − 1 lines after its wrap.
- (b) Define D_n = C − c_last at the drain of the n-th chained hold, with D₀ at the first hold. Then: since M < F the maximum is at n = 1, and rows ≤ D + M for the step in progress, so 4M + P − F − 3.
- (c) The "at most two" argument: at the read after a hold whose group has wrap w, C − w ≤ D₀ + (M − 1) + M = 940. A third later wrap, w + 3F = w + 936, therefore falls inside that read's own step (936 > 711, the span before the step), so no closed group lies behind it.
- (d) The no-stacking condition is D₀ + 2M − 1 < F, i.e. 3M + P − 3 < F (289 < 312 on *Spooky Town*), not "12 + 254 < 313".

**C-2 — The inline function's shape (`:198`) is ambiguous and conflicts with three pins.**
- The pins today:
  - R17: `row_r` and `smp_r` are written by `am_bus_present` (`check_component_observation.sh:2488`);
  - R16 (a): the sink invocations are in `am_bus_present` alone (`:2552-2553`);
  - R16 (b): `bus_pres_make_room` calls `am_bus_present` (`:2557`).
- D4.3 (`:169`) and Amends row 8 (`:383`) say the caller set is unchanged, while `:198` says R16 (b)'s pin changes.
- **Fix:** state the call graph, the R16 (a)/(b) lists and R17's writer of `row_r`, `smp_r`, `mk_r` and `hold_at`; reconcile `:169`, row 8 and row 10 (which must name the existing `row_r`/`smp_r` pins).

**C-3 — Manifest v2.2 `:1984`'s first clause is still false.** It says an item reaches its sink "at the first driver read after Denise has replayed …", which no longer holds under a hold. **Fix:** add "and the field ends held ahead of it have been read", as D4.9 has it.

## NOTES

- **N-1:** the bound is computed at `check_rpi4_boot_image.sh:188` (`:185` is the `else` line): 8,388,608 + `g_machine` − 1,486,032 = 11,963,312, with `g_machine` = 5,060,736. `.bss` is 9,204,384 (`r0555-nw-img/a.check.log:9-10`). The non-cores images are bounded at 8,388,608.
- **N-2:** cite `releases/R0553_Denise_Replay/tests/target/sitting_2026-11-08/r0553_f_sota.log` for the 44,100 colour clocks.
- **N-3:** Amends row 8's "Q4's matching sentence" quotes no text. Quote `0072:154` ("A terminal log is the cores' form, but it overflowed R0522's frozen 585-line test …"); Alternatives 3 (`0072:91`) carries the same. Both are historical rationale, so an annotation fits better than an amendment.
- **N-4:** the covering note calls the fourth finding "incomplete", but 714 was false; it also omits B-2's two citations.
- **N-5:** `verify_quotes.sh:126` checks a frozen file that does not change; only `verify_quotes_gate1.sh:171` pins the header. Neither is in ctest.
- **N-6:** comments that go stale at Gate 3: `am_present.h:46-47` (to update); R0532's `test_window_copy.c:184` (it stays numerically true).

## Attempt 4's findings

- **Resolved:** B-2 (a), B-2 (b); C-1 to C-4; N-1 to N-3, N-5, N-6.
- **Resolved in substance:** B-1 (text residues: C-1 and C-3 here).
- **Addressed with a new defect:** N-4 (C-2 here).

**Verified as cited:** `am_bus.c:1262-1263` and `:1784`; `am_machine.c:1394`; `0080:87`; `0072:39`; the Manifest diff and the covering note's revision numbers.
