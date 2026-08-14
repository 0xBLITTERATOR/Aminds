# Validation Strategy — R0093

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 22 new test
functions (47 new checks, 544 total in the suite), covering:

- the read-modify-write fact directly (Memory's own old value read,
  source subtracted, difference written back);
- the address register is confirmed incremented by exactly 4, AFTER
  the write succeeds;
- the source register is confirmed completely unchanged;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp), including the increment applying to usp/ssp themselves;
- the destination read failure leaves `cpu` (including the address
  register) completely unchanged;
- the shared-address-and-bounds-check fact (a successful read implies
  a successful write), documented via a dedicated test;
- non-collision against SUB.L (An)+,Dn (R0091), SUB.L Dn,(An) (R0088),
  and SUBA.L's own opmode-111 shape;
- determinism/repeatability, including Memory-state comparison.

All 22 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
