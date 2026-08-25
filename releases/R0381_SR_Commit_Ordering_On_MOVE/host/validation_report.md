# R0381 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Nothing changed

`git status --porcelain` on `src/` and `include/`: **empty**.
`verify`: 25,446 PASS, zero FAIL. MCL68: `ALL_DONE` at 1,611,724.
The status register divergence count is **1,047**, unchanged.

## V-2 — The brief's description, corrected

Our stacked SR equals the initial SR in every diverging case; the
corpus's does not. **We do not update the flags on a fault; the corpus
does.** §4.3 states it the other way round.

## V-3 — The rule, and where it breaks

Source read faults: SR unchanged in **839/839** (MOVE.w) and **869/869**
(MOVE.l). Unanimous.

Destination write faults: MOVE.w updated 604, unchanged 44 — **all 44
coincidences, zero unexplained.** MOVE.l updated 471, unchanged 147 — of
which 13 coincidences, 23 memory-source not evaluated, and **111
genuinely not updated**, computed from the true 32-bit source value.

## V-4 — One analysis error, recorded

An earlier pass reported 131 unexplained. The corpus's `we` transaction
is `.w` even for a long, so computing N and Z from a 16-bit value at
32-bit width was wrong. **Third analysis error in this campaign to
produce a false counterexample**, and recorded for the same reason as
the first two: the pattern is the finding.

## V-5 — What this validates

That the question is R0371's, that it splits by operand size in the same
direction, and that it still does not yield a statable rule.

It validates nothing about the CPU, which is unchanged.
