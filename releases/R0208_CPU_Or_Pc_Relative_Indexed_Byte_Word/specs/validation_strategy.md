# Validation Strategy — R0208

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 37 new test
functions (67 new checks, 1954 total in the suite: 18 for
`OR.B (d8,PC,Xn),Dn`, 19 for `OR.W (d8,PC,Xn),Dn`), covering:

- correct `AM_OK` return and `pc += 4` advancement at both sizes;
- the basic OR computation via the three-term-sum effective address,
  restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- full isolation confirming every A register is completely untouched —
  there is no base register at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation) and
  the effective-address read failure (the SECOND) — each leaving `cpu`
  completely unmodified, `pc` NOT advanced even when the first read
  already succeeded;
- non-collision against OR.L (d8,PC,Xn),Dn (R0207, opmode `010`),
  OR.B/W (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode
  `000`), DIVU.W's own opmode-011 shape, and (word direction only)
  this Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `4*N`.

Zero test-authoring bugs — all 37 new tests passed on the first full
build/test run. R0207's own already-proven overlap-avoidance
discipline was applied proactively from the outset: every new test's
own target address is deliberately chosen well clear of the
opcode/extension-word region, using a fixed `0x20` displacement
(target `0x32`) for handler-level tests and a computed per-iteration
displacement (target `0x220`) for the repeated-execution tests.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
