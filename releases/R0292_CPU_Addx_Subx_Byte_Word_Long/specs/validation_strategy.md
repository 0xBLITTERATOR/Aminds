# R0292 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_addx_subx.c` (62 checks), following
`test_cpu_bsr_rts.c`'s own bundled-pair structure:

- ADDX.L Dy,Dx: X=0 basic, X=1 genuinely changes the result, the
  carry boundary, "zero+zero+X=1 still carries", sticky-Z in both
  directions, overflow boundary, misdecode regression (including the
  load-bearing ADD.B Dn,-(An) non-collision check), determinism.
- ADDX.B/.W Dy,Dx: upper-bits preservation.
- ADDX.L -(Ay),-(Ax): basic (both registers predecremented, correct
  value written back), a source-read-failure test (both registers
  uncommitted), a destination-read-failure test (Ay uncommitted even
  though its own read already succeeded - the full-atomicity check).
- ADDX.B -(Ay),-(Ax): basic byte-width coverage through the
  predecrement path.
- SUBX.L Dy,Dx: the mirrored set (X-as-input, borrow boundary,
  sticky-Z, overflow boundary, register isolation, misdecode
  regression).
- SUBX.B/.W Dy,Dx: upper-bits preservation.
- SUBX.L -(Ay),-(Ax): basic and a destination-read-failure
  full-atomicity test.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (62 test executables including
`test_cpu_addx_subx` itself), confirming no prior Release's behavior
changed. One unrelated build-system issue was caught and fixed during
this Release's own first `verify` attempt: a literal `-(Ay),-(Ax)` in
a `CMakeLists.txt` `COMMAND ... echo` string broke the shell (the same
class of bug R0284's own `<ea>` lesson already flagged), fixed by
rewording the echo string to avoid parentheses.
