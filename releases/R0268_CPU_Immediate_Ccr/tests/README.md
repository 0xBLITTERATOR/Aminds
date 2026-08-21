# R0268 — Test Assets

- `tests/machine/test_cpu_ori.c` (repository root) — **7 new tests
  EXTENDED IN PLACE**, in their own clearly-labeled `#imm,CCR`
  section: basic correctness, the critical result-becomes-CCR-directly
  differentiator, system-byte-unaffected, immediate-read-failure,
  does-not-misdecode-the-Dn-form, does-not-misdecode-ANDI's-own-CCR
  opcode, determinism.
- `tests/machine/test_cpu_andi.c` (repository root) — **7 new tests
  EXTENDED IN PLACE**, the same structure (misdecode pair with ORI's
  own CCR opcode).
- `tests/machine/test_cpu_eori.c` (repository root) — **7 new tests
  EXTENDED IN PLACE**, the same structure (misdecode pair with ADDI's
  own Dn-only opcode, the nearest immediate-group neighbor across the
  Bit Manipulation family's own gap, mirroring R0266's own equivalent
  check).
- Every other pre-R0268 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all three new opcode values (zero hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_ori`/
  `test_cpu_andi`/`test_cpu_eori` extended, not forked) — only the
  `verify` target's own descriptive `COMMENT`/echo strings updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_ori
build/test_cpu_andi
build/test_cpu_eori
```
