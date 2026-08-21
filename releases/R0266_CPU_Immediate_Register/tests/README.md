# R0266 — Test Assets

- `tests/machine/test_cpu_addi.c` (repository root) — **NEW FILE**.
  13 tests covering `ADDI.B/.W/.L #imm,Dn`: basic correctness, ADD's
  own already-established V/C boundary reused verbatim, X-mirrors-C
  in both states, immediate-read-failure, full-register-file
  isolation, system byte unaffected, does-not-misdecode against SUBI
  (nearest immediate-group neighbor), determinism, and a compact
  basic-plus-misdecode pair at `.B`/`.W`.
- `tests/machine/test_cpu_subi.c` (repository root) — **NEW FILE**,
  the same structure, adapted for subtraction (misdecode pairs with
  ADDI).
- `tests/machine/test_cpu_andi.c` (repository root) — **NEW FILE**.
  13 tests covering `ANDI.B/.W/.L #imm,Dn`: basic correctness, V/C
  unconditionally cleared, X untouched in both states,
  immediate-read-failure, full-register-file isolation, system byte
  unaffected, does-not-misdecode against ORI, determinism, and a
  compact basic-plus-misdecode pair at `.B`/`.W`.
- `tests/machine/test_cpu_ori.c` (repository root) — **NEW FILE**,
  the same structure, adapted for OR (misdecode pairs with ANDI).
- `tests/machine/test_cpu_eori.c` (repository root) — **NEW FILE**.
  14 tests: the same logical-group structure as ANDI/ORI, PLUS a
  dedicated `test_eori_l_is_first_way_to_xor_immediate_into_a_
  register` test making EORI's own genuinely-new-capability status
  concrete (misdecode pairs with ADDI, the nearest immediate-group
  neighbor across the Bit Manipulation family's own gap).
- Every other pre-R0266 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all fifteen new opcode values, cross-
  checked against observed `verify` behavior since several of the new
  values coincide with common plain data-value literals elsewhere in
  the test tree.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **five new executables** (`test_cpu_addi`,
  `test_cpu_subi`, `test_cpu_andi`, `test_cpu_ori`, `test_cpu_eori`),
  wired into `enable_testing()`/`add_test` and the `verify` target's
  own `COMMAND`/`COMMENT`/`DEPENDS` sections.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addi
build/test_cpu_subi
build/test_cpu_andi
build/test_cpu_ori
build/test_cpu_eori
```
