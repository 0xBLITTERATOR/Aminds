# Validation Strategy — R0086

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` is extended in place with 24 new test
functions (12 per size), covering:

- basic addition value correctness at each size;
- (byte only) the byte-size quirk directly verified: a 16-bit
  extension word with a non-zero high byte is used, confirming the
  high byte is NOT part of the operand;
- destination upper-bits preservation at each size;
- full isolation across all seven A registers, both sizes;
- N/Z boundary conditions;
- a representative V/C overflow/carry quadrant, both sizes;
- X mirrors C;
- system byte unaffected;
- the immediate read failure leaves `cpu` completely unchanged (the
  ONLY failure category), both sizes;
- non-collision against R0085's own `.L` sibling and one different
  ea-mode sibling (Address Register Indirect), both sizes, plus a
  byte-vs-word cross-check at the word size;
- determinism/repeatability.

All 24 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
