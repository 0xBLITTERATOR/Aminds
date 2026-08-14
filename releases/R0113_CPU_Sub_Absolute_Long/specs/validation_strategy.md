# Validation Strategy — R0113

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 20 new test
functions (38 new checks, 1721 total in the suite), covering:

- basic difference value correctness, using the address given
  directly by the 32-bit address word;
- a high-bit-set 32-bit address confirmed to be used directly, NOT
  sign-extended (unlike Absolute Short, R0109);
- a zero address word correctly addressing address 0;
- full isolation confirming EVERY register is completely untouched —
  no register operand at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- both fallible reads (address word, effective address) tested
  independently;
- non-collision against SUB.L (xxx).W,Dn (R0109, the same ea-mode at a
  different sub-mode), SUB.L (An),Dn (R0087, the same opmode at a
  different ea-mode), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111
  shape;
- determinism/repeatability, including a repeated-N-times test.

One test-authoring bug found and fixed: the
`repeated_n_times_is_reproducible` test initially had Memory's own
fixed subtrahend and D0's own accumulator starting value swapped —
caught by 1 failing check on the first verify run, fixed by matching
R0109's own analogous test precedent (Memory holds the fixed
subtrahend `1`, D0 starts at `100`).

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
