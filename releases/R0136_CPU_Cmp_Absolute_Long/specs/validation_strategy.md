# Validation Strategy — R0136

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 17 new test
functions (31 new checks, 793 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- the ABSENCE of sign-extension, proven via a directed test (a
  high-bit-set LOW byte of the 32-bit address must not be misread as a
  sign bit — distinguishing this Release from R0134's own Absolute
  Short finding);
- the zero-address boundary;
- full isolation confirming every register (including every address
  register) is completely untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- BOTH fallible reads (32-bit address word, effective address) tested
  independently, reusing the exact boundary addresses established at
  ADD's own R0078 (`0x3FC` for the address-word failure, `0x400` for
  the effective-address failure) rather than re-deriving them and
  risking R0135's own off-by-boundary mistake;
- non-collision against CMP.L (xxx).W,Dn (R0134), CMP.L (An),Dn
  (R0124), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 17 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
