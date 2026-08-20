# Validation Strategy — R0202

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 22 new test
functions (40 new checks, 1598 total in the suite), covering:

- the OR result written back to the address-word-given effective
  address;
- the source register left completely unchanged;
- high addresses (top bit of the low byte set) are NOT sign-extended,
  reapplying R0198's own finding at Absolute Long width;
- the zero-address boundary case;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the address-word read failure (the FIRST fallible operation, 4 bytes
  at `pc+2`), the destination read failure (the SECOND), and the
  destination write failure case (the THIRD, documenting the shared-
  bounds-check finding);
- non-collision against OR.L (xxx).L,Dn (R0201, opmode `010`), OR.L
  Dn,(xxx).W (R0198, sub-mode `000`), OR.L Dn,(An) (R0178, ea-mode
  `010`), OR.L Dn,Dn (R0016, mode `000`), and DIVU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `6*N`, confirming both CPU state and resulting
  memory state are byte-for-byte identical.

No A7-aliasing tests — NOT APPLICABLE by construction, since there is
no register operand.

Every test literal was derived fresh for OR's own `|` semantics, per
the discipline established at R0201 (in reaction to R0200's own three
self-caught bugs) rather than copy-adapted from AND's own `&` tests.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
