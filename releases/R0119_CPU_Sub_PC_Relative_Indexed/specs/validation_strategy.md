# Validation Strategy — R0119

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 18 new test
functions (36 new checks, 1992 total in the suite), covering:

- basic difference value correctness, using
  `(pc+2) + index + disp8` as the effective address;
- the index register can be either Dn or An;
- the index register's own W/L size bit correctly selects
  sign-extended 16-bit vs. full 32-bit addressing;
- full isolation confirming only the destination and index registers
  are touched — every other D register, every A register (as a base),
  and usp/ssp are untouched;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on the set path;
- system byte unaffected;
- A7 used as the index register correctly aliases to usp (user mode)
  and ssp (supervisor mode);
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (d16,PC),Dn (R0117), SUB.L
  (d8,An,Xn),Dn (R0105), SUB.L (An),Dn (R0087), SUB.L Dn,Dn (R0011),
  and SUBA.L's own opmode-111 shape;
- determinism across independently-executed instances.

**Zero test-authoring bugs — all 18 new tests passed on the first full
build/test run.**

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
