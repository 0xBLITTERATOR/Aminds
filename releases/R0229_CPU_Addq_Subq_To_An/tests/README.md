# R0229 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 26 new checks covering ADDQ.W/L #<data>,An: basic
  arithmetic, the quick-data field's "0 means 8" rule, the full-32-bit
  -update proof, the `.W`/`.L` identical-computation proof, the
  completely-untouched-CCR proof (with starting values chosen to trip
  every flag bit if it were touched), A7's own usp/ssp aliasing in
  both privilege modes, register-field extraction/isolation, and
  determinism. TWO tests updated in place:
  `test_addq_does_not_misdecode_addq_to_an_word_shape` and
  `test_addq_does_not_misdecode_addq_to_an_shaped_opcode` — their
  opcodes (`0x5248`/`0x5288`) are now real, legal ADDQ.W/L-to-An
  encodings; both tests keep their names and purpose but now assert
  the real effect. The corresponding byte-reserved-shape test is
  correctly left unchanged.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 22 new checks covering SUBQ.W/L #<data>,An. TWO tests
  updated in place: `test_subq_does_not_misdecode_subq_to_an_word_shape`
  and `test_subq_does_not_misdecode_subq_to_an_shaped_opcode`.
- Every other pre-R0229 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
