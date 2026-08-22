# R0282 — Test Assets

- `tests/machine/test_cpu_ori.c` (repository root) — **extended in
  place, 8 new tests** in a new `ORI #imm,SR (R0282)` section: basic
  correctness, the full-16-bit-sr differentiator, immediate-read
  failure, two adjacency tests (CCR-shaped sibling, ANDI-to-SR
  sibling), Privilege Violation with full frame verification,
  confirmation the immediate is never read on violation, determinism.
- `tests/machine/test_cpu_andi.c` (repository root) — **extended in
  place, 8 new tests**, the same structure plus the dedicated
  self-demotion test (`test_andi_sr_can_demote_itself_out_of_
  supervisor_mode`), unique to ANDI among the three mnemonics.
- `tests/machine/test_cpu_eori.c` (repository root) — **extended in
  place, 7 new tests**, the same structure minus the standalone
  "never reads immediate on violation" test (covered once by ORI's
  own file for the shared handler shape).
- Every other pre-R0282 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all three new opcode values (zero hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no changes** — no new executables, all three
  affected files are already-registered.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_ori
build/test_cpu_andi
build/test_cpu_eori
```
