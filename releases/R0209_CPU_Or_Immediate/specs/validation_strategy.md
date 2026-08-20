# Validation Strategy — R0209

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 21 new test
functions (36 new checks, 1990 total in the suite), covering:

- correct `AM_OK` return and `pc += 6` advancement;
- the basic OR computation via the direct 32-bit immediate read;
- full isolation confirming every A register (including usp/ssp) is
  completely untouched — no register operand of any role whatsoever,
  not even an index;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the immediate read failure — confirmed as the ONLY failure category,
  since there is no "effective address read failure" category at all
  for this mechanism;
- non-collision against OR.L (An),Dn (R0177), OR.L (d16,An),Dn
  (R0189), OR.L (d8,An,Xn),Dn (R0193), OR.L (xxx).W,Dn (R0197), OR.L
  (xxx).L,Dn (R0201), OR.L (d16,PC),Dn (R0205), OR.L (d8,PC,Xn),Dn
  (R0207), OR.L Dn,Dn (R0016), and DIVU.W's own opmode-011 shape — a
  ten-sibling non-collision proof;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `6*N`.

Zero test-authoring bugs — all 21 new tests passed on the first full
build/test run. Every "poisoned register" literal was re-derived fresh
for OR's own `|` semantics (`0x00000000` where AND's own equivalent
test used `0xFFFFFFFF`), continuing the discipline established at
R0200.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
