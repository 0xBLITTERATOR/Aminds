# R0253 — Test Assets

- `tests/machine/test_cpu_btst.c` (repository root) — **extended in
  place**. 18 new checks covering `BTST Dn,(An)`: return/pc, Z from
  the memory byte's own bit (both directions), bit-number modulo 8,
  N/V/C unaffected and the memory byte itself never modified, the
  destination byte read failure (BTST's own first fallible operation
  ever), register-field isolation, a two-sided non-collision
  regression against the Dn form, and determinism.
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/
  `test_cpu_bset.c` (repository root) — **extended in place**. 18 new
  checks each covering `BCHG`/`BCLR`/`BSET Dn,(An)`, mirroring BTST's
  own battery with the mnemonic's own write behavior and a
  destination-operation failure test confirming the read fails before
  any write.
- Every other pre-R0253 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (all four files extended, not
  forked); only the `verify` target's own descriptive echo strings
  updated (reworded to avoid literal parentheses, which the shell
  misinterprets - see `specs/validation_strategy.md`).

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
build/test_cpu_bchg
build/test_cpu_bclr
build/test_cpu_bset
```
