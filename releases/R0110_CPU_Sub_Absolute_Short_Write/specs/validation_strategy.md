# Validation Strategy — R0110

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 22 new test
functions (46 new checks, 1529 total in the suite), covering:

- basic difference value correctness, writing back to the address
  given directly by the sign-extended extension word;
- sign-extension of a high-bit-set extension word to a HIGH 32-bit
  address, proven via a directed out-of-range failure on the write
  direction too;
- a zero extension word correctly addressing address 0;
- full isolation confirming EVERY address register is completely
  untouched — no register operand at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, plus the
  dedicated ordinary-borrow CCR test SUB's own write-direction
  template requires;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- both fallible reads plus the fallible write (extension word,
  destination read, destination write) tested independently;
- non-collision against R0109's own read direction and every other
  prior SUB addressing-mode mechanism's own write/Dn,Dn form
  (R0088/R0093/R0096/R0100/R0106/R0011), plus SUBA.L's own opmode-111
  shape;
- determinism/repeatability, including a repeated-N-times test.

All 22 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
