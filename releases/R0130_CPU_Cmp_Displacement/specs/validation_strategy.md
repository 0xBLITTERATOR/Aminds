# Validation Strategy — R0130

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 26 new test
functions (47 new checks, 515 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- positive displacement arithmetic (top bit clear);
- negative displacement arithmetic (sign extension confirmed via a
  dedicated test with a poison value at the un-displaced address);
- zero displacement behaving identically to R0124's own Address
  Register Indirect mechanism;
- full isolation confirming every register is completely untouched
  except flags — Displacement has no auto-modify side effect at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X confirmed NEVER touched, in both directions;
- system byte unaffected;
- A7 aliasing in both privilege modes (as a base value only, no
  side effect);
- BOTH fallible reads (extension word, effective address) tested
  independently, confirming neither commits state on its own failure;
- non-collision against CMP.L (An),Dn/(An)+,Dn/-(An),Dn (R0124/R0126/
  R0128), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 26 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
