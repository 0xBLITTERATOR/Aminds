# Validation Strategy — R0095

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 22 new test
functions (46 new checks, 661 total in the suite), covering:

- basic difference value correctness;
- the decrement-before-access ordering, confirmed via a dedicated
  test with distinct values at the original and new (decremented)
  addresses;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp);
- the source read failure leaves `cpu` completely unchanged
  (including the address register NOT being decremented);
- non-collision against SUB.L (An),Dn (R0087), SUB.L (An)+,Dn
  (R0091), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111 shape;
- determinism/repeatability.

All 22 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
