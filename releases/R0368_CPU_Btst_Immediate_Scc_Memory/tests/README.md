# R0368 — Tests

Extended in place, never forked — the joint-ownership pattern this
project has used since R0016/R0019.

- `test_cpu_scc.c` — +7: writes `$FF` when true and **`$00` when
  false** (the memory form writes either way), exactly one byte
  touched, `(xxx).L` reaching its address, `-(An)` updating the address
  register, no flag written, and the DBcc non-hazard.
- `test_cpu_btst.c` — +5: set bit, clear bit, **bit number modulo 8**
  (tested at 24, where a modulo-32 implementation would fail), the
  operand being the extension word's low byte, and Z alone written.
- `test_cpu_timing_scc.c` — +7, one per new addressing mode, each run
  with the condition **false** so that an outcome-dependent mistake
  cannot hide.
- `test_cpu_timing_bit_manipulation.c` — +1, carrying H-1's reasoning
  inline so its deliberate disagreement with the corpus is not later
  mistaken for a defect.
- `test_cpu_dispatch_index.c` — the exact ADR-0018 counts updated:
  1,507 rows, 45,624 covered, 19,912 uncovered. Predicted from the
  arithmetic first, then confirmed by the test's own independent count.
