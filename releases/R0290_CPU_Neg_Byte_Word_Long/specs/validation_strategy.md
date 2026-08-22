# R0290 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_neg.c` (60 checks):

- NEG.L Dn: basic, the zero-operand true no-op (value AND flags),
  the `operand=1` (borrow, no overflow) boundary, the most-negative-
  value (borrow AND overflow) boundary, an ordinary mid-range value,
  register isolation (`poison_registers`), system-byte isolation,
  misdecode regression (against NEG.B/.W's own matches, against
  `MOVE <ea>,CCR`'s own `0x44C0` size=`11` slot, against CLR.L's and
  NOT.L's own opcodes), determinism.
- NEG.B Dn / NEG.W Dn: the width's own most-negative-value boundary
  (0x80 / 0x8000), upper-bits preservation, misdecode regression.
- NEG.L memory forms: (An), (An)+, -(An), (d16,An), (d8,An,Xn),
  (xxx).W, (xxx).L — each confirmed to compute and write back through
  memory correctly; (An) additionally covers the most-negative-value
  overflow boundary through the memory path and a fallible-read
  leaves-everything-unchanged test.
- NEG.B (An) / NEG.W (An): basic coverage plus misdecode regression,
  mirroring R0264's own economy for the smaller memory-form sizes
  (test_cpu_not.c's own treatment of NOT.B/.W's memory forms).

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (58 test executables including `test_cpu_neg`
itself), confirming no prior Release's behavior changed.
