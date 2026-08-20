# Validation Strategy — R0205

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 20 new test
functions (37 new checks, 1777 total in the suite), covering:

- correct `AM_OK` return and `pc += 4` advancement;
- the PC-relative base confirmed to be EXACTLY `pc+2`, via a dedicated
  self-overlap test (a single 32-bit value at `pc+2` simultaneously
  serves as both the zero-displacement's own top 16 bits and the full
  32-bit source operand);
- the basic OR computation;
- sign-extension of a negative displacement, correctly subtracting from
  the base (opcode/extension words deliberately placed at a non-default
  `cpu.pc = 0x210` to keep the negative-displacement target address
  within Memory's own 1024-byte range, applying the R0081/R0172 lesson
  from the outset);
- full isolation confirming every A register (including usp/ssp) is
  completely untouched — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation) and
  the effective-address read failure (the SECOND) — each leaving `cpu`
  completely unmodified, `pc` NOT advanced even when the first read
  already succeeded;
- non-collision against OR.L (An),Dn (R0177), OR.L (d16,An),Dn
  (R0189), OR.L (xxx).W,Dn (R0197), OR.L (xxx).L,Dn (R0201), OR.L
  Dn,Dn (R0016), and DIVU.W's own opmode-011 shape — a five-sibling
  non-collision proof;
- determinism and N-times-repeated reproducibility, with `pc` advancing
  by exactly `4*N`.

Zero test-authoring bugs — all 20 new tests passed on the first full
build/test run. Every "poisoned register" literal was re-derived fresh
for OR's own `|` semantics (`0x00000000` where AND's own equivalent
test used `0xFFFFFFFF`), continuing the discipline established at
R0200.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
