# R0255 — Test Assets

- `tests/machine/test_cpu_btst.c` (repository root) — **extended in
  place**. 17 new checks covering `BTST #<data>,(An)`: return/pc,
  Z from the memory byte's own bit, bit-number modulo 8, N/V/C
  unaffected and the memory byte itself never modified, the bit-
  number extension-word read failure (isolated from the destination
  failure), the destination byte read failure (isolated from the
  extension-word failure), register-field isolation, a two-part
  non-collision regression (against the register-bit-number AI form
  and the Dn-destination immediate form), and determinism.
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/
  `test_cpu_bset.c` (repository root) — **extended in place**. 16 new
  checks each covering `BCHG`/`BCLR`/`BSET #<data>,(An)`, mirroring
  BTST's own battery with the mnemonic's own write behavior.
- Every other pre-R0255 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (all four files extended, not
  forked); only the `verify` target's own `COMMENT` acceptance-range
  wording updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
build/test_cpu_bchg
build/test_cpu_bclr
build/test_cpu_bset
```
