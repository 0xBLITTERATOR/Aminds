# Validation Strategy — R0101

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 42 new test
functions (84 new checks, 1057 total in the suite), covering, at each
of byte and word size:

- basic difference value correctness, and (byte size only) that the
  destination's upper bits are preserved;
- sign-extension of a negative displacement;
- the base address register left completely unchanged;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp), with no auto-modify side effect;
- both fallible reads (extension word, source) tested independently;
- non-collision against SUB.L (d16,An),Dn (R0099), SUB.B/W (An),Dn
  (R0089), a byte-vs-word cross-check, and SUBA.L's own opmode-111
  shape;
- determinism/repeatability, including a repeated-N-times test.

## Test-authoring bug found and fixed during Gate 4

The V/C overflow boundary tests for both byte and word size initially
set `D1` (destination) to the "-1" literal and Memory (source) to the
largest-positive literal — backwards relative to the established
pattern (destination holds the positive value, Memory holds -1). Since
`result = D1 - Memory`, this computed the wrong result and produced
the wrong flags, caught by the first full verify run (4 failing
checks). Fixed by swapping the literals to match the precedent already
set at R0097's own analogous test. Not a defect in either handler.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
