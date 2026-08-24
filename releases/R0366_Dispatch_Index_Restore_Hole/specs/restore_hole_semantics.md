# R0366 — Technical Specification

## 1. The change

In `am_cpu_execute_instruction`, immediately before the index lookup
and after the opcode fetch:

```c
if (!g_dispatch_index_built) {
    dispatch_index_build();
}
```

`dispatch_index_build()` is already idempotent (it returns immediately
when the guard is set), so the inline check exists only to keep the
call out of the hot path.

`am_cpu_init` is unchanged: it still builds the index, which becomes an
optimisation rather than the guarantee. Nothing else in the dispatcher
changes; the `row == 0` disclosed-absence path, the handler call and
the UNAVAILABLE gate are untouched.

## 2. Acceptance

`tests/machine/test_cpu_dispatch_restore.c`, its own executable,
containing exactly one test and calling `am_cpu_init` **nowhere**:
construct a CPU as a restore would deliver it (`initialized` set on an
otherwise-zero struct), seed a NOP, dispatch, and assert it executes,
advances pc by 2, and publishes its own EXACT cell — the last of which
proves the whole dispatch path ran and not merely the lookup.

The file and the CMake comment both record that it must never gain a
second test calling `am_cpu_init`, which would disarm it silently.

## 3. Zero-diff

Expected non-empty: `src/machine/am_cpu.c` (the check only),
`tests/machine/test_cpu_dispatch_restore.c` (new), `CMakeLists.txt`
(the new suite), this release folder. Zero-diff: `include/aminds/**`,
`k_opcode_table` itself, every other suite, `am_memory.*`, `am_bus.*`,
`am_timing.*`, `am_chipset.*`, `am_machine.*`, `src/hal/**`,
`src/bootstrap/**`, `tests/execution/**`, every other release.
