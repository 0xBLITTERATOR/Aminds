# R0257 — Test Assets

- `tests/machine/test_cpu_btst.c` (repository root) — **extended in
  place** with 25 new checks across 12 new tests: PCDI register form
  (base-address proof + destination-read failure + non-misdecode
  against a real AL shape), PCIX register form (base-address proof +
  destination-read failure + determinism), IMM_PCDI immediate form
  (base-address proof using deliberately mismatched bit-number/
  displacement values + bit-number extension-word failure), IMM_PCIX
  immediate form (base-address proof using deliberately mismatched
  bit-number/index values + bit-number extension-word failure), and a
  non-misdecode check confirming a register-form-shaped opcode still
  decodes through its own handler, not the immediate form's. See
  `specs/validation_strategy.md` for the full test design rationale.
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/`test_cpu_bset.c`
  and every other pre-R0257 test file (repository root) — deliberately
  **not** modified. None of `BCHG`/`BCLR`/`BSET` has a PC-relative
  form.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (`test_cpu_btst` extended, not
  forked); only the `verify` target's own `COMMENT` acceptance-range
  wording updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
```
