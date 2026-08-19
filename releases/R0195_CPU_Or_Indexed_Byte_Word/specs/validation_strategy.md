# Validation Strategy — R0195

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 43 new test
functions (76 new checks, 1220 total in the suite: 23 for
`OR.B (d8,An,Xn),Dn`, 20 for `OR.W (d8,An,Xn),Dn`), covering:

- basic value computation, restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- an address register used as the index (byte direction only — the
  word direction's own index-role coverage was already established
  by the byte direction's own test and is not re-duplicated per OR's
  own established practice of not repeating every Indexed-specific
  sub-case at both sizes when the shape is identical);
- both the base and index address registers left completely unchanged
  (no auto-modify side effect);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the base role (user mode + supervisor mode,
  byte direction) and the index role (user mode + supervisor mode,
  byte direction), with supervisor-mode-only re-confirmation at the
  word direction (per OR's own established economy of not repeating
  every user/supervisor pairing at every size once the underlying
  aliasing primitive itself is already covered elsewhere in the
  suite);
- explicit re-confirmation that NO A7 byte-size exception applies at
  either role, since Indexed has no auto-modify side effect at any
  size (per AND's own R0162 finding);
- the effective-address read failure (the SECOND fallible operation,
  after the extension word) leaves `pc` and every register untouched;
- non-collision against OR.L (d8,An,Xn),Dn (R0193, opmode `010`),
  OR.B/W (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode
  `000`), DIVU.W's own opmode-011 shape, and (word direction only)
  this Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 43 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
