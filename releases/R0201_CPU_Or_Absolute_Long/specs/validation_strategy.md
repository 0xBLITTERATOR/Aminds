# Validation Strategy — R0201

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 19 new test
functions (35 new checks, 1558 total in the suite), covering:

- basic value computation via the single big-endian 32-bit address
  read;
- high addresses (top bit of the low byte set) are NOT sign-extended,
  unlike Absolute Short (R0197);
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
- non-collision against OR.L (xxx).W,Dn (R0197, sub-mode `000`), OR.L
  (An),Dn (R0177, ea-mode `010`), OR.L Dn,Dn (R0016, mode `000`), and
  DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `6*N`.

No A7-aliasing tests — NOT APPLICABLE by construction, since there is
no register operand.

**Every test literal was derived fresh for OR's own `|` semantics**,
rather than copy-adapted from AND's own `&` tests — applying the
lesson from R0200's own three self-caught test-authoring bugs (a
poisoned register value of `0xFFFF`/`0xFFFFFFFF`, a safe identity for
AND's own `&`, is NOT safe for OR's own `|`; the correct OR identity
is `0x00000000`). Every "starting register value" in this Release's
own tests uses `0x00000000` where AND's own equivalent test used
`0xFFFFFFFF`.

Zero test-authoring bugs — all 19 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
