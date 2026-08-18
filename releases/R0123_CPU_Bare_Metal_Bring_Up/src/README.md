# Src — R0123

New directory tree, entirely additive:

- `src/hal/rpi4/boot.S` — AArch64 entry point: core-parking, stack
  setup, `.bss` clearing, hand-off to `kernel_main`.
- `src/hal/rpi4/link.ld` — linker script, load address `0x80000`.
- `src/hal/rpi4/uart0.h`/`uart0.c` — direct PL011 UART0 driver (not an
  abstract HAL interface — see ADR-0008).
- `src/hal/rpi4/main.c` — `kernel_main`: prints a banner, echoes input.
- `src/hal/rpi4/config.txt` — reference firmware configuration for the
  SD card boot partition.
- `src/hal/rpi4/CMakeLists.txt` — independent bare-metal build
  definition (see `docs/README.md`).
- `tools/rpi4-baremetal.toolchain.cmake` — CMake toolchain file.
- `tools/check_rpi4_boot_image.sh` — Host-Side Automated Validation
  (static ELF/objdump checks).

One pre-existing file modified: `tests/check_no_dynamic_allocation.sh`,
extended to also scan `src/hal/`.

No changes to `src/machine/`, `include/aminds/` (any existing header),
or the root `CMakeLists.txt`.
