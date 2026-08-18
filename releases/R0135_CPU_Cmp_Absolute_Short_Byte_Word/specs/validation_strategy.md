# Validation Strategy — R0135

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 29 new test
functions (53 new checks, 762 total in the suite), covering, per size
(byte then word):

- basic comparison value correctness, confirmed NEVER stored;
- sign-extension of the 16-bit absolute address, proven via a directed
  failure at each size independently;
- full isolation confirming every register (including every address
  register) is completely untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (xxx).W,Dn (R0134), CMP.B/W (An),Dn
  (R0125), and — for word — the sibling `.B` shape from this same
  Release;
- determinism and N-times-repeated reproducibility.

## One test-authoring bug caught and fixed during Gate 4

`test_cmp_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged`
initially used extension word `0x03FE` to force the effective-address
read to fail — correct for a 32-bit read (R0134's own template, where
reading 4 bytes starting at `0x3FE` overruns the interim Memory's own
1024-byte range) but WRONG for a single-byte read: address `0x3FE` is
itself fully in-bounds, so the read actually succeeded and the test
failed. Fixed by using `0x0400` instead — the first byte address
genuinely outside the interim Memory's own range. This is the first
test-authoring bug in the entire CMP `<ea>` sequence (R0124-R0135);
every other Release in this run passed all new tests on the first
build/test run. Caught immediately by the test itself failing, not
by a silent false pass — the discipline worked as intended.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
