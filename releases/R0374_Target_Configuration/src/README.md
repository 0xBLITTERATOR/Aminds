# R0374 — Source Changes

**None under `src/machine/` or `include/aminds/`** — `git diff` on both
is literally empty, as §7 requires.

Under `src/hal/rpi4/`:
- `boot.S` — exception-level handling; `.bss` comment updated.
- `mmu.c`, `mmu.h` — **new.** Translation tables, memory attributes,
  cache maintenance, MMU enable.
- `freestanding.c` — **new.** `memset`, `memcpy`, `snprintf`.
- `main.c` — rewritten: boot trace, machine init, synthetic ROM, reset,
  result report, diagnosis text.
- `link.ld` — `ALIGN(8)` before `__bss_end`.
- `CMakeLists.txt` — `CMAKE_C_STANDARD 17`, `-O2`, the six machine
  translation units, and `-fno-tree-loop-distribute-patterns` on
  `freestanding.c`.
- `config.txt` — comment only; the firmware needs nothing new.

`tools/check_rpi4_boot_image.sh` — three new checks.
`Aminds_Development_Manifest_v1.3.md` — §4.3.1, on Francesco's approval.
