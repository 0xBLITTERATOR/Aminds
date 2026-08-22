# R0291 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_negx.c` (65 checks):

- NEGX.L Dn: X=0 basic (matches plain NEG), X=1 genuinely changes the
  result, the true no-op (`operand=0`,`X=0`), a zero operand alone
  still borrowing when `X=1`, the overflow boundary at `X=0`
  (matching NEG's own), and the non-obvious "never overflows at
  `X=1`" property.
- Sticky-Z: a nonzero result always clears Z regardless of starting
  state; a zero result leaves Z completely untouched in BOTH starting
  states (set stays set, clear stays clear); a two-instruction chain
  test (low word nonzero, high word zero) demonstrates the rule's own
  real purpose - Z correctly stays cleared after both instructions,
  reflecting that the overall two-word value is nonzero.
- Register/system-byte isolation, misdecode regression (against
  NEGX.B/.W's own matches, against `MOVE SR,<ea>`'s own `0x40C0`
  size=`11` slot, against CLR.L's/NEG.L's/NOT.L's own opcodes),
  determinism.
- NEGX.B Dn / NEGX.W Dn: X-consuming boundary at each width, upper-
  bits preservation, misdecode regression.
- NEGX.L memory forms: (An), (An)+, -(An), (d16,An), (d8,An,Xn),
  (xxx).W, (xxx).L, each confirmed to compute and write back through
  memory correctly with X=1; (An) additionally covers a fallible-read
  leaves-everything-unchanged test.
- NEGX.B (An) / NEGX.W (An): basic X-consuming coverage plus misdecode
  regression, mirroring R0264's/R0290's own economy for the smaller
  memory-form sizes.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (60 test executables including `test_cpu_negx`
itself), confirming no prior Release's behavior changed.
