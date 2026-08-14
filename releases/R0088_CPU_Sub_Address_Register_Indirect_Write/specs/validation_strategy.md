# Validation Strategy — R0088

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 23 new test
functions (49 new checks, 224 total in the suite), covering:

- the read-modify-write fact directly (Memory's own old value read,
  source subtracted, difference written back);
- the source register is confirmed completely unchanged;
- the address register is confirmed completely unchanged;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, operand
  roles swapped relative to R0087's own tests;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp);
- the destination read failure leaves `cpu` completely unchanged;
- the shared-address-and-bounds-check fact (a successful read implies
  a successful write in this project's own flat Memory model),
  documented via a dedicated test;
- non-collision against SUB.L (An),Dn (R0087), SUB.L Dn,Dn (R0011),
  SUBA.L's own opmode-111 shape, and MOVE.L Dn,(An)'s own
  plain-overwrite opcode;
- determinism/repeatability, including Memory-state comparison.

All 23 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
