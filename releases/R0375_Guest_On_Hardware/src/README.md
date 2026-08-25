# R0375 — Source Changes

**None under `src/machine/` or `include/aminds/`** — `git diff` on both
is literally empty.

- `src/hal/rpi4/guest.c`, `guest.h` — new. Hostcall service AND the
  measuring half, plus the generic-timer measurement.
- `src/hal/rpi4/guest_image.h` — generated, never hand-edited.
- `src/hal/rpi4/main.c` — runs the guest after R0374's block.
- `src/hal/rpi4/CMakeLists.txt` — one source added.
- `tools/embed_guest.py` — new, the generator.
- `tools/check_rpi4_boot_image.sh` — two hash assertions.
- `tests/execution/frozen/` — the frozen binary, its hash, the golden.
