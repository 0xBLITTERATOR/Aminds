# R0228 — Test Assets

- `tests/machine/test_cpu_subq.c` (repository root) — **extended in
  place**, not forked. 51 new checks covering basic arithmetic with
  stale-upper-bits preservation, the quick-data field's "0 means 8"
  rule at both sizes, register-field extraction/isolation (with a
  Gate-4-caught test-authoring bug fixed: narrow-width wraparound, not
  a full 32-bit subtraction), N/Z boundaries, V boundary facts, the
  byte/word V-and-C-never-both-set boundary sweeps, X mirroring C,
  system-byte isolation, a size-field discrimination test, misdecode
  regressions (SUBQ-to-An byte-reserved, SUBQ-to-An word-real), and
  determinism/repeatability for both sizes.
- Two R0227 tests updated in place:
  `test_subq_does_not_misdecode_subq_b_shaped_opcode` and
  `test_subq_does_not_misdecode_subq_w_shaped_opcode` — their opcodes
  (`0x5100`/`0x5140`) are now real, legal SUBQ.B/W encodings.
- `tests/machine/test_cpu_addq.c` — TWO ADDITIONAL tests updated in
  place (a second, Gate-4-caught correction, not anticipated at
  R0227's own Gate 0):
  `test_addq_does_not_misdecode_subq_b_shaped_opcode` and
  `test_addq_does_not_misdecode_subq_w_shaped_opcode` — their opcodes
  (`0x5300`/`0x5340`) are also now real, legal SUBQ.B/W encodings.
- Every other pre-R0228 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_subq
```
