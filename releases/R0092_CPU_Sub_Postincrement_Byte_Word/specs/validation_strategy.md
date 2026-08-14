# Validation Strategy — R0092

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 39 new test
functions (20 byte + 19 word; 75 new checks, 497 total in the suite),
covering:

- basic difference value correctness at each size;
- destination upper-bits preservation at each size;
- a non-A7 register incrementing by exactly 1 for a byte operand, and
  by exactly 2 for a word operand;
- the A7 byte-size exception (increment by 2, not 1), confirmed in
  both user mode (usp) and supervisor mode (ssp) — byte size only;
- the read-before-increment ordering at each size;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a representative V/C (overflow/borrow) quadrant at each size;
- X mirrors C;
- system byte unaffected;
- the source read failure leaves `cpu` completely unchanged (address
  register NOT incremented);
- non-collision against SUB.L (An)+,Dn (R0091), SUB.B/W (An),Dn
  (R0089), SUB.B/W Dn,Dn (R0014), and (at word size) SUB.B (An)+,Dn's
  own new row;
- determinism/repeatability.

All 39 tests passed on the first full build/test run. One
test-authoring bug (an out-of-bounds `cpu.a[7]` write in the word A7
test — A7 is tracked via `usp`, not `a[]`) was caught by the compiler
itself (`-Warray-bounds`) before any test executable ran, and fixed
immediately.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
