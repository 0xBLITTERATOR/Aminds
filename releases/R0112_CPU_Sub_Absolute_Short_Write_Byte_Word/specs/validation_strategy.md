# Validation Strategy — R0112

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 40 new test
functions (20 per size, 82 new checks, 1683 total in the suite),
covering per size:

- basic difference value correctness, writing back to the address
  given directly by the sign-extended extension word;
- sign-extension of a high-bit-set extension word to a HIGH 32-bit
  address, proven via a directed out-of-range failure on the write
  direction too;
- a zero extension word correctly addressing address 0;
- full isolation confirming EVERY register is completely untouched —
  no register operand at all;
- N/Z boundary conditions;
- a four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- all three sequential fallible Memory operations (extension word,
  destination read, destination write) tested independently, including
  the "no genuinely separate write-only failure" finding restated for
  this Release;
- non-collision against SUB.B/W (xxx).W,Dn (R0111, the same ea-mode/
  sub-mode at a different opmode) and SUB.B/W Dn,(An) (R0090, the
  same opmode at a different ea-mode);
- determinism/repeatability, including a repeated-N-times test
  accumulating into a fixed Memory address across four instructions.

All 40 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
