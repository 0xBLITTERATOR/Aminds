# Tests — R0123

There is no `tests/machine/test_*.c` file for this Release. R0123 does
not touch `aminds_machine`, and its own build target is a freestanding
AArch64 binary with no C library — the project's usual `CHECK()`-based
host-side test harness cannot run in that environment at all.

Host-Side Automated Validation instead consists of:

- a clean cross-build (`cmake --build build-rpi4 --target
  aminds_rpi4_boot`), and
- `tools/check_rpi4_boot_image.sh`, a static ELF/objdump inspection
  script wired as this sub-project's own `verify` target.

See `specs/validation_strategy.md` for the full reasoning, and
`src/hal/rpi4/CMakeLists.txt` for exact build/verify commands.

`tests/check_no_dynamic_allocation.sh` (the one existing shared test
infrastructure file this Release touches) is extended to also scan
`src/hal/`, and continues to run as part of the *host-side* root
`verify` target — confirmed still passing with the full pre-existing
8073-check count unchanged (see `host/validation_report_template.md`).
