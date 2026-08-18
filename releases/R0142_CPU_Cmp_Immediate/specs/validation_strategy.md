# Validation Strategy — R0142

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 16 new test
functions (30 new checks, 1046 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- full isolation confirming every register (including every address
  register — there is no base or index role at all) is completely
  untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- the SINGLE fallible read (the immediate value itself) tested via a
  directed failure — only one such test exists, unlike every prior
  mechanism's own TWO;
- non-collision against SIX sibling mechanisms, since Immediate is the
  final row added to the mode-`111` register-field ladder: CMP.L
  (d8,PC,Xn),Dn (R0140), CMP.L (d16,PC),Dn (R0138), CMP.L (xxx).L,Dn
  (R0136), CMP.L (An),Dn (R0124), CMP.L Dn,Dn (R0012), and CMPA.L's
  own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 16 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
