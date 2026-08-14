# Validation Strategy — R0120

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 26 new test
functions (13 per size, 51 new checks, 2043 total in the suite),
covering per size:

- basic difference value correctness, using `(pc+2) + index + disp8`
  as the effective address;
- destination-upper-bits preservation;
- full isolation confirming only the destination and index registers
  are touched — every other D register, every A register (as a base),
  and usp/ssp are untouched;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix at the
  narrow width;
- X mirrors C on the set path;
- system byte unaffected;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (d8,PC,Xn),Dn (R0119), SUB.B/W (An),Dn
  (R0089), the sibling narrow size's own row (byte vs word
  cross-checked against each other), and SUBA.L's own opmode-111
  shape;
- determinism across independently-executed instances.

**Zero test-authoring bugs — all 26 new tests passed on the first full
build/test run.**

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
