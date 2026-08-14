# Validation Strategy — R0109

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 22 new test
functions (44 new checks, 1483 total in the suite), covering:

- basic difference value correctness, using the address given
  directly by the sign-extended extension word;
- sign-extension of a high-bit-set extension word to a HIGH 32-bit
  address, proven via a directed out-of-range failure;
- a zero extension word correctly addressing address 0;
- full isolation confirming EVERY address register (not just one) is
  completely untouched — no register operand at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against all six prior SUB addressing-mode mechanisms
  (plain indirect R0087, postincrement R0091, predecrement R0095,
  displacement R0099, indexed R0105, Dn,Dn R0011) plus SUBA.L's own
  opmode-111 shape;
- determinism/repeatability, including a repeated-N-times test.

All 22 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
