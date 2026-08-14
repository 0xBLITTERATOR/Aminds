# Validation Strategy — R0094

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 35 new test
functions (18 byte + 17 word; 71 new checks, 615 total in the suite),
covering:

- the read-modify-write fact directly, at each size;
- a non-A7 register incrementing by exactly 1 for a byte operand, and
  by exactly 2 for a word operand;
- the A7 byte-size exception (increment by 2, not 1) confirmed in
  both user mode (usp) and supervisor mode (ssp) — byte size only;
- the source register is confirmed completely unchanged;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, both
  sizes;
- X mirrors C;
- system byte unaffected;
- the destination read failure leaves `cpu` completely unchanged
  (address register NOT incremented);
- non-collision against SUB.L Dn,(An)+ (R0093), SUB.B/W Dn,(An)
  (R0090), and (at word size) SUB.B Dn,(An)+'s own new row;
- determinism/repeatability, including Memory-state comparison.

All 35 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
