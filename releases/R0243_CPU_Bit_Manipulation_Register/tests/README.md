# R0243 — Test Assets

- `tests/machine/test_cpu_btst.c` (repository root) — **new file**. 16
  checks covering `BTST Dn,Dn`: return/pc, Z set/cleared from the
  tested bit's own pre-modification value, the modulo-32 wrap, N/V/C
  unaffected, the destination never modified, source-register
  isolation, register-field isolation, the same-register case, and
  determinism.
- `tests/machine/test_cpu_bchg.c` (repository root) — **new file**. 15
  checks covering `BCHG Dn,Dn`, substituting "complements the tested
  bit" for BTST's own "never modifies".
- `tests/machine/test_cpu_bclr.c` (repository root) — **new file**. 15
  checks covering `BCLR Dn,Dn`, substituting "clears the tested bit".
- `tests/machine/test_cpu_bset.c` (repository root) — **new file**. 15
  checks covering `BSET Dn,Dn`, substituting "sets the tested bit".
- Every pre-R0243 test file (repository root) — deliberately **not**
  modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — four new executable targets, four new `add_test`
  entries, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
build/test_cpu_bchg
build/test_cpu_bclr
build/test_cpu_bset
```
