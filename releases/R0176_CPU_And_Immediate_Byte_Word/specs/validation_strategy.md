# Validation Strategy — R0176

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 35 new test
functions (18 byte, 17 word; 66 new checks, 1989 total in the suite),
covering:

- basic AND value correctness at each size;
- (byte only) the byte-size quirk directly verified: a 16-bit
  extension word with a non-zero high byte is used, confirming the
  high byte is NOT part of the operand;
- destination upper-bits preservation at each size;
- full isolation across all seven A registers, both sizes;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags, both sizes;
- X confirmed never touched, in both starting states, both sizes;
- system byte unaffected;
- the immediate read failure leaves `cpu` completely unchanged (the
  ONLY failure category), both sizes;
- non-collision against R0175's own `.L` sibling, each other's own new
  sibling row within this Release, R0146's own byte/word plain-
  indirect row, `AND.B/W Dn,Dn` (R0019), and MULU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility, with `pc` advancing
  by exactly `4*N`.

All 35 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
