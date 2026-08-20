# Validation Strategy — R0204

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 41 new test
functions (74 new checks, 1740 total in the suite: 21 for
`OR.B Dn,(xxx).L`, 20 for `OR.W Dn,(xxx).L` — word direction correctly
omits a duplicate "high addresses are not sign extended" test, that
fact proven once in the byte direction, mirroring AND's own R0171
precedent), covering:

- basic value computation, restricted to the low byte/word, with the
  destination's own old value read and ORed before being written back;
- the source register completely unchanged;
- absence of sign-extension for the 32-bit absolute address (byte
  direction only), reapplying R0201's/R0203's own finding to the
  WRITE direction;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the address-word read failure (the FIRST fallible operation), the
  destination read failure (the SECOND), and the shared-bounds-check
  finding for the destination write (the THIRD) all separately
  exercised;
- non-collision against OR.L (xxx).L,Dn (R0201, opmode `010`), OR.L
  Dn,(xxx).L (R0202, opmode `110`), OR.B Dn,(xxx).L (this Release's
  own read-direction sibling, R0203, opmode `100`), OR.B Dn,(xxx).W
  (R0200, mechanism sibling), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn
  (R0019, mode `000`), DIVU.W's own opmode-011 shape, and (word
  direction only) this Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 41 new tests passed on the first full
build/test run. Every "poisoned register" literal was re-derived fresh
for OR's own `|` semantics (`0x00`/`0x0000` where AND's own equivalent
test used `0xFF`/`0xFFFF` — AND's own safe "no-op" starting value of
all-ones is NOT safe for OR, since `0xFFFFFFFF | X == 0xFFFFFFFF`
unconditionally), continuing the discipline established at R0200 and
applied at every subsequent Release since.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
