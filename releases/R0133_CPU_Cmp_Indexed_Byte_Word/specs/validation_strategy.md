# Validation Strategy — R0133

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 34 new test
functions (58 new checks, 679 total in the suite), covering, per size
(byte then word):

- basic comparison value correctness, confirmed NEVER stored;
- address-register-as-index correctness;
- sign-extension of the 8-bit displacement;
- full isolation confirming every register is completely untouched
  except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- A7 aliasing confirmed at the index role, once per size (user mode
  for byte, supervisor mode for word — both privilege modes covered
  across the pair, reusing R0132's own dual-mode finding rather than
  re-proving both modes at both sizes);
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (d8,An,Xn),Dn (R0132), CMP.B/W (An),Dn
  (R0125), and — for word — the sibling `.B` shape from this same
  Release;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 34 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
