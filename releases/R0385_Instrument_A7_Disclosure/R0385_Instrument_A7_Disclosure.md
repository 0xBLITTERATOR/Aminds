# R0385 — The Instrument Names Its A7 Handling

**Status:** FROZEN — **Date:** 2026-08-25
**CPU behaviour changed:** **none.** `git diff` on `src/` and
`include/` is empty.

## 1. A gap found by auditing the campaign against its own brief

The campaign brief §2 requires the frame instrument to:

> *"Handle the `Ay == A7` ambiguity explicitly **and name it in the
> output** — R0371's own recorded lesson, where 26 apparent
> counterexamples were an unaccounted A7 delta."*

R0378 handled it, and handled it well: it compares `cpu.ssp`, the
**register**, rather than the A7 alias, because a group-0 frame always
pushes on the supervisor stack whatever mode the fault happened in.

**But it never named it in the output**, and the `a7_of` helper written
for the purpose was left unused — dead code sitting next to a
requirement it no longer met. R0378's own Gate 4 should have caught
that; it did not.

## 2. Why naming it matters, and the number makes the case

The tool now counts and prints the cases where taking the exception
**changed the S bit**, so A7 names USP before the fault and SSP after:

```
    (of the faulting cases, A7 changed meaning: user -> supervisor)    27182
```

**27,182 of 47,524 faulting cases — 57%.** Slightly over half of every
comparison this campaign made would have been meaningless had the tool
been phrased in terms of A7.

A reader of R0378's output could not previously see that. Now they can,
and the docstring says why the register is compared instead of the
alias.

## 3. What was verified in the same audit, and needed nothing

- **§4.1's "every memory destination form's cell must be checked, not
  just `(An)`."** All seven MOVE-from-SR memory cells compose exactly:
  base `8(1/1)` plus Table 8-1's EA gives `12(2/1)`, `12(2/1)`,
  `14(2/1)`, `16(3/1)`, `18(3/1)`, `16(3/1)`, `20(4/1)`. Checked, not
  assumed.
- **§4.4's 135 different-SSP cases**, which the brief itemises. Measured
  per family: **SUBX.w 41, SUBX.l 36, ADDX.l 32, ADDX.w 26** — the
  brief's figures **exactly**, and unchanged by R0382, which is how that
  release established they do not share its cause.
- **§5's before-measurement discipline.** Each release's "before" is the
  previous release's frozen sweep, taken before the later release
  existed. That is evidence rather than assertion, and the release
  documents say which sweep they used rather than claiming a stash they
  did not perform.

## 4. Verification

- `git diff` on `src/` and `include/`: **empty**.
- The whole-corpus sweep is unchanged in every figure except the new
  line: SSW defined bits 0 divergences, access address 0, status
  register 1,047.
