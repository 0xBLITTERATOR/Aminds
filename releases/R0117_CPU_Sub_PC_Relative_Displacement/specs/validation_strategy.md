# Validation Strategy — R0117

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 20 new test
functions (35 new checks, 1890 total in the suite), covering:

- basic difference value correctness, using `(pc+2) + displacement` as
  the effective address;
- the effective address confirmed to be exactly `pc+2` with a zero
  displacement — proven via a self-overlapping 32-bit write whose own
  top 16 bits double as the displacement;
- sign-extension of a negative displacement;
- full isolation confirming EVERY A register/usp/ssp is completely
  untouched — no base/index register to read at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on the set path;
- system byte unaffected;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (An),Dn (R0087), SUB.L (d16,An),Dn
  (R0099), SUB.L (xxx).W,Dn (R0109), SUB.L (xxx).L,Dn (R0113), SUB.L
  Dn,Dn (R0011), and SUBA.L's own opmode-111 shape;
- determinism across independently-executed instances.

**One test-authoring bug found and fixed**: the
`v_set_c_set_positive_minus_negative_overflow` test initially had D1
and Memory's own operand roles swapped — caught by 2 failing checks on
the first verify run, fixed by matching R0113's own analogous test
precedent exactly (destination holds the largest positive value,
Memory holds -1).

All 20 tests passed after the fix.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
