# Host-Side Validation Report — R0123

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-18

## Cross-Build

```
$ cmake -B build-rpi4 -S src/hal/rpi4 \
        -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
-- The C compiler identification is GNU 15.2.1
-- The ASM compiler identification is GNU
-- Found assembler: .../arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-gcc
-- Configuring done
-- Generating done

$ cmake --build build-rpi4 --target verify
[ 20%] Building ASM object CMakeFiles/aminds_rpi4_boot.dir/boot.S.obj
[ 40%] Building C object CMakeFiles/aminds_rpi4_boot.dir/uart0.c.obj
[ 60%] Building C object CMakeFiles/aminds_rpi4_boot.dir/main.c.obj
[ 80%] Linking C executable aminds_rpi4_boot.elf
Producing kernel8.img
[ 80%] Built target aminds_rpi4_boot
[100%] R0123 Host-Side static bring-up checks
Checking aminds_rpi4_boot.elf...
=== Checking .../build-rpi4/aminds_rpi4_boot.elf entry point ===
  [PASS] ELF entry point is 0x80000 (Pi 4 kernel8.img load address)
=== Checking for floating-point/SIMD instructions ===
  [PASS] no floating-point/SIMD instructions in disassembly
=== Checking kernel8.img size ===
  [PASS] kernel8.img is 778 bytes (sane range for this Release's own minimal scope)
[100%] Built target verify
```

Clean cross-build, zero warnings, all three static checks PASS.

## Disassembly Sanity Check

`aarch64-none-elf-objdump -d`/`nm` on the linked ELF confirms:

- `_start` at `0x80000`, matching the required load address.
- Core-parking logic present and correctly ordered (`mrs mpidr_el1` →
  `and x0, x0, #3` → `cbz` to `primary_core`, else `park_loop`/`wfe`).
- `_stack_top` resolves to `0x84310` — exactly `__bss_end (0x80310) +
  0x4000`, confirming the linker script's own 16 KiB stack reservation.
- `__bss_start == __bss_end == 0x80310` (no zero-initialized globals
  exist yet in this Release's own code — the clearing loop is wired
  correctly for when a future Release adds one, but has zero iterations
  to run today).
- `bl kernel_main` is the last instruction `primary_core`'s own path
  executes, confirmed at `0x8020c` matching `kernel_main`'s own symbol
  address.
- No undefined symbols; no libc calls anywhere in the link.

## Scope Diff Confirmation

```
$ git status --short
 M tests/check_no_dynamic_allocation.sh
?? docs/adr/0008-bare-metal-bootstrap-hal-boundary.md
?? releases/R0123_CPU_Bare_Metal_Bring_Up/
?? src/hal/
?? tools/check_rpi4_boot_image.sh
?? tools/rpi4-baremetal.toolchain.cmake
```

Confirmed: `CMakeLists.txt` (the root build) has zero diff. The only
pre-existing file touched is `tests/check_no_dynamic_allocation.sh`
(extended to also scan `src/hal/`, per `docs/README.md`).

## Host-Side Regression Confirmation

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0105 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

All 8073 pre-existing checks across twenty native test executables
still pass, unchanged. The extended dynamic-allocation check now also
covers `src/hal/` and passes there too.

## Result

**PASS** for every layer this project can validate without physical
access to the target hardware. Target-Side Validation — the real
functional proof — is Francesco's own to perform; see
`target/validation_report_template.md`. This Release cannot reach Gate
5 (Release Freeze) until that report is filled in and confirms success.
