# Validation Strategy — R0164

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 17 new test
functions (35 new checks, 1346 total in the suite), covering:

- basic value computation with no register read at all;
- sign-extension of high addresses (an extension word with its own
  top bit set sign-extends to a HIGH 32-bit address), proven via a
  directed failure since the resulting address is far outside this
  project's own 1024-byte interim Memory;
- the zero-address boundary case (extension word `0x0000`);
- full isolation confirming every D and A register except the
  destination is completely untouched — including every A register,
  since there is no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation) and
  the source read failure (the SECOND fallible operation, at a normal
  but out-of-range absolute address) both leave `pc` and every
  register untouched;
- non-collision against AND.L Dn,Dn (R0016, mode `000`), AND.L
  (An),Dn (R0144, ea-mode `010`), and MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility.

No A7-aliasing tests — NOT APPLICABLE by construction, since there is
no register operand.

Zero test-authoring bugs — all 17 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
