# R0555 — Gate 2, attempt 3: blind architecture review

- **Reviewer:** `gate-architecture-review`, Opus 5.5 (`claude-opus-5-5`), effort high. No fallback was observed.
- **Reviewed:** branch `r0555-gate0` at `8c438e11`:
  - ADR-0085 rev 3;
  - Manifest v2.2 rev 3 against v2.1, and the covering note;
  - against the pre-change code, the cited ADRs, F1–F13 and the captures.
- **What it ran:** it modified no file. The capture `sitting_2026-11-08d/r0555_fnowrap3_spooky.log` is byte-identical to `logs/` and matches `captures.sha256`.
- Recorded by the session (Opus 5.5). Every finding, citation and fix is kept.

**VERDICT: FAIL** (a recommendation). The design holds: D2's determinism, D4.1's single writers, D4.2's P/S behaviour, the `pub` store, D4.8 and the latency bound. It fails on one new defect. The re-attempt is a narrow revision covering B-1 and C-1–C-6.

## BLOCKING

**B-1 (§6.4) — R-EXP-INLINE's firing condition and its "no title reaches it" rest on a bound that D4 no longer has.**
- **Where:** ADR-0085:185, :187, :255, :257, :375; D1.2 :74.
- **The bound:** `0080:289` ("L + 255", "256 under cores") assumed the log empty at each step's start. That held only because v2.1's waits kept Denise within about two lines.
- **What D4 does instead.** The step-end drain stops at the oldest pending group j, leaving its replayed rows in the log. With the hold it also leaves the groups after a held field end. And rows keep entering in-clock at every line end (`am_bus.c:206-213`). So the log holds up to lines(j) + Denise's lag + lines(current step).
- **The acceptance set can reach it.** *State of the Art* has steps of up to 229 lines (ADR-0072 Context 6, D5). Example: 229 + about 54 + 229 = 512. The host lag reaches P, and on the board, at *Spooky Town*'s 44 lines, the same sum is 502. *State of the Art*'s board lag is unmeasured.
- **None of the evidence carries the claim for the acceptance set:**
  - *Spooky Town*'s figures are the prototype's, on another title;
  - 229 rows is a serial figure;
  - F8's prototype re-entered `deliver_rows` (`nowrap_prototype.patch:132-137`).
- **The effect:**
  - `on_frame` only sets a flag (`refexport.c:172`), and `frame_hash` is reset only when the F line is written (`:544`);
  - so two field ends in one read collapse into one F line, which shifts every later F line;
  - END folds the F lines (`:534`, `:575`), so it differs too;
  - *State of the Art* already meets the trigger "a step … of more than 200 lines".
- **Fix:** either
  - **(a), preferred:** `AM_PRES_ROWS` 512 → 1,024, with the bound rows ≤ lines(j) + (P − 1) + lines(current) + 1 ≤ 229 + 255 + 229 + 1 = 714 on the acceptance set, so the case is unreachable there by construction. Amend ADR-0072 D5, and check the board's BSS (about +0.9 MB);
  - **(b):** keep 512, declare the construct reachable on *State of the Art*, make a cores run with `inline_drains > 0` on the acceptance set invalid, and have Gate 3 measure it.
- **Either way:**
  - restate D4.7's "When" with the correct bound and the collapse effect;
  - the trigger becomes `inline_drains > 0` on a started cores machine (`pres_inline` on the board, the exporter's log);
  - in D10.2, an F-line or END difference is a FAIL returned to Francesco, never an "aside".

## CONDITIONS

- **C-1:** the Manifest's "A process that needs a result none of (a)–(d) can give has found a design error" (v2.2:1977) condemns (e). **Fix:** "(a)–(e)".
- **C-2:** the record queue's definition, "… and the bus process waits at a line's opening while it is full" (v2.2:1976), writes the full-queue wait into the Manifest. That contradicts the covering note :68 and his "Manifest: (a)", and makes :1973's synchronisation-point count undercount. **Fix:** delete the clause, or reconcile it and ask him.
- **C-3:** D9.1 (:238) and Amends row 14 (:357) say `site=read`, against D2.6 and the grammar `site=(step|status|switch)` (`check_cores_log_grammar.sh:70`; `guest.c:965`). **Fix:** remove `site=read` from both.
- **C-4:** the Manifest promises "exactly the order … never a different sequence" (v2.2:1984), while the ADR declares a cross-sink exception. **Fix:** "each sink receives exactly the sequence …", and name the exception.
- **C-5:** the covering note :80 and the Manifest's revision heading :15 still say "revision 2". **Fix:** revision 3.
- **C-6:** ADR :336 and the covering note :52 still say "late by up to one line". **Fix:** the window wording.

## NOTES

- **N-1:** the log's attach memsets it (`am_bus.c:1594`), so "`entry_epoch` starts at 1" has no writer; assign it to the attach or drop it, and make `entry_epoch` `uint64_t`.
- **N-2:** `in_adv` must be cleared on every return path (`am_machine.c:1394-1397`), and `bus_pres_entry` must run after the refusals (ADR-0072 D4; `am_machine.c:359-361`).
- **N-3:** state that (iii) runs after (ii) has used up the marks: the trailing samples at the reset and at `drain-sink`, ADR-0067 D3 (iii); the prototype does it (`patch:166-177`).
- **N-4:** name the inline drain as a branch of `am_bus_present`, so that `mk_r`, `row_r` and `smp_r` keep one writer. `bus_pres_make_room` is in the producer's list (`am_present.h:17-19`).
- **N-5:** "which cores start checks" (D4.2): the start checks replay only (`am_bus.c:1784`), not delivery.
- **N-6:** T-CLX's `mw > 0` (:274) against D10.3's `wait_n[MERGE]` (:264).
- **N-7:** D10.1's excess misses one step: the group's close can be up to a step past the wrap (ADR-0072 Context 12: up to 128 lines). The bound is P + 1 lines plus two steps' lines.
- **N-8:** Amends row 22's quote spans `0067:199-203`.
- **N-9:** F1's heading (`gate0_findings.md:7`) still says "in scope"; annotate it.
- **N-10:** the sample-ring proof (D4.7) holds only because `pulled`, and the newest log row, are refreshed by the in-clock pulls at every line end. Say so: with `bound` frozen at the step's start, a 1,170-line step would overflow (1,170 × 3.55 ≈ 4,150 > 4,096).
- **N-11:** 91/372 and 2,778 cck are verified; also cite `pres_inline=0` over the whole run.

## Attempt 2's findings

- **Resolved:** B-1; C-2 to C-9; N-1 to N-8 and N-10 to N-12 addressed.
- **Partly resolved:**
  - C-1: the "(a)–(d)" sentence remains, and the record queue's clause is a new contradiction (C-2 here);
  - N-9: the Manifest is fixed; the ADR and the covering note are not (C-6 here).

## Re-attempt

Revise for B-1, choosing (a) or (b) and showing Francesco the choice, and for C-1–C-6. The design is not sent back.
