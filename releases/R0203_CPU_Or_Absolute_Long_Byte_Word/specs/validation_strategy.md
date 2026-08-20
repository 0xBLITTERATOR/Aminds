# Validation Strategy — R0203

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 39 new test
functions (68 new checks, 1666 total in the suite: 20 for
`OR.B (xxx).L,Dn`, 19 for `OR.W (xxx).L,Dn` — word direction correctly
omits a duplicate "high addresses are not sign extended" test, since
that fact is proven once, in the byte direction, mirroring AND's own
R0170 precedent), covering:

- basic value computation, restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- absence of sign-extension for the 32-bit absolute address (byte
  direction only, per the R0170 precedent), reapplying R0201's own
  finding at narrow width, proven via a directed high-address case;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation) and
  the source read failure (the SECOND fallible operation) both leave
  `pc` and every register untouched;
- non-collision against OR.L (xxx).L,Dn (R0201, opmode `010`), OR.B/W
  (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`),
  DIVU.W's own opmode-011 shape, and (word direction only) this
  Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 39 new tests passed on the first full
build/test run. Every "poisoned register" literal was re-derived fresh
for OR's own `|` semantics (`0x00000000` where AND's own equivalent
test used `0xFFFFFFFF`), applying the lesson from R0200's own three
self-caught bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
