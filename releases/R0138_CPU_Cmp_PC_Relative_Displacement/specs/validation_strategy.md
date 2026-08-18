# Validation Strategy — R0138

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 17 new test
functions (31 new checks, 875 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- the `pc+2` base, proven via a self-overlapping zero-displacement
  test (reused unchanged from MOVE's own R0053/ADD's own R0081
  finding) — a single 32-bit write simultaneously serves as both the
  displacement extension word's own top 16 bits and the full 32-bit
  comparison operand;
- sign-extension of the 16-bit displacement via a dedicated
  negative-displacement test;
- full isolation confirming every register (including every address
  register) is completely untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (xxx).L,Dn (R0136), CMP.L (An),Dn
  (R0124), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 17 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
