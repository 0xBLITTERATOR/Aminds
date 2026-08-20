# Validation Strategy — R0210

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 36 new test
functions (66 new checks, 2056 total in the suite: 18 for
`OR.B #imm,Dn`, 18 for `OR.W #imm,Dn`), covering:

- basic value computation, restricted to the low byte/word;
- the byte-size 16-bit-read-then-mask quirk explicitly proven (a
  16-bit extension word with a non-zero high byte is used, confirming
  the high byte is NOT part of the operand), byte direction only;
- the destination's stale upper bits preserved on the narrow write;
- full isolation confirming every A register (including usp/ssp) is
  completely untouched — no register operand of any role whatsoever;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the immediate read failure — confirmed as the ONLY failure category
  at both sizes;
- non-collision against OR.L #imm,Dn (R0209, opmode `010`), OR.B/W
  (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`),
  DIVU.W's own opmode-011 shape, and (word direction only) this
  Release's own new byte-direction row — the project's own FINAL
  non-collision proof for OR's own addressing-mode surface;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `4*N`.

Zero test-authoring bugs — all 36 new tests passed on the first full
build/test run. Every "poisoned register" literal was re-derived fresh
for OR's own `|` semantics (`0x00`/`0x0000` where AND's own equivalent
test used `0xFF`/`0xFFFF`), continuing the discipline established at
R0200.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
