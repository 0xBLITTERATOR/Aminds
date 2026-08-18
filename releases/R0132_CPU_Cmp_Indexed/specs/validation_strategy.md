# Validation Strategy — R0132

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 22 new test
functions (39 new checks, 621 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- word-sized data-register index (sign-extended, upper bits discarded)
  and long-sized data-register index (full 32-bit value used), tested
  against the SAME register value to prove the size bit is honored;
- address-register-as-index correctness;
- sign-extension of the 8-bit displacement;
- full isolation confirming every register is completely untouched
  except flags — Indexed has no auto-modify side effect on the base;
- N/Z boundary conditions and a partial V/C boundary check;
- X confirmed NEVER touched, in both directions;
- system byte unaffected;
- A7 aliasing confirmed independently at BOTH roles (base and index),
  in both privilege modes;
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (An),Dn (R0124), CMP.L (d16,An),Dn
  (R0130), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
