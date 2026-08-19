# Validation Strategy — R0166

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 38 new test
functions (67 new checks, 1452 total in the suite: 19 for
`AND.B (xxx).W,Dn`, 19 for `AND.W (xxx).W,Dn`), covering:

- basic value computation, restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- sign-extension of high addresses (byte direction), reapplying
  R0164's own finding at narrow width, proven via a directed failure;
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
- non-collision against AND.L (xxx).W,Dn (R0164, opmode `010`),
  AND.B/W (An),Dn (R0146, ea-mode `010`), AND.B/W Dn,Dn (R0019, mode
  `000`), MULU.W's own opmode-011 shape, and (word direction only)
  this Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility.

**ONE test-authoring bug caught and fixed during Gate 4**: the byte-
direction source-read-failure test initially used absolute address
`0x03FF` (1023, decimal) as an "out of range" address, copying the
`.L`-direction test's own `0x03FE` choice without re-deriving it for
byte width. `0x03FF` is actually the LAST VALID byte in this project's
own 1024-byte interim Memory (valid indices 0-1023), so a single-byte
read there SUCCEEDS rather than failing, and the test's own two
assertions (`AM_ERROR_INVALID_ARGUMENT`, unchanged cpu state) both
failed on the first build/test run. Fixed by using `0x0400` (1024,
decimal — the first genuinely out-of-range address for any read
width) instead. The word-direction sibling test, which reused `0x03FF`
correctly (a 2-byte read spanning `0x03FF`-`0x0400` genuinely exceeds
the 1024-byte range), was unaffected and needed no fix.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
