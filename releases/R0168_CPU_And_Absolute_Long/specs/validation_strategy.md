# Validation Strategy — R0168

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 18 new test
functions (35 new checks, 1558 total in the suite), covering:

- basic value computation via the single big-endian 32-bit address
  read;
- high addresses (top bit of the low byte set) are NOT sign-extended,
  unlike Absolute Short (R0164);
- the zero-address boundary case;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the address-word read failure (the FIRST fallible operation, 4 bytes
  at `pc+2`) and the effective-address read failure (the SECOND) both
  leave `pc` and every register untouched;
- non-collision against AND.L (xxx).W,Dn (R0164, sub-mode `000`),
  AND.L (An),Dn (R0144, ea-mode `010`), AND.L Dn,Dn (R0016, mode
  `000`), and MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `6*N`.

No A7-aliasing tests — NOT APPLICABLE by construction, since there is
no register operand.

Zero test-authoring bugs — all 18 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
