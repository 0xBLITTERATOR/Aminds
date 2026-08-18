# Validation Strategy — R0134

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 17 new test
functions (30 new checks, 709 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- sign-extension of the 16-bit absolute address, proven via a directed
  failure (a high-bit-set extension word addresses `0xFFFF8000`, far
  outside the interim Memory's own 1024-byte range) rather than merely
  asserted;
- the zero-address boundary (extension word `0x0000` correctly
  addresses address 0);
- full isolation confirming every register (including every address
  register — there is no base role at all) is completely untouched
  except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (d8,An,Xn),Dn (R0132), CMP.L (d16,An),Dn
  (R0130), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 17 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
