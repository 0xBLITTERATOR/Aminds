# R0265 — Test Assets

- `tests/machine/test_cpu_cmp.c` (repository root) — **12 new tests
  EXTENDED IN PLACE**, in their own clearly-labeled section separate
  from the pre-existing `_imm_dn_` tests (which cover a DIFFERENT,
  already-implemented encoding — CMP's own general opcode with an
  immediate-mode EA, not CMPI). Covers `CMPI.B/.W/.L #imm,Dn`: a full
  battery at `.L` (basic correctness, CMP's own V-flag boundary reused
  verbatim, immediate-read-failure, full-register-file isolation, X
  unaffected, system byte unaffected, the critical does-not-misdecode
  test confirming CMPI's own new opcode and the pre-existing
  CMP-general-immediate-EA opcode never collide, determinism), and a
  compact basic-plus-misdecode pair at `.B` and `.W`.
- Every other pre-R0265 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all three new opcode values (zero hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_cmp` extended,
  not forked) — only the `verify` target's own descriptive `COMMENT`/
  echo string updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
