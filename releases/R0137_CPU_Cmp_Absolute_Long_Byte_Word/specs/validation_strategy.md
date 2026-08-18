# Validation Strategy — R0137

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 29 new test
functions (51 new checks, 844 total in the suite), covering, per size
(byte then word):

- basic comparison value correctness, confirmed NEVER stored;
- the ABSENCE of sign-extension, proven via a directed test at each
  size independently;
- full isolation confirming every register (including every address
  register) is completely untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- BOTH fallible reads (32-bit address word, effective address) tested
  independently at both sizes;
- non-collision against CMP.L (xxx).L,Dn (R0136), CMP.B/W (xxx).W,Dn
  (R0135), and — for word — the sibling `.B` shape from this same
  Release;
- determinism and N-times-repeated reproducibility.

## Deliberate care taken with the word-size boundary address

R0135's own Gate 4 caught a test-authoring bug where a poison address
correct for a 32-bit read was reused uncritically for a byte read and
turned out to be in-bounds. This Release deliberately re-derives each
size's own boundary address rather than copying R0136's own `.L`
address: the byte-size effective-address failure uses `0x400`
directly (the first out-of-range byte), and the word-size failure uses
`0x3FF` (a 2-byte read spanning into `0x400`) — each checked against
the interim Memory's own 1024-byte range for its own read width before
being written into the test. Zero test-authoring bugs resulted.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
