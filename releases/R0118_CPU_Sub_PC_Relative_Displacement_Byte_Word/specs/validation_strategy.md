# Validation Strategy — R0118

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 34 new test
functions (17 per size, 66 new checks, 1956 total in the suite),
covering per size:

- basic difference value correctness, using `(pc+2) + displacement` as
  the effective address;
- destination-upper-bits preservation;
- sign-extension of a negative displacement;
- full isolation confirming EVERY A register/usp/ssp is completely
  untouched — no base/index register to read at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix at the
  narrow width;
- X mirrors C on the set path;
- system byte unaffected;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (d16,PC),Dn (R0117), SUB.B/W (An),Dn
  (R0089), the sibling narrow size's own row (byte vs word
  cross-checked against each other), and SUBA.L's own opmode-111
  shape;
- determinism across independently-executed instances.

**Zero test-authoring bugs — all 34 new tests passed on the first full
build/test run.**

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
