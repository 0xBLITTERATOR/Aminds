# Validation Strategy — R0140

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 18 new test
functions (32 new checks, 960 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- address-register-as-index correctness against the `pc+2` base;
- sign-extension of the 8-bit displacement;
- full isolation confirming every register (including every address
  register — there is no base role at all) is completely untouched
  except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- A7 aliasing confirmed at the index role, in both privilege modes;
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (d16,PC),Dn (R0138), CMP.L (d8,An,Xn),Dn
  (R0132), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 18 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
