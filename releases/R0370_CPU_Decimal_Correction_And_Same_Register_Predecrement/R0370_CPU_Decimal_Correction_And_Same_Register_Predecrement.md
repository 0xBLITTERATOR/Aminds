# R0370 — The Decimal Correction, and the Same-Register Predecrement

**Status:** FROZEN — **Date:** 2026-08-25
**Model / effort:** Fable, effort Max (read from the settings in force).
**New ADR:** none — see `docs/README.md`.

## 1. Purpose

Two independent defects, both found by instruments this project did not
write, and neither of them visible to a test written by the same hand as
the code. R0369 installed MCL68; it named the first within seconds.

## 2. Defect 1 — the decimal correction (ABCD, SBCD, NBCD)

Each of **twelve** BCD handlers carried its own copy of a "clean
decimal" algorithm: subtract 10 from the low digit, carry one into the
high digit. That is correct for valid BCD and wrong for everything else,
because a single subtraction cannot absorb a low-digit sum that reaches
30 (`$F + $F`) — the correction has to carry **twice**.

The 68000 does not work that way at all. It adds or subtracts in
**binary** and then applies a decimal correction. R0370 replaces all
twelve copies with two shared primitives, `bcd_add` and `bcd_sub`.

### How the algorithms were established

Not guessed, and not copied. Derived from the R0367 reference corpus and
then checked against the Authorized source's own definition:

- **On the whole defined domain** — all 20,000 valid-BCD operand triples,
  both X values — both primitives reproduce **plain decimal arithmetic
  exactly**. That is the manual's definition of these instructions
  (`Source₁₀ ± Destination₁₀ ± X`), and it is all a conforming program
  can rely on. Two new tests assert this exhaustively in `verify`.
- **On the undefined domain**, they match the reference corpus 100%:
  ABCD 1,256/1,256, SBCD 1,230/1,230, NBCD 403/403 register cases.

### One asymmetry, measured and disclosed

The `$60` high correction follows the **decimal carry** in `bcd_add` and
the **binary borrow** in `bcd_sub`. No symmetric rule reproduces both;
every candidate was simulated (a symmetric `bcd_add` scores 72% against
the corpus).

The two are not equally consequential, and the release says so:

- For `bcd_add` the decimal rule is **required by the manual**. The
  candidates differ on 8,400 of the 20,000 valid triples, and only the
  decimal one is real decimal arithmetic.
- For `bcd_sub` the candidates are **indistinguishable across the entire
  defined domain**. That choice is therefore a **disclosed convention**
  covering undefined inputs only, adopted because it matches the
  hardware-derived corpus.

### V is left alone

The manual declares V undefined for these instructions. The corpus has a
definite V behaviour which **no rule tried reproduced** (best 97.77%),
so modelling it would be fabricated knowledge (§6.4). V is cleared, this
project's standing convention for an undefined flag, and that is stated
rather than left to be inferred.

## 3. Defect 2 — the same-register predecrement (eight handlers)

`ABCD/SBCD/ADDX/SUBX -(Ay),-(Ax)` with **Ay == Ax** predecrements the
register **twice**: the source at `An − size`, the destination at
`An − 2·size`. Our handlers read the register a second time for the
destination — and the register is written back only after both accesses
succeed, so the second read saw the **original** value. Both operands
came from the same address, and the register ended one decrement short.

Found by the reference vectors, which reported *every* same-register case
as a divergence: exactly 153 of ABCD's and 147 of SBCD's, matching the
failure counts precisely.

The same defect was present in `ADDX.B/W/L` and `SUBX.B/W/L`. Fixing the
BCD instructions and knowingly leaving those broken was not defensible,
so all eight handlers are corrected — one defect in one idiom, not
incidental refactoring.

## 4. The MCL68 quarantine, and why it exists

Fixing the arithmetic did **not** make MCL68's ABCD test pass, and
investigation showed it cannot be made to pass by being correct.

MCL68's exhaustive ABCD test runs 23,716 iterations over operands
counted in **hex** from `$00` to `$99`, so its inputs include `$0A`–`$0F`
and every other non-decimal digit. Its three expected constants were
produced by Easy68K, and they are **not mutually consistent under any
single algorithm**: the expected carry count `$5AFC` is what the old
clean-decimal rule produces, but that same rule produces `$1C4E44` and
`$44` where MCL68 expects `$1C9A34` and `$34`. Five candidate rules were
simulated over the exact loop; none reproduces all three. The simulation
used reproduces our own CPU's output exactly, so it is faithful.

`tests/mcl68/mcl68_run.c` therefore gains a **quarantine table**: named
addresses the runner steps over, each with a written justification, all
printed on every run. This is R0367's S-6 applied — MCL68 is not an
Authorized source, and where it is demonstrably wrong, obeying it would
mean breaking the CPU to please a test.

The quarantine is deliberately narrow, and the numbers show it:

- **ABCD**: six entries, the three cumulative accumulators of each of its
  two blocks.
- **SBCD**: **two** entries — only the carry counters. Our SBCD
  reproduces MCL68's expected *results* exactly (`$1C459E`, `$9E`); only
  the C flag differs, on 270 of 23,716 invalid-BCD pairs, where our rule
  is the corpus's and MCL68's is Easy68K's.
- **NBCD**: **none**. Every check passes.
- Two candidate ABCD entries were **removed** after measurement showed
  they never fire. A quarantine entry that never fires is an accusation
  with nothing behind it.

## 5. Result — MCL68 runs to completion

The suite reaches **`ALL_DONE`**, its own success terminator (its source
says, above that address, *"Loop here when all tests pass"*), after
**1,611,724 instructions**.

**58 opcode families, every assertion but the 8 quarantined ones.**

The frontier constant is raised from 334,880 to 1,611,724 — its terminal
value. It can no longer advance, only regress, and a regression fails
the build.

Against the reference vectors, all five affected families now report
**100% on registers and memory**: ABCD, SBCD, NBCD, ADDX.B, SUBX.B.

## 6. Verification

- `cmake --build build --target verify` — **25,435 PASS, zero FAIL.**
- Release configuration: clean, zero warnings.
- Two exhaustive new tests walk all 10,000 valid-BCD pairs for ABCD and
  for SBCD inside `verify`, so the defined domain is guarded by this
  repository's own suite and not only by an external instrument.

## 7. Registered, not chased

**`ADDX.W/L` and `SUBX.W/L` memory forms remain wrong.** Measured
before this release (63.80%, 86.24%, 62.80%, 86.00% on registers) and
after (67.32%, 89.52%, 65.84%, 88.96%) — this release improved them by
fixing the shared predecrement, but a **second, distinct and
pre-existing** defect remains in the word and long forms.

The before-measurement was taken deliberately, by stashing this
release's changes, so that the claim "pre-existing, not introduced here"
is evidence rather than assertion. It is R0371's subject.
