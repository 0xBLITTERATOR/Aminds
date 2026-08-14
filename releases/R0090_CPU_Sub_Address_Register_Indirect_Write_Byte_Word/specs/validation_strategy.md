# Validation Strategy — R0090

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 32 new test
functions (16 per size), covering:

- the read-modify-write fact directly, at each size;
- the source register is confirmed completely unchanged;
- the address register is confirmed completely unchanged;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, both
  sizes;
- X mirrors C;
- system byte unaffected;
- the destination read failure leaves `cpu` and Memory completely
  unchanged, at each size;
- non-collision against SUB.L Dn,(An) (R0088), SUB.B/W (An),Dn
  (R0089), and (at word size) SUB.B Dn,(An)'s own new row;
- determinism/repeatability, including Memory-state comparison.

All 32 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
