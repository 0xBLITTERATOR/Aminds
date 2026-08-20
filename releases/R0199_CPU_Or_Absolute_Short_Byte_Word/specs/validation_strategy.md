# Validation Strategy — R0199

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 38 new test
functions (67 new checks, 1452 total in the suite: 19 for
`OR.B (xxx).W,Dn`, 19 for `OR.W (xxx).W,Dn`), covering:

- basic value computation, restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- sign-extension of high addresses (byte direction), reapplying
  R0197's own finding at narrow width, proven via a directed failure;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation) and
  the source read failure (the SECOND fallible operation) both leave
  `pc` and every register untouched — the byte-direction boundary
  address (`0x0400`, the first genuinely out-of-range address for any
  read width) and the word-direction boundary address (`0x03FF`, a
  2-byte read spanning `0x3FF`-`0x400`) were each derived fresh for
  their own access width, deliberately avoiding AND's own R0166
  test-authoring bug where the byte-direction test had copied the
  `.L`-direction's own boundary address verbatim without re-deriving
  it;
- non-collision against OR.L (xxx).W,Dn (R0197, opmode `010`), OR.B/W
  (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`),
  DIVU.W's own opmode-011 shape, and (word direction only) this
  Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 38 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
