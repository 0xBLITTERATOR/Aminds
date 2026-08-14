# Validation Strategy — R0104

## Host-Side Automated Validation

`tests/machine/test_cpu_clr.c` and `tests/machine/test_cpu_not.c` are
extended in place, adding, for each of CLR.B/CLR.W and NOT.B/NOT.W:

- basic value correctness with upper-bits preservation;
- N/Z boundary behavior (fixed for CLR, sign-extension-dependent for
  NOT, including complement-correctness across representative bit
  patterns for NOT);
- V/C unconditionally cleared;
- system byte unaffected;
- non-collision against the `.L` form and the sibling byte/word size;
- determinism/repeatability.

Two pre-existing R0006 legacy regression tests
(`test_clr_l_does_not_misdecode_size_variants`,
`test_not_l_does_not_misdecode_size_variants`) asserted that CLR.W/
CLR.B/NOT.W/NOT.B were rejected as not-yet-implemented opcodes — an
assumption this Release's own purpose directly falsifies. Both were
found failing on the first verify run after implementation (4 failing
checks total) and updated in place, not deleted, to confirm each size
variant now decodes to its own correct effect instead of asserting
rejection.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
