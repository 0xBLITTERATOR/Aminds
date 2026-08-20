# Validation Strategy — R0206

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 40 new test
functions (67 new checks, 1844 total in the suite: 20 for
`OR.B (d16,PC),Dn`, 20 for `OR.W (d16,PC),Dn`), covering:

- basic value computation, restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- sign-extension of a negative displacement, correctly subtracting
  from the base (byte direction only, per the established "prove once
  at narrower width" precedent — the address-computation fact itself
  is width-independent, already proven at `.L` width by R0205);
- full isolation confirming every A register (including usp/ssp) is
  completely untouched — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation) and
  the effective-address read failure (the SECOND) both leaving `cpu`
  completely unmodified, `pc` NOT advanced even when the first read
  already succeeded;
- non-collision against OR.L (d16,PC),Dn (R0205, opmode `010`), OR.B/W
  (d16,An),Dn (R0191, ea-mode `101`), OR.B/W (An),Dn (R0179, ea-mode
  `010`), OR.B/W Dn,Dn (R0019, mode `000`), DIVU.W's own opmode-011
  shape, and (word direction only) this Release's own new
  byte-direction row;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `4*N`.

Zero test-authoring bugs — all 40 new tests passed on the first full
build/test run. Every "poisoned register" literal was re-derived fresh
for OR's own `|` semantics (`0x00`/`0x0000` where AND's own equivalent
tests at other mechanisms used `0xFF`/`0xFFFF`), continuing the
discipline established at R0200.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
