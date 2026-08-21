# R0244 — Test Assets

- `tests/machine/test_cpu_btst.c` (repository root) — **extended in
  place**. 16 new checks covering `BTST #<data>,Dn`: return/pc
  advance-by-4, Z set/cleared from the tested bit's own
  pre-modification value, the modulo-32 wrap, N/V/C unaffected, the
  extension-word read-failure behavior (genuinely new for this
  family), register-field isolation, a non-collision regression
  against R0243's own register form, and determinism.
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/`test_cpu_bset.c`
  (repository root) — the symmetric extensions, 16 new checks each.
- Every other pre-R0244 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — unchanged; no new build target this Release
  (extends the four executables R0243 created).

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
build/test_cpu_bchg
build/test_cpu_bclr
build/test_cpu_bset
```
