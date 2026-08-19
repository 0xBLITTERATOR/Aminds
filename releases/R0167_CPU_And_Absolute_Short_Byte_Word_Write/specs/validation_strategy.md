# Validation Strategy — R0167

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 39 new test
functions (71 new checks, 1523 total in the suite: 20 for
`AND.B Dn,(xxx).W`, 19 for `AND.W Dn,(xxx).W`), covering:

- the AND result written back to the extension-word-given effective
  address;
- the source register left completely unchanged;
- sign-extension of high addresses (byte direction), reapplying
  R0166's own finding to the write direction, proven via a directed
  failure;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation), the
  destination read failure (the SECOND), and the destination write
  failure case (the THIRD, documenting the shared-bounds-check
  finding);
- non-collision against AND.L Dn,(xxx).W (R0165, opmode `110`),
  AND.B/W (xxx).W,Dn (R0166, opmode `000`/`001`), AND.B/W Dn,(An)
  (R0147, ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`), MULU.W's
  own opmode-011 shape, and (word direction only) this Release's own
  new byte-direction row;
- determinism and N-times-repeated reproducibility, confirming both
  CPU state and resulting memory state are byte-for-byte identical.

**The R0166 test-authoring lesson was applied**: the destination-
read-failure tests use a freshly-derived `0x0400` out-of-range
address for both byte and word width, rather than copying a constant
from another direction's own test by copy-paste. Zero test-authoring
bugs resulted — all 71 new checks passed on the first full build/test
run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
