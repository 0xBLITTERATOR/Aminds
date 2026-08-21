# R0240 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 22 new checks covering ADDQ `#<data>,(xxx).W`/`(xxx).L` at
  all three sizes: return/pc advance (4 for AW, 6 for AL), correct
  arithmetic at each size, V/C boundary re-confirmation, system-byte
  isolation, extension-address read-failure behavior, non-collision
  regressions against the Indexed and sibling AW/AL shapes, and
  determinism. No A7-aliasing tests: neither mechanism reads any
  register for the destination address. No existing tests needed
  updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 22 new checks covering SUBQ `#<data>,(xxx).W`/`(xxx).L`.
- Every other pre-R0240 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
