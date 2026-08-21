# R0226 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**, not forked. 51 new checks covering basic arithmetic with
  stale-upper-bits preservation, the quick-data field's "0 means 8"
  rule at both sizes, register-field extraction/isolation, N/Z
  boundaries, V boundary facts, the byte/word V-and-C-never-both-set
  boundary sweeps, X mirroring C, system-byte isolation, a size-field
  discrimination test, misdecode regressions (ADDQ-to-An byte-reserved,
  ADDQ-to-An word-real, SUBQ.B, SUBQ.W), and determinism/repeatability
  for both sizes.
- Two R0225 tests updated in place:
  `test_addq_does_not_misdecode_addq_b_shaped_opcode` and
  `test_addq_does_not_misdecode_addq_w_shaped_opcode` — their opcodes
  (`0x5200`/`0x5240`) are now real, legal ADDQ.B/W encodings; both
  tests keep their original names and purpose but now assert the
  opcode's own real effect.
- Every pre-R0226 test file (repository root) — deliberately **not**
  modified. All continuing to pass unmodified is the regression proof
  that ADDQ.B/W's two new dispatch table rows don't disturb any
  unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
```
