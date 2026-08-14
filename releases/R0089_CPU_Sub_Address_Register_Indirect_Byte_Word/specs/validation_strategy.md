# Validation Strategy — R0089

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 44 new test
functions (22 per size), covering:

- basic difference value correctness at each size;
- destination upper-bits preservation at each size;
- the address register is confirmed completely unchanged;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, both
  sizes;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp), both sizes;
- the source read failure leaves `cpu` completely unchanged;
- non-collision against SUB.L (An),Dn (R0087), SUB.B/W Dn,Dn (R0014),
  and (at word size) SUB.B (An),Dn's own new row;
- determinism/repeatability.

All 44 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
