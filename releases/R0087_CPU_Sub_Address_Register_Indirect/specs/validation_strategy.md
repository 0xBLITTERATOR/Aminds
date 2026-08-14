# Validation Strategy — R0087

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 20 new test
functions (43 new checks, 175 total in the suite), covering:

- basic difference value correctness;
- the address register is confirmed completely unchanged (plain
  indirect has no side effect on it);
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, reusing
  the exact literals from SUB.L Dn,Dn's own R0011 tests for direct
  comparability;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp);
- the source read failure leaves `cpu` completely unchanged;
- non-collision against SUB.L Dn,Dn (R0011) and SUBA.L's own
  opmode-111 shape;
- determinism/repeatability.

All 20 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
