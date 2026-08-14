# Validation Strategy — R0111

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 38 new test
functions (19 per size, 72 new checks, 1601 total in the suite),
covering per size:

- basic difference value correctness, using the address given
  directly by the sign-extended extension word;
- narrow-width correctness: destination's own upper bits preserved;
- sign-extension of a high-bit-set extension word to a HIGH 32-bit
  address, proven via a directed out-of-range failure;
- a zero extension word correctly addressing address 0;
- full isolation confirming EVERY register is completely untouched —
  no register operand at all;
- N/Z boundary conditions;
- a four-quadrant V/C (borrow/overflow) boundary matrix, plus the
  dedicated ordinary-borrow CCR test SUB's own byte/word template
  established;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (xxx).W,Dn (R0109, the same ea-mode/
  sub-mode at a different opmode) and SUB.B/W (An),Dn (R0089, the
  same opmode at a different ea-mode);
- determinism/repeatability, including a repeated-N-times test.

All 38 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
