# R0555 — Gate 2, attempt 4: blind architecture review

- **Reviewer:** `gate-architecture-review`, Opus 5.5 (`claude-opus-5-5`). No fallback was seen.
- **Reviewed:** branch `r0555-gate0` at `5d87a567`:
  - ADR-0085 rev 4, Manifest v2.2 rev 4 and the covering note;
  - against the code, ADR-0072, ADR-0080, ADR-0067, `refexport.c`, the R0528 and R0541 tests, `tools/check_rpi4_boot_image.sh` and the prototype's board ELF.
- No file was modified. The capture matches `captures.sha256`.
- Recorded by the session (Opus 5.5); every finding, citation and fix is kept.

**VERDICT: FAIL** (a recommendation).
- **Holds:** `AM_PRES_ROWS` 1,024 is the right choice, and the inline drain stays unreachable on the acceptance set. The design (D2, D4.1–D4.6, D4.8's count, D6–D9) holds.
- **Fails:** the derivation behind the capacity and three bounds that rest on the same premise are false, and two citations do not carry their claims.
- **The re-attempt** is a narrow text revision; the corrected derivation is given.

## BLOCKING

**B-1 — Two or more field-end groups can be held one after another, so every bound that assumes "one held field end" is false, D4.7's 714 included.**
- **Where:** ADR :195–196, :201, :390, :207 (D4.8 (ii)), :87, :210 (D1.3 (c), D4.9), :266 (D10.1); Manifest :1984.
- **The two facts the bound must use:**
  - the full-queue wait (`am_bus.c:1262-1263`) keeps Denise at most 255 closed records behind;
  - the log holds at most C − c_last rows (C the last closed serial, c_last the last delivered close).
- **The counterexample**, on the board (one read per step, each drain stopping after its first field-end group); PAL, F = 312, steps up to M = 229:
  - end of step a: C = X, Denise at X−255; pending h′ (229 lines, close X−254), h (close X−170) and a;
  - the drain after step b (229 lines): h′ delivered and held; C − c_last = 483;
  - the drain after step c: h delivered and held; 628;
  - during step d: **857 rows**.
- **The latency is wrong too:** group a was replayed by the drain after step b but delivered after step d, two reads later.
- **The correct bound**, telescoped over chained holds:
  - D_n ≤ D₀ + n(M − F) + (M − 1), with D₀ ≤ M + (P − 1) − 1;
  - so rows ≤ max(2M + P − 1, 4M + (P − 1) − F − 2) = **857 < 1,024** on the acceptance set; the exporter gives the same;
  - samples ≤ 4 × 857 = 3,428 < 4,096, and D4.7 must state that the sample ring also bounds the reach;
  - at most **two** field-end groups can be held ahead of any group on the acceptance set (C − wrap ≤ 857 < 3F); *Spooky Town* (M ≈ 12) has no stacking;
  - the inline drain becomes reachable when 4M + 255 − F − 2 > 1,023, i.e. **M > ~270, with consecutive long steps across reads**. "Two steps within one read" cannot happen on the board.
- **D10.1's excess** is up to about (P − 1) + 3M plus the advance in progress.
- **Fix:**
  - restate D4.7 by case (no hold, one hold, chained holds) with 857 and 3,428;
  - R-EXP-INLINE's reach: steps > ~270 lines, consecutive across reads;
  - D4.8 (ii): the held span can exceed P + 1 lines, but the count stays ≤ 2,048, because the extra lines are few long-step groups; T-MARKS covers a chained hold;
  - D1.3 (c), D4.9 and Manifest :1984: "plus the field ends held ahead of it (at most two on the acceptance set)";
  - D10.1 re-derived;
  - a T-HOLD case with two field-end groups deliverable at one read.

  No mechanism changes, and 1,024 stands. The omission was in attempt 3's own formula, which revision 4 adopted.

**B-2 (§6.4) — two citations.**
- **(a)** D4.7's "that is in D11's in-place list" (:200) is false. D11 does not name R0528's `test_present_unit.c` (ctest, `CMakeLists.txt:3670`):
  - T-FULL (a) asserts `inline_drains > 0 && row_peak == AM_PRES_ROWS` on the 585-line step (`:178`);
  - T-FULL (b) elapses 700 lines and asserts the 512-row log overflowed (`:186-192`); it needs more than 1,024 lines.
  - Add both, the descriptions at `CMakeLists.txt:2551` and `:4468`, and re-run R0528's mutants (`mutate_presentation_code.sh`).
- **(b)** D10.1's "steps span wraps by up to 128 lines" (:266): ADR-0072 Context 12 counts **window rows** (vpos 44..299), "up to 128 in one step", which is about 172 lines. The bound uses whole steps, so nothing else changes.

## CONDITIONS

- **C-1 — The sizes.** D4.1's "about 32 KB" (:148) contradicts D4.7. The growth is 950,272 + 32,768 ≈ 0.98 MB, with rows of **1,856** bytes (`nm`: `g_pres_log` = 0xec030 = 512 × 1,856 + 16,384 + 48). The board check: `check_rpi4_boot_image.sh:185` bounds `.bss` at 11,963,312 for the cores image; the prototype's 9,204,384 becomes about 10.19 MB, and passes. The non-cores images are about 6.6 MB against 8,388,608.
- **C-2 — The 229-line premise is R0528's era**, before R0549 and R0551. R0553's board capture of *State of the Art* reads at most 44,100 cck (about 194 lines) over its sitting. Gate 3 measures the most lines per step over the full acceptance set on the v2.2 host build and asserts ≤ 270.
- **C-3 — ADR-0072 D5's last sentence** ("With 512 rows … R0522's 585-line step does [drain inline], by design (Q4)", `0072:39`) is now false, and Amends row 8 does not quote it. Add it, and Q4's matching sentence.
- **C-4 — D4.2's start refusal** changes `am_bus_cores_start`'s contract (ADR-0080 D3.4, `0080:87`), and no Amends row covers it. Also write "after any **successful** step" (a failed step leaves rows in the log, C-PRES-ERR).

## NOTES

- **N-1:** the attach's memset is at `am_bus.c:1593`.
- **N-2:** D4.1 says "five entry points"; D4.5 lists seven (step, line_advance, reset, and the display and audio attach and detach).
- **N-3:** `in_adv` lives in the log. Set it after the refusals (`test_present_unit.c:160` compares the log after refused calls), and make it a no-op when `bus->pres == NULL`.
- **N-4:** say what shape the inline branch takes: a parameter of `am_bus_present` (six call sites), or an internal function that `make_room` calls (then R16 (b)'s pin changes; Amends row 10 covers it).
- **N-5:** the Manifest's v2.2 entry cites only attempt 1 for "reviews that failed revisions 1-3".
- **N-6:** R0541's frozen `verify_quotes_gate1.sh:171` and `verify_quotes.sh:126` pin "AM_PRES_ROWS 512u". They are not in ctest; say they are not re-run.

**Verified as cited:** ADR-0072 Context 6 (229 lines); D5's quote; `refexport.c:172`, `:534`, `:544`, `:575`, `:592`; `am_bus.c:206-213`, `:1566-1576`, `:1784`; `am_machine.c:1394`; `0067:199-203`; the capture's figures (2,778 cck; 91/372; `pres_inline=0` on all 76 status lines).

## Attempt 3's findings

- **B-1:** partly resolved (the capacity is sound at ≤ 857; the derivation is false: B-1 here).
- **Resolved:** C-1 to C-6; N-1 to N-11 addressed (N-1, N-4, N-5, N-7: residues above).
