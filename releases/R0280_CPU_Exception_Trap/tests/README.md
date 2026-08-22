# R0280 — Test Assets

- `tests/machine/test_cpu_trap.c` (repository root) — **NEW FILE, 21
  tests**. Covers `TRAP #0`-`#15`: range boundaries (vector 32 and
  vector 47), the pushed-return-address semantics distinguishing TRAP
  from ILLEGAL, CCR/IPL preservation, a vector-read failure, a push
  failure with explicit confirmation the temporary pc+2 advance is
  rolled back, non-collision with the adjacent RTE and ILLEGAL
  opcodes, determinism, and a full `TRAP`-then-`RTE` round trip.
- `tests/machine/test_cpu_instruction_cycle.c` (R0004) — **canary
  opcode corrected** from `TRAP #0` (`0x4E40`, now real) to `NBCD Dn`
  (`0x4800`), confirmed via grep still unimplemented. Re-verified
  passing.
- `tests/machine/test_cpu_exception.c` (R0279) — same correction,
  same reason, same replacement opcode. Re-verified passing.
- Every other pre-R0280 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for the full `0x4E40`-`0x4E4F` range and for
  `0x4800`.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_trap`) — added
  to `add_executable`, `add_test`, and the `verify` target's own
  `COMMAND`/`DEPENDS`/`COMMENT` lists.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_trap
```
