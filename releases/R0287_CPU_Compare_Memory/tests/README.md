# R0287 — Test Assets

- `tests/machine/test_cpu_cmpm.c` (repository root) — **NEW FILE, 15
  tests**. Full battery on `.L` (basic, no write-back, both-registers-
  postincrement, X unaffected, V/C boundary, source-read failure,
  destination-read-failure-leaves-source-postincrement-standing, no
  Dn register touched, determinism, two adjacency tests), one basic
  test each for `.B` (plus its own dedicated A7-byte-exception test)
  and `.W`, and a dedicated same-register edge case
  (`CMPM.W (A3)+,(A3)+`) with hand-verified expected values.
- `tests/machine/test_cpu_eor.c` (repository root) — **24 pre-existing
  sites corrected**: each `test_eor*_does_not_misdecode_cmpm_shaped_
  opcode` function updated from "asserts not-implemented" to "asserts
  real CMPM effect, no Dn register touched" now that CMPM is real.
- Every other pre-R0287 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all three new opcode values.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_cmpm`) — added
  to `add_executable`, `add_test`, and the `verify` target's own
  `COMMAND`/`DEPENDS`/`COMMENT` lists.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmpm
```
