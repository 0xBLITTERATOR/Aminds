# Validation Strategy — R0139

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 29 new test
functions (53 new checks, 928 total in the suite), covering, per size
(byte then word):

- basic comparison value correctness, confirmed NEVER stored;
- the `pc+2` base, proven via the self-overlapping zero-displacement
  test technique restated independently at each size;
- sign-extension of the 16-bit displacement via a dedicated
  negative-displacement test;
- full isolation confirming every register (including every address
  register) is completely untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- BOTH fallible reads (extension word, effective address) tested
  independently at both sizes;
- non-collision against CMP.L (d16,PC),Dn (R0138), CMP.B/W (xxx).L,Dn
  (R0137), and — for word — the sibling `.B` shape from this same
  Release;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 29 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
