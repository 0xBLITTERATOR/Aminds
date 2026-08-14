# Validation Strategy — R0102

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 42 new test
functions (86 new checks, 1143 total in the suite), covering, at each
of byte and word size:

- basic difference value correctness, with Memory (not Dn) receiving
  the result at the effective address, confirmed via a poison value at
  the base-only address that must NOT be written;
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
- non-collision against SUB.B/W (d16,An),Dn (R0101), SUB.B/W Dn,(An)
  (R0090), a byte-vs-word cross-check, and SUBA.L's own opmode-111
  shape;
- determinism/repeatability, including a repeated-N-times test
  confirming Memory itself is byte-for-byte reproducible.

All 42 tests passed on the first full build/test run — zero
test-authoring bugs, in contrast to R0101's own single operand-order
mistake, attributed to careful cross-checking against the
already-established write-direction operand-role pattern (src=Dn
subtracted, dst=Memory holds the old value and receives the result)
before writing the V/C overflow tests this time.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
