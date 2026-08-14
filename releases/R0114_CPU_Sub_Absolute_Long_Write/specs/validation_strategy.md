# Validation Strategy — R0114

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 22 new test
functions (42 new checks, 1763 total in the suite), covering:

- basic difference value correctness, writing back to the address
  given directly by the 32-bit address word;
- a high-bit-set 32-bit address confirmed to be used directly, NOT
  sign-extended, on the write direction too;
- a zero address word correctly addressing address 0;
- full isolation confirming EVERY register is completely untouched —
  no register operand at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, plus the
  dedicated ordinary-borrow CCR test SUB's own write-direction
  template requires;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- both fallible reads plus the fallible write (address word,
  destination read, destination write) tested independently;
- non-collision against SUB.L (xxx).L,Dn (R0113, the read-direction
  sibling), SUB.L Dn,(xxx).W (R0110, the same opmode at a different
  sub-mode), SUB.L Dn,(An) (R0088, the same opmode at a different
  ea-mode), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111 shape;
- determinism/repeatability, including a repeated-N-times test
  accumulating into a fixed Memory address across four instructions.

All 22 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
