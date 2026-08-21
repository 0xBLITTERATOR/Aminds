# R0259 — Test Assets

- `tests/machine/test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,roxr}.c`
  (repository root) — each **extended in place** with 14-16 new tests
  covering the register-count `.B`/`.W` form: basic correctness,
  upper-bits preservation, the mnemonic's own width-boundary shape
  (count==width-gated collapse for ASL/LSL/LSR; unconditional-on-sign
  collapse for ASR; periodic reduction reaching a value-no-op at
  MULTIPLE distinct `orig_shift` values, proven at two separate such
  values with different operands, for ROL/ROR/ROXL/ROXR), the same
  6-bit count-register mask as `.L`, full-register-file isolation,
  sibling-form non-misdecode, and determinism. See
  `specs/validation_strategy.md` for the full per-mnemonic test design
  rationale.
- Every other pre-R0259 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (all eight files extended, not
  forked); only the `verify` target's own `COMMENT` acceptance-range
  wording updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_asl
build/test_cpu_asr
build/test_cpu_lsl
build/test_cpu_lsr
build/test_cpu_rol
build/test_cpu_ror
build/test_cpu_roxl
build/test_cpu_roxr
```
