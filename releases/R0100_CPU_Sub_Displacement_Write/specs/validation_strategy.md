# Validation Strategy — R0100

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 25 new test
functions (51 new checks, 973 total in the suite), covering:

- basic difference value correctness, writing to the effective address
  (base + displacement), not the base alone, confirmed via a poison
  value at the base-only address that must NOT be written;
- sign-extension of a negative displacement;
- the base address register left completely unchanged (no auto-modify
  side effect);
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp), with no auto-modify side effect;
- all three fallible operations tested independently: extension-word
  read failure, destination read failure, and (via a dedicated test)
  the shared-address-and-bounds-check fact that a successful read
  always implies a successful write in this project's own flat Memory
  model;
- non-collision against SUB.L (d16,An),Dn (R0099), SUB.L Dn,(An)
  (R0088), and SUBA.L's own opmode-111 shape;
- determinism/repeatability, including a repeated-N-times test
  confirming Memory itself (not just cpu state) is byte-for-byte
  reproducible.

All 25 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
