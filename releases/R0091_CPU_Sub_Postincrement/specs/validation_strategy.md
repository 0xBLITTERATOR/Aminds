# Validation Strategy — R0091

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 21 new test
functions (48 new checks, 422 total in the suite), covering:

- basic difference value correctness;
- the address register is confirmed incremented by exactly 4, AFTER
  the read;
- the read-before-increment ordering, confirmed via a dedicated test
  with different values at the pre- and post-increment addresses;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp), including the increment applying to usp/ssp themselves;
- the source read failure leaves `cpu` completely unchanged
  (including the address register NOT being incremented);
- non-collision against SUB.L (An),Dn (R0087), SUB.L Dn,Dn (R0011),
  and SUBA.L's own opmode-111 shape;
- determinism/repeatability.

All 21 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
