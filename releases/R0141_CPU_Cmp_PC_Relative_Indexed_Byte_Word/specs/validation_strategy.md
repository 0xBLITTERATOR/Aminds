# Validation Strategy — R0141

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 32 new test
functions (56 new checks, 1016 total in the suite), covering, per size
(byte then word):

- basic comparison value correctness, confirmed NEVER stored;
- address-register-as-index correctness against the `pc+2` base;
- sign-extension of the 8-bit displacement;
- full isolation confirming every register (including every address
  register) is completely untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- A7 aliasing confirmed at the index role, split across the pair (user
  mode at byte, supervisor mode at word — both privilege modes covered
  across the two sizes, reusing R0140's own dual-mode finding rather
  than re-proving both modes at both sizes);
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (d8,PC,Xn),Dn (R0140), CMP.B/W (An),Dn
  (R0125), and — for word — the sibling `.B` shape from this same
  Release;
- determinism and N-times-repeated reproducibility.

## Address-overlap issue caught and fixed before the first run

While authoring the `does_not_misdecode_l_pcix_dn_shape` regression
tests (both sizes), the initial draft used a zero displacement in the
extension word, which made the effective address coincide exactly
with the extension word's own address (`pc+2`) — the SAME
self-overlap technique deliberately used elsewhere (R0138's own
zero-displacement PC-relative base proof), but here applied
accidentally rather than deliberately, risking a silent corruption of
the decoded index/displacement fields by the subsequent write of the
comparison operand. Caught during authoring review, before the suite
was ever built or run; fixed by using a non-zero displacement (`0x10`)
so the extension word and the comparison operand occupy disjoint
addresses. The suite passed all checks on its actual first build/test
run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
